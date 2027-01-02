/*
 * Network/network_pat_control.cpp - the network pat-control unit: the work-record / PatCamellia band (the PatCamellia
 *   wrapper over the retail Camellia cipher, the work record's arena vectors, slot table and message pool) and the
 *   pat-control band (server/city/room select, friend and community lists, the terms and file-fetch steps) that the
 *   per-frame `updateNetworkPatControl` state machine drives through the `net_ctrl_wk` work record.
 * RANGE. .text 0x80423E74-0x80432104 (225 functions; the pat-control band starts at 0x80429B94); .ctors 0x8056F3C0-
 *   0x8056F3C4, .rodata 0x80571EA0-0x80572240 (`pat_ca_cert`, read only by `updateNetworkPatControl`), .data
 *   0x80603750-0x80603D70 (the two dispatch jump tables 0x80603750/0x806037F4, the alloc-failure strings 0x80603888, the
 *   message layout's `text_tag_names`/`text_color_index_table`/`text_font_size_table`), .bss 0x806D3670-0x806E1770,
 *   .sdata 0x807939A0-0x80793A10, .sbss 0x80794CE8-0x80794D08, .sdata2 0x8079C888-0x8079C8A8, extab, extabindex.
 * FLAGS. The game-root `cflags_main` (Wii/1.3, -O3, -inline noauto, -Cpp_exceptions on); file-scope `#pragma peephole
 *   off`, evidenced per function (removing it lowers 55 functions, e.g. `collectEvents`, `copyPeerList`, `setTextSize`,
 *   and raises none; above `PatCryptSetKey` it also raises band-1 rows such as `resetNetSlots` and `PatCryptDecrypt`);
 *   file-scope `#pragma optimization_level 4` (raises `importLayerPeers`, `layoutTextRuns`, `resetArenaVectors`,
 *   `layerReflectCallback`; `setupArenaVectors` alone keeps level 3, 93.5 at level 4) and `#pragma pool_data off`
 *   (`__sinit` addresses each global by name, retail's shape, where the pool gives one `...bss.0` base);
 *   `updateNetworkPatControl` alone under a scoped `opt_common_subs off` + `opt_loop_invariants off` +
 *   `opt_optimizecontrolflow off` (keeps every nested `switch` a compare tree, retail's shape) + `opt_strength_reduction
 *   off` (measured; `global_optimizer off` also keeps the trees but adds a frame pointer); `getUtf8CharLength` alone
 *   under a scoped `opt_rebuildconditionals off` (its split trail-byte tests are otherwise if-converted to
 *   `subfc`/`subfe`/`andc`).
 * NAMES. The file name follows the Pat vocabulary the band calls (`getPatsObject`, `getNetworkSessionManagerPat`,
 *   `getNetworkLayerPat`): no `__FILE__` string and only `zz_` dump names cover the range (`PatCryptDecrypt` and
 *   `setErrorHappened` are the dump's).  `updateNetworkPatControl`, `isCityMode` (mode byte 3, set when the control
 *   enters state 0x19), NetCtrlWk's fields and the record types are GUESSes from use and offsets; about 150 callee and
 *   record names are GUESSes from the caller's use, marked in `unsplit/Network.h`, `Network/NetworkWiiMediator.h`,
 *   `Network/NetworkLayerPat.h`, `Network/NetworkSessionManager.h` and `Network/network_pat_control.h`.  GUESSes from
 *   the bodies: `allocPoolEntry`/`freePoolEntry`, `allocArenaBlock`, `setArenaBlockValue`, `resetSlotTable`,
 *   `findSlotByOwner`, `resetPeerTable`, `findFreePeerEvent`, `refreshFriendList`, `updatePeerCardBlock`,
 *   `updateFriendTransferModes`, `saveLayerId`/`readLayerIdChange`/`classifyLayerIdChange`, `net_peer_join_stamp`,
 *   `net_arena_base`, the idle-check fields (`refreshServerScreen` raises error 23 after 36000 unchanged frames) and
 *   the layer stack `layer_stack_0x6220`/`layer_depth_0x6240`, the error-record accessors and the ENC wrappers
 *   (`getErrorRecord613c`, `netUtf8ToUtf16` ...), `sendUserProfilePart`, `sendUserPosition`, `readFriendCards`,
 *   `readCommunityMemberCards`, `checkLayerEntry`, `NetFriendCard`, `NetServerConfig`, `NetSrvList`.
 *   GUESS: `updateMessagePool` (0x80425790, the per-frame message and command pump).
 *   GUESS: `updatePeerCardBlock` (0x80427868, a peer's card update).
 *   GUESS: `importLayerPeers` (0x80427C00, the peer table rebuilt from the layer's members).
 *   GUESS: `getCommunityRecord` (0x804281C4), `NetCommandPool`, `NetServerRows`, the helpers `stepLayerEntryCheck`
 *   and `sendFirstChatEntry` (inline pieces of `updateMessagePool`), `NetPeerCardMessage`.
 *   GUESS from the bodies and callers: `resetArenaVectors` (0x80424308, `resetSlotTable`'s arena re-point),
 *   `freeArenaBlock` (0x8042448C, the inverse of `allocArenaBlock`), `resetIdleFrames` (0x80426D10, zeroes the idle
 *   counter; `menu/menu_sysmsg.cpp` calls it), `submitUserProfile` (0x80427630, a `blr` stub `enemy/em020_prog.cpp`
 *   calls with the profile `buildNetUserProfile` just filled), `getSelfName` (0x80427634, `name_0x7368`),
 *   `getMessageEntry` (0x8042767C, a 0x120-byte message slot), `isNetCityMode` (0x804276D8, `isCityMode` behind the
 *   layer check; unsigned, the lobby's `== 1` is `cmplwi`), `getMessageTableState`/`clearMessageTableState`
 *   (0x80428208/0x80428218, `msg_state_0xC300`), `pat_crypt_key_table` (.bss 0x806D3670, the Camellia key schedule
 *   `PatCryptSetKey` fills), `net_slot_initial_value` (.sdata2 0x8079C888, 10.0f, `resetSlotTable`'s seed).
 *   `isReadyCountOne` and `resetFailureState` (a `blr` stub) keep names that say only what the body does.
 * FLAGS. `#pragma opt_common_subs off` scoped to updateMessagePool (94.103 to 94.147, same size).
 * RESIDUALS. The map row `__arraydtor$9639` (0x80431D80, 0x1C) is the compiler's array destructor for
 *   `net_profile_table`, named with this source's own counter: a change to the declarations this unit sees renumbers
 *   it, and the row then stops pairing until the map follows (`nm` on the object prints the live name).
 *   `NetCtrlWk`'s constructor/destructor call the community lists' members out of line (declared in
 *   `Network/NetworkCommunityPat.h`, defined inline by `Network/NetworkCommunityPat.cpp`); the empty constructor and
 *   destructor bodies are complete (MWCC emits the member work).
 *  - `updateMessagePool`: retail's control flow is irreducible (a layer entry's steps 3 and 4 jump back into step 1's
 *    `checkLayerEntry` dispatch, step 6 into step 2's success block; the two loops cross), so step 1's dispatch is a
 *    second copy of the `stepLayerEntryCheck` inline (42 instructions); step 2's two failure paths now join at
 *    one `freePoolEntry` call, as in retail (8 B removed). The success path exits after freeing the entry (which
 *    clears its state), avoiding the redundant step checks; score improves to 94.5472%, 0x164C B. Step 6's re-entry is a
 *    re-dispatch (`state = 7; continue;`: `li`, and `cmplwi 7`/`beq`/`b` in the dispatch where retail has `cmplwi 2`/
 *    `bne`), and the loop it forms is reducible, so the backend `loop-code-motion` pass (dump 09) hoists
 *    `addis r15,r18,1` to its preheader and shifts the pool loop's constant colours (retail's back edges make the region
 *    irreducible, so retail has no preheader there; no `#pragma opt_*` gates that pass, dump 09 hoists with `opt_loop_invariants off`);
 *    `opt_propagation off` still improves the function; restoring the default lifetimes pass after sharing the
 *    failure tail improves 94.3292% to 94.4637% at the same 0x1648 size. Sharing one check copy with step 1 through a second re-dispatch
 *    state measures lower (the dispatch grows and the check moves past commands 0x17/0x18); the rest is colouring:
 *    retail colours `i`/`work`/`entry`/`command` into r31..r28 before the ten loop-hoisted constants, ours colours
 *    the constants first (the mwcc-debugger dump: the eighteen callee-saved candidates form a clique at degree 29 = K,
 *    the allocator force-pushes the cheapest node (the constant 5, r14 in both) and colours the rest in descending
 *    virtual-register order, so retail's four locals were numbered above the loop-code-motion temporaries, which no
 *    declaration order of a named local reaches; `register` changes nothing).
 *  - `updateNetworkPatControl`: retail's case 0x1F (after 0x3 and 0xD) branches back into the 0x19..0x1E body and step
 *    0x64 of case 0x7 back into step 0; both are re-dispatches of the sub-state switch (a `for (;;)` over it on the
 *    local `sub_state`), so the reducible loop lets the backend `loop-code-motion` pass (dump 09) hoist the jump table
 *    base, a 0 and the 0x3C delay out of the dispatch (retail re-enters by `b` and has no loop); keeping the case
 *    0x7 loop inside the case also hoists a 0 and `addis` there, and the 0x1F block placed before the body
 *    (fallthrough) or the body copied after it (inline helper) measures lower. The function is 0x2C60 B against retail's 0x2C68 B.
 *    The remaining differences include those hoisted constants, the `++` steps of case 0x1F (retail stores 1, 2, 0x20 with `li`;
 *    the constant stores measure lower) and the callee-saved colouring that follows them. Fresh compiler dumps
 *    show the loop-code-motion pass hoisting the jump-table high half and zero (r139 and r1141), then allocating
 *    these before the named locals. Declaration order reaches r28 for pressed, while dialog stays r25 against r30.
 *  - Layout checks the initial tag once, then all paths loop over glyphs or return. The initial zero
 *    still splits across r0 and r30, the glyph copy compares two registers and the newline width
 *    lacks the mask before subtraction. The 932-byte layout routine scores 98.67%.
 *  - `importLayerPeers`: colouring only (size 740 as retail): the work pointer and imported id still differ.
 *    Separate output and import-index locals raise the score from 98.76 to 99.14; regsim's exact plan still needs
 *    the compiler-generated work-pointer load to be a separate local.
 *  - `updatePeerCardBlock`: colouring and one induction class (size 920 as retail): retail's second id copy carries
 *    the `sprintf`/`postChatLogLine` ids and the primary the `strcmp`s, ours the reverse. A separate hunter-card
 *    loop index and message-local declaration raise the score from 98.83 to 99.02.
 *  - `initNetworkPatControl`: one value in r0 where retail
 *    uses r3 (an inline accessor, `0 < field`, `>= 1`, `!(field <= 0)`, a shared `count` local for the load and the
 *    query result: no change; reading through `net_ctrl_wk` costs 10 B; every scoped optimizer pragma, even
 *    `global_optimizer off`, leaves it, so it is the back end's choice);
 *  - `getSelectedServerTypeName` (closed): the flags and type words are one 64-bit type number,
 *    `NetSrvRec::type_wide_0x38`, so the zero test is the `or` of both words, loaded high word first.
 *  - flip blockers: `.data` is 0x5E0 against the 0x620 claim (tables the open rows own; retail's `.data` also carries `language_group_table` and `pat_server_host`); retail keeps
 *    `netNullQuery`, `netNullHook`, `netUtf8ToUtf16` force-active (`.comment`), ours lets the linker strip them;
 *  - data: the `.rodata` certificate is byte-identical after linking (the split object holds a relocation at +0x244, the
 *    DER bytes 8014CB40 read as a pointer); our object also emits its own `.sdata`/`.sdata2` pool entries (`@NNNN` where
 *    the target names `lbl_8079C898`/`lbl_8079C890`/`lbl_807939C4`/`SPACE_STR`).
 * SHAPES. `NetCtrlWk` (0xC4A8 B, the `.bss` instance `net_ctrl_work`) is the `net_ctrl_wk` singleton; only it is under
 *   `#pragma pack(1)` (the peer-event run at the odd offset +0x7996).  The Pat layers are the virtual classes of
 *   `Network/NetworkLayerPat.h`/`Network/NetworkCommunityPat.h` (slots declared, never defined: no table emitted).
 *  - `lb_entry_flags_clear` and `lb_quest_board_reset` come from the leaf headers `lobby/lb_entry_flags_clear.h`/
 *    `lobby/lb_quest_board_reset.h` (their owner headers clash with `unsplit/lobby.h`);
 *  - server-index scans are loops (MWCC unrolls them to the target shape); `(dst++)->assign(src++)` gives
 *    `copyPeerList`'s pointer-increment order; `ai_npc_reaction_forward()` takes no argument (r3 is the caller's
 *    leftover);
 *  - `drawTextRuns` switches on `bit + 1` (bit n carries tag n + 1) with the cases in retail's order; the glyph copy in
 *    `layoutTextRuns` keeps retail's `extsb` through a `(s32)` cast; `exportNetworkSave` copies the save byte with one;
 *  - `NetworkLayerIdExportTo` is called after an unused `getNetworkLayerPat` (retail evaluates the layer object first);
 *  - the placement `new` of the friend list in `initWorkRecord` (its EH frame). The timeout pointer
 *    puts the high address adjustment before the zero load at +0x3B4;
 *  - a server type's index is `type - 1LL` (retail's `li r0,-1` + `addc`); the friend-card readers keep the status
 *    and settings words in locals (retail reads each once) and walk the record and its session with their own
 *    pointers; `checkLayerEntry` reaches the rank ranges and filters through a `NetServerConfig` pointer and the
 *    servers through a `NetSrvList` pointer, as retail forms both bases up front;
 *  - local declaration order and the order of a `for` header's increments colour the loop registers (searched per
 *    row: `copyFriendList`, `copyRoomViews`/`copyCityViews`/`copyCityListViews` increment in reverse order of their
 *    pointers, `importLayerPeers` clears the list and peer records through pointers set (and stepped) before its
 *    counter, the card readers and the transfer-mode updaters give each later loop its own counter (`lobbySlot`,
 *    `peerSlot`, `playerSlot`) and `readCommunityMemberCards` its member count (`members`), and `resetMessagePool`
 *    declares its friend pointer at function scope, in the order `regsim` reproduces, `listServers`, `collectEvents`, `PatCryptEncrypt`/`PatCryptDecrypt`, the card readers);
 *  - array-indexed bodies where retail re-derives each address (`hasFriendDetail`'s friend table, the invite checks,
 *    `submitSlotRequest`'s unrolled four-slot loop, `printTextRuns`'s `*text++` copy); `allocPoolEntry`/`freePoolEntry`
 *    work on the `NetCommandPool` view; `findFreePeerEvent` scans `events_0x7996` by its kind byte;
 *  - redundant narrowing casts keep retail's explicit masks under `peephole off`: `postEntry*`'s `(u8)flags`,
 *    `layoutTextRuns`'s `(u16)width`; `get_server_type_name` writes its range test as `index < 0 || 4 <= index`;
 *  - a backward branch into another case's code is a re-dispatch: `updateNetworkPatControl`'s sub-state switch sits in a
 *    `for (;;)` on the local `sub_state`; case 0x1F sets it to 0x19 and `continue`s, and step 0x64 of case 0x7
 *    `continue`s with it unchanged (step 0 is stored first); case 0x1F advances its steps and its sub-state with `++`
 *    (0->1->2, 0x1F->0x20: with `li` stores those constants are hoisted too and the colours shift);
 *  - `updateNetworkPatControl` is compiled under its scoped pragmas (FLAGS; retail re-derives addresses ours would
 *    share), its `dialog->timer_0x128` increments are plain `++` (a copy-and-add keeps an `extsh`), case 0xB computes
 *    the page start once for the count loop and `listServers`, and case 0xA1 dispatches its one step through a `switch`;
 *  - MWCC shares an address between two uses only when both expressions have the same type: the chat text is read
 *    through the `chars_0x035` view for the log and `text_0x035` for the mediator,. In layerReflectCallback, formatNetId and the log share the
 *    writable id buffer. Reacquiring the const peer for importNetId restores the addi at +0x2C8. Declaring
 *    joined, peerName and id in that order puts the name in r30 and the peer in r31 as in retail.
 *    The invite resets walk a pointer and the
 *    invite list is indexed. The failed invite-list reset has a scoped index, which gives the unrolled pointer
 *    and index retail's r4 and r5, respectively;
 *  - `drawTextRuns` halves the centred pen as `/ 2.0f` (MWCC's `fmuls` then keeps the difference first);
 *    `stepFileDownloads` adds `(group * 15 + 6)` to the fetch index as one term (retail loads the index first);
 *  - `can_enter_server` takes the hunter rank as `u16` (the caller narrows it at the call, after the type's copy);
 *    `updateNetworkPatControl`'s case 0xC walks the server list through a pointer formed at the case's entry;
 *  - `updateNetworkPatControl`'s case 0x21 is the inline `sendFirstInviteEntry`: its first scan's `return` is
 *    retail's branch from the in-flight test straight to `updateFriendTransferModes`;
 *  - `updateMessagePool` uses separate event and arena-message counters before the command pool. This improves
 *    register allocation without changing the 5712-byte extent (retail 5504).
 *  - `updateMessagePool` command 0x16 reads the state block and the profile into locals before the check (retail's
 *    call order; two call arguments are evaluated last first);
 *  - `updateMessagePool`: steps 2..6 are a `for (;;)` over `switch ((u32)state)`: step 2's failures, then (falling
 *    through) its success block as the re-entry state 7, then (falling through) the `default:` chain, where steps 3
 *    and 4 share one check in a `do { } while (0)` whose exits fall to the step 5 and 6 tests (inert there: the record
 *    is at step 2, 3 or 4 or freed) and step 6 re-enters with `state = 7; continue;`;
 *    the chat scan and send live in the inline `sendFirstChatEntry` (its `return` is retail's branch past the send
 *    loop; `command` is passed by reference so the dead `command = 0xF/0x12` stores stay, `command` being live into
 *    the pool loop through step 6's re-entry); the row copy of command 1 counts with the pool's own `i` and walks a
 *    `NetSrvRec*` (retail's `b` to the pool loop's bottom test and the hoisted 4/5); the city/room `strcpy` sources
 *    index a list pointer taken first; `entry` is initialised before `i` in the pool loop header;
 *  - `updateMessagePool` compares `isMoviePlaying()` through `(u32)` (retail's `cmplwi`); `submitSlotRequest` takes
 *    its ids non-`const` (the item stores may alias them, so each id is reloaded for its store, retail's shape);
 *  - `copyCommunityViews` takes `first` as `s32` (the lobby passes `page * 8` with no `extsh`, and an `s16`
 *    parameter costs an `extsh` here); its loop advances `views`, `community`, `copied`, `index` in that order;
 *  - `checkLayerEntry` compares `wanted` against `now` for the server and the reverse for the city and room, and
 *    indexes the rank range in each bound test (retail reads the hunter rank before forming the range address);
 *    `readCommunityMemberCards` steps the community table pointer to the selected record (`community += index`) before taking the member run (+0x11C member offset kept);
 *  - `NetPeerRec::assign` returns `*this` (retail keeps r3/r4 live through the blob copy); `requestEnterCity` takes
 *    the city list's address and indexes it (retail folds the entries' +4 into each field offset);
 *  - `initNetworkLibrary` is handed `PatLibraryParams` cast to the owner's `sNetworkLibraryInitParam` (one 0x2C block
 *    read two ways: this unit names the allocator/game words, the owner keeps `gameInfo[8]`; folding them is a rule-1
 *    item).
 * SHAPES. In case 0x20, the retail call to lb_quest_board_reset does not prepare r3 or r4. The callee
 *   reads neither register as an argument. Removing both arguments eliminates two li instructions
 *   (98.79486 to 98.86488 in objdiff, with the other 224 function scores unchanged).
 * SHAPES. loadPeerCard steps `profile` from the profile table base with `+=` (the `&table[index]` spelling swaps r3/r5).
 * SHAPES. importLayerPeers reads the new peer's id for `importNetId` and the listed copy through `imported`, a
 *   `const NetPeerRec*` taken after the name `strcpy`, so `formatNetId` gets its own address as in retail (98.30 to
 *   98.76, size 736 to 740). updatePeerCardBlock passes the peer name to `postChatLogLine` as
 *   `(const char*)&...name_0x0A`, which drops the extra name induction copy (97.91 to 98.83, size 928 to 920).
 * FLAGS. For layoutTextRuns the inner scan plus opt_propagation off keeps the trailing tag checks and
 *   entry branch. opt_dead_assignments off removes the extra mask after the width decrement (936 to 932 B).
 * SHAPES. updateNetworkPatControl declares work, pressed, held, menu, dialog and sub_state in that order and
 *   assigns work, menu, dialog, pressed and held in load order. This keeps the menu load ahead of the dialog
 *   load and restores retail's r28 for pressed (98.86488 -> 98.93174%, still 11360 B).
 */

#include "Network/network_pat_control.h"
#include "Network/NetworkSessionManager.h"   /* NetworkSessionManagerPat - the class the band dispatches through */
#include "Runtime.PPCEABI.H/memset.h"            /* memset, owner Runtime.PPCEABI.H/memset.c (rule 2) */
#include "unsplit/Runtime.PPCEABI.H.h"           /* strcpy - unowned MSL helper (rule 2's unsplit gap) */
#include "font/flfnt.h"                           /* flfntStrLen, owner font/flfnt.cpp (rule 2) */
#include "hud/cockpit.h"                          /* setCockpitTransferMode - owner hud/cockpit.cpp */
#include "ENC/enc.h"
#include "enemy/em020_ai.h"
#include "enemy/em_pop.h"                          /* matchesFileVersion, owner enemy/em_pop.cpp (rule 2) */
#include "face_tex.h"                          /* decodePlayerCard, owner face_tex.cpp (rule 2) */
#include "Network/NetworkCommunityPat.h"
#include "Network/NetworkUniqueId.h"
#include "Network/NetworkWiiMediator.h"
#include "sound/fn_800E46E8.h"
#include "sound/fn_800D7F54.h"
#include "menu/menu_message.h"
#include "menu/get_pop_dat_ptr.h"
#include "ai/fn_802D44F4.h"
#include "unsplit/Network.h"
#include "Network/NetworkSessionManagerPat.h"
#include "Network/PatInterface.h"       /* getGameTime / the Pat setters - owner Network/PatInterface.cpp */
#include "unsplit/lobby.h"
#include "lobby/lb_entry_flags_clear.h"          /* lb_entry_flags_clear, owner lobby/lb_companion_ui.cpp (rule 2) */
#include "lobby/lb_quest_board_reset.h"          /* lb_quest_board_reset, owner lobby/lb_quest_board.cpp (rule 2) */
#include "unsplit/unknown.h"
#include "userdata_util.h"
#include "quest/quest_entry.h"                     /* get_userdata (declared there for its consumers) */
#include "ef/fn_800CDB2C.h"
#include "Network/NetworkPeerBase.h"
#include "Network/net_session_close.h"   /* the session-close helpers - owner Network/net_session_close.cpp */
#include "mh3_pad.h"                     /* setSoftresetFlag - owner mh3_pad.cpp */
#include "sys_mem.h"                     /* operator new - owner sys_mem.cpp */

#include "Network/sNetworkLibraryWii.h"   /* sNetworkLibraryInitParam (the Pat holder family is in Network/NetworkPat.h) */
#include "Network/NetworkWiiMediator.h"   /* the mediator's terms and transfer-state setters - owner Network/NetworkWiiMediator.cpp */
#include "MEM/mem_allocator.h"
#include "MEM/mem_expheap.h"       /* the expandable-heap API - owner MEM/mem_expheap.c */
#include "NAND/nand.h"                 /* OSReport - owner NAND/nand.c */
#include "pad_connect.h"               /* game_mutex - owner pad_connect.cpp */
#include "ef/system_core.h"            /* work_mem_alloc / setTransferDisplayState - owner ef/system_core.cpp */
#include "sound/snd_stream_reloc.h"    /* clearReverbWorkArea / setStreamTransferMode - owner sound/snd_stream_reloc.cpp */
#include "lobby/lb_menu_pos_tbl.h"     /* syncItemListClock - owner lobby/lb_menu_pos_tbl.cpp */
#include "g3d/g3d_anmscn.h"            /* the placement operator delete - owner g3d/g3d_anmscn.cpp */
#include "g3d/g3d_scninline.h" /* the scene inline copies, placement new (rule 2) */
#include "ef/fn_800CDB2C.h"               /* GameMode_ck - declared by its former owner's header */
#include "enemy/em020_ai.h"                /* getInstance_ - owner enemy/em020_ai.cpp */
#include "enemy/lobby_state_block.h"   /* lobby_state_block - owner enemy/em020_prog.cpp (its leaf header) */
#include "lobby/lobby_hunter_cards.h"   /* lobby_hunter_cards - owner lobby/lb_companion_ui.cpp (its leaf header) */
#include "enemy/postChatLogLine.h"   /* postChatLogLine - owner enemy/em_prog_support.cpp (its leaf header) */
#include "userdata_item.h"   /* applyNetUserProfile */
#include "enemy/em020_prog.h"   /* net_layer_error_message */
#include "sound/snd_stream_reloc.h"   /* pushReverbSamples, advanceReverbClock */
#include "main.h"                      /* get_ScreenSize, check_change_widemode_flag */
#include "font/flfnt.h"                 /* flfntGetPosX - owner font/flfnt.cpp */



#ifdef __cplusplus
extern "C" {
#endif

/* The paged 16-byte PatCamellia context handed out by PatCryptEncrypt/PatCryptDecrypt.  The header is a
 * big-endian u16 length in the first two bytes; the payload follows it, one 16-byte Camellia block at a
 * time, each block chained into the next by the 4-byte rotation the two functions share. */
typedef struct PatCryptBuf {
    /* +0x00 */ u8 bytes_0x00[16];
} PatCryptBuf; /* size: 0x10 */

/*
 * Wrapper over Camellia_DecryptBlock's key schedule: build the 256-bit PatCamellia key schedule from
 * `rawKey`.  A tail call, so the retail body is a bare `b Camellia_Ekeygen`.
 */

/* The peer record layer command 6 delivers when a player joins: the address object, the name and the
 * peer's 0x100-byte profile.  size: 0x13C */
typedef struct NetLayerPeerJoin {
    /* +0x00 */ NetworkUniqueId id_0x00;
    /* +0x20 */ char name_0x20[0x1C];
    /* +0x3C */ u8 profile_0x3C[0x100];
} NetLayerPeerJoin; /* size: 0x13C */

/* The peer position layer command 14 delivers: the peer's id, its position, the message kind, a halfword and
 * four packed bytes.  size: 0x38 */
typedef struct NetLayerPeerPosition {
    /* +0x00 */ NetworkUniqueId id_0x00;
    /* +0x20 */ f32 pos_0x20[3];
    /* +0x2C */ s32 kind_0x2C;
    /* +0x30 */ u32 value_0x30;
    /* +0x34 */ u32 packed_0x34;
} NetLayerPeerPosition; /* size: 0x38 */

/* The 0x38-byte position message layer command 14 builds in an arena block.  size: 0x38 */
typedef struct NetPositionMessage {
    /* +0x00 */ u8 kind_0x00;
    /* +0x01 */ u8 valid_0x01;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ char id_text_0x04[0x20];
    /* +0x24 */ f32 pos_0x24[3];
    /* +0x30 */ u16 value_0x30;
    /* +0x32 */ u8 bytes_0x32[4];
    /* +0x36 */ u8 pad_0x36[0x2];
} NetPositionMessage; /* size: 0x38 */

/* The raw block layer command 17 delivers: a type word (1), a kind byte (9), the source and its size.
 * size: 0x36 (approximate) */
typedef struct NetLayerBlockUpdate {
    /* +0x00 */ NetworkUniqueId id_0x00;
    /* +0x20 */ u32 type_0x20;
    /* +0x24 */ u8 pad_0x24[0x4];
    /* +0x28 */ u8 kind_0x28;
    /* +0x29 */ u8 pad_0x29[0x7];
    /* +0x30 */ const u8* data_0x30;
    /* +0x34 */ u16 size_0x34;
} NetLayerBlockUpdate; /* size: 0x36 (approximate) */

/* The stream record layer command 39 delivers (handed to the sound side whole) and the word at +0x2F4.
 * size: 0x2F8 (approximate) */
typedef struct NetLayerStreamRecord {
    /* +0x000 */ u8 bytes_0x000[0x2F4];
    /* +0x2F4 */ u32 value_0x2F4;
} NetLayerStreamRecord; /* size: 0x2F8 (approximate) */

/* The Camellia key schedule `PatCryptSetKey` fills (`.bss` 0x806D3670). */
PatCamelliaKey pat_crypt_key_table;


#pragma peephole off
#pragma optimization_level 4
#pragma pool_data off
void PatCryptSetKey(const u8* rawKey)
{
    Camellia_Ekeygen(0x100, rawKey, pat_crypt_key_table);
}

/* Encrypts `*len` bytes of `buf` in place behind a big-endian length header (a 4-byte rotation of the 16-byte
 * working buffer, then one Camellia block per full buffer) and returns the framed length in `*len`. */
s32 PatCryptEncrypt(u8* buf, u16* len)
{
    u8 hdr[4];
    u8 blk[16];
    u8 in[16];
    u16 n;
    int j;
    int i;
    int rem;

    if (buf == 0 || len == 0 || (n = *len) == 0) {
        return 0;
    }
    memset(hdr, 0, 4);
    hdr[0] = (*len >> 8) & 0xFF;
    hdr[1] = (u8)*len;
    memcpy(blk, hdr, 4);
    j = 4;
    memcpy(in, buf, (n < 16) ? n : 16);
    i = 0;
    for (;;) {
        blk[j % 16] = in[i % 16];
        j++;
        i++;
        if ((j % 16) == 0) {
            Camellia_EncryptBlock(0x100, blk, pat_crypt_key_table, blk);
            memcpy(&buf[j - 16], blk, 16);
            if (n <= i) {
                break;
            }
        }
        if ((i % 16) == 0) {
            rem = n - i;
            if (((rem < 16) ? rem : 16) > 0) {
                memcpy(in, buf + i, (rem < 16) ? rem : 16);
            }
        }
    }
    *len = (u16)j;
    return 0;
}

/* The inverse of `PatCryptEncrypt`: 0x80000000 for a length that is not whole 16-byte blocks, else decrypts the framed
 * buffer in place and rewrites `*len` with the payload length the header carries. */
s32 PatCryptDecrypt(u8* buf, u16* len)
{
    u8 hdr[4];
    u8 blk[16];
    s32 n;
    int j;
    int i;

    if (buf == 0 || len == 0 || *len == 0) {
        return 0;
    }
    if (((s32)*len % 16) != 0) {
        return (s32)0x80000000;
    }
    memcpy(blk, buf, 16);
    Camellia_DecryptBlock(0x100, blk, pat_crypt_key_table, blk);
    memcpy(hdr, blk, 4);
    n = (u16)((hdr[0] << 8) | hdr[1]);
    j = 4;
    i = 0;
    while (j < (s32)*len && i < n) {
        if (i < n) {
            buf[i] = blk[j % 16];
        }
        j++;
        i++;
        if ((j % 16) == 0) {
            memcpy(blk, buf + j, 16);
            Camellia_DecryptBlock(0x100, blk, pat_crypt_key_table, blk);
        }
    }
    *len = (u16)i;
    return 0;
}

/*
 * Point the record's three parallel 64-entry arrays at the shared 0x400-block arena, allocating the
 * arena on first use: arrA[k] gets the k-th 0x400 block, arrB/arrC are cleared.
 */
#pragma push
#pragma optimization_level 3
void setupArenaVectors(NetCtrlWk* work)
{
    u32 k;
    u8* base;

    if (net_arena_base == 0) {
        net_arena_base = new u8[0x10000];
    }
    base = net_arena_base;
    for (k = 0; k < 64; k++) {
        work->arrA_0x7A98[k] = (u32*)(base + k * 0x400);
        work->arrB_0x7B98[k] = 0;
        work->arrC_0x7C98[k] = 0;
    }
}
#pragma pop

/*
 * The same arena re-point, without the allocation: used to rebuild the arrays for a record whose arena
 * already exists (the record reset path).
 */
void resetArenaVectors(NetCtrlWk* work)
{
    u32 k;
    u8* base;

    if ((base = net_arena_base) != 0) {
        for (k = 0; k < 64; k++) {
            work->arrA_0x7A98[k] = (u32*)(base + k * 0x400);
            work->arrB_0x7B98[k] = 0;
            work->arrC_0x7C98[k] = 0;
        }
    }
}

/*
 * Hand out the first free arena block: mark its arrC slot used and return the block pointer (arrA),
 * or NULL when all 64 are taken.
 */
u32* allocArenaBlock(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;

    for (i = 0; i < 0x40; i++) {
        if (work->arrC_0x7C98[i] == 0) {
            work->arrC_0x7C98[i] = 1;
            return work->arrA_0x7A98[i];
        }
    }
    return 0;
}

/*
 * Release the arena block `block`: clear its arrB value and mark its arrC slot free.
 */
void freeArenaBlock(u32 block)
{
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;

    for (i = 0; i < 0x40; i++) {
        if (work->arrA_0x7A98[i] == (u32*)block) {
            work->arrB_0x7B98[i] = 0;
            work->arrC_0x7C98[i] = 0;
            return;
        }
    }
}

/*
 * Store `value` in the arrB side of the entry that owns `block`.
 */
void setArenaBlockValue(u32 block, u32 value)
{
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;

    for (i = 0; i < 0x40; i++) {
        if (work->arrA_0x7A98[i] == (u32*)block) {
            work->arrB_0x7B98[i] = value;
            return;
        }
    }
}

/*
 * Clear the arrB/arrC sides of all 64 entries of `work`.
 */
void resetNetSlots(NetCtrlWk* work)
{
    u32 i;

    for (i = 0; i < 0x40; i++) {
        work->arrB_0x7B98[i] = 0;
        work->arrC_0x7C98[i] = 0;
    }
}

/*
 * Reset the 100-record slot table: every slot's state byte goes to 0, then slot 0 is made live and the
 * record's slot list is pointed at it, with the two float members and the mode word seeded.
 */
void resetSlotTable(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;
    f32 initial;

    for (i = 0; i < 100; i++) {
        work->slots_0x3ED4[i].state_0x00 = 0;
    }
    work->slots_0x3ED4[0].state_0x00 = 1;
    work->slot_list_0x3ED0 = &work->slots_0x3ED4[0];
    initial = net_slot_initial_value;
    work->slot_list_0x3ED0->valueA_0x3C = initial;
    work->slot_list_0x3ED0->valueB_0x40 = initial;
    work->slot_list_0x3ED0->mode_0x54 = 1;
    resetArenaVectors(work);
}

/*
 * Find the live slot whose owner pointer is `owner`, or NULL when none is.
 */
NetSlot* findSlotByOwner(void* owner)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetSlot* slot = work->slots_0x3ED4;
    u32 i;

    for (i = 0; i < 100; i++, slot++) {
        if (slot->state_0x00 != 0 && (void*)&slot->rec_0x04 == owner) {
            return slot;
        }
    }
    return 0;
}

/* The layer's reflect callback: records the result word (and a failure's error triple), follows the layer's state (the
 * stack, peers, positions, chat, servers, invites) and reports through the caller's result byte. */
/* untyped: caller-owned payload - each layer command delivers its own record */
s32 layerReflectCallback(u32 command, s32 result, s32 count, void* data)
{
    s32 i;
    const NetPeerRec* joined;
    char* peerName;
    char* id;
    NetCtrlWk* work = net_ctrl_wk;

    if (result < 0 && data != NULL) {
        work->net_error_0x134 = *(NetErrorTriple*)data;
    }
    switch (command) {
    case 1:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->error_0x058 = result;
            setErrorCode(4);
        } else {
            work->layer_stack_0x6220[0] = 1;
            work->layer_depth_0x6240 = 1;
            work->layer_results_0x6244[command] = 1;
        }
        resetSlotTable();
        work->peer_count_0x62E8 = 1;
        break;
    case 2:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 40:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            net_layer_error_message = getNetErrorMessageId();
        } else {
            work->layer_results_0x6244[command] = 1;
        }
        work->field_0xC498 = 1;
        break;
    case 3:
        work->error_0x058 = result;
        if (work->net_error_0x134.code_0x0 == 0x80000004) {
            setErrorCode(-1);
        } else {
            setErrorCode(4);
        }
        break;
    case 4:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->sub_error_0xC259 = -1;
        } else {
            work->layer_depth_0x6240--;
            work->layer_stack_0x6220[work->layer_depth_0x6240] = 0;
            work->layer_results_0x6244[command] = 1;
            work->layer_state_0x064--;
            resetSlotTable();
            resetPeerTable();
            work->peer_count_0x62E8 = 1;
            work->flag_0x068 = 0;
            work->flag_0x069 = 0;
            work->flag_0x82C4 = 0;
            work->flag_0x82C5 = 0;
            work->flag_0x82C7 = 0;
        }
        break;
    case 5:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->sub_error_0xC259 = -1;
            if (data != NULL && *(s32*)data != 0) {
                work->flag_0x069 = 0;
            }
            net_layer_error_message = getNetErrorMessageId();
        } else {
            work->layer_stack_0x6220[work->layer_depth_0x6240] = *(s32*)data;
            work->layer_depth_0x6240++;
            work->layer_results_0x6244[command] = 1;
            work->layer_state_0x064++;
            resetSlotTable();
            work->peer_count_0x62E8 = 1;
            work->flag_0x068 = 0;
            work->flag_0x069 = 0;
            work->flag_0x82C4 = 0;
            work->flag_0x82C5 = 0;
            work->flag_0x82C7 = 0;
            net_peer_join_stamp = frame_counter;
        }
        break;
    case 6:
        if (result >= 0 && work->layer_state_0x064 == 2) {
            s32 slot;

            work->peer_count_0x62E8++;
            slot = findFreePeerSlot((const NetworkUniqueId*)data);
            if (slot > 0) {
                NetPeerEvent* event;
                char line[0x80];

                id = work->peers_0x7488[slot].id_0x00.text_0x00;
                formatNetId(id, (const NetworkUniqueId*)data);
                peerName = work->peers_0x7488[slot].name_0x0A.text_0x00;
                strcpy(peerName, ((NetLayerPeerJoin*)data)->name_0x20);
                joined = &work->peers_0x7488[slot];
                importNetId(&work->peer_addresses_0x7908[slot], &joined->id_0x00);
                memcpy(&work->peers_0x7488[slot].blob_0x20, ((NetLayerPeerJoin*)data)->profile_0x3C, 0x100);
                applyNetUserProfile((const u8*)&work->peers_0x7488[slot].blob_0x20);
                postMediatorRecord(getInstance(), work->peers_0x7488[slot].blob_0x20.record_0x9C);
                work->used_0x7988[slot] = 1;
                work->peer_total_0x7994 = work->peer_count_0x62E8;
                event = findFreePeerEvent();
                if (event != NULL) {
                    event->kind_0x0 = 1;
                    event->action_0x1 = 1;
                    event->slot_0x2 = slot;
                    event->total_0x3 = work->peer_total_0x7994;
                }
                if (net_peer_join_stamp != frame_counter && (GameMode_ck() != 1 || get_option_cfg(26) != 1) &&
                    strcmp(joined->id_0x00.text_0x00, work->name_0x7368) != 0) {
                    if (get_option_cfg(12) == 0) {
                        sprintf(line, MH3GetErrorString2(37), peerName);
                    } else {
                        sprintf(line, MH3GetErrorString2(37), id);
                    }
                    postChatLogLine(1, 0, 0xFFFFF0, line, id, peerName);
                }
            }
        }
        break;
    case 7:
        if (result >= 0 && work->layer_state_0x064 == 2) {
            s32 slot;

            work->peer_count_0x62E8--;
            slot = findPeerSlot((const NetworkUniqueId*)data);
            if (slot > 0) {
                NetPeerEvent* event;

                if (GameMode_ck() != 1 || get_option_cfg(26) != 1) {
                    if (strcmp(work->peers_0x7488[slot].id_0x00.text_0x00, work->name_0x7368) != 0) {
                        char line[0x80];

                        if (get_option_cfg(12) == 0) {
                            sprintf(line, MH3GetErrorString2(38), work->peers_0x7488[slot].name_0x0A.text_0x00);
                        } else {
                            sprintf(line, MH3GetErrorString2(38), work->peers_0x7488[slot].id_0x00.text_0x00);
                        }
                        postChatLogLine(1, 0, 0xFFFFF0, line, (char*)&work->peers_0x7488[slot].id_0x00,
                                    work->peers_0x7488[slot].name_0x0A.text_0x00);
                    }
                }
                work->peers_0x7488[slot].id_0x00.text_0x00[0] = 0;
                work->peers_0x7488[slot].name_0x0A.text_0x00[0] = 0;
                work->used_0x7988[slot] = 0;
                work->peer_total_0x7994 = work->peer_count_0x62E8;
                event = findFreePeerEvent();
                if (event != NULL) {
                    event->kind_0x0 = 1;
                    event->action_0x1 = 2;
                    event->slot_0x2 = slot;
                    event->total_0x3 = work->peer_total_0x7994;
                }
            }
        }
        break;
    case 8:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            memcpy(work->layer_block_0x1A68, data, sizeof(work->layer_block_0x1A68));
        }
        break;
    case 9:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            work->flag_0x068 = 1;
        }
        break;
    case 10:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            work->flag_0x069 = 1;
        }
        break;
    case 11:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            work->friends_0x1ADC.count_0x000 = *(s32*)data;
        }
        break;
    case 13:
        if (result >= 0) {
            NetSlot* slot = findSlotByOwner(data);

            if (slot != NULL) {
                memcpy(&slot->mode_0x54, &((NetLayerPeerPosition*)data)->pos_0x20[0], 4);
            }
        }
        break;
    case 14:
        if (result >= 0 && findPeerIndex((const NetworkUniqueId*)data) > 0) {
            NetPositionMessage* message = (NetPositionMessage*)allocArenaBlock();

            if (message != NULL) {
                NetLayerPeerPosition* position = (NetLayerPeerPosition*)data;

                memset(message, 0, sizeof(NetPositionMessage));
                message->kind_0x00 = position->kind_0x2C;
                message->valid_0x01 = 1;
                formatNetId(message->id_text_0x04, &position->id_0x00);
                message->pos_0x24[0] = position->pos_0x20[0];
                message->pos_0x24[1] = position->pos_0x20[1];
                message->pos_0x24[2] = position->pos_0x20[2];
                message->value_0x30 = position->value_0x30;
                message->bytes_0x32[0] = (position->packed_0x34 >> 8) & 0xFF;
                message->bytes_0x32[1] = position->packed_0x34;
                message->bytes_0x32[2] = position->packed_0x34 >> 24;
                message->bytes_0x32[3] = (position->packed_0x34 >> 16) & 0xFF;
            }
        }
        break;
    case 15:
        if (result >= 0) {
            s32 member = findPeerIndex((const NetworkUniqueId*)data);

            if (member == 0) {
                char id_text[0x14];

                formatNetId(id_text, &((NetSessionChatRecord*)data)->sender_0x000);
                postMediatorRecord(getInstance(), ((NetSessionChatRecord*)data)->text_0x035);
                postChatLogLine(1, member, ((NetSessionChatRecord*)data)->color_0x238,
                            ((NetSessionChatRecord*)data)->chars_0x035, id_text,
                            ((NetSessionChatRecord*)data)->name_0x020);
            } else if (work->layer_state_0x064 == 1) {
                char id_text[0x14];

                formatNetId(id_text, &((NetSessionChatRecord*)data)->sender_0x000);
                postMediatorRecord(getInstance(), ((NetSessionChatRecord*)data)->text_0x035);
                postChatLogLine(1, member, ((NetSessionChatRecord*)data)->color_0x238,
                            ((NetSessionChatRecord*)data)->chars_0x035, id_text,
                            ((NetSessionChatRecord*)data)->name_0x020);
            }
        }
        {
            NetCtrlEntry* entry = work->entries_0x7CD8;

            for (i = 0; i < 16; i++, entry++) {
                if (entry->in_use_0x00 == 2) {
                    entry->in_use_0x00 = 0;
                    break;
                }
            }
        }
        break;
    case 16:
        if (work->flag_0xC48A != 1 && result >= 0 &&
            (get_option_cfg(26) != 1 || work->sub_state_0x017 != 0x21 ||
             ((NetSessionChatRecord*)data)->color_0x238 == 0xFFFF50FF)) {
            s32 member = findPeerIndex((const NetworkUniqueId*)data);

            if (member > 0 || (((NetSessionChatRecord*)data)->color_0x238 & 0xF) == 0) {
                char id_text[0x14];
                s32 color;

                formatNetId(id_text, &((NetSessionChatRecord*)data)->sender_0x000);
                postMediatorRecord(getInstance(), ((NetSessionChatRecord*)data)->text_0x035);
                color = ((NetSessionChatRecord*)data)->color_0x238;
                if (isServerSelectState() == 1 && ((NetSessionChatRecord*)data)->color_0x238 == 0xF0F0F0FF) {
                    color = 0x56FF56FF;
                }
                postChatLogLine(1, member, color, ((NetSessionChatRecord*)data)->chars_0x035, id_text,
                            ((NetSessionChatRecord*)data)->name_0x020);
            } else if (work->layer_state_0x064 == 1) {
                char id_text[0x14];

                formatNetId(id_text, &((NetSessionChatRecord*)data)->sender_0x000);
                postMediatorRecord(getInstance(), ((NetSessionChatRecord*)data)->text_0x035);
                postChatLogLine(1, member, ((NetSessionChatRecord*)data)->color_0x238,
                            ((NetSessionChatRecord*)data)->chars_0x035, id_text,
                            ((NetSessionChatRecord*)data)->name_0x020);
            }
        }
        break;
    case 17:
        if (result >= 0 && findPeerIndex((const NetworkUniqueId*)data) > 0 && ((NetLayerBlockUpdate*)data)->type_0x20 == 1 &&
            ((NetLayerBlockUpdate*)data)->kind_0x28 == 9) {
            u32* block = allocArenaBlock();

            if (block != NULL) {
                memcpy(block, ((NetLayerBlockUpdate*)data)->data_0x30, ((NetLayerBlockUpdate*)data)->size_0x34);
                setArenaBlockValue((u32)block, ((NetLayerBlockUpdate*)data)->size_0x34);
            }
        }
        break;
    case 18:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            memcpy(&work->server_list_0x660, data, sizeof(NetSrvList));
        }
        break;
    case 19:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            if (work->net_error_0x134.code_0x0 == 0x80060036) {
                work->sub_error_0xC259 = 8;
            } else {
                work->sub_error_0xC259 = 6;
            }
        } else {
            work->layer_results_0x6244[command] = 1;
            work->layer_depth_0x6240 = 1;
        }
        resetSlotTable();
        work->peer_count_0x62E8 = 1;
        break;
    case 25:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            if (work->result_0xC290 != NULL) {
                *work->result_0xC290 = -1;
            }
        } else {
            work->layer_results_0x6244[command] = 1;
            if (work->result_0xC290 != NULL) {
                *work->result_0xC290 = 1;
            }
        }
        break;
    case 26:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            if (work->result_0xC290 != NULL) {
                *work->result_0xC290 = -1;
            }
        } else {
            work->layer_results_0x6244[command] = 1;
            if (work->result_0xC290 != NULL) {
                *work->result_0xC290 = 1;
            }
            if (work->flag_0xC480 == 1) {
                refreshFriendList();
                work->flag_0xC480 = 0;
            }
        }
        break;
    case 27:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->sub_error_0xC259 = -1;
            net_layer_error_message = getNetErrorMessageId();
        } else {
            work->layer_results_0x6244[command] = 1;
            work->layer_depth_0x6240 = 1;
            resetSlotTable();
            work->peer_count_0x62E8 = 1;
        }
        break;
    case 28:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->sub_error_0xC259 = -1;
        } else {
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 36:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->sub_error_0xC259 = -1;
        } else {
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 37:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            if (*(s32*)data == work->link_id_0xC0C0) {
                work->flag_0xC0BD = 0;
            }
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 31:
    case 32:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            u8 index = ((NetInviteEntry*)data)->index_0x20;

            if (index != 0) {
                NetInviteRec* invite = &work->invites_0xBF3C[index - 1];

                formatNetId(invite->id_text_0x00, &((NetInviteEntry*)data)->id_0x00);
                invite->index_0x0A = ((NetInviteEntry*)data)->index_0x20;
                invite->valid_0x0B = ((NetInviteEntry*)data)->valid_0x21;
            }
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 33:
    case 34:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            u8 index = ((NetInviteEntry*)data)->index_0x20;

            if (index != 0) {
                NetInviteRec* invite = &work->invites_0xBF3C[index - 1];

                invite->id_text_0x00[0] = 0;
                invite->index_0x0A = ((NetInviteEntry*)data)->index_0x20;
                invite->valid_0x0B = 0;
            }
            work->layer_results_0x6244[command] = 1;
        }
        break;
    case 35:
        work->link_state_0xC0BC = 1;
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
            work->invite_count_0xBF38 = 0;
            {
                NetInviteRec* invite = work->invites_0xBF3C;

                for (s32 index = 0; index < 32; index++, invite++) {
                    invite->id_text_0x00[0] = 0;
                    invite->index_0x0A = index + 1;
                    invite->valid_0x0B = 0;
                }
            }
        } else {
            work->layer_results_0x6244[command] = 1;
            {
                NetInviteRec* invite = work->invites_0xBF3C;

                for (i = 0; i < 32; i++, invite++) {
                    invite->id_text_0x00[0] = 0;
                    invite->index_0x0A = i + 1;
                    invite->valid_0x0B = 0;
                }
            }
            work->invite_count_0xBF38 = ((NetInviteList*)data)->count_0x000;
            for (i = 0; i < work->invite_count_0xBF38; i++) {
                if (((NetInviteList*)data)->entries_0x004[i].index_0x20 != 0) {
                    NetInviteRec* invite = &work->invites_0xBF3C[((NetInviteList*)data)->entries_0x004[i].index_0x20 - 1];

                    formatNetId(invite->id_text_0x00, &((NetInviteList*)data)->entries_0x004[i].id_0x00);
                    invite->index_0x0A = ((NetInviteList*)data)->entries_0x004[i].index_0x20;
                    invite->valid_0x0B = ((NetInviteList*)data)->entries_0x004[i].valid_0x21;
                }
            }
        }
        break;
    case 39:
        if (result < 0) {
            work->layer_results_0x6244[command] = result;
        } else {
            work->layer_results_0x6244[command] = 1;
            if (system_w.transfer_level_0xa52 != 0) {
                pushReverbSamples((s16*)data, ((NetLayerStreamRecord*)data)->value_0x2F4);
                advanceReverbClock();
            }
        }
        break;
    }
    return 0;
}

/*
 * Counts the frames pad 0's hold and press words stay unchanged; after 36000 (ten minutes) it raises network
 * error 23 (the idle disconnect).
 */
void refreshServerScreen(NetCtrlWk* work)
{
    if (work->idle_hold_0xC360 == Psw[0].button_0x2C0.hold_0x00 &&
        work->idle_press_0xC362 == Psw[0].button_0x2C0.press_0x08) {
        work->idle_frames_0xC364++;
    } else {
        work->idle_frames_0xC364 = 0;
    }
    if (work->idle_frames_0xC364 >= 36000) {
        setErrorCode(23);
    }
    work->idle_hold_0xC360 = Psw[0].button_0x2C0.hold_0x00;
    work->idle_press_0xC362 = Psw[0].button_0x2C0.press_0x08;
}

/*
 * Hand out the first free record of the 128-entry command pool at `command_pool_0x6320`: mark it queued, bump the
 * pool's live count and return the record.
 */
NetCommandEntry* allocPoolEntry(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetCommandPool* pool = &work->command_pool_0x6320;
    u32 i;

    for (i = 0; i < 0x80; i++) {
        if (pool->entries_0x008[i].state_0x00 == 0) {
            NetCommandEntry* entry = &pool->entries_0x008[i];

            entry->state_0x00 = 1;
            pool->count_0x004 = pool->count_0x004 + 1;
            return entry;
        }
    }
    return 0;
}

/*
 * Release one record back to the pool and drop the pool's live count.
 */
void freePoolEntry(NetCommandEntry* entry)
{
    NetCtrlWk* work = net_ctrl_wk;

    memset(entry, 0, 0x20);
    work->command_pool_0x6320.count_0x004 = work->command_pool_0x6320.count_0x004 - 1;
}
/* The server row command 1 copies out for its caller: a server's id, name and three words. */
typedef struct NetServerRow {
    /* +0x00 */ s32 id_0x00;
    /* +0x04 */ char name_0x04[0x20];
    /* +0x24 */ s32 population_0x24;
    /* +0x28 */ s32 capacity_0x28;
    /* +0x2C */ s32 value_0x2C;
} NetServerRow; /* size: 0x30 */

/* The server table command 1 fills: the count and the rows. */
typedef struct NetServerRows {
    /* +0x00 */ u32 count_0x00;
    /* +0x04 */ NetServerRow rows_0x04[80];
} NetServerRows; /* size: 0xF04 */

/* Runs a layer entry's check (`checkLayerEntry` on its target and the player's profile): a passing one sends the jump
 * (step 2), a refused one answers -2/-3/-4 and frees the record. */
static inline void stepLayerEntryCheck(NetCtrlWk* work, NetCommandEntry* entry, const NetworkLayerId* target,
                                       const NetUserProfile* profile, s32* command)
{
    switch (checkLayerEntry(target, profile)) {
    case 0:
    case 1:
        entry->state_0x00 = 2;
        *command = 0x1B;
        work->layer_results_0x6244[*command] = 0;
        saveLayerId();
        getNetworkLayerPat(getPatsObject(), 0)->request_70((u32)target, entry->command_0x01 == 0x17);
        break;
    case 2:
        *entry->result_0x04 = -2;
        freePoolEntry(entry);
        break;
    case 3:
        *entry->result_0x04 = -3;
        freePoolEntry(entry);
        break;
    case 4:
        *entry->result_0x04 = -4;
        freePoolEntry(entry);
        break;
    }
}

/* Sends the first queued invite entry and marks it sending, unless one is already in flight. */
static inline void sendFirstInviteEntry(NetCtrlWk* work)
{
    NetCtrlEntry* entry;
    s32 i;

    entry = work->entries_0x7CD8;
    for (i = 0; i < 16; i++, entry++) {
        if (entry->in_use_0x00 == 2) {
            return;
        }
    }
    entry = work->entries_0x7CD8;
    for (i = 0; i < 16; i++, entry++) {
        if (entry->in_use_0x00 == 1) {
            if (entry->kind_0x02 == 0 || entry->kind_0x02 == 1) {
                clearPhaseSlot(0x12);
                getNetworkSessionManagerPat(getPatsObject(), 0)->request412((u32)entry->name_0x04,
                                                                            entry->value_0x4C, -1);
            } else {
                s8 slot = lookupFriendSlot((u8*)entry->text_0x50);

                if (slot >= 0) {
                    clearPhaseSlot(0x12);
                    getNetworkSessionManagerPat(getPatsObject(), 0)->request412((u32)entry->name_0x04,
                                                                                entry->value_0x4C, slot);
                } else {
                    work->layer_results_0x6244[15] = 0;
                    getNetworkLayerPat(getPatsObject(), 0)->sendMessage_64(entry->name_0x04, entry->value_0x4C, 1,
                                                                           entry->flags_0x03);
                }
            }
            entry->in_use_0x00 = 2;
            break;
        }
    }
}

/* Sends the first queued chat entry (a room message, a session request or a friend message) and marks it sending,
 * unless one is already in flight. */
static inline void sendFirstChatEntry(NetCtrlWk* work, s32& command)
{
    NetCtrlEntry* chat;
    s32 index;
    s32 i;

    for (chat = work->entries_0x7CD8, i = 0; i < 16; i++, chat++) {
        if (chat->in_use_0x00 == 2) {
            return;
        }
    }
    for (chat = work->entries_0x7CD8, i = 0; i < 16; i++, chat++) {
        if (chat->in_use_0x00 != 1) {
            continue;
        }
        if (chat->kind_0x02 == 0) {
            command = 0xF;
            work->layer_results_0x6244[command] = 0;
            getNetworkLayerPat(getPatsObject(), 0)->sendMessage_64(chat->name_0x04, chat->value_0x4C, 2, 0);
        } else if (chat->kind_0x02 == 1) {
            command = 0x12;
            clearPhaseSlot(0x12);
            getNetworkSessionManagerPat(getPatsObject(), 0)->request412((u32)chat->name_0x04, chat->value_0x4C, -1);
        } else if ((s8)chat->text_0x50[0] != 0) {
            index = findFriendIndex((const NetId*)chat->text_0x50);
            if (index >= 0) {
                command = 0xF;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->sendMessage_64(chat->name_0x04, chat->value_0x4C, 1, index);
            } else {
                chat->in_use_0x00 = 0;
                continue;
            }
        } else {
            chat->in_use_0x00 = 0;
            continue;
        }
        chat->in_use_0x00 = 2;
        break;
    }
}
#pragma push
#pragma opt_propagation off

/* 0x80425790 (0x1580): the per-frame message pump: posts the member join/leave notices, sends the first queued chat
 * entry, hands the arena blocks to the lobby, then steps every queued command - it sends the layer request, waits for
 * its result word and answers the caller's result byte (1, a negative failure, or a layer entry's depth). */
#pragma push
#pragma opt_common_subs off
void updateMessagePool(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    struct NetLobbyMessage message;
    const NetworkLayerId* target;
    const NetUserProfile* profile;
    s32 command;
    NetCommandEntry* entry;
    s32 i;
    u8 slot;
    u8 state;

    if ((u32)isMoviePlaying() == 1) {
        return;
    }
    if (work->field_0x070 == 1) {
        return;
    }
    if (em020_quest_active_ck() == 0) {
        return;
    }
    s32 eventIndex;
    for (eventIndex = 0; eventIndex < 0x40; eventIndex++) {
        if (work->events_0x7996[eventIndex].kind_0x0 != 0) {
            slot = work->events_0x7996[eventIndex].slot_0x2;
            switch (work->events_0x7996[eventIndex].action_0x1) {
            case 1:
                message.kind_0x00 = 2;
                message.valid_0x01 = 1;
                message.slot_0x24 = slot;
                message.peer_0x28 = &work->peers_0x7488[slot];
                handleLobbyNetMessage(&message);
                break;
            case 2:
                message.kind_0x00 = 3;
                message.valid_0x01 = 1;
                message.slot_0x24 = slot;
                message.peer_0x28 = &work->peers_0x7488[slot];
                handleLobbyNetMessage(&message);
                break;
            }
            memset(&work->events_0x7996[eventIndex], 0, sizeof(work->events_0x7996[eventIndex]));
        }
    }
    sendFirstChatEntry(work, command);
    s32 messageIndex;
    for (messageIndex = 0; messageIndex < 0x40; messageIndex++) {
        if (work->arrC_0x7C98[messageIndex] != 0) {
            handleLobbyNetMessage((struct NetLobbyMessage*)work->arrA_0x7A98[messageIndex]);
            freeArenaBlock((u32)work->arrA_0x7A98[messageIndex]);
        }
    }
    for (entry = work->command_pool_0x6320.entries_0x008, i = 0; i < 0x80; i++, entry++) {
        if (entry->state_0x00 == 0) {
            continue;
        }
        switch (entry->command_0x01) {
        case 1:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                command = 0x12;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->requestServers_24(80);
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                command = 0x12;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        NetServerRows* rows = (NetServerRows*)entry->data_0x08;
                        NetSrvRec* server;

                        /* the row copy counts with the pool's own `i` (retail steps the pool by the rows copied) */
                        rows->count_0x00 = work->server_list_0x660.count_0x000;
                        for (i = 0, server = work->server_list_0x660.entries_0x008; i < work->server_list_0x660.count_0x000;
                             i++, server++) {
                            rows->rows_0x04[i].id_0x00 = server->id_0x00;
                            memcpy(rows->rows_0x04[i].name_0x04, server->name_0x04, sizeof(rows->rows_0x04[i].name_0x04));
                            rows->rows_0x04[i].population_0x24 = server->population_0x28;
                            rows->rows_0x04[i].capacity_0x28 = server->capacity_0x2C;
                            rows->rows_0x04[i].value_0x2C = server->value_0x30;
                        }
                        *entry->result_0x04 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 2:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                s32* server = (s32*)entry->data_0x08;

                command = 0x13;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->selectServer_28(*server);
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                command = 0x13;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 3:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                command = 4;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->request_38();
            }
            if (entry->state_0x00 == 2) {
                command = 4;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                        work->settings_0x6210[0] = -1;
                        work->settings_0x6210[1] = -1;
                        work->settings_0x6210[2] = -1;
                        work->settings_0x6210[3] = -1;
                        if (work->layer_state_0x064 == 0) {
                            work->account_name_0xC0C4[0] = 0;
                        }
                        if (work->layer_state_0x064 == 1) {
                            work->nickname_0xC104[0] = 0;
                        }
                        refreshRosterCache();
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 4:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                command = 5;
                work->layer_results_0x6244[command] = 0;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->selectCity_3C(entry->args_0x10[0]);
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->selectCity_3C(0);
                    entry->args_0x10[0] = 0;
                }
            }
            if (entry->state_0x00 == 2) {
                command = 5;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                        work->nickname_0xC104[0] = 0;
                        work->settings_0x6210[0] = -1;
                        work->settings_0x6210[1] = -1;
                        work->settings_0x6210[2] = -1;
                        work->settings_0x6210[3] = -1;
                    } else {
                        NetCityList* cities;

                        *entry->result_0x04 = 1;
                        cities = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
                        strcpy(work->nickname_0xC104, cities->entries_0x004[entry->args_0x10[0]].name_0x04);
                        refreshRosterCache();
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 17:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                command = 5;
                work->layer_results_0x6244[command] = 0;
                if (entry->arg_count_0x0C != 0) {
                    s32 city = entry->args_0x10[0];
                    NetCityRec* rec = &getNetworkLayerPat(getPatsObject(), 0)->cities_540.entries_0x004[city];

                    getNetworkLayerPat(getPatsObject(), 0)->request_40(city, rec->capacity_0x4C, 0);
                } else {
                    NetworkLayerPat* layer = getNetworkLayerPat(getPatsObject(), 0);

                    getNetworkLayerPat(getPatsObject(), 0)->request_40(0, layer->cities_540.entries_0x004[0].capacity_0x4C, 0);
                    entry->args_0x10[0] = 0;
                }
            }
            if (entry->state_0x00 == 2) {
                command = 5;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                        work->nickname_0xC104[0] = 0;
                        work->settings_0x6210[0] = -1;
                        work->settings_0x6210[1] = -1;
                        work->settings_0x6210[2] = -1;
                        work->settings_0x6210[3] = -1;
                    } else {
                        NetCityList* cities;

                        *entry->result_0x04 = 1;
                        cities = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
                        strcpy(work->nickname_0xC104, cities->entries_0x004[entry->args_0x10[0]].name_0x04);
                        refreshRosterCache();
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 5:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                *entry->result_0x04 = -1;
                freePoolEntry(entry);
            }
            break;
        case 6:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                *entry->result_0x04 = -1;
                freePoolEntry(entry);
            }
            break;
        case 7:
            *entry->result_0x04 = 0;
            command = 9;
            if (entry->state_0x00 == 1) {
                command = 9;
                work->layer_results_0x6244[command] = 0;
                entry->state_0x00 = 2;
                getNetworkLayerPat(getPatsObject(), 0)->requestCities_48(40);
            }
            if (entry->state_0x00 == 2) {
                command = 9;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 8:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                command = 0xA;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->request_4C(40);
            }
            if (entry->state_0x00 == 2) {
                command = 0xA;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 15:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->readRoomHeader_C8(entry->args_0x10[0], (u8*)&work->room_id_0x614C);
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->readRoomHeader_C8(0, (u8*)&work->room_id_0x614C);
                }
                command = 0x1B;
                work->layer_results_0x6244[command] = 0;
                saveLayerId();
                getNetworkLayerPat(getPatsObject(), 0)->request_70((u32)&work->room_id_0x614C, 0);
            }
            if (entry->state_0x00 == 2) {
                command = 0x1B;
                if (work->layer_results_0x6244[command] != 0) {
                    if (work->layer_results_0x6244[command] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        NetRoomList* rooms;

                        *entry->result_0x04 = 1;
                        readLayerIdChange(&work->msg_state_0xC300, (u32*)&work->view_key_0xC304, &work->view_key_0xC308,
                                          &work->view_key_0xC30C);
                        clearRefreshTimeoutOnChange();
                        rooms = &getNetworkLayerPat(getPatsObject(), 0)->rooms_18A4;
                        strcpy(work->account_name_0xC0C4, rooms->entries_0x004[entry->args_0x10[0]].name_0x44);
                        work->nickname_0xC104[0] = 0;
                        work->flag_0x068 = 0;
                        work->flag_0x069 = 0;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 22:
        case 23:
        case 24:
            *entry->result_0x04 = 0;
            state = entry->state_0x00;
            if (state == 1) {
                if (entry->command_0x01 == 0x16) {
                    target = (const NetworkLayerId*)getCommunityStateBlock();
                    profile = getCommunityUserProfile();
                    stepLayerEntryCheck(work, entry, target, profile, &command);
                    break;
                } else if (entry->command_0x01 == 0x17) {
                    target = (const NetworkLayerId*)getCommunityRecord(entry->args_0x10[0]);
                    command = 0x1C;
                    work->layer_results_0x6244[command] = 0;
                    getNetworkLayerPat(getPatsObject(), 0)->request_74((u32)target);
                    entry->state_0x00 = 4;
                    break;
                } else if (entry->command_0x01 == 0x18) {
                    const char* id = (const char*)entry->args_0x10[0];

                    work->profile_result_0xC3F1 = 0;
                    requestPeerProfileById(id, &work->profile_result_0xC3F1, 0, 0);
                    entry->state_0x00 = 3;
                    break;
                }
            }
            /* Step 2 answers the jump; step 6 re-dispatches to its success block (re-entry state 7) with `continue`. */
            for (;;) {
                switch ((u32)state) {
                case 2:
                    command = 0x1B;
                    if (work->layer_results_0x6244[command] == 0) {
                        break;
                    }
                    if (work->layer_results_0x6244[command] < 0) {
                        s32 change = classifyLayerIdChange();

                        if (change == 1) {
                            work->sub_error_0xC259 = -1;
                            *entry->result_0x04 = -1;
                        } else if ((u32)(change - 2) <= 1) {
                            sendCheckRequest(3);
                            work->sub_error_0xC259 = -1;
                            entry->state_0x00 = 5;
                            break;
                        } else if (change == 4) {
                            sendCheckRequest(3);
                            work->sub_error_0xC259 = -1;
                            entry->state_0x00 = 6;
                            break;
                        } else {
                            work->error_0x058 = work->layer_results_0x6244[command];
                            setErrorCode(5);
                        }
                        freePoolEntry(entry);
                        break;
                    }
                    /* fallthrough */
                case 7:
                    {
                        u32 server;
                        s32 depth;

                        *entry->result_0x04 = 1;
                        readLayerIdChange(&work->msg_state_0xC300, (u32*)&work->view_key_0xC304, &work->view_key_0xC308,
                                          &work->view_key_0xC30C);
                        releaseRemotePlayerParts();
                        resetPeerTable();
                        work->flag_0x068 = 0;
                        work->flag_0x069 = 0;
                        if (work->msg_state_0xC300 != 0) {
                            NetSrvList* servers = &work->server_list_0x660;

                            for (server = 0; server < servers->count_0x000; server++) {
                                if (work->view_key_0xC304 == servers->entries_0x008[server].id_0x00) {
                                    work->selected_server_index_0xA114 = server;
                                    break;
                                }
                            }
                            if (server >= servers->count_0x000) {
                                *entry->result_0x04 = 0;
                                work->layer_results_0x6244[command] = -1;
                                work->sub_error_0xC259 = 0;
                                work->error_0x058 = work->layer_results_0x6244[command];
                                setErrorCode(5);
                                break;
                            }
                            sendCheckRequest(3);
                        }
                        work->flag_0x82C4 = 0;
                        work->flag_0x82C5 = 0;
                        work->flag_0x82C7 = 0;
                        depth = 0;
                        if (work->view_key_0xC30C != 0) {
                            depth = 2;
                        } else if (work->view_key_0xC308 != 0) {
                            depth = 1;
                        }
                        work->settings_0x6210[0] = -1;
                        work->settings_0x6210[1] = -1;
                        work->settings_0x6210[2] = -1;
                        work->settings_0x6210[3] = -1;
                        switch (depth) {
                        case 0:
                            *entry->result_0x04 = 1;
                            work->layer_depth_0x6240 = 1;
                            work->layer_state_0x064 = 0;
                            break;
                        case 1:
                            *entry->result_0x04 = 2;
                            work->layer_depth_0x6240 = 2;
                            work->layer_state_0x064 = 1;
                            break;
                        case 2:
                            *entry->result_0x04 = 3;
                            work->layer_depth_0x6240 = 3;
                            work->layer_state_0x064 = 2;
                            work->settings_0x6210[0] = getNetworkLayerPat(getPatsObject(), 0)->layerSettings_F03C.pairs_0x04[0].value_0x4;
                            work->settings_0x6210[1] = getNetworkLayerPat(getPatsObject(), 0)->layerSettings_F03C.pairs_0x04[1].value_0x4;
                            work->settings_0x6210[2] = getNetworkLayerPat(getPatsObject(), 0)->layerSettings_F03C.pairs_0x04[2].value_0x4;
                            work->settings_0x6210[3] = getNetworkLayerPat(getPatsObject(), 0)->layerSettings_F03C.pairs_0x04[3].value_0x4;
                            break;
                        }
                        if (entry->command_0x01 == 0x17) {
                            strcpy(work->account_name_0xC0C4, getNetworkLayerPat(getPatsObject(), 0)->layerRecord_6E024.texts_044[1]);
                            if (entry->state_0x00 == 6) {
                                memset(work->nickname_0xC104, 0, sizeof(work->nickname_0xC104));
                            } else {
                                strcpy(work->nickname_0xC104, getNetworkLayerPat(getPatsObject(), 0)->layerRecord_6E024.texts_044[2]);
                            }
                        } else {
                            strcpy(work->account_name_0xC0C4, (const char*)getCommunityMemberRecord(1));
                            if (entry->state_0x00 == 6) {
                                memset(work->nickname_0xC104, 0, sizeof(work->nickname_0xC104));
                            } else {
                                strcpy(work->nickname_0xC104, (const char*)getCommunityMemberRecord(2));
                            }
                        }
                        refreshRosterCache();
                        clearRefreshTimeoutOnChange();
                        freePoolEntry(entry);
                        break;
                    }
                default:
                    /* steps 3 and 4 share the layer entry check; its exits fall to the step 5 and 6 tests, which
                     * neither step passes */
                    do {
                        if (entry->state_0x00 == 3) {
                            if (work->profile_result_0xC3F1 == 0) {
                                break;
                            }
                            if (work->profile_result_0xC3F1 < 0) {
                                work->sub_error_0xC259 = -1;
                                *entry->result_0x04 = -1;
                                freePoolEntry(entry);
                                break;
                            }
                            target = (const NetworkLayerId*)getCommunityStateBlock();
                            profile = getCommunityUserProfile();
                        } else if (entry->state_0x00 == 4) {
                            command = 0x1C;
                            if (work->layer_results_0x6244[command] == 0) {
                                break;
                            }
                            if (work->layer_results_0x6244[command] < 0) {
                                work->sub_error_0xC259 = -1;
                                *entry->result_0x04 = -1;
                                freePoolEntry(entry);
                                break;
                            }
                            target = (const NetworkLayerId*)getCommunityRecord(entry->args_0x10[0]);
                            profile = NULL;
                        } else {
                            break;
                        }
                        stepLayerEntryCheck(work, entry, target, profile, &command);
                    } while (0);
                    if (entry->state_0x00 == 5) {
                        if (work->sub_error_0xC259 != 0) {
                            break;
                        }
                        releaseRemotePlayerParts();
                        resetPeerTable();
                        work->flag_0x068 = 0;
                        work->flag_0x069 = 0;
                        work->flag_0x82C4 = 0;
                        work->flag_0x82C5 = 0;
                        work->flag_0x82C7 = 0;
                        *entry->result_0x04 = 1;
                        work->layer_depth_0x6240 = 1;
                        work->layer_state_0x064 = 0;
                        work->settings_0x6210[0] = -1;
                        work->settings_0x6210[1] = -1;
                        work->settings_0x6210[2] = -1;
                        work->settings_0x6210[3] = -1;
                        work->account_name_0xC0C4[0] = 0;
                        work->nickname_0xC104[0] = 0;
                        refreshRosterCache();
                        freePoolEntry(entry);
                    }
                    if (entry->state_0x00 == 6 && work->sub_error_0xC259 == 0) {
                        state = 7;
                        continue;
                    }
                    break;
                }
                break;
            }
            break;
        case 9:
            *entry->result_0x04 = 0;
            state = entry->state_0x00;
            if (state == 1) {
                command = 0xB;
                work->layer_results_0x6244[command] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->request_50(100);
                entry->state_0x00 = 2;
            } else if (state == 2) {
                command = 0xB;
                if (work->layer_results_0x6244[command] == 0) {
                    break;
                }
                if (work->layer_results_0x6244[command] < 0) {
                    *entry->result_0x04 = -1;
                } else {
                    s32 friend_index;

                    resetMessagePool();
                    *entry->result_0x04 = 1;
                    work->friends_0x1ADC.count_0x000 = getNetworkLayerPat(getPatsObject(), 0)->friends_3568.count_0x000;
                    if (getNetworkLayerPat(getPatsObject(), 0) != NULL) {
                        for (friend_index = 0; friend_index < (s32)work->friends_0x1ADC.count_0x000; friend_index++) {
                            getNetworkLayerPat(getPatsObject(), 0);
                            copyNetFriendRec(&work->friends_0x1ADC.entries_0x004[friend_index],
                                             &getNetworkLayerPat(getPatsObject(), 0)->friends_3568.entries_0x004[friend_index]);
                            if (friend_index == 0) {
                                getNetworkLayerPat(getPatsObject(), 0);
                                copyNetFriendRec(&work->slots_0x3ED4[0].rec_0x04,
                                                 &getNetworkLayerPat(getPatsObject(), 0)->friends_3568.entries_0x004[friend_index]);
                            }
                        }
                    }
                    work->member_total_0x62EC = getNetworkLayerPat(getPatsObject(), 0)->friends_3568.count_0x000;
                    if (work->layer_state_0x064 == 2) {
                        work->peer_count_0x62E8 = getNetworkLayerPat(getPatsObject(), 0)->friends_3568.count_0x000;
                    }
                }
                freePoolEntry(entry);
            }
            break;
        case 14:
            *entry->result_0x04 = 0;
            state = entry->state_0x00;
            if (state == 1) {
                command = 0xB;
                work->layer_results_0x6244[command] = 0;
                if (entry->arg_count_0x0C != 0) {
                    NetCityRec* rec = &getNetworkLayerPat(getPatsObject(), 0)->cities_540.entries_0x004[entry->args_0x10[0]];

                    getNetworkLayerPat(getPatsObject(), 0)->request_54(100, rec->id_0x00);
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->request_50(100);
                    entry->command_0x01 = 9;
                }
                entry->state_0x00 = 2;
            } else if (state == 2) {
                command = 0xB;
                if (work->layer_results_0x6244[command] == 0) {
                    break;
                }
                if (work->layer_results_0x6244[command] < 0) {
                    *entry->result_0x04 = -1;
                } else {
                    *entry->result_0x04 = 1;
                }
                freePoolEntry(entry);
            }
            break;
        case 12:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                *entry->result_0x04 = -1;
                freePoolEntry(entry);
            }
            break;
        case 13:
            *entry->result_0x04 = 0;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
            }
            if (entry->state_0x00 == 2) {
                *entry->result_0x04 = -1;
                freePoolEntry(entry);
            }
            break;
        case 16:
            *entry->result_0x04 = 0;
            command = 0x24;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                work->layer_results_0x6244[0x24] = 0;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->requestLayerCreate(entry->args_0x10[0], 1);
                    work->link_id_0xC0C0 = entry->args_0x10[0];
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->requestLayerCreate(0, 1);
                    work->link_id_0xC0C0 = 0;
                }
            }
            if (entry->state_0x00 == 2) {
                if (work->layer_results_0x6244[0x24] != 0) {
                    if (work->layer_results_0x6244[0x24] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                        entry->state_0x00 = 1;
                        work->flag_0xC0BD = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 18:
            *entry->result_0x04 = 0;
            command = 0x24;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                work->layer_results_0x6244[0x24] = 0;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->requestLayerCreate(entry->args_0x10[0], 0);
                    work->link_id_0xC0C0 = entry->args_0x10[0];
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->requestLayerCreate(0, 0);
                    work->link_id_0xC0C0 = 0;
                }
            }
            if (entry->state_0x00 == 2) {
                if (work->layer_results_0x6244[0x24] != 0) {
                    if (work->layer_results_0x6244[0x24] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        entry->state_0x00 = 1;
                        *entry->result_0x04 = 1;
                        work->flag_0xC0BD = 0;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 20:
            *entry->result_0x04 = 0;
            command = 0x1F;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                work->layer_results_0x6244[0x1F] = 0;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->request_7C(entry->args_0x10[0], 1);
                } else {
                    *entry->result_0x04 = -1;
                    freePoolEntry(entry);
                }
            }
            if (entry->state_0x00 == 2) {
                if (work->layer_results_0x6244[0x1F] != 0) {
                    if (work->layer_results_0x6244[0x1F] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                        entry->state_0x00 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        case 21:
            *entry->result_0x04 = 0;
            command = 0x21;
            if (entry->state_0x00 == 1) {
                entry->state_0x00 = 2;
                work->layer_results_0x6244[0x21] = 0;
                if (entry->arg_count_0x0C != 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->request_80(entry->args_0x10[0]);
                } else {
                    *entry->result_0x04 = -1;
                    freePoolEntry(entry);
                }
            }
            if (entry->state_0x00 == 2) {
                if (work->layer_results_0x6244[0x21] != 0) {
                    if (work->layer_results_0x6244[0x21] < 0) {
                        *entry->result_0x04 = -1;
                    } else {
                        *entry->result_0x04 = 1;
                        entry->state_0x00 = 1;
                    }
                    freePoolEntry(entry);
                }
            }
            break;
        }
    }
    refreshServerScreen(work);
}
#pragma pop
#pragma pop

/*
 * Reset the work record's stall counter.
 */
void resetIdleFrames(void)
{
    net_ctrl_wk->idle_frames_0xC364 = 0;
}

/*
 * The connected-peer slot (0..3) whose id is `id`, or -1 (also while the layer is down or not ready, or
 * when the id renders empty).
 */
s32 findPeerIndex(const NetworkUniqueId* id)
{
    NetCtrlWk* work = net_ctrl_wk;
    char text[16];
    s32 i;

    if (getNetworkLayerPat(getPatsObject(), 0) == NULL) {
        return -1;
    }
    if (isLayerReady() == 0) {
        return -1;
    }
    formatNetId(text, id);
    if (text[0] == 0) {
        return -1;
    }
    for (i = 0; i < 4; i++) {
        if (work->peers_0x7488[i].id_0x00.text_0x00[0] != 0 && isSameNetId(id, &work->peers_0x7488[i].id_0x00) == 1) {
            return i;
        }
    }
    return -1;
}

/*
 * The layer's friend-table index (0..99) of the valid friend whose id is `id`, or -1.
 */
s32 findFriendIndex(const NetId* id)
{
    s32 i;
    NetFriendTable* table = &getNetworkLayerPat(getPatsObject(), 0)->friends_3568;

    for (i = 0; i < 100; i++) {
        if (table->entries_0x004[i].valid_0x35 != 0 && isSameNetId(&table->entries_0x004[i].id_0x00, id) == 1) {
            return i;
        }
    }
    return -1;
}

/*
 * Rebuilds the peer table from the layer's peer list: this player in slot 0, every other listed peer (newest
 * first) in the next slot with its id text, name and address object; then clears the 64 peer-event words.
 */
void resetMessagePool(void)
{
    char id_text[8];
    NetFriendRec* listed;
    NetCtrlWk* work = net_ctrl_wk;
    s32 i;
    s32 slot;
    s32 n;

    if (getNetworkLayerPat(getPatsObject(), 0) != NULL) {
        memset(work->msgTable_0x7488, 0, 0x480);
        work->used_0x7988[0] = 0;
        work->used_0x7988[1] = 0;
        work->used_0x7988[2] = 0;
        work->used_0x7988[3] = 0;
        strcpy(work->peers_0x7488[0].id_0x00.text_0x00, work->name_0x7368);
        strcpy(work->peers_0x7488[0].name_0x0A.text_0x00, work->name2_0x7372);
        work->used_0x7988[0] = 1;
        if (work->layer_state_0x064 > 1) {
            n = work->peer_count_0x62E8;
            work->peer_total_0x7994 = n;
            slot = 1;
            for (; n > 0; n--) {
                listed = &work->friends_0x1ADC.entries_0x004[n - 1];
                listed->id_0x00.exportTo((u8*)id_text, 8);
                if (strcmp(id_text, work->name_0x7368) == 0) {
                    work->peer_addresses_0x7908[0].copyFrom((const u8*)&listed->id_0x00);
                } else {
                    strcpy(work->peers_0x7488[slot].id_0x00.text_0x00, id_text);
                    strcpy(work->peers_0x7488[slot].name_0x0A.text_0x00, work->friends_0x1ADC.entries_0x004[n - 1].name_0x20);
                    work->used_0x7988[slot] = 1;
                    work->peer_addresses_0x7908[slot].copyFrom((const u8*)&listed->id_0x00);
                    slot++;
                }
            }
            for (i = 0; i < 0x40; i++) {
                memset(&work->events_0x7996[i], 0, 4);
            }
        }
    }
}

/*
 * Clear the four-entry message table back to the record's own name, free its 64 flags and mark entry 0
 * live.  Guarded on the network layer being up.
 */
void resetPeerTable(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 i;

    if (getNetworkLayerPat(getPatsObject(), 0) != 0) {
        memset(work->msgTable_0x7488, 0, 0x480);
        work->used_0x7988[0] = 0;
        work->used_0x7988[1] = 0;
        work->used_0x7988[2] = 0;
        work->used_0x7988[3] = 0;
        strcpy((char*)work->msgTable_0x7488, work->name_0x7368);
        strcpy((char*)&work->msgTable_0x7488[0xA], work->name2_0x7372);
        work->used_0x7988[0] = 1;
        for (i = 0; i < 0x40; i++) {
            memset(&work->events_0x7996[i], 0, 4);
        }
    }
}

/*
 * The first free peer slot (1..3) for the peer at `address`: -1 when it is already connected or every slot
 * is taken.
 */
s32 findFreePeerSlot(const NetworkUniqueId* address)
{
    NetCtrlWk* work = net_ctrl_wk;
    char text[16];
    s32 i;

    formatNetId(text, address);
    for (i = 1; i < 4; i++) {
        if (work->used_0x7988[i] != 0 &&
            work->peer_addresses_0x7908[i].equals(address) != 0) {
            return -1;
        }
    }
    for (i = 1; i < 4; i++) {
        if (work->used_0x7988[i] == 0) {
            return i;
        }
    }
    return -1;
}

/*
 * The connected peer slot (1..3) holding the peer at `address`, or -1.
 */
s32 findPeerSlot(const NetworkUniqueId* address)
{
    NetCtrlWk* work = net_ctrl_wk;
    char text[16];
    s32 i;

    formatNetId(text, address);
    for (i = 1; i < 4; i++) {
        if (work->used_0x7988[i] != 0 &&
            work->peer_addresses_0x7908[i].equals(address) != 0) {
            return i;
        }
    }
    return -1;
}

/*
 * Hand out the first free 4-byte record of the 64-record flag array at +0x7996, or NULL when none is
 * free.
 */
NetPeerEvent* findFreePeerEvent(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;

    for (i = 0; i < 0x40; i++) {
        if (work->events_0x7996[i].kind_0x0 == 0) {
            return &work->events_0x7996[i];
        }
    }
    return 0;
}

/*
 * Queues network command `command` in a free pool record: the caller's result byte, an unused word and up to four
 * argument words; 0 when the pool is full.
 */
s32 queueNetCommand(u8 command, s8* result, s32 unused, s32 arg_count, const s32* args)
{
    NetCommandEntry* entry = allocPoolEntry();
    s32 i;

    if (entry == NULL) {
        return 0;
    }
    entry->command_0x01 = command;
    entry->result_0x04 = result;
    entry->data_0x08 = unused;
    entry->arg_count_0x0C = arg_count;
    entry->args_0x10[0] = 0;
    entry->args_0x10[1] = 0;
    entry->args_0x10[2] = 0;
    entry->args_0x10[3] = 0;
    if (arg_count != 0 && args != NULL) {
        if (arg_count > 4) {
            arg_count = 4;
        }
        for (i = 0; i < arg_count; i++) {
            entry->args_0x10[i] = *args++;
        }
    }
    return 1;
}

/* 0x804273EC (0x144): publishes part of this player's profile: kinds 1..4 write the profile head, the 0x7C range, the
 * rank or the record through the community layer (the lobby work's result byte takes the outcome), any other kind
 * sends `data` (`size` bytes) as one binary user field. */
s32 sendUserProfilePart(u8 kind, const u8* data, u32 size)
{
    NetUserFields fields;

    if (getNetworkLayerPat(getPatsObject(), 0) == NULL) {
        return 0;
    }
    switch (kind) {
    case 1:
        sendProfileHead((s8*)&lobby_w.field_0x176);
        lobby_w.community_flag_0x009 = 1;
        return 1;
    case 2:
        sendProfileRange7C((s8*)&lobby_w.field_0x176);
        lobby_w.community_flag_0x009 = 1;
        return 1;
    case 3:
        sendProfileRank((s8*)&lobby_w.field_0x176);
        lobby_w.community_flag_0x009 = 1;
        return 1;
    case 4:
        sendProfileRecord((s8*)&lobby_w.field_0x176);
        lobby_w.community_flag_0x009 = 1;
        return 1;
    }
    fields.count_000 = 1;
    fields.fields_008[0].kind_00 = 9;
    fields.fields_008[0].value_08.blob.data_0 = data;
    fields.fields_008[0].value_08.blob.size_4 = size;
    getNetworkLayerPat(getPatsObject(), 0)->sendUserFields_5C(&fields);
    return 1;
}

/* 0x80427530 (0x100): publishes this player's position (three floats) with the action, the second value word and
 * the packed mode bytes, unless the mode is 0 or 4. */
s32 sendUserPosition(u8 action, const f32* position, const u32* values, u8 mode, u8 low, u8 high, u8 mid)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (getNetworkLayerPat(getPatsObject(), 0) == NULL) {
        return 0;
    }
    if (mode == 0) {
        return 1;
    }
    if (mode == 4) {
        return 1;
    }
    work->position_0x6134.position_00[0] = position[0];
    work->position_0x6134.position_00[1] = position[1];
    work->position_0x6134.position_00[2] = position[2];
    work->position_0x6134.value_0C[0] = action;
    work->position_0x6134.value_0C[1] = values[1];
    work->position_0x6134.value_0C[2] = low | (mode << 8) | ((high << 24) | (mid << 16));
    getNetworkLayerPat(getPatsObject(), 0)->sendUserPosition_60(&work->position_0x6134);
    return 1;
}

/*
 * Empty body: the retail symbol is a bare `blr`.
 */
void submitUserProfile(void)
{
}

/*
 * The record's own display name, or NULL when the network layer is not up.
 */
char* getSelfName(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (getNetworkLayerPat(getPatsObject(), 0) == 0) {
        return 0;
    }
    return work->name_0x7368;
}

/*
 * The `index`-th 0x120-byte slot of the message table, or NULL when the network layer is not up.
 */
char* getMessageEntry(s32 index)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (getNetworkLayerPat(getPatsObject(), 0) == 0) {
        return 0;
    }
    return (char*)(work->msgTable_0x7488 + index * 0x120);
}

/*
 * Forward the record's own state to isCityMode, or 0 when the network layer is not up.
 */
u32 isNetCityMode(void)
{
    if (getNetworkLayerPat(getPatsObject(), 0) == 0) {
        return 0;
    }
    return isCityMode();
}

/*
 * Clears the layer's command results and hands the layer its reflect callback; marks the layer callback
 * installed.
 */
void installLayerCallback(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 i;

    if (getNetworkLayerPat(getPatsObject(), 0) != NULL) {
        for (i = 0; i < 36; i++) {
            work->layer_results_0x6244[i] = 0;
        }
        getNetworkLayerPat(getPatsObject(), 0)->setReflectCallback((u32)layerReflectCallback, 0);
        work->flag_0x012 = 1;
    }
}

/*
 * Whether the network layer is up and its state is ready (2).
 */
BOOL isLayerReady(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (getNetworkLayerPat(getPatsObject(), 0) == NULL) {
        return FALSE;
    }
    return work->layer_state_0x064 == 2;
}

/* The card-update message `updatePeerCardBlock` queues in an arena block: the message kind, the peer's slot and its
 * id text (GUESS on the name). */
typedef struct NetPeerCardMessage {
    /* +0x00 */ u8 kind_0x00;   /* 0x0A, 0x0B or 0x15 by the part of the card that changed */
    /* +0x01 */ u8 slot_0x01;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ char id_0x04[0x20];
} NetPeerCardMessage; /* size: 0x24 */

/* 0x80427868 (0x398): copies `size` bytes of a peer's card at `offset` into its peer record (posting the party
 * join/leave chat line when the in-party byte changed), the hunter record and the lobby's copy with the same id, and
 * queues a card-update message for the three known parts; 1 once queued. */
s32 updatePeerCardBlock(const NetworkUniqueId* id, const u8* src, u32 size, s32 offset)
{
    char idText[0x14];
    char line[0x80];
    NetCtrlWk* work = net_ctrl_wk;
    s32 slot;
    struct LobbyPeerCopy* copy;
    u8 before;
    u8 after;
    s32 hunterIndex;
    s32 i;

    if (getNetworkLayerPat(getPatsObject(), 0) == NULL) {
        return 0;
    }
    if (isLayerReady() == 0) {
        return 0;
    }
    formatNetId(idText, id);
    if ((s8)idText[0] == 0) {
        return 0;
    }
    for (slot = 0; slot < 4; slot++) {
        if ((s8)work->peers_0x7488[slot].id_0x00.text_0x00[0] != 0 &&
            isSameNetId(id, &work->peers_0x7488[slot].id_0x00) == 1) {
            before = work->peers_0x7488[slot].blob_0x20.in_party_0xF9;
            memcpy((u8*)&work->peers_0x7488[slot].blob_0x20 + offset, src, size);
            after = work->peers_0x7488[slot].blob_0x20.in_party_0xF9;
            if (before != after && (GameMode_ck() != 1 || get_option_cfg(26) == 0)) {
                if (after == 0) {
                    if (get_option_cfg(12) == 0) {
                        sprintf(line, MH3GetErrorString2(40), work->peers_0x7488[slot].name_0x0A.text_0x00);
                    } else {
                        sprintf(line, MH3GetErrorString2(40), work->peers_0x7488[slot].id_0x00.text_0x00);
                    }
                    postChatLogLine(1, 0, 0xFFFFF0, line, work->peers_0x7488[slot].id_0x00.text_0x00,
                                    (const char*)&work->peers_0x7488[slot].name_0x0A);
                } else {
                    if (get_option_cfg(12) == 0) {
                        sprintf(line, MH3GetErrorString2(39), work->peers_0x7488[slot].name_0x0A.text_0x00);
                    } else {
                        sprintf(line, MH3GetErrorString2(39), work->peers_0x7488[slot].id_0x00.text_0x00);
                    }
                    postChatLogLine(1, 0, 0xFFFFF0, line, work->peers_0x7488[slot].id_0x00.text_0x00,
                                    (const char*)&work->peers_0x7488[slot].name_0x0A);
                }
            }
            for (hunterIndex = 0; hunterIndex < 4; hunterIndex++) {
                if (lobby_hunter_cards[hunterIndex].active_0x000 != 0 &&
                    strcmp((const char*)lobby_hunter_cards[hunterIndex].key_0x03, work->peers_0x7488[slot].id_0x00.text_0x00) == 0) {
                    memcpy(lobby_hunter_cards[hunterIndex].card_0x024, &work->peers_0x7488[slot].blob_0x20, 0x100);
                    break;
                }
            }
            for (i = 0, copy = lobby_state_block.peers_0x0008; i < 4; copy++, i++) {
                if (strcmp(copy->id_0x00, work->peers_0x7488[slot].id_0x00.text_0x00) == 0) {
                    memcpy(copy->card_0x20, &work->peers_0x7488[slot].blob_0x20, 0x100);
                    break;
                }
            }
            NetPeerCardMessage* message = (NetPeerCardMessage*)allocArenaBlock();
            if (message != NULL) {
                if (size == 0x7C) {
                    message->kind_0x00 = 0xA;
                    message->slot_0x01 = slot;
                    strcpy(message->id_0x04, work->peers_0x7488[slot].id_0x00.text_0x00);
                    setArenaBlockValue((u32)message, sizeof(NetPeerCardMessage));
                    return 1;
                } else if (size == 0x19) {
                    message->kind_0x00 = 0xB;
                    message->slot_0x01 = slot;
                    strcpy(message->id_0x04, work->peers_0x7488[slot].id_0x00.text_0x00);
                    setArenaBlockValue((u32)message, sizeof(NetPeerCardMessage));
                    return 1;
                } else if (size == 0x58) {
                    message->kind_0x00 = 0x15;
                    message->slot_0x01 = slot;
                    strcpy(message->id_0x04, work->peers_0x7488[slot].id_0x00.text_0x00);
                    setArenaBlockValue((u32)message, sizeof(NetPeerCardMessage));
                    return 1;
                } else {
                    freeArenaBlock((u32)message);
                }
            }
        }
    }
    return 0;
}

/* 0x80427C00 (0x2E4): rebuilds the peer table from the layer's members after a layer change: clears both peer tables
 * and the event slots, copies the layer's friend table and session records, then takes every other valid member into
 * a free peer slot (id, name, address, card) and lists it in `list` after this console; the member total. */
u8 importLayerPeers(NetPeerList* list)
{
    const NetPeerRec* imported;
    NetCtrlWk* work = net_ctrl_wk;
    NetPeerRec* output;
    s32 importIndex;
    NetPeerRec* listed;
    NetPeerRec* peer;
    s32 slot;
    s32 taken;
    NetFriendRoster* roster;
    s32 i;

    if (work == NULL) {
        return 0;
    }
    for (listed = list->peers_0x004, peer = work->peers_0x7488, i = 0; i < 4; listed++, peer++, i++) {
        memset(listed, 0, sizeof(NetPeerRec));
        memset(peer, 0, sizeof(NetPeerRec));
        work->used_0x7988[i] = 0;
    }
    for (i = 0; i < 0x40; i++) {
        memset(&work->events_0x7996[i], 0, sizeof(work->events_0x7996[i]));
    }
    work->peer_count_0x62E8 = getNetworkLayerPat(getPatsObject(), 0)->friends_3568.count_0x000;
    if (work->peer_count_0x62E8 == 0) {
        return 0;
    }
    work->peer_total_0x7994 = work->peer_count_0x62E8;
    resetPeerTable();
    output = list->peers_0x004;
    strcpy(output->id_0x00.text_0x00, work->peers_0x7488[0].id_0x00.text_0x00);
    strcpy(output->name_0x0A.text_0x00, work->peers_0x7488[0].name_0x0A.text_0x00);
    output++;
    roster = (NetFriendRoster*)&getNetworkLayerPat(getPatsObject(), 0)->friends_3568;
    work->friends_0x1ADC.count_0x000 = roster->table_0000.count_0x000;
    for (i = 0; i < 100; i++) {
        if (roster->table_0000.entries_0x004[i].valid_0x35 != 0) {
            work->friends_0x1ADC.entries_0x004[i].id_0x00.copyFrom((const u8*)&roster->table_0000.entries_0x004[i].id_0x00);
            memcpy(work->friends_0x1ADC.entries_0x004[i].name_0x20, roster->table_0000.entries_0x004[i].name_0x20,
                   sizeof(work->friends_0x1ADC.entries_0x004[i].name_0x20));
            memcpy(&work->friend_sessions_0x30C0[i], &roster->sessions_15E4[i],
                   sizeof(work->friend_sessions_0x30C0[i]));
        }
    }
    taken = 0;
    for (importIndex = 0; importIndex < 100; importIndex++) {
        if (isSameNetId(&roster->table_0000.entries_0x004[importIndex].id_0x00, &work->peers_0x7488[0].id_0x00) == 1) {
            continue;
        }
        if (roster->table_0000.entries_0x004[importIndex].valid_0x35 == 0) {
            continue;
        }
        slot = findFreePeerSlot(&roster->table_0000.entries_0x004[importIndex].id_0x00);
        if (slot <= 0) {
            continue;
        }
        formatNetId(work->peers_0x7488[slot].id_0x00.text_0x00, &roster->table_0000.entries_0x004[importIndex].id_0x00);
        strcpy(work->peers_0x7488[slot].name_0x0A.text_0x00, roster->table_0000.entries_0x004[importIndex].name_0x20);
        imported = &work->peers_0x7488[slot];
        importNetId(&work->peer_addresses_0x7908[slot], &imported->id_0x00);
        memcpy(&work->peers_0x7488[slot].blob_0x20, getNetworkLayerPat(getPatsObject(), 0)->details_595C[importIndex].data_0x004,
               sizeof(work->peers_0x7488[slot].blob_0x20));
        applyNetUserProfile((const u8*)&work->peers_0x7488[slot].blob_0x20);
        postMediatorRecord(getInstance(), work->peers_0x7488[slot].blob_0x20.record_0x9C);
        work->used_0x7988[slot] = 1;
        strcpy(output->id_0x00.text_0x00, imported->id_0x00.text_0x00);
        strcpy(output->name_0x0A.text_0x00, work->peers_0x7488[slot].name_0x0A.text_0x00);
        memcpy(&output->blob_0x20, &work->peers_0x7488[slot].blob_0x20, sizeof(output->blob_0x20));
        output++;
        taken++;
        if (taken >= work->peer_count_0x62E8) {
            break;
        }
    }
    return work->peer_total_0x7994;
}

/* 0x80427EE4 (0x150): clears `count` cards, then fills them from the layer's friend list from friend `first` on;
 * returns how many it filled. */
s32 readFriendCards(NetFriendCard* out, s32 first, s32 count)
{
    NetFriendList* list;
    NetFriendRec* rec;
    NetFriendSession* session;
    s32 end;
    u32 status;
    u32 settings;
    s32 filled;
    s32 total;
    s32 i;
    NetFriendCard* card;

    if (net_ctrl_wk == NULL) {
        return 0;
    }
    for (card = out, i = 0; i < count; i++, card++) {
        memset(card, 0, sizeof(NetFriendCard));
    }
    list = &getNetworkLayerPat(getPatsObject(), 0)->friendList_6BC30;
    total = list->count_0x00;
    filled = 0;
    rec = &list->entries_0x04[first].rec_00;
    session = &list->entries_0x04[first].session_38;
    end = first + count;
    for (i = first; i < end; i++) {
        if (i >= total) {
            break;
        }
        out->valid_0x000 = 1;
        out->index_0x001 = i;
        formatNetId(out->id_0x003, &rec->id_0x00);
        strcpy(out->name_0x00D, rec->name_0x20);
        status = session->status_08;
        out->status_0x029 = status >> 24;
        out->status_low_0x11D = status & 0xFF;
        out->area_0x024 = (session->area_10 & 0xFFFF0000) >> 16;
        settings = session->settings_18;
        out->settings_0x128[0] = settings >> 24;
        out->settings_0x128[1] = (settings >> 16) & 0xFF;
        out->settings_0x128[2] = (settings >> 8) & 0xFF;
        out->settings_0x128[3] = settings & 0xFF;
        out->members_0x12C = session->members_20 >> 16;
        out++;
        filled++;
        /* both step one 0x5C-byte entry */
        rec = (NetFriendRec*)((NetFriendEntry*)rec + 1);
        session = (NetFriendSession*)((NetFriendEntry*)session + 1);
    }
    return filled;
}

/* 0x80428034 (0x190): clears `count` cards, then fills them from the member table of the community `selection` names
 * (none past the community count); returns how many it filled. */
s32 readCommunityMemberCards(const NetCommunitySelection* selection, NetFriendCard* out, s32 first, s32 count)
{
    NetFriendRoster* roster;
    NetFriendRec* rec;
    NetFriendSession* session;
    s32 end;
    u32 status;
    u32 settings;
    s32 total;
    s32 filled;
    s32 members;
    s32 i;
    NetFriendCard* card;
    NetCommunityRec* community;

    total = getNetworkLayerPat(getPatsObject(), 0)->communities_F1AC.count_0x00000;
    if (total == 0) {
        return 0;
    }
    if (total <= selection->community_0x60) {
        return 0;
    }
    /* the record's member table and sessions are one roster's two runs */
    community = getNetworkLayerPat(getPatsObject(), 0)->communities_F1AC.entries_0x00004;
    community += selection->community_0x60;
    roster = (NetFriendRoster*)&community->members_0x011C;
    for (card = out, i = 0; i < count; i++, card++) {
        memset(card, 0, sizeof(NetFriendCard));
    }
    members = roster->table_0000.count_0x000;
    filled = 0;
    rec = &roster->table_0000.entries_0x004[first];
    session = &roster->sessions_15E4[first];
    end = first + count;
    for (i = first; i < end; i++) {
        if (i >= members) {
            break;
        }
        out->valid_0x000 = 1;
        out->index_0x001 = i;
        formatNetId(out->id_0x003, &rec->id_0x00);
        strcpy(out->name_0x00D, rec->name_0x20);
        status = session->status_08;
        out->status_0x029 = status >> 24;
        out->status_low_0x11D = status & 0xFF;
        out->area_0x024 = (session->area_10 & 0xFFFF0000) >> 16;
        settings = session->settings_18;
        out->settings_0x128[0] = settings >> 24;
        out->settings_0x128[1] = (settings >> 16) & 0xFF;
        out->settings_0x128[2] = (settings >> 8) & 0xFF;
        out->settings_0x128[3] = settings & 0xFF;
        out->members_0x12C = session->members_20 >> 16;
        out++;
        filled++;
        rec++;
        session++;
    }
    return filled;
}

/* 0x804281C4 (0x44): the layer's community record `index`. */
NetCommunityRec* getCommunityRecord(s32 index)
{
    NetCommunityRec* entries = getNetworkLayerPat(getPatsObject(), 0)->communities_F1AC.entries_0x00004;

    return &entries[index];
}

/*
 * The message-table fill state.
 */
s32 getMessageTableState(void)
{
    return net_ctrl_wk->msg_state_0xC300;
}

/*
 * Clear the message-table fill state.
 */
void clearMessageTableState(void)
{
    net_ctrl_wk->msg_state_0xC300 = 0;
}

/*
 * Keeps the layer's current id for the later change checks.
 */
void saveLayerId(void)
{
    getNetworkLayerPat(getPatsObject(), 0)->exportLayerId_8C(&net_ctrl_wk->layer_id_0x618C);
}

/*
 * Compares the kept layer id with the current one: whether the server changed, the current server, city and
 * room, and the kept ones are copied to the seen keys.
 */
void readLayerIdChange(s32* changed, u32* server, s32* city, s32* room)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetLayerIdText kept;
    NetLayerIdText now;
    NetworkLayerId id;

    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(&work->layer_id_0x618C, (u8*)&kept, 16);
    getNetworkLayerPat(getPatsObject(), 0)->exportLayerId_8C(&id);
    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(&id, (u8*)&now, 16);
    if (kept.server_0x04 != now.server_0x04) {
        *changed = 1;
    } else {
        *changed = 0;
    }
    *server = now.server_0x04;
    *city = now.city_0x0A;
    *room = now.room_0x0C;
    work->seen_key_0xC310 = kept.server_0x04;
    work->seen_key_0xC314 = kept.city_0x0A;
    work->seen_key_0xC318 = kept.room_0x0C;
}

/* 0x8042835C (0x1DC): whether this player may enter the layer `target` (see the declaration for the codes). */
s32 checkLayerEntry(const NetworkLayerId* target, const NetUserProfile* profile)
{
    NetSrvRec* server = NULL;
    NetCtrlWk* work = net_ctrl_wk;
    NetServerConfig* config = &work->config_0x82D8;
    NetUserData* user;
    NetLayerIdText now;
    NetLayerIdText wanted;
    NetworkLayerId id;
    NetFilterRec* filter;
    NetSrvList* list;
    u32 i;

    user = (NetUserData*)get_userdata();
    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(target, (u8*)&wanted, 16);
    list = &work->server_list_0x660;
    for (i = 0; i < list->count_0x000; i++) {
        if (wanted.server_0x04 == list->entries_0x008[i].id_0x00) {
            server = &list->entries_0x008[i];
            break;
        }
    }
    if (server == NULL) {
        return 2;
    }
    getNetworkLayerPat(getPatsObject(), 0)->exportLayerId_8C(&id);
    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(&id, (u8*)&now, 16);
    if (wanted.server_0x04 == now.server_0x04 && wanted.city_0x0A == now.city_0x0A && wanted.room_0x0C == now.room_0x0C) {
        return 4;
    }
    if (user->hunter_rank_0x3DE4 < (s16)config->ranges_0x13AC[server->type_0x3C - 1LL].low_0x00 ||
        user->hunter_rank_0x3DE4 > (s16)config->ranges_0x13AC[server->type_0x3C - 1LL].high_0x02) {
        return 3;
    }
    if (profile != NULL && wanted.room_0x0C != 0) {
        filter = &config->filters_0x98C[profile->settings_0xF4[1]];
        if (filter->kind_0x1F == 1 &&
            (user->hunter_rank_0x3DE4 < filter->low_0x20 || user->hunter_rank_0x3DE4 > filter->high_0x22)) {
            return 3;
        }
    }
    if (wanted.city_0x0A == 0) {
        return 2;
    }
    return wanted.server_0x04 != now.server_0x04;
}

/*
 * How the current layer id differs from the kept one: 1 unchanged, 2/3 at server level (3 when the server
 * changed), 4 at city level, -1 otherwise.
 */
s32 classifyLayerIdChange(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetLayerIdText kept;
    NetLayerIdText now;
    NetworkLayerId id;

    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(&work->layer_id_0x618C, (u8*)&kept, 16);
    getNetworkLayerPat(getPatsObject(), 0)->exportLayerId_8C(&id);
    getNetworkLayerPat(getPatsObject(), 0);
    NetworkLayerIdExportTo(&id, (u8*)&now, 16);
    if (now.server_0x04 == kept.server_0x04 && now.city_0x0A == kept.city_0x0A && now.room_0x0C == kept.room_0x0C) {
        return 1;
    }
    if (now.city_0x0A == 0) {
        return (kept.server_0x04 != now.server_0x04) + 2;
    }
    if (now.room_0x0C == 0) {
        return 4;
    }
    return -1;
}

/* 0x80428628 (0xC8): copies the layer's friend list into the work record's list (each friend's id, name, valid byte
 * and session record). */
void refreshFriendList(void)
{
    NetFriendEntry* dst;
    const NetFriendEntry* src;
    u32 i;
    NetFriendList* list;
    NetworkLayerPat* layer;

    list = net_ctrl_wk->friend_list_0xC47C;
    layer = getNetworkLayerPat(getPatsObject(), 0);
    list->count_0x00 = layer->friendList_6BC30.count_0x00;
    i = 0;
    dst = list->entries_0x04;
    src = layer->friendList_6BC30.entries_0x04;
    for (; i < list->count_0x00; i++) {
        dst->rec_00.id_0x00.copyFrom((const u8*)&src->rec_00.id_0x00);
        memcpy(dst->rec_00.name_0x20, src->rec_00.name_0x20, sizeof(dst->rec_00.name_0x20));
        dst->rec_00.valid_0x35 = src->rec_00.valid_0x35;
        memcpy(&dst->session_38, &src->session_38, sizeof(dst->session_38));
        dst++;
        src++;
    }
}

/*
 * The message id of the layer's last error: the server's own reason inside the 50..75 detail range (or for
 * detail 95), else the id of the error code (0 for an unknown one).
 */
s32 getNetErrorMessageId(void)
{
    NetErrorTriple* error = &net_ctrl_wk->net_error_0x134;

    if (error != NULL) {
        if ((u32)(error->detail_0x4 - 50) <= 25 && error->reason_0x8 != 0x80000000) {
            return error->reason_0x8;
        }
        if (error->detail_0x4 == 95) {
            return error->reason_0x8;
        }
        switch (error->code_0x0) {
        case 0x80000002:
            return 11620;
        case 0x80050012:
            if (error->detail_0x4 == 0x70) {
                return 11621;
            }
            break;
        case 0x80050011:
            if (error->detail_0x4 == 0x70) {
                return 11622;
            }
            break;
        case 0x80050037:
            return 11623;
        case 0x80020001:
            return 11624;
        case 0x80000008:
        case 0x80050000:
            return 11625;
        case 0x80030000:
            return 11630;
        case 0x80030001:
            return 11631;
        case 0x80030002:
            return 11632;
        case 0x80030003:
            return 11633;
        case 0x80030004:
            return 11634;
        case 0x80030005:
            return 11635;
        case 0x80030011:
            return 11640;
        case 0x80030012:
            return 11641;
        case 0x80030013:
            return 11642;
        case 0x80030014:
            return 11643;
        case 0x80030015:
            return 11644;
        case 0x80030021:
            return 11650;
        case 0x80030022:
            return 11651;
        case 0x80030031:
            return 11660;
        case 0x80030032:
            return 11661;
        case 0x80030033:
            return 11662;
        case 0x80030034:
            return 11663;
        case 0x80030035:
            return 11664;
        case 0x80030036:
            return 11665;
        case 0x80030037:
            return 11666;
        case 0x80030038:
            return 11667;
        case 0x80030039:
            return 11668;
        case 0x8003003A:
            return 11669;
        case 0x8003003B:
            return 11670;
        case 0x8003003C:
            return 11671;
        case 0x8003003D:
            return 11672;
        case 0x8003003E:
            return 11673;
        case 0x8003003F:
            return 11674;
        case 0x80030040:
            return 11675;
        case 0x80030041:
            return 11676;
        case 0x80030042:
            return 11677;
        case 0x80030043:
            return 11678;
        case 0x80030044:
            return 11679;
        }
    }
    return 0;
}

/*
 * The socket library's allocator: a 32-byte aligned block of `size` from the network heap (NULL and a
 * report when it fails or `size` is not positive).
 */
/* untyped: byte range - a raw heap block */
void* soAlloc(u32 name, s32 size)
{
    void* block;

    if (size > 0) {
        OSLockMutex(game_mutex);
        block = MEMAllocFromExpHeapEx(net_exp_heap, size, 0x20);
        OSUnlockMutex(game_mutex);
        net_heap_free_size = getNetHeapFreeSize(net_exp_heap);
    } else {
        block = NULL;
    }
    if (block == NULL) {
        OSReport("so alloc fail\n");
    }
    return block;
}

/*
 * The network heap's allocatable size (a bare tail call).
 */
u32 getNetHeapFreeSize(MEMiHeapHead* heap)
{
    return MEMGetAllocatableSizeForExpHeapEx(heap, 4);
}

/*
 * The socket library's free: returns `block` to the network heap (a report when it is NULL or `size` is not
 * positive).
 */
/* untyped: byte range - a raw heap block */
void soFree(u32 name, void* block, s32 size)
{
    if (block != NULL && size > 0) {
        OSLockMutex(game_mutex);
        MEMFreeToExpHeap(net_exp_heap, block);
        OSUnlockMutex(game_mutex);
        net_heap_free_size = getNetHeapFreeSize(net_exp_heap);
        return;
    }
    OSReport("so free fail\n");
}

/*
 * The DWC library's allocator: a block of `size` aligned to `align` from the network heap (a report when it
 * fails).  A zero `size` returns `align` uninitialised, as the retail code does.
 */
/* untyped: byte range - a raw heap block */
void* dwcAlloc(u32 name, u32 size, s32 align)
{
    void* block;

    if (size != 0) {
        OSLockMutex(game_mutex);
        block = MEMAllocFromExpHeapEx(net_exp_heap, size, align);
        OSUnlockMutex(game_mutex);
        net_heap_free_size = getNetHeapFreeSize(net_exp_heap);
    }
    if (block == NULL) {
        OSReport("dwc alloc fail\n");
    }
    return block;
}

/*
 * The DWC library's free: returns `block` to the network heap (a report when it is NULL).
 */
/* untyped: byte range - a raw heap block */
void dwcFree(u32 name, void* block, u32 size)
{
    if (block != NULL) {
        OSLockMutex(game_mutex);
        MEMFreeToExpHeap(net_exp_heap, block);
        OSUnlockMutex(game_mutex);
        net_heap_free_size = getNetHeapFreeSize(net_exp_heap);
        return;
    }
    OSReport("dwc free fail\n");
}

/*
 * An empty query hook: always 0.
 */
s32 netNullQuery(void)
{
    return 0;
}

/*
 * An empty hook.
 */
void netNullHook(void)
{
}

/*
 * A stub taking the system record.
 */
void resetSystemState(struct SystemWork* system)
{
}

/* Points `net_ctrl_wk` at the work record and resets all of it: control state, session results, layer/pool records,
 * peer and message tables, fetch state, the MEM2 file buffers and the friend list built in place. */
void initWorkRecord(void)
{
    NetCtrlWk* work;
    u8* buffer;
    s32 i;

    work = net_ctrl_wk = &net_ctrl_work;
    work->pats_0x000 = NULL;
    work->session_manager_0x004 = NULL;
    work->layer_0x008 = NULL;
    work->community_0x00C = NULL;
    work->mode_0x010 = 0;
    work->state_0x011 = 0;
    work->flag_0x012 = 0;
    work->flag_0x013 = 0;
    work->entered_0x014 = 0;
    work->flag_0x015 = 0;
    work->flag_0x016 = 0;
    work->sub_state_0x017 = 0;
    work->cursor_0x01C = 0;
    work->repeat_0x02C = 0;
    work->step_0x018 = 0;
    work->cursor_0x020 = 0;
    work->repeat_0x030 = 0;
    work->substep_0x019 = 0;
    work->scroll_0x024 = 0;
    work->repeat_0x034 = 0;
    work->substep_0x01A = 0;
    work->cursor_0x028 = 0;
    work->repeat_0x038 = 0;
    work->field_0x03C = 0;
    work->server_slot_state_0x040[0] = 0;
    work->server_slot_state_0x040[1] = 0;
    work->server_slot_state_0x040[2] = 0;
    work->server_slot_state_0x040[3] = 0;
    work->profile_count_0x164 = 10;
    work->profiles_0x168 = net_profile_table;
    work->profile_index_0x170 = -1;
    work->field_0x16C = 0;
    work->ready_count_0x044 = 0;
    work->leave_0x048 = 0;
    work->flag_0x04C = 0;
    work->error_0x050 = 0;
    work->error_0x054 = 0;
    work->error_0x058 = 0;
    work->error_0x05C = 0;
    work->error_0x060 = 0;
    work->selected_server_0x06A = 0;
    work->flag_0x06B = 0;
    work->flag_0x06C = 0;
    work->field_0x070 = 0;
    work->server_index_0x074[0] = 0;
    work->server_index_0x074[1] = 0;
    work->server_index_0x074[2] = 0;
    work->server_index_0x074[3] = 0;
    for (i = 0; i < 44; i++) {
        work->results_0x078[i] = 0;
    }
    memset(&work->community_error_0x128, 0, 0x3C);
    work->status_0x174 = 0;
    work->row_count_0x178 = 0;
    work->page_count_0x45C = 0;
    memset(work->layer_results_0x6244, 0, 0xA4);
    work->sizes_0x6310[0] = 0;
    work->sizes_0x6310[1] = 0;
    work->sizes_0x6310[2] = 0;
    work->sizes_0x6310[3] = 0;
    memset(work->pool_0x6320, 0, 0x1048);
    for (i = 0; i < 0x40; i++) {
        work->arrA_0x7A98[i] = 0;
        work->arrB_0x7B98[i] = 0;
        work->arrC_0x7C98[i] = 0;
    }
    for (i = 0; i < 16; i++) {
        work->entries_0x7CD8[i].index_0x01 = i;
    }
    memset(&work->session_request_0x829C, 0, 0x20);
    work->layer_state_0x064 = 0;
    work->flag_0x068 = 0;
    work->flag_0x069 = 0;
    work->flag_0xBF2C = 0;
    work->flag_0xBF2D = 0;
    work->flag_0xBF2E = 0;
    work->selected_server_0x06A = -1;
    work->flag_0x06B = -1;
    work->flag_0x06C = -1;
    work->sizes_0x6310[0] = 0x2E0;
    work->sizes_0x6310[1] = 0x200;
    work->sizes_0x6310[2] = 0x2260;
    system_w.net_result_wait_0x8c1 = 0;
    work->screen_0xC150 = 0;
    work->flag_0xC151 = 0;
    work->action_0xC152 = 0;
    work->error_code_0xC258 = 0;
    work->sub_error_0xC259 = 0;
    work->idle_frames_0xC364 = 0;
    work->settings_0x6210[0] = -1;
    work->settings_0x6210[1] = -1;
    work->settings_0x6210[2] = -1;
    work->settings_0x6210[3] = -1;
    work->flag_0xC1BD = 0;
    work->account_name_0xC0C4[0] = 0;
    work->nickname_0xC104[0] = 0;
    work->flag_0xC368 = 0;
    work->idle_hold_0xC360 = 0;
    work->idle_press_0xC362 = 0;
    work->idle_frames_0xC364 = 0;
    work->timeout_0xC36C = 0;
    work->field_0xC370 = 0;
    work->field_0xC374 = 0;
    work->flag_0xC369 = 0;
    work->flag_0xC1BE = 0;
    work->flag_0xC1BF = 0;
    for (i = 0; i < 0x40; i++) {
        memset(&work->events_0x7996[i], 0, 4);
    }
    for (i = 0; i < 4; i++) {
        memset(&work->peers_0x7488[i], 0, sizeof(NetPeerRec));
    }
    s32* timeouts = work->fetch_timeouts_0xC37C;
    timeouts[0] = 0;
    timeouts[1] = 0;
    timeouts[2] = 0;
    timeouts[3] = 0;
    timeouts[4] = 0;
    timeouts[5] = 0;
    timeouts[6] = 0;
    timeouts[7] = 0;
    work->flag_0xC379 = 0;
    strcpy(work->player_name_0xC1C8, system_w.player_name_0x8a3);
    work->flag_0x82C4 = 0;
    work->flag_0x82C6 = 0;
    work->flag_0x82C5 = 0;
    work->flag_0x82C7 = 0;
    work->flag_0x82C8 = 0;
    work->flag_0xC3F0 = 0;
    work->flag_0xC3F2 = 0;
    memset(&work->config_0x82D8, 0, sizeof(NetServerConfig));
    memset(&work->times_0x96E4, 0, sizeof(NetRaidTimes));
    memset(&work->bigdata_0x96F0, 0, sizeof(NetBigData));
    memset(&work->notice_0x9FF4, 0, sizeof(NetServerNotice));
    work->fetch_sums_0xA0E4[0] = 0;
    work->fetch_sums_0xA0E4[1] = 0;
    work->fetch_sums_0xA0E4[2] = 0;
    work->fetch_sums_0xA0E4[3] = 0;
    memset(work->community_results_0xA144, 0, 0x6C);
    work->roster_0xA1B8.count_00 = 0;
    work->field_0xC154 = 0;
    memset(&work->screen_0xC158, 0, 4);
    memset(work->flags_0xC1C0, 0, sizeof(work->flags_0xC1C0));
    work->field_0xC28C = 0;
    buffer = (u8*)0x9002FF60;
    memset(buffer, 0, 0x8000);
    for (i = 0; i < 10; i++) {
        work->file_buffers_0xC39C[i] = buffer;
        buffer += 0x400;
    }
    work->staging_0xC3EC = buffer;
    memset(work->file_sums_0xC3C4, 0, sizeof(work->file_sums_0xC3C4));
    memset(&lobby_state_block, 0, sizeof(lobby_state_block));
    work->friend_list_0xC47C = new ((void*)0x90017F60) NetFriendList;
    work->friend_list_0xC47C->count_0x00 = 0;
    work->flag_0xC480 = 0;
    work->timeout_0xC484 = 0;
    work->field_0xC498 = 0;
    work->flag_0xC499 = 0;
    work->flag_0xC49A = 0;
    work->flag_0xC49B = 0;
    work->flag_0xC49C = 0;
    work->flag_0xC49D = 0;
    work->flag_0xC49E = 0;
    work->field_0xC4A0 = 0;
    work->flag_0xC49F = 0;
    work->flags_0xC4A4[0] = 0;
    work->flags_0xC4A4[1] = 0;
    work->flags_0xC4A4[2] = 0;
    work->flags_0xC4A4[3] = 0;
}

/*
 * Allocates the work record's text-layout block and clears it.
 */
void allocateDialogRecord(void)
{
    net_ctrl_work.text_layout_0xC144 = (NetTextTagState*)work_mem_alloc(0x314);
    memset(net_ctrl_work.text_layout_0xC144, 0, 0x314);
}

/* Brings the network control up: work record, network heap, the Pat library's allocators and identity, the optional
 * terms check, the three Pat layers, then the dialog and text-layout records and the transfer mode. */
void initNetworkPatControl(void)
{
    NetCtrlWk* work = &net_ctrl_work;
    PatLibraryParams params;

    net_ctrl_wk = work;
    initWorkRecord();
    work->field_0xC28C = 0;
    if (work->field_0xC28C > 0) {
        memcpy(work->player_name_0xC1C8, work->save_name_0xC1D3, sizeof(work->save_name_0xC1D3));
    } else {
        work->field_0xC28C = work->query_0xC288();
    }
    system_w.field_0x86b = 1;
    work->pats_0x000 = &net_pats_object;
    if (net_exp_heap == NULL) {
        net_exp_heap = (MEMiHeapHead*)MEMCreateExpHeapEx((void*)0x93578000, 0x68000, 4);
    }
    copySoAllocator(&params.so_allocator_0x00, &pat_so_allocator);
    params.flags_0x08 = 0;
    params.alloc_0x0C = dwcAlloc;
    params.free_0x10 = dwcFree;
    params.game_name_0x14 = "mh3uswii";
    params.game_code_0x18 = 'RMHE';
    params.product_0x1C = 2900;
    params.secret_0x20 = "IwkoVF";
    params.extra_0x24 = "";
    params.settings_0x28 = &work->pat_settings_0xC208;
    initNetworkLibrary(getPatsObject(), (sNetworkLibraryInitParam*)&params);
    if (get_option_cfg(28) == 1) {
        initMediatorTerms(getInstance(), (void*)0x90037F60, 0x4400);
        if (getMediatorTermsStatus(getInstance()) == 1) {
            work->flag_0xC499 = 1;
            if (isTermsCheckFinished(getPatTerms()) == 0) {
                work->flag_0xC49A = 0;
            } else {
                work->flag_0xC49A = 1;
                work->flag_0xC499 = 0;
            }
        } else {
            work->flag_0xC499 = 0;
        }
    } else {
        work->flag_0xC499 = 0;
    }
    work->layer_0x008 = new NetworkLayerPat;
    work->session_manager_0x004 = new NetworkSessionManagerPat;
    work->community_0x00C = new NetworkCommunityPat;
    setNetworkLayerPat(getPatsObject(), work->layer_0x008);
    setNetworkSessionManagerPat(getPatsObject(), work->session_manager_0x004);
    setNetworkCommunityPat(getPatsObject(), work->community_0x00C);
    resetControlState();
    work->dialog_0xBF30 = work->create_dialog_0xC25C(work);
    allocateDialogRecord();
    system_w.net_active_0x7d4 = 0;
    system_w.transfer_mode_0xa50 = 1;
    system_w.transfer_flag_0xa51 = 0;
    system_w.transfer_level_0xa52 = 4;
    setMediatorTransferLevel(getInstance(), system_w.transfer_level_0xa52);
}

/*
 * Whether the terms object has reached its finished state (20).
 */
u32 isTermsCheckFinished(struct PatTerms* terms)
{
    return terms->state_0x0C == 20;
}

/*
 * Copies a socket allocator pair.
 */
void copySoAllocator(PatSoAllocator* dst, const PatSoAllocator* src)
{
    dst->alloc_0x00 = src->alloc_0x00;
    dst->free_0x04 = src->free_0x04;
}

/*
 * Runs the result callback the work record holds, when there is a work record.
 */
void invokeResultCallback(void)
{
    if (net_ctrl_wk != NULL) {
        net_ctrl_wk->result_callback_0xC264();
    }
}

/*
 * Clears the control's state bytes, cursors, server slots, error words and the selected profile.
 */
void resetControlFields(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    work->mode_0x010 = 0;
    work->state_0x011 = 0;
    work->flag_0x012 = 0;
    work->flag_0x013 = 0;
    work->entered_0x014 = 0;
    work->flag_0x015 = 0;
    work->flag_0x016 = 0;
    work->sub_state_0x017 = 0;
    work->cursor_0x01C = 0;
    work->repeat_0x02C = 0;
    work->step_0x018 = 0;
    work->cursor_0x020 = 0;
    work->repeat_0x030 = 0;
    work->substep_0x019 = 0;
    work->scroll_0x024 = 0;
    work->repeat_0x034 = 0;
    work->substep_0x01A = 0;
    work->cursor_0x028 = 0;
    work->repeat_0x038 = 0;
    work->field_0x03C = 0;
    work->server_slot_state_0x040[0] = 0;
    work->server_slot_state_0x040[1] = 0;
    work->server_slot_state_0x040[2] = 0;
    work->server_slot_state_0x040[3] = 0;
    work->profile_index_0x170 = -1;
    work->ready_count_0x044 = 0;
    work->selected_server_0x06A = 0;
    work->flag_0x06B = 0;
    work->flag_0x06C = 0;
    work->field_0x070 = 0;
    work->error_0x050 = 0;
    work->error_0x054 = 0;
    work->error_0x058 = 0;
    work->error_0x05C = 0;
    work->error_0x060 = 0;
    work->flag_0x04C = 0;
}

/*
 * The reflect callback the mediator is handed: records the result of a server-list (3), page-list (0x8001),
 * status (0x8000) or plain (1, 2) request, and the error triple of a failed one.
 */
/* untyped: caller-owned payload - the mediator's event payload words */
void patReflectCallback(s32 command, s32 unused, s32 result, s32 count, void* payload, void* unused2)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (result < 0 && payload != NULL) {
        work->reflect_error_0x14C = *(NetFetchError*)payload;
    }
    switch (command) {
    case 0x8000:
        work->status_0x174 = result;
        break;
    case 3:
        if (result < 0) {
            work->status_0x174 = result;
        } else {
            work->row_count_0x178 = (count < 8) ? count : 8;
            if (work->row_count_0x178 != 0) {
                memcpy(work->rows_0x17C, payload, work->row_count_0x178 * sizeof(NetRowRec));
            }
            work->status_0x174 = 1;
        }
        break;
    case 0x8001:
        if (result < 0) {
            work->status_0x174 = result;
        } else {
            work->page_count_0x45C = (count < 8) ? count : 8;
            if (work->page_count_0x45C != 0) {
                memcpy(work->page_records_0x460, payload, work->page_count_0x45C << 6);
            }
            work->status_0x174 = 1;
        }
        break;
    case 1:
        if (result < 0) {
            work->status_0x174 = result;
        } else {
            work->status_0x174 = 1;
        }
        break;
    case 2:
        if (result < 0) {
            work->status_0x174 = result;
        } else {
            work->status_0x174 = 1;
        }
        break;
    }
}

/*
 * Hands the reflect callback to the pat interface (unless the system says not to), resets the message
 * table and the session-close state, and clears the control's state bytes.
 */
void resetControlState(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (system_w.field_0x86A == 0) {
        setPatReflectPageRange((PatInterface*)getInstance_(), (u32)patReflectCallback, 0);
    }
    installLayerCallback();
    installSessionCallback();
    installCommunityCallback();
    work->sub_state_0x017 = 0;
    work->step_0x018 = 0;
    work->substep_0x019 = 0;
    work->substep_0x01A = 0;
}

/*
 * Drops the three Pat layer pointers, destroys the network heap and shuts the network sound down.
 */
void resetPatInterfaces(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    work->mode_0x010 = 0;
    if (work->session_manager_0x004 != NULL) {
        work->session_manager_0x004 = NULL;
    }
    work->state_0x011 = 0;
    if (work->layer_0x008 != NULL) {
        work->layer_0x008 = NULL;
    }
    work->flag_0x012 = 0;
    if (work->community_0x00C != NULL) {
        work->community_0x00C = NULL;
    }
    work->flag_0x013 = 0;
    if (net_exp_heap != NULL) {
        MEMDestroyExpHeap(net_exp_heap);
        net_exp_heap = NULL;
    }
    system_w.net_active_0x7d4 = 0;
    clearReverbWorkArea();
}

/*
 * The per-frame network hook: while the system allows it and the control is live, it flags the soft
 * reset, drives the Pat holder and updates the control.
 */
void runNetworkFrame(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (system_w.field_0x86b != 0 && work->pats_0x000 != NULL) {
        setSoftresetFlag(true);
        updateNetworkPat(getPatsObject());
        NetCtrlWk::updateIfActive();
    }
}

/*
 * Hands the network time, the schedule phase and the schedule period to the lobby clock.
 */
void syncScheduleClock(NetCtrlWk* work)
{
    u32 time = NetCtrlWk::getNetworkTime();
    f32 phase = NetCtrlWk::getSchedulePhase();

    syncItemListClock(time, work->config_0x82D8.schedule_0x304.period_0x04, phase);
}

/*
 * A stub.
 */
void resetFailureState(NetCtrlWk* work)
{
}

/*
 * The per-frame timer tick: counts the lobby's timers and the two fetch timeouts down to zero.
 */
void tickPatControl(void)
{
    s32 i;
    NetCtrlWk* work = net_ctrl_wk;

    for (i = 0; i < lobby_state_block.timer_count_0x16D0; i++) {
        if (lobby_state_block.timers_0x16D4[i].timer_0x20 != 0) {
            lobby_state_block.timers_0x16D4[i].timer_0x20--;
        }
    }
    if (work->timeout_0xC484 > 0) {
        work->timeout_0xC484--;
    }
    if (work->timeout_0xC36C > 0) {
        work->timeout_0xC36C--;
    }
}

/*
 * Clears the refresh timeout when either view key differs from the one last seen.
 */
void clearRefreshTimeoutOnChange(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work->view_key_0xC304 != work->seen_key_0xC310 || work->view_key_0xC308 != work->seen_key_0xC314) {
        work->timeout_0xC484 = 0;
    }
}

/*
 * Clears the refresh timeout.
 */
void clearRefreshTimeout(void)
{
    net_ctrl_wk->timeout_0xC484 = 0;
}

/*
 * Clears the big-data fetch timeout.
 */
void clearBigDataTimeout(void)
{
    net_ctrl_wk->timeout_0xC36C = 0;
}

/*
 * Raises the network error: flags it, sends the control to its shutdown state (0x5A) and tells the system.
 */
void setErrorHappened(NetCtrlWk* work)
{
    work->flag_0xBF2D = 1;
    work->sub_state_0x017 = 0x5A;
    work->step_0x018 = 0;
    system_w.net_result_wait_0x8c1 = 1;
}

/*
 * Stores `code` and sends the control to its shutdown state.
 */
void abortNetworkControl(NetCtrlWk* work, u8 code)
{
    work->flag_0xBF2E = code;
    work->sub_state_0x017 = 0x5A;
    work->step_0x018 = 0;
}

/*
 * Turns the current state into its failure state (0x0F -> 0x24, 0x17 -> 0x25) at step 0x0F.
 */
void failNetworkControl(NetCtrlWk* work)
{
    if (work->sub_state_0x017 == 0x0F) {
        sendCheckRequest(1);
        work->sub_state_0x017 = 0x24;
    }
    if (work->sub_state_0x017 == 0x17) {
        work->sub_state_0x017 = 0x25;
    }
    work->step_0x018 = 0x0F;
}

/*
 * Whether a terms update is running: the check is pending, not done, and the update is in flight (2).
 */
u32 isTermsUpdateRunning(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work->flag_0xC499 == 1 && work->flag_0xC49A == 0 && work->flag_0xC49E == 2) {
        return TRUE;
    }
    return FALSE;
}

/*
 * The terms-check result byte, or 0 when there is no work record.
 */
u8 getTermsCheckDone(void)
{
    if (net_ctrl_wk == NULL) {
        return 0;
    }
    return net_ctrl_wk->flag_0xC49A;
}

/*
 * Moves a finished terms check (1) on to acknowledged (2).
 */
void acknowledgeTermsCheck(void)
{
    if (net_ctrl_wk != NULL && net_ctrl_wk->flag_0xC49A == 1) {
        net_ctrl_wk->flag_0xC49A = 2;
    }
}

#ifdef __cplusplus
}
#endif

/* The work-record singleton itself (`.sbss:0x80794CF8`, 4 B).  Its owner TU is unregistered and every
 * function in this band dereferences it, so this unit claims the range (rule 12) and defines it here;
 * the 0x80423E74 band above reaches the same row through the header's `extern`. */
NetCtrlWk* net_ctrl_wk;

/* The arena base (`.sbss` 0x80794CEC) and the frame stamp of the last layer re-entry (`.sbss` 0x80794CE8). */
u8* net_arena_base;
u32 net_peer_join_stamp;

/* The work record itself (`.bss` 0x806D3790, 0xC4A8 B; `initNetworkPatControl` points `net_ctrl_wk` at it)
 * and the network heap handle (`.sbss` 0x80794CF4). */
NetCtrlWk net_ctrl_work;
MEMiHeapHead* net_exp_heap;

/* The Pat holder (`.bss` 0x806DFC44, built by its owner's constructor 0x80419AD4). */
NetworkPat net_pats_object;

/* The party table `net_ctrl_work.profiles_0x168` points at (`.bss` 0x806DFC68, 10 x 0x2B4). */
NetProfileRec net_profile_table[10];

/* The socket allocator pair handed to the Pat library (`.sdata` 0x807939A8). */
PatSoAllocator pat_so_allocator = { soAlloc, soFree };

/* The localized error message table and its length (`.sbss` 0x80794CF0 / 0x80794D00). */
char** net_err_msg_tbl_adrs;
u16 net_err_msg_num;

/* The network heap's allocatable size after the last allocation or free (`.sbss` 0x80794CFC). */
u32 net_heap_free_size;

/* The Nintendo Class 2 CA certificate (DER, 0x39C bytes) the pat interface pins for its secure
 * connections, and the length handed to it (the map's 0x80571EA0 `.rodata` blob and 0x807939A0
 * `.sdata` word). */
const u8 pat_ca_cert[0x3A0] = {
    0x30, 0x82, 0x03, 0x98, 0x30, 0x82, 0x03, 0x01, 0xA0, 0x03, 0x02, 0x01, 0x02, 0x02, 0x01, 0x01,
    0x30, 0x0D, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x05, 0x05, 0x00, 0x30,
    0x81, 0x95, 0x31, 0x0B, 0x30, 0x09, 0x06, 0x03, 0x55, 0x04, 0x06, 0x13, 0x02, 0x55, 0x53, 0x31,
    0x13, 0x30, 0x11, 0x06, 0x03, 0x55, 0x04, 0x08, 0x13, 0x0A, 0x57, 0x61, 0x73, 0x68, 0x69, 0x6E,
    0x67, 0x74, 0x6F, 0x6E, 0x31, 0x21, 0x30, 0x1F, 0x06, 0x03, 0x55, 0x04, 0x0A, 0x13, 0x18, 0x4E,
    0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x20, 0x6F, 0x66, 0x20, 0x41, 0x6D, 0x65, 0x72, 0x69,
    0x63, 0x61, 0x20, 0x49, 0x6E, 0x63, 0x2E, 0x31, 0x0C, 0x30, 0x0A, 0x06, 0x03, 0x55, 0x04, 0x0B,
    0x13, 0x03, 0x4E, 0x4F, 0x41, 0x31, 0x1C, 0x30, 0x1A, 0x06, 0x03, 0x55, 0x04, 0x03, 0x13, 0x13,
    0x4E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x20, 0x43, 0x6C, 0x61, 0x73, 0x73, 0x20, 0x32,
    0x20, 0x43, 0x41, 0x31, 0x22, 0x30, 0x20, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01,
    0x09, 0x01, 0x16, 0x13, 0x63, 0x61, 0x40, 0x6E, 0x6F, 0x61, 0x2E, 0x6E, 0x69, 0x6E, 0x74, 0x65,
    0x6E, 0x64, 0x6F, 0x2E, 0x63, 0x6F, 0x6D, 0x30, 0x1E, 0x17, 0x0D, 0x30, 0x37, 0x30, 0x36, 0x31,
    0x35, 0x31, 0x39, 0x33, 0x34, 0x33, 0x33, 0x5A, 0x17, 0x0D, 0x34, 0x39, 0x31, 0x32, 0x32, 0x38,
    0x31, 0x32, 0x30, 0x30, 0x30, 0x30, 0x5A, 0x30, 0x81, 0x95, 0x31, 0x0B, 0x30, 0x09, 0x06, 0x03,
    0x55, 0x04, 0x06, 0x13, 0x02, 0x55, 0x53, 0x31, 0x13, 0x30, 0x11, 0x06, 0x03, 0x55, 0x04, 0x08,
    0x13, 0x0A, 0x57, 0x61, 0x73, 0x68, 0x69, 0x6E, 0x67, 0x74, 0x6F, 0x6E, 0x31, 0x21, 0x30, 0x1F,
    0x06, 0x03, 0x55, 0x04, 0x0A, 0x13, 0x18, 0x4E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x20,
    0x6F, 0x66, 0x20, 0x41, 0x6D, 0x65, 0x72, 0x69, 0x63, 0x61, 0x20, 0x49, 0x6E, 0x63, 0x2E, 0x31,
    0x0C, 0x30, 0x0A, 0x06, 0x03, 0x55, 0x04, 0x0B, 0x13, 0x03, 0x4E, 0x4F, 0x41, 0x31, 0x1C, 0x30,
    0x1A, 0x06, 0x03, 0x55, 0x04, 0x03, 0x13, 0x13, 0x4E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F,
    0x20, 0x43, 0x6C, 0x61, 0x73, 0x73, 0x20, 0x32, 0x20, 0x43, 0x41, 0x31, 0x22, 0x30, 0x20, 0x06,
    0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x09, 0x01, 0x16, 0x13, 0x63, 0x61, 0x40, 0x6E,
    0x6F, 0x61, 0x2E, 0x6E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x2E, 0x63, 0x6F, 0x6D, 0x30,
    0x81, 0x9F, 0x30, 0x0D, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D, 0x01, 0x01, 0x01, 0x05,
    0x00, 0x03, 0x81, 0x8D, 0x00, 0x30, 0x81, 0x89, 0x02, 0x81, 0x81, 0x00, 0xB4, 0xA8, 0x0F, 0xE3,
    0x80, 0x02, 0xA7, 0xAD, 0xFB, 0x59, 0x9D, 0xE1, 0x92, 0x9D, 0x19, 0x7B, 0x62, 0x00, 0x96, 0xCE,
    0x13, 0x2E, 0x5B, 0x83, 0xC0, 0x33, 0x26, 0xA6, 0x39, 0x34, 0xAC, 0x8E, 0xE7, 0x7F, 0x69, 0x7E,
    0xD4, 0xC0, 0x7C, 0xB7, 0x60, 0x86, 0xAF, 0xB6, 0x45, 0x06, 0x36, 0xE4, 0x5D, 0xEA, 0xED, 0x15,
    0x54, 0x36, 0x1D, 0x57, 0xB6, 0x9E, 0x0E, 0x07, 0x43, 0x62, 0x10, 0xEE, 0x35, 0xC2, 0x41, 0x34,
    0x38, 0xD0, 0xDD, 0x52, 0xAE, 0x86, 0xFD, 0x0C, 0x9D, 0x29, 0xFA, 0x3E, 0xB6, 0xBB, 0xD9, 0x51,
    0x38, 0x26, 0x24, 0x87, 0xA2, 0x20, 0x37, 0x4E, 0x8E, 0xBC, 0xD1, 0x04, 0x5B, 0x98, 0x18, 0x7E,
    0xA8, 0x54, 0xFD, 0xD0, 0xBF, 0xA6, 0x1B, 0x48, 0x0E, 0xE6, 0x19, 0xB4, 0xDF, 0xC4, 0x3F, 0x8A,
    0x19, 0xCE, 0xA0, 0x14, 0x23, 0xB1, 0x47, 0x12, 0x2C, 0x1E, 0x8C, 0xA7, 0x02, 0x03, 0x01, 0x00,
    0x01, 0xA3, 0x81, 0xF5, 0x30, 0x81, 0xF2, 0x30, 0x1D, 0x06, 0x03, 0x55, 0x1D, 0x0E, 0x04, 0x16,
    0x04, 0x14, 0xCB, 0x40, 0x16, 0x7C, 0xB1, 0x37, 0x2B, 0x26, 0x5A, 0x35, 0xDE, 0xBE, 0xF1, 0x5B,
    0x50, 0x8A, 0x8D, 0x0C, 0xD4, 0xBD, 0x30, 0x81, 0xC2, 0x06, 0x03, 0x55, 0x1D, 0x23, 0x04, 0x81,
    0xBA, 0x30, 0x81, 0xB7, 0x80, 0x14, 0xCB, 0x40, 0x16, 0x7C, 0xB1, 0x37, 0x2B, 0x26, 0x5A, 0x35,
    0xDE, 0xBE, 0xF1, 0x5B, 0x50, 0x8A, 0x8D, 0x0C, 0xD4, 0xBD, 0xA1, 0x81, 0x9B, 0xA4, 0x81, 0x98,
    0x30, 0x81, 0x95, 0x31, 0x0B, 0x30, 0x09, 0x06, 0x03, 0x55, 0x04, 0x06, 0x13, 0x02, 0x55, 0x53,
    0x31, 0x13, 0x30, 0x11, 0x06, 0x03, 0x55, 0x04, 0x08, 0x13, 0x0A, 0x57, 0x61, 0x73, 0x68, 0x69,
    0x6E, 0x67, 0x74, 0x6F, 0x6E, 0x31, 0x21, 0x30, 0x1F, 0x06, 0x03, 0x55, 0x04, 0x0A, 0x13, 0x18,
    0x4E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x20, 0x6F, 0x66, 0x20, 0x41, 0x6D, 0x65, 0x72,
    0x69, 0x63, 0x61, 0x20, 0x49, 0x6E, 0x63, 0x2E, 0x31, 0x0C, 0x30, 0x0A, 0x06, 0x03, 0x55, 0x04,
    0x0B, 0x13, 0x03, 0x4E, 0x4F, 0x41, 0x31, 0x1C, 0x30, 0x1A, 0x06, 0x03, 0x55, 0x04, 0x03, 0x13,
    0x13, 0x4E, 0x69, 0x6E, 0x74, 0x65, 0x6E, 0x64, 0x6F, 0x20, 0x43, 0x6C, 0x61, 0x73, 0x73, 0x20,
    0x32, 0x20, 0x43, 0x41, 0x31, 0x22, 0x30, 0x20, 0x06, 0x09, 0x2A, 0x86, 0x48, 0x86, 0xF7, 0x0D,
    0x01, 0x09, 0x01, 0x16, 0x13, 0x63, 0x61, 0x40, 0x6E, 0x6F, 0x61, 0x2E, 0x6E, 0x69, 0x6E, 0x74,
    0x65, 0x6E, 0x64, 0x6F, 0x2E, 0x63, 0x6F, 0x6D, 0x82, 0x01, 0x01, 0x30, 0x0C, 0x06, 0x03, 0x55,
    0x1D, 0x13, 0x04, 0x05, 0x30, 0x03, 0x01, 0x01, 0xFF, 0x30, 0x0D, 0x06, 0x09, 0x2A, 0x86, 0x48,
    0x86, 0xF7, 0x0D, 0x01, 0x01, 0x05, 0x05, 0x00, 0x03, 0x81, 0x81, 0x00, 0x9C, 0x87, 0x51, 0xC1,
    0xE2, 0x26, 0x99, 0xC6, 0x97, 0x01, 0x3F, 0x5E, 0x89, 0xD9, 0x06, 0x28, 0x06, 0xB5, 0xA6, 0xC9,
    0xA4, 0x6F, 0xEA, 0xFE, 0xB2, 0xA8, 0x8A, 0x19, 0x08, 0x2A, 0xA9, 0xD3, 0x21, 0xB9, 0xCA, 0xFF,
    0xD0, 0x10, 0xE3, 0x45, 0x54, 0x65, 0x18, 0x1E, 0xBA, 0x96, 0x34, 0x6D, 0xDB, 0x0D, 0xAE, 0x7A,
    0x16, 0x4B, 0xAD, 0x4B, 0xA3, 0x3A, 0x44, 0xAE, 0x78, 0x73, 0x24, 0x70, 0xAD, 0xC7, 0x4E, 0x5A,
    0x63, 0x71, 0x56, 0x6E, 0x45, 0x5A, 0x63, 0x53, 0x09, 0xC2, 0xCF, 0x91, 0x48, 0x23, 0x3F, 0x43,
    0xC1, 0x6C, 0x9D, 0x78, 0x44, 0x93, 0x66, 0x40, 0xD8, 0x83, 0xC3, 0x98, 0xE3, 0xC9, 0x83, 0x9D,
    0x62, 0xBC, 0x38, 0x84, 0x46, 0x83, 0x45, 0x26, 0x7C, 0x27, 0x74, 0x25, 0x3B, 0xB3, 0x03, 0x66,
    0xD4, 0xD6, 0x19, 0xFE, 0x76, 0xD8, 0xD9, 0x6A, 0x99, 0x1C, 0x60, 0xE7, 0x00, 0x00, 0x00, 0x00,
};
s32 pat_ca_cert_size = 0x39C;

/* This unit's own functions are members of `NetCtrlWk` (and of the small records below) or
 * free helpers; each is declared in `Network/network_pat_control.h`. */

/*
 * The per-frame update of the online control: it services the queued action, then runs the state machine
 * selected by `sub_state_0x017` (login, server select, city select, lobby entry and shutdown).
 */
#pragma push
#pragma opt_common_subs off
#pragma opt_loop_invariants off
#pragma opt_optimizecontrolflow off
#pragma opt_strength_reduction off
void updateNetworkPatControl(void)
{
    NetCtrlWk* work;
    u16 pressed;
    u16 held;
    NetListMenu* menu;
    NetDialog* dialog;
    u8 sub_state;

    work = net_ctrl_wk;
    menu = work->list_0xBF34;
    dialog = work->dialog_0xBF30;
    pressed = Psw[0].button_0x2C0.pressed_0x04;
    held = Psw[0].button_0x2C0.held_0x14 | pressed;

    if (work->sub_state_0x017 != 0x21 && work->flag_0xC1BF != 1 && work->flag_0xC1BE != 1 &&
        work->sub_state_0x017 < 0x32 &&
        (work->error_0x054 != 0 || work->error_0x058 != 0 || work->error_0x05C != 0 || work->error_0x060 != 0 ||
         work->error_code_0xC258 != 0)) {
        setErrorHappened(work);
    }
    if (work->flag_0xC499 == 1 && work->flag_0xC49A == 0) {
        if (isTermsCheckFinished(getPatTerms()) == 1) {
            work->flag_0xC49A = 1;
            work->flag_0xC499 = 0;
        }
    }
    tickPatControl();
    switch (work->action_0xC152) {
    case 1:
        runPendingAction1();
        break;
    case 3:
        if (work->error_0x05C == 0) {
            work->community_results_0xA144[18] = 0;
            buildRosterSync(&work->roster_sync_0x61CC);
            getNetworkCommunityPat(getPatsObject(), 0)->syncFriends(&work->roster_sync_0x61CC);
        }
        break;
    case 4:
        net_session_close_start();
        break;
    case 5:
        runPendingAction5();
        break;
    case 6:
        runPendingAction6();
        break;
    case 7:
        runPendingAction7();
        break;
    case 8:
        runPendingAction8();
        break;
    case 2:
        getNetworkSessionManagerPat(getPatsObject(), 0)->setCircleRecords((const u8*)&work->circle_records_0xC3F4, 0x88);
        break;
    }
    work->action_0xC152 = 0;
    if (work->flag_0xC499 != 0 && work->flag_0xC49A == 0) {
        if (work->flag_0xC49E == 1) {
            if (isTermsUpdateFinished(getPatTerms()) == 1) {
                work->flag_0xC49E = 2;
                setTransferMode(0);
            }
        }
        if (work->flag_0xC49E == 3) {
            work->flag_0xC49E = 0;
        }
    }
    sub_state = work->sub_state_0x017;
    /* `continue` re-dispatches: the roster steps (0x1F) run the city frame (0x19), step 0x64 drops back to step 0. */
    for (;;) {
        switch (sub_state) {
        case 0x0:
            switch (work->step_0x018) {
            case 0:
                startBootLoad();
                work->step_0x018++;
                /* fallthrough */
            case 1: {
                s32 result = pollBootLoad();

                if (result != 0) {
                    if (result == 1) {
                        work->sub_state_0x017 = 2;
                    } else {
                        work->step_0x018++;
                    }
                }
                return;
            }
            case 2:
                work->sub_state_0x017 = 2;
                return;
            }
            break;
        case 0x2:
            getNetworkLogger()->setLevel_18(3);
            if (getInstance_() != NULL) {
                if (isMessageRestricted(getInstance()) != 0) {
                    abortNetworkControl(work, 1);
                    return;
                }
                resetMediatorState(getInstance());
                updateOpeningState(getInstance(), 1, 0x9003C360, 0x4000);
                updateOpeningState(getInstance(), 2, 0x90040360, 0x4000);
                work->callback_0xC268();
                setReflectPageRange(getInstance(), (u32)patReflectCallback, 0);
                setReflectField30(getInstance(), 3);
                {
                    s32 event;

                    getInstance();
                    event = dispatchReflectEvent();

                    setReflectField34(getInstance(), event);
                }
                work->group_0xC494 = language_group_table[system_w.field_0x09 * 2];
                work->group_max_0xC490 = language_group_table[system_w.field_0x09 * 2 + 1];
                setReflectField38(getInstance(), work->group_max_0xC490);
                setReflectName3C(getInstance(), work->player_name_0xC1C8);
                setReflectName5C(getInstance(), work->support_code_0xC1DE);
                updateTermVersion(getInstance(), 0);
                updatePatInterface180(getInstance(), (u32)pat_server_host, (u32)pat_ca_cert, pat_ca_cert_size);
                resetFailureState(work);
            }
            work->status_0x174 = 0;
            work->sub_state_0x017 = 0x96;
            return;
        case 0x96:
            work->status_0x174 = 0;
            resetMediatorFlags(getInstance());
            work->sub_state_0x017 = 0x97;
            return;
        case 0x97:
            if (work->status_0x174 != 0) {
                if (work->status_0x174 < 0) {
                    abortNetworkControl(work, 2);
                    return;
                }
                work->sub_state_0x017 = 0xA0;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0x98:
            switch (work->step_0x018) {
            case 0:
                if ((pressed & 0x20) != 0) {
                    work->step_0x018 = 1;
                    dialog->mode_0x126 = 1;
                    dialog->value_0x127 = 0xE;
                    dialog->timer_0x128 = 0xF;
                    sysSE_req(1);
                    return;
                }
                if (dialog->flag_0x124 != 0) {
                    if ((pressed & 8) != 0 && dialog->flag_0x125 == 0) {
                        sysSE_req(3);
                        dialog->flag_0x125 = 1;
                        return;
                    }
                    if ((pressed & 4) != 0 && dialog->flag_0x125 == 1) {
                        sysSE_req(3);
                        dialog->flag_0x125 = 0;
                        return;
                    }
                }
                if (dialog->timer_0x128 > 0) {
                    dialog->timer_0x128--;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    if (dialog->flag_0x125 == 1) {
                        work->terms_version_0xC200 = getInstance()->getOpeningTermsVersion();
                        work->callback_0xC270();
                        work->flag_0xC369 = 1;
                        return;
                    }
                    work->step_0x018 = 1;
                    dialog->mode_0x126 = 1;
                    dialog->value_0x127 = 0xE;
                    dialog->timer_0x128 = 0xF;
                    return;
                }
                break;
            case 1:
                if (dialog->timer_0x128 > 0) {
                    dialog->timer_0x128--;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    work->sub_state_0x017 = 0x5A;
                    work->step_0x018 = 0;
                    return;
                }
                if ((pressed & 0x20) != 0) {
                    work->step_0x018 = 0;
                    dialog->mode_0x126 = 0;
                    dialog->value_0x127 = 0;
                    dialog->timer_0x128 = 0xF;
                    sysSE_req(1);
                    return;
                }
                break;
            }
            break;
        case 0x99:
            if (dialog->timer_0x128 > 0) {
                dialog->timer_0x128--;
                return;
            }
            if ((pressed & 0x10) != 0) {
                sysSE_req(0);
                work->sub_state_0x017 = 0x5A;
                work->step_0x018 = 0;
                work->flag_0xC378 = 0;
                return;
            }
            break;
        case 0x9A:
            switch (work->step_0x018) {
            case 0:
                if (dialog->mode_0x126 == 1) {
                    if (dialog->timer_0x128 > 0) {
                        dialog->timer_0x128--;
                        return;
                    }
                    if ((pressed & 0x10) != 0) {
                        sysSE_req(0);
                        work->sub_state_0x017 = 0x5A;
                        work->step_0x018 = 0;
                        dialog->mode_0x126 = 0;
                        dialog->value_0x127 = 0;
                        return;
                    }
                    if ((pressed & 0x20) != 0) {
                        dialog->mode_0x126 = 0;
                        dialog->value_0x127 = 0;
                        dialog->timer_0x128 = 0xF;
                        sysSE_req(1);
                        return;
                    }
                } else {
                    if (dialog->timer_0x128 > 0) {
                        dialog->timer_0x128--;
                        return;
                    }
                    if ((pressed & 0x20) != 0) {
                        dialog->mode_0x126 = 1;
                        dialog->value_0x127 = 0xD;
                        dialog->timer_0x128 = 0xF;
                        sysSE_req(1);
                        return;
                    }
                    if ((pressed & 0x10) != 0) {
                        sysSE_req(0);
                        work->step_0x018++;
                        return;
                    }
                }
                break;
            case 1:
                if (system_w.field_0x86A == 0) {
                    work->sub_state_0x017 = 0xAC;
                } else {
                    work->sub_state_0x017 = 3;
                }
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0xA0:
            work->callback_0xC274();
            return;
        case 0xA1:
            switch (work->step_0x018) {
            case 1:
                if (work->callback_0xC27C() != 0) {
                    work->sub_state_0x017 = 7;
                    work->step_0x018 = 0x64;
                    work->substep_0x019 = 0;
                    work->cursor_0x01C = 1;
                    work->cursor_0x020 = 0;
                    work->scroll_0x024 = 0;
                    work->repeat_0x02C = 0;
                    work->repeat_0x030 = 0;
                    work->hold_0xC48C = 0xF;
                    return;
                }
                break;
            }
            break;
        case 0xA8:
            dialog->timer_0x128++;
            work->sub_state_0x017 = 0xA9;
            return;
        case 0xA9:
            dialog->timer_0x128++;
            if (work->flag_0xC1BD == 1) {
                abortNetworkControl(work, 0);
                return;
            }
            work->sub_state_0x017 = 8;
            work->step_0x018 = 1;
            return;
        case 0xAC:
            work->status_0x174 = 0;
            work->error_0x058 = 0;
            work->error_code_0xC258 = 0;
            getNetworkLayerPat(getPatsObject(), 0)->closeSession_1C();
            work->flag_0x015 = 0;
            work->sub_state_0x017 = 0xAA;
            dialog->timer_0x128 = 0;
            return;
        case 0xAA:
            dialog->timer_0x128++;
            if (work->status_0x174 > 0 || work->error_0x058 != 0) {
                if (work->status_0x174 < 0 || work->error_0x058 < 0) {
                    if (work->net_error_0x134.code_0x0 + 0x7FFA0000 == 0x34U) {
                        dialog->timer_0x128 = (getWarningUInt(getInstance()) + 1) * 0x1E;
                        work->sub_state_0x017 = 0xAE;
                        return;
                    }
                    if (work->net_error_0x134.detail_0x4 == 0x72) {
                        work->sub_state_0x017 = 0xB3;
                        return;
                    }
                    abortNetworkControl(work, 3);
                    return;
                }
                getAccountName(getInstance(), work->support_code_0xC1DE, 0x20);
                startAccountLoad();
                work->sub_state_0x017 = 0xAB;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0xAE:
            if (dialog->timer_0x128 >= 0x1E) {
                dialog->timer_0x128--;
                return;
            }
            if ((pressed & 0x10) != 0) {
                sysSE_req(0);
                if (queryOpeningFlag278(getInstance()) != 0) {
                    work->sub_state_0x017 = 0xAF;
                    work->callback_0xC280();
                    return;
                }
                work->sub_state_0x017 = 0x5A;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0xAF: {
            s32 result = work->callback_0xC284();

            if (result < 0) {
                abortNetworkControl(work, 3);
                return;
            }
            if (result > 0) {
                work->sub_state_0x017 = 0x5A;
                work->step_0x018 = 0;
                return;
            }
            break;
        }
        case 0xAB: {
            dialog->timer_0x128++;
            if (pollAccountLoad() != 0) {
                work->sub_state_0x017 = 0xB1;
                work->step_0x018 = 0;
                return;
            }
            break;
        }
        case 0xB1:
            if (queryOpeningFlag2A8(getInstance()) == 0) {
                work->sub_state_0x017 = 0xB3;
                work->step_0x018 = 0;
                return;
            }
            dialog->timer_0x128 = (getWarningUInt(getInstance()) + 1) * 0x1E;
            work->sub_state_0x017 = 0xB2;
            work->step_0x018 = 0;
            return;
        case 0xB2:
            switch (work->step_0x018) {
            case 0:
                if (dialog->timer_0x128 >= 0x1E) {
                    dialog->timer_0x128--;
                    return;
                }
                work->step_0x018++;
                dialog->mode_0x126 = 0;
                return;
            case 1:
                if (dialog->mode_0x126 == 1) {
                    if (dialog->timer_0x128 > 0) {
                        dialog->timer_0x128--;
                        return;
                    }
                    if ((pressed & 0x10) != 0) {
                        sysSE_req(0);
                        work->sub_state_0x017 = 0x5A;
                        work->step_0x018 = 0;
                        dialog->mode_0x126 = 0;
                        dialog->value_0x127 = 0;
                        return;
                    }
                    if ((pressed & 0x20) != 0) {
                        dialog->mode_0x126 = 0;
                        dialog->value_0x127 = 0;
                        sysSE_req(1);
                        return;
                    }
                } else {
                    if ((pressed & 0x20) != 0) {
                        dialog->mode_0x126 = 1;
                        dialog->value_0x127 = 0xD;
                        dialog->timer_0x128 = 0xF;
                        sysSE_req(1);
                        return;
                    }
                    if ((pressed & 0x10) != 0) {
                        sysSE_req(0);
                        work->sub_state_0x017 = 0xB3;
                        work->step_0x018 = 0;
                        return;
                    }
                }
                break;
            }
            break;
        case 0xB3:
            if (queryOpeningFlag2C0(getInstance()) == 0) {
                NetUserData* user;

                work->flag_0x015 = 1;
                work->sub_state_0x017 = 7;
                work->step_0x018 = 0x64;
                work->substep_0x019 = 1;
                setupArenaVectors(work);
                work->cursor_0x01C = 1;
                work->cursor_0x020 = 0;
                work->scroll_0x024 = 0;
                work->repeat_0x02C = 0;
                work->repeat_0x030 = 0;
                work->hold_0xC48C = 0xF;
                user = (NetUserData*)get_userdata();
                work->name2_0x7372[0] = 0;
                strcpy(work->name2_0x7372, user->name_0x03);
                if (work->flag_0xC499 == 1 && work->flag_0xC49A == 0) {
                    startTermsUpdate(getInstance());
                    work->flag_0xC49E = 1;
                    return;
                }
            } else {
                work->sub_state_0x017 = 0xB4;
                work->step_0x018 = 0;
                dialog->timer_0x128 = 0xF;
                return;
            }
            break;
        case 0xB4:
            if (dialog->timer_0x128 > 0) {
                dialog->timer_0x128--;
                return;
            }
            if ((pressed & 0x10) != 0) {
                sysSE_req(0);
                work->sub_state_0x017 = 0x5A;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0x7:
            /* Step 0x64 drops back to step 0 by re-dispatching sub-state 7 with `continue`. */
            switch (work->step_0x018) {
            case 0x0:
                ai_npc_reaction_forward();
                if (work->repeat_0x02C > 0) {
                    work->repeat_0x02C--;
                }
                if (work->repeat_0x030 > 0) {
                    work->repeat_0x030--;
                }
                if (work->hold_0xC48C > 0) {
                    work->hold_0xC48C--;
                    return;
                }
                if ((pressed & 8) != 0 && work->cursor_0x01C == 0) {
                    sysSE_req(3);
                    work->cursor_0x01C = 1;
                    return;
                }
                if ((pressed & 4) != 0 && work->cursor_0x01C == 1) {
                    sysSE_req(3);
                    work->cursor_0x01C = 0;
                    return;
                }
                if (work->cursor_0x01C != 0) {
                    if ((held & 1) != 0) {
                        if (work->cursor_0x020 > 0) {
                            sysSE_req(3);
                            work->cursor_0x020--;
                            return;
                        }
                        if (work->scroll_0x024 > 0) {
                            sysSE_req(3);
                            work->scroll_0x024--;
                            if (work->scroll_0x024 > 0) {
                                work->repeat_0x02C = 4;
                            }
                            return;
                        }
                    }
                    if ((held & 2) != 0) {
                        if (work->cursor_0x020 < 2) {
                            sysSE_req(3);
                            work->cursor_0x020++;
                            return;
                        }
                        if ((u32)(work->scroll_0x024 + work->cursor_0x020) < (u32)(work->row_count_0x178 - 1)) {
                            sysSE_req(3);
                            work->scroll_0x024++;
                            if ((u32)(work->scroll_0x024 + work->cursor_0x020) < (u32)(work->row_count_0x178 - 1)) {
                                work->repeat_0x030 = 4;
                            }
                            return;
                        }
                    }
                }
                if ((held & 0x20) != 0) {
                    sysSE_req(1);
                    work->step_0x018 = 1;
                    dialog->timer_0x128 = 0xF;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    if (work->cursor_0x01C == 0) {
                        work->sub_state_0x017 = 0xA1;
                        work->step_0x018 = 1;
                        work->substep_0x019 = 0;
                        work->callback_0xC278();
                        work->screen_0xC158 = 4;
                        work->screen_0xC159 = 8;
                        work->flag_0xC378 = 1;
                        return;
                    }
                    {
                        NetUserData* user = (NetUserData*)get_userdata();

                        work->layer_results_0x6244[1] = 0;
                        work->status_0x174 = 0;
                        setPatField854((PatInterface*)getInstance_(),
                                       work->rows_0x17C[work->scroll_0x024 + work->cursor_0x020].id_0x00);
                        setPatField860((PatInterface*)getInstance_(), user->name_0x03);
                        setPatByteD400(getInstance_(), (u8)(work->group_0xC494 * 15 + 5));
                        setPatByte6138On(getInstance_());
                        work->name_0x7368[0] = 0;
                        work->name2_0x7372[0] = 0;
                        strcpy(work->name_0x7368, work->rows_0x17C[work->scroll_0x024 + work->cursor_0x020].name_0x04);
                        strcpy(work->name2_0x7372, user->name_0x03);
                        work->sub_state_0x017 = 8;
                        work->step_0x018 = 0;
                        return;
                    }
                }
                break;
            case 0x1:
                if (dialog->timer_0x128 > 0) {
                    dialog->timer_0x128--;
                    return;
                }
                if ((pressed & 0x20) != 0) {
                    sysSE_req(1);
                    work->step_0x018 = 0;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    work->sub_state_0x017 = 0x5A;
                    work->step_0x018 = 0;
                    return;
                }
                break;
            case 0x64:
                if (get_option_cfg(0x1C) == 0) {
                    work->step_0x018 = 0;
                    continue;
                }
                if (work->flag_0xC49F == 1) {
                    work->step_0x018 = 0;
                    continue;
                }
                if (work->flag_0xC499 == 0 && work->flag_0xC49A == 0) {
                    work->step_0x018 = 0;
                    continue;
                }
                work->step_0x018 = 0x65;
                /* fallthrough */
            case 0x65:
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    work->step_0x018 = 0;
                    work->flag_0xC49F = 1;
                    return;
                }
                break;
            }
            break;
        case 0x8:
            dialog->timer_0x128++;
            switch (work->step_0x018) {
            case 0:
                if (work->layer_results_0x6244[1] != 0) {
                    if (work->layer_results_0x6244[1] < 0) {
                        setErrorHappened(work);
                        return;
                    }
                    work->sub_state_0x017 = 0xA8;
                    return;
                }
                break;
            case 1:
                work->mode_0x010 = 2;
                getNetworkSessionManagerPat(getPatsObject(), 0)->request364();
                work->sub_state_0x017 = 9;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        case 0x9:
            dialog->timer_0x128++;
            if (work->entered_0x014 == 1) {
                work->sub_state_0x017 = 0xA;
                getNetworkCommunityPat(getPatsObject(), 0)->openCommunity_1C();
                return;
            }
            break;
        case 0xA:
            dialog->timer_0x128++;
            if (work->flag_0x016 == 1) {
                flushRosterSync();
                work->sub_state_0x017 = 5;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        case 0x5: {
            s32 result;

            dialog->timer_0x128++;
            result = work->stepFetch(1);
            if (result != 0) {
                if (result < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                {
                    s32 i;

                    for (i = 0; i < 8; i++) {
                        work->fetch_timeouts_0xC37C[i] = get_server_big_data_timeout_element(i);
                    }
                }
                work->layer_results_0x6244[18] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->requestServers_24(0x50);
                work->sub_state_0x017 = 0xB;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->cursor_0x01C = 0;
                work->flag_0xC3F0 = 0;
                return;
            }
            break;
        }
        case 0xB:
            dialog->timer_0x128++;
            if (work->layer_results_0x6244[18] != 0) {
                NetSrvList* list;
                u32 i;
                s32 n;

                if (work->layer_results_0x6244[18] < 0) {
                    setErrorHappened(work);
                    return;
                }
                work->sub_state_0x017 = 0xC;
                work->step_0x018 = 0;
                work->substep_0x019 = 0;
                work->cursor_0x01C = 0;
                work->type_ids_0xA100[0] = 0;
                work->type_ids_0xA100[1] = 0;
                work->type_ids_0xA100[2] = 0;
                work->type_ids_0xA100[3] = 0;
                work->field_0xA120[0] = 0;
                work->field_0xA120[1] = 0;
                work->field_0xA120[2] = 0;
                work->field_0xA120[3] = 0;
                work->group_count_0xA110 = 0;
                work->selected_server_index_0xA114 = 0;
                work->field_0xA118 = 0;
                work->chosen_type_0xA11C = 0;
                list = &work->server_list_0x660;
                for (i = 0; i < list->count_0x000; i++) {
                    s32 type = list->entries_0x008[i].type_0x3C - 1;

                    if (type >= 0) {
                        work->type_ids_0xA100[type]++;
                    }
                }
                for (n = 0; n < 4; n++) {
                    if (work->type_ids_0xA100[n] != 0) {
                        strcpy(menu->rows_0x00C[work->group_count_0xA110].name_0x02, get_server_type_name(n));
                        strcpy(menu->rows_0x00C[work->group_count_0xA110].description_0x12, get_server_type_desc(n));
                        menu->rows_0x00C[work->group_count_0xA110].id_0x00 = work->type_ids_0xA100[n];
                        work->group_count_0xA110++;
                    }
                }
                menu->count_0x008 = work->group_count_0xA110;
                menu->cursor_0x00A = 0;
                menu->mode_0x000 = 2;
                for (; n < 8; n++) {
                    menu->rows_0x00C[n].name_0x02[0] = 0;
                    menu->rows_0x00C[n].description_0x12[0] = 0;
                    menu->rows_0x00C[n].id_0x00 = 0;
                }
                work->screen_0xC150 = 1;
                work->hold_0xC48C = 0xF;
                return;
            }
            break;
        case 0xC: {
            NetSrvList* servers;

            ai_npc_reaction_forward();
            menu->field_0x006 = 0;
            servers = &work->server_list_0x660;
            switch (work->step_0x018) {
            case 0:
                switch (work->substep_0x019) {
                case 0:
                    if (work->hold_0xC48C > 0) {
                        work->hold_0xC48C--;
                    } else if ((held & 3) != 0) {
                        menu->cursor_0x00A = menu_cursor_step(menu->cursor_0x00A, work->group_count_0xA110, held, 1, 2);
                        work->cursor_0x01C = menu->cursor_0x00A;
                    } else if ((held & 0x20) != 0) {
                        sysSE_req(1);
                        work->step_0x018 = 2;
                        work->substep_0x019 = 0;
                        dialog->timer_0x128 = 0xF;
                    } else if ((pressed & 0x10) != 0) {
                        s32 seen = 0;
                        s32 chosen;

                        for (chosen = 0; chosen < 4; chosen++) {
                            if (work->type_ids_0xA100[chosen] != 0) {
                                if (seen == work->cursor_0x01C) {
                                    break;
                                }
                                seen++;
                            }
                        }
                        if (chosen >= 4 || can_enter_server(chosen, get_hunter_rank_max((Q_UserData*)lobby_world_block)) == 0) {
                            work->substep_0x019 = 1;
                            dialog->timer_0x128 = 0xF;
                            sysSE_req(2);
                        } else {
                            s32 i;

                            sysSE_req(0);
                            work->chosen_type_0xA11C = chosen;
                            work->step_0x018 = 1;
                            work->substep_0x019 = 0;
                            work->cursor_0x020 = 0;
                            work->screen_0xC150 = 2;
                            menu->cursor_0x49C = 0;
                            menu->mode_0x000 = 2;
                            menu->count_0x49E = 0;
                            for (i = 0; i < work->type_ids_0xA100[work->chosen_type_0xA11C]; i++) {
                                menu->count_0x49E++;
                                if (menu->count_0x49E >= 8) {
                                    break;
                                }
                            }
                            NetCtrlWk::listServers(work->chosen_type_0xA11C + 1, menu->views_0x4A4, 0, 8);
                        }
                    }
                    break;
                case 1:
                    if (dialog->timer_0x128 > 0) {
                        dialog->timer_0x128--;
                    } else if ((pressed & 0x10) != 0) {
                        work->substep_0x019 = 0;
                        sysSE_req(0);
                    }
                    break;
                }
                refreshServerScreen(work);
                return;
            case 1: {
                s32 i;
                s32 first;

                menu->page_0x4A0 = work->cursor_0x020 / 8;
                menu->pages_0x4A2 = work->type_ids_0xA100[work->chosen_type_0xA11C] / 8;
                if (work->type_ids_0xA100[work->chosen_type_0xA11C] % 8 != 0) {
                    menu->pages_0x4A2++;
                }
                first = menu->page_0x4A0 * 8;
                menu->count_0x49E = 0;
                for (i = first; i < work->type_ids_0xA100[work->chosen_type_0xA11C]; i++) {
                    menu->count_0x49E++;
                    if (menu->count_0x49E >= 8) {
                        break;
                    }
                }
                NetCtrlWk::listServers(work->chosen_type_0xA11C + 1, menu->views_0x4A4, first, 8);
                if (menu->cursor_0x49C >= menu->count_0x49E) {
                    menu->cursor_0x49C = menu->count_0x49E - 1;
                }
                if ((held & 3) != 0) {
                    menu->cursor_0x49C = menu_cursor_step(menu->cursor_0x49C, menu->count_0x49E, held, 1, 2);
                    work->cursor_0x020 = menu->cursor_0x49C + menu->page_0x4A0 * 8;
                    return;
                }
                if ((held & 0xC) != 0) {
                    menu->page_0x4A0 = menu_cursor_step_forward(menu->page_0x4A0, menu->pages_0x4A2, held, 4, 8, 6, (u16*)&menu->field_0x006);
                    work->cursor_0x020 = menu->cursor_0x49C + menu->page_0x4A0 * 8;
                    return;
                }
                if ((pressed & 0x20) != 0) {
                    work->step_0x018 = 0;
                    work->screen_0xC150 = 1;
                    menu->mode_0x000 = 2;
                    sysSE_req(1);
                    work->hold_0xC48C = 0xF;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    NetSrvRec* server;
                    s32 seen;
                    u32 index;

                    sysSE_req(0);
                    seen = 0;
                    for (index = 0; index < servers->count_0x000; index++) {
                        s32 type;

                        server = &servers->entries_0x008[index];
                        type = server->type_0x3C - 1;

                        if (type >= 0 && type == work->chosen_type_0xA11C) {
                            if (seen == work->cursor_0x020) {
                                work->selected_server_index_0xA114 = index;
                                break;
                            }
                            seen++;
                        }
                    }
                    work->field_0xA120[0] = work->cursor_0x01C;
                    work->field_0xA120[1] = work->cursor_0x020;
                    work->layer_results_0x6244[19] = 0;
                    getNetworkLayerPat(getPatsObject(), 0)->selectServer_28(server->id_0x00);
                    work->sub_state_0x017 = 0xF;
                    dialog->timer_0x128 = 0;
                    work->step_0x018 = 0;
                    work->substep_0x019 = 0;
                    work->cursor_0x01C = 0;
                    work->cursor_0x020 = 0;
                    work->screen_0xC150 = 3;
                    return;
                }
                refreshServerScreen(work);
                return;
            }
            case 2:
                if (dialog->timer_0x128 > 0) {
                    dialog->timer_0x128--;
                    return;
                }
                if ((pressed & 0x20) != 0) {
                    sysSE_req(1);
                    work->step_0x018 = 0;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    sysSE_req(0);
                    work->sub_state_0x017 = 0x5A;
                    work->step_0x018 = 0;
                    work->substep_0x019 = 0;
                    work->screen_0xC150 = 0;
                    return;
                }
                break;
            }
            break;
        }
        case 0xF: {
            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            if (work->layer_results_0x6244[19] != 0) {
                if (work->layer_results_0x6244[19] < 0) {
                    failNetworkControl(work);
                    return;
                }
                {
                    NetworkUniqueId id;

                    getNetworkLayerPat(getPatsObject(), 0)->readServerId_2C(&id);
                    work->name_0x7368[0] = 0;
                    formatNetId(work->name_0x7368, &id);
                }
                flushRosterSync();
                refreshRosterCache();
                work->sub_state_0x017 = 0x10;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x10: {
            s32 result;

            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            result = work->stepFetch(2);
            if (result != 0) {
                if (result < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                work->sub_state_0x017 = 0x11;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x11: {
            s32 result;

            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            result = work->stepFetch(3);
            if (result != 0) {
                work->timeout_0xC36C = get_server_big_data_timeout_element(0);
                if (result < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                work->sub_state_0x017 = 0x12;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x12: {
            s32 result;

            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            result = work->stepFetch(4);
            if (result != 0) {
                if (result < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                work->community_results_0xA144[6] = 0;
                getNetworkCommunityPat(getPatsObject(), 0)->requestNews_38();
                work->sub_state_0x017 = 0x13;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x13: {
            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            if (work->community_results_0xA144[6] != 0) {
                if (work->community_results_0xA144[6] < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                work->community_results_0xA144[24] = 0;
                getNetworkCommunityPat(getPatsObject(), 0)->requestBlockList();
                work->sub_state_0x017 = 0x14;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x14: {
            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            if (work->community_results_0xA144[24] != 0) {
                if (work->community_results_0xA144[24] < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
                work->layer_state_0x064 = 0;
                if (isOnlineFlagClear() == 0) {
                    work->community_results_0xA144[18] = 0;
                    buildRosterSync(&work->roster_sync_0x61CC);
                    getNetworkCommunityPat(getPatsObject(), 0)->syncFriends(&work->roster_sync_0x61CC);
                }
                work->sub_state_0x017 = 0x15;
                work->step_0x018 = 0;
                work->fetch_step_0x82D0 = 0;
                work->fetch_index_0x82D4 = 0;
                return;
            }
            break;
        }
        case 0x15: {
            dialog->timer_0x128++;
            ai_npc_reaction_forward();
            if (isOnlineFlagClear() == 0) {
                if (work->community_results_0xA144[18] == 0) {
                    break;
                }
                if (work->community_results_0xA144[18] < 0) {
                    setErrorCode(5);
                    setErrorHappened(work);
                    return;
                }
            }
            work->layer_results_0x6244[9] = 0;
            getNetworkLayerPat(getPatsObject(), 0)->requestCities_48(0x28);
            work->sub_state_0x017 = 0x16;
            work->step_0x018 = 0;
            work->substep_0x019 = 0;
            work->layer_state_0x064 = 0;
            dialog->timer_0x128 = 0;
            syncScheduleClock(work);
            menu->count_0x49E = 0;
            NetCtrlWk::copyCityListViews(menu->views2_0x60C, 0, 8);
            return;
        }
        case 0x16:
            ai_npc_reaction_forward();
            menu->field_0x006 = 0;
            switch (work->step_0x018) {
            case 0:
                if (work->substep_0x019 == 0) {
                    dialog->timer_0x128++;
                    if (work->layer_results_0x6244[9] == 0) {
                        break;
                    }
                    if (work->layer_results_0x6244[9] < 0) {
                        failNetworkControl(work);
                        return;
                    }
                }
                work->total_0xA140 = getNetworkLayerPat(getPatsObject(), 0)->cities_540.count_0x000;
                work->per_page_0xA13C = 8;
                work->pages_0xA138 = work->total_0xA140 / work->per_page_0xA13C;
                if (work->total_0xA140 % work->per_page_0xA13C != 0) {
                    work->pages_0xA138++;
                }
                work->step_0x018 = 1;
                work->hold_0xC48C = 0xF;
                work->cursor_0x01C = 0;
                work->cursor_0x020 = 0;
                menu->cursor2_0x604 = 0;
                menu->pages2_0x60A = work->pages_0xA138;
                menu->page2_0x608 = 0;
                menu->mode_0x000 = 3;
                return;
            case 1: {
                s32 i;

                i = menu->page2_0x608 * 8;
                menu->count2_0x606 = 0;
                for (; i < work->total_0xA140; i++) {
                    menu->count2_0x606++;
                    if (menu->count2_0x606 >= 8) {
                        break;
                    }
                }
                NetCtrlWk::copyCityListViews(menu->views2_0x60C, menu->page2_0x608 * 8, 8);
                if (work->hold_0xC48C > 0) {
                    work->hold_0xC48C--;
                    return;
                }
                if ((held & 3) != 0) {
                    menu->cursor2_0x604 = menu_cursor_step(menu->cursor2_0x604, menu->count2_0x606, held, 1, 2);
                    work->cursor_0x020 = menu->cursor2_0x604;
                    return;
                }
                if ((held & 0xC) != 0) {
                    menu->page2_0x608 = menu_cursor_step_forward(menu->page2_0x608, menu->pages2_0x60A, held, 4, 8, 6, (u16*)&menu->field_0x006);
                    work->cursor_0x01C = menu->page2_0x608;
                    return;
                }
                if ((pressed & 0x20) != 0) {
                    work->sub_state_0x017 = 0xC;
                    work->step_0x018 = 1;
                    work->substep_0x019 = 0;
                    work->cursor_0x01C = work->field_0xA120[0];
                    work->cursor_0x020 = work->field_0xA120[1];
                    work->screen_0xC150 = 2;
                    menu->mode_0x000 = 2;
                    sysSE_req(1);
                    work->hold_0xC48C = 0xF;
                    return;
                }
                if ((pressed & 0x10) != 0) {
                    NetCityList* list;
                    NetCityRec* city;

                    sysSE_req(0);
                    list = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
                    work->chosen_city_0xA134 = work->cursor_0x020 + work->cursor_0x01C * work->per_page_0xA13C;
                    city = &list->entries_0x004[work->chosen_city_0xA134];
                    strcpy(work->account_name_0xC0C4, city->name_0x04);
                    work->layer_results_0x6244[5] = 0;
                    getNetworkLayerPat(getPatsObject(), 0)->selectCity_3C(city->id_0x00);
                    work->sub_state_0x017 = 0x17;
                    work->step_0x018 = 0;
                    work->substep_0x019 = 0;
                    work->cursor_0x01C = 0;
                    work->cursor_0x020 = 0;
                }
                refreshServerScreen(work);
                return;
            }
            }
            break;
        case 0x17:
            if (work->layer_results_0x6244[5] != 0) {
                if (work->layer_results_0x6244[5] < 0) {
                    failNetworkControl(work);
                    work->account_name_0xC0C4[0] = 0;
                    return;
                }
                refreshRosterCache();
                resetMessagePool();
                work->sub_state_0x017 = 0x19;
                work->mode_0x010 = 3;
                work->flag_0x82C4 = 0;
                work->flag_0x82C5 = 0;
                work->flag_0x82C7 = 0;
                work->flag_0x82C8 = 0;
                work->screen_0xC150 = 4;
                clearRefreshTimeout();
                return;
            }
            break;
        case 0x18:
            if (work->layer_results_0x6244[5] != 0) {
                if (work->layer_results_0x6244[5] < 0) {
                    setErrorHappened(work);
                    return;
                }
                resetMessagePool();
                work->sub_state_0x017 = 0x19;
                work->mode_0x010 = 3;
                work->idle_hold_0xC360 = 0;
                work->idle_press_0xC362 = 0;
                work->idle_frames_0xC364 = 0;
                return;
            }
            break;
        case 0x19:
        case 0x1A:
        case 0x1B:
        case 0x1C:
        case 0x1D:
        case 0x1E:
            if (work->flag_0xC3F0 == 1) {
                work->sub_state_0x017 = 0x26;
                work->step_0x018 = 0;
                work->mode_0x010 = 2;
                return;
            }
            if (work->flag_0xBF2C == 1) {
                work->sub_state_0x017 = 0x5A;
                work->step_0x018 = 0;
                return;
            }
            updateMessagePool();
            if (work->layer_state_0x064 == 2) {
                switch (work->flag_0x82C5) {
                case 0:
                    work->flag_0x82C5 = 1;
                    /* fallthrough */
                case 1: {
                    s32 result = work->stepFileDownloads();

                    if (result != 0) {
                        if (result < 0) {
                            work->sub_error_0xC259 = 1;
                        } else {
                            work->flag_0x82C6 = 1;
                        }
                        work->flag_0x82C5 = 2;
                    }
                    break;
                }
                case 2:
                default:
                    switch (work->flag_0x82C7) {
                    case 0:
                        work->flag_0x82C7 = 1;
                        work->link_state_0xC0BC = 0;
                        work->layer_results_0x6244[35] = 0;
                        getNetworkLayerPat(getPatsObject(), 0)->requestAccount_84(0x20);
                        /* fallthrough */
                    case 1:
                        if (work->link_state_0xC0BC != 0) {
                            work->flag_0x82C7 = 2;
                        }
                        break;
                    case 2:
                    default:
                        if (work->flag_0x82C4 == 0) {
                            work->flag_0x82C4 = 1;
                            requestCircleList();
                        }
                        break;
                    }
                    break;
                }
            }
            updateFriendTransferModes();
            updateTransferMode();
            return;
        case 0x3:
            work->entered_0x014 = 0;
            getNetworkSessionManagerPat(getPatsObject(), 0)->request364();
            work->sub_state_0x017 = 0xD;
            return;
        case 0xD:
            if (work->status_0x174 != 0) {
                if (work->status_0x174 < 0) {
                    setErrorHappened(work);
                    return;
                }
                work->sub_state_0x017 = 7;
                work->step_0x018 = 0;
                work->entered_0x014 = 1;
                setupArenaVectors(work);
                dialog->timer_0x128 = 0xF;
                return;
            }
            break;
            break;
        case 0x1F:
            switch (work->step_0x018) {
            case 0:
                if (work->community_results_0xA144[18] != 0) {
                    if (work->community_results_0xA144[18] < 0) {
                        setErrorCode(5);
                        setErrorHappened(work);
                    } else {
                        work->community_results_0xA144[12] = 0;
                        startRosterFetch(NULL);
                        work->step_0x018++;
                    }
                }
                break;
            case 1:
                if (work->community_results_0xA144[12] != 0) {
                    if (work->community_results_0xA144[12] < 0) {
                        setErrorCode(5);
                        setErrorHappened(work);
                    } else {
                        work->step_0x018++;
                        sysSE_stop(0x1F);
                        resumeSoundEngine();
                        work->delay_0xC488 = 0x3C;
                    }
                }
                break;
            case 2:
                if (work->delay_0xC488 > 0) {
                    work->delay_0xC488--;
                } else {
                    lb_entry_flags_clear();
                    work->sub_state_0x017++;
                    work->step_0x018 = 0;
                }
                break;
            }
            /* the roster steps then run the city frame */
            sub_state = 0x19;
            continue;
        case 0x20:
            if (work->flag_0x04C == 1) {
                work->idle_hold_0xC360 = 0;
                work->idle_press_0xC362 = 0;
                work->idle_frames_0xC364 = 0;
                work->sub_state_0x017 = 0x19;
                work->mode_0x010 = 3;
                work->flag_0x82C4 = 0;
                work->flag_0x82C5 = 0;
                work->flag_0x82C7 = 0;
                work->flag_0x82C8 = 0;
                lb_quest_board_reset();
                return;
            }
            work->state_0x011 = 7;
            work->sub_state_0x017 = 0x21;
            work->step_0x018 = 0;
            return;
        case 0x21:
            sendFirstInviteEntry(work);
            updateFriendTransferModes();
            updateTransferMode();
            return;
        case 0x22:
            work->flag_0x82C4 = 0;
            work->flag_0x82C5 = 0;
            work->flag_0x82C7 = 0;
            return;
        case 0x24:
            if (work->step_0x018 != 0) {
                work->step_0x018--;
                return;
            }
            if ((pressed & 0x10) != 0) {
                sysSE_req(0);
                work->sub_error_0xC259 = 0;
                work->layer_results_0x6244[18] = 0;
                getNetworkLayerPat(getPatsObject(), 0)->requestServers_24(0x50);
                work->sub_state_0x017 = 0xB;
                dialog->timer_0x128 = 0;
                work->step_0x018 = 0;
                work->substep_0x019 = 0;
                work->cursor_0x01C = 0;
                work->flag_0xC3F0 = 0;
                return;
            }
            break;
        case 0x25:
            if (work->step_0x018 != 0) {
                work->step_0x018--;
                return;
            }
            if ((pressed & 0x10) != 0) {
                sysSE_req(0);
                work->sub_error_0xC259 = 0;
                work->sub_state_0x017 = 0x16;
                work->step_0x018 = 0;
                work->substep_0x019 = 1;
                work->layer_state_0x064 = 0;
                syncScheduleClock(work);
                work->screen_0xC150 = 3;
                work->flag_0x82C4 = 0;
                work->flag_0x82C5 = 0;
                work->flag_0x82C7 = 0;
                work->total_0xA140 = 0;
                work->per_page_0xA13C = 0;
                work->pages_0xA138 = 0;
                work->cursor_0x01C = 0;
                work->cursor_0x020 = 0;
                menu->cursor2_0x604 = 0;
                menu->pages2_0x60A = work->pages_0xA138;
                menu->page2_0x608 = 0;
                menu->mode_0x000 = 4;
                NetCtrlWk::copyCityListViews(menu->views2_0x60C, menu->page2_0x608 * 8, 8);
                return;
            }
            break;
        case 0x26:
            work->dialog_0xBF30 = work->create_dialog_0xC25C(work);
            allocateDialogRecord();
            work->mode_0x010 = 2;
            work->layer_results_0x6244[18] = 0;
            getNetworkLayerPat(getPatsObject(), 0)->requestServers_24(0x50);
            work->sub_state_0x017 = 0xB;
            dialog->timer_0x128 = 0;
            work->step_0x018 = 0;
            work->cursor_0x01C = 0;
            work->flag_0xC3F0 = 0;
            work->flag_0xC3F2 = 1;
            work->screen_0xC150 = 1;
            return;
        case 0x5A:
            switch (work->step_0x018) {
            case 0:
                setTransferMode(0);
                if ((u32)NetCtrlWk::isSessionManagerReady() == 1) {
                    work->results_0x078[8] = 0;
                    clearPhaseSlot(0x20);
                    getNetworkSessionManagerPat(getPatsObject(), 0)->request444();
                    work->step_0x018++;
                    return;
                }
                work->step_0x018 = 4;
                return;
            case 1:
                if (isPhaseSlotDone(0x20) != 0) {
                    clearPhaseSlot(0x10);
                    getNetworkSessionManagerPat(getPatsObject(), 0)->request408();
                    work->step_0x018++;
                    return;
                }
                break;
            case 2:
                if (isPhaseSlotDone(0x10) != 0) {
                    clearPhaseSlot(8);
                    getNetworkSessionManagerPat(getPatsObject(), 0)->request392();
                    work->step_0x018++;
                    return;
                }
                break;
            case 3:
                if (isPhaseSlotDone(8) != 0) {
                    work->step_0x018++;
                    return;
                }
                break;
            case 4:
                if (getNetworkCommunityPat(getPatsObject(), 0) != NULL) {
                    work->community_results_0xA144[2] = 0;
                    getNetworkCommunityPat(getPatsObject(), 0)->shutdown_20();
                }
                work->step_0x018++;
                return;
            case 5:
                if (getNetworkCommunityPat(getPatsObject(), 0) == NULL || work->community_results_0xA144[2] != 0) {
                    if (getNetworkSessionManagerPat(getPatsObject(), 0) != NULL) {
                        clearPhaseSlot(2);
                        getNetworkSessionManagerPat(getPatsObject(), 0)->request368();
                    }
                    work->step_0x018++;
                    return;
                }
                break;
            case 6:
                if (getNetworkSessionManagerPat(getPatsObject(), 0) == NULL || isPhaseSlotDone(2) != 0) {
                    if (getNetworkLayerPat(getPatsObject(), 0) != NULL) {
                        work->layer_results_0x6244[2] = 0;
                        getNetworkLayerPat(getPatsObject(), 0)->shutdown_20();
                    }
                    work->step_0x018++;
                    return;
                }
                break;
            case 7:
                if (getNetworkLayerPat(getPatsObject(), 0) == NULL || work->layer_results_0x6244[2] != 0) {
                    work->step_0x018++;
                    return;
                }
                break;
            case 8:
                work->step_0x018++;
                return;
            case 9:
                work->status_0x174 = 0;
                resetMediatorFlag1D(getInstance());
                work->step_0x018++;
                return;
            case 10:
                if (work->status_0x174 != 0) {
                    work->step_0x018++;
                    return;
                }
                break;
            case 11:
                work->step_0x018++;
                return;
            case 12:
                pmic_disp_off();
                work->flag_0xC499 = 0;
                if (work->flag_0xBF2E != 0) {
                    startTermsCheck(getInstance());
                    work->sub_state_0x017 = 0x65;
                    work->step_0x018 = 0;
                    return;
                }
                if (work->flag_0xBF2D != 0) {
                    startTermsCheck(getInstance());
                    work->sub_state_0x017 = 0x64;
                    work->step_0x018 = 0;
                    work->flag_0xBF2D = 2;
                    return;
                }
                work->sub_state_0x017 = 0x62;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0x62:
            if (getNetworkCommunityPat(getPatsObject(), 0) != NULL) {
                deleteNetworkCommunityPat(getPatsObject(), 0);
            }
            if (getNetworkSessionManagerPat(getPatsObject(), 0) != NULL) {
                deleteNetworkSessionManagerPat(getPatsObject(), 0);
            }
            if (getNetworkLayerPat(getPatsObject(), 0) != NULL) {
                deleteNetworkLayerPat(getPatsObject(), 0);
            }
            getInstance();
            loadPatInterfaceBuffers();
            clearNetworkPat(getPatsObject());
            resetPatInterfaces();
            work->pats_0x000 = NULL;
            work->flag_0xBF2C = 2;
            system_w.field_0x86b = 0;
            resetSystemState(&system_w);
            work->sub_state_0x017 = 0x63;
            work->step_0x018 = 0;
            return;
        case 0x64:
            if (lobby_w.field_0x0B0 == 2 || lobby_w.field_0x0B0 == 4) {
                work->sub_state_0x017 = 0x62;
                work->step_0x018 = 0;
                return;
            }
            break;
        case 0x65:
            if (work->flag_0xBF2E == 7) {
                work->sub_state_0x017 = 0x62;
                work->step_0x018 = 0;
            }
            break;
        }
        break;
    }
}
#pragma pop

/*
 * Focus the network-control work when it is idle.
 */
void NetCtrlWk::updateIfActive(void)
{
    if (net_ctrl_wk->state_0x011 != 0) {
        updateNetworkPatControl();
    }
}

/*
 * Whether the control is in one of its two "server select" sub-states.
 */
BOOL NetCtrlWk::isServerSelectSubState(void)
{
    u8 state = net_ctrl_wk->sub_state_0x017;

    if (state == 0x1F || (u8)(state + 0xE0) <= 1) {
        return TRUE;
    }
    return FALSE;
}

/*
 * The currently selected server id.
 */
u8 NetCtrlWk::getSelectedServer(void)
{
    return net_ctrl_wk->selected_server_0x06A;
}

/*
 * How many of the four server slots are occupied.
 */
s8 countOccupiedServerSlots(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 count;
    s32 i;

    if (work == NULL) {
        return 0;
    }
    count = 0;
    for (i = 0; i < 4; i++) {
        if (work->server_slot_state_0x040[i] == 2) {
            count++;
        }
    }
    return (s8)count;
}

/*
 * The network session manager's readiness probe.
 */
BOOL NetCtrlWk::isSessionManagerReady(void)
{
    return isNetworkSessionManagerPatReady(getNetworkSessionManagerPat(getPatsObject(), 0));
}
/*
 * The lowest occupied server index, or 0 when none is.
 */
u8 NetCtrlWk::getLowestServerIndex(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    u8 best = 0xFF;
    s8 value;
    s32 i;

    if (work == NULL) {
        return 0;
    }
    if (!NetCtrlWk::isSessionManagerReady()) {
        return 0;
    }
    if (work->state_0x011 == 7) {
        for (i = 0; i < 4; i++) {
            value = work->server_index_0x074[i];
            if (value != -1 && best > value) {
                best = value;
            }
        }
    }
    if (best == 0xFF) {
        return 0;
    }
    return best;
}

/*
 * Tell the session manager that a server row was entered.
 */
/* untyped: byte range - the command record the session manager sends to the players */
void broadcastSessionCommand(void* cmd, u32 size)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (NetCtrlWk::isSessionManagerReady() != 0 && work->state_0x011 == 7) {
        NetworkSessionManagerPat* manager = getNetworkSessionManagerPat(getPatsObject(), 0);

        manager->broadcastPlayerSlots((u32)cmd, size);
    }
}

/*
 * Tell the session manager that the server list was left.
 */
void NetCtrlWk::flushSession(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (isSessionManagerReady() != 0 && work->state_0x011 == 7) {
        NetworkSessionManagerPat* manager = getNetworkSessionManagerPat(getPatsObject(), 0);

        manager->flush();
    }
}

/*
 * Whether the low byte of the server rows is the given row.
 */
BOOL NetCtrlWk::hasServerIndex(u32 server_index)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    if (!isSessionManagerReady()) {
        return FALSE;
    }
    if (work->state_0x011 == 7) {
        if ((u8)server_index == work->server_index_0x074[0]) {
            return TRUE;
        }
        if ((u8)server_index == work->server_index_0x074[1]) {
            return TRUE;
        }
        if ((u8)server_index == work->server_index_0x074[2]) {
            return TRUE;
        }
        if ((u8)server_index == work->server_index_0x074[3]) {
            return TRUE;
        }
    }
    return FALSE;
}

/*
 * Whether the server slot at the given index is occupied.
 */
s32 isServerSlotOccupied(u8 index)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    return work->server_slot_state_0x040[index] == 2;
}

/*
 * Whether the control is in its server-select state.
 */
u32 isServerSelectState(void)
{
    return net_ctrl_wk->state_0x011 == 7;
}

/*
 * How many of the four server rows carry a valid index.
 */
u8 NetCtrlWk::countValidServerIndexes(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 count = 0;
    s32 i;

    if (work->state_0x011 == 7) {
        for (i = 0; i < 4; i++) {
            if (work->server_index_0x074[i] != -1) {
                count++;
            }
        }
    }
    return (u8)count;
}

/*
 * Whether the ready counter is at one.
 */
bool isReadyCountOne(void)
{
    return net_ctrl_wk->ready_count_0x044 == 1;
}

/*
 * Whether the control is in city mode (its mode byte is 3).
 */
s32 isCityMode(void)
{
    return net_ctrl_wk->mode_0x010 == 3;
}

/*
 * Whether the control is in city mode, as a member (a second retail copy of the same test).
 */
BOOL NetCtrlWk::isCityModeAlias(void)
{
    return net_ctrl_wk->mode_0x010 == 3;
}

/*
 * Reserve the first free entry of the server/message table.
 */
NetCtrlEntry* NetCtrlWk::reserveEntry(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    for (u32 i = 0; i < 16; i++) {
        if (work->entries_0x7CD8[i].in_use_0x00 == 0) {
            work->entries_0x7CD8[i].in_use_0x00 = 1;
            return &work->entries_0x7CD8[i];
        }
    }
    return NULL;
}

/*
 * Whether the per-session flag is set.
 */
BOOL NetCtrlWk::isSessionFlagSet(void)
{
    return net_ctrl_wk->flag_0xC3F2 == 1;
}

/*
 * Clear the per-session flag.
 */
void NetCtrlWk::clearSessionFlag(void)
{
    net_ctrl_wk->flag_0xC3F2 = 0;
}

#pragma push
#pragma opt_rebuildconditionals off
/*
 * The length of the character (1-3 bytes) starting at the given shift-JIS byte, or 0 when invalid.
 */
s32 getUtf8CharLength(u8* bytes)
{
    s32 first = bytes[0];

    if (first <= 0x7F) {
        return 1;
    }
    if ((u32)(first - 0xC0) <= 0x1F) {
        s32 second = bytes[1];

        if (second == 0) {
            return 0;
        }
        if ((u32)(second - 0x80) > 0x3F) {
            return 0;
        }
        return 2;
    }
    if ((u32)(first - 0xE0) <= 0x0F) {
        s32 second = bytes[1];

        if (second == 0) {
            return 0;
        }
        if ((u32)(second - 0x80) > 0x3F) {
            return 0;
        }
        s32 fourth = bytes[3];

        if (fourth == 0) {
            return 0;
        }
        if ((u32)(fourth - 0x80) > 0x3F) {
            return 0;
        }
        return 3;
    }
    return 0;
}
#pragma pop

/*
 * The printed width of a shift-JIS string: its character count less its space characters.
 */
s32 getPrintedWidth(char* text)
{
    char buffer[0x40];
    char* cursor;
    s32 length;
    s32 spaces;

    buffer[0] = 0;
    strcpy(buffer, text);
    length = flfntStrLen(text);
    spaces = 0;
    cursor = buffer;

    for (;;) {
        s32 step = getUtf8CharLength((u8*)cursor);

        if (step == 0) {
            break;
        }
        if (step == 1 && *cursor == 0x20) {
            spaces++;
        }
        cursor += step;
    }
    return length - spaces;
}

/*
 * Post a named server/message entry.
 */
BOOL NetCtrlWk::postEntry(u8 kind, char* name, u32 value, u8 flags)
{
    if (net_ctrl_wk == NULL) {
        return FALSE;
    }
    if (name == NULL) {
        return FALSE;
    }
    if (!getPrintedWidth(name)) {
        sysSE_req(2);
        return FALSE;
    }
    NetCtrlEntry* entry = reserveEntry();

    if (entry == NULL) {
        return FALSE;
    }
    strcpy(entry->name_0x04, name);
    entry->flags_0x03 = (u8)flags;
    entry->value_0x4C = value;
    entry->kind_0x02 = kind;
    memset(entry->text_0x50, 0, 0xA);
    return TRUE;
}

/*
 * Post a named server/message entry with a second line of text.
 */
BOOL NetCtrlWk::postEntryWithText(u8 kind, char* name, u32 value, u8 flags, char* text)
{
    if (net_ctrl_wk == NULL) {
        return FALSE;
    }
    if (name == NULL) {
        return FALSE;
    }
    if (!getPrintedWidth(name)) {
        sysSE_req(2);
        return FALSE;
    }
    NetCtrlEntry* entry = reserveEntry();

    if (entry == NULL) {
        return FALSE;
    }
    strcpy(entry->name_0x04, name);
    entry->flags_0x03 = (u8)flags;
    entry->value_0x4C = value;
    entry->kind_0x02 = kind;
    memset(entry->text_0x50, 0, 0xA);
    if (text != NULL) {
        strcpy(entry->text_0x50, text);
    }
    return TRUE;
}

/*
 * Restart the network session after a disconnect: reset the counters and flags and re-enter the login state.
 */
BOOL NetCtrlWk::restartSession(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (getLinkStatus() != 1 && system_w.net_result_wait_0x8c1 != 1 && work->sub_state_0x017 != 0x22) {
        return FALSE;
    }
    work->sub_state_0x017 = 0x19;
    work->mode_0x010 = 3;
    work->idle_press_0xC362 = 0;
    work->idle_hold_0xC360 = 0;
    work->idle_frames_0xC364 = 0;
    work->flag_0x82C4 = 0;
    work->flag_0x82C5 = 0;
    work->flag_0x82C7 = 0;
    resetLinkState();
    resetNetSlots(work);
    syncScheduleClock(work);
    lobby_w.field_0x176 = 2;
    return TRUE;
}

/*
 * Whether the server-request state is at two.
 */
BOOL NetCtrlWk::isRequestStateTwo(void)
{
    return net_ctrl_wk->flag_0xBF2C == 2;
}

/*
 * Advise the server-request state.
 */
void NetCtrlWk::setRequestStateOne(void)
{
    net_ctrl_wk->flag_0xBF2C = 1;
}

/*
 * Copy the peer whose id matches the profile's id slot into the player card.
 */
BOOL NetCtrlWk::loadPeerCard(NetPlayerCard* card, u8 slot)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetProfileRec* profile = work->profiles_0x168;
    NetMemberSlot* member;
    NetPeerRec* peer;
    s32 i;

    profile += work->profile_index_0x170;
    if (profile == NULL) {
        return FALSE;
    }
    member = &profile->members_0x090[slot];
    peer = work->peers_0x7488;
    for (i = 0; i < 4; i++, peer++) {
        if (isSameNetId(&member->id_0x20, &peer->id_0x00) == 1) {
            decodePlayerCard((const u8*)&peer->blob_0x20, card);
            strcpy(card->name_0x5CA, peer->name_0x0A.text_0x00);
            strcpy(card->id_0x5DB, peer->id_0x00.text_0x00);
            return TRUE;
        }
    }
    return FALSE;
}

/*
 * The name field of the peer whose id matches, or NULL.
 */
char* NetCtrlWk::findPeerName(const NetworkUniqueId* id)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetPeerRec* peer = work->peers_0x7488;
    s32 i;

    for (i = 0; i < 4; i++, peer++) {
        if (isSameNetId(id, &peer->id_0x00) == 1) {
            return peer->name_0x0A.text_0x00;
        }
    }
    return NULL;
}

/*
 * Whether all three connection flags reached state two, or an error code is pending.
 */
BOOL NetCtrlWk::isConnectionSettled(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work->flag_0x82C5 == 2 && work->flag_0x82C7 == 2 && work->flag_0x82C4 == 2) {
        return TRUE;
    }
    if (work->sub_error_0xC259 != 0) {
        return TRUE;
    }
    return work->error_code_0xC258 != 0;
}

/*
 * Whether the server-info download is under way or done, starting the fetch when idle.
 */
BOOL NetCtrlWk::pollBigDataFetch(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 result;

    if (work->timeout_0xC36C > 0) {
        return TRUE;
    }
    if (work->sub_error_0xC259 != 0) {
        return TRUE;
    }
    if (work->error_code_0xC258 != 0) {
        return TRUE;
    }
    result = work->stepFetch(3);
    if (result == 0) {
        return FALSE;
    }
    if (result == 1) {
        updateLobbyEventFlags();
    }
    work->timeout_0xC36C = get_server_big_data_timeout_element(0);
    return TRUE;
}

/*
 * Whether an error is pending or the schedule fetch made progress.
 */
BOOL NetCtrlWk::pollNoticeFetch(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work->sub_error_0xC259 != 0) {
        return TRUE;
    }
    if (work->error_code_0xC258 != 0) {
        return TRUE;
    }
    return work->stepFetch(4) != 0;
}

/*
 * Raise the per-session request flag.
 */
void NetCtrlWk::raiseRequestFlag(void)
{
    if (net_ctrl_wk != NULL) {
        net_ctrl_wk->flag_0xC1BF = 1;
    }
}

/*
 * Whether `value` passes filter `index` of the first filter table.
 */
BOOL NetCtrlWk::passesFirstFilter(s32 index, u16 value)
{
    NetFilterRec* filter;

    if (net_ctrl_wk == NULL) {
        return FALSE;
    }
    filter = &net_ctrl_wk->config_0x82D8.filters_0x98C[index];
    if (filter->kind_0x1F != 1) {
        return TRUE;
    }
    if (filter->low_0x20 <= value && filter->high_0x22 >= value) {
        return TRUE;
    }
    return FALSE;
}

/*
 * Whether `value` lies inside the id range of server `index`.
 */
BOOL can_enter_server(s32 index, u16 value)
{
    NetCtrlWk* work = net_ctrl_wk;
    u16 high;
    u16 low;

    if (work == NULL) {
        return FALSE;
    }
    high = work->config_0x82D8.ranges_0x13AC[index].high_0x02;
    low = work->config_0x82D8.ranges_0x13AC[index].low_0x00;
    if (low <= value && high >= value) {
        return TRUE;
    }
    return FALSE;
}

/*
 * Step the fetch of server file `kind` (1..4): create the client, open the numbered file, poll the
 * transfer, read it into its buffer and close; returns 1 when done, -1 on error and 0 while running.
 */
s32 NetCtrlWk::stepFetch(s32 kind)
{
    u32 status;
    char path[16];
    void* buffer;
    s32 size;
    u32* checksum;
    NetworkFileFetcher* fetcher;
    s32 file_number;

    switch (kind) {
    case 1:
        buffer = config_0x82D8.server_types_0x000;
        checksum = &fetch_sums_0xA0E4[0];
        size = 5132;
        break;
    case 2:
        buffer = &times_0x96E4;
        checksum = &fetch_sums_0xA0E4[1];
        size = 12;
        break;
    case 3:
        buffer = &bigdata_0x96F0;
        checksum = &fetch_sums_0xA0E4[2];
        size = 2308;
        break;
    case 4:
        buffer = &notice_0x9FF4;
        checksum = &fetch_sums_0xA0E4[3];
        size = 240;
        break;
    default:
        return -1;
    }
    fetcher = fetcher_0x82CC;
    file_number = kind + group_0xC494 * 15;
    switch (fetch_step_0x82D0) {
    case 0:
        fetcher = new NetworkFileFetcher;
        fetcher_0x82CC = fetcher;
        if (fetcher == NULL) {
            fetch_error_0xA0F4.code_0x0 = 0x80000001;
            fetch_error_0xA0F4.detail_0x4 = 0;
            fetch_error_0xA0F4.reason_0x8 = 0x80000000;
            return -1;
        }
        snprintf(path, 16, "%d", file_number);
        if (fetcher->queryChecksum(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 1: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            if (*checksum == status) {
                fetch_step_0x82D0 = 8;
            } else {
                *checksum = status;
                fetch_step_0x82D0++;
            }
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 2:
        snprintf(path, 16, "%d", file_number);
        if (fetcher->open(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 3: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 4:
        if (fetcher->read(buffer, size) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 5: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 6:
        if (fetcher->close() < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 7: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 8:
        fetch_step_0x82D0 = 0;
        fetch_index_0x82D4 = 0;
        delete fetcher;
        fetcher_0x82CC = NULL;
        return 1;
    case 10:
        *checksum = 0;
        fetch_step_0x82D0 = 0;
        fetch_index_0x82D4 = 0;
        fetcher->copyError(&fetch_error_0xA0F4);
        delete fetcher_0x82CC;
        fetcher_0x82CC = NULL;
        return -1;
    }
    return 0;
}

/*
 * The network singleton's game time, or 0 when it is not up.
 */
u32 NetCtrlWk::getNetworkTime(void)
{
    if (getInstance_() == NULL) {
        return 0;
    }
    return getGameTime(getInstance_());
}

/*
 * How far the game time has progressed through the current schedule period (0..1).
 */
f32 NetSchedule::getPhase(void)
{
    u32 now;

    if (getInstance_() == NULL) {
        return 0.0f;
    }
    now = getGameTime(getInstance_());
    if (period_0x04 == 0) {
        period_0x04 = 3000;
    }
    return (f32)((now - base_0x00) % period_0x04) / (f32)period_0x04;
}

/*
 * Which part of the event window the game time is in: 1 before the warning point, 2 before the end,
 * 0 outside the window.
 */
s32 NetRaidTimes::classifyNow(void)
{
    u32 now;

    if (getInstance_() == NULL) {
        return 0;
    }
    now = getGameTime(getInstance_());
    if (start_0x00 < now) {
        if (now < warning_0x04) {
            return 1;
        }
        if (now < end_0x08) {
            return 2;
        }
    }
    return 0;
}

/*
 * Copy the id, name and description of server type `type` (1-based) into `info`.
 */
BOOL NetCtrlWk::getServerTypeInfo(s32 type, NetServerTypeInfo* info)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 index = type - 1;

    if (index < 0) {
        return FALSE;
    }
    info->id_0x00 = work->type_ids_0xA100[index];
    strcpy(info->name_0x02, get_server_type_name(index));
    strcpy(info->description_0x12, get_server_type_desc(index));
    return TRUE;
}

/*
 * Copy the servers of `type` into `views`, skipping the first `skip` and stopping after `max`; returns the count.
 */
s32 NetCtrlWk::listServers(s32 type, NetServerView* views, s32 skip, s32 max)
{
    NetSrvRec* server;
    NetCtrlWk* work = net_ctrl_wk;
    u32 i;
    s32 skipped;
    s32 count;

    if ((u32)(type - 1) > 3) {
        return 0;
    }
    skipped = 0;
    count = 0;
    for (i = 0, server = work->server_list_0x660.entries_0x008; i < work->server_list_0x660.count_0x000; server++, i++) {
        if ((s32)server->type_0x3C != type) {
            continue;
        }
        if (skipped < skip) {
            skipped++;
            continue;
        }
        views->population_0x00 = server->population_0x28;
        views->capacity_0x04 = server->capacity_0x2C;
        views->kind_0x08 = 0x28;
        views->id_0x0A = server->id_0x00;
        strcpy(views->name_0x0C, server->name_0x04);
        count++;
        if (count >= max) {
            break;
        }
        views++;
    }
    return count;
}

/*
 * The number of pages of `per_page` rooms the room list needs.
 */
s32 NetCtrlWk::getRoomPageCount(s32 per_page)
{
    NetworkLayerPat* layer = getNetworkLayerPat(getPatsObject(), 0);
    s32 count = layer->rooms_18A4.count_0x000;
    s32 pages;

    if (count == 0) {
        return 0;
    }
    pages = count / per_page;
    if (count % per_page != 0) {
        pages++;
    }
    return pages;
}

/*
 * Copy up to `max` rooms starting at `first` into `views`; returns how many were copied.
 */
s32 NetCtrlWk::copyRoomViews(NetListView* views, u32 first, s32 max)
{
    NetRoomList* list = &getNetworkLayerPat(getPatsObject(), 0)->rooms_18A4;
    u32 count = list->count_0x000;
    NetRoomRec* room;
    u32 end;
    s32 copied;

    if (first >= count) {
        return 0;
    }
    end = first + max;
    if (end > count) {
        end = count;
    }
    copied = 0;
    room = &list->entries_0x004[first];
    for (; (s32)first < (s32)end; copied++, views++, room++, first++) {
        views->population_0x00 = room->population_0x88;
        views->capacity_0x04 = room->capacity_0x8C;
        views->id_0x08 = room->id_0x40;
        strcpy(views->name_0x0A, room->name_0x44);
    }
    return copied;
}

/*
 * Copy up to `max` cities starting at `first` into `views`; returns how many were copied.
 */
s32 NetCtrlWk::copyCityListViews(NetListView* views, u32 first, s32 max)
{
    NetCityRec* city;
    NetCityList* list = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
    u32 count = list->count_0x000;
    u32 end;
    s32 copied;

    if (first >= count) {
        return 0;
    }
    end = first + max;
    if (end > count) {
        end = count;
    }
    copied = 0;
    city = &list->entries_0x004[first];
    for (; (s32)first < (s32)end; copied++, views++, city++, first++) {
        views->population_0x00 = city->population_0x48;
        views->capacity_0x04 = city->capacity_0x4C;
        views->id_0x08 = city->id_0x00;
        strcpy(views->name_0x0A, city->name_0x04);
    }
    return copied;
}

/*
 * The number of pages of `per_page` cities the city list needs.
 */
s32 NetCtrlWk::getCityPageCount(s32 per_page)
{
    NetworkLayerPat* layer = getNetworkLayerPat(getPatsObject(), 0);
    s32 count = layer->cities_540.count_0x000;
    s32 pages;

    if (count == 0) {
        return 0;
    }
    pages = count / per_page;
    if (count % per_page != 0) {
        pages++;
    }
    return pages;
}

/*
 * The number of cities in the layer's city list.
 */
s32 NetCtrlWk::getCityCount(void)
{
    return getNetworkLayerPat(getPatsObject(), 0)->cities_540.count_0x000;
}

/*
 * Copy up to `max` city rows starting at `first` into `views` with their open/closed/busy/full state.
 */
s32 NetCtrlWk::copyCityViews(NetCityView* views, u32 first, s32 max, u8 keep_counts)
{
    NetCityRec* city;
    u32 end;
    s32 copied = 0;
    NetCityList* list = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
    u32 count = list->count_0x000;

    if (first >= count) {
        return 0;
    }
    end = first + max;
    if (end > count) {
        end = count;
    }
    city = &list->entries_0x004[first];
    for (; (s32)first < (s32)end; copied++, views++, city++, first++) {
        s32 i;

        if (keep_counts == 0) {
            views->population_0x00 = city->population_0x48;
            views->capacity_0x04 = city->capacity_0x4C;
        }
        views->id_0x08 = city->id_0x00;
        views->order_0x0A = city->order_0x50;
        views->state_0x0C = 0;
        if (city->closed_0x78 == 1) {
            views->state_0x0C = 1;
        } else {
            views->state_0x0C = 2;
            if (city->hidden_0x79 == 1) {
                views->state_0x0C = 0;
            } else {
                views->state_0x0C = 2;
                if (city->population_0x48 >= city->capacity_0x4C) {
                    views->state_0x0C = 3;
                }
            }
        }
        strcpy(views->name_0x10, city->name_0x04);
        for (i = 0; i < 4; i++) {
            views->values_0x20[i] = 0;
            if (city->values_0x58[i].value_0x04 != -1) {
                views->values_0x20[i] = city->values_0x58[i].value_0x04;
            }
        }
    }
    return copied;
}

/*
 * Raise the second per-session request flag.
 */
void NetCtrlWk::raiseSecondRequestFlag(void)
{
    if (net_ctrl_wk != NULL) {
        net_ctrl_wk->flag_0xC3F0 = 1;
    }
}

/*
 * Queue command 3 (list refresh) and clear the caller's result byte.
 */
s32 NetCtrlWk::requestListRefresh(s8* result)
{
    *result = 0;
    return queueNetCommand(3, result, 0, 0, NULL);
}

/*
 * The list-refresh request again (a second retail copy that other callers reach).
 */
void NetCtrlWk::requestListRefreshAlias(s8* result)
{
    *result = 0;
    queueNetCommand(3, result, 0, 0, NULL);
}

/*
 * Queue the request to enter city `index` (command 4, or 0x10 for a hidden city), or set the error
 * that explains why the city cannot be entered.
 */
s32 NetCtrlWk::requestEnterCity(s8* result, s32 index, u8 forced)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetCityList* cities;
    NetCityRec* city;

    if (work != NULL) {
        work->flag_0x82C4 = 0;
    }
    *result = 0;
    cities = &getNetworkLayerPat(getPatsObject(), 0)->cities_540;
    city = &cities->entries_0x004[index];
    if (city->hidden_0x79 == 0) {
        if (city->population_0x48 == 0) {
            work->sub_error_0xC259 = 9;
            return 0;
        }
        if (city->population_0x48 == city->capacity_0x4C) {
            work->sub_error_0xC259 = 8;
            return 0;
        }
        if (city->kind_0x54 == 4) {
            work->settings_0x6210[0] = city->values_0x58[0].value_0x04;
            work->settings_0x6210[1] = city->values_0x58[1].value_0x04;
            work->settings_0x6210[2] = city->values_0x58[2].value_0x04;
            work->settings_0x6210[3] = city->values_0x58[3].value_0x04;
        }
        return queueNetCommand(4, result, 0, 1, &index);
    }
    if (forced == 1) {
        work->sub_error_0xC259 = 9;
        return 0;
    }
    return queueNetCommand(0x10, result, 0, 1, &index);
}

/*
 * Report 1 at once when flag 0x69 is set, else queue command 8.
 */
s32 NetCtrlWk::requestCommand08(s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    *result = 0;
    if (work->flag_0x069 == 0) {
        return queueNetCommand(8, result, 0, 0, NULL);
    }
    *result = 1;
    return 1;
}

/*
 * Report 1 at once when flag 0x68 is set, else queue command 7.
 */
s32 NetCtrlWk::requestCommand07(s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    *result = 0;
    if (work->flag_0x068 == 0) {
        return queueNetCommand(7, result, 0, 0, NULL);
    }
    *result = 1;
    return 1;
}

/*
 * Queue command 0xE with one argument.
 */
void NetCtrlWk::requestCommand0E(s8* result, s32 value)
{
    *result = 0;
    queueNetCommand(0xE, result, 0, 1, &value);
}

/*
 * Queue command 0xF with one argument.
 */
s32 NetCtrlWk::requestCommand0F(s8* result, s32 value)
{
    *result = 0;
    return queueNetCommand(0xF, result, 0, 1, &value);
}

/*
 * Queue command 0x17 with one argument.
 */
void NetCtrlWk::requestCommand17(s8* result, s32 value)
{
    *result = 0;
    queueNetCommand(0x17, result, 0, 1, &value);
}

/*
 * Queue command 0x18 with the caller's argument list.
 */
s32 NetCtrlWk::requestCommand18(const s32* args, s8* result)
{
    *result = 0;
    return queueNetCommand(0x18, result, 0, 1, args);
}

/*
 * Submit the four settings to the layer, remember them and queue command 0x11.
 */
void NetCtrlWk::requestSettingsCommand(s8* result, s32 value, const NetSettingsWords* settings)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetLayerSettings request;

    memset(&request, 0, sizeof(request));
    request.count_0x00 = 4;
    request.pairs_0x04[0].enabled_0x0 = 1;
    request.pairs_0x04[0].value_0x4 = settings->word_0x00;
    request.pairs_0x04[1].enabled_0x0 = 1;
    request.pairs_0x04[1].value_0x4 = settings->word_0x04;
    request.pairs_0x04[2].enabled_0x0 = 1;
    request.pairs_0x04[2].value_0x4 = settings->word_0x08;
    request.pairs_0x04[3].enabled_0x0 = 1;
    request.pairs_0x04[3].value_0x4 = settings->word_0x0C;
    getNetworkLayerPat(getPatsObject(), 0)->submitSettings_98(&request);
    work->settings_0x6210[0] = settings->word_0x00;
    work->settings_0x6210[1] = settings->word_0x04;
    work->settings_0x6210[2] = settings->word_0x08;
    work->settings_0x6210[3] = settings->word_0x0C;
    queueNetCommand(0x11, result, 0, 1, &value);
}

/*
 * Queue command 0x12 with one argument.
 */
void NetCtrlWk::requestCommand12(s8* result, s32 value)
{
    queueNetCommand(0x12, result, 0, 1, &value);
}

/*
 * Copy the connected-peer list out for the caller and return its count.
 */
s32 NetCtrlWk::copyPeerList(NetPeerList* list)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetPeerRec* dst;
    NetPeerRec* src;
    s32 i;

    list->count_0x000 = work->peer_count_0x62E8;
    dst = list->peers_0x004;
    src = work->peers_0x7488;
    for (i = 0; i < 4; i++) {
        (dst++)->assign(src++);
    }
    return work->peer_count_0x62E8;
}

/*
 * Copy one connected-peer record.
 */
NetPeerRec& NetPeerRec::assign(const NetPeerRec* src)
{
    id_0x00 = src->id_0x00;
    name_0x0A = src->name_0x0A;
    blob_0x20 = src->blob_0x20;
    return *this;
}

/*
 * The name of server type `index`, or a blank when out of range.
 */
char* get_server_type_name(s32 index)
{
    NetServerType* types = net_ctrl_wk->config_0x82D8.server_types_0x000;

    if (index < 0 || 4 <= index) {
        return " ";
    }
    return types[index].name_0x00;
}

/*
 * The description of server type `index`.
 */
char* get_server_type_desc(s32 index)
{
    return net_ctrl_wk->config_0x82D8.server_types_0x000[index].description_0x18;
}

/*
 * Collect the events of `category` that are enabled, as their indices, up to `max`; returns the count.
 */
s32 NetCtrlWk::collectEvents(s8* out, u8 category, s32 max)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetEventRec* event;
    s32 i;
    s32 count;

    if (work == NULL) {
        return 0;
    }
    event = work->config_0x82D8.events_0x30C;
    count = 0;
    for (i = 0; i < 32; i++, event++) {
        if (event->enabled_0x31 != 0 && (event->mask_0x32 & (1 << category)) != 0) {
            *out++ = i;
            count++;
            if (max <= count) {
                return count;
            }
        }
    }
    return count;
}

/*
 * Collect the enabled filters of the second table that accept `value`, as their indices, up to `max`.
 */
s32 NetCtrlWk::collectSecondFilters(s8* out, u16 value, const u16* table_a, const u16* table_b, s32 table_count, s32 max)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetFilterRec* filter;
    s32 index;
    s32 i;
    s32 count;

    if (work == NULL) {
        return 0;
    }
    filter = work->config_0x82D8.filters_0xAAC;
    count = 0;
    index = 0;
    for (i = 0; i < 64; i++, index++, filter++) {
        if (filter->enabled_0x1E != 0) {
            s32 match = 0;

            switch (filter->kind_0x1F) {
            case 0:
                match = 1;
                break;
            case 1:
                if (value >= filter->low_0x20 && value <= filter->high_0x22) {
                    match = 1;
                }
                break;
            case 2:
                if (filter->low_0x20 < table_count) {
                    s32 offset = filter->low_0x20 * 2;

                    if (*(const u16*)((const u8*)table_a + offset) != 0) {
                        match = 1;
                    }
                    if (*(const u16*)((const u8*)table_b + offset) != 0) {
                        match = 1;
                    }
                }
                break;
            }
            if (match == 1) {
                *out++ = (s8)index;
                count++;
                if (max <= count) {
                    return count;
                }
            }
        }
    }
    return count;
}

/*
 * Collect the enabled filters of the first table whose id range contains `value`, up to `max`.
 */
s32 NetCtrlWk::collectFirstFilters(s8* out, u16 value, s32 max)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetFilterRec* filter;
    s32 i;
    s32 count;

    if (work == NULL) {
        return 0;
    }
    filter = work->config_0x82D8.filters_0x98C;
    count = 0;
    for (i = 0; i < 8; i++, filter++) {
        if (filter->enabled_0x1E != 0 && value >= filter->low_0x20 && value <= filter->high_0x22) {
            *out++ = i;
            count++;
            if (max <= count) {
                return count;
            }
        }
    }
    return count;
}

/*
 * Event entry `index`.
 */
NetEventRec* NetCtrlWk::getEvent(s32 index)
{
    return &net_ctrl_wk->config_0x82D8.events_0x30C[index];
}

/*
 * Filter `index` of the first filter table.
 */
NetFilterRec* NetCtrlWk::getFirstFilter(s32 index)
{
    return &net_ctrl_wk->config_0x82D8.filters_0x98C[index];
}

/*
 * Filter `index` of the second filter table.
 */
NetFilterRec* NetCtrlWk::getSecondFilter(s32 index)
{
    return &net_ctrl_wk->config_0x82D8.filters_0xAAC[index];
}

/*
 * Whether invite `id` (1-based) carries this player's own name: 1 when it does, 0 with a request queued
 * when its slot is unfilled, and -1 when it names someone else.
 */
s32 NetCtrlWk::checkOwnInvite(u8 id, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 arg;

    if (work == NULL) {
        *result = -1;
        return 0;
    }
    if (work->link_state_0xC0BC != 1) {
        *result = -1;
        return 0;
    }
    if (work->invites_0xBF3C[id - 1].valid_0x0B == 1) {
        if (strcmp(work->name_0x7368, work->invites_0xBF3C[id - 1].id_text_0x00) == 0) {
            *result = 1;
            return 1;
        }
        *result = -1;
        return 0;
    }
    *result = 0;
    arg = id;
    return queueNetCommand(0x14, result, 0, 1, &arg);
}

/*
 * Whether invite `id` (1-based) is free or names someone else; queues a request otherwise.
 */
s32 checkOtherInvite(u8 id, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 arg;

    if (work == NULL) {
        *result = -1;
        return 0;
    }
    if (work->link_state_0xC0BC != 1) {
        *result = -1;
        return 0;
    }
    if (work->invites_0xBF3C[id - 1].valid_0x0B == 0) {
        *result = 1;
        return 1;
    }
    if (strcmp(work->name_0x7368, work->invites_0xBF3C[id - 1].id_text_0x00) != 0) {
        *result = 1;
        return 1;
    }
    *result = 0;
    arg = id;
    return queueNetCommand(0x15, result, 0, 1, &arg);
}

/*
 * Whether the account link flag is set.
 */
BOOL NetCtrlWk::isAccountLinked(void)
{
    if (net_ctrl_wk == NULL) {
        return FALSE;
    }
    return net_ctrl_wk->flag_0xC0BD != 0;
}

/*
 * The type name of the selected server, or a blank when none is selected.
 */
char* NetCtrlWk::getSelectedServerTypeName(void)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetServerType* types = work->config_0x82D8.server_types_0x000;
    NetSrvRec* server;

    if (work == NULL) {
        return " ";
    }
    server = &work->server_list_0x660.entries_0x008[work->selected_server_index_0xA114];
    if (server->type_wide_0x38 == 0) {
        return " ";
    }
    return types[(s32)(server->type_wide_0x38 - 1)].name_0x00;
}

/*
 * The name of the selected server, or a blank when the work record is absent.
 */
char* NetCtrlWk::getSelectedServerName(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return " ";
    }
    return work->server_list_0x660.entries_0x008[work->selected_server_index_0xA114].name_0x04;
}

/*
 * The account name, or a blank when it is unset.
 */
char* NetCtrlWk::getAccountNameOrBlank(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return " ";
    }
    if (work->account_name_0xC0C4[0] == 0 && work == NULL) {
        return " ";
    }
    return work->account_name_0xC0C4;
}

/*
 * The nickname, or a blank when it is unset.
 */
char* NetCtrlWk::getNicknameOrBlank(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return " ";
    }
    if (work->nickname_0xC104[0] == 0) {
        return " ";
    }
    return work->nickname_0xC104;
}

/*
 * The text of big-data record `index`, or a blank when the work record is absent.
 */
char* NetCtrlWk::getBigDataText(u8 index)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return " ";
    }
    return work->bigdata_0x96F0.records_0x000[index].text_0x000;
}

/*
 * Mirror the event bits into the lobby's four event flags (all of them while the event is running).
 */
void NetCtrlWk::updateLobbyEventFlags(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    lobby_w.field_0x15C = 0;
    lobby_w.field_0x15D = 0;
    lobby_w.field_0x15E = 0;
    lobby_w.field_0x160 = 0;
    if (work != NULL) {
        if ((work->bigdata_0x96F0.event_bits_0x900 & 1) != 0) {
            lobby_w.field_0x15C = 1;
        }
        if ((work->bigdata_0x96F0.event_bits_0x900 & 2) != 0) {
            lobby_w.field_0x15D = 1;
        }
        if ((work->bigdata_0x96F0.event_bits_0x900 & 4) != 0) {
            lobby_w.field_0x15E = 1;
        }
        if ((work->bigdata_0x96F0.event_bits_0x900 & 8) != 0) {
            lobby_w.field_0x160 = 1;
        }
        if (lobby_w.field_0x15F != 0) {
            lobby_w.field_0x15C = 1;
            lobby_w.field_0x15D = 1;
            lobby_w.field_0x15E = 1;
            lobby_w.field_0x160 = 1;
        }
    }
}

/*
 * The fourth fetch's notice block, or NULL when the work record is absent.
 */
NetServerNotice* NetCtrlWk::getServerNotice(void)
{
    if (net_ctrl_wk == NULL) {
        return NULL;
    }
    return &net_ctrl_wk->notice_0x9FF4;
}

/*
 * The timeout (in frames) the big-data request `index` waits for.
 */
u16 get_server_big_data_timeout_element(s32 index)
{
    return net_ctrl_wk->config_0x82D8.timeouts_0x13BC[index];
}

/*
 * The type index (0-based) of the selected server, or 0 when the work record is absent.
 */
s32 NetCtrlWk::getSelectedServerTypeIndex(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return 0;
    }
    return (s32)((s64)work->server_list_0x660.entries_0x008[work->selected_server_index_0xA114].type_0x3C - 1);
}

/*
 * The lobby-ready byte, once the control has reached its online states.
 */
u8 NetCtrlWk::getLobbyReadyByte(void)
{
    if (net_ctrl_wk == NULL) {
        return 0;
    }
    if (net_ctrl_wk->sub_state_0x017 < 0x32) {
        return 0;
    }
    return net_ctrl_wk->flag_0xBF2D;
}

/*
 * Record a network error code (-1 always wins; any other code only when none is pending).
 */
void setErrorCode(s8 code)
{
    if (net_ctrl_wk != NULL) {
        if (code == -1) {
            net_ctrl_wk->error_code_0xC258 = -1;
            return;
        }
        if (code != 0 && net_ctrl_wk->error_code_0xC258 == 0) {
            net_ctrl_wk->error_code_0xC258 = code;
        }
    }
}

/*
 * Whether a sub-error is pending.
 */
u8 NetCtrlWk::hasSubError(void)
{
    if (net_ctrl_wk == NULL) {
        return 0;
    }
    return net_ctrl_wk->sub_error_0xC259 != 0;
}

/*
 * Clear the pending sub-error.
 */
void NetCtrlWk::clearSubError(void)
{
    if (net_ctrl_wk != NULL) {
        net_ctrl_wk->sub_error_0xC259 = 0;
    }
}

/*
 * Record a sub-error code when it is non-zero.
 */
void NetCtrlWk::setSubError(s8 code)
{
    if (net_ctrl_wk != NULL && code != 0) {
        net_ctrl_wk->sub_error_0xC259 = code;
    }
}

/*
 * The message for the pending network error, or 0 when there is none.
 */
char* NetCtrlWk::getErrorMessage(void)
{
    if (net_ctrl_wk == NULL) {
        return NULL;
    }
    switch (net_ctrl_wk->error_code_0xC258) {
    case 0:
        return NULL;
    case -1:
        return getDefaultErrorMessage();
    default:
        return MH3GetErrorString2(net_ctrl_wk->error_code_0xC258);
    }
}

/*
 * The byte the layer mode flag stores at +0xC498.
 */
u8 NetCtrlWk::getLayerModeByte(void)
{
    if (net_ctrl_wk == NULL) {
        return 0;
    }
    return net_ctrl_wk->field_0xC498;
}

/*
 * Set the byte at +0xC498.
 */
void NetCtrlWk::setLayerModeByte(s32 value)
{
    if (net_ctrl_wk != NULL) {
        net_ctrl_wk->field_0xC498 = (s8)value;
    }
}

/*
 * The message for the pending sub-error, or 0 when there is none.
 */
char* get_network_sub_error_msg(void)
{
    if (net_ctrl_wk == NULL) {
        return NULL;
    }
    switch (net_ctrl_wk->sub_error_0xC259) {
    case 0:
        return NULL;
    case -1:
        return getDefaultSubErrorMessage();
    default:
        return MH3GetErrorString2(net_ctrl_wk->sub_error_0xC259);
    }
}

/*
 * Classify the event window against the game time and update the lobby's event flags; returns the class.
 */
s32 CalculateEvents(void)
{
    s32 window;

    if (net_ctrl_wk == NULL) {
        return 0;
    }
    window = net_ctrl_wk->times_0x96E4.classifyNow();
    lobby_w.field_0x161 = 0;
    lobby_w.field_0x15F = 0;
    switch (window) {
    case 1:
        lobby_w.field_0x161 = 1;
        break;
    case 2:
        lobby_w.field_0x15F = 1;
        NetCtrlWk::updateLobbyEventFlags();
        break;
    }
    return window;
}

/*
 * The schedule phase (0..1), or 0 when the work record is absent.
 */
f32 NetCtrlWk::getSchedulePhase(void)
{
    if (net_ctrl_wk == NULL) {
        return 0.0f;
    }
    return net_ctrl_wk->config_0x82D8.schedule_0x304.getPhase();
}

/*
 * The layer-state byte for slot `index`: the settings word for 0..3, and the layer's status words for 4 and 5.
 */
u8 NetCtrlWk::getLayerSetting(s32 index)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return 0xFF;
    }
    if (index == 4) {
        if (getNetworkLayerPat(getPatsObject(), 0) != NULL && work->layer_state_0x064 == 2) {
            return getNetworkLayerPat(getPatsObject(), 0)->status_F030;
        }
        return 0;
    } else if (index == 5) {
        if (getNetworkLayerPat(getPatsObject(), 0) != NULL && work->layer_state_0x064 == 2) {
            return getNetworkLayerPat(getPatsObject(), 0)->status_F034;
        }
        return 0;
    }
    return work->settings_0x6210[index];
}

/*
 * Copy the roster and the recent-player list out for the caller as name and id-text rows.
 */
void NetCtrlWk::copyRosterLists(NetRosterListView* roster, NetRecentListView* recent)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 i;

    if (work == NULL) {
        return;
    }
    memset(roster, 0, sizeof(*roster));
    memset(recent, 0, sizeof(*recent));
    roster->count_0x000 = work->roster_0xA1B8.count_00;
    for (i = 0; i < roster->count_0x000; i++) {
        NetworkCommunityFriend* entry = &work->roster_0xA1B8.entries_04[i];

        memcpy(roster->rows_0x004[i].name_0x00, entry->name_20, 0x14);
        formatNetId(roster->rows_0x004[i].id_text_0x14, &entry->id_00);
    }
    recent->count_0x000 = work->recent_0xBB84.count_00;
    for (i = 0; i < recent->count_0x000; i++) {
        NetworkCommunityBlocked* entry = &work->recent_0xBB84.entries_04[i];

        memcpy(recent->rows_0x004[i].name_0x00, entry->name_20, 0x14);
        formatNetId(recent->rows_0x004[i].id_text_0x14, &entry->id_00);
    }
}

/*
 * Send a friend request with a message to `id`.
 */
BOOL NetCtrlWk::sendFriendRequest(const NetId* id, const char* message, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    importNetId(&work->request_id_0xC340, id);
    work->result_0xC290 = result;
    *result = 0;
    strcpy(work->message_0xBF08, message);
    getNetworkCommunityPat(getPatsObject(), 0)->blockPlayer(&work->request_id_0xC340);
    return TRUE;
}

/*
 * Accept the friend request from `id`.
 */
BOOL NetCtrlWk::acceptFriendRequest(const NetId* id, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    importNetId(&work->request_id_0xC340, id);
    work->result_0xC290 = result;
    *result = 0;
    getNetworkCommunityPat(getPatsObject(), 0)->unblockPlayer(&work->request_id_0xC340);
    return TRUE;
}

/*
 * Remove `id` from the friend list.
 */
BOOL NetCtrlWk::removeFriend(const NetId* id, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    work->result_0xC290 = result;
    *result = 0;
    importNetId(&work->request_id_0xC340, id);
    getNetworkCommunityPat(getPatsObject(), 0)->removeFriend(&work->request_id_0xC340);
    return TRUE;
}

/*
 * Send an invite of type `kind` to `id`.
 */
BOOL NetCtrlWk::inviteFriend(const NetId* id, s32 kind, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    importNetId(&work->request_id_0xC340, id);
    work->result_0xC290 = result;
    if (result != NULL) {
        *result = 0;
    }
    getNetworkCommunityPat(getPatsObject(), 0)->inviteFriend(&work->request_id_0xC340, kind);
    return TRUE;
}

/*
 * Submit a layer request carrying the text `text` and start the layer's page-100 refresh.
 */
BOOL NetCtrlWk::submitTextSelect(const char* text, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    initNetLayerRequest(&work->layer_request_0xC294);
    work->result_0xC290 = result;
    *result = 0;
    strcpy(work->layer_request_0xC294.text_54, text);
    getNetworkLayerPat(getPatsObject(), 0)->submitSelect_A4(&work->layer_request_0xC294);
    getNetworkLayerPat(getPatsObject(), 0)->requestRefresh_6C(100, 1);
    return TRUE;
}

/*
 * Submit a layer request carrying the id `id` and start the layer's page-100 refresh.
 */
BOOL NetCtrlWk::submitIdSelect(const NetId* id, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    initNetLayerRequest(&work->layer_request_0xC294);
    work->result_0xC290 = result;
    *result = 0;
    importNetId(&work->layer_request_0xC294.id_34, id);
    getNetworkLayerPat(getPatsObject(), 0)->submitSelect_A4(&work->layer_request_0xC294);
    getNetworkLayerPat(getPatsObject(), 0)->requestRefresh_6C(100, 1);
    return TRUE;
}

/*
 * Start a layer refresh unless one is running; returns whether it started (or is already under way).
 */
BOOL NetCtrlWk::startLayerRefresh(s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (work == NULL) {
        return FALSE;
    }
    if (work->timeout_0xC484 > 0) {
        *result = 1;
        return TRUE;
    }
    initNetLayerRequest(&work->layer_request_0xC294);
    work->result_0xC290 = result;
    *result = 0;
    getNetworkLayerPat(getPatsObject(), 0)->submitSelect_A4(&work->layer_request_0xC294);
    if (work->layer_state_0x064 == 2) {
        getNetworkLayerPat(getPatsObject(), 0)->requestRefresh_6C(100, 8);
        work->flag_0xC480 = 1;
        work->timeout_0xC484 = get_server_big_data_timeout_element(4);
        return TRUE;
    } else if (work->layer_state_0x064 == 1) {
        getNetworkLayerPat(getPatsObject(), 0)->requestRefresh_6C(100, 4);
        work->flag_0xC480 = 1;
        work->timeout_0xC484 = get_server_big_data_timeout_element(4);
        return TRUE;
    }
    return FALSE;
}

/*
 * Submit the four slot ids that are set as one layer request and ask the layer for a page of 40.
 */
BOOL NetCtrlWk::submitSlotRequest(NetSlotIds* ids, s8* result)
{
    NetCtrlWk* work = net_ctrl_wk;
    s32 count;
    s32 i;

    if (work == NULL) {
        return FALSE;
    }
    initNetLayerRequest(&work->layer_request_0xC294);
    count = 0;
    for (i = 0; i < 4; i++) {
        if (ids->slots_0x00[i] != -1) {
            work->layer_request_0xC294.items_0x04[count].slot_0x00 = i;
            work->layer_request_0xC294.items_0x04[count].enabled_0x01 = 1;
            work->layer_request_0xC294.items_0x04[count].flag_0x04 = 1;
            work->layer_request_0xC294.items_0x04[count].value_0x08 = ids->slots_0x00[i];
            count++;
        }
    }
    if (count == 0) {
        return FALSE;
    }
    work->layer_request_0xC294.count_0x00 = count;
    work->result_0xC290 = result;
    *result = 0;
    getNetworkLayerPat(getPatsObject(), 0)->submitRequest_9C(&work->layer_request_0xC294);
    getNetworkLayerPat(getPatsObject(), 0)->setPageSize_68(0x28);
    return TRUE;
}

/*
 * Copy the friend list (the layer's when `use_own` is 0, else the work record's own) out as rows.
 */
void NetCtrlWk::copyFriendList(NetFriendListView* out, u8 use_own)
{
    NetCtrlWk* work = net_ctrl_wk;
    NetFriendView* row;
    s32 i;
    NetFriendEntry* entry;

    if (use_own == 0) {
        out->count_0x00 = getNetworkLayerPat(getPatsObject(), 0)->friendList_6BC30.count_0x00;
        entry = getNetworkLayerPat(getPatsObject(), 0)->friendList_6BC30.entries_0x04;
    } else {
        out->count_0x00 = work->friend_list_0xC47C->count_0x00;
        entry = work->friend_list_0xC47C->entries_0x04;
    }
    row = out->rows_0x04;
    for (i = 0; i < out->count_0x00; row++, entry++, i++) {
        formatNetId(row->id_text_0x14, &entry->rec_00.id_0x00);
        strcpy(row->name_0x00, entry->rec_00.name_0x20);
        if (entry->session_38.state_00 != 0) {
            row->status_0x20 = entry->session_38.status_08 >> 24;
            row->area_0x1E = entry->session_38.area_10 >> 16;
            row->rare_0x21 = 0;
        }
    }
}

/*
 * Copy up to `max` community rows starting at `first` into `views`; `*total` receives the community count.
 */
s32 NetCtrlWk::copyCommunityViews(NetCommunityView* views, s32 first, s32 max, s16* total)
{
    NetworkLayerPat* layer = getNetworkLayerPat(getPatsObject(), 0);
    s32 index;
    NetCommunityRec* community;
    s32 count = layer->communities_F1AC.count_0x00000;
    s32 copied;

    *total = count;
    if (count - 1 < first) {
        return 0;
    }
    community = getNetworkLayerPat(getPatsObject(), 0)->communities_F1AC.entries_0x00004;
    community = &community[first];
    copied = 0;
    for (index = first; index < first + max; views++, community++, copied++, index++) {
        if (index >= count || index - first >= max) {
            break;
        }
        views->valid_0x00 = 1;
        strcpy(views->name_0x01, community->name_0x0040);
        strcpy(views->leader_0x21, community->leader_0x0060);
        strcpy(views->comment_0x41, community->comment_0x00A0);
        views->value_0x54 = community->value_0x00E0;
        views->value_0x58 = community->value_0x00EC;
        views->value_0x5C = community->value_0x00E8;
        views->index_0x60 = index;
        views->slots_0x64[0] = community->slot_0x00FC;
        views->slots_0x64[1] = community->slot_0x0104;
        views->slots_0x64[2] = community->slot_0x010C;
        views->slots_0x64[3] = community->slot_0x0114;
    }
    return copied;
}

/*
 * Whether the friend with id `id` has its detail flag set.
 */
BOOL NetCtrlWk::hasFriendDetail(const NetId* id)
{
    NetFriendTable* table;
    s32 i;

    if (net_ctrl_wk == NULL) {
        return FALSE;
    }
    table = &getNetworkLayerPat(getPatsObject(), 0)->friends_3568;
    for (i = 0; i < 100; i++) {
        if (isSameNetId(&table->entries_0x004[i].id_0x00, id) != 0 && table->entries_0x004[i].valid_0x35 != 0) {
            return getNetworkLayerPat(getPatsObject(), 0)->details_595C[i].flag_0x0FD != 0;
        }
    }
    return FALSE;
}

/*
 * The online-support code string, or NULL when the work record is absent.
 */
char* getOnlineSupportCode(void)
{
    if (net_ctrl_wk == NULL) {
        return NULL;
    }
    return net_ctrl_wk->support_code_0xC1DE;
}

/*
 * Select the fetch mode: 1 clears the fetch-off byte, anything else sets it.
 */
void NetCtrlWk::setFetchMode(u32 mode)
{
    if (net_ctrl_wk != NULL) {
        if (mode == 1) {
            net_ctrl_wk->flag_0xC48A = 0;
            setTransferMode(1);
            return;
        }
        net_ctrl_wk->flag_0xC48A = 1;
        setTransferMode(0);
    }
}

/*
 * Step the download of the ten numbered data files into their buffers; returns 1 when all are done, -1 on
 * error and 0 while running.
 */
s32 NetCtrlWk::stepFileDownloads(void)
{
    u32 status;
    char path[16];
    s32 index = fetch_index_0x82D4;
    u32* sum = &file_sums_0xC3C4[index];
    void* buffer = file_buffers_0xC39C[index];
    NetworkFileFetcher* fetcher = fetcher_0x82CC;

    switch (fetch_step_0x82D0) {
    case 0:
        fetch_step_0x82D0++;
        fetch_index_0x82D4 = 0;
        break;
    case 1:
        fetcher = new NetworkFileFetcher;
        fetcher_0x82CC = fetcher;
        if (fetcher == NULL) {
            fetch_error_0xA0F4.code_0x0 = 0x80000001;
            fetch_error_0xA0F4.detail_0x4 = 0;
            fetch_error_0xA0F4.reason_0x8 = 0x80000000;
            return -1;
        }
        snprintf(path, 16, "%d", fetch_index_0x82D4 + (group_0xC494 * 15 + 6));
        if (fetcher->queryChecksum(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 2: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            if (*sum == status) {
                fetch_step_0x82D0 = 9;
            } else {
                *sum = status;
                if (*sum == 0xFFFFFFFF) {
                    fetch_step_0x82D0 = 9;
                } else {
                    fetch_step_0x82D0++;
                }
            }
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 3:
        snprintf(path, 16, "%d", index + group_0xC494 * 15 + 6);
        if (fetcher->open(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 4: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 5:
        if (fetcher->read(buffer, 0x400) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 6: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 7:
        if (fetcher->close() < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 8: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 9:
        delete fetcher;
        fetcher_0x82CC = NULL;
        if (fetch_index_0x82D4 >= 9) {
            fetch_step_0x82D0 = 0;
            fetch_index_0x82D4 = 0;
            return 1;
        }
        fetch_step_0x82D0 = 1;
        fetch_index_0x82D4++;
        break;
    case 10:
        memset(file_sums_0xC3C4, 0, sizeof(file_sums_0xC3C4));
        fetch_step_0x82D0 = 0;
        fetch_index_0x82D4 = 0;
        fetcher->copyError(&fetch_error_0xA0F4);
        delete fetcher_0x82CC;
        fetcher_0x82CC = NULL;
        return -1;
    }
    return 0;
}

/*
 * Copy the 0x2000-byte staging buffer into the caller's buffer.
 */
void NetCtrlWk::copyStaging(u8* dst)
{
    memcpy(dst, net_ctrl_wk->staging_0xC3EC, 0x2000);
}

/*
 * Step the download of numbered file `file` into the staging buffer and verify it against `version`;
 * returns 1 when done, -1 on error and 0 while running.
 */
s32 NetCtrlWk::stepStagingDownload(s32 file, u16 version)
{
    u32 status;
    char path[16];
    u8* staging = staging_0xC3EC;
    NetworkFileFetcher* fetcher = fetcher_0x82CC;

    switch (fetch_step_0x82D0) {
    case 0:
        fetcher = new NetworkFileFetcher;
        fetcher_0x82CC = fetcher;
        if (fetcher == NULL) {
            fetch_error_0xA0F4.code_0x0 = 0x80000001;
            fetch_error_0xA0F4.detail_0x4 = 0;
            fetch_error_0xA0F4.reason_0x8 = 0x80000000;
            return -1;
        }
        snprintf(path, 16, "%d", file + group_0xC494 * 15 + 6);
        if (fetcher->open(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 1: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 2:
        if (fetcher->read(staging, 0x3000) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 3: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 4:
        if (fetcher->close() < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 5: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            fetch_step_0x82D0++;
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 6:
        snprintf(path, 16, "%d", file + group_0xC494 * 15 + 6);
        if (fetcher->queryChecksum(0, path) < 0) {
            fetch_step_0x82D0 = 10;
        } else {
            fetch_step_0x82D0++;
        }
        break;
    case 7: {
        s32 result = fetcher->poll(&status);

        if (result == 0) {
            if (status == 0xFFFFFFFF) {
                fetch_step_0x82D0 = 10;
            } else if (matchesFileVersion(staging, (u16)version) == 0) {
                fetch_step_0x82D0 = 10;
            } else {
                fetch_step_0x82D0++;
            }
        } else if (result < 0) {
            fetch_step_0x82D0 = 10;
        }
        break;
    }
    case 8:
        fetch_step_0x82D0 = 0;
        fetch_index_0x82D4 = 0;
        delete fetcher;
        fetcher_0x82CC = NULL;
        return 1;
    case 10:
        fetch_step_0x82D0 = 0;
        fetch_index_0x82D4 = 0;
        fetcher->copyError(&fetch_error_0xA0F4);
        delete fetcher_0x82CC;
        fetcher_0x82CC = NULL;
        sub_error_0xC259 = 0x10;
        return -1;
    }
    return 0;
}

/*
 * Step the staging download of `file` at `version` on the work record, or fail with -1 when it is absent.
 */
s32 NetCtrlWk::stepStagingDownloadIfUp(s32 file, u32 version)
{
    if (net_ctrl_wk == NULL) {
        return -1;
    }
    return net_ctrl_wk->stepStagingDownload(file, (u16)version);
}

/* The text colours (RGBA) the message renderer selects from. */
u32 text_color_table[8] = {
    0x000000FF, 0xFF435DFF, 0x56FF56FF, 0xFFFF50FF, 0x747EFFFF, 0xFF84FFFF, 0x57FFFFFF, 0xF0F0F0FF,
};

/*
 * Select the text colour `index` from the colour table.
 */
void setTextColor(u8 index)
{
    flfntSetColor(text_color_table[index]);
}

/*
 * Set the text size to a square of `size`.
 */
void setTextSize(s16 size)
{
    flfntSetSize(size, size);
}

/*
 * Print `text` at (x, y), splitting it into runs of at most 300 characters.
 */
void printTextRuns(s16 x, s16 y, s32 unused, char* text)
{
    char run[0x400];
    char* end;

    flfntSetPos(x, y);
    for (;;) {
        u32 i;
        u32 length;

        end = flKnjMsgNumPtr(text, 300);
        if (end == NULL) {
            break;
        }
        memset(run, 0, sizeof(run));
        length = end - text;
        for (i = 0; i < length; i++) {
            run[i] = *text++;
        }
        flfntPrintf(run);
        flfntFlush();
        flfntStackReset();
    }
    flfntPrintf(text);
    flfntFlush();
    flfntStackReset();
}

/*
 * Read the tag name up to the closing '>' into the tag buffer; an over-long or multi-byte name is
 * replaced by "END" and flagged.
 */
void NetTextTagState::parseTag(void)
{
    char* out = tag_0x2D8;
    u16 length;

    memset(out, 0, sizeof(tag_0x2D8));
    length = 0;
    for (;;) {
        char c = *cursor_0x308;
        s32 width;

        *out = c;
        if (c == '>') {
            break;
        }
        out++;
        cursor_0x308++;
        length++;
        width = getUtf8CharLength((u8*)cursor_0x308);
        if (length >= 0x19 || width > 1) {
            memset(tag_0x2D8, 0, sizeof(tag_0x2D8));
            strcpy(tag_0x2D8, "END");
            status_0x30D = 2;
            return;
        }
    }
    cursor_0x308++;
}

/* The message tags `applyTextTag` recognises (`.data` 0x80603CB8), indexed by `NetTextTagState::tag_id_0x30E`. */
const char* text_tag_names[11] = {
    "DUMMY", "BODY", "SIZE", "COLOR", "BR", "CENTER", "LEFT", "RIGHT", "END", "LF", "C",
};

/* The text colour of each colour index (`.data` 0x80603D10) and the font size of each size index (0x80603D20). */
u8 text_color_index_table[16] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x04, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07, 0x07,
};
s16 text_font_size_table[16] = {
    0x0C, 0x0E, 0x10, 0x12, 0x14, 0x16, 0x1A, 0x1E, 0x22, 0x26, 0x2C, 0x30, 0x34, 0x3A, 0x34, 0x42,
};

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Applies the tag `parseTag` just read to the run being filled: its flag bit, and the size, colour or
 * line-feed digit it carries.
 */
void applyTextTag(NetTextTagState* state)
{
    s32 i;
    u8 digit;
    char scratch[8];

    for (i = 0; i < 11; i++) {
        if (findSubstring(state->tag_0x2D8, text_tag_names[i]) != NULL) {
            break;
        }
    }
    switch (i) {
    case 1:
        state->run_0x2F8->flags_0x04 |= 1;
        state->mode_0x30C = 1;
        break;
    case 4:
        state->run_0x2F8->flags_0x04 |= 8;
        state->mode_0x30C = 2;
        break;
    case 5:
        state->run_0x2F8->flags_0x04 |= 0x10;
        break;
    case 6:
        state->run_0x2F8->flags_0x04 |= 0x20;
        break;
    case 7:
        state->run_0x2F8->flags_0x04 |= 0x40;
        break;
    case 8:
        state->run_0x2F8->flags_0x04 |= 0x80;
        break;
    case 2:
        state->run_0x2F8->flags_0x04 |= 2;
        digit = state->tag_0x2D8[5];
        if ((u8)(digit - '0') <= 9) {
            state->run_0x2F8->size_0x09 = digit - '0';
        } else if ((u8)(digit - 'a') <= 5) {
            state->run_0x2F8->size_0x09 = digit - 'a' + 10;
        } else {
            state->run_0x2F8->size_0x09 = digit - 'A' + 10;
        }
        if (state->run_0x2F8->size_0x09 > 15) {
            state->run_0x2F8->size_0x09 = 5;
        }
        break;
    case 3:
        memset(scratch, 0, sizeof(scratch));
        state->run_0x2F8->flags_0x04 |= 4;
        digit = state->tag_0x2D8[6];
        if ((u8)(digit - '0') <= 9) {
            state->run_0x2F8->color_0x08 = digit - '0';
        } else if ((u8)(digit - 'a') <= 5) {
            state->run_0x2F8->color_0x08 = digit - 'a' + 10;
        } else {
            state->run_0x2F8->color_0x08 = digit - 'A' + 10;
        }
        if (state->run_0x2F8->color_0x08 > 15) {
            state->run_0x2F8->color_0x08 = 7;
        }
        break;
    case 10:
        memset(scratch, 0, sizeof(scratch));
        state->run_0x2F8->flags_0x04 |= 4;
        digit = state->tag_0x2D8[2];
        if ((u8)(digit - '0') <= 9) {
            state->run_0x2F8->color_0x08 = digit - '0';
        } else if ((u8)(digit - 'a') <= 5) {
            state->run_0x2F8->color_0x08 = digit - 'a' + 10;
        } else {
            state->run_0x2F8->color_0x08 = digit - 'A' + 10;
        }
        if (state->run_0x2F8->color_0x08 > 15) {
            state->run_0x2F8->color_0x08 = 7;
        }
        break;
    case 9:
        state->run_0x2F8->flags_0x04 |= 0x100;
        state->run_0x2F8->lines_0x0A = state->tag_0x2D8[3] - '0';
        if (state->run_0x2F8->lines_0x0A > 9) {
            state->run_0x2F8->lines_0x0A = 9;
        }
        state->mode_0x30C = 2;
        break;
    }
    state->tag_id_0x30E = i;
}

/*
 * Consumes the tags at the cursor (a `<` not escaped by `\`), stopping after a tag that breaks the run.
 */
void parseTextTags(NetTextTagState* state)
{
    if (*state->cursor_0x308 == '\\') {
        return;
    }
    if (*state->cursor_0x308 != '<') {
        return;
    }
    do {
        if (getUtf8CharLength((u8*)state->cursor_0x308) != 1) {
            return;
        }
        if (*(u8*)state->cursor_0x308 != '<') {
            return;
        }
        state->cursor_0x308++;
        state->parseTag();
        applyTextTag(state);
    } while ((state->run_0x2F8->flags_0x04 & 0x188) == 0);
}

/*
 * Splits the text at the cursor into runs (at most 30): tags start new runs, characters extend the last
 * one, and the line's printed width is counted as it goes.
 */
#pragma push
#pragma opt_propagation off
#pragma opt_dead_assignments off
void layoutTextRuns(NetTextTagState* state)
{
    u32 tag;
    u8 runs;
    s32 length;
    u16 width;
    char glyph[20];

    memset(state, 0, sizeof(state->runs_0x000));
    state->run_0x2F8 = state->runs_0x000;
    state->last_0x2FC = state->runs_0x000;
    tag = 0;
    state->width_0x312 = tag;
    state->tag_id_0x30E = tag;
    runs = 0;
    while (tag != 4 && tag != 8 && tag != 9) {
        for (;;) {
            char* next;

            if (runs > 30) {
                state->status_0x30D = 1;
                return;
            }
            next = flKnjMsgNumPtr(state->cursor_0x308, 8);
            if (next != NULL) {
                u32 count = next - state->cursor_0x308;
                u32 i;

                memset(glyph, 0, sizeof(glyph));
                for (i = 0; i < count; i++) {
                    glyph[i] = (s32)state->cursor_0x308[i];
                }
                length = getUtf8CharLength((u8*)glyph);
                width = getGlyphWidth(glyph);
            } else {
                length = getUtf8CharLength((u8*)state->cursor_0x308);
                width = getGlyphWidth(state->cursor_0x308);
            }
            if (length == 1) {
                if (*state->cursor_0x308 == 0) {
                    state->status_0x30D = 1;
                    return;
                }
                state->tag_id_0x30E = tag;
                parseTextTags(state);
                if (state->tag_id_0x30E == 0) {
                    u16 line = ++state->width_0x312;

                    if (*state->cursor_0x308 == '\\') {
                        state->cursor_0x308++;
                        state->run_0x2F8->flags_0x04 = 1;
                        state->run_0x2F8->text_0x00 = state->cursor_0x308;
                        state->run_0x2F8->length_0x0B = 1;
                        state->last_0x2FC = state->run_0x2F8;
                        state->run_0x2F8 = state->last_0x2FC + 1;
                        runs++;
                    } else {
                        if (*state->cursor_0x308 == '\n') {
                            state->width_0x312 = --line;
                        }
                        state->cursor_0x308++;
                        state->last_0x2FC->length_0x0B++;
                    }
                    continue;
                }
                if (state->tag_id_0x30E == 8 || state->tag_id_0x30E == 4 || state->tag_id_0x30E == 9) {
                    if (state->status_0x30D != 2 && state->tag_id_0x30E == 8) {
                        state->status_0x30D = 1;
                    }
                    return;
                }
                if (*state->cursor_0x308 == '\\') {
                    state->cursor_0x308++;
                    state->run_0x2F8->length_0x0B = 1;
                    state->width_0x312++;
                } else {
                    state->run_0x2F8->length_0x0B = tag;
                }
                state->run_0x2F8->text_0x00 = state->cursor_0x308;
                state->last_0x2FC = state->run_0x2F8;
                state->run_0x2F8 = state->last_0x2FC + 1;
                runs++;
                continue;
            }
            if (state->mode_0x30C == 2) {
                state->mode_0x30C = 1;
                state->run_0x2F8->flags_0x04 = 1;
                state->run_0x2F8->text_0x00 = state->cursor_0x308;
                state->run_0x2F8->length_0x0B = tag;
                state->last_0x2FC = state->run_0x2F8;
                state->run_0x2F8 = state->last_0x2FC + 1;
            }
            if (length == 0) {
                length = 1;
                width = 1;
            }
            state->cursor_0x308 += length;
            state->last_0x2FC->length_0x0B += (u8)length;
            state->width_0x312 += (u16)width;
        }
    }
}
#pragma pop

/* Prints the laid-out runs: each run's flag bits apply its tags to the pen, then its text prints in the run's size
 * (`size`, or the size table's entry when 0); `line_gap` replaces the font height on a plain line break. */
void drawTextRuns(NetTextTagState* state, s16 size, s16 line_gap)
{
    f32 screen[2];
    s32 n;
    s32 bit;
    u32 flags;
    s32 right;

    get_ScreenSize((struct _MH_VEC2*)screen);
    if (state->status_0x30D == 2) {
        return;
    }
    state->run_0x2F8 = state->runs_0x000;
    for (n = 0; n < 30; n++) {
        if (state->run_0x2F8->length_0x0B == 0 && state->run_0x2F8->flags_0x04 == 0) {
            return;
        }
        flags = state->run_0x2F8->flags_0x04;
        for (bit = 0; bit < 16; bit++) {
            if (state->run_0x2F8->flags_0x04 & 2) {
                state->size_0x311 = state->run_0x2F8->size_0x09;
            }
            if (flags & 1) {
                flags >>= 1;
                /* bit n carries tag n + 1 (`text_tag_names`: BODY, SIZE, COLOR, BR, CENTER, LEFT, RIGHT, END, LF, C) */
                switch (bit + 1) {
                case 1:
                    switch (state->align_0x30F) {
                    case 5:
                        state->pen_x_0x304 = (screen[0] - (f32)((state->width_0x312 *
                                                               text_font_size_table[state->size_0x311]) / 2)) / 2.0f;
                        break;
                    case 6:
                        state->pen_x_0x304 = state->origin_x_0x300;
                        break;
                    case 7:
                        right = check_change_widemode_flag() != 0 ? 722 : 540;
                        state->pen_x_0x304 = (state->origin_x_0x300 + right) -
                                             (state->width_0x312 * text_font_size_table[state->size_0x311]) / 2;
                        break;
                    }
                    break;
                case 4:
                    state->pen_x_0x304 = state->origin_x_0x300;
                    if (line_gap == 0) {
                        state->pen_y_0x306 += text_font_size_table[state->size_0x311];
                    } else {
                        state->pen_y_0x306 += line_gap;
                    }
                    break;
                case 5:
                    state->align_0x30F = 5;
                    state->pen_x_0x304 = (screen[0] - (f32)((state->width_0x312 *
                                                           text_font_size_table[state->size_0x311]) / 2)) / 2.0f;
                    break;
                case 6:
                    state->align_0x30F = 6;
                    state->pen_x_0x304 = state->origin_x_0x300;
                    break;
                case 7:
                    state->align_0x30F = 7;
                    right = check_change_widemode_flag() != 0 ? 722 : 540;
                    state->pen_x_0x304 = (state->origin_x_0x300 + right) -
                                         (state->width_0x312 * text_font_size_table[state->size_0x311]) / 2;
                    break;
                case 8:
                    return;
                case 2:
                    state->size_0x311 = state->run_0x2F8->size_0x09;
                    break;
                case 3:
                case 10:
                    setTextColor(text_color_index_table[state->run_0x2F8->color_0x08]);
                    break;
                case 9:
                    state->pen_x_0x304 = state->origin_x_0x300;
                    state->pen_y_0x306 +=
                        (s16)(state->run_0x2F8->lines_0x0A * text_font_size_table[state->size_0x311]);
                    break;
                }
            } else {
                flags >>= 1;
                if (flags == 0) {
                    break;
                }
            }
        }
        if (state->run_0x2F8->length_0x0B != 0 && state->run_0x2F8->text_0x00 != NULL) {
            memset(state->line_0x258, 0, sizeof(state->line_0x258));
            memcpy(state->line_0x258, state->run_0x2F8->text_0x00, state->run_0x2F8->length_0x0B);
            state->line_0x258[state->run_0x2F8->length_0x0B] = 0;
            if (size == 0) {
                font_set_size(text_font_size_table[state->size_0x311], text_font_size_table[state->size_0x311]);
            } else {
                setTextSize(size);
            }
            printTextRuns(state->pen_x_0x304, state->pen_y_0x306, 0, state->line_0x258);
            state->pen_x_0x304 = flfntGetPosX();
        }
        state->run_0x2F8++;
    }
}

#ifdef __cplusplus
}
#endif

/*
 * Lays out and prints an error message at (x, y) in the work record's text-layout block, line by line;
 * returns the pen's final y (0 without a work record, a layout block or a valid first character).
 */
s16 MH3DispErrorString(s16 x, s16 y, s8* text)
{
    NetTextTagState* state;
    s32 i;

    if (net_ctrl_wk == NULL) {
        return 0;
    }
    state = net_ctrl_wk->text_layout_0xC144;
    if (state == NULL) {
        return 0;
    }
    if (getUtf8CharLength((u8*)text) != 1) {
        return 0;
    }
    state->pen_x_0x304 = x;
    state->pen_y_0x306 = y;
    state->origin_x_0x300 = x;
    state->origin_y_0x302 = y;
    state->color_0x310 = 7;
    state->size_0x311 = 4;
    state->align_0x30F = 6;
    state->cursor_0x308 = (char*)text;
    state->mode_0x30C = 0;
    state->status_0x30D = 0;
    setTextColor(7);
    font_set_size(18, 18);
    for (i = 0; i < 26; i++) {
        layoutTextRuns(state);
        drawTextRuns(state, 0, 0);
        if (state->status_0x30D != 0) {
            break;
        }
    }
    setTextColor(7);
    font_set_size(18, 18);
    return state->pen_y_0x306;
}

#ifdef __cplusplus
extern "C" {
#endif

/* 0x804312B8 (0x44): the server's negative-reply message, or the binary's first token when there is none. */
char* getDefaultSubErrorMessage(void)
{
    PatErrorRecord* record = getErrorRecord613c(getInstance_());

    if (record->code_000 != 0) {
        return record->message_008;
    }
    return getBinaryToken(getInstance_(), 0);
}

/* 0x804312FC (0x8): the singleton's negative-reply record. */
PatErrorRecord* getErrorRecord613c(NetworkInstance* self)
{
    return &self->errorRecord_613C;
}

#ifdef __cplusplus
}
#endif

/*
 * The localized message for network error `code` (code 0's message when it is out of range).
 */
char* MH3GetErrorString2(s32 code)
{
    char** table = net_err_msg_tbl_adrs;

    if (code >= net_err_msg_num) {
        code = 0;
    }
    return table[code];
}

#ifdef __cplusplus
extern "C" {
#endif

/* 0x80431324 (0x44): the server's shutdown message, or the binary's first token when there is none. */
char* getDefaultErrorMessage(void)
{
    PatErrorRecord* record = getShutdownRecord6344(getInstance_());

    if (record->code_000 != 0) {
        return record->message_008;
    }
    return getBinaryToken(getInstance_(), 0);
}

/* 0x80431368 (0x8): the singleton's shutdown-notice record. */
PatErrorRecord* getShutdownRecord6344(NetworkInstance* self)
{
    return &self->shutdownRecord_6344;
}

/* 0x80431370 (0x4): converts UTF-8 text to UTF-16. */
s32 netUtf8ToUtf16(u16* dst, s32* dstLength, const u8* src, s32* srcLength)
{
    return ENCConvertStringUtf8ToUtf16(dst, dstLength, src, srcLength);
}

/* 0x80431374 (0x4): converts UTF-16 text to UTF-8. */
s32 netUtf16ToUtf8(u8* dst, s32* dstLength, const u16* src, s32* srcLength)
{
    return ENCConvertStringUtf16ToUtf8(dst, dstLength, src, srcLength);
}

/* 0x80431378 (0x4): converts a UTF-8 message to UTF-16. */
s32 netMessageUtf8ToUtf16(u16* dst, s32* dstLength, const u8* src, s32* srcLength)
{
    return ENCConvertStringUtf8ToUtf16(dst, dstLength, src, srcLength);
}

/*
 * Copies the work record's network settings (name, support code, Pat settings, terms version and the save
 * words) into the network save record.
 */
void exportNetworkSave(NetSaveRecord* save)
{
    NetCtrlWk* work = net_ctrl_wk;

    memcpy(save->name_0x68, work->save_name_0xC1D3, sizeof(save->name_0x68));
    memcpy(save->support_code_0x48, work->support_code_0xC1DE, sizeof(save->support_code_0x48));
    copyPatSettings(&save->settings_0x08, &work->pat_settings_0xC208);
    save->terms_version_0x04 = work->terms_version_0xC200;
    save->byte_0x73 = (s32)work->save_byte_0xC204;
    save->words_0x78[0] = work->save_words_0xC248[0];
    save->words_0x78[1] = work->save_words_0xC248[1];
    save->words_0x78[2] = work->save_words_0xC248[2];
    save->words_0x78[3] = work->save_words_0xC248[3];
}

/*
 * Copies one Pat settings block.
 */
void copyPatSettings(PatSettings* dst, const PatSettings* src)
{
    *dst = *src;
}

/*
 * Restores the work record's network settings from the network save record.
 */
void importNetworkSave(const NetSaveRecord* save)
{
    NetCtrlWk* work = net_ctrl_wk;

    memcpy(work->save_name_0xC1D3, save->name_0x68, sizeof(work->save_name_0xC1D3));
    memcpy(work->support_code_0xC1DE, save->support_code_0x48, sizeof(work->support_code_0xC1DE));
    copyPatSettings(&work->pat_settings_0xC208, &save->settings_0x08);
    work->terms_version_0xC200 = save->terms_version_0x04;
    work->save_byte_0xC204 = save->byte_0x73;
    work->save_words_0xC248[0] = save->words_0x78[0];
    work->save_words_0xC248[1] = save->words_0x78[1];
    work->save_words_0xC248[2] = save->words_0x78[2];
    work->save_words_0xC248[3] = save->words_0x78[3];
}

/* 0x80431548 (0x30): makes the mediator's link check report the link as down. */
void forceNetLinkError(void)
{
    if (getInstance() != NULL) {
        enableMediatorLinkError(getInstance());
    }
}

/* 0x80431578 (0x24): the mediator's graded terms progress. */
s32 getNetTermsProgressLevel(void)
{
    return getTermsProgressLevel(getInstance());
}

/*
 * Derives the two transfer flags from the system's transfer mode bytes, hands them to the mediator and
 * applies the transfer mode.
 */
void applyTransferSettings(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (system_w.transfer_mode_0xa50 == 1) {
        if (system_w.transfer_level_0xa52 == 0) {
            work->transfer_flag_0x7990 = 1;
        } else {
            work->transfer_flag_0x7990 = 0;
        }
        work->transfer_flag_0x7991 = 0;
    } else {
        work->transfer_flag_0x7990 = 1;
        work->transfer_flag_0x7991 = 1;
    }
    setMediatorTransferFlag6DD2(getInstance(), work->transfer_flag_0x7990);
    setMediatorTransferFlag6DD1(getInstance(), work->transfer_flag_0x7991);
    setTransferMode(system_w.transfer_mode_0xa50);
}

/* 0x80431638 (0x58): takes the system's transfer flag byte and hands it to the layer (slot +0xD8). */
void syncNetTransferFlag(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    work->transfer_flag_0x7992 = system_w.transfer_flag_0xa51;
    getNetworkLayerPat(getPatsObject(), 0)->setMediatorValue_D8(work->transfer_flag_0x7992);
}

/*
 * Takes the system's transfer level, re-derives the first transfer flag from it and hands the flag and the
 * level to the mediator.
 */
void applyTransferLevel(void)
{
    NetCtrlWk* work = net_ctrl_wk;

    work->transfer_level_0x7993 = system_w.transfer_level_0xa52;
    if (work->transfer_level_0x7993 == 0 || system_w.transfer_mode_0xa50 == 0) {
        work->transfer_flag_0x7990 = 1;
    } else {
        work->transfer_flag_0x7990 = 0;
    }
    setMediatorTransferFlag6DD2(getInstance(), work->transfer_flag_0x7990);
    setMediatorTransferLevel(getInstance(), system_w.transfer_level_0xa52);
}

/* Switches the transfer mode during a terms update: on (1) only once the layer is past its first state, else off; the
 * mediator, the work record and the sound/system bands are told the mode. */
void setTransferMode(u32 mode)
{
    NetCtrlWk* work = net_ctrl_wk;

    if (isTermsUpdateRunning() == 1) {
        if (mode == 1) {
            if (work->layer_state_0x064 > 1) {
                setMediatorTransferMode(getInstance(), system_w.transfer_mode_0xa50);
                work->flag_0xC49D = system_w.transfer_mode_0xa50;
                setStreamTransferMode(system_w.transfer_mode_0xa50);
                setTransferDisplayState(system_w.transfer_mode_0xa50);
            } else {
                setTransferMode(0);
            }
        } else {
            setMediatorTransferMode(getInstance(), 0);
            work->flag_0xC49D = 0;
            setStreamTransferMode(0);
            setTransferDisplayState(0);
        }
    }
}

/* 0x804317E8 (0x2B4): shows each of the four players' transfer state on the cockpit: 3 when the friend's transfer
 * is active, flagged and ready (and the system's transfer mode is on), 1 active but not ready, 2 otherwise; all 0
 * while the layer is down, the option is off or the transfer flag is clear. */
void updateTransferMode(void)
{
    s32 friendIndex;
    NetPeerRec* peer;
    s32 peerSlot;
    s32 playerSlot;
    s32 i;
    NetCtrlWk* work = net_ctrl_wk;
    NetPlayerCard* player;

    for (i = 0; i < 4; i++) {
        setCockpitTransferMode(i, 0);
    }
    if (work->layer_state_0x064 <= 1) {
        return;
    }
    if (get_option_cfg(28) == 0) {
        return;
    }
    if (work->flag_0xC499 == 0) {
        return;
    }
    if (GameMode_ck() == 1) {
        player = (NetPlayerCard*)get_move_work_adrs(2);
        if (player == NULL) {
            return;
        }
        for (playerSlot = 0; playerSlot < 4; playerSlot++, player++) {
            if (player->active_0x000 == 0) {
                setCockpitTransferMode(playerSlot, 0);
                continue;
            }
            friendIndex = findFriendIndex((const NetId*)player->id_0x5DB);
            if (friendIndex < 0) {
                continue;
            }
            if ((u32)getNetworkLayerPat(getPatsObject(), 0)->isFriendTransferActive_E4(friendIndex) == 1 &&
                (u32)getNetworkLayerPat(getPatsObject(), 0)->getFriendTransferFlag_F0(friendIndex) == 1 &&
                system_w.transfer_mode_0xa50 == 1 &&
                (u32)getNetworkLayerPat(getPatsObject(), 0)->isFriendTransferReady_E8(friendIndex) == 1) {
                setCockpitTransferMode(playerSlot, 3);
            }
        }
    } else {
        for (peerSlot = 0, peer = work->peers_0x7488; peerSlot < 4; peer++, peerSlot++) {
            if (work->used_0x7988[peerSlot] == 0) {
                setCockpitTransferMode(peerSlot, 0);
                continue;
            }
            friendIndex = findFriendIndex(&peer->id_0x00);
            if (getNetworkLayerPat(getPatsObject(), 0)->getFriendFlagC084_EC(friendIndex) != 1) {
                continue;
            }
            if ((u32)getNetworkLayerPat(getPatsObject(), 0)->isFriendTransferActive_E4(friendIndex) == 1 &&
                (u32)getNetworkLayerPat(getPatsObject(), 0)->getFriendTransferFlag_F0(friendIndex) == 1) {
                if (system_w.transfer_mode_0xa50 == 1) {
                    if ((u32)getNetworkLayerPat(getPatsObject(), 0)->isFriendTransferReady_E8(friendIndex) == 1) {
                        setCockpitTransferMode(peerSlot, 3);
                    } else {
                        setCockpitTransferMode(peerSlot, 1);
                    }
                } else {
                    setCockpitTransferMode(peerSlot, 2);
                }
            } else {
                setCockpitTransferMode(peerSlot, 2);
            }
        }
    }
}

/* Hands the layer each connected friend's transfer mode: 1 when the system mode is on, the options allow it and (in a
 * quest session) the peer is not a member without friend details, else 0. */
void updateFriendTransferModes(void)
{
    s32 lobbySlot;
    NetCtrlWk* work = net_ctrl_wk;
    s32 slot;
    NetPeerRec* peer;
    s32 index;

    if (work->flag_0xC499 == 0) {
        return;
    }
    if (GameMode_ck() == 1) {
        for (slot = 0, peer = work->peers_0x7488; slot < 4; peer++, slot++) {
            if (work->used_0x7988[slot] == 0) {
                continue;
            }
            index = findFriendIndex(&peer->id_0x00);
            if (index < 0) {
                continue;
            }
            if (isSessionMemberId(&peer->id_0x00) == 0) {
                if (get_option_cfg(26) == 1 || system_w.transfer_mode_0xa50 == 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 0);
                } else if (NetCtrlWk::hasFriendDetail(&peer->id_0x00) == 0) {
                    getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 1);
                } else {
                    getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 0);
                }
            } else if (system_w.transfer_mode_0xa50 == 0) {
                getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 0);
            } else {
                getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 1);
            }
        }
        return;
    }
    for (lobbySlot = 0, peer = work->peers_0x7488; lobbySlot < 4; peer++, lobbySlot++) {
        if (work->used_0x7988[lobbySlot] == 0) {
            continue;
        }
        index = findFriendIndex(&peer->id_0x00);
        if (system_w.transfer_mode_0xa50 == 0) {
            getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 0);
        } else {
            getNetworkLayerPat(getPatsObject(), 0)->setFriendTransferMode_E0(index, 1);
        }
    }
}

#ifdef __cplusplus
}
#endif

/* Builds the work record's member objects. */
NetCtrlWk::NetCtrlWk()
{
}

/* Destroys the work record's member objects. */
NetCtrlWk::~NetCtrlWk()
{
}
