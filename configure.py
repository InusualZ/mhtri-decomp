#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import os
import re
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "RMHE08",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I src",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i src",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]
# Runtime.PPCEABI.H flags: cflags_runtime + -func_align 4. Evidence: -O4,p implies -func_align 16 and all
# five target objects of this lib are `.init align 2**2`; with 16 the compiler pads between functions
# (global_destructor_chain .text 0x20 vs 0x18, __init_cpp_exceptions 0x74 vs 0x70, Gecko's two loop
# preheaders gain a nop - ExPPC_FindExceptionRecord 99.07 -> 100.00 with the flag). __start.c's 16-byte
# function starts are unaffected: they come from each function's own `#pragma section code_type ".init"`
# section, not from the function alignment.
cflags_ppceabi = [*cflags_runtime, "-func_align", "4"]

# The two bootstrap files want 16-byte function alignment (their .init regions carry the retail zero padding:
# __start 0x300 vs our 0x2E0, __ppc_eabi_init 0x64 vs our 0x58), while the rest of this lib packs on 4.
cflags_ppceabi16 = [*cflags_runtime, "-func_align", "16"]


# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

# cflags_g3d: -O3, -inline noauto and -Cpp_exceptions on over cflags_base; measurements in docs/g3d.md.
cflags_g3d = [
    *[f for f in cflags_base if f not in ("-O4,p", "-inline auto")],
    "-O3",
    "-inline noauto",
    "-Cpp_exceptions on",
]

# cflags_network and cflags_os: -func_align 4 (+ -Cpp_exceptions on for Network); measurements in docs/network.md.
cflags_network = [*cflags_base, "-func_align", "4", "-Cpp_exceptions", "on"]
cflags_os = [*cflags_base, "-func_align", "4"]
# cflags_nw4r: cflags_os + -fp_contract off + -ipa file, compiled with GC/3.0a5.2 (the nw4r lib block); evidence in docs/nw4r.md.
cflags_nw4r = [*cflags_os, "-fp_contract", "off", "-ipa", "file"]
# cflags_hkb: cflags_nw4r with -inline noauto, compiled with GC/3.0a5.2 (the homebutton keyboard band); evidence on
# the FLAGS line of src/homebutton/hbm_kb_event.cpp.
cflags_hkb = [*[f for f in cflags_nw4r if f != "-inline auto"], "-inline noauto"]
# DWCi (the Wii Wi-Fi Connection SDK library the retail link places between the game's own SDK uses
# and NHTTP).  Same shape as the sibling SDK groups above: the retail .text packs the band's
# functions back to back with 4-byte gaps, so `-func_align 4`.  Every registered DWCi unit overrides it with
# cflags_base (16-byte packing); see the FLAGS line of src/DWCi/gt2Utility.c.
cflags_dwc = [*cflags_base, "-func_align", "4"]
# NWC24 (the WiiConnect24 library: `NWC24IsMsgLibOpened` .. `NWC24iPrepareShutdown`,
# src/NWC24/fn_8051D710.c + src/NWC24/fn_8051E068.c).  Same shape as the sibling SDK groups above -
# cflags_base + `-func_align 4`, copied, not changed: the band's retail .text packs its functions on
# 4-byte boundaries (e.g. NWC24IsMsgLibOpened 0x8051D8B0 -> ...ByTool 0x8051D8C4 -> fn_8051D8D8
# 0x8051D8D8 -> NWC24BlockOpenMsgLib 0x8051D8EC, and the 0x10-byte command thunks at 0x8051DEA8,
# 0x8051DEB8, 0x8051DEC8 are not 16-byte aligned), while cflags_base's `-O4,p` implies -func_align 16.
# The level itself is unprobed for this band - no unit here is flipped - so a body pass should sweep
# -O3/-O4,p per unit (playbook 33) before the flags are called settled.
cflags_nwc24 = [*cflags_base, "-func_align", "4"]

# NHTTP (the Revolution SDK HTTP library the retail link places immediately after the DWCi band,
# 0x805145B8..0x8051B7FC).  Same shape as the sibling SDK groups above: `Wii/1.3` and
# `-func_align 4`, copied from `cflags_dwc`/`cflags_os`.  The change from 16-byte to 4-byte
# function packing at 0x805145B8 is the DWCi/NHTTP boundary (see NHTTP/NHTTP_bgnend.c).
cflags_nhttp = [*cflags_base, "-func_align", "4"]

# cflags_lobby: cflags_base with -O3, -inline noauto and -Cpp_exceptions on; measurements in docs/lobby.md.
cflags_lobby = [
    *[f for f in cflags_base if f != "-O4,p"],
    "-O3",
    "-inline noauto",
    "-Cpp_exceptions",
    "on",
]

# main flags (src/main.cpp). Evidence in the lib entry below: -O3, and the inline knob has to move off `auto`,
# because the retail main.cpp keeps its tiny file-local calls (fn_8003F554 out of fn_8003F52C/fn_8003F564) and
# does not inline them. `-inline noauto` rather than `-inline off`: fn_8003F940 is the retail aggregate
# GXRenderModeObj copy, and `off` makes MWCC emit a call to the implicit copy-assignment operator (99.02 %)
# where `noauto` inlines it (100.00 %) - nothing else in the unit moves between the two.

# cflags_pl (src/Pl/*.cpp): -O3 -inline noauto -opt nopeephole -Cpp_exceptions on -fp_contract off; measurements in docs/pl.md.
cflags_pl = [
    *[f for f in cflags_base if f not in ("-O4,p", "-inline auto", "-Cpp_exceptions off", "-fp_contract on")],
    "-O3",
    "-inline noauto",
    "-opt nopeephole",
    "-Cpp_exceptions on",
    # -fp_contract off: evidence (fused-op counts over the Pl targets) in src/Pl/pl_hit_sphere.cpp's FLAGS line.
    "-fp_contract off",
]

# cflags_pl_skill: cflags_pl at `-opt nopeephole,level=4`; no object uses it (src/Pl/pl_act.cpp states the level
# as a pragma); measurements in docs/pl.md.
cflags_pl_skill = [
    *[f for f in cflags_pl if f != "-opt nopeephole"],
    "-opt nopeephole,level=4",
]
cflags_main = [
    *[f for f in cflags_lobby if f != "-inline noauto"],
    "-inline noauto",
    # Evidence: the retail main.o carries extab 0x90 + extabindex 0xD8 (18 unwind-only records, one per
    # function with a frame) and our object emitted none, while every function's .text is unaffected by the
    # flag - the same finding as Pl, g3d and camellia. sys_mem.cpp in this lib spelled the same thing
    # out with a per-file `#pragma exceptions on` before this group existed; flags-audit 2026-09-28
    # measured that pragma (and fn_80040598.cpp's) byte-identical without it once the lib carries the
    # flag, and removed both (analysis: .pi/notes/extab-gap.md).
    "-Cpp_exceptions on",
]

# hud flags (src/hud/*). cflags_main plus `-opt nopeephole`: the whole lib needs the unfused forms, each
# file saying so with a file-wide `#pragma peephole off` before this group existed (2026-09-27):
#   * hud/fn_80324F7C.c - `draw_shape` keeps `clrlwi`+`cmpwi` separate where the fold fuses them (the
#     object is `Matching`, so this group must reproduce that pragma byte for byte: it does, see the
#     identical object hash in the commit that added this);
#   * hud/layout.cpp - the band's `draw_*` wrappers keep unfused `slwi`+`or`/`clrlslwi` pairs;
#   * hud/cockpit_quest.cpp - fn_802E7408 93.63 -> 100.0 and four siblings with it (measured per file).
# Three of three registered hud objects agree, so it is the lib's flag, not a per-unit deviation; the
# per-file pragmas were removed with this group and every object stayed byte-identical.
cflags_hud = [
    *cflags_main,
    "-opt nopeephole",
]

# menu flags (src/menu/menu_item.cpp). cflags_main plus `-opt nopeephole`: the retail `ItemName`
# (0x8029F628, 44 B / 13 ins) keeps `clrlwi r0,r3,16` + `slwi r0,r0,2` separate where the peephole pass
# folds them into one `clrlslwi r0,r3,16,2` (measured: 34.090908 -> 100.0 with the flag off, 36 B ->
# 44 B). The fold is a peephole emission, not a source shape - the index is a `u16` in both - and the
# unit carries 0 record-form instructions, like the Pl and stage bands beside it.
cflags_menu = [
    *cflags_main,
    "-opt nopeephole",
]

# Camellia flags. Evidence-backed per-object overrides for Camellia/camellia.c, which does not match with
# the cflags_runtime defaults:
#   * the retail object has no stmw/lmw -- it calls the EABI _savegpr_14/_restgpr_14 helpers
#     => -use_lmw_stmw off (24 B of the size gap)
#   * the retail object never fuses srwi+clrlwi into extrwi
#     => -opt nopeephole
#   * the retail object emits one lis+addi pair per S-box table (no shared base register)
#     => -pool off  (`-pool` controls whether a function shares one section-relative base register
#        across the distinct data objects it references; measured 2026-09-29: without the flag `.text`
#        is 0x5F34 against 0x5F64, the tables are addressed off a shared base, and the unit falls
#        99.96 -> 99.24 with camellia_encrypt/decrypt/setup 128/256 each dropping from 100 %)
#   * -O4,p / -inline auto do not reproduce the retail code shape at all
#     => -O3 -inline noauto
# With these, 9 of the 10 functions in the unit are byte-identical to the retail object and only
# camellia_setup256 differs (one 4-byte stack slot). See .pi/notes/camellia-match-process.md.
# The conflicting cflags_runtime defaults are removed rather than appended, so the command line has
# exactly one -O / -inline / -use_lmw_stmw.
cflags_camellia = [
    *[f for f in cflags_runtime if f not in ("-O4,p", "-inline auto", "-use_lmw_stmw on")],
    "-O3",
    "-inline noauto",
    "-use_lmw_stmw off",
    "-opt nopeephole",
    "-pool off",
    # Evidence: the retail object carries extab 0x48 that ours did not emit, and the same unwind-only
    # records the flag reproduces for g3d (e9522b4) and Pl. Analysis: .pi/notes/extab-gap.md.
    "-Cpp_exceptions on",
]

# RSO runtime flags (DOL-side RSO loader/linker, src/RSO/runtime.c, retail .text 0x804D9B4C..0x804DB050).
# This unit is NOT built like Camellia: its retail object contains 9 record-form instructions
# (srwi. x4, add. x3, extsb., clrrwi.) while the Camellia object contains 0, and MWCC only emits the
# record forms with the peephole pass ON.  Fingerprinted from the retail object:
#   * the record forms above, the 5 `rlwimi` field-inserts in fn_804DAA24, and the retail prologue
#     instruction ORDER (lis / lwz / addi / li / mulhwu / srwi.) all need peephole + the instruction
#     scheduler, and fn_804DA834 needs optimizer level 4 (99.80 % at level 3)
#     => -opt peephole,schedule,level=4
#   * -O4,p implies -func_align 16, which pads every function to 16 B; the retail .text packs these
#     functions back to back
#     => -func_align 4
#   * RSOLink's prologue is `addi r11,r1,48; bl _savegpr_23` and its epilogue `bl _restgpr_23`, and
#     stmw/lmw do not occur anywhere in the range
#     => -use_lmw_stmw off
#   * RSOStaticLocateObject emits 12 `lis` for 11 distinct ADDR16_HA symbols, one dedicated base
#     register each (r19, r21-r30) and never a shared base.  `-pool off` was carried here for that
#     shape; measured redundant 2026-09-29: the object is byte-identical (every section, symbol table
#     and relocation; only `.comment`'s flag byte differs) with and without it, so the flag is gone.
# -inline noauto is not observable in the binary yet; it is carried over from the Camellia evidence
# and still needs a source-level experiment here.
# NOTE (corrects an earlier revision of this comment): the whole-DOL "extrwi == 0 => nopeephole"
# argument was wrong -- GNU objdump never prints the `extrwi` alias (it prints `rlwinm rX,rY,SH,MB,ME`),
# so that scan could not see the fused form at all.  The per-unit discriminator is the record-form
# count above, which is a real property of the retail bytes.
# The conflicting cflags_runtime defaults are removed rather than appended, so the command line has
# exactly one -O / -inline / -use_lmw_stmw.
cflags_rso = [
    *[f for f in cflags_runtime if f not in ("-O4,p", "-inline auto", "-use_lmw_stmw on")],
    "-O3",
    "-opt peephole,schedule,level=4",
    "-func_align 4",
    "-inline noauto",
    "-use_lmw_stmw off",
]

config.linker_version = "Wii/1.0"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_base,
        "progress_category": "sdk",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "Wii/1.0",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = True
config.libs = [

    {
        "lib": "ai",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
                        Object(NonMatching, "ai/ai_npc.cpp"),
                        # Registered (`.text`
                        # 0x802D44F4..0x802DDC04, 165 functions / 38672 B).  See the unit header for
                        # the seam, module and language evidence.
                        # Phase 4: the band's tail (0x802D9EA4..0x802E0740), recut from ai/fn_802D44F4.cpp; same cflags_main.
                        Object(NonMatching, "hud/cockpit.cpp"),
        ],
    },

    {
        "lib": "stage",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal
            # `802AD9C0_get_stg_w__Fv.cpp` (`.text` 0x802AD9C0..0x802B2978, 98 functions / 20408 B) -
            # the stage-work accessors and the block they read (`stage_w`, .bss 0x806B87C0).  Module
            # `stage` from the code (`get_stg_w`, `get_stg_weapon_work`, `get_stg_eft_col`, and the
            # `stage_w` name buffer `fn_802B050C` returns) and from the sibling `stage/fn_802B2978.c`;
            # no `__FILE__` string covers the range and the dump has only `zz_` placeholders, so the
            # file name is class 3 (brief section 2).  `.text` only: the range references `.bss`
            # (`stage_w`, `lbl_806BB7A0`) and shares the pool of the earlier units, so no data range
            # is claimed.
            # The gunner-shell pool `_SHELL_W` below the menu band (`.text` 0x802AA6A8..0x802ABD28,
            # 58 functions; cut out of `menu/menu_message.cpp`'s tail; extab 0x80013984..0x80013AC4,
            # extabindex 0x800314C4..0x800316A4, `.ctors` 0x8056F374, `.bss` 0x806AD698..0x806B8798,
            # `.sdata2` 0x8079A400..0x8079A410).  The seam to `Pl/pl_yure.cpp` is the static initialiser
            # `.ctors` word (one `__sinit` per TU) and the disjoint `.data`/`.bss`/`.sdata2` referrers -
            # see the unit headers.  Flags: `cflags_main` plus the source's `#pragma peephole off`, the
            # stage band's same deviation (see `stage/stg_w.cpp`).
            Object(NonMatching, "stage/shell.cpp"),
            Object(NonMatching, "stage/stg_w.cpp"),
            # Camera band 0x802B5C58-0x802BEAAC (132 functions, 36436 B), registered.  The lib and cflags are the neighbours' ("stage"
            # and "ai" both build with cflags_main / Wii/1.3) and the module is `camera`: the range's
            # own named exports are get_camera_pos / get_camera_direction / get_current_view_mtx /
            # set_quake_sub, and the seam at 0x802B5C58 is a .sdata2 pool jump.
            # Phase 4: fold of the head of stage/fn_802B2AA0.cpp, camera/fn_802B5C58.cpp and the head of light/light.cpp; the lib's cflags_main.
            Object(Matching, "camera/camera_main.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal
            # `802BEAAC_fn_802BEAAC.cpp` (`.text` 0x802BEAAC..0x802C474C, 103 functions / 23712 B) -
            # the map's light work block.  Module `light` and file `light.cpp` from the range's own
            # real symbol names (`light_init__Fv`, `light_move__Fv`, `set_amblight__FUc8_GXColor`,
            # `make_dir_light2__FlPQ34nw4r4math4VEC38_GXColorl`), all confirmed by dumpmap; no
            # `__FILE__` string covers the range (brief section 2, class 2).  `.text` only: the range
            # references `lbl_806BB7E0`/`lbl_806BC300`/`lbl_806BD360` (.bss) and shares pooled
            # constants with its unclaimed neighbours, and the two `.ctors` words that point into the
            # range (0x8056F380 -> fn_802BEEE0, 0x8056F384 -> fn_802C2530) stay with their auto units
            # until those static objects are reconstructed.
            Object(NonMatching, "light/light.cpp"),
        ],
    },

    {
        "lib": "hud",
        "mw_version": "Wii/1.3",
        # cflags_hud = cflags_main + `-opt nopeephole`: every object in this lib needs the unfused forms
        # (see the group's evidence above); the three per-file `#pragma peephole off` are gone with it.
        "cflags": cflags_hud,
        "progress_category": "game",
        "objects": [
                        Object(Matching, "hud/fn_80324F7C.c"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions).  The `proposal/802DDC04_fn_802DDC04`
            # range (0x802DDC04..0x802E4978, 149 functions) is a union of translation units, and this is
            # the one that lies wholly inside it: `.text` 0x802E0740..0x802E4978 (88 functions, 0x4238 B),
            # extab 0x80014DAC..0x80014FFC (74 8-byte records), extabindex 0x800332E8..0x80033660
            # (74 12-byte records), .data 0x805D5798..0x805D5B48, .sdata 0x807927B0..0x807927BA and
            # .sdata2 0x8079A8C4..0x8079A8E0.  The name `layout.cpp` is class-1 evidence: `.data`
            # 0x805D5800, 0xB = "layout.cpp", is referenced by `fn_802E2440`/`fn_802E2524` of this range
            # and by nothing else (the dump's local symbol for it is `s_layout.cpp_805d5800`).  Module
            # `hud`: the registered `hud/fn_80324F7C.c` calls this range's `get_lsp_data`/`draw_sprite_ary`
            # and carries the same `_mh_ivec2_`, and the lobby screens call the `draw_*` family directly -
            # the `ai` module below is a link-order neighbour, not this file's system.  cflags_main: the
            # range keeps `bl`s to its own tiny helpers (`fn_802E0DA8` -> `fn_802E0CE4`) and carries the
            # 74 extab records `-Cpp_exceptions on` emits.
            Object(Matching, "hud/layout.cpp"),
            # Registered (`.text` 0x802E7408..0x802EBED8, 64
            # functions / 19152 B; extab 0x800150C4..0x8001529C and extabindex 0x8003378C..0x80033A50,
            # 59 records each - both runs start exactly where `hud/layout.cpp`'s band's runs end).
            # The name is class-1 evidence: `.data` 0x805D5D08 is the bare source name
            # "cockpit_quest.cpp" (0x12 B, the dump's `_802e4e00s_cockpit_quest.cpp_805d5d08`) and it
            # is referenced from inside this range (`fn_802E7408`/`fn_802E7548`'s `nw4r::db::Panic`
            # asserts) and by nothing else.  Module `hud` from the naming scheme of the band's
            # neighbours: `cockpit.cpp` (0x802D9EB4..0x802E0740) and `layout.cpp`
            # (0x802E0740..0x802E4978) are both registered in this lib, and this range drives the
            # same two `lbl_806BDCC8` work records and calls the same `hud` 2D element library.
            # Same `cflags_main` as `hud/layout.cpp`.
            # `-pool off` evidence (playbook 43; compiled with and without the flag, scored against the target):
            # each row below reads 3+ `.data` tables of one section that this unit defines, and without the flag MWCC
            # shares one base register across them where retail loads each with its own `lis`/`addi`.
            #   quest_bar_a_next_id       93.188 -> 100.000
            #   quest_bar_b_next_id       83.841 ->  99.207
            #   quest_gauge_blend_update  82.810 -> 100.000
            #   quest_gauge_draw          93.728 ->  96.270
            # weighted code 16553.20 B -> 16765.04 B matched, no row lower with the flag.
            # `-pool off` is this unit's own and covers its whole range 0x802E4978..0x802F2238 (see the unit header).
            Object(NonMatching, "hud/cockpit_quest.cpp", cflags=[*cflags_hud, "-pool off"]),
            # Registered, at its final home (docs/plan.md, Recorded matching decisions):
            # `.text` 0x803250B0..0x803253BC (1 function, 0x30C B) plus the range's own extab
            # 0x80016224..0x8001622C and extabindex 0x8003519C..0x800351A8 (one framed function; both
            # runs start exactly where `hud/fn_80324F7C.c`'s end and the next registered band begins, and
            # the target object owns no `.data`/`.sdata2` at all).  Module `hud`: the range below is the
            # landed `hud/fn_80324F7C.c`, which this unit calls with such a move-work record, and the
            # range reads the same `lobby_w`/`lb_npc`/`lbl_806BE340` `.bss` keys; no `__FILE__` string
            # covers it and the dump answers only `zz_03250b0_`, so the unit is named for what it does -
            # the per-frame move-work update (its naming pass replaced the map's stem; see the header).
            # `.cpp`, not `.c`: the target relocates against `get_move_work_adrs__FUc`
            # / `set_zmode__FbUcb` / `get_option_cfg__FUc`, so the callees are C++ and rule 9 forbids
            # spelling those manglings (see the file header).  Same `cflags_hud` as the three siblings.
            # `Matching`: the object's `.text`/`extab`/`extabindex` are byte-identical to the target's
            # and all 50 relocations agree on offset, type, addend and target section, so this
            # registration substitutes the object rather than leaving the range's original bytes.
            Object(Matching, "hud/move_work_update.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): the character-state network sync
            # (`.text` 0x80334568..0x80338808, 77 functions / 17056 B; extab 0x8001677C..0x80016994 and
            # extabindex 0x800359A0..0x80035CC4, one 8- and one 12-byte record per framed function;
            # `.data` 0x805E2788..0x805E27D4, the two switch tables its bodies emit).  Its builders pack
            # `_PLW`/`_ENEMY_WORK`/`EmcWork`/`EftSlot` state into small local messages and send them with
            # `broadcastSessionCommand` (the `NetworkSessionManagerPat` slot 0x128 send, guarded by
            # `isServerSelectState()`); its receivers unpack them back.  No `__FILE__` string covers the
            # range and the runtime dump answers `zz_` for all 77 addresses; the file stem names the
            # role (`net_char_sync`, a GUESS).  Module `hud` is the flag-evidence choice: `cflags_hud`
            # is the group whose `-opt nopeephole` (keeps a redundant `clrlwi` before a narrowing
            # store) and `-Cpp_exceptions on` (67 framed functions, 67 extab records) reproduce the
            # target, and `hud` is also the nearest preceding registered unit (`hud/fn_80324F7C.c`).
            # The *content* reads as network rather than HUD, which the unit header records as this
            # unit's first promotion candidate.  Not `Matching`: our object also emits the 0x164-byte
            # dispatcher switch table (`jumptable_805E0EA0`), which stays unclaimed (span-blocked by
            # `enemy/em_pl_frame`), and an 8-byte `.sdata2` pool entry.  The seam is unproven.
            # Phase 4: fold of enemy/em_pl_frame.cpp (no bodies) and hud/net_char_sync.cpp, cflags_hud of the lib.
            Object(NonMatching, "hud/pl_frame_sync.cpp"),
        ],
    },

    {
        # The menu lib: `cflags_menu` (the group's evidence is its comment above); each unit's notes are its header.
        "lib": "menu",
        "mw_version": "Wii/1.3",
        "cflags": cflags_menu,
        "progress_category": "game",
        "objects": [
            Object(NonMatching, "menu/menu_item.cpp"),
            Object(Matching, "menu/menu_item_sub.cpp"),
            Object(NonMatching, "menu/menu_message.cpp"),
            Object(NonMatching, "menu/menu_infomation.cpp"),
            Object(NonMatching, "menu/menu_combo.cpp"),
            Object(Matching, "ef/eft043.cpp"),
            Object(Matching, "menu/menu_item_effect.cpp"),
            Object(Matching, "ef/eft044.cpp"),
            Object(Matching, "menu/menu_effect_slot.cpp"),
            Object(Matching, "ef/eft045.cpp"),
            Object(Matching, "ef/eft046.cpp"),
            Object(Matching, "menu/menu_quest.cpp"),
            Object(Matching, "hud/lobby_hud.cpp"),
            Object(Matching, "menu/menu_item_page.cpp"),
            Object(Matching, "menu/menu_note.cpp"),
            Object(NonMatching, "menu/menu_row.cpp"),
            Object(NonMatching, "menu/menu_result.cpp"),
            # Flags: unit header of src/enemy/em029_prog.cpp
            Object(Matching, "enemy/em029_prog.cpp"),
            Object(NonMatching, "menu/multi_result.cpp"),
            Object(NonMatching, "menu/get_pop_dat_ptr.cpp"),
            # Flags: unit header of src/lobby/lb_server_sel_trans.cpp
            Object(NonMatching, "lobby/lb_server_sel_trans.cpp"),
            # Registered once, at its final home: the quest
            # entry/init band (`.text` 0x803AA4A4..0x803B0F98, 70 functions / 27380 B) with extab
            # 0x80018A6C..0x80018C54 (60 records) and extabindex 0x80038E08..0x800390E4 (60 x 12 B) -
            # both runs are exactly the gap between the bracketing registrations.  Module `quest` from
            # the runtime dump's own names for the band's globals (`q_result_msg_adrs`,
            # `quest_ex_condition_tbl`, `em_bui_tbl`/`em_hokaku_rem_l,h`) plus the range's one real
            # function name, `quest_init(unsigned char)` 0x803AD47C; the file name is a marked GUESS
            # (no `__FILE__` string reaches the range - every `.data` reference of all 70 auto objects
            # was relocated to check).  The seam is UNPROVEN (the discovery `--max-bytes` cap) and the
            # run is plainly a sequence of objects; see the unit header.  Same lib and flags as its
            # link neighbour `menu/multi_result.cpp` (cflags_menu: the band carries 0 record-form
            # instructions and needs `-Cpp_exceptions on`, which every one of its 60 framed functions
            # shows in its own extab record).
            # Data-only unit: src/quest/quest_file_table.cpp header.
            Object(Matching, "quest/quest_file_table.cpp"),
            Object(NonMatching, "quest/quest_item_slot.cpp"),
            Object(NonMatching, "quest/quest_entry.cpp"),
            Object(NonMatching, "enemy/em_pop.cpp"),
            Object(NonMatching, "enemy/em_model.cpp"),
            # Registered once, at its final home: the arena task band (`.text`
            # 0x804459E4..0x80448404, 19 functions / 10784 B; extab 0x8001DE9C..0x8001DF24 and
            # extabindex 0x8003EB20..0x8003EBEC, both exactly this run's records - every entry is an
            # 8-byte extab chunk and the sequence is monotone, so they tile the band with no cut).
            # Module `quest` and file name `arenatask.cpp` are class-1 evidence: the range's own
            # `.data` 0x80607390 is the bare `__FILE__` string "arenatask.cpp", one copy in the DOL,
            # and its only referrer (0x80445B3C) is inside the range's head, `arena_resource_load`
            # (0x804459E4) - which `ArenaSelExec` (0x80041A34) reaches through its task `arena_task`
            # (0x804463C4).  The left edge is the band's own `.data`/`.sdata` run start (the previous
            # object's `.data` ends exactly at 0x80607210); the right edge is the save-file module's
            # first function, whose nine-function block shares the private `.bss` path buffer
            # `lbl_806E40C0` and calls `strcpy`/`OSReport`/`NAND*`.  One internal cut (0x80446990) is
            # a candidate the data cannot settle - it is written up in the unit header, and
            # `tudiscover.py`'s "strong" cuts in this band are unusable: it has no strong cut at
            # either registered edge (share 0.005 left, 0.003 right), its strong left candidate is 23
            # functions earlier in another band, and the one in-band `.sdata2` pin is vetoed by this
            # unit's own shared pool constants (`arena_zero_f`/`arena_50f`, must-link 15578..15585) -
            # measured with `at 0x804459E4 --window 48`, and the phenomenon behind the caveat is real
            # (640 of the 7245 `.sdata2` labels are cited by more than one registered unit).  Same
            # `cflags_menu` as its link neighbour `quest/quest_entry.cpp`.
            # This pass writes 6 of the 19 bodies (740 B of 10784); the other 13 keep their original
            # bytes and are listed with their blockers in the unit header.
            Object(NonMatching, "quest/arenatask.cpp"),
            Object(NonMatching, "menu/menu_placeinfo.cpp"),
            Object(Matching, "menu/movie.cpp"),
            Object(NonMatching, "menu/menu_friendlist.cpp"),
            Object(NonMatching, "menu/charmake.cpp"),
            Object(NonMatching, "menu/menu_plsearch.cpp"),
            Object(Matching, "menu/sysmsg_text.cpp"),
            Object(NonMatching, "menu/menu_sysmsg.cpp"),
        ],
    },

    {
        "lib": "enemy",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
            Object(Matching, "enemy/em_eft_fx.cpp"),
            Object(NonMatching, "enemy/fn_8011D448.cpp"),
            Object(NonMatching, "enemy/em_common.cpp"),
            Object(Matching, "enemy/em_motion_update.cpp"),
            Object(Matching, "enemy/fn_80138074.cpp"),
            Object(Matching, "enemy/fn_8013ACC4.cpp"),
            Object(NonMatching, "enemy/em_kind.cpp"),
            Object(NonMatching, "enemy/enemy_control.cpp"),
            Object(NonMatching, "enemy/em001_prog.cpp"),
            Object(NonMatching, "enemy/em003_prog.cpp"),
            Object(Matching, "enemy/em008_prog.cpp"),
            Object(Matching, "enemy/em010_prog.cpp"),
            Object(Matching, "enemy/em011_prog.cpp"),
            Object(NonMatching, "enemy/em015_prog.cpp"),
            Object(Matching, "enemy/em016_prog.cpp"),
            Object(Matching, "enemy/em012_prog.cpp"),
            Object(NonMatching, "enemy/em018_prog.cpp"),
            Object(Matching, "enemy/em005_act.cpp"),
            Object(Matching, "enemy/em030_prog.cpp"),
            Object(NonMatching, "enemy/em034_prog.cpp"),
            Object(NonMatching, "enemy/em007_act.cpp"),
            Object(NonMatching, "enemy/em025_prog.cpp"),
            Object(Matching, "enemy/fn_801B7020.cpp"),
            Object(Matching, "enemy/em040_ai.cpp"),
            Object(Matching, "enemy/em006_prog.cpp"),
            Object(NonMatching, "enemy/em004_act.cpp"),
            Object(NonMatching, "enemy/em027_prog.cpp"),
            Object(NonMatching, "enemy/em033_prog.cpp"),
            Object(NonMatching, "enemy/em024_ai.cpp"),
            Object(Matching, "enemy/em035_prog.cpp"),
            Object(NonMatching, "enemy/em020_prog.cpp"),
            Object(NonMatching, "enemy/em019_ai.cpp"),
            Object(Matching, "enemy/em022_prog.cpp"),
            Object(Matching, "enemy/em009_act.cpp"),
            Object(NonMatching, "enemy/em_prog_support.cpp"),
            Object(Matching, "enemy/em_prog_tail.cpp"),
            Object(Matching, "enemy/fn_802F5138.cpp"),
            Object(Matching, "enemy/em_sub_state_prog.cpp"),
            Object(Matching, "enemy/em_act_step.cpp"),
            Object(Matching, "enemy/em_act_step_tail.cpp"),
        ],
    },

    {
        "lib": "sound",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
                        Object(NonMatching, "sound/fn_800D7F54.cpp"),
            # Registered (125 symbols / 0x6ACC bytes) and recut in phase 4: the head is folded into
            # sound/fn_800D7F54.cpp, this row is the SE request cluster's middle, then the `MHchar` model class and the job request.
            # `sound` module (src/unsplit/sound.h is the band) and C++ (the `* __FP...` / `move__6MHcharFUs` manglings).
            Object(NonMatching, "sound/se_req.cpp"),
            Object(NonMatching, "sound/mhchar.cpp"),
            Object(Matching, "sound/sound_job.cpp"),
            # Registered (the 0x800E3CBC run discovery
            # proposed).  Module from the placed link-neighbour sound/fn_800E46E8.cpp; the dump's
            # prim_init_all/set_blendmode/set_zmode name the functions, not the TU (see the file header).
            Object(NonMatching, "sound/fn_800E3CBC.cpp"),
            Object(Matching, "sound/fn_800E46E8.cpp"),
            Object(NonMatching, "sound/sound_obj.cpp"),
            Object(Matching, "sound/snd_stream_reloc.cpp"),
            Object(Matching, "sound/snd_level_tbl.cpp"),
            # Registered (a 0x800E8E60 run discovery proposed).
            # The quest/challenge sound work system: 149 functions / 0x6978 bytes.  C++ from the range's
            # own mangled symbols; no `__FILE__` string survives, so the map's stem is the file name.
            Object(Matching, "sound/fn_800E8E60.cpp"),
            Object(Matching, "sound/snd_stream_mgr.cpp"),
            Object(Matching, "sound/snd_voice_pool.cpp"),
            Object(Matching, "sound/quest_snd.cpp"),
            Object(NonMatching, "sound/snd_bank_loader.cpp"),
            # Registered (a 0x800F2A94 run discovery proposed,
            # 88 functions / 27408 B).  Same lib and same cflags as its neighbours: the range continues the
            # sound band up to the effect (eft_control) block at 0x800F6520.  Flags are this lib's
            # cflags_main.
            Object(NonMatching, "sound/fn_800F2A94.cpp"),
        ],
    },

    {
        "lib": "ef",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
            Object(Matching, "ef/eft052.cpp"),
            Object(Matching, "ef/ef_util.cpp"),
            Object(NonMatching, "ef/ef_animcurve.cpp"),
            Object(Matching, "ef/ef_creationqueue.cpp"),
            # Flags: unit header of src/ef/ef_draworder.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_draworder.cpp", extra_cflags=["-pool off"]),
            Object(Matching, "ef/ef_effect.cpp"),
            # Flags: unit header of src/ef/ef_effectsystem.cpp (`-pool off`: one `lis`/`addi` per static).
            Object(Matching, "ef/ef_effectsystem.cpp", extra_cflags=["-pool off"]),
                        Object(Matching, "ef/ef_drawstripestrategy.cpp"),
            Object(NonMatching, "ef/ef_particlemanager.cpp"),
            Object(Matching, "ef/ef_postfield.cpp"),
            Object(Matching, "ef/ef_resource.cpp"),
            Object(NonMatching, "ef/ef_drawbillboardstrategy.cpp"),
            Object(Matching, "ef/ef_drawdirectionalstrategy.cpp"),
                        Object(Matching, "ef/ef_drawpointstrategy.cpp"),
                        Object(Matching, "ef/ef_drawlinestrategy.cpp"),
                        Object(Matching, "ef/ef_drawsmoothstripestrategy.cpp"),
            # Flags: unit header of src/ef/ef_drawstrategyimpl.cpp (`-pool off`, playbook 43).
            Object(NonMatching, "ef/ef_drawstrategyimpl.cpp", extra_cflags=["-pool off"]),
            Object(Matching, "ef/ef_drawfreestrategy.cpp"),
            # Flags: unit header of src/ef/ef_torus.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_torus.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_cube.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(NonMatching, "ef/ef_cube.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_cylinder.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_cylinder.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_disc.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_disc.cpp", extra_cflags=["-pool off"]),
            Object(Matching, "ef/ef_emitterform.cpp"),
            Object(Matching, "ef/ef_emitter.cpp"),
            Object(Matching, "ef/ef_particle.cpp"),
            # Flags: unit header of src/ef/ef_emform.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_emform.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_line.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_line.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_point.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(Matching, "ef/ef_point.cpp", extra_cflags=["-pool off"]),
            # Flags: unit header of src/ef/ef_sphere.cpp (`-pool off`: one `lis`/`addi` per string).
            Object(NonMatching, "ef/ef_sphere.cpp", extra_cflags=["-pool off"]),
            Object(NonMatching, "ef/system_core.cpp"),
            # Data-only unit: src/ef/sys_tex_file_table.cpp header.
            Object(Matching, "ef/sys_tex_file_table.cpp"),
            Object(Matching, "ef/eft001.cpp"),
            Object(NonMatching, "ef/eft_res.cpp"),
            Object(Matching, "ef/effect.cpp"),
            Object(Matching, "ef/eft_model_slot.cpp"),
            Object(Matching, "ef/eft002.cpp"),
            Object(Matching, "ef/eft002_create.cpp"),
            Object(Matching, "ef/eft002_follow.cpp"),
            Object(NonMatching, "ef/fn_800FD864_fx.cpp"),
            Object(Matching, "ef/eft004_fx.cpp"),
            Object(Matching, "ef/em_effect_ctrl.cpp"),
            Object(Matching, "ef/eft007.cpp"),
            Object(Matching, "ef/eft009.cpp"),
            Object(Matching, "ef/em_hit_eft.cpp"),
            Object(NonMatching, "ef/fn_80105314.cpp"),
            Object(NonMatching, "ef/eft013_fx.cpp"),
            Object(Matching, "ef/fn_8010BDE4.cpp"),
            Object(Matching, "ef/eft016.cpp"),
            Object(NonMatching, "ef/eft018.cpp"),
            Object(Matching, "ef/eft019.cpp"),
            Object(Matching, "ef/fn_80114E34.cpp"),
            Object(Matching, "ef/eft022_fx.cpp"),
            Object(NonMatching, "ef/eft023_fx.cpp"),
            Object(Matching, "ef/fn_8011722C.c"),
            Object(Matching, "ef/fn_801173AC.cpp"),
            Object(Matching, "ef/eft026_fx.cpp"),
            Object(Matching, "ef/eft028_set.cpp"),
            Object(Matching, "ef/fn_80119C44.c"),
            Object(Matching, "ef/eft029.cpp"),
            Object(Matching, "ef/eft029_fx.cpp"),
            Object(Matching, "ef/eft030_fx.cpp"),
            Object(Matching, "ef/eft035.cpp"),
            Object(Matching, "ef/eft034.cpp"),
            Object(NonMatching, "ef/eft050.cpp"),
            Object(Matching, "ef/eft051.cpp"),
            Object(Matching, "ef/eft050_set.cpp"),
            Object(NonMatching, "ef/eft041.cpp"),
            Object(NonMatching, "ef/fn_8030681C.cpp"),
            Object(NonMatching, "ef/eft_slot.cpp"),
            Object(Matching, "ef/eft053.cpp"),
        ],
    },

    {
        "lib": "gx",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "objects": [
                        Object(Matching, "gx/fn_8009AA78.c"),
                        Object(Matching, "gx/fn_8009ACE4.c"),
        ],
    },

    {
        "lib": "auto",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "auto",
        "objects": [
        ],
    },
    {
        # The bootstrap pair, whose retail .init regions carry 16-byte zero padding between functions
        # (__start 0x300 vs 0x2E0, __ppc_eabi_init 0x64 vs 0x58 with 4-byte alignment). Same compiler and
        # version as the lib below; only the function alignment differs, so it needs its own cflags group.
        "lib": "Runtime.PPCEABI.H/init",
        "mw_version": "Wii/1.3",
        "cflags": cflags_ppceabi16,
        "progress_category": "sdk",
        "host": False,
        "objects": [
            Object(Matching, "Runtime.PPCEABI.H/TRK_interrupt_vectors.c"),
            Object(Matching, "Runtime.PPCEABI.H/TRK_interrupt_vector_stubs.c"),
            Object(Matching, "Runtime.PPCEABI.H/__start.c"),
            Object(Matching, "Runtime.PPCEABI.H/__ppc_eabi_init.cpp"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": "Wii/1.3",
        "cflags": cflags_ppceabi,
        "progress_category": "sdk",  # str | List[str]
        "objects": [
            # Phase 4 stubs: MSL/runtime candidate units with no bodies yet.
            Object(Matching, "MSL/strlen.cpp"),
            Object(Matching, "Runtime.PPCEABI.H/__va_arg.cpp"),
            Object(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(Matching, "Runtime.PPCEABI.H/CPlusLibPPC.cpp"),
            Object(Matching, "Runtime.PPCEABI.H/runtime.cpp"),
            # The MSL C library run recut by file (unit headers of src/MSL_C/*.c carry the evidence).
            # Metrowerks' Gecko exception runtime (one TU, .cp resolved as C++): see the unit header.
            Object(Matching, "Runtime.PPCEABI.H/Gecko_ExceptionPPC.cp"),
            Object(Matching, "MSL_C/GCN_Mem_Alloc.c"),
            Object(Matching, "MSL_C/alloc.cpp"),
            Object(Matching, "MSL_C/ansi_files.c"),
            Object(Matching, "MSL_C/ansi_fp.c"),
            Object(Matching, "MSL_C/file_io.c"),
            Object(Matching, "MSL_C/errno.c"),
            Object(Matching, "MSL_C/locale.c", mw_version="GC/2.7", extra_cflags=["-str reuse,nopool,readonly"]),  # string layout: unit header
            Object(Matching, "MSL_C/mbstring.c"),
            Object(NonMatching, "MSL_C/mem.c"),
            Object(Matching, "MSL_C/misc_io.c"),
            Object(Matching, "MSL_C/printf.c"),
            Object(Matching, "MSL_C/rand.c"),
            Object(Matching, "MSL_C/scanf.c"),
            Object(Matching, "MSL_C/signal.c"),
            Object(Matching, "MSL_C/string.c"),
            Object(Matching, "MSL_C/float.c"),
            Object(Matching, "MSL_C/strtold.c"),
            Object(Matching, "MSL_C/strtoul.c"),
            Object(Matching, "MSL_C/wctype.c"),
            Object(Matching, "MSL_C/wmem.c"),
            Object(Matching, "MSL_C/wprintf.c"),
            Object(Matching, "MSL_C/wstring.c"),
            Object(Matching, "MSL_C/wchar_io.c"),
            Object(Matching, "MSL_C/uart_console_io.c"),
            Object(Matching, "MSL_C/abort_exit.c"),
            Object(Matching, "MSL/mathf.cpp"),
            Object(Matching, "MSL/e_acos.cpp"),
            # Phase 4 stubs (window fg): the MSL libm (fdlibm) units after MSL_C/alloc.
            Object(Matching, "MSL/e_asin.cpp"),
            Object(Matching, "MSL/e_atan2.cpp"),
            Object(Matching, "MSL/e_fmod.cpp"),
            Object(Matching, "MSL/e_log.cpp"),
            Object(Matching, "MSL/e_log10.cpp"),
            Object(Matching, "MSL/e_pow.cpp"),
            Object(Matching, "MSL/e_rem_pio2.cpp"),
            Object(Matching, "MSL/k_cos.cpp"),
            Object(Matching, "MSL/k_rem_pio2.cpp"),
            Object(Matching, "MSL/k_sin.cpp"),
            Object(Matching, "MSL/k_tan.cpp"),
            Object(Matching, "MSL/s_atan.cpp"),
            Object(Matching, "MSL/s_ceil.cpp"),
            Object(Matching, "MSL/s_copysign.cpp"),
            Object(Matching, "MSL/s_cos.cpp"),
            Object(Matching, "MSL/s_floor.cpp"),
            Object(Matching, "MSL/s_frexp.cpp"),
            Object(Matching, "MSL/s_ldexp.cpp"),
            Object(Matching, "MSL/s_modf.cpp"),
            Object(Matching, "MSL/s_sin.cpp"),
            Object(Matching, "Runtime.PPCEABI.H/ptmf.c"),
            Object(Matching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
            # The .init runtime, in the order the retail section lays it out. memcpy.c is the provisional
            # half of MSL's __mem.o (the other half is memset.c, already at 100 %); making them one file
            # is proposed in the escalation queue - see the unit's file header comment.
            Object(Matching, "Runtime.PPCEABI.H/memcpy.c"),
            # First flip (docs/plan.md 7.6 at e6fff3fa8): the object is byte-identical, so its bytes now come from src/.
            Object(Matching, "Runtime.PPCEABI.H/memset.c"),
        ],
    },
    {
        "lib": "Camellia",
        "mw_version": "Wii/1.3",
        "cflags": cflags_camellia,
        "host": False,
        "objects": [
            # Not a match yet: 9 of the 10 functions are byte-identical, camellia_setup256 still has
            # one extra 4-byte stack slot (see the file header comment in src/Camellia/camellia.c).
            # NonMatching keeps the original bytes in the link, so the DOL hash is unaffected by it.
            Object(Matching, "Camellia/camellia.c"),
        ],
    },
    {
        "lib": "RSO",
        # GC/3.0a3, not a Wii compiler: the retail object's fn_804DAA24 is 460 B / 115 instructions
        # and the GC 3.0a3-3.0a5.2 family reproduces that opcode sequence exactly (only register
        # colours left, 99.30 %), while every installed Wii compiler (0x4201_127, 1.0RC1, 1.0a, 1.0,
        # 1.1, 1.3, 1.5, 1.6, 1.7) emits one extra `lwz` in the R_PPC_REL24 case (116 insns, 97.30 %).
        # The older GC compilers (1.0-2.7) are far worse (53-93 %), so it is specifically GC 3.0a3+.
        # 3.0a3 / 3.0a5 / 3.0a5.2 are codegen-identical on every function reconstructed so far; the
        # tiebreak is the comment version (config.yml mw_comment_version: 14 == 3.0a3's 0e byte,
        # 3.0a5.2 and the Wii compilers emit 0f) - that is a config value, not retail evidence, since
        # the DOL carries no .comment section at all.
        # Method: playbook 17 (cross-family version matrix).
        "mw_version": "GC/3.0a3",
        "cflags": cflags_rso,
        "host": False,
        "objects": [
            Object(Matching, "RSO/runtime.c"),
        ],
    },
{
        "lib": "Pl",
        # Wii/1.0 (mwcc 4.3 build 145): game code. Each unit's evidence is its file header under src/Pl/.
        "mw_version": "Wii/1.0",
        "cflags": cflags_pl,
        "progress_category": "game",
        "host": False,
        "objects": [
            Object(Matching, "Pl/fn_80230FBC.cpp"),
            Object(Matching, "Pl/fn_802373AC.cpp"),
            Object(Matching, "Pl/fn_80229ECC.cpp"),
            Object(Matching, "Pl/fn_8023C2D0.cpp"),
            Object(Matching, "Pl/fn_80241558.cpp"),
            Object(NonMatching, "Pl/player_control.cpp"),
            Object(NonMatching, "Pl/pl_act_step.cpp"),
            Object(NonMatching, "Pl/pl_coll.cpp"),
            Object(Matching, "Pl/pl_body_push.cpp"),
            Object(NonMatching, "Pl/pl_hit.cpp"),
            # Wii/1.3, not the Pl lib's 1.0: closes Get_equip_rare and fn_8027B0BC, every other row identical (unit header).
            Object(NonMatching, "Pl/pl_act.cpp", mw_version="Wii/1.3"),
            Object(Matching, "Pl/pl_act_step_data.cpp"),
            Object(Matching, "Pl/pl_act_class2.cpp"),
            Object(Matching, "Pl/pl_act_class456.cpp"),
            Object(NonMatching, "Pl/pl_motion.cpp"),
            Object(Matching, "Pl/pl_hit_sphere.cpp"),
            Object(Matching, "Pl/pl_act_class3.cpp"),
            Object(Matching, "Pl/pl_yure.cpp"),
        ],
    },
    {
        "lib": "g3d",
        "mw_version": "Wii/1.3",
        "cflags": cflags_g3d,
        "host": False,
        "objects": [
            Object(Matching, "font/dbg_drawgraph.cpp"),
            Object(NonMatching, "font/flfnt.cpp"),
            Object(Matching, "g3d/g3d_anmchr.cpp"),
            Object(Matching, "g3d/g3d_anmshp.cpp"),
            Object(Matching, "g3d/g3d_anmtexpat.cpp"),
            Object(Matching, "g3d/g3d_anmtexsrt.cpp"),
            Object(Matching, "g3d/g3d_calcmaterial.cpp"),
            Object(NonMatching, "g3d/g3d_calcview.cpp"),
            Object(Matching, "g3d/g3d_anmvis.cpp"),
            Object(Matching, "g3d/g3d_calcvtx.cpp"),
            Object(Matching, "g3d/g3d_calcworld.cpp"),
            Object(Matching, "g3d/g3d_camera.cpp"),
            Object(NonMatching, "g3d/g3d_state.cpp"),
            Object(Matching, "g3d/g3d_resvtx.cpp"),
            Object(Matching, "g3d/g3d_resanm.cpp"),
            Object(Matching, "g3d/g3d_resanmamblight.c"),
            Object(Matching, "g3d/g3d_resanmcamera.cpp"),
            Object(Matching, "g3d/g3d_resanmfog.cpp"),
            Object(Matching, "g3d/g3d_resanmlight.cpp"),
            Object(Matching, "g3d/g3d_resanmscn.cpp"),
            Object(Matching, "g3d/g3d_resfile.cpp"),
            Object(Matching, "g3d/g3d_resmat.cpp"),
            Object(Matching, "g3d/g3d_resnode.cpp"),
            Object(Matching, "g3d/g3d_resshp.cpp"),
            Object(Matching, "g3d/g3d_restev.cpp"),
            Object(Matching, "g3d/g3d_restex.cpp"),
            Object(Matching, "g3d/g3d_resanmchr.cpp"),
            Object(Matching, "g3d/g3d_resanmtexsrt.cpp"),
            Object(Matching, "g3d/g3d_xsi.cpp"),
            Object(Matching, "g3d/g3d_maya.cpp"),
            Object(Matching, "g3d/g3d_basic.cpp"),
            Object(Matching, "g3d/g3d_anmclr.cpp"),
            Object(Matching, "g3d/g3d_anmobj.cpp"),
            Object(NonMatching, "g3d/g3d_anmscn.cpp"),
            Object(Matching, "g3d/fn_8005AA28.cpp"),
            Object(Matching, "g3d/g3d_dcc.cpp"),
            Object(Matching, "g3d/g3d_draw1mat1shp.cpp"),
            Object(NonMatching, "g3d/g3d_draw.cpp"),
            Object(Matching, "g3d/g3d_fog.cpp"),
            Object(Matching, "g3d/g3d_init.cpp"),
            Object(Matching, "g3d/g3d_light.cpp"),
            Object(Matching, "g3d/g3d_obj.cpp"),
            Object(Matching, "g3d/g3d_scninline.cpp"),
            Object(Matching, "g3d/g3d_scnmdl.cpp"),
            Object(Matching, "g3d/g3d_scnmdlsmpl.cpp"),
            Object(Matching, "g3d/g3d_scnobj.cpp"),
            Object(NonMatching, "g3d/g3d_scnroot.cpp"),
            Object(Matching, "g3d/g3d_cpu.cpp"),
            Object(Matching, "g3d/g3d_gpu.cpp"),
        ],
    },
    {
        "lib": "Network",
        "mw_version": "Wii/1.3",
        "cflags": cflags_network,
        "host": False,
        "objects": [
            # Flags: unit header of src/Network/NetworkLayerPat.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/NetworkLayerPat.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkCommunity.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkCommunity.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkCommunityPat.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkCommunityPat.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkFetcherBase.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkFetcherBase.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkFileFetcher.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkFileFetcher.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkNullFetcher.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkNullFetcher.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkSocketBase.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkSocketBase.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkSocketWii.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkSocketWii.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkUniqueId.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkUniqueId.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkUnitPacket.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkUnitPacket.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/PatConnection.cpp; measurements in docs/network.md.
            Object(Matching, "Network/PatConnection.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/PatInterface.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/PatInterface.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkPool.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPool.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkWiiMediator.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/NetworkWiiMediator.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/sNetworkLibrary.cpp; measurements in docs/network.md.
            Object(Matching, "Network/sNetworkLibrary.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/sNetworkLibraryWii.cpp; measurements in docs/network.md.
            Object(Matching, "Network/sNetworkLibraryWii.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkPat.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPat.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkReflectService.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkReflectService.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto"]),
            # Flags: unit header of src/Network/NetworkSessionManager.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkSessionManager.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3"]),
            # Flags: unit header of src/Network/NetworkPeerBase.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPeerBase.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkPeerBuffer.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPeerBuffer.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkPeerUdp.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPeerUdp.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkPeerMcs.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkPeerMcs.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/network_socket_streams.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/network_socket_streams.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkResolverWii.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkResolverWii.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkSessionBase.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkSessionBase.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkSessionStable.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/NetworkSessionStable.cpp",
                   cflags=[f for f in cflags_network if f != "-O4,p"] + ["-O3", "-pool off"]),
            # Flags: unit header of src/Network/NetworkStreamSink.cpp.
            Object(Matching, "Network/NetworkStreamSink.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto", "-pool off"]),
            # Flags: unit header of src/Network/NetworkConnection.cpp.
            Object(Matching, "Network/NetworkConnection.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto", "-pool off"]),
            # Flags: unit header of src/Network/NetworkConnectionStable.cpp.
            Object(Matching, "Network/NetworkConnectionStable.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto", "-pool off"]),
            # Flags: unit header of src/Network/network_shared_data.cpp; measurements in docs/network.md.
            Object(Matching, "Network/network_shared_data.cpp"),
            # Flags: unit header of src/Network/GameSpyInterfaceThread.cpp; measurements in docs/network.md.
            Object(Matching, "Network/GameSpyInterfaceThread.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto", "-pool off"]),
            # Flags: unit header of src/Network/NetworkPeerGameSpy.cpp (the interface unit's flags).
            Object(Matching, "Network/NetworkPeerGameSpy.cpp",
                   cflags=[f for f in cflags_network if f not in ("-O4,p", "-inline auto")] + ["-O3", "-inline noauto", "-pool off"]),
        ],
    },
    {
        # The Nintendo Wi-Fi Connection (DWCi) SDK block of the retail link order: the only named
        # symbol of the block is `DWCi_Np_CPUCopyFast` (0x80507C40) and the next block up is the
        # NHTTP library (`NHTTPi_alloc`, 0x805145E8).  Each unit's evidence is its own header's RANGE line.
        "lib": "DWCi",
        "mw_version": "Wii/1.3",
        "cflags": cflags_dwc,
        "host": False,
        "objects": [
            # The DWC platform layer (.text 0x80507C40..0x80508750) and the auth interface (..0x8050A710);
            # their seam evidence is the RANGE line of src/DWCi/dwc_nonport.c.
            # dwc_error / dwc_auth_interface / dwc_nasfunc: cflags_base (-func_align 16, the retail 16-byte packing); docs/network.md.
            Object(Matching, "DWCi/dwc_base64.c", cflags=cflags_base),  # src/DWCi/dwc_base64.c header
            Object(Matching, "DWCi/dwc_error.cpp", cflags=cflags_base),
            Object(Matching, "DWCi/dwc_init.cpp", cflags=cflags_base),
            Object(Matching, "DWCi/dwc_report.cpp", cflags=cflags_base),
            Object(Matching, "DWCi/dwc_nonport.c", cflags=cflags_base),  # src/DWCi/dwc_nonport.c header
            Object(Matching, "DWCi/dwc_auth_interface.c", cflags=cflags_base),
            Object(Matching, "DWCi/dwc_nasfunc.c", cflags=cflags_base),
            Object(Matching, "DWCi/dwc_svl.c", cflags=cflags_base),  # src/DWCi/dwc_svl.c header
            Object(Matching, "DWCi/darray.c", cflags=cflags_base),  # src/DWCi/darray.c header
            Object(Matching, "DWCi/hashtable.c", cflags=cflags_base),  # src/DWCi/hashtable.c header
            Object(NonMatching, "DWCi/gsPlatform.c", cflags=cflags_base),  # src/DWCi/gsPlatform.c header
            Object(Matching, "DWCi/gsAvailable.c", cflags=cflags_base),  # src/DWCi/gsAvailable.c header
            Object(Matching, "DWCi/gt2Auth.c", cflags=cflags_base),  # src/DWCi/gt2Auth.c header
            Object(Matching, "DWCi/gt2Buffer.c", cflags=cflags_base),  # src/DWCi/gt2Buffer.c header
            Object(Matching, "DWCi/gt2Callback.c", cflags=cflags_base),  # src/DWCi/gt2Callback.c header
            Object(Matching, "DWCi/gt2Connection.c", cflags=cflags_base),  # src/DWCi/gt2Connection.c header
            Object(Matching, "DWCi/gt2Main.c", cflags=cflags_base),  # src/DWCi/gt2Main.c header
            Object(NonMatching, "DWCi/gt2Message.c", cflags=cflags_base),  # src/DWCi/gt2Message.c header
            Object(Matching, "DWCi/gt2Socket.c", cflags=cflags_base),
            Object(Matching, "DWCi/gt2Utility.c", cflags=cflags_base),
            # The DWCi band tail (.text 0x80512490..0x805145B8, 17 functions / 8488 B).  The left
            # edge is the seam the recon resolved: `tudiscover.py at 0x80512490` pins `strong x2`
            # at 0x80512490, so the registered `DWCi/gt2Utility.c` right edge was moved down from
            # 0x805124F4.  The right edge 0x805145B8 is the 16->4 byte function-packing change - the
            # DWCi/NHTTP library boundary.  `DWCi`, not NHTTP: the range calls only the DWCi
            # transport helpers and carries the GameSpy NATNEG pool.  Claims .text only.
            # `cflags_base` without the lib's `-func_align 4`: this unit's retail functions all start
            # 16-byte aligned (17/17, `gap_*` zero runs between them - unlike the 4-byte packing of the
            # rest of the lib), and with 4 our object misses the `nop` MWCC inserts to align
            # `DWCi_natNegTickIdleSockets`'s struct-copy loop (98.48 -> 100.00, the only row that moved for
            # this reason).  `-O4,p` implies `-func_align 16`.
            Object(NonMatching, "DWCi/natneg.c", cflags=cflags_base),
        ],
    },
    {
        # The Revolution SDK NHTTP (HTTP) library, `.text` 0x805145B8..0x8051B7FC (the SSL library
        # begins at 0x8051B7FC).  Registered as its own SDK lib block because it is a separate
        # prebuilt library with its own source files: the `__FILE__` pool strings name
        # `NHTTP_bgnend.c` (0x80630A28), `NHTTP_os_RVL.c` (0x80630B18) and `d_nhttp.c` (0x80630F04);
        # the other units' seams and GUESS names are in each unit's header.
        "lib": "NHTTP",
        # Compiler: GC/3.0a5.2 (the library build string 0x4199_60831); measurements in docs/network.md.
        "mw_version": "GC/3.0a5.2",
        "cflags": cflags_nhttp,
        "host": False,
        "objects": [
            Object(Matching, "NHTTP/NHTTP_bgnend.c"),
            Object(Matching, "NHTTP/NHTTP_control.c"),
            Object(Matching, "NHTTP/NHTTP_os_RVL.c"),
            Object(NonMatching, "NHTTP/NHTTP_request.c"),
            Object(Matching, "NHTTP/NHTTP_util.c"),
            Object(Matching, "NHTTP/NHTTP_thread.c"),
            Object(Matching, "NHTTP/d_nhttp.c"),
            Object(Matching, "NHTTP/NHTTP_list.c"),
        ],
    },
    {
        # The WiiConnect24 (NWC24) SDK library of the retail link order: the strongest cut in the
        # band is `NWC24IsMsgLibOpened` (0x8051D8B0) on its right edge, 0x8051E864 (a `.sdata` pool
        # run jump, the NWC24 -> SO library seam), and the band really starts at 0x8051D710, not at
        # the weak left cut 0x8051CDD0 (that one is inside the NCD/REX band: `.sbss` 0x80795894 is
        # referenced only by 0x8051C554-0x8051CCE0, and NETMemCpy/NETMemSet have no data refs at all).
        # The band is registered as the TWO original translation units its own data proves - the
        # `.data` literal "/dev/net/kd/request" is emitted twice with disjoint referrer sets
        # (0x80631178 <- 0x8051DB4C/0x8051DCEC/0x8051DF08, 0x80631200 <- 0x8051E6D4) and `-str reuse`
        # merges identical literals inside one TU.  See both unit headers for the full cut evidence.
        # Module `NWC24` from the library's own version string in the span (`.data` 0x80631128,
        # "<< RVL_SDK - NWC24 release build: Jun  9 2009 11:59:51 (0x4199_60831) >>", registered by
        # fn_8051D878 at 0x8051D878) and from the named NWC24* API; no `__FILE__` string covers the
        # range, so the files keep the map's stems under a rule-7 deferral.
        "lib": "NWC24",
        # Compiler: GC/3.0a5.2 (the library build string 0x4199_60831); measurements in docs/network.md.
        "mw_version": "GC/3.0a5.2",
        "cflags": cflags_nwc24,
        "host": False,
        "objects": [
            # The WiiConnect24 (NWC24) SDK library's two translation units, as the band's own data
            # proves: the message-library half (the MsgLib state API, the scheduler pair, the
            # script-mode/user-id requests, the version registration and the /dev/net/kd/request command
            # engine) and the device/utility half (the /dev/net/kd/* fd+ioctl wrappers with the async
            # command slot, the user-id CRC/unscramble pair, the RTC pair and the shutdown pair).  Both
            # file names are descriptive guesses marked as such in the unit headers - the image carries no
            # `__FILE__` string for the range and the runtime dump answers only zz_/fn_ placeholders.
            # The seam between them, the cut evidence and the 18 fn_XXXXXXXX symbols renamed to real
            # names are documented in the two headers and in .pi/notes/net-nwc24.md.
            Object(Matching, "NWC24/nwc24_msg.c"),  # 0x8051D710-0x8051E068
            Object(NonMatching, "NWC24/nwc24_io.c"),   # 0x8051E068-0x8051E864
            # SO/soi: same SDK build (0x4199_60831); GC/3.0a5.2 measured 19 better / 0 worse (docs/network.md).
            Object(Matching, "SO/soi.cpp"),
            Object(Matching, "SO/socket.cpp"),  # the SOCKET half of the SO band: src/SO/socket.cpp header
            # SSL/ssl and NCD/ncdsystem: same SDK build; GC/3.0a5.2 measured 5 / 5 better, 0 worse (docs/network.md).
            Object(Matching, "SSL/ssl.cpp"),
            Object(Matching, "NCD/ncdsystem.c"),
            Object(Matching, "NET/netmisc.c"),  # the RevoEX NET helpers after NCD: src/NET/netmisc.c header
        ],
    },
    {
        "lib": "OS",
        "mw_version": "Wii/1.3",
        "cflags": cflags_os,
        "host": False,
        "objects": [
            # The OS core band 0x804C1760..0x804D9B4C, cut per SDK library and source file (evidence: the RANGE line of
            # each unit header).  Per-object cflags=cflags_base (default 16-byte function alignment): all 44 units' function starts are 16-aligned in the target (.pi/notes/sdk-compiler-survey.md).
            Object(Matching, "MEM/mem_heap.c", cflags=cflags_base),
            Object(Matching, "MEM/mem_expheap.c", cflags=cflags_base),
            Object(Matching, "MEM/mem_allocator.c", cflags=cflags_base),
            Object(Matching, "MEM/mem_list.c", cflags=cflags_base),
            Object(Matching, "MIX/mix.c", cflags=cflags_base),
            Object(Matching, "MTX/mtx.c", cflags=cflags_base),
            Object(Matching, "MTX/mtxvec.c", cflags=cflags_base),
            Object(Matching, "MTX/mtx44.c", cflags=cflags_base),
            Object(Matching, "MTX/vec.c", cflags=cflags_base),
            Object(Matching, "MTX/quat.c", cflags=cflags_base),
            Object(Matching, "NAND/nand.c", cflags=cflags_base),
            Object(Matching, "NAND/NANDCore.c", cflags=cflags_base),
            Object(Matching, "NAND/NANDCheck.c", cflags=cflags_base),
            Object(Matching, "NAND/NANDLogging.c", cflags=cflags_base),
            Object(NonMatching, "OS/OS.c", cflags=cflags_base),
            Object(Matching, "OS/OSAlarm.c", cflags=cflags_base),
            Object(Matching, "OS/OSAlloc.c", cflags=cflags_base),
            Object(Matching, "OS/OSArena.c", cflags=cflags_base),
            Object(Matching, "OS/OSAudioSystem.c", cflags=cflags_base),
            Object(Matching, "OS/OSCache.c", cflags=cflags_base),
            Object(Matching, "OS/OSContext.c", cflags=cflags_base),
            Object(Matching, "OS/OSError.c", cflags=cflags_base),
            Object(Matching, "OS/OSExec.c", cflags=cflags_base),
            Object(NonMatching, "OS/OSFatal.c", cflags=cflags_base),
            Object(Matching, "OS/OSFont.c", cflags=cflags_base),
            Object(Matching, "OS/OSInterrupt.c", cflags=cflags_base),
            Object(Matching, "OS/OSLink.c", cflags=cflags_base),
            Object(Matching, "OS/OSMessage.c", cflags=cflags_base),
            Object(Matching, "OS/OSMemory.c", cflags=cflags_base),
            Object(Matching, "OS/OSMutex.c", cflags=cflags_base),
            Object(Matching, "OS/OSReboot.c", cflags=cflags_base),
            Object(Matching, "OS/OSReset.c", cflags=cflags_base),
            Object(Matching, "OS/OSRtc.c", cflags=cflags_base),
            Object(Matching, "OS/OSSync.c", cflags=cflags_base),
            Object(Matching, "OS/OSThread.c", cflags=cflags_base),
            Object(Matching, "OS/OSTime.c", cflags=cflags_base),
            Object(Matching, "OS/OSUtf.c", cflags=cflags_base),
            Object(Matching, "OS/OSIpc.c", cflags=cflags_base),
            Object(Matching, "OS/OSStateTM.c", cflags=cflags_base),
            Object(Matching, "OS/OSPlayRecord.c", cflags=cflags_base),
            Object(Matching, "OS/OSStateFlags.c", cflags=cflags_base),
            Object(Matching, "OS/OSNet.c", cflags=cflags_base),
            Object(Matching, "OS/OSNandbootInfo.c", cflags=cflags_base),
            Object(Matching, "OS/OSPlayTime.c", cflags=cflags_base),
            Object(Matching, "OS/OSLaunch.c", cflags=cflags_base),
            Object(Matching, "Runtime.PPCEABI.H/__init_user.c", cflags=cflags_base),
            Object(Matching, "PAD/PADClamp.c", cflags=cflags_base),
            Object(Matching, "PAD/pad.c", cflags=cflags_base),
            Object(Matching, "RSO/rso_notify.c"),
            # AXFX reverb run (lib OS flags, function_align 16): ranges, names and seams in the unit headers under src/AX/AXFX*.
            Object(Matching, "AX/AXFXReverbHi.c"),
            Object(Matching, "AX/AXFXReverbStd.c"),
            Object(Matching, "AX/AXFXReverbHiExp.c"),
            Object(Matching, "AX/AXFXReverbStdExp.cpp"),
            Object(Matching, "AX/AXFXChorus.cpp"),
            Object(Matching, "AX/AXFXDelay.cpp"),
            Object(Matching, "AX/AXFXHooks.cpp"),
            # Registered by the BTE-region survey (`worker/bte-survey-846f`, notes
            # `.pi/notes/bte-survey-846f.md`): `OS/PPCArch.c` (`.text` 0x804770E0..0x804772F0,
            # 22 functions / 528 B, plus its `.data` string at 0x80612CE0).  Module `OS`, lib `OS`:
            # the range is the SDK's PPCArch.c verbatim - every symbol already carries its real SDK
            # name and the roster matches the SDK file's order, so rule 7 needs no invention.  It is
            # one interior TU of the 238 KB unclaimed run 0x80475E24..0x804B17D0, whose left edge
            # (AXFXGetHooks, 0x804770D4 + 12 B pad) and right edge (fn_804772F0, not an SPR
            # accessor) are both non-PPCArch code.  Same lib block as the SDK bands above; the
            # source restores -O4,p's 16-byte function alignment with `#pragma function_align 16`
            # (every start in the range is 16-aligned).
            Object(Matching, "OS/PPCArch.c"),
            Object(Matching, "EXI/EXIBios.c", cflags=cflags_base),  # 16-aligned band, default alignment: unit header
            Object(Matching, "EXI/ProbeBarnacle.c", cflags=cflags_base),  # 16-aligned band, default alignment: unit header
            # Phase 4 stubs (window fg): SDK candidate units with no bodies yet.
            # The tan / libm wrapper / MetroTRK / AI run recut by file (unit headers carry the evidence).
            Object(Matching, "MSL/s_tan.cpp"),
            Object(Matching, "MSL/w_math.cpp"),
            Object(Matching, "MSL_C/extras.c"),
            Object(Matching, "TRK/TRKAccessFile.c"),
            Object(Matching, "TRK/gdev_cc.c"),
            Object(Matching, "TRK/CircleBuffer.c"),
            Object(Matching, "TRK/TRK_flush_cache.cpp"),
            Object(Matching, "TRK/main_TRK.c"),
            Object(Matching, "TRK/mem_TRK.c"),
            Object(Matching, "TRK/dispatch.c"),
            Object(Matching, "TRK/dolphin_trk.c", extra_cflags=["-str reuse,pool"]),  # pooled strings: unit header
            Object(Matching, "TRK/nubevent.c"),
            Object(Matching, "TRK/nubinit.c"),
            Object(Matching, "TRK/serpoll.c"),
            Object(Matching, "TRK/support.c", extra_cflags=["-str reuse,pool"]),  # pooled strings: unit header
            Object(Matching, "TRK/targcont.c"),
            Object(Matching, "TRK/msg.c"),
            Object(Matching, "TRK/msgbuf.c"),
            Object(Matching, "TRK/msghndlr.c", extra_cflags=["-str reuse,pool"]),  # pooled strings: unit header
            Object(Matching, "TRK/mslsupp.c"),
            Object(Matching, "TRK/targimpl.c", mw_version="Wii/1.0a"),
            Object(Matching, "TRK/target_options.c", mw_version="Wii/1.0a"),
            Object(Matching, "AI_SDK/ai.c", cflags=cflags_base),  # 16-aligned band, default alignment: unit header
            # The ARC archive and AX audio band 0x8046D9F0..0x80474CB0 recut per library and source file; each unit's header carries
            # its evidence.  Every function start of this band is 16-aligned: cflags_base (-O4,p default alignment), not cflags_os.
            Object(Matching, "ARC/arc.c", cflags=cflags_base),
            Object(Matching, "AX/AX.c", cflags=cflags_base),
            Object(Matching, "AX/AXAlloc.c", cflags=cflags_base),
            Object(Matching, "AX/AXAux.c", cflags=cflags_base),
            Object(Matching, "AX/AXCL.c", cflags=cflags_base),
            Object(Matching, "AX/AXOut.c", cflags=cflags_base),
            Object(Matching, "AX/AXSPB.c", cflags=cflags_base),
            Object(Matching, "AX/AXVPB.c", cflags=cflags_base),
            Object(Matching, "AX/AXProf.c", cflags=cflags_base),
            Object(NonMatching, "DSPADPCM/dspadpcm.c", cflags=cflags_base),
            Object(Matching, "BTE/gki_buffer.c", cflags=cflags_base),  # 16-aligned starts, default alignment: unit header
            # The BTE head 0x80478790..0x8047ABC4 recut per BTE source file (16-aligned starts, lib default); each unit's header carries its evidence.
            # cflags_base for the BTE head code rows (16-aligned starts): evidence on the FLAGS line of src/BTE/gki_time.c
            Object(Matching, "BTE/gki_time.c", cflags=cflags_base),
            Object(Matching, "BTE/gki_ppc.c", cflags=cflags_base),
            Object(Matching, "BTE/hcisu_h2.c", cflags=cflags_base),
            Object(Matching, "BTE/uusb_ppc.c", cflags=cflags_base),
            Object(Matching, "BTE/bta_dm_cfg.c"),
            Object(Matching, "BTE/bta_hh_cfg.c"),
            Object(Matching, "BTE/bta_sys_cfg.c"),
            Object(Matching, "BTE/bte_hcisu.c", cflags=cflags_base),
            Object(Matching, "BTE/bte_logmsg.c", cflags=cflags_base),
            Object(Matching, "BTE/bta_init.c", cflags=cflags_base),
            Object(Matching, "BTE/btu_task1.c", cflags=cflags_base),
            # The BTE bta band 0x8047ABC4..0x80480A90 recut per BTE source file; each unit's header carries its evidence.
            # GC/3.0a5.2 + cflags_nw4r: per-object scores on the FLAGS line of src/BTE/btu_hcif.c
            Object(Matching, "BTE/bd.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_sys_conn.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_sys_main.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/ptim.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/utl.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r for the bta_dm_* rows: evidence on the FLAGS line of src/BTE/bta_dm_act.c
            Object(Matching, "BTE/bta_dm_act.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_dm_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_dm_main.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_dm_pm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r for the bta_hh_* rows: evidence on the FLAGS line of src/BTE/bta_hh_main.c
            Object(Matching, "BTE/bta_hh_act.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_hh_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_hh_main.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/bta_hh_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # The BTE btm band 0x80480A90..0x8048AEE0 recut per BTE source file; each unit's header carries its evidence.
            # GC/3.0a5.2 + cflags_nw4r for btm_acl/dev/devctl/discovery: evidence on the FLAGS line of src/BTE/btm_dev.c
            Object(Matching, "BTE/btm_acl.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_dev.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_devctl.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_discovery.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r for btm_inq/main/pm/sco/sec: evidence on the FLAGS line of src/BTE/btm_pm.c
            Object(Matching, "BTE/btm_inq.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_main.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_pm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_sco.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btm_sec.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # The BTE btu/gap/hci/hid/l2c band 0x8048AEE0..0x80498FBC recut per BTE source file; each unit's header carries its evidence.
            # GC/3.0a5.2 + cflags_nw4r: per-object scores on the FLAGS line of src/BTE/btu_hcif.c
            Object(Matching, "BTE/btu_hcif.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/btu_init.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/wbt_ext.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r for the gap_*/hidd_*/hidh_* rows: evidence on the FLAGS line of src/BTE/hidd_pm.c
            Object(Matching, "BTE/gap_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/gap_conn.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/gap_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hcicmds.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hidd_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hidd_conn.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hidd_pm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hidh_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/hidh_conn.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r: l2c_csm jump tables and per-unit scores, evidence on the FLAGS line of src/BTE/l2c_utils.c
            Object(Matching, "BTE/l2c_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/l2c_csm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/l2c_link.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/l2c_main.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/l2c_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # The BTE RFCOMM/SDP tail 0x80498FBC..0x804A4AC0 recut per BTE source file; each unit's header carries its evidence.
            # GC/3.0a5.2 + cflags_nw4r: equal .text sizes and -ipa file inlining, evidence on the FLAGS line of src/BTE/port_api.c
            Object(Matching, "BTE/port_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/port_rfc.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/port_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_l2cap_if.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_mx_fsm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_port_fsm.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_port_if.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_ts_frames.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/rfc_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # GC/3.0a5.2 + cflags_nw4r: jump tables, -ipa file inlining and sizes measured per object in src/BTE/sdp_utils.c FLAGS
            Object(Matching, "BTE/sdp_api.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/sdp_db.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/sdp_discovery.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/sdp_main.c", mw_version="GC/3.0a5", cflags=cflags_nw4r),
            Object(Matching, "BTE/sdp_server.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            Object(Matching, "BTE/sdp_utils.c", mw_version="GC/3.0a3", cflags=cflags_nw4r),
            # The BTE tail 0x804A4AC0..0x804C1760 recut per SDK library; each unit's header carries its evidence.
            # Every function start of this band is 16-aligned: cflags_base (-O4,p default alignment), not cflags_os.
            Object(Matching, "DB/db.c", cflags=cflags_base),
            Object(Matching, "mh3_pad/rc_record.c", cflags=cflags_base),
            Object(Matching, "DSP/dsp.c", cflags=cflags_base),
            Object(Matching, "DSP/dsp_debug.c", cflags=cflags_base),
            Object(Matching, "DSP/dsp_task.c", cflags=cflags_base),
            Object(Matching, "DVD/dvdfs.c", cflags=cflags_base),
            Object(Matching, "DVD/dvd.c", cflags=cflags_base),
            Object(Matching, "DVD/dvdqueue.c", cflags=cflags_base),
            Object(Matching, "DVD/dvderror.c", cflags=cflags_base),
            Object(Matching, "DVD/dvdidutils.c", cflags=cflags_base),
            Object(Matching, "DVD/dvdFatal.c", cflags=cflags_base),
            Object(Matching, "DVD/dvddevice.c", cflags=cflags_base),
            Object(Matching, "DVD/dvd_broadway.c", cflags=cflags_base),
            Object(NonMatching, "ENC/enc.c", cflags=cflags_base),
            Object(Matching, "ESP/esp.c", cflags=cflags_base),
            Object(Matching, "EUART/EUART.c", cflags=cflags_base),
            Object(Matching, "FS/fs.c", cflags=cflags_base),  # 16-aligned band, default alignment: unit header
            Object(Matching, "RVLGX/GXInit.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXFifo.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXAttr.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXMisc.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXGeometry.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXFrameBuf.c", cflags=cflags_base),
            # -fp_contract off: fmuls+fadds evidence on the FLAGS line of src/RVLGX/GXLight.c
            Object(Matching, "RVLGX/GXLight.c", cflags=cflags_base, extra_cflags=["-fp_contract off"]),
            Object(Matching, "RVLGX/GXTexture.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXBump.c", cflags=cflags_base, mw_version="Wii/1.0"),
            Object(Matching, "RVLGX/GXTev.c", cflags=cflags_base),
            Object(Matching, "RVLGX/GXPixel.c", cflags=cflags_base),
            # -fp_contract off: fmuls+fadds evidence on the FLAGS line of src/RVLGX/GXTransform.c
            Object(Matching, "RVLGX/GXTransform.c", cflags=cflags_base, extra_cflags=["-fp_contract off"]),
            Object(Matching, "RVLGX/GXPerf.c", cflags=cflags_base),
            Object(Matching, "IPC/ipcMain.c", cflags=cflags_base),
            Object(Matching, "IPC/ipcclt.c", cflags=cflags_base),
            Object(Matching, "IPC/memory.c", cflags=cflags_base),
            Object(Matching, "IPC/ipcProfile.c", cflags=cflags_base),
            # -fp_contract off: fused-op evidence on the FLAGS line of src/KPAD/kpad.c
            Object(Matching, "KPAD/kpad.c", cflags=cflags_base, extra_cflags=["-fp_contract off"]),
            # The SC / SEQ / SI / SYN / THP band 0x804DB050..0x804E45B0 recut per library and source file (unit headers carry the
            # evidence); its function starts are 16-aligned, so cflags_base.  The 4-packed head 0x804DAE40..0x804DB050 is RSO/runtime.c.
            Object(Matching, "SC/SCSystemConfig.c", cflags=cflags_base),
            Object(Matching, "SC/SCApi.c", cflags=cflags_base),
            Object(Matching, "SC/SCProductInfo.c", cflags=cflags_base),
            Object(Matching, "SEQ/seq.c", cflags=cflags_base),
            Object(Matching, "SI/SIBios.c", cflags=cflags_base),
            Object(Matching, "SI/SISamplingRate.c", cflags=cflags_base),
            Object(Matching, "SYN/syn.c", cflags=cflags_base),
            Object(Matching, "SYN/synenv.c", cflags=cflags_base),
            Object(Matching, "SYN/synvoice.c", cflags=cflags_base),
            Object(NonMatching, "SYN/synpitch.c", cflags=cflags_base),
            Object(NonMatching, "THP/THPDec.c", cflags=cflags_base),
            # Flags: cflags_base (-O4,p, 16-byte function alignment): 298 of 301 starts in 0x804E45B0..0x80500770 are 16-aligned
            # (WENC is 4-aligned, stays on cflags_os); evidence in the unit headers of src/WPAD/wpad.cpp and .pi/notes/sdk-compiler-survey.md.
            Object(Matching, "TPL/tpl.cpp", cflags=cflags_base),
            Object(Matching, "USB/usb.cpp", cflags=cflags_base),
            Object(Matching, "VI/vi.cpp", cflags=cflags_base),
            Object(Matching, "VI/i2c.cpp", cflags=cflags_base),
            Object(Matching, "VI/vi3in1.cpp", cflags=cflags_base),
            # GC/3.0a5.2: WENCGetEncodeData matches only with this compiler; evidence on the FLAGS line of src/WENC/wenc.cpp
            Object(Matching, "WENC/wenc.cpp", mw_version="GC/3.0a5.2"),
            Object(NonMatching, "WPAD/wpad.cpp", cflags=cflags_base),
            # -fp_contract off: fused-op evidence on the FLAGS line of src/WPAD/WPADHIDParser.cpp
            Object(Matching, "WPAD/WPADHIDParser.cpp", cflags=cflags_base, extra_cflags=["-fp_contract off"]),
            Object(Matching, "WPAD/WPADEncrypt.cpp", cflags=cflags_base),
            # -fp_contract off: fused-op evidence on the FLAGS line of src/WPAD/WPADClamp.cpp
            Object(Matching, "WPAD/WPADClamp.cpp", cflags=cflags_base, extra_cflags=["-fp_contract off"]),
            Object(Matching, "WPAD/WPADMem.cpp", cflags=cflags_base),
            Object(Matching, "WPAD/debug_msg.cpp", cflags=cflags_base),
            Object(NonMatching, "WUD/wud.cpp", cflags=cflags_base),
            Object(Matching, "WUD/WUDHidHost.cpp", cflags=cflags_base),
            Object(Matching, "WUD/debug_msg.cpp", cflags=cflags_base),
            # The VF / DB-EXI2 / PMIC / KPR / HID / KBD band 0x80521340..0x8052A040 recut per library (unit headers carry the evidence).
            # Only 0x80522334..0x80522E00 is packed at 4 bytes (cflags_os); every other function start is 16-aligned (cflags_base).
            Object(NonMatching, "VF/vf.cpp", cflags=cflags_base),
            # GC/3.0a3 for exi2_comm: evidence on the FLAGS line of src/TRK/exi2_comm.c
            Object(Matching, "TRK/exi2_comm.c", mw_version="GC/3.0a3"),
            Object(NonMatching, "PMIC/pmic.c", cflags=cflags_base),
            Object(Matching, "KPR/kpr.c", cflags=cflags_base),
            Object(NonMatching, "HID/hid.c", cflags=cflags_base),
            Object(Matching, "KBD/kbd.c", cflags=cflags_base),
            # Wii/1.3 + cflags_base, not the homebutton band's GC/3.0a5.2: evidence on the FLAGS line of src/KBD/kbd_region_us.c.
            Object(Matching, "KBD/kbd_region_us.c", cflags=cflags_base),
        ],
    },
    {
        # nw4r units built with the GC compiler: docs/nw4r.md "The nw4r units".
        "lib": "nw4r",
        "mw_version": "GC/3.0a5.2",
        "cflags": cflags_nw4r,
        "host": False,
        "objects": [
            Object(Matching, "nw4r/db_console.cpp"),
            Object(Matching, "nw4r/db_assert.cpp"),
            Object(Matching, "nw4r/math_arithmetic.cpp"),
            Object(Matching, "nw4r/math_triangular.cpp"),
            Object(Matching, "nw4r/math_types.cpp"),
            Object(Matching, "nw4r/math_geometry.cpp"),
            Object(Matching, "nw4r/ut_list.cpp"),
            Object(Matching, "nw4r/ut_LinkList.cpp"),
            Object(Matching, "nw4r/ut_binaryFileFormat.cpp"),
            Object(Matching, "nw4r/ut_CharStrmReader.cpp"),
            Object(Matching, "nw4r/ut_TagProcessorBase.cpp"),
            Object(Matching, "nw4r/ut_LockedCache.cpp"),
            Object(Matching, "nw4r/ut_Font.cpp"),
            Object(Matching, "nw4r/ut_ResFontBase.cpp"),
            Object(Matching, "nw4r/ut_ResFont.cpp"),
            Object(Matching, "nw4r/ut_CharWriter.cpp"),
            Object(Matching, "nw4r/ut_TextWriterBase.cpp"),
            Object(Matching, "nw4r/fn_8050661C.cpp"),
        ],
    },
    {
        "lib": "lobby",
        "mw_version": "Wii/1.3",
        "cflags": cflags_lobby,
        "host": False,
        "objects": [
            Object(Matching, "lobby/lobby_scene.c"),
            Object(NonMatching, "lobby/fn_801E0ADC.cpp"),
            Object(NonMatching, "lobby/fn_801E7530.cpp"),
            Object(NonMatching, "lobby/lb_pane_ui.cpp"),
            Object(NonMatching, "lobby/lb_npc.cpp"),
            Object(NonMatching, "lobby/fn_80212810.cpp"),
            Object(NonMatching, "lobby/fn_80219260.cpp"),
            Object(NonMatching, "lobby/lb_menu_scratch.cpp"),
            Object(Matching, "lobby/lb_menu_pos_tbl.cpp"),
            Object(NonMatching, "lobby/lb_equip_page.cpp"),
            Object(Matching, "ef/eft036.cpp"),
            Object(Matching, "lobby/lb_unlock.cpp"),
            Object(Matching, "ef/eft038.cpp"),
            Object(Matching, "enemy/em023_prog.cpp"),
            Object(Matching, "lobby/lb_barter.cpp"),
            Object(NonMatching, "lobby/fn_8030121C.cpp"),
            Object(Matching, "ef/eft_em_tint.cpp"),
            Object(NonMatching, "lobby/lb_companion_ui.cpp"),
            Object(NonMatching, "lobby/lb_screen_step.cpp"),
            Object(Matching, "lobby/lb_menu_page.cpp"),
            Object(NonMatching, "lobby/lb_quest_board.cpp"),
            Object(Matching, "lobby/lb_note_talk.cpp"),
            Object(NonMatching, "lobby/lb_quest_ui.cpp"),
            Object(NonMatching, "lobby/lb_quest_screen.cpp"),
        ],
    },
    {
        # The game root file (main.cpp). New lib because nothing registered is a game-root file.
        #
        # Flags, measured on the batch-2 source with the real command line (all numbers are that unit's
        # per-symbol match, before -> after):
        #   -O4,p -> -O3            main 71.12 -> 96.70, fn_8003FC64 65.62 -> 99.58,
        #                           change_widemode_req__FUc 58.00 -> 100.00, fn_8003F58C 79.78 -> 90.81
        #   -inline auto -> noauto   fn_8003F52C and fn_8003F564 74.00 -> 100.00 (retail keeps the out-of-line
        #                           call to fn_8003F554), change_widemode_req_default__Fv 21.18 -> 100.00
        #                           `-inline off` instead costs fn_8003F940 0.98 points (99.02): it turns
        #                           retail's inlined aggregate GXRenderModeObj copy into a call to the
        #                           implicit copy-assignment operator; `noauto` keeps that one inlined while
        #                           still refusing the auto inlines above
        #   no -func_align needed   with -O3 the functions pack on 4 B boundaries as the target does; -O4,p
        #                           implies -func_align 16 and would need a 4-byte override
        #   -use_lmw_stmw           absent from this 4448 B range in the target (no lmw/stmw)
        "lib": "main",
        "mw_version": "Wii/1.3",
        "cflags": cflags_main,
        "progress_category": "game",
        "host": False,
        "objects": [
            Object(Matching, "main.cpp"),
            # The C++ allocation group right after main.cpp (operator new/delete over main.cpp's heap). Same
            # lib because it is the same module and the same measured flags; its retail file name is not
            # evidenced - the unit is defined by its extab group (see the file header comment).
            Object(Matching, "sys_mem.cpp"),
            Object(Matching, "fn_80040598.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `800408A8` - the game-root
            # pad / mode file (initKPAD/shutdownKPAD/setWpadCallback, get_ControlType/get_rcSwitch_*,
            # GameModeExec/VsGameModeExec/ArenaSelExec, disp_beta, setSoftresetFlag).  Its original source
            # file name is evidenced by the `__FILE__` string `mh3_pad.cpp` (0x80580EF0) that its own
            # `fn_80041AA4` assert references; same lib and flags as the game-root system files beside it.
            Object(NonMatching, "mh3_pad.cpp"),
            Object(Matching, "pad_connect.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `80047398` - the character
            # face/skin TPL render unit (117 functions / 0x5610 B, 0x80047398..0x8004C9A0).  Game-root
            # band: the link neighbour `mh3_pad.cpp` ends at 0x80047398 and this unit's link neighbours
            # are the `main` lib's root files, so it takes their lib and flags.  The `face_tex` name is a GUESS -
            # no `__FILE__` string and no runtime-dump name exists for the range (see the file header).
            Object(NonMatching, "face_tex.cpp"),
            Object(NonMatching, "userdata_item.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `8004CAD8` - the game-root
            # draw/gallery band (drawshape_exec, write/read_wpad_memory, gallery_open, set_mydata2vs, the
            # nw4r-math wrappers).  Same lib and flags as the game-root system files beside it
            # (cflags_main); the `userdata_util` name comes from the code - no `__FILE__`
            # string exists for the range (the `draw_shape.cpp` string at 0x8058178C belongs to the next unit)
            # and the runtime dump carries only `zz_` placeholders (see the file header).
            Object(NonMatching, "userdata_util.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `80059550` - the game-root
            # system-message / save-create callback unit (0x80059550..0x8005AA28, 12 functions).  Game-root
            # band: its link neighbours are the `main` lib's root files and it is driven by the game-root
            # task registrar `fn_80046D34`, so it takes their lib and flags (cflags_main).  No `__FILE__`
            # string or runtime-dump name exists for the range; the file is named after its task body
            # `strap_task` (a GUESS, owner-approved 2026-12-25; see the file header).
            Object(NonMatching, "strap_task.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `800D45AC` - the
            # resource/"work" manager (RESmemAlloc/RESmemFree/pull_res_mem/push_res_mem, ckResourceName,
            # nwAddResource/nwDelResource, nwWorkInitialize/nwMoveStart/nwMoveEnd).  Same lib and flags as
            # the game-root system files beside it (cflags_main matches the sound/ef neighbours too).
            Object(NonMatching, "nw_resource.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `8004C9A0` - the user-data
            # equipment-slot selector (0x8004C9A0..0x8004CAD8), the inverse of the adjacent
            # `userdata_util` clear routine; same game-root band, lib and flags as the files above.
            Object(Matching, "equip_record_wear.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `80054C64` - the 2D
            # shape/texture draw layer.  Evidence class 1: every `nw4r::db::Panic` assert reachable from
            # the range passes the bare source name "draw_shape.cpp" (.data 0x8058178C), referenced
            # nowhere else in the image.  Same lib and flags as the game-root system files beside it
            # (cflags_main); the proposal covers only part of the TU - the drawshape_* half lives in the
            # previous proposal - see the file header.
            Object(NonMatching, "draw_shape.cpp"),
            Object(NonMatching, "draw_shape_arm.cpp"),
            # Registered once, at its final home (docs/plan.md, Recorded matching decisions): proposal `80056F24` - the screen
            # fade / filter / glare band (fade_set/fade_reset/get_fade_stat, GlareFilter_on,
            # filter_reset, setFilterPrio, the FIFO writers and the GX setup bodies), 59 symbols /
            # 0x262C bytes.  Same lib and flags as the game-root system files beside it (cflags_main);
            # the `screen_filter` name is a GUESS - the range carries no `__FILE__` string (its
            # data refs are only the `.sdata2` float pool, the fade table and the two `.bss` blocks) and
            # the runtime dump answers only `FUN_`/`zz_` placeholders (see the file header).
            Object(NonMatching, "screen_filter.cpp"),
            # Flags: unit header of src/Network/network_pat_control.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/network_pat_control.cpp"),
            # Flags: unit header of src/Network/net_session_close.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/net_session_close.cpp"),
            # Flags: unit header of src/Network/NetworkSessionManagerPat.cpp; measurements in docs/network.md.
            Object(NonMatching, "Network/NetworkSessionManagerPat.cpp"),
            # Flags: unit header of src/Network/NetworkLayer.cpp; measurements in docs/network.md.
            Object(Matching, "Network/NetworkLayer.cpp", extra_cflags=["-pool off"]),
            # The tiHKBManager software keyboard and its layout engine, in link order; evidence in each unit header.
            # GC/3.0a5.2 + cflags_hkb: evidence on the FLAGS line of src/homebutton/hbm_kb_event.cpp.
            Object(Matching, "homebutton/hkb_pane.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_group.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_layout.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_picture.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_textbox.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_window.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_bounding.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hkb_material.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_texmap.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_drawinfo.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_animation.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_resource_accessor.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_arc_resource_accessor.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hkb_keyboard.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hkb_cellphone.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_text_panel.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_kb_widget.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_kb_list.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_kb_child.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_anim_record.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_value.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hbm_hermite.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_cellphone_keys.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_sign_keys.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hkb_qwerty_keys.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_kb_event.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hbm_kb_cursor.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/gui.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(Matching, "homebutton/hbm_gui_draw.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/tiHKBManager.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
            Object(NonMatching, "homebutton/hkb_widget_tail.cpp", mw_version="GC/3.0a5.2", cflags=cflags_hkb),
        ],
    },
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [

    ProgressCategory("auto", "Auto (bulk attribution)"),    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]


def warn_if_original_missing() -> None:
    """Warn loudly when this tree has no original DOL, so `build.ninja` will be a stub (#9).

    `generate_build` emits the per-unit compile edges, the link edges and the real default target only
    when `build/<version>/config.json` exists. That file is produced by `dtk dol split`, which reads the
    `object:` DOL named in `config.yml`. A fresh git worktree has no `orig/` (it is gitignored), so
    `configure.py` there silently writes a `build.ninja` whose default target is the split edge and which
    has no way to compile a unit - measured 2026-09-2x, several workers read that stub as a configure bug
    and hand-copied the DOL. Name the problem and the fix instead of writing a build file that cannot build.
    """
    try:
        text = open(config.config_path, encoding="utf-8", errors="replace").read()
    except OSError:
        return
    m = re.search(r"^\s*object:\s*(\S+)\s*$", text, re.M)
    if m is None or os.path.exists(m.group(1)):
        return
    print(
        "WARNING: %s is missing, so this tree cannot split: build.ninja will carry no per-unit\n"
        "  rules (no `build ...: mwcc` edges, only the split edge), so `ninja` cannot build a unit\n"
        "  object and the score is never measured.\n"
        "  A fresh worktree has no `orig/` because it is gitignored; seed it from MAIN before\n"
        "  configuring - copy or link `orig/RMHE08/**` in - then re-run `python configure.py`."
        % m.group(1),
        file=sys.stderr,
    )


if args.mode == "configure":
    # #9: a worktree without orig/ would get a stub build.ninja - warn loudly rather than write it silently
    warn_if_original_missing()
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
