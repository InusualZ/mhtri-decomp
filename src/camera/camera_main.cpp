/*
 * camera/camera_main.cpp - the game camera: the per-player camera work (`CamWork`, two of them at `camera_work`),
 * its six cameras (follow, aim, shoulder, event, area, lobby), the quake slots and the g3d camera accessors.
 *
 * RANGE.  `.text` 0x802B5640..0x802BF278 (157 functions, every one written; the unit is Matching); extab 0x80013E04..0x8001420C,
 *   extabindex 0x80031B84..0x80032190, `.ctors` 0x8056F380..0x8056F384, `.data` 0x805CFBE8..0x805D39A0, `.bss`
 *   0x806BB7E0..0x806BC300, `.sdata` 0x807924B0..0x807924E8, `.sdata2` 0x8079A4D8..0x8079A600 (the block in
 *   config/RMHE08/splits.txt).  The `.sdata2` pool is emitted from the literals and is byte-identical.
 * FLAGS.  `cflags_main`; the file builds with `#pragma peephole off` (retail keeps the unfused `rlwinm` + `!= 0`,
 *   the `clrlwi`-before-`add` index masks and the `li r0,N` + `psq_lx` epilogue pair) and `#pragma fp_contract off`
 *   (retail keeps `fmuls` + `fadds` in camera_blend_mix and camera_follow_update); four switch functions are
 *   bracketed by `#pragma optimization_level 4` (SHAPES).
 * NAMES.  The record layout is traced from the constructors (CamWork() builds the six cameras in order: CamFollow()
 *   the view's and the follow camera's fifteen vectors, CamAim(), CamShoulder(), CamEvent() (its two key pairs are
 *   constructed in two loops, so they are arrays), CamArea(), CamLobby() with CamLobbyGoal(), then the three
 *   CamQuake() slots; `__sinit` builds `camera_work` with `__construct_array`) and from the camera index each camera
 *   hands camera_view_apply (0..5).  GUESS (from each body and its callers): every `camera_*` function and table name of the
 *   unit, the field names of `CamWork` and its members, and the foreign callee names proposed in
 *   config/RMHE08/name_registry.jsonl with their leaf headers.
 * FLAGS. `camera_quake_apply` takes a scoped `#pragma optimization_level 4` (same size, matches).
 * SHAPES. camera_follow_collide shares the step by reference with the wall turn and masks yaw
 *   into its own word. The wall turn and push-out each use vector helpers, as does the distance
 *   correction. Inlining them places the six VEC3 results at +0x4C, +0x40, +0x34, +0x28, +0x10
 *   and +0x1C in execution order. Naming the scaled delta puts it below the final difference.
 * SHAPES. camera_shoulder_update forms the plane numerator in one expression and names the denominator
 *   before taking its reciprocal. This keeps the z product in f2 and the completed numerator in f12.
 * RESIDUALS.
 *   - `light/light.cpp` views the same 0x4F8 bytes as `LightWork` (light/light_work.h) and declares the accessor
 *     `camera_work_get` with that return type, so this unit returns `camera_work` through that view;
 *     camera_quake_update keeps the `LightWork` member types.
 *   - `.bss` ends 4 bytes short of the claim (0xB1C of 0xB20): the tail is the alignment fill before light's
 *     `.bss`, which flipcheck accepts.
 * DATA.  Every table is defined from the claimed range's bytes and relocations, in retail order, after the
 *   functions that use them: a table defined above its user makes MWCC address it from a hoisted section base
 *   (`...data.0`), which cost camera_follow_update, camera_follow_kill_cut, camera_lobby_update and
 *   camera_quake_apply 3 to 8 points; retail addresses each one through its own symbol.  Placement: the follow,
 *   aim, kill-cut and lobby tables (and the kill-cut shots in `.sdata`) after camera_lobby_goal_set, so the switch
 *   table of camera_event_script_step follows them at +0x21E4; the quake tables and the demo-camera file name before
 *   stage_dcm_path_get; the event scripts, kill-cut modes, demo-camera table, area records and sets and the lobby
 *   views at the foot, after `camera_work`, `stage_dcm_buffer_tbl` and the empty area record in `.bss`.  The area
 *   records are 8-aligned by the compiler (a lone 0x64-byte record is followed by 4 bytes of fill), so the runs
 *   0x805D2F50 (three records) and 0x805D3760 (two) are each one array, the sets pointing at its later elements.
 *   `CamAreaQuad` holds `Vec` corners so the records initialise statically.  The event scripts are word streams
 *   (`u32`, CamScriptOp's encoding); a mode without one holds 0xFFFFFFFF (`CAMERA_EVENT_SCRIPT_NONE`).
 *   GUESS names: `camera_event_script_modeNN` (the event mode indexing `camera_event_scripts`),
 *   `camera_area_set_mNN`/`camera_area_recs_mNN[_aK]` (the first map index of `camera_area_sets` that selects the
 *   set, and the area), `camera_area_set_none`, `camera_area_rec_none`, `camera_lobby_view_N`.
 * SHAPES. CamScriptOp has a signed argument byte. The channel latch loads and extends it in r4,
 *   while the mode setters copy the byte unchanged.
 * SHAPES.  camera_shoulder_update's segment end points are one `VEC3 seg[2]` (an array local takes the slots above `eye`
 *   and constructs in index order, as retail's 0x98/0xA4 do) and `angles` is declared after `key` (below it).
 *   The vector accessors return by value (`get_camera_pos`, `get_camera_direction`, `get_camera_target_pos`,
 *   `camera_view_pos_get`, `camera_proj_mtx_get`): VEC3's copy constructor makes MWCC build the result in the
 *   caller's return slot; `get_current_view_mtx` returns `CamMtx34` for the same reason (MTX34's copy is implicit).
 *   A local retail never constructs is not declared (camera_follow_collide).  A float parameter's
 *   position decides where its load is scheduled (coll_line_check takes the radius third).  Literals are written in
 *   the order the pool holds them (`0.7f + 0.3f * t`).  The switches whose two-value case groups retail tests first
 *   with `subi`/`cmplwi`/`ble` (camera_follow_yaw_input, camera_follow_kill_cut, camera_area_blend_update,
 *   camera_lobby_update) are compiled under `#pragma optimization_level 4` (playbook 108).  `x *= c` keeps the
 *   product's operand order where `x = x * c` puts the constant first (camera_lobby_viewport_fit, camera_dcm_step);
 *   a field read through a local is loaded before the constant it is added to (camera_follow_dive_ck); unrolled
 *   loops carry the per-slot updates (camera_follow_update's closest-height pick, camera_quake_update with an `s16`
 *   index); a few byte fields compare signed through an `(s32)` cast (camera_kill_cut_start, camera_event_path_step);
 *   camera_aim_update reads the scope pick through a signed-byte view of camera_aim_scope_get; camera_follow_snap
 *   copies the range's look-at offset through an inline helper whose local takes the last stack slot.
 * FLAGS. `camera_follow_shake_update` takes a scoped `#pragma optimization_level 4` (same size, matches).
 */

#include "types.h"
#include "nw4r/math.h"
#include "MTX/mtx.h"
#include "light/light_work.h"
#include "Pl/plw.h"
#include "enemy/ENEMY_WORK.h"

#include "scene_current_camera_get.h"
#include "g3d/g3d_camera.h"
#include "g3d/g3d_scnroot.h"
#include "g3d/g3d_calcworld.h"
#include "menu/get_pop_dat_ptr.h"
#include "mh3_pad.h"
#include "Pl/Pl_master_ck.h"
#include "Pl/fn_802693C4.h"

#include "camera/camera_main.h"


/* ------------------------------------------------------------------------------------------------ */
/* types                                                                                             */
/* ------------------------------------------------------------------------------------------------ */

struct CamScriptOp;
struct CamDcmKey;
struct CamAreaRec;
struct _LB_NPC;


/* The view every camera of the work starts with: where it sits and looks, the previous frame's pair, its roll
 * and field of view, and the step/timer pair each camera's state machine runs on.  `camera_view_apply` hands the
 * position, the target, `fovy` and `roll` to the g3d camera the index selects. */
struct CamView {
    /* +0x00 */ nw4r::math::VEC3 pos;
    /* +0x0C */ nw4r::math::VEC3 target;
    /* +0x18 */ nw4r::math::VEC3 prev_pos;
    /* +0x24 */ nw4r::math::VEC3 prev_target;
    /* +0x30 */ f32 roll;
    /* +0x34 */ f32 fovy;
    /* +0x38 */ u8 unused_0x38[0x8];
    /* +0x40 */ u8 active;                  /* the camera drives the view this frame */
    /* +0x41 */ u8 flags;
    /* +0x42 */ u8 step;
    /* +0x43 */ u8 sub_step;
    /* +0x44 */ s16 timer;
    /* +0x46 */ s16 timer_max;
    /* +0x48 */ f32 rate;                   /* 1 / the blend's frame count */
}; /* size: 0x4C */

/* One 0x1C-byte follow-distance record (`camera_range_land`, `camera_range_water` and the single records after them). */
struct CamRange {
    /* +0x00 */ Vec offset;                 /* the camera's offset from the player: y the height, z the distance */
    /* +0x0C */ Vec target_offset;          /* the look-at offset from the player */
    /* +0x18 */ f32 clearance;              /* the least height over the ground under the camera */
}; /* size: 0x1C */

/* The follow camera: the player-tracking view the game uses outside events (camera index 0). */
struct CamFollow : CamView {
    /* 0x802BF1D8 (0xA0): constructs the view's and the follow camera's fifteen vectors. */
    CamFollow() __attribute__((never_inline)) {}

    /* +0x04C */ nw4r::math::VEC3 goal_pos;
    /* +0x058 */ nw4r::math::VEC3 goal_target;
    /* +0x064 */ u32 pitch_goal;
    /* +0x068 */ u32 yaw_goal;
    /* +0x06C */ u32 pitch;
    /* +0x070 */ u32 yaw;
    /* +0x074 */ u32 tilt_goal;
    /* +0x078 */ u32 tilt;
    /* +0x07C */ u8 range;                  /* the follow-distance step, 0..4 */
    /* +0x07D */ u8 pad_0x07D[0x3];
    /* +0x080 */ CamRange* range_rec;
    /* +0x084 */ u8 dive_step;
    /* +0x085 */ u8 pad_0x085;
    /* +0x086 */ s16 dive_timer;
    /* +0x088 */ u8 hit_kind;               /* 1 when a wall, 2 when the water surface clipped the camera */
    /* +0x089 */ u8 pad_0x089[0x8];
    /* +0x091 */ u8 wall_side;              /* which way the camera turns off a wall: 1 or 2 */
    /* +0x092 */ u8 reset;                  /* the next update snaps the camera behind the player */
    /* +0x093 */ u8 pad_0x093[0x9];
    /* +0x09C */ s8 lock_state;             /* the lock-on state camera_follow_lock_update derives */
    /* +0x09D */ u8 lock_delay;
    /* +0x09E */ u8 lock_follow;
    /* +0x09F */ u8 lock_turn;
    /* +0x0A0 */ u8 pitch_hold;
    /* +0x0A1 */ u8 yaw_hold;
    /* +0x0A2 */ u8 shake_count;
    /* +0x0A3 */ u8 turn_latch;
    /* +0x0A4 */ u8 jump_latch;
    /* +0x0A5 */ u8 push_count;
    /* +0x0A6 */ u8 push_mode;
    /* +0x0A7 */ u8 pad_0x0A7;
    /* +0x0A8 */ s16 swim_timer;
    /* +0x0AA */ u8 pitch_manual;
    /* +0x0AB */ u8 pitch_manual_timer;
    /* +0x0AC */ u8 pushed;
    /* +0x0AD */ u8 yaw_snap;
    /* +0x0AE */ u16 yaw_snap_goal;
    /* +0x0B0 */ u8 pitch_snap;
    /* +0x0B1 */ u8 pad_0x0B1;
    /* +0x0B2 */ u16 pitch_snap_goal;
    /* +0x0B4 */ u8 push_hold;
    /* +0x0B5 */ u8 moved;
    /* +0x0B6 */ u8 tilt_state;             /* returned by camera_tilt_state_get */
    /* +0x0B7 */ u8 occluded;
    /* +0x0B8 */ nw4r::math::VEC3 shake_pos_peak;
    /* +0x0C4 */ nw4r::math::VEC3 shake_pos;
    /* +0x0D0 */ nw4r::math::VEC3 shake_target_peak;
    /* +0x0DC */ nw4r::math::VEC3 shake_target;
    /* +0x0E8 */ nw4r::math::VEC3 push_pos;
    /* +0x0F4 */ nw4r::math::VEC3 push_target;
    /* +0x100 */ u8 slot_state[2];          /* camera_shake_slot_free_ck tests, camera_shake_slot_arm arms */
    /* +0x102 */ u8 slot_timer[2];
    /* +0x104 */ f32 slot_rate[2];
    /* +0x10C */ u8 slot_armed[2];
    /* +0x10E */ u8 shake_kind;             /* the row of the shake table `camera_shake_table` */
    /* +0x10F */ u8 shake_latched;
    /* +0x110 */ u16 shake_angle;
    /* +0x112 */ u8 pad_0x112[0x2];
    /* +0x114 */ s32 cut_frame;
    /* +0x118 */ s8 cut_state;              /* camera_target_slot_clear sets -1, camera_cut_active_ck tests > 0 */
    /* +0x119 */ u8 pad_0x119;
    /* +0x11A */ u16 cut_yaw;
    /* +0x11C */ u16 cut_pitch;
    /* +0x11E */ u8 pad_0x11E[0x2];
    /* +0x120 */ nw4r::math::VEC3 cut_center;
    /* +0x12C */ nw4r::math::VEC3 cut_pos;
    /* +0x138 */ nw4r::math::VEC3 cut_offset;
    /* +0x144 */ u8 cut_step;
    /* +0x145 */ u8 cut_next;               /* camera_flag_0x145_set raises it */
    /* +0x146 */ u8 pad_0x146[0x2];
}; /* size: 0x148 */

/* The aim camera: the first-person view of the scopes (camera index 1). */
struct CamAim : CamView {
    /* 0x802BF180 (0x58): constructs the view's vectors, the rotation and the origin. */
    CamAim() __attribute__((never_inline)) {}

    /* +0x4C */ nw4r::math::MTX34 rot;
    /* +0x7C */ nw4r::math::VEC3 origin;
    /* +0x88 */ f32 fovy_min;
    /* +0x8C */ f32 fovy_max;
    /* +0x90 */ f32 fovy_scale;
    /* +0x94 */ f32 fovy_near;
    /* +0x98 */ f32 fovy_far;
    /* +0x9C */ u32 field_0x9C;
    /* +0xA0 */ u32 field_0xA0;
    /* +0xA4 */ s8 kind;                    /* camera_aim_scope_get's pick, -1 when no scope is up */
    /* +0xA5 */ u8 mode;
    /* +0xA6 */ u8 zoom;
    /* +0xA7 */ u8 pad_0xA7;
}; /* size: 0xA8 */

/* The shoulder camera: the over-the-shoulder view of the lock-on (camera index 2). */
struct CamShoulder : CamView {
    /* 0x802BF138 (0x48): constructs the view's four vectors. */
    CamShoulder() __attribute__((never_inline)) {}

    /* +0x4C */ s16 pitch;
    /* +0x4E */ s16 yaw_offset;
    /* +0x50 */ s16 yaw_dir;
    /* +0x52 */ u8 pad_0x52[0x2];
}; /* size: 0x54 */

/* The event camera: the scripted view of demos and kill cuts (camera index 3). */
struct CamEvent : CamView {
    /* 0x802BF0AC (0x8C): constructs the view's vectors and the two key pairs. */
    CamEvent() __attribute__((never_inline)) {}

    /* +0x04C */ nw4r::math::VEC3 pos_keys[2];     /* the interpolation's start and end positions */
    /* +0x064 */ nw4r::math::VEC3 target_keys[2];  /* the interpolation's start and end targets */
    /* +0x07C */ union {
        CamScriptOp* script;                /* the next script word */
        CamDcmKey* keys;                    /* the demo-camera key run (`stage_dcm_buffer_tbl`) */
    };
    /* +0x080 */ CamScriptOp* loop;
    /* +0x084 */ u8 interp;
    /* +0x085 */ u8 pos_space;
    /* +0x086 */ u8 target_space;
    /* +0x087 */ u8 pos_arg;
    /* +0x088 */ u8 target_arg;
    /* +0x089 */ u8 field_0x89;
    /* +0x08A */ u8 mode;                   /* the requested event mode */
    /* +0x08B */ s8 result;
    /* +0x08C */ struct _ENEMY_WORK* enemy; /* the monster the event frames */
    /* +0x090 */ f32 field_0x90;
    /* +0x094 */ f32 field_0x94;
    /* +0x098 */ s32 field_0x98;
    /* +0x09C */ s32 field_0x9C;
    /* +0x0A0 */ s32 field_0xA0;
    /* +0x0A4 */ s32 field_0xA4;
    /* +0x0A8 */ u32 roll_start;            /* 65536ths of a turn */
    /* +0x0AC */ u32 roll_end;
    /* +0x0B0 */ u32 fovy_start;
    /* +0x0B4 */ u32 fovy_end;
    /* +0x0B8 */ s32 field_0xB8;
    /* +0x0BC */ s32 field_0xBC;
    /* +0x0C0 */ s16 field_0xC0;
    /* +0x0C2 */ s16 field_0xC2;
    /* +0x0C4 */ s32 field_0xC4;
    /* +0x0C8 */ s32 field_0xC8;
    /* +0x0CC */ s16 field_0xCC;
    /* +0x0CE */ s16 field_0xCE;
    /* +0x0D0 */ s32 field_0xD0;
    /* +0x0D4 */ s32 field_0xD4;
    /* +0x0D8 */ s32 field_0xD8;
    /* +0x0DC */ s32 field_0xDC;
    /* +0x0E0 */ s32 field_0xE0;
    /* +0x0E4 */ s32 field_0xE4;
    /* +0x0E8 */ s32 field_0xE8;
    /* +0x0EC */ s32 field_0xEC;
    /* +0x0F0 */ u8 field_0xF0[4];
    /* +0x0F4 */ CamScriptOp* mark;
    /* +0x0F8 */ f32 field_0xF8;
    /* +0x0FC */ u8 field_0xFC;
    /* +0x0FD */ u8 slot;                   /* the `stage_dcm_buffer_tbl` slot the keys came from */
    /* +0x0FE */ s16 frames;
    /* +0x100 */ s16 length;                /* returned by camera_event_length_get */
    /* +0x102 */ u8 talk_step;
    /* +0x103 */ u8 pad_0x103;
}; /* size: 0x104 */

/* The area camera: the fixed views a map's area records place (camera index 4). */
struct CamArea : CamView {
    /* 0x802BF044 (0x68): constructs the view's and the area camera's eight vectors. */
    CamArea() __attribute__((never_inline)) {}

    /* +0x4C */ u32 field_0x4C;
    /* +0x50 */ u32 field_0x50;
    /* +0x54 */ s8 area_id;
    /* +0x55 */ s8 prev_area_id;
    /* +0x56 */ u8 changed;
    /* +0x57 */ u8 pad_0x57;
    /* +0x58 */ CamAreaRec* rec;
    /* +0x5C */ CamAreaRec* prev_rec;
    /* +0x60 */ f32 distance;
    /* +0x64 */ f32 height;
    /* +0x68 */ f32 pitch;                  /* degrees */
    /* +0x6C */ f32 yaw;                    /* degrees */
    /* +0x70 */ f32 distance_from;
    /* +0x74 */ f32 height_from;
    /* +0x78 */ f32 pitch_from;
    /* +0x7C */ f32 yaw_from;
    /* +0x80 */ u8 reload;
    /* +0x81 */ u8 pad_0x81[0x3];
    /* +0x84 */ nw4r::math::VEC3 rec_pos;   /* the fixed position the record places the camera at */
    /* +0x90 */ nw4r::math::VEC3 field_0x90;
    /* +0x9C */ nw4r::math::VEC3 start_pos; /* where the blend to `rec_pos` starts */
    /* +0xA8 */ nw4r::math::VEC3 field_0xA8;
}; /* size: 0xB4 */

/* The floor quad of an area-camera record: four corners (in order around the quad) and the height of the
 * volume over the first one. */
struct CamAreaQuad {
    /* +0x00 */ Vec corner[4];
    /* +0x30 */ f32 height;
}; /* size: 0x34 */

/* One 0x64-byte area-camera record: the area it belongs to, the camera kind, the floor quad the player must
 * stand in, the four camera parameters, the blend length, the camera position and the clamp box. */
struct CamAreaRec {
    /* +0x00 */ u8 id;
    /* +0x01 */ u8 kind;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ CamAreaQuad quad;
    /* +0x38 */ f32 param[4];               /* distance, height, pitch, yaw */
    /* +0x48 */ u8 blend_frames;
    /* +0x49 */ u8 pad_0x49[0x3];
    /* +0x4C */ Vec pos;
    /* +0x58 */ f32 box_x;
    /* +0x5C */ f32 box_y;
    /* +0x60 */ f32 box_z;
}; /* size: 0x64 */

/* The lobby camera's manual height and distance limits (`camera_lobby_range_default`, `camera_lobby_range_kind2`, `camera_lobby_range_kind1`). */
struct CamLobbyRange {
    /* +0x0 */ f32 height_min;
    /* +0x4 */ f32 height_max;
    /* +0x8 */ f32 distance_min;
    /* +0xC */ f32 distance_max;
}; /* size: 0x10 */

/* One 8-byte entry of a map's area-camera table (`camera_area_sets[mapno]`, indexed by area): the records of the
 * area and how many there are. */
struct CamAreaSet {
    /* +0x0 */ s8 id;                       /* -1 in the first entry when the map has no area cameras */
    /* +0x1 */ u8 count;
    /* +0x2 */ u8 pad_0x2[0x2];
    /* +0x4 */ CamAreaRec* recs;
}; /* size: 0x8 */

/* The lobby camera's goal: where it heads, what it looks at, and how it gets there. */
struct CamLobbyGoal {
    /* 0x802BF004 (0x40): constructs the goal's three vectors. */
    CamLobbyGoal() __attribute__((never_inline)) {}

    /* +0x00 */ nw4r::math::VEC3 pos;
    /* +0x0C */ nw4r::math::VEC3 target;
    /* +0x18 */ u8 step;                    /* returned by camera_mode_cur_get */
    /* +0x19 */ u8 field_0x19;
    /* +0x1A */ u8 pad_0x1A[0x2];
    /* +0x1C */ _LB_NPC* npc;
    /* +0x20 */ f32 lift;
    /* +0x24 */ f32 height;
    /* +0x28 */ f32 distance;
    /* +0x2C */ f32 fovy;
    /* +0x30 */ s16 blend;
    /* +0x32 */ u8 armed;                   /* camera_lobby_disarm clears it */
    /* +0x33 */ u8 kind;
    /* +0x34 */ s16 swing;
    /* +0x36 */ u8 talk_lock;               /* camera_talk_lock_set stores it */
    /* +0x37 */ u8 manual;                  /* camera_lobby_manual_set stores it */
    /* +0x38 */ f32 tilt;
    /* +0x3C */ nw4r::math::VEC3 look;
}; /* size: 0x48 */

/* The lobby camera (camera index 5). */
struct CamLobby : CamView {
    /* 0x802BEFB4 (0x50): constructs the view's four vectors and the goal. */
    CamLobby() __attribute__((never_inline)) {}

    /* +0x4C */ CamLobbyGoal goal;
    /* +0x94 */ u8 pad_0x94[0x4];
}; /* size: 0x98 */

/* One quake slot: CamWork carries three of them (`set_quake_sub`, `camera_pl_quake2_req`, `camera_shake_req`). */
struct CamQuake {
    /* 0x802BEF84 (0x30): constructs the quake slot's origin. */
    CamQuake() __attribute__((never_inline)) {}

    /* +0x00 */ nw4r::math::VEC3 origin;
    /* +0x0C */ u8 active;
    /* +0x0D */ u8 kind;                    /* low five bits index the duration and amplitude tables */
    /* +0x0E */ s16 timer;
    /* +0x10 */ u8 level;
    /* +0x11 */ u8 pad_0x11[0x3];
}; /* size: 0x14 */

/* The camera work: the six cameras, the player they follow and the quake slots (two of them at
 * `camera_work`, one per split-screen player; `camera_work_get` returns the current one). */
struct CamWork {
    /* 0x802BEF00 (0x84): constructs the six cameras in turn, then the three quake slots. */
    CamWork() __attribute__((never_inline)) {}

    /* +0x000 */ CamFollow follow;
    /* +0x148 */ CamAim aim;
    /* +0x1F0 */ CamShoulder shoulder;
    /* +0x244 */ CamEvent event;
    /* +0x348 */ CamArea area;
    /* +0x3FC */ CamLobby lobby;
    /* +0x494 */ _PLW* player;
    /* +0x498 */ u8 index;                  /* the split-screen player this work belongs to */
    /* +0x499 */ u8 kind;                   /* the default camera */
    /* +0x49A */ u8 field_0x49A;
    /* +0x49B */ u8 active_kind;            /* the camera driving the view, 0xFF while none */
    /* +0x49C */ u8 invert;                 /* bit 0 inverts the yaw input, bit 1 the pitch input */
    /* +0x49D */ u8 pad_0x49D;
    /* +0x49E */ u16 pad_state[5];          /* the controller words camera_pad_state_get copies from `Psw` */
    /* +0x4A8 */ CamQuake quake[3];
    /* +0x4E4 */ struct _ENEMY_WORK* mode_enemy;
    /* +0x4E8 */ u8 mode_req;               /* the event mode camera_mode_req posts */
    /* +0x4E9 */ u8 pad_0x4E9[0x3];
    /* +0x4EC */ u32 view_pitch;
    /* +0x4F0 */ u32 view_yaw;
    /* +0x4F4 */ u16 area_handle;
    /* +0x4F6 */ u8 lobby_kind;
    /* +0x4F7 */ u8 slot_bits;              /* the camera-slot bit flags (camera_slot_bit_set/70/1CC) */
}; /* size: 0x4F8 */

/* The matrix the C++ camera accessor returns: the math type with a copy constructor, which makes the compiler
 * build the returned local in the caller's return slot (the accessor's mangling carries no return type, so the
 * callers' declarations in `camera/camera.h` name the plain math type). */
struct CamMtx34 : nw4r::math::MTX34 {
    CamMtx34() {}
    CamMtx34(const CamMtx34& other)
    {
        *(nw4r::math::MTX34*)this = other;
    }
}; /* size: 0x30 */

/* The 0x24-byte demo-camera key camera_dcm_length_get walks; it reads the frame word of each. */
struct CamDcmKey {
    /* +0x00 */ s32 frame;                  /* negative ends the run */
    /* +0x04 */ f32 fovy;
    /* +0x08 */ f32 roll;
    /* +0x0C */ nw4r::math::VEC3 pos;
    /* +0x18 */ nw4r::math::VEC3 target;
}; /* size: 0x24 */

/* One 4-byte entry of the demo-camera table (`camera_dcm_table`): the event mode the keys play for and how they
 * play (bit 0 relative to the monster, bit 1 kept out of the walls, bit 3 holding the last key). */
struct CamDcmEntry {
    /* +0x0 */ u16 mode;                    /* 0xFFFF ends the table */
    /* +0x2 */ u16 flags;
}; /* size: 0x4 */

/* One event-camera script word: the opcode, the word count to the next one, an argument byte and a 16-bit
 * value (sharing the first two bytes), then the opcode's 32-bit data. */
struct CamScriptOp {
    /* +0x0 */ union {
        /* +0x0 */ s16 value;
        /* +0x0 */ struct {
            /* +0x0 */ u8 low;
            /* +0x1 */ s8 arg;
        } bytes; /* size: 0x2 */
    };
    /* +0x2 */ s8 size;
    /* +0x3 */ s8 opcode;
    /* +0x4 */ s32 data[3];
}; /* size: 0x10 (the data words an opcode carries; the shortest word is 4 bytes) */

/* One 8-byte kill-cut shot record (`.sdata` 0x807924B0..0x807924D8): when it starts, how long it runs and
 * its field of view. */
struct CamCutShot {
    /* +0x0 */ s16 start;
    /* +0x2 */ s16 length;
    /* +0x4 */ s16 fovy;
    /* +0x6 */ u8 pad_0x6[0x2];
}; /* size: 0x8 */

/* One 0x18-byte aim-camera eye record per scope (`camera_aim_eye_table`): the eye's offset in the player's frame and
 * the look point's. */
struct CamAimEye {
    /* +0x00 */ f32 x;
    /* +0x04 */ f32 height;
    /* +0x08 */ f32 z;
    /* +0x0C */ Vec look;
}; /* size: 0x18 */

/* One 0xC-byte row of the follow camera's shake table (`camera_shake_table`). */
struct CamShake {
    /* +0x0 */ u8 count;                    /* how many frames the shake builds up */
    /* +0x1 */ u8 frames;                   /* how many frames it decays over */
    /* +0x2 */ u8 pad_0x2[0x2];
    /* +0x4 */ f32 pos_scale;
    /* +0x8 */ f32 target_scale;
}; /* size: 0xC */

/* The camera's view of a pad record's control words from +0xD6 (`Psw`). */
struct CamPadControls {
    /* +0x00 */ u16 stick_x;
    /* +0x02 */ u8 pad_0x02[0x2];
    /* +0x04 */ u16 stick_y;
    /* +0x06 */ u8 pad_0x06[0x2];
    /* +0x08 */ u16 buttons;
    /* +0x0A */ u8 pad_0x0A[0x8];
    /* +0x12 */ u16 trigger_hold;
    /* +0x14 */ u8 pad_0x14[0x2];
    /* +0x16 */ u16 trigger_press;
}; /* size: 0x18 */

extern "C" {

/* Defined later in this file. */
void camera_scene_posture_init(u8 index, s32 camera);
void camera_water_cell_update(CamWork* work);
void camera_follow_reset(CamWork* work);
void camera_follow_update(CamWork* work);
void camera_follow_yaw_input(CamWork* work, CamFollow* cam, _PLW* player);
s32 camera_lock_drift(u32 angle, f32 low, f32 high, f32 scale);
void camera_follow_pitch_input(CamWork* work, CamFollow* cam, _PLW* player);
void camera_pad_state_clear(CamWork* work);
u32 camera_follow_wall_dist(CamFollow* cam, nw4r::math::VEC3* pos, u16 yaw, f32* dist);
u8 camera_follow_wall_ck(CamFollow* cam, nw4r::math::VEC3* pos, u16 yaw);
void camera_follow_collide(CamWork* work, CamFollow* cam, _PLW* player);
u32 camera_follow_dive_ck(CamFollow* cam);
u32 camera_player_surface_ck(_PLW* player);
u32 camera_player_climb_ck(_PLW* player, u8 kind);
u32 camera_follow_shake_ck(CamFollow* cam, _PLW* player, u8 kind);
u32 camera_follow_weapon_shake_ck(CamFollow* cam, _PLW* player, u8 kind);
bool camera_shake_slot_free_ck(CamFollow* cam, u8 index);
void camera_shake_slot_arm(CamFollow* cam, u8 index, u8 frames);
void camera_follow_shake_update(CamFollow* cam, _PLW* player);
void camera_follow_push_apply(CamFollow* cam);
void camera_follow_lock_update(CamFollow* cam, _PLW* player);
u8 camera_lock_state_get(void);
void camera_follow_snap(CamFollow* cam, _PLW* player);
void camera_follow_kill_cut(CamFollow* cam, _PLW* player);
f32 camera_blend_ease(s16 timer, f32 rate, f32 power);
f32 camera_blend_mix(f32 a, f32 b, f32 t);
s32 camera_angle_approach(u32 a, u32 b, u8 shift);
bool camera_cut_active_ck(void);
bool camera_area_active_ck(void);
u32 camera_underwater_ck(void);
u32 camera_input_ok_ck(_PLW* player);
u8 camera_water_clamp(CamView* cam, nw4r::math::VEC3* target);
void camera_pad_state_get(CamWork* work);
void camera_aim_reset(CamWork* work);
void camera_aim_update(CamWork* work);
void camera_shoulder_update(CamWork* work);
void camera_area_cam_reset(CamWork* work);
void camera_area_cam_update(CamWork* work);
void camera_lobby_reset(CamWork* work);
void camera_lobby_frame(CamWork* work);
void camera_lobby_goal_set(_LB_NPC* npc, nw4r::math::VEC3* look, nw4r::math::VEC3* pos, u8 snap);
void camera_event_reset(CamWork* work);
void camera_event_update(CamWork* work);
/* free: C linkage evidenced - the map row is the unmangled `camera_view_pos_get` */
nw4r::math::VEC3 camera_view_pos_get(u8 kind);
f32 camera_fovy_get(void);
f32 camera_roll_get(void);
void camera_area_rec_take(CamArea* cam, CamAreaRec* rec);
void camera_area_blend_update(CamWork* work, CamArea* cam);
CamAreaRec* camera_area_rec_find(CamArea* cam, CamAreaRec* rec, u8 count, nw4r::math::VEC3* pos);
void camera_area_param_take(CamArea* cam, const CamAreaRec* rec);
void camera_area_blend_start(CamArea* cam, s32 frames);
void camera_area_blend_ck(CamArea* cam);
void camera_area_orbit_blend(CamWork* work, CamArea* cam);
void camera_area_fixed_blend(CamWork* work, CamArea* cam);
void camera_lobby_enter(void);
void camera_lobby_leave(void);
void camera_talk_reset(void);
bool camera_work_ck(void);
s32 camera_event_script_step(CamWork* work, CamEvent* cam);
void camera_script_pos_read(nw4r::math::VEC3* out, CamEvent* cam, CamScriptOp* op);
void camera_script_target_read(nw4r::math::VEC3* out, CamEvent* cam, CamScriptOp* op);
void camera_event_channel_latch(CamEvent* cam, u32 mask);
void camera_event_path_step(CamWork* work, CamEvent* cam);
void camera_event_enemy_get(CamEvent* cam, u32* angle, nw4r::math::VEC3* pos);
void camera_event_enemy_angles_get(CamEvent* cam, u32* angle_a, u32* angle_b, nw4r::math::VEC3* pos);
bool camera_event_enemy_mode1_ck(CamEvent* cam);
bool camera_event_enemy_mode2_ck(CamEvent* cam);
s16 camera_dcm_length_get(CamEvent* cam);
s32 camera_dcm_step(CamWork* work, CamEvent* cam);
u8 camera_aim_zoom_get(u32 unused, u8* out_mode, u8* out_zoom, f32* out_scale);
u32 camera_mode1_ck(void);
void camera_position_set(nw4r::g3d::Camera* cam, const nw4r::math::VEC3* pos);
s32 camera_angle_y_get(void);
void camera_area_reset(void);
void camera_kill_cut_start(u8 id, struct _ENEMY_WORK* enemy);
void camera_quake_apply(CamWork* work, CamQuake* slot, u8 index);
}

/* The camera's C++ entry points (`camera/camera.h` declares them for the other units). */
nw4r::math::VEC3 get_camera_pos(void);
nw4r::math::VEC3 get_camera_direction(void);
CamMtx34 get_current_view_mtx(void);
void set_quake_sub(u8 kind, nw4r::math::VEC3* origin);

extern "C" {
void camera_mode_req(u8 kind, struct _ENEMY_WORK* enemy);
s32 camera_event_script_run(CamWork* work, CamEvent* cam);
s32 camera_event_dcm_run(CamWork* work, CamEvent* cam);
bool camera_slot_bit_ck(CamWork* work, u8 slot);
bool camera_slot_all_ck(CamWork* work);
void camera_dcm_buffers_clear(void);
void camera_view_apply(u8 index, nw4r::math::VEC3* pos, nw4r::math::VEC3* target, f32 fovy, f32 roll);
void camera_view_angles_update(CamWork* work);
void camera_quake_update(LightWork* self, u8 index);
}

/* Owner headers (rule 2): every symbol a registered unit defines is declared in that unit's header,
 * never here.  `unsplit/unknown.h` carries the module-ambiguous ones. */
#include "ef/fn_800CDB2C.h"
#include "userdata_util.h"
#include "g3d/g3d_anmscn.h"
#include "lobby/lb_npc.h"
#include "stage/stg_w.h"
#include "unsplit/Runtime.PPCEABI.H.h"
#include "stage/get_now_mapno.h"
#include "gx.h"
#include "unsplit/ef.h"
#include "unsplit/g3d.h"
#include "Pl/pl_act_no_eft_ck.h"
#include "Pl/pl_act.h"
#include "mh3_pad/system_w.h"
#include "vec3_scale.h"
#include "ef/vec3_div.h"
#include "enemy/enemy_control.h"
#include "Pl/pl_coll.h"
#include "MSL/mathf.h"
#include "lobby/lb_npc.h"
#include "lobby/lb_cmd_held_ck.h"
#include "ef/system_lobby_flag_get.h"
#include "ef/sys_quest_move.h"
#include "lobby/event_demo_running_ck.h"
#include "main.h"
#include "Network/network_pat_control.h"
#include "lobby/lb_server_sel_trans.h"
#include "screen_filter.h"

#include "mh3_pad/Psw.h"
#include "ef/get_move_work_adrs.h"

/* The leaf headers of the callees the owners declare nowhere this unit can include (rule 2). */
#include "screen_aspect_get.h"
#include "word_read.h"
#include "scene_camera_get.h"
#include "scene_current_camera_get.h"
#include "scene_current_camera_set.h"
#include "vec3_lerp.h"
#include "g3d/camera_get_position.h"
#include "g3d/camera_posture_get.h"
#include "g3d/camera_set_viewport.h"
#include "ef/system_lobby_room_get.h"
#include "enemy/em_kill_cut_target_get.h"
#include "lobby/lb_screen_rect_get.h"
#include "Pl/pl_now_area_ck.h"
#include "Pl/pl_camera_reset_ck.h"
#include "Pl/pl_target_lock_ck.h"
#include "Pl/pl_camera_close_ck.h"
#include "Pl/pl_eye_mtx_get.h"
#include "Pl/stage_water_surface_get.h"
#include "Pl/coll_line_check.h"
#include "menu/coll_push_out.h"
#include "stage/stage_pos_z_low_ck.h"
#include "stage/stage_area_colour_update.h"
#include "light/light_dir_set.h"
#include "lobby/lb_server_leave_ck.h"
#include "lobby/lb_server_ready_ck.h"
#include "enemy/lobby_net_busy_ck.h"
#include "hud/hud_screen_width_get.h"
#include "lobby/lb_sub1a_send.h"
#include "enemy/em024_action11_state5_ck.h"
#include "quest/quest_move_sub_state_ck.h"
#include "enemy/em_area_ck.h"
#include "hud/cockpit.h"

/* The unit's tables, defined after the functions that use them (retail addresses them as undefined symbols, never
 * from a section base): the follow, aim, kill-cut and lobby tables after camera_lobby_goal_set, so the switch table
 * of camera_event_script_step follows them as in retail; the quake tables and the file name before
 * stage_dcm_path_get; the rest at the foot of the file. */
extern CamRange camera_range_land[6];
extern CamRange camera_range_dive[2];
extern CamRange camera_range_water[6];
extern CamRange camera_range_close[1];
extern CamShake camera_shake_table[10];
extern CamAimEye camera_aim_eye_table[3];
extern CamCutShot camera_cut_shot_swing;
extern CamCutShot camera_cut_shot7_0;
extern CamCutShot camera_cut_shot7_1;
extern CamCutShot camera_cut_shot4_0;
extern CamCutShot camera_cut_shot4_1;
extern Vec camera_cut_swing_keys[2];
extern Vec camera_cut_offset_init[2];
extern f32 camera_cut7_pos_keys0[236];
extern f32 camera_cut7_target_keys0[236];
extern f32 camera_cut7_pos_keys1[64];
extern f32 camera_cut7_target_keys1[64];
extern f32 camera_cut4_pos_keys0[420];
extern f32 camera_cut4_target_keys0[420];
extern f32 camera_cut4_pos_keys1[268];
extern f32 camera_cut4_target_keys1[268];
extern Vec camera_shoulder_eye;
extern Vec camera_shoulder_look;
extern CamLobbyRange camera_lobby_range_default;
extern CamLobbyRange camera_lobby_range_kind2;
extern CamLobbyRange camera_lobby_range_kind1;
extern f32 camera_lobby_room_distance[9];
extern s16 camera_quake_frames[10];
extern s16 camera_quake_amplitude[12];
extern f32 camera_quake_range[4];
extern u32* camera_event_scripts[67];
extern u8 camera_kill_cut_mode[44];
extern CamDcmEntry camera_dcm_table[51];
extern CamAreaSet* camera_area_sets[24];
extern Vec* camera_lobby_views[6];

/* The entry point whose address owns no registered unit, so no header exists for it. */
extern "C" int sprintf(char* buffer, const char* format, ...);

/* The rest of this unit's own functions, declared before their definitions. */
extern "C" LightWork* camera_work_get(void);

/* The two camera works (`.bss` 0x806BB7E0, 0x9F0 B = 2 x 0x4F8), defined at the foot of the file. */
extern CamWork camera_work[2];

#pragma peephole off
#pragma fp_contract off

/* Resets one camera work and runs its six cameras' initialisers. */
extern "C" void camera_work_setup(CamWork* work, u8 index)
{
    work->index = index;
    work->field_0x49A = 0;
    work->kind = 0;
    ((nw4r::g3d::ScnRoot*)pRoot)->SetCurrentCamera(0);
    camera_pad_state_clear(work);
    camera_follow_reset(work);
    camera_aim_reset(work);
    camera_event_reset(work);
    camera_area_cam_reset(work);
    camera_lobby_reset(work);
    work->player = NULL;
    work->quake[2].active = 0;
    work->quake[1].active = 0;
    work->quake[0].active = 0;
    work->view_yaw = 0;
    work->mode_enemy = NULL;
    work->mode_req = 0;
    work->area_handle = 0;
    work->slot_bits = 0;
}

/* Resets both camera works. */
extern "C" void camera_work_init(void)
{
    u32 index;

    for (index = 0; index < 2; index++) {
        camera_work_setup(&camera_work[(u8)index], index);
    }
    camera_dcm_buffers_clear();
}

/* Runs one camera work's per-frame update and picks the camera that drives the view. */
extern "C" void camera_work_update(CamWork* work)
{
    nw4r::math::VEC3 light;
    u32 move;
    u32 kind;

    move = (u32)get_move_work_adrs(2);
    work->player = (_PLW*)(move + (s8)my_player_no() * 0xB20);
    camera_pad_state_get(work);
    camera_follow_update(work);
    camera_aim_update(work);
    camera_shoulder_update(work);
    camera_event_update(work);
    camera_area_cam_update(work);
    camera_lobby_frame(work);
    work->active_kind = 0xFFU;
    if (work->event.active == 1) {
        work->active_kind = 3U;
    } else if (work->aim.active == 1) {
        work->active_kind = 1U;
    } else if (work->shoulder.active == 1) {
        work->active_kind = 2U;
    } else if (work->lobby.active == 1) {
        work->active_kind = 5U;
    } else if (work->area.active == 1) {
        work->active_kind = 4U;
    }
    kind = work->active_kind;
    kind = kind != 0xFF ? kind : work->kind;
    scene_current_camera_set(kind);
    stage_area_colour_update();
    camera_quake_update((LightWork*)work, kind);
    camera_view_angles_update(work);
    light = *(&((get_camera_pos()) - (get_camera_target_pos())));
    if (screen_split_mode_ck() != 0) {
        setVector3(&light, 0.0f, 0.5f, -1.0f);
    }
    light_dir_set(&light);
    camera_water_cell_update(work);
}

/* Updates the first camera work and, in split screen, the second player's too. */
extern "C" void camera_update(void)
{
    camera_work_update(&camera_work[0]);
    if (screen_split_mode_ck() != 0) {
        my_player_no_set(1);
        camera_work_update(&camera_work[1]);
        my_player_no_set(0);
    }
}

/* Builds the posture record of the scene root's indexed camera. */
extern "C" void camera_scene_posture_init(u8 index, s32 camera)
{
    nw4r::g3d::Camera cam;
    s32 handle;

    handle = ((nw4r::g3d::ScnRoot*)pRoot)->GetCamera(index);
    word_copy_return_dst(&cam, &handle);
    nw4r::g3d::Camera::PostureInfo info;
    info.mType = camera;
}

/* Looks up the map cell under the camera and forgets the cached one when there is none. */
extern "C" void camera_water_cell_update(CamWork* work)
{
    nw4r::math::VEC3 poly;
    f32 height;

    poly = *(&::get_camera_pos());
    if (stage_water_surface_get(&poly, ::get_now_areano(), &work->area_handle, &height, 0xFFFF) == 0) {
        work->area_handle = 0;
    }
}

/* Places the follow camera behind the player and clears every follow state. */
extern "C" void camera_follow_reset(CamWork* work)
{
    CamFollow* cam = &work->follow;
    nw4r::math::VEC3 poly;
    u8 mode;

    setVector3(&cam->pos, 0.0f, 0.0f, 100.0f);
    setVector3(&cam->target, 0.0f, 0.0f, 0.0f);
    cam->fovy = 55.0f;
    cam->roll = 0.0f;
    camera_scene_posture_init(0, 2);
    camera_view_apply(0, &cam->pos, &cam->target, cam->fovy, cam->roll);
    poly = cam->pos - cam->target;
    calcVecAngXY(&poly, &cam->pitch_goal, &cam->yaw_goal);
    cam->pitch = cam->pitch_goal;
    cam->yaw = cam->yaw_goal;
    mode = get_cfg(work->index, 3);
    switch (mode) {
    case 0:
        cam->range = 0;
        break;
    case 1:
        cam->range = 1;
        break;
    default:
        cam->range = 2;
        break;
    case 3:
        cam->range = 3;
        break;
    case 4:
        cam->range = 4;
        break;
    }
    cam->reset = 1;
    cam->range_rec = NULL;
    cam->tilt_goal = 0;
    cam->tilt = 0;
    setVector3(&cam->shake_pos_peak, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_target_peak, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_target, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->push_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->push_target, 0.0f, 0.0f, 0.0f);
    cam->pitch_hold = 0;
    cam->yaw_hold = 0;
    cam->shake_count = 0;
    cam->turn_latch = 0;
    cam->push_count = 0;
    cam->push_mode = 0;
    cam->jump_latch = 0;
    cam->swim_timer = 0;
    cam->pitch_manual = 0;
    cam->pitch_manual_timer = 0;
    cam->yaw_snap = 0;
    cam->yaw_snap_goal = 0;
    cam->pitch_snap = 0;
    cam->pitch_snap_goal = 0;
    cam->pushed = 0;
    cam->moved = 0;
    cam->push_hold = 0;
    cam->slot_state[1] = 0;
    cam->slot_state[0] = 0;
    cam->slot_timer[1] = 0;
    cam->slot_timer[0] = 0;
    cam->slot_armed[1] = 0;
    cam->slot_armed[0] = 0;
    cam->shake_latched = 0;
    cam->shake_kind = 0;
    cam->shake_angle = 0;
    cam->lock_follow = 0;
    cam->lock_turn = 0;
    cam->tilt_state = 0;
    cam->occluded = 0;
    cam->dive_step = 0;
    cam->cut_frame = 0;
    cam->cut_state = 0;
    cam->cut_yaw = 0;
    cam->cut_pitch = 0;
    cam->cut_step = 0;
    cam->cut_next = 0;
}

/* Runs the follow camera for one frame: the lock-on and input turns, the distance record, the swim and
 * shake offsets, the collision pass and the blend from the previous view. */
extern "C" void camera_follow_update(CamWork* work)
{
    _PLW* player;
    f32 target_lag;
    f32 pos_lag;
    u8 shift;

    player = work->player;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 player_pos;
    nw4r::math::VEC3 unused;
    nw4r::math::VEC3 dir;
    nw4r::math::VEC3 view_pos;
    nw4r::math::VEC3 view_target;
    if (player->slot_active != 0 && GameMode_ck() != 2) {
        camera_follow_lock_update(&work->follow, player);
        work->invert = 0;
        switch (get_cfg(player->chunk_ofs, 8)) {
        case 1:
            work->invert |= 2;
            break;
        case 2:
            work->invert |= 1;
            break;
        case 3:
            work->invert |= 2;
            work->invert |= 1;
            break;
        }
        if (work->active_kind != 0xFF && work->active_kind != 2 && work->active_kind != 3) {
            u32 yaw;

            view_pos = *(&get_camera_pos());
            view_target = *(&get_camera_target_pos());
            yaw = calcVecAng2(&view_target, &view_pos);
            work->follow.yaw = yaw;
            work->follow.yaw_goal = yaw;
        }
        if (work->follow.reset != 0)
            camera_follow_snap(&work->follow, player);
        player_pos = player->vec_0x03C;
        if (camera_follow_dive_ck(&work->follow) == 1) {
            work->follow.range_rec = camera_range_dive;
        } else {
            camera_follow_pitch_input(work, &work->follow, player);
            if (pl_camera_close_ck(player) == 1) {
                work->follow.range_rec = camera_range_close;
            } else if (player->kind_0x09 == 3) {
                work->follow.range_rec = &camera_range_water[work->follow.range];
            } else if (player->kind_0x09 == 1 && work->follow.range == 2) {
                work->follow.range_rec = &camera_range_land[5];
            } else {
                work->follow.range_rec = &camera_range_land[work->follow.range];
            }
        }
        camera_follow_yaw_input(work, &work->follow, player);
        if (work->active_kind == 2 && work->follow.lock_follow == 0) {
            s32 frames;
            CamRange* table;
            u8 pick;
            f32 best;
            f32 d;
            s32 i;

            frames = 20;
            work->follow.step = 1;
            work->follow.timer = frames - 1;
            work->follow.rate = 1.0f / (f32)frames;
            nw4r::math::VEC3 diff;
            diff = *(&(work->shoulder.pos - player_pos));
            table = camera_range_land;
            best = 100000000.0f;
            pick = 0;
            for (i = 1; i < 5; i++) {
                d = table[i].offset.y - diff.y;
                d = d * d;
                if (best > d) {
                    pick = i;
                    best = d;
                }
            }
            if (player->kind_0x09 == 3) {
                u32 pitch = calcVecAngX(&diff);

                work->follow.pitch = pitch;
                work->follow.pitch_goal = pitch;
            } else if (get_cfg(player->chunk_ofs, 11) != 0) {
                work->follow.range = pick;
                work->follow.range_rec = &camera_range_land[pick];
            }
        }
        shift = 2;
        work->follow.tilt_state = 0;
        if (get_cfg(player->chunk_ofs, 10) == 1 && work->follow.pitch_snap == 1) {
            shift = 3;
        } else if (camera_player_surface_ck(player) != 0) {
            if (work->follow.pitch_manual == 0 && work->follow.pitch_manual_timer == 0) {
                s32 speed;

                work->follow.tilt_state = 1;
                speed = work->follow.occluded != 0 ? 144 : 48;
                if ((s16)work->follow.pitch_goal < -0x1000) {
                    work->follow.pitch_goal += speed;
                    if ((s16)work->follow.pitch_goal > -0x1000) {
                        work->follow.pitch_goal = 0xF000;
                        work->follow.tilt_state = 2;
                    }
                } else {
                    work->follow.pitch_goal -= speed;
                    if ((s16)work->follow.pitch_goal < -0x1000) {
                        work->follow.pitch_goal = 0xF000;
                        work->follow.tilt_state = 2;
                    }
                }
                shift = 2;
            }
            work->follow.tilt_goal = 0;
        } else {
            if (work->follow.pitch_manual == 0 && work->follow.pitch_manual_timer == 0) {
                s32 speed;

                speed = work->follow.occluded != 0 ? 30 : 10;
                if ((s16)work->follow.pitch_goal > 0 && (s16)work->follow.pitch_goal < 0xA00) {
                    work->follow.pitch_goal -= speed;
                    if ((s16)work->follow.pitch_goal <= 0)
                        work->follow.pitch_goal = 0;
                } else if ((s16)work->follow.pitch_goal < 0 && (s16)work->follow.pitch_goal > -0xA00) {
                    work->follow.pitch_goal += speed;
                    if ((s16)work->follow.pitch_goal >= 0)
                        work->follow.pitch_goal = 0;
                }
                shift = 2;
            }
            if (Pl_act_ck(player, 0, 27) == 0 && Pl_act_ck(player, 1, 18) == 0 && player->field_0x00A != 4)
                work->follow.tilt_goal = 0;
        }
        work->follow.pitch += (u16)camera_angle_approach(work->follow.pitch_goal, work->follow.pitch, shift);
        work->follow.yaw += camera_angle_approach(work->follow.yaw_goal, work->follow.yaw, 2);
        work->follow.tilt += camera_angle_approach(work->follow.tilt_goal, work->follow.tilt, 5);
        if (work->follow.yaw_snap != 0 && (u16)(work->follow.yaw_snap_goal - work->follow.yaw) - 0x100 > 0xFE00U) {
            work->follow.yaw_snap = 0;
            work->follow.yaw_snap_goal = 0;
        }
        if (work->follow.pitch_snap != 0 && (u16)(work->follow.pitch_snap_goal - work->follow.pitch) - 0x100 > 0xFE00U) {
            work->follow.pitch_snap = 0;
            work->follow.pitch_snap_goal = 0;
        }
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
        work->follow.goal_target.x = player_pos.x;
        work->follow.goal_target.z = player_pos.z;
        if (Pl_act_ck(player, 0, 6) != 0 || Pl_act_ck(player, 0, 7) != 0) {
            offset.y = work->follow.range_rec->offset.y - 100.0f;
            offset.z = work->follow.range_rec->offset.z;
            setVector3(&dir, 0.0f, 0.0f, 60.0f);
            rotVecY(&dir, player->field_0x058);
            dir = *(&(player_pos - dir));
            work->follow.goal_target.x = dir.x;
            work->follow.goal_target.y = 40.0f + player_pos.y;
            work->follow.goal_target.z = dir.z;
            target_lag = 10.0f;
        } else {
            offset.y = work->follow.range_rec->offset.y;
            if (player->kind_0x09 == 3) {
                if (Pl_act_ck(player, 1, 21) == 1)
                    offset.y = 170.0f;
                else
                    offset.y = 0.0f;
            }
            offset.z = work->follow.range_rec->offset.z;
            if (Pl_act_ck(player, 1, 21) == 1)
                work->follow.goal_target.y = 170.0f + player_pos.y;
            else if (pl_act_no_eft_ck(player, 2) == 1)
                work->follow.goal_target.y = 70.0f + player_pos.y;
            else
                work->follow.goal_target.y = player_pos.y + work->follow.range_rec->target_offset.y;
            target_lag = 6.0f;
        }
        pos_lag = 8.0f;
        if (camera_player_climb_ck(player, 0) == 1) {
            work->follow.yaw_goal = (u16)(player->field_0x058 + 0x8000);
            work->follow.range = 2;
        }
        if (camera_player_climb_ck(player, 1) == 1) {
            pl_get_joint_wpos(player, 1, &player_pos);
            setVector3(&dir, 0.0f, 150.0f, 60.0f);
            rotVecY(&dir, player->field_0x058);
            work->follow.goal_target = *(&(player_pos + dir));
        }
        if (player->kind_0x09 == 3) {
            if (work->follow.swim_timer == 0) {
                work->follow.swim_timer = 1;
                work->follow.pitch = 0xF000;
                if (Pl_act_ck(player, 0, 151) == 1)
                    work->follow.pitch_goal = 0;
                else
                    work->follow.pitch_goal = work->follow.pitch;
            }
            if (Pl_act_ck(player, 1, 20) != 0) {
                if (Pl_frame_check(player, 0, 38.0f, 0.0f) != 0 && (s8)work->follow.pitch_hold == 0)
                    work->follow.pitch_goal = 0;
                work->follow.swim_timer = 5;
            } else if (Pl_act_ck(player, 1, 21) != 0) {
                work->follow.pitch_goal = 0;
                work->follow.swim_timer = 10;
            }
            if (work->follow.swim_timer > 1) {
                work->follow.swim_timer--;
                pos_lag = 3.0f;
                target_lag = 5.0f;
            } else {
                pos_lag = 1.0f;
                target_lag = pos_lag;
            }
            rotVecX(&offset, work->follow.pitch + work->follow.tilt);
        } else if (work->follow.swim_timer > 0) {
            work->follow.swim_timer--;
            pos_lag = 10.0f;
            target_lag = pos_lag;
        }
        rotVecY(&offset, work->follow.yaw);
        work->follow.goal_pos = *(&(offset + player_pos));
        work->follow.push_mode = 0;
        camera_follow_shake_update(&work->follow, player);
        work->follow.target.x = work->follow.goal_target.x;
        if (work->follow.hit_kind == 2)
            work->follow.target.y = work->follow.goal_target.y;
        else
            work->follow.target.y += (1.0f / target_lag) * (work->follow.goal_target.y - work->follow.target.y);
        work->follow.target.z = work->follow.goal_target.z;
        work->follow.pos.x = work->follow.goal_pos.x;
        if (work->follow.hit_kind == 2)
            work->follow.pos.y = work->follow.goal_pos.y;
        else
            work->follow.pos.y += (1.0f / pos_lag) * (work->follow.goal_pos.y - work->follow.pos.y);
        work->follow.pos.z = work->follow.goal_pos.z;
        if (work->follow.push_mode != 0)
            camera_follow_push_apply(&work->follow);
        work->follow.pos += work->follow.shake_pos;
        work->follow.target += work->follow.shake_target;
        camera_follow_kill_cut(&work->follow, player);
        camera_follow_collide(work, &work->follow, player);
        if (camera_player_climb_ck(player, 3) == 1) {
            work->follow.pos = work->follow.prev_pos;
            work->follow.target = work->follow.prev_target;
        }
        switch (work->follow.step) {
        case 1:
            work->follow.prev_pos = *(&get_camera_pos());
            work->follow.prev_target = *(&get_camera_target_pos());
            work->follow.step++;
        case 2: {
            f32 t;

            t = camera_blend_ease(work->follow.timer, work->follow.rate, 2.0f);
            if (--work->follow.timer <= 0)
                work->follow.timer = 0;
            vec3_lerp(&work->follow.pos, &work->follow.prev_pos, &work->follow.pos, t);
            vec3_lerp(&work->follow.target, &work->follow.prev_target, &work->follow.target, t);
            break;
        }
        }
        work->follow.prev_pos = work->follow.pos;
        work->follow.prev_target = work->follow.target;
        camera_view_apply(0, &work->follow.pos, &work->follow.target, work->follow.fovy, work->follow.roll);
    }
}

/* Turns the follow camera from the player's input and the lock-on: the manual yaw turn, the snap behind the
 * player and the lock-on drift towards the player's facing. */
#pragma optimization_level 4
extern "C" void camera_follow_yaw_input(CamWork* work, CamFollow* cam, _PLW* player)
{
    u32 speed;
    u32 yaw;
    u8 follow;
    u8 turned;

    follow = 0;
    turned = 0;
    if (system_w.field_0x2a != 0)
        return;
    speed = 1035;
    if (cam->hit_kind != 0)
        speed = 843;
    else if (cam->moved == 1)
        speed = 747;
    yaw = cam->yaw_goal;
    if ((u32)pl_id_bit_ck(player, 9) == 1 && ((u32)pl_id_bit_ck(player, 6) == 1 || (u32)pl_id_bit_ck(player, 8) == 1) &&
        camera_input_ok_ck(player) == 1) {
        u32 max;
        u16 step;

        max = player->kind_0x09 == 3 ? 10 : 5;
        if ((s8)cam->yaw_hold < (s32)max)
            cam->yaw_hold++;
        step = (u32)((f32)speed * ((f32)(s8)cam->yaw_hold / (f32)max));
        if ((work->invert & 1) != 0)
            step = -step;
        if ((u32)pl_id_bit_ck(player, 6) == 1)
            yaw += step;
        else if ((u32)pl_id_bit_ck(player, 8) == 1)
            yaw -= step;
        cam->yaw_goal = yaw;
        cam->wall_side = 0;
    } else {
        if (player->kind_0x09 == 3)
            cam->yaw_hold = 0;
        else if ((s8)cam->yaw_hold > 0)
            cam->yaw_hold--;
        if (camera_follow_dive_ck(cam) == 0 && (s8)cam->lock_state >= 0 && get_cfg(player->chunk_ofs, 11) != 1) {
            u16 diff;
            s32 state;

            follow = 1;
            if (cam->lock_follow == 0 && (s8)cam->lock_state == 1) {
                u16 behind = player->field_0x058 + 0x8000;

                cam->yaw_goal = behind;
                cam->yaw_hold = 10;
                cam->yaw_snap = 1;
                cam->yaw_snap_goal = behind;
            }
            diff = (u16)(((u16)player->field_0x058 ^ 0x8000) - cam->yaw_goal);
            state = (s8)cam->lock_state;
            switch (state) {
            case 0:
            case 2:
            case 3:
                cam->yaw_goal += camera_lock_drift(diff, 4096.0f, 26624.0f, 0.00021701389f);
                if ((u8)(cam->lock_state - 2) <= 1)
                    follow = 0;
                break;
            case 1:
                cam->yaw_goal += camera_lock_drift(diff, 0.0f, 26624.0f, 0.00021701389f);
                break;
            }
        } else if (pl_camera_reset_ck(player, 0) == 1) {
            if (cam->lock_turn == 0) {
                u16 behind = player->field_0x058 + 0x8000;

                cam->yaw_goal = behind;
                cam->yaw_hold = 10;
                cam->yaw_snap = 1;
                cam->yaw_snap_goal = behind;
            }
            cam->yaw_goal += camera_lock_drift((u16)(((u16)player->field_0x058 ^ 0x8000) - cam->yaw_goal), 0.0f, 26624.0f,
                                         0.00021701389f);
        } else if ((u32)pl_id_bit_ck(player, 0) == 1 && camera_input_ok_ck(player) == 1) {
            u16 behind = player->field_0x058 + 0x8000;

            cam->yaw_goal = behind;
            cam->yaw_hold = 10;
            cam->yaw_snap = 1;
            cam->yaw_snap_goal = behind;
            turned = 1;
        }
    }
    cam->lock_follow = follow;
    cam->lock_turn = turned;
}
#pragma optimization_level reset

/* The lock-on drift for an angle between `low` and `high` (or their mirror past half a turn): zero at the
 * edges, `scale` times the squared distances from both edges in between. */
extern "C" s32 camera_lock_drift(u32 angle, f32 low, f32 high, f32 scale)
{
    f32 a;
    f32 b;

    if ((f32)angle <= low)
        return 0;
    if (!((f32)angle < high)) {
        if ((f32)angle <= 65536.0f - high)
            return 0;
        if ((f32)angle < 65536.0f - low) {
            angle = 0x10000 - angle;
            scale = -scale;
        } else {
            return 0;
        }
    }
    a = (f32)(s32)angle - low;
    b = high - (f32)(s32)angle;
    a = 1.0f / 65536.0f * (a * a);
    b = 1.0f / 65536.0f * (b * b);
    return (s16)(scale * (a * b));
}

/* Tilts the follow camera from the player's input: the manual pitch while swimming, or the distance step on
 * land. */
extern "C" void camera_follow_pitch_input(CamWork* work, CamFollow* cam, _PLW* player)
{
    if (system_w.field_0x2a == 0 && (u32)pl_id_bit_ck(player, 9) != 0 && camera_input_ok_ck(player) != 0) {
        if (player->kind_0x09 == 3) {
            u32 speed;
            u32 pitch;

            speed = 560;
            if (cam->hit_kind == 0 && cam->moved == 1)
                speed = 368;
            pitch = cam->pitch_goal;
            cam->pitch_manual = 0;
            if ((u32)pl_id_bit_ck(player, 2) == 1 || (u32)pl_id_bit_ck(player, 4) == 1) {
                s32 step;
                s32 up;
                s32 down;

                if ((s8)cam->pitch_hold < 20)
                    cam->pitch_hold++;
                step = (s32)((f32)speed * ((f32)(s8)cam->pitch_hold / 20.0f));
                if ((work->invert & 2) != 0) {
                    up = 4;
                    down = 2;
                } else {
                    up = 2;
                    down = 4;
                }
                if ((u32)pl_id_bit_ck(player, up) == 1) {
                    pitch += (u16)step;
                    if ((s16)pitch > 0x3E94)
                        pitch = 0x3E94;
                } else if ((u32)pl_id_bit_ck(player, down) == 1) {
                    pitch -= (u16)step;
                    if ((s16)pitch < -0x3E94)
                        pitch = -0x3E94;
                }
                cam->pitch_goal = pitch;
                cam->pitch_manual = 1;
                cam->pitch_manual_timer = 30;
            } else {
                if ((u32)pl_id_bit_ck(player, 0) == 1 && pl_act_param_tier_ck(player, 0) == 0 &&
                    (camera_player_surface_ck(player) != 1 || camera_underwater_ck() != 0)) {
                    u16 level = -player->param_0x54;

                    cam->pitch_goal = level;
                    cam->pitch_hold = 10;
                    cam->pitch_snap = 1;
                    cam->pitch_snap_goal = level;
                }
                cam->pitch_hold = 0;
                if (cam->pitch_manual_timer != 0)
                    cam->pitch_manual_timer--;
            }
            cam->range = 2;
            return;
        }
        if ((work->invert & 2) != 0) {
            if ((u32)pl_id_bit_ck(player, 3) == 1) {
                if (++cam->range > 4)
                    cam->range = 4;
            } else if ((u32)pl_id_bit_ck(player, 1) == 1) {
                if (cam->range != 0)
                    cam->range--;
            }
        } else if ((u32)pl_id_bit_ck(player, 1) == 1) {
            if (++cam->range > 4)
                cam->range = 4;
        } else if ((u32)pl_id_bit_ck(player, 3) == 1) {
            if (cam->range != 0)
                cam->range--;
        }
        cam->pitch_hold = 0;
        cam->pitch_snap = 0;
    }
}

/* Clears the five controller words the camera carries over from the previous frame. */
extern "C" void camera_pad_state_clear(CamWork* work)
{
    work->pad_state[0] = 0;
    work->pad_state[1] = 0;
    work->pad_state[2] = 0;
    work->pad_state[3] = 0;
    work->pad_state[4] = 0;
}

/* Copies one 16-bit record. */
extern "C" void camera_pad_word_copy(u16* dst, const u16* src)
{
    *dst = *src;
}

/* Copies the player's five camera control words out of the pad record. */
extern "C" void camera_pad_state_get(CamWork* work)
{
    CamPadControls* controls = (CamPadControls*)&Psw[work->index].control_0x0D6;

    camera_pad_word_copy(&work->pad_state[0], &controls->stick_x);
    camera_pad_word_copy(&work->pad_state[1], &controls->stick_y);
    work->pad_state[2] = controls->buttons;
    work->pad_state[3] = controls->trigger_hold;
    work->pad_state[4] = controls->trigger_press;
}

/* Whether the line from `pos` to the point at the follow camera's distance on the `yaw` bearing hits a wall;
 * `dist` gets the distance to the hit, or zero. */
extern "C" u32 camera_follow_wall_dist(CamFollow* cam, nw4r::math::VEC3* pos, u16 yaw, f32* dist)
{
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 probe;
    nw4r::math::VEC3 hit;
    u8 area;

    area = get_now_areano();
    vec_to_mh_vec3(&offset, &cam->range_rec->offset);
    rotVecY(&offset, yaw);
    probe = *(&(*pos + offset));
    if (coll_line_check(&probe, &cam->target, 28.0f, &hit, 1, 0xFFFF, area, 1) > 0) {
        *dist = vec3_distance(&probe, &hit);
        return 1;
    }
    *dist = 0.0f;
    return 0;
}

/* Whether the line from `pos` to the point at the follow camera's distance on the `yaw` bearing hits a wall. */
extern "C" u8 camera_follow_wall_ck(CamFollow* cam, nw4r::math::VEC3* pos, u16 yaw)
{
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 probe;
    u8 area;

    area = get_now_areano();
    vec_to_mh_vec3(&offset, &cam->range_rec->offset);
    rotVecY(&offset, yaw);
    probe = *(&(*pos + offset));
    return coll_line_check(&probe, &cam->target, 28.0f, NULL, 1, 0xFFFF, area, 1) > 0;
}

static inline void camera_follow_difference(nw4r::math::VEC3& out, const nw4r::math::VEC3& a, const nw4r::math::VEC3& b)
{
    out = a - b;
}

static inline void camera_follow_sum(nw4r::math::VEC3& out, const nw4r::math::VEC3& a, const nw4r::math::VEC3& b)
{
    out = a + b;
}

static inline void camera_follow_retract(nw4r::math::VEC3& target, const nw4r::math::VEC3& direction, f32 distance)
{
    nw4r::math::VEC3 delta = direction * distance;
    target = target - delta;
}

/* Turns the follow camera off the wall it is pressed against, in 0x80 steps towards its wall side. */
static inline void camera_follow_wall_turn(CamFollow* cam, _PLW* player, u32 yaw, nw4r::math::VEC3* rel, u32& step)
{
    u32 turn;
    s32 blocked;

    blocked = 1;
    turn = 0;
    while (blocked != 0) {
        step += 0x80;
        if (step >= 0x10000)
            return;
        turn = cam->wall_side == 1 ? (u16)step : (u16)-step;
        blocked = camera_follow_wall_ck(cam, &player->vec_0x03C, yaw + turn);
    }
    camera_follow_difference(*rel, cam->pos, cam->target);
    rotVecY(rel, (u16)turn);
    camera_follow_sum(cam->pos, cam->target, *rel);
    cam->yaw_goal = (u16)(cam->yaw_goal + (u16)turn);
}

static inline void camera_follow_push_out(CamFollow* cam, _PLW* player, nw4r::math::VEC3* before,
                                          nw4r::math::VEC3* rel, u32& clamped)
{
    u32 pushed;

    *before = cam->pos;
    coll_push_out(&cam->pos, 20.0f, 1, 1);
    pushed = 0;
    if (cam->yaw_snap == 1 || (s8)cam->yaw_hold > 0 || (s8)cam->pitch_hold > 0)
        pushed = 1;
    if (pushed == 0 && cam->pushed == 1 && cam->moved == 1)
        cam->push_hold = 1;
    if (vec3_dist_sq(before, &cam->pos) > 0.0f) {
        cam->moved = 1;
        if (pushed == 0 && cam->push_hold == 0) {
            camera_follow_difference(*rel, cam->pos, cam->target);
            if (player->kind_0x09 == 3) {
                u32 pitch;

                rel->y += cam->range_rec->target_offset.y;
                pitch = (u16)calcVecAngX(rel);
                cam->pitch_goal = pitch;
                if ((s16)pitch > 0x3E94) {
                    cam->pitch_goal = 0x3E94;
                    clamped = 1;
                } else if ((s16)pitch < -0x3E94) {
                    cam->pitch_goal = -0x3E94;
                    clamped = 1;
                }
                if (clamped != 0)
                    rotVecX(rel, (u16)(cam->pitch_goal - pitch));
            }
            rel->y = 0.0f;
            cam->yaw_goal = (u16)calcVecAng3(rel);
        }
    } else {
        cam->moved = 0;
        cam->push_hold = 0;
    }
    cam->pushed = pushed;
}

/* Moves the follow camera out of the walls: turns it off a wall the player hugs, or pushes it out of the collision and
 * the line to its target, then clamps it over the ground; returns the kind of the target-line hit (0 none). */
static inline u8 camera_follow_collide_move(CamFollow* cam, _PLW* player, nw4r::math::VEC3* old_pos,
                                            nw4r::math::VEC3* old_target, nw4r::math::VEC3* hit, nw4r::math::VEC3* rel,
                                            nw4r::math::VEC3* before)
{
    f32 dist_b;
    f32 dist_a;
    u8 area;
    u32 clamped;
    u32 step;
    u32 yaw;
    u8 kind;

    kind = 0;
    step = 0;
    yaw = 0;
    clamped = 0;
    *old_pos = cam->pos;
    *old_target = cam->target;
    area = get_now_areano();
    do {
        if ((pl_status_bit_ck((_ENEMY_WORK*)player, 0x1C0) != 0 || cam->wall_side != 0) && player->kind_0x09 != 3) {
            if (coll_line_check(old_pos, old_target, 28.0f, hit, 1, 0xFFFF, area, 1) > 0 && cam->hit_kind == 0) {
                yaw = cam->yaw & 0xFFFF;
                if (cam->wall_side == 0) {
                    if (camera_follow_wall_dist(cam, &player->vec_0x03C, yaw + 0x80, &dist_a) == 0)
                        cam->wall_side = 1;
                    else if (camera_follow_wall_dist(cam, &player->vec_0x03C, yaw - 0x80, &dist_b) == 0)
                        cam->wall_side = 2;
                    else if (dist_a > dist_b)
                        cam->wall_side = 1;
                    else
                        cam->wall_side = 2;
                }
                camera_follow_wall_turn(cam, player, yaw, rel, step);
                break;
            } else {
                cam->wall_side = 0;
            }
        }
        camera_follow_push_out(cam, player, before, rel, clamped);
        if (player->kind_0x09 == 3) {
            if (coll_line_check(&cam->target, &cam->pos, 25.0f, hit, 3, -5, area, 1) > 0) {
                cam->pos.x = hit->x;
                cam->pos.y = hit->y;
                cam->pos.z = hit->z;
                kind = 2;
            }
            return kind;
        } else {
            if (coll_line_check(&cam->target, &cam->pos, 25.0f, hit, 1, 0xFFFF, area, 1) > 0) {
                cam->pos.x = cam->goal_pos.x = hit->x;
                cam->pos.z = cam->goal_pos.z = hit->z;
                kind = 1;
            }
        }
    } while (0);
    {
        f32 ground_y;
        f32 floor;

        ground_y = GetGroundHit(&cam->pos, -5, area);
        floor = ground_y + cam->range_rec->clearance;
        if (floor > cam->pos.y && 1000.0f > ground_y - cam->pos.y) {
            cam->pos.y = floor;
            cam->goal_pos.y = floor;
        }
    }
    return kind;
}

static inline void camera_follow_adjust_distance(CamWork* work, CamFollow* cam, nw4r::math::VEC3& old_pos,
                                                 nw4r::math::VEC3& rel, f32 old_dist, f32 new_dist)
{
    if (old_dist <= 0.00001f) {
        cam->target.x += 0.1f;
        cam->target.z += 0.1f;
    } else if (new_dist <= 0.00001f) {
        cam->target.x += 0.1f;
        cam->target.z += 0.1f;
    } else if (old_dist > new_dist) {
        old_dist -= new_dist;
        camera_follow_difference(rel, old_pos, cam->target);
        if (work->player->kind_0x09 != 3)
            rel.y = 0.0f;
        vec3_normalize_into(&rel, &rel);
        camera_follow_retract(cam->target, rel, old_dist);
    }
}

static inline void camera_follow_adjust_target(CamWork* work, CamFollow* cam, nw4r::math::VEC3& old_pos,
                                               nw4r::math::VEC3& old_target, nw4r::math::VEC3& rel)
{
    f32 old_dist = vec3_distance(&old_pos, &old_target);
    f32 new_dist = vec3_distance(&cam->pos, &old_target);

    camera_follow_adjust_distance(work, cam, old_pos, rel, old_dist, new_dist);
}

/* Keeps the follow camera out of the walls and the ground: turns it off a wall the player hugs, pushes it out of
 * the collision, clamps it over the ground and pulls the target back when the camera got closer. */
extern "C" void camera_follow_collide(CamWork* work, CamFollow* cam, _PLW* player)
{
    nw4r::math::VEC3 old_pos;
    nw4r::math::VEC3 old_target;
    nw4r::math::VEC3 hit;
    nw4r::math::VEC3 rel;
    nw4r::math::VEC3 before;
    u8 kind;

    kind = camera_follow_collide_move(cam, player, &old_pos, &old_target, &hit, &rel, &before);
    camera_follow_adjust_target(work, cam, old_pos, old_target, rel);
    cam->occluded = 0;
    if (camera_water_clamp(cam, &cam->target) != 0)
        cam->occluded = 1;
    cam->hit_kind = kind;
}

/* Tracks the player's dive: 1 when the camera should hold its height while the player sinks, 0 otherwise. */
extern "C" u32 camera_follow_dive_ck(CamFollow* cam)
{
    _PLW* player;
    u32 depth;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    depth = 0;
    if (player->kind_0x09 == 2 && pl_act_no_eft_ck(player, 0) == 0) {
        depth = 1;
        if (player->motion_pos_0x40 < player->vec_0x048.y - 10.0f) {
            depth = 2;
            f32 ground = player->ground_y_0x060;

            if (player->motion_pos_0x40 > 300.0f + ground)
                depth = 3;
        }
    } else if (player->kind_0x09 == 3) {
        cam->dive_step = 0;
        return 0;
    }
    switch (cam->dive_step) {
    case 0:
        if (depth < 3) {
            cam->dive_timer = 4;
            break;
        }
        if (--cam->dive_timer > 0)
            break;
        cam->dive_step++;
    case 1:
        if ((depth & 1) != 0) {
            cam->dive_timer = 15;
            return 1;
        }
        if (--cam->dive_timer > 0)
            return 1;
        cam->dive_step = 0;
        break;
    }
    return 0;
}

/* Whether the player swims near the surface with its swim flag up. */
extern "C" u32 camera_player_surface_ck(_PLW* player)
{
    if (player->kind_0x09 == 3 && player->motion_pos_0x40 > -50.0f && player->field_0x074 != 0)
        return 1;
    return 0;
}

/* Whether the player is in the given special action: 0..2 the three phases of the climb-up, 3 the ledge grab. */
extern "C" u32 camera_player_climb_ck(_PLW* player, u8 kind)
{
    switch (kind) {
    case 0:
        if (Pl_act_ck(player, 6, 62) == 1 && Pl_frame_check(player, 0, 2.0f, 0.0f) == 1)
            return 1;
        break;
    case 1:
        if (Pl_act_ck(player, 6, 62) == 1 && Pl_frame_check(player, 2, 116.0f, 0.0f) == 1)
            return 1;
        break;
    case 2:
        if (Pl_act_ck(player, 6, 62) == 1 && Pl_frame_check(player, 0, 116.0f, 0.0f) == 1)
            return 1;
        break;
    case 3:
        if (Pl_act_ck(player, 6, 54) == 1)
            return 1;
        break;
    }
    return 0;
}

/* Whether the player's current action shakes the follow camera (`kind` 0: the swing shakes, 1: the turn
 * shakes); picks the shake table row on the way. */
extern "C" u32 camera_follow_shake_ck(CamFollow* cam, _PLW* player, u8 kind)
{
    u16 turn;

    if (cam->swim_timer > 1)
        return 0;
    switch (kind) {
    case 0:
        if (cam->hit_kind != 0)
            return 0;
        if (Pl_act_ck(player, 0, 27) != 0) {
            if (player->field_0x018 == 1) {
                if (player->field_0x002 == 3)
                    return 0;
                cam->shake_kind = 2;
            } else {
                cam->shake_kind = 0;
            }
            return 1;
        }
        if (Pl_act_ck(player, 0, 23) != 0 || Pl_act_ck(player, 0, 81) != 0) {
            if (player->field_0x018 == 1)
                cam->shake_kind = 1;
            else
                cam->shake_kind = 0;
            if (Pl_act_ck(player, 0, 81) != 0) {
                cam->shake_count = 0;
                cam->shake_latched = 1;
            }
            if ((s8)cam->shake_count > 0)
                return 1;
            if ((s16)cam->pitch_goal > -0xC00)
                return 1;
            break;
        }
        if (Pl_act_ck(player, 0, 24) != 0 || Pl_act_ck(player, 0, 82) != 0) {
            if (player->field_0x018 == 1)
                cam->shake_kind = 1;
            else
                cam->shake_kind = 0;
            if (Pl_act_ck(player, 0, 82) != 0) {
                cam->shake_count = 0;
                cam->shake_latched = 1;
            }
            if ((s8)cam->shake_count > 0)
                return 1;
            if ((s16)cam->pitch_goal < 0xC00)
                return 1;
            break;
        }
        if (Pl_act_ck(player, 0, 100) != 0) {
            cam->shake_kind = 3;
            cam->push_mode = 2;
            if ((s8)cam->push_count > 0)
                return 1;
            if ((s16)cam->pitch_goal > -0x2000)
                return 1;
            break;
        }
        if (Pl_act_ck(player, 0, 101) != 0) {
            cam->shake_kind = 3;
            cam->push_mode = 2;
            if ((s8)cam->push_count > 0)
                return 1;
            if ((s16)cam->pitch_goal < 0x2000)
                return 1;
        }
        break;
    case 1:
        turn = cam->yaw - player->field_0x058;
        if (Pl_act_ck(player, 0, 27) != 0) {
            if (cam->hit_kind != 0)
                return 0;
            if (player->field_0x018 == 1) {
                if (player->field_0x002 == 3)
                    return 0;
                cam->shake_kind = 5;
            } else {
                cam->shake_kind = 4;
            }
            cam->shake_angle = turn;
            if (cam->turn_latch == 0) {
                if ((u16)(turn + 0xCFFF) <= 0x9FFE)
                    return 1;
                cam->turn_latch = 1;
            }
            break;
        }
        if (Pl_act_ck(player, 0, 25) != 0 || Pl_act_ck(player, 0, 15) != 0 || Pl_act_ck(player, 0, 140) != 0) {
            if (player->kind_0x09 == 3) {
                cam->push_mode = 1;
                cam->shake_kind = 6;
            } else {
                cam->push_mode = 3;
                cam->shake_kind = 7;
            }
            cam->shake_angle = turn + 0x8000;
            if (cam->turn_latch == 0) {
                if ((s8)cam->push_count > 0)
                    return 1;
                if ((u16)(turn + 0x4FFF) > 0x1FFE)
                    return 1;
                cam->turn_latch = 1;
            }
            break;
        }
        if (Pl_act_ck(player, 0, 26) != 0 || Pl_act_ck(player, 0, 16) != 0 || Pl_act_ck(player, 0, 141) != 0) {
            if (player->kind_0x09 == 3) {
                cam->push_mode = 1;
                cam->shake_kind = 6;
            } else {
                cam->push_mode = 3;
                cam->shake_kind = 7;
            }
            cam->shake_angle = turn - 0x8000;
            if (cam->turn_latch == 0) {
                if ((s8)cam->push_count > 0)
                    return 1;
                if ((s16)turn <= 0x3000 || turn >= 0x5000)
                    return 1;
                cam->turn_latch = 1;
            }
            break;
        }
        cam->turn_latch = 0;
        break;
    }
    return 0;
}

/* Whether the player's current weapon action shakes the follow camera (`kind` 0: the gunlance blast, 1: the
 * charge-blade burst). */
extern "C" u32 camera_follow_weapon_shake_ck(CamFollow* cam, _PLW* player, u8 kind)
{
    u16 turn;

    switch (kind) {
    case 0:
        switch (player->field_0x002) {
        case 1:
            if (Pl_act_ck(player, 4, 33) != 0) {
                cam->shake_kind = 8;
                if ((s8)cam->shake_count > 0)
                    return 1;
            } else if (Pl_act_ck(player, 4, 19) != 0) {
                cam->shake_kind = 8;
                if ((s8)cam->shake_count > 0)
                    return 1;
            }
            break;
        }
        break;
    case 1:
        turn = cam->yaw - player->field_0x058;
        switch (player->field_0x002) {
        case 7:
            if ((Pl_act_ck(player, 4, 47) != 0 && Pl_frame_check(player, 1, 20.0f, 0.0f) != 0) ||
                (Pl_act_ck(player, 4, 58) != 0 && Pl_frame_check(player, 1, 20.0f, 0.0f) != 0)) {
                cam->shake_kind = 9;
                if (cam->jump_latch == 0) {
                    if ((s8)cam->shake_count > 0)
                        return 1;
                    if ((u16)(turn + 0xAFFF) <= 0x5FFE)
                        return 1;
                    cam->jump_latch = 1;
                }
            } else {
                cam->jump_latch = 0;
            }
            break;
        }
        break;
    }
    return 0;
}

/* Whether the indexed follow slot is still free. */
extern "C" bool camera_shake_slot_free_ck(CamFollow* cam, u8 index)
{
    return cam->slot_state[index] == 0;
}

/* Arms the indexed follow slot with its frame count. */
extern "C" void camera_shake_slot_arm(CamFollow* cam, u8 index, u8 frames)
{
    cam->slot_state[index] = 1;
    cam->slot_timer[index] = frames;
    cam->slot_armed[index] = 0;
}

#pragma push
#pragma optimization_level 4
/* Builds the follow camera's swing and turn shakes from the shake table row the player's action picks, and
 * runs the two shake slots' decay. */
extern "C" void camera_follow_shake_update(CamFollow* cam, _PLW* player)
{
    nw4r::math::VEC3 pos_rel;
    nw4r::math::VEC3 target_rel;
    u32 turn;
    u32 swing;
    u8 i;

    swing = 0;
    turn = 0;
    pos_rel = *(&(cam->pos - cam->goal_pos));
    target_rel = *(&(cam->target - cam->goal_target));
    if (camera_follow_shake_ck(cam, player, 0) == 1 || camera_follow_weapon_shake_ck(cam, player, 0) == 1) {
        f32 pos_scale = camera_shake_table[cam->shake_kind].pos_scale;
        f32 target_scale = camera_shake_table[cam->shake_kind].target_scale;

        if (cam->shake_latched == 0) {
            if (cam->push_mode != 0) {
                if ((s8)cam->push_count < camera_shake_table[cam->shake_kind].count) {
                    cam->push_count++;
                    cam->push_pos.y = pos_rel.y * pos_scale;
                    cam->push_target.y = target_rel.y * target_scale;
                }
            } else if ((s8)cam->shake_count < camera_shake_table[cam->shake_kind].count) {
                cam->shake_count++;
                cam->shake_pos.y = pos_rel.y * pos_scale;
                cam->shake_target.y = target_rel.y * target_scale;
                cam->slot_armed[0] = 1;
                if (camera_shake_slot_free_ck(cam, 0) == 0)
                    cam->slot_state[0] = 0;
            } else if (camera_shake_slot_free_ck(cam, 0) == 1) {
                cam->shake_pos_peak.y = pos_rel.y * pos_scale;
                cam->shake_target_peak.y = target_rel.y * target_scale;
                camera_shake_slot_arm(cam, 0, camera_shake_table[cam->shake_kind].frames);
                cam->shake_latched = 1;
            }
        }
        swing = 1;
    }
    if (camera_follow_shake_ck(cam, player, 1) == 1 || camera_follow_weapon_shake_ck(cam, player, 1) == 1) {
        f32 pos_scale;
        f32 target_scale;

        if (Pl_act_ck(player, 0, 27) != 0) {
            f32 t;

            if (cam->shake_angle < 0x8000)
                t = 1.0f - (f32)(s32)(0x8000 - cam->shake_angle) / 20480.0f;
            else
                t = 1.0f - (f32)(s32)(cam->shake_angle - 0x8000) / 20480.0f;
            pos_scale = 0.7f + 0.3f * t;
            target_scale = 0.5f + 0.3f * t;
        } else {
            pos_scale = camera_shake_table[cam->shake_kind].pos_scale;
            target_scale = camera_shake_table[cam->shake_kind].target_scale;
        }
        if (cam->push_mode != 0) {
            if ((s8)cam->push_count < camera_shake_table[cam->shake_kind].count) {
                cam->push_count++;
                cam->push_pos.x = pos_rel.x * pos_scale;
                cam->push_pos.z = pos_rel.z * pos_scale;
                cam->push_target.x = target_rel.x * target_scale;
                cam->push_target.z = target_rel.z * target_scale;
            }
        } else {
            if ((s8)cam->shake_count < camera_shake_table[cam->shake_kind].count) {
                cam->shake_count++;
                cam->shake_pos.x = pos_rel.x * pos_scale;
                cam->shake_pos.z = pos_rel.z * pos_scale;
                cam->shake_target.x = target_rel.x * target_scale;
                cam->shake_target.z = target_rel.z * target_scale;
                cam->slot_armed[1] = 1;
                if (camera_shake_slot_free_ck(cam, 1) == 0)
                    cam->slot_state[1] = 0;
            } else if (camera_shake_slot_free_ck(cam, 1) == 1) {
                cam->shake_pos_peak.x = pos_rel.x * pos_scale;
                cam->shake_pos_peak.z = pos_rel.z * pos_scale;
                cam->shake_target_peak.x = target_rel.x * target_scale;
                cam->shake_target_peak.z = target_rel.z * target_scale;
                camera_shake_slot_arm(cam, 1, camera_shake_table[cam->shake_kind].frames);
            }
        }
        turn = 1;
    }
    if (swing == 0 && cam->slot_armed[0] == 1) {
        cam->shake_pos_peak.y = cam->shake_pos.y;
        cam->shake_target_peak.y = cam->shake_target.y;
        camera_shake_slot_arm(cam, 0, camera_shake_table[cam->shake_kind].frames);
    }
    if (turn == 0 && cam->slot_armed[1] == 1) {
        cam->shake_pos_peak.x = cam->shake_pos.x;
        cam->shake_pos_peak.z = cam->shake_pos.z;
        cam->shake_target_peak.x = cam->shake_target.x;
        cam->shake_target_peak.z = cam->shake_target.z;
        camera_shake_slot_arm(cam, 1, camera_shake_table[cam->shake_kind].frames);
    }
    if (swing == 0 && turn == 0) {
        cam->shake_count = 0;
        cam->shake_latched = 0;
        cam->push_count = 0;
        cam->push_mode = 0;
    }
    if (camera_player_climb_ck(player, 2) == 1) {
        pos_rel = *(&(cam->pos - cam->goal_pos));
        target_rel = *(&(cam->target - cam->goal_target));
        pos_rel.y = 0.0f;
        cam->shake_pos_peak = cam->shake_pos = pos_rel;
        cam->shake_target_peak = cam->shake_target = target_rel;
        camera_shake_slot_arm(cam, 0, 100);
        camera_shake_slot_arm(cam, 1, 100);
    }
    for (i = 0; i < 2; i++) {
        f32 t;

        switch (cam->slot_state[i]) {
        case 1:
            cam->slot_rate[i] = 1.0f / (f32)cam->slot_timer[i];
            cam->slot_state[i]++;
        case 2:
            t = camera_blend_ease(cam->slot_timer[i], cam->slot_rate[i], 2.0f);
            cam->slot_timer[i]--;
            if (cam->slot_timer[i] == 0) {
                cam->slot_state[i] = 0;
                cam->slot_timer[i] = 0;
            }
            if (i == 0) {
                cam->shake_pos.y = camera_blend_mix(cam->shake_pos_peak.y, 0.0f, t);
                cam->shake_target.y = camera_blend_mix(cam->shake_target_peak.y, 0.0f, t);
            } else {
                cam->shake_pos.x = camera_blend_mix(cam->shake_pos_peak.x, 0.0f, t);
                cam->shake_pos.z = camera_blend_mix(cam->shake_pos_peak.z, 0.0f, t);
                cam->shake_target.x = camera_blend_mix(cam->shake_target_peak.x, 0.0f, t);
                cam->shake_target.z = camera_blend_mix(cam->shake_target_peak.z, 0.0f, t);
            }
            break;
        }
    }
}
#pragma pop

/* Applies the follow camera's push offsets: in push mode 2 it re-aims the pitch from the pushed view, otherwise
 * the yaw, and clears both offsets. */
extern "C" void camera_follow_push_apply(CamFollow* cam)
{
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 target;
    nw4r::math::VEC3 rel;
    u32 pitch;
    u32 yaw;

    pos = *(&(cam->pos + cam->push_pos));
    target = *(&(cam->target + cam->push_target));
    if (cam->push_mode == 2) {
        if ((s8)cam->pitch_hold == 0 && (s8)cam->yaw_hold == 0) {
            rel = *(&(pos - target));
            rel.y += cam->range_rec->target_offset.y;
            calcVecAngXY(&rel, &pitch, &yaw);
            if (cam->tilt != 0)
                cam->pitch += cam->tilt;
            if ((s16)(pitch - (cam->pitch + cam->tilt)) > 0) {
                if ((s16)(pitch + cam->tilt) > 0x3E94)
                    pitch = 0x3E94;
            } else if ((s16)(pitch + cam->tilt) < -0x3E94) {
                pitch = -0x3E94;
            }
            cam->pitch_goal = pitch;
            cam->tilt = 0;
            cam->tilt_goal = 0;
        }
    } else if ((s8)cam->yaw_hold == 0) {
        cam->yaw_goal = calcVecAng2(&target, &pos);
    }
    setVector3(&cam->push_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->push_target, 0.0f, 0.0f, 0.0f);
}

/* Derives the follow camera's lock-on state from the player's lock-on: -1 none, 0/1 on land, 2/3 in water;
 * a lost lock-on lingers for three frames. */
extern "C" void camera_follow_lock_update(CamFollow* cam, _PLW* player)
{
    s8 state;

    state = -1;
    if (pl_target_lock_ck(player) == 1) {
        if (player->kind_0x09 == 3) {
            if (player->field_0x00A == 1)
                state = 2;
            else
                state = 3;
        } else {
            state = player->field_0x00A != 1;
        }
    }
    if (state > 0) {
        if ((s8)cam->lock_state < 0) {
            if (state != 0)
                cam->lock_delay--;
            if ((s8)cam->lock_delay > 0)
                state = -1;
        }
    } else {
        cam->lock_delay = 3;
    }
    cam->lock_state = state;
}

/* Reads the current camera work's lock-on state. */
extern "C" u8 camera_lock_state_get(void)
{
    return ((CamWork*)camera_work_get())->follow.lock_state;
}

/* Stops the quakes and resets the event and lobby cameras. */
extern "C" void camera_area_reset(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    work->quake[2].active = 0;
    work->quake[1].active = 0;
    work->quake[0].active = 0;
    camera_event_reset(work);
    camera_lobby_reset(work);
    work->active_kind = 0xFF;
    work->follow.reset = 1;
    work->area.reload = 1;
}

/* Snaps the follow camera behind the player at the distance record of its range. */
extern "C" void camera_follow_snap(CamFollow* cam, _PLW* player)
{
    u32 yaw;

    nw4r::math::VEC3 offset(0.0f, 0.0f, 0.0f);
    yaw = (u16)(player->field_0x058 + 0x8000);
    cam->yaw = yaw;
    cam->yaw_goal = yaw;
    if (player->kind_0x09 == 3) {
        cam->range_rec = &camera_range_water[cam->range];
        cam->dive_step = 0;
        if (player->motion_pos_0x40 > -50.0f && player->field_0x074 != 0) {
            cam->pitch = 0xF000;
            cam->pitch_goal = 0xF000;
        } else {
            cam->pitch = 0;
            cam->pitch_goal = 0;
        }
    } else if (player->kind_0x09 == 1 && cam->range == 2) {
        cam->range_rec = &camera_range_land[5];
    } else {
        cam->range_rec = &camera_range_land[cam->range];
    }
    offset.y = cam->range_rec->offset.y;
    offset.z = cam->range_rec->offset.z;
    rotVecY(&offset, cam->yaw_goal);
    cam->pos = cam->goal_pos = *(&(player->vec_0x03C + offset));
    cam->target = cam->goal_target = player->vec_0x03C + nw4r::math::VEC3(cam->range_rec->target_offset);
    setVector3(&cam->shake_pos_peak, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_target_peak, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->shake_target, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->push_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->push_target, 0.0f, 0.0f, 0.0f);
    cam->step = 0;
    cam->reset = 0;
}

/* Turns the current camera work's follow camera to the player's flank when the player is the master. */
extern "C" void camera_follow_master_turn(_PLW* player)
{
    if (Pl_master_ck(player) == 1) {
        CamWork* work = (CamWork*)camera_work_get();

        work->follow.yaw_goal = (u16)(player->field_0x058 + 0x2000);
        work->follow.range = 2;
    }
}

/* Reads the current camera work's tilt state. */
extern "C" u8 camera_tilt_state_get(void)
{
    return ((CamWork*)camera_work_get())->follow.tilt_state;
}

/* Runs the kill-cut shot of the follow camera: the monster the player finished picks a keyed shot (or the
 * swing-around for kinds 1 and 2), played from the shot's start frame. */
#pragma optimization_level 4
extern "C" void camera_follow_kill_cut(CamFollow* cam, _PLW* player)
{
    nw4r::math::VEC3 rel;
    nw4r::math::VEC3 pos_key;
    nw4r::math::VEC3 unused_a;
    nw4r::math::VEC3 target_key;
    nw4r::math::VEC3 unused_b;
    nw4r::math::VEC3 center;
    CamCutShot* shot;
    struct _ENEMY_WORK* enemy;
    s32 query;

    enemy = em_kill_cut_target_get(1, player, &query);
    if (enemy == NULL) {
        if (cam->cut_frame > 0)
            cam->cut_frame = 0;
        cam->cut_state = 0;
        cam->cut_yaw = 0x4000;
        cam->cut_pitch = 0xF000;
        vec_to_mh_vec3(&cam->cut_offset, &camera_cut_offset_init[0]);
        cam->fovy = 55.0f;
        cam->cut_step = 0;
        cam->cut_next = 0;
        return;
    }
    switch (enemy->team) {
    case 1:
    case 2:
        shot = &camera_cut_shot_swing;
        break;
    case 7:
        switch (cam->cut_step) {
        case 0:
            if (cam->cut_next == 1) {
                cam->cut_step = 1;
                cam->cut_frame = 0;
                cam->cut_next = 0;
            } else {
                shot = &camera_cut_shot7_0;
                break;
            }
        case 1:
            shot = &camera_cut_shot7_1;
            break;
        }
        break;
    case 4:
        switch (cam->cut_step) {
        case 0:
            if (cam->cut_next == 1) {
                cam->cut_step = 1;
                cam->cut_frame = 0;
                cam->cut_next = 0;
            } else {
                shot = &camera_cut_shot4_0;
                break;
            }
        case 1:
            shot = &camera_cut_shot4_1;
            break;
        }
        break;
    default:
        return;
    }
    if (cam->cut_state < 0) {
        cam->fovy = 55.0f;
        if (cam->cut_state >= -1) {
            u32 yaw;

            cam->cut_frame = 0;
            yaw = enemy->field_0x1C0;
            cam->yaw = yaw;
            cam->yaw_goal = yaw;
            cam->cut_state = -2;
            cam->cut_step = 0;
            cam->cut_next = 0;
        }
        return;
    }
    if (++cam->cut_frame <= shot->start)
        return;
    switch (enemy->team) {
    case 1:
    case 2: {
        f32 t;
        u32 frames;
        s16 step;

        vec_to_mh_vec3(&pos_key, &camera_cut_swing_keys[0]);
        vec_to_mh_vec3(&target_key, &camera_cut_swing_keys[1]);
        t = (f32)(cam->cut_frame - shot->start);
        if (t > (f32)shot->length) {
            t = (f32)shot->length;
            cam->cut_frame = shot->length + shot->start;
        }
        frames = (s32)(80.0f + -40.0f * cosf(90.0f * ((6.2831855f * (t / (f32)shot->length)) / 360.0f)));
        cam->cut_offset += ((pos_key - cam->cut_offset) / ((f32)(u16)frames));
        pos_key = cam->cut_offset;
        cam->range = 3;
        cam->cut_yaw += (s16)((s16)(0xE000 - cam->cut_yaw) / (u16)frames);
        if ((s16)cam->cut_yaw < -0x2000) {
            cam->cut_yaw = 0xE000;
            cam->cut_state = 2;
        }
        step = (s16)(-cam->cut_pitch) / (u16)frames;
        cam->cut_pitch += step;
        if ((s16)cam->cut_pitch > 0)
            cam->cut_pitch = 0;
        if ((u16)(step - 2) > 0xFFFC)
            cam->cut_state = 2;
        rotVecX(&pos_key, cam->cut_pitch);
        rotVecY(&pos_key, enemy->field_0x1C0 + cam->cut_yaw);
        if (cam->cut_state == 0) {
            cam->cut_state++;
            cam->cut_center = *(&(player->vec_0x03C + (enemy->pos - player->vec_0x03C)));
        } else if (cam->cut_state == 2) {
            rel = *(&(player->vec_0x03C + (enemy->pos - player->vec_0x03C)));
            cam->cut_center.x = rel.x;
            cam->cut_center.z = rel.z;
            cam->pos = cam->cut_pos;
            rotVecY(&target_key, enemy->field_0x1C0);
            cam->target = *(&(cam->cut_center + target_key));
            cam->yaw_goal = cam->yaw = calcVecAng2(&cam->target, &cam->pos);
            return;
        }
        center = cam->cut_center;
        cam->pos = cam->cut_pos = *(&(center + pos_key));
        rotVecY(&target_key, enemy->field_0x1C0);
        cam->target = *(&(center + target_key));
        cam->yaw_goal = cam->yaw = calcVecAng2(&cam->target, &cam->pos);
        break;
    }
    case 4:
    case 7: {
        f32* pos_keys;
        f32* target_keys;
        f32 t;

        switch (enemy->team) {
        case 4:
            switch (cam->cut_step) {
            case 0:
                pos_keys = camera_cut4_pos_keys0;
                target_keys = camera_cut4_target_keys0;
                break;
            case 1:
                pos_keys = camera_cut4_pos_keys1;
                target_keys = camera_cut4_target_keys1;
                break;
            }
            break;
        case 7:
            switch (cam->cut_step) {
            case 0:
                pos_keys = camera_cut7_pos_keys0;
                target_keys = camera_cut7_target_keys0;
                break;
            case 1:
                pos_keys = camera_cut7_pos_keys1;
                target_keys = camera_cut7_target_keys1;
                break;
            }
            cam->range = 2;
            break;
        }
        t = (f32)(cam->cut_frame - shot->start);
        if (t > (f32)shot->length) {
            t = (f32)shot->length;
            cam->cut_frame = shot->length + shot->start;
        }
        cam->fovy = (f32)shot->fovy;
        getKeyData3(pos_keys, 2.0f * t, &pos_key.x, &pos_key.y, &pos_key.z);
        getKeyData3(target_keys, 2.0f * t, &target_key.x, &target_key.y, &target_key.z);
        rotVecY(&pos_key, enemy->field_0x1C0);
        rotVecY(&target_key, enemy->field_0x1C0);
        cam->target = *(&(enemy->pos + target_key));
        cam->pos = *(&(enemy->pos + pos_key));
        cam->yaw_goal = cam->yaw = calcVecAng2(&cam->target, &cam->pos);
        break;
    }
    }
}
#pragma optimization_level reset

/* Raises the current camera work's next-cut flag. */
extern "C" void camera_flag_0x145_set(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    work->follow.cut_next = 1;
}

/* Invalidates the current camera work's cut state when `reset` is zero. */
extern "C" void camera_target_slot_clear(u8 reset)
{
    CamWork* work = (CamWork*)camera_work_get();

    if (reset == 0)
        work->follow.cut_state = -1;
}

/* Whether the current camera work's cut state is positive. */
extern "C" bool camera_cut_active_ck(void)
{
    return ((CamWork*)camera_work_get())->follow.cut_state > 0;
}

/* Resets the aim camera: its view, its scope state and its zoom range. */
extern "C" void camera_aim_reset(CamWork* work)
{
    CamAim* cam = &work->aim;

    cam->pos = VEC3(0.0f, 0.0f, 10.0f);
    cam->target = VEC3(0.0f, 0.0f, 0.0f);
    cam->roll = 0.0f;
    cam->fovy = 45.0f;
    camera_scene_posture_init(1, 2);
    camera_view_apply(1, &cam->pos, &cam->target, cam->fovy, cam->roll);
    cam->active = 0;
    cam->flags = 0;
    cam->sub_step = 0;
    cam->step = 0;
    cam->timer_max = 0;
    cam->timer = 0;
    cam->fovy_min = 0.0f;
    cam->fovy_max = 0.0f;
    cam->fovy_scale = 0.0f;
    cam->fovy_near = cam->fovy;
    cam->fovy_far = cam->fovy;
    cam->field_0x9C = 0;
    cam->field_0xA0 = 0;
    cam->kind = 0;
    cam->mode = 0;
    cam->zoom = 0;
}

/* The scope the player has up: 1 the bowgun, 2 the bow, 0 the binoculars, -1 none. */
extern "C" s8 camera_aim_scope_get(_PLW* player)
{
    if (pl_act_no_68_71_ck(player) == 1)
        return 1;
    if (Pl_bari_ck(player, 1) == 1)
        return 2;
    if (pl_item_page2_ck(player) == 1)
        return 0;
    return -1;
}

/* camera_aim_update reads the scope pick as a signed byte (SHAPES). */

/* Copies the aim camera's mode and zoom bytes out, writes the zoom scaled by the camera's own factor, and
 * returns the scope kind. */
extern "C" u8 camera_aim_zoom_get(u32 unused, u8* out_mode, u8* out_zoom, f32* out_scale)
{
    CamAim* cam = &((CamWork*)camera_work_get())->aim;

    *out_mode = cam->mode;
    *out_zoom = cam->zoom;
    if (cam->zoom != 0) {
        f32 t = cam->fovy - cam->fovy_min;
        *out_scale = t;
        *out_scale = t * cam->fovy_scale;
    }
    return cam->kind;
}

/* Builds a rotation matrix from the pitch and yaw and moves it to `pos`. */
extern "C" void camera_rot_mtx_set(nw4r::math::MTX34* mtx, s32 pitch, u32 yaw, nw4r::math::VEC3* pos)
{
    _CP_VECTOR rot;

    rot.x = pitch;
    rot.y = yaw;
    rot.z = 0;
    cpSetRotMatrix(&rot, mtx);
    mtx->m[0][3] = pos->x;
    mtx->m[1][3] = pos->y;
    mtx->m[2][3] = pos->z;
}

/* Runs the aim camera for one frame: picks the scope, steps its zoom from the player's input and places the
 * view at the scope's eye. */
extern "C" void camera_aim_update(CamWork* work)
{
    CamAim* cam = &work->aim;
    _PLW* player;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    nw4r::math::VEC3 eye;
    cam->active = 0;
    if (player->slot_active != 0 && GameMode_ck() != 2) {
        if (player->field_0x5E6 == 0) {
            cam->step = 0;
            return;
        }
        cam->kind = camera_aim_scope_get(player);
        if ((s8)cam->kind == -1)
            return;
        switch (cam->step) {
        case 0:
            cam->zoom = 0;
            switch ((s8)cam->kind) {
            case 0:
                cam->mode = 1;
                if ((u32)pl_act_true_ck(player) == 1) {
                    cam->zoom = 1;
                    cam->fovy_min = 15.0f;
                    cam->fovy_max = 60.0f;
                    cam->fovy_scale = 1.0f / (cam->fovy_max - cam->fovy_min);
                }
                break;
            case 1:
                cam->mode = 0;
                cam->zoom = 1;
                cam->fovy_min = 15.0f;
                cam->fovy_max = 60.0f;
                cam->fovy_scale = 1.0f / (cam->fovy_max - cam->fovy_min);
                break;
            case 2:
                cam->mode = 17;
                break;
            }
            cam->step++;
        case 1:
            if (cam->zoom != 0) {
                f32 speed = 1.75f;
                f32* fovy;

                if ((s8)cam->kind == 0)
                    fovy = &cam->fovy_near;
                else
                    fovy = &cam->fovy_far;
                if ((u32)pl_id_bit_ck(player, 16) == 1) {
                    *fovy -= speed;
                    if (*fovy < cam->fovy_min)
                        *fovy = cam->fovy_min;
                } else if ((u32)pl_id_bit_ck(player, 17) == 1) {
                    *fovy += speed;
                    if (*fovy > cam->fovy_max)
                        *fovy = cam->fovy_max;
                }
            }
            switch ((s8)cam->kind) {
            case 0:
                cam->origin = player->vec_0x03C;
                pl_eye_mtx_get(player, &cam->rot);
                cam->fovy = cam->fovy_near;
                break;
            case 1:
                camera_rot_mtx_set(&cam->rot, -player->aim_pitch_0x5E8, player->field_0x058, &player->vec_0x03C);
                cam->fovy = cam->fovy_far;
                break;
            case 2:
                eye = player->vec_0x03C;
                if (player->kind_0x09 == 3)
                    eye.y += 50.0f;
                else
                    eye.y += 150.0f;
                camera_rot_mtx_set(&cam->rot, -player->aim_pitch_0x5E8, player->field_0x058, &eye);
                cam->fovy = cam->fovy_far;
                break;
            }
            break;
        }
        {
            nw4r::math::VEC3 offset;
            nw4r::math::VEC3 origin;
            CamAimEye* row;

            setVector3(&origin, cam->rot.m[0][3], cam->rot.m[1][3], cam->rot.m[2][3]);
            offset.x = camera_aim_eye_table[(s8)cam->kind].x;
            offset.y = 0.0f;
            offset.z = camera_aim_eye_table[(s8)cam->kind].z;
            mulVecMat(&offset, &cam->rot);
            cam->pos = *(&(origin + offset));
            row = &camera_aim_eye_table[(s8)cam->kind];
            cam->pos.y += row->height;
            vec_to_mh_vec3(&offset, &row->look);
            mulVecMat(&offset, &cam->rot);
            cam->target = *(&(origin + offset));
            cam->active = 1;
            camera_water_clamp(cam, NULL);
            camera_view_apply(1, &cam->pos, &cam->target, cam->fovy, cam->roll);
        }
    }
}

/* Runs the shoulder camera for one frame: it follows the lock-on, swings to the side the player turns towards,
 * blends in from the follow camera, keeps out of walls and the ground and puts the target on the player's
 * line of sight. */
extern "C" void camera_shoulder_update(CamWork* work)
{
    _PLW* player;
    CamShoulder* cam;
    u8 area;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    nw4r::math::VEC3 eye;
    area = get_now_areano();
    nw4r::math::VEC3 hit;
    if (player->slot_active != 0 && GameMode_ck() != 2) {
        u16 diff;
        f32 lift;
        u32 done;

        cam = &work->shoulder;
        switch (cam->step) {
        case 0:
            if (work->follow.lock_follow == 0) {
                cam->active = 0;
                cam->sub_step = 0;
                cam->step = 0;
                return;
            }
            cam->prev_pos = work->follow.pos;
            cam->pitch = (s16)((player->gauge_0x64F + 100) * 34 - 0xB00);
            cam->yaw_dir = 0x800;
            cam->yaw_offset = 0;
            cam->step++;
            cam->sub_step = 1;
            {
                s32 frames = 9;

                cam->timer = frames;
                cam->rate = 1.0f / (f32)frames;
            }
            break;
        case 1:
            cam->pitch += (s16)camera_angle_approach((u16)((player->gauge_0x64F + 100) * 34 - 0xB00), cam->pitch, 2);
            if (work->follow.lock_follow == 0) {
                cam->active = 0;
                cam->sub_step = 0;
                cam->step = 0;
                return;
            }
            break;
        }
        cam->active = 1;
        diff = (u16)((player->field_0x058 ^ 0x8000) - (work->follow.yaw + cam->yaw_offset));
        if ((u16)(diff + 0xFEFF) <= 0x76FE)
            cam->yaw_dir = -0x800;
        else if ((u16)(diff + 0x77FF) <= 0x76FE)
            cam->yaw_dir = 0x800;
        if (cam->yaw_dir < 0) {
            if (cam->yaw_offset > -0x800)
                cam->yaw_offset += (s16)(((s16)(-0x800 - cam->yaw_offset) * 6) >> 6);
        } else if (cam->yaw_offset < 0x800) {
            cam->yaw_offset += (s16)(((s16)(0x800 - cam->yaw_offset) * 6) >> 6);
        }
        nw4r::math::MTX34 rot;
        nw4r::math::VEC3 unused;
        nw4r::math::VEC3 offset;
        nw4r::math::VEC3 look;
        nw4r::math::VEC3 key;
        _CP_VECTOR angles;
        done = 0;
        if (player->kind_0x09 == 3)
            lift = 70.0f;
        else
            lift = 170.0f;
        switch (cam->sub_step) {
        case 0:
            vec_to_mh_vec3(&offset, &camera_shoulder_eye);
            vec_to_mh_vec3(&look, &camera_shoulder_look);
            break;
        case 1:
            cam->sub_step++;
        case 2: {
            f32 t;

            t = camera_blend_ease(cam->timer, cam->rate, 2.0f);
            if (--cam->timer <= 0)
                cam->timer = 0;
            if (t >= 1.0f)
                done = 1;
            offset.x = 0.0f;
            offset.y = 0.0f;
            offset.z = work->follow.range_rec->offset.z;
            vec_to_mh_vec3(&key, &camera_shoulder_eye);
            vec3_lerp(&offset, &offset, &key, t);
            look.z = 0.0f;
            look.y = 0.0f;
            look.x = 0.0f;
            vec_to_mh_vec3(&key, &camera_shoulder_look);
            vec3_lerp(&look, &look, &key, t);
            {
                f32 other = 1.0f - t;

                lift = work->follow.range_rec->target_offset.y * t + lift * other;
            }
            break;
        }
        }
        cam->target.x = eye.x = player->vec_0x03C.x;
        cam->target.y = eye.y = player->vec_0x03C.y + lift;
        cam->target.z = eye.z = player->vec_0x03C.z;
        angles.x = cam->pitch;
        angles.y = work->follow.yaw + cam->yaw_offset;
        angles.z = 0;
        cpSetRotMatrix(&angles, &rot);
        mulVecMat(&offset, &rot);
        cam->pos = *(&(cam->target + offset));
        if (coll_line_check(&eye, &cam->pos, 25.0f, &hit, 1, 0xFFFF, area, 1) > 0) {
            cam->pos.x = hit.x;
            cam->pos.z = hit.z;
        }
        {
            f32 ground_y;
            f32 floor;

            ground_y = GetGroundHit(&cam->pos, -5, area);
            floor = ground_y + work->follow.range_rec->clearance;
            if (floor > cam->pos.y && 1000.0f > ground_y - cam->pos.y)
                cam->pos.y = floor;
        }
        camera_water_clamp(cam, NULL);
        angles.y = work->follow.yaw;
        cpSetRotMatrix(&angles, &rot);
        mulVecMat(&look, &rot);
        if (done == 0) {
            f32 num;
            f32 t;

            nw4r::math::VEC3 seg[2];
            nw4r::math::VEC3 plane;
            nw4r::math::VEC3 normal;
            nw4r::math::VEC3 dir;
            plane.x = cam->target.x;
            plane.y = 0.0f;
            plane.z = cam->target.z;
            normal.x = look.x;
            normal.y = 0.0f;
            normal.z = look.z;
            seg[0] = cam->pos;
            seg[1] = *(&(cam->target + look));
            num = normal.z * (plane.z - seg[1].z) +
                  (normal.x * (plane.x - seg[1].x) + normal.y * (plane.y - seg[1].y));
            dir.x = seg[1].x - seg[0].x;
            dir.y = seg[1].y - seg[0].y;
            dir.z = seg[1].z - seg[0].z;
            f32 den = dir.z * normal.z + (dir.x * normal.x + dir.y * normal.y);
            t = num * (1.0f / den);
            seg[1].x = seg[1].x + dir.x * t;
            seg[1].y = seg[1].y + dir.y * t;
            seg[1].z = seg[1].z + dir.z * t;
            cam->target = seg[1];
        }
        cam->roll = work->follow.roll;
        cam->fovy = work->follow.fovy;
        camera_view_apply(2, &cam->pos, &cam->target, cam->fovy, cam->roll);
    }
}

/* Resets the area camera: its view, its blend and its four parameters. */
extern "C" void camera_area_cam_reset(CamWork* work)
{
    CamArea* cam = &work->area;

    cam->pos = VEC3(0.0f, 30.0f, 50.0f);
    cam->target = VEC3(0.0f, 0.0f, 0.0f);
    cam->roll = 0.0f;
    cam->fovy = 50.0f;
    camera_scene_posture_init(4, 2);
    camera_view_apply(4, &cam->pos, &cam->target, cam->fovy, cam->roll);
    cam->active = 0;
    cam->flags = 0;
    cam->sub_step = 0;
    cam->step = 0;
    cam->timer_max = 0;
    cam->timer = 0;
    cam->field_0x4C = 0;
    cam->field_0x50 = 0;
    cam->distance = 690.0f;
    cam->height = 170.0f;
    cam->pitch = 343.0f;
    cam->yaw = 0.0f;
    cam->distance_from = 0.0f;
    cam->height_from = 0.0f;
    cam->pitch_from = 0.0f;
    cam->yaw_from = 0.0f;
    cam->reload = 0;
    setVector3(&cam->rec_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->field_0x90, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->start_pos, 0.0f, 0.0f, 0.0f);
    setVector3(&cam->field_0xA8, 0.0f, 0.0f, 0.0f);
}

/* Runs the area camera for one frame: finds the area record the player stands in, blends to it and places
 * the view the record's kind asks for. */
extern "C" void camera_area_cam_update(CamWork* work)
{
    CamArea* cam = &work->area;
    nw4r::math::VEC3 offset;
    nw4r::math::VEC3 player_pos;
    nw4r::math::VEC3 base;
    nw4r::math::VEC3 rec_pos;
    _PLW* player;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    cam->active = 0;
    cam->changed = 0;
    if (get_now_mapno() != 0xFF) {
        CamAreaRec* recs;
        CamAreaSet* set = camera_area_sets[get_now_mapno()];

        if (set[0].id == -1)
            return;
        recs = set[get_now_areano()].recs;
        cam->rec = camera_area_rec_find(cam, recs, set[get_now_areano()].count, &player->vec_0x03C);
    } else {
        cam->rec = NULL;
    }
    if (cam->rec != NULL) {
        cam->active = 1;
        cam->area_id = cam->rec->id;
        if (cam->reload == 1)
            camera_area_rec_take(cam, cam->rec);
    } else {
        cam->area_id = -1;
        cam->sub_step = 0;
        cam->step = 0;
        return;
    }
    if (cam->area_id != cam->prev_area_id && cam->area_id != -1)
        cam->changed = 1;
    camera_area_blend_update(work, cam);
    player_pos = player->vec_0x03C;
    switch (cam->rec->kind) {
    case 0:
        setVector3(&offset, 0.0f, 0.0f, cam->distance);
        rotVecX(&offset, (u16)(s32)(0.5f + (65536.0f * cam->pitch) / 360.0f));
        rotVecY(&offset, (u16)(s32)(0.5f + (65536.0f * cam->yaw) / 360.0f));
        cam->target = player_pos;
        cam->target.y += cam->height;
        cam->pos = *(&(cam->target + offset));
        break;
    case 1:
        cam->target = player_pos;
        cam->target.y += 170.0f;
        break;
    case 2:
        vec_to_mh_vec3(&rec_pos, &cam->rec->pos);
        cam->pos = rec_pos;
        setVector3(&offset, 0.0f, 0.0f, 100.0f);
        rotVecX(&offset, (u16)(s32)(0.5f + (65536.0f * cam->pitch) / 360.0f));
        rotVecY(&offset, (u16)(s32)(0.5f + (65536.0f * cam->yaw) / 360.0f));
        cam->target = *(&(cam->pos - offset));
        break;
    case 3:
        setVector3(&offset, 0.0f, 0.0f, cam->distance);
        rotVecX(&offset, (u16)(s32)(0.5f + (65536.0f * cam->pitch) / 360.0f));
        rotVecY(&offset, (u16)(s32)(0.5f + (65536.0f * cam->yaw) / 360.0f));
        base = player_pos;
        base.y += cam->height;
        if (cam->sub_step == 0) {
            cam->target = base;
            cam->sub_step++;
        } else {
            cam->target = *(&(cam->prev_target + ((base - cam->prev_target) / 3.0f)));
        }
        cam->pos = *(&(cam->target + offset));
        if (cam->pos.x < cam->rec->pos.x)
            cam->pos.x = cam->rec->pos.x;
        if (cam->pos.x > cam->rec->pos.x + cam->rec->box_x)
            cam->pos.x = cam->rec->pos.x + cam->rec->box_x;
        if (cam->pos.y > cam->rec->pos.y + cam->rec->box_y)
            cam->pos.y = cam->rec->pos.y + cam->rec->box_y;
        if (cam->pos.z < cam->rec->pos.z)
            cam->pos.z = cam->rec->pos.z;
        if (cam->pos.z > cam->rec->pos.z + cam->rec->box_z)
            cam->pos.z = cam->rec->pos.z + cam->rec->box_z;
        break;
    }
    cam->prev_pos = cam->pos;
    cam->prev_target = cam->target;
    camera_view_apply(4, &cam->pos, &cam->target, cam->fovy, cam->roll);
}

/* Whether `pos` stands inside the area record's floor quad: 0 inside, 2 outside. */
extern "C" s32 camera_area_quad_ck(CamAreaQuad* quad, nw4r::math::VEC3* pos)
{
    nw4r::math::VEC3 d;
    nw4r::math::VEC3 e;

    setVector3(&d, 0.0f, 0.0f, 0.0f);
    setVector3(&e, 0.0f, 0.0f, 0.0f);
    if (pos->y < quad->corner[0].y || pos->y >= quad->corner[0].y + quad->height)
        return 2;
    d.x = pos->x - quad->corner[0].x;
    d.z = pos->z - quad->corner[0].z;
    e.x = quad->corner[1].x - quad->corner[0].x;
    e.z = quad->corner[1].z - quad->corner[0].z;
    if (e.z * d.x - d.z * e.x < 0.0f)
        return 2;
    d.x = pos->x - quad->corner[3].x;
    d.z = pos->z - quad->corner[3].z;
    e.x = quad->corner[0].x - quad->corner[3].x;
    e.z = quad->corner[0].z - quad->corner[3].z;
    if (e.z * d.x - d.z * e.x < 0.0f)
        return 2;
    d.x = pos->x - quad->corner[2].x;
    d.z = pos->z - quad->corner[2].z;
    e.x = quad->corner[3].x - quad->corner[2].x;
    e.z = quad->corner[3].z - quad->corner[2].z;
    if (e.z * d.x - d.z * e.x < 0.0f)
        return 2;
    d.x = pos->x - quad->corner[1].x;
    d.z = pos->z - quad->corner[1].z;
    e.x = quad->corner[2].x - quad->corner[1].x;
    e.z = quad->corner[2].z - quad->corner[1].z;
    if (e.z * d.x - d.z * e.x < 0.0f)
        return 2;
    return 0;
}

/* The first of `count` area records whose floor quad holds `pos`; remembers the current area id as the
 * previous one when it finds one. */
extern "C" CamAreaRec* camera_area_rec_find(CamArea* cam, CamAreaRec* rec, u8 count, nw4r::math::VEC3* pos)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (camera_area_quad_ck(&rec->quad, pos) == 0) {
            cam->prev_area_id = cam->area_id;
            return rec;
        }
        rec++;
    }
    return NULL;
}

/* Takes the area record's four camera parameters. */
extern "C" void camera_area_param_take(CamArea* cam, const CamAreaRec* rec)
{
    cam->distance = rec->param[0];
    cam->height = rec->param[1];
    cam->pitch = rec->param[2];
    cam->yaw = rec->param[3];
}

/* Starts the area camera's blend over `frames` frames. */
extern "C" void camera_area_blend_start(CamArea* cam, s32 frames)
{
    cam->step = 1;
    cam->timer = (s16)(frames - 1);
    cam->rate = 1.0f / (f32)frames;
}

/* Starts the blend to a changed area record, or latches it when a blend is already running. */
extern "C" void camera_area_blend_ck(CamArea* cam)
{
    s32 count;

    if (cam->changed == 0)
        return;
    count = 15;
    if (cam->rec != NULL)
        count = cam->rec->blend_frames;
    if (count < 1) {
        cam->step = 0;
        return;
    }
    if (cam->step == 2) {
        cam->sub_step = 1;
        return;
    }
    camera_area_blend_start(cam, count);
}

/* Blends the area camera's four parameters towards the record's (the orbiting kind 0). */
extern "C" void camera_area_orbit_blend(CamWork* work, CamArea* cam)
{
    f32 t;

    switch (cam->step) {
    case 1:
        cam->distance_from = cam->distance;
        cam->height_from = cam->height;
        cam->pitch_from = cam->pitch;
        if (cam->pitch_from >= 180.0f)
            cam->pitch_from = cam->pitch_from - 360.0f;
        cam->yaw_from = cam->yaw;
        if (cam->yaw_from >= 180.0f)
            cam->yaw_from = cam->yaw_from - 360.0f;
        cam->prev_rec = cam->rec;
        cam->step++;
    case 2:
        if (cam->area_id != -1 && cam->step != 0)
            camera_area_param_take(cam, cam->rec);
        t = camera_blend_ease(cam->timer, cam->rate, 2.0f);
        if (--cam->timer <= 0) {
            cam->step = 0;
            if (cam->sub_step != 0)
                cam->sub_step = 0;
        }
        if (cam->sub_step == 1)
            camera_area_param_take(cam, cam->prev_rec);
        cam->distance = camera_blend_mix(cam->distance_from, cam->distance, t);
        cam->height = camera_blend_mix(cam->height_from, cam->height, t);
        if (cam->pitch >= 180.0f)
            cam->pitch = cam->pitch - 360.0f;
        cam->pitch = camera_blend_mix(cam->pitch_from, cam->pitch, t);
        if (cam->yaw >= 180.0f)
            cam->yaw = cam->yaw - 360.0f;
        cam->yaw = camera_blend_mix(cam->yaw_from, cam->yaw, t);
        if (cam->sub_step == 1) {
            cam->distance_from = cam->distance;
            cam->height_from = cam->height;
            cam->pitch_from = cam->pitch;
            if (cam->pitch_from >= 180.0f)
                cam->pitch_from = cam->pitch_from - 360.0f;
            cam->yaw_from = cam->yaw;
            if (cam->yaw_from >= 180.0f)
                cam->yaw_from = cam->yaw_from - 360.0f;
            cam->prev_rec = cam->rec;
            camera_area_blend_start(cam, cam->rec->blend_frames);
            cam->step = 2;
            cam->sub_step = 0;
        }
        break;
    }
}

/* Blends the area camera from the current view to the record's fixed position (kind 1). */
extern "C" void camera_area_fixed_blend(CamWork* work, CamArea* cam)
{
    nw4r::math::VEC3 rec_pos;
    f32 t;

    switch (cam->step) {
    case 1:
        cam->start_pos = *(&camera_view_pos_get(work->kind));
        cam->start_pos = *(&get_camera_pos());
        vec_to_mh_vec3(&rec_pos, &cam->rec->pos);
        cam->rec_pos = rec_pos;
        cam->prev_rec = cam->rec;
        cam->fovy = camera_fovy_get();
        cam->step++;
    case 2:
        t = camera_blend_ease(cam->timer, cam->rate, 2.0f);
        if (--cam->timer <= 0) {
            cam->step = 0;
            if (cam->sub_step != 0)
                cam->sub_step = 0;
        }
        vec3_lerp(&cam->pos, &cam->start_pos, &cam->rec_pos, t);
        break;
    }
}

/* Starts the area camera's blend and runs the step its record's kind needs. */
#pragma optimization_level 4
extern "C" void camera_area_blend_update(CamWork* work, CamArea* cam)
{
    if (cam->rec != NULL) {
        camera_area_blend_ck(cam);
        switch (cam->rec->kind) {
        case 0:
            camera_area_orbit_blend(work, cam);
            break;
        case 1:
            camera_area_fixed_blend(work, cam);
            break;
        case 2:
        case 3:
            cam->step = 0;
            break;
        }
    }
}
#pragma optimization_level reset

/* Takes an area record's parameters and position as the area camera's current and starting ones. */
extern "C" void camera_area_rec_take(CamArea* cam, CamAreaRec* rec)
{
    nw4r::math::VEC3 rec_pos;

    cam->distance = cam->distance_from = rec->param[0];
    cam->height = cam->height_from = rec->param[1];
    cam->pitch = cam->pitch_from = rec->param[2];
    cam->yaw = cam->yaw_from = rec->param[3];
    vec_to_mh_vec3(&rec_pos, &rec->pos);
    cam->rec_pos = cam->start_pos = rec_pos;
    cam->step = 0;
    cam->sub_step = 0;
    cam->reload = 0;
    cam->prev_area_id = -1;
}

/* The blend factor for `timer` frames into a blend of rate `rate`: an ease-in-out curve of exponent `power`. */
extern "C" f32 camera_blend_ease(s16 timer, f32 rate, f32 power)
{
    f32 t = (f32)timer * rate;

    if (t < 0.5f)
        return 0.5f * powf(2.0f * t, power);
    return 1.0f - 0.5f * powf(2.0f * (1.0f - t), power);
}

/* Blends two values by `t`.  Retail keeps `a * t` and `b * (1 - t)` as separate multiplies and adds, so
 * this function builds with the contract pass off (playbook 40). */

extern "C" f32 camera_blend_mix(f32 a, f32 b, f32 t)
{
    f32 other = 1.0f - t;

    return a * t + b * other;
}

/* Makes the area camera the default and resets the cameras. */
extern "C" void camera_area_default_set(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    work->kind = 4;
    camera_area_reset();
}

/* Resets the lobby camera: its view and its goal. */
extern "C" void camera_lobby_reset(CamWork* work)
{
    CamLobby* cam = &work->lobby;

    cam->pos = VEC3(0.0f, 30.0f, 50.0f);
    cam->target = VEC3(0.0f, 0.0f, 0.0f);
    cam->roll = 0.0f;
    cam->fovy = 50.0f;
    camera_scene_posture_init(5, 2);
    camera_view_apply(5, &cam->pos, &cam->target, cam->fovy, cam->roll);
    cam->active = 0;
    cam->flags = 0;
    cam->sub_step = 0;
    cam->step = 0;
    cam->timer_max = 0;
    cam->timer = 0;
    cam->goal.step = 0;
    cam->goal.field_0x19 = 0;
    cam->goal.armed = 0;
    cam->goal.kind = 0;
    cam->goal.swing = 0;
    cam->goal.talk_lock = 0;
    cam->goal.look = VEC3(0.0f, 0.0f, 0.0f);
    cam->goal.npc = NULL;
    cam->goal.tilt = 0.0f;
}

/* The lobby camera's blend factor for `t` of 20 frames: linear, eased out (curve 1) or eased in (curve 2). */
extern "C" f32 camera_lobby_blend_curve(CamLobbyGoal* goal, s16 t, u8 curve)
{
    f32 f = 0.05f * (f32)t;

    switch (curve) {
    case 1:
        return 1.0f - powf(1.0f - f, 2.2f);
    case 2:
        return powf(f, 1.5f);
    }
    return f;
}

/* Runs the lobby camera for one frame: blends from the area camera towards the goal the lobby set (an NPC,
 * the player under manual control, or a fixed look point). */
#pragma optimization_level 4
extern "C" void camera_lobby_update(CamWork* work, CamLobby* cam)
{
    CamLobbyGoal* goal = &cam->goal;
    nw4r::math::VEC3 rel;
    _PLW* player;
    CamArea* base;
    f32 t;

    player = work->player;
    base = &work->area;
    cam->active = 0;
    switch (cam->goal.step) {
    case 0:
        if (goal->armed != 0) {
            goal->blend = 0;
            goal->step++;
            if (goal->talk_lock != 0)
                goal->swing = 20;
        }
        return;
    case 1:
        if (goal->blend < 20)
            goal->blend++;
        if (goal->armed == 0)
            goal->step++;
        break;
    case 2:
        if (goal->blend > 0)
            goal->blend--;
        if (goal->armed != 0) {
            goal->step = 1;
        } else if (goal->blend == 0) {
            goal->step = 0;
            return;
        }
        break;
    }
    t = camera_lobby_blend_curve(goal, goal->blend, goal->step);
    switch (goal->kind) {
    case 0:
        if (lb_npc_id_ck(goal->npc, 18) == 1 || lb_npc_id_ck(goal->npc, 0) == 1) {
            vec3_lerp(&goal->target, &player->vec_0x03C, &goal->npc->pos_0x10, 0.5f);
            goal->target.y += 64.0f;
        } else {
            vec3_lerp(&goal->target, &player->vec_0x03C, &goal->pos, 0.2f);
            goal->target.y += 100.0f;
            if (goal->talk_lock != 0) {
                if (goal->swing < 20)
                    goal->swing++;
            } else if (goal->swing > 0) {
                goal->swing--;
            }
            if (goal->swing > 0) {
                rel = *(&(goal->pos - base->pos));
                rotVecY(&rel, -(u16)(s32)(0.5f + (65536.0f * (0.13f * base->fovy)) / 360.0f));
                rel.x = base->pos.x + rel.x;
                rel.y = 100.0f + goal->pos.y;
                rel.z = base->pos.z + rel.z;
                vec3_lerp(&goal->target, &rel, &goal->target,
                            camera_lobby_blend_curve(goal, goal->swing, goal->talk_lock != 0 ? 1 : 2));
            }
        }
        cam->pos = base->pos;
        break;
    case 1:
    case 2:
    case 4: {
        CamLobbyRange* range;

        if (work->lobby_kind == 2) {
            range = &camera_lobby_range_kind2;
        } else {
            range = work->lobby_kind == 1 ? &camera_lobby_range_kind1 : &camera_lobby_range_default;
        }
        if (goal->manual != 0 && chk_pointer() == 0 && lobby_net_busy_ck() == 0) {
            if (lb_cmd_held_ck(0x100) == 1) {
                goal->distance += 8.0f;
                if (goal->distance > range->distance_max)
                    goal->distance = range->distance_max;
            } else if (lb_cmd_held_ck(0x200) == 1) {
                goal->distance -= 8.0f;
                if (goal->distance < range->distance_min)
                    goal->distance = range->distance_min;
            }
            if ((Psw[0].button_0x2C0.press_0x08 & 0x2000) != 0) {
                goal->height += 2.0f;
                if (goal->height > range->height_max)
                    goal->height = range->height_max;
            } else if ((Psw[0].button_0x2C0.press_0x08 & 0x1000) != 0) {
                goal->height -= 2.0f;
                if (goal->height < range->height_min)
                    goal->height = range->height_min;
            }
        }
        if (goal->kind == 2)
            goal->target = goal->look;
        else
            goal->target = player->vec_0x03C;
        goal->target.y += goal->height;
        rel = *(&(base->pos - goal->target));
        if (goal->kind == 4)
            rel.y = 0.0f;
        else
            rel.y += goal->tilt;
        vec3_normalize_into(&rel, &rel);
        vec3_scale_in_place(&rel, goal->distance);
        rel += goal->target;
        vec3_lerp(&cam->pos, &rel, &base->pos, t);
        break;
    }
    case 3:
        goal->target = goal->look;
        vec3_lerp(&cam->pos, &goal->pos, &base->pos, t);
        break;
    }
    vec3_lerp(&cam->target, &goal->target, &base->target, t);
    cam->pos.x += goal->lift;
    cam->target.x += goal->lift;
    cam->fovy = goal->fovy * t + base->fovy * (1.0f - t);
    cam->roll = base->roll;
    cam->active = 1;
    camera_view_apply(5, &cam->pos, &cam->target, cam->fovy, cam->roll);
}
#pragma optimization_level reset

/* Tracks the lobby kind and re-aims the lobby camera when it changes, then runs it. */
extern "C" void camera_lobby_frame(CamWork* work)
{
    CamLobby* cam = &work->lobby;
    u8 previous = work->lobby_kind;
    u8 kind = system_lobby_flag_get();

    work->lobby_kind = kind;
    if (previous != kind) {
        if (kind != 0)
            camera_lobby_enter();
        else
            camera_lobby_leave();
    }
    camera_lobby_update(work, cam);
}

/* Sends the lobby camera to a goal: an NPC, a look point (with an optional camera position), or the player
 * under manual control; `snap` starts the goal at full blend. */
extern "C" void camera_lobby_goal_set(_LB_NPC* npc, nw4r::math::VEC3* look, nw4r::math::VEC3* pos, u8 snap)
{
    CamWork* work = (CamWork*)camera_work_get();
    CamLobbyGoal* goal = &work->lobby.goal;

    goal->step = 0;
    goal->armed = 1;
    goal->manual = 0;
    goal->talk_lock = 0;
    goal->lift = 0.0f;
    if (npc != NULL) {
        if (snap == 1) {
            goal->step = 1;
            goal->blend = 20;
        }
        goal->kind = 0;
        goal->pos = npc->pos_0x10;
        goal->fovy = 20.0f;
        goal->tilt = 0.0f;
    } else if (pos == NULL) {
        goal->height = 120.0f;
        goal->distance = 300.0f;
        goal->fovy = 30.0f;
        goal->tilt = -140.0f;
        if (look != NULL) {
            goal->kind = 2;
            goal->look = *look;
        } else if (snap == 1) {
            goal->kind = 4;
            npc = goal->npc;
            goal->step = 1;
            goal->blend = 20;
            goal->manual = 1;
            if (work->lobby_kind == 2) {
                goal->height = 0.0f;
                goal->distance = camera_lobby_room_distance[system_lobby_room_get()];
            } else {
                goal->height = 84.0f;
                goal->distance = 368.0f;
            }
            goal->tilt = -260.0f;
        } else {
            goal->kind = 1;
        }
    } else {
        if (snap == 1) {
            goal->step = 1;
            goal->blend = 20;
        }
        goal->kind = 3;
        goal->pos = *pos;
        goal->look = *look;
        goal->fovy = camera_fovy_get();
        goal->tilt = 0.0f;
    }
    goal->npc = npc;
}

/* The follow, aim, kill-cut and lobby tables (`.data` 0x805CFBE8.., the kill-cut shots in `.sdata`). */
CamRange camera_range_land[6] = {
    {{0.0f, 280.0f, 140.0f}, {0.0f, 184.0f, 0.0f}, 80.0f},
    {{0.0f, 270.0f, 450.0f}, {0.0f, 170.0f, 0.0f}, 80.0f},
    {{0.0f, 140.0f, 450.0f}, {0.0f, 170.0f, 0.0f}, 80.0f},
    {{0.0f, 60.0f, 410.0f}, {0.0f, 210.0f, 0.0f}, 40.0f},
    {{0.0f, 50.0f, 270.0f}, {0.0f, 210.0f, 0.0f}, 40.0f},
    {{0.0f, 100.0f, 190.0f}, {0.0f, 70.0f, 0.0f}, 80.0f},
};

CamRange camera_range_dive[2] = {{{0.0f, 230.0f, 100.0f}, {0.0f, 0.0f, 0.0f}, 80.0f}, {{0.0f, 0.0f, 400.0f}, {0.0f, -100.0f, 0.0f}, 80.0f}};

CamRange camera_range_water[6] = {
    {{0.0f, 400.0f, 380.0f}, {0.0f, 85.0f, 0.0f}, 80.0f},
    {{0.0f, 270.0f, 420.0f}, {0.0f, 70.0f, 0.0f}, 80.0f},
    {{0.0f, 140.0f, 460.0f}, {0.0f, 70.0f, 0.0f}, 80.0f},
    {{0.0f, 60.0f, 410.0f}, {0.0f, 110.0f, 0.0f}, 60.0f},
    {{0.0f, 20.0f, 400.0f}, {0.0f, 140.0f, 0.0f}, 50.0f},
    {{0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}, 80.0f},
};

CamRange camera_range_close[1] = {{{0.0f, 52.0f, 164.0f}, {0.0f, 70.0f, 50.0f}, 80.0f}};

CamShake camera_shake_table[10] = {
    {30, 50, {0}, 1.0f, 0.9f},
    {60, 40, {0}, 1.0f, 0.9f},
    {20, 30, {0}, 1.0f, 0.9f},
    {60, 40, {0}, 0.0f, 2.0f},
    {30, 50, {0}, -1.0f, -1.0f},
    {20, 30, {0}, -1.0f, -1.0f},
    {30, 20, {0}, 0.0f, 3.5f},
    {25, 20, {0}, 0.0f, 4.0f},
    {25, 50, {0}, 1.0f, 0.9f},
    {20, 30, {0}, 1.0f, 1.0f},
};

CamAimEye camera_aim_eye_table[3] = {
    {0.0f, 0.0f, 0.0f, {0.0f, 0.0f, 1000.0f}},
    {0.0f, 100.0f, 0.0f, {0.0f, 0.0f, 1000.0f}},
    {0.0f, 0.0f, -50.0f, {0.0f, 0.0f, 1000.0f}},
};

CamCutShot camera_cut_shot_swing = {28, 40, 55, {0}};

CamCutShot camera_cut_shot7_0 = {40, 970, 35, {0}};

CamCutShot camera_cut_shot7_1 = {0, 80, 35, {0}};

CamCutShot camera_cut_shot4_0 = {0, 608, 50, {0}};

CamCutShot camera_cut_shot4_1 = {0, 260, 50, {0}};

Vec camera_cut_swing_keys[2] = {{0.0f, 0.0f, 620.0f}, {0.0f, 230.0f, 200.0f}};

Vec camera_cut_offset_init[2] = {{0.0f, 0.0f, 800.0f}, {0.0f, 230.0f, 200.0f}};

f32 camera_cut7_pos_keys0[236] = {
    0.0f, -736.03f, 900.74f, -73.27f,
    6.0f, -736.38f, 894.44f, -67.53f,
    12.0f, -737.15f, 877.15f, -51.75f,
    18.0f, -738.12f, 851.0f, -27.77f,
    24.0f, -739.07f, 817.69f, 2.87f,
    30.0f, -739.79f, 778.68f, 38.91f,
    36.0f, -740.12f, 735.27f, 79.2f,
    42.0f, -739.97f, 688.54f, 122.8f,
    48.0f, -739.19f, 639.47f, 168.85f,
    54.0f, -737.65f, 588.95f, 216.57f,
    60.0f, -735.2f, 537.78f, 265.27f,
    66.0f, -731.67f, 486.74f, 314.28f,
    72.0f, -726.81f, 436.5f, 362.99f,
    78.0f, -720.35f, 387.72f, 410.87f,
    84.0f, -711.89f, 341.05f, 457.34f,
    90.0f, -700.84f, 297.13f, 501.84f,
    96.0f, -686.42f, 256.6f, 543.85f,
    102.0f, -667.23f, 220.06f, 582.84f,
    108.0f, -640.55f, 188.07f, 618.29f,
    114.0f, -600.85f, 161.63f, 649.64f,
    120.0f, -558.51f, 142.88f, 676.73f,
    126.0f, -519.47f, 128.86f, 700.46f,
    132.0f, -483.01f, 117.71f, 721.53f,
    138.0f, -448.61f, 108.47f, 740.45f,
    144.0f, -415.89f, 100.58f, 757.62f,
    150.0f, -384.62f, 93.78f, 773.26f,
    156.0f, -354.59f, 87.82f, 787.63f,
    162.0f, -325.65f, 82.56f, 800.86f,
    168.0f, -297.71f, 77.91f, 813.08f,
    174.0f, -270.67f, 73.8f, 824.39f,
    180.0f, -244.44f, 70.12f, 834.9f,
    186.0f, -218.91f, 66.81f, 844.69f,
    192.0f, -194.04f, 63.82f, 853.83f,
    210.0f, -123.12f, 56.57f, 877.77f,
    228.0f, -57.11f, 51.42f, 897.4f,
    246.0f, 4.76f, 47.74f, 913.51f,
    264.0f, 62.97f, 45.13f, 926.74f,
    282.0f, 117.67f, 43.34f, 937.48f,
    300.0f, 169.01f, 42.1f, 946.11f,
    318.0f, 217.11f, 41.14f, 952.94f,
    336.0f, 261.86f, 41.64f, 958.19f,
    354.0f, 303.07f, 47.83f, 962.06f,
    372.0f, 340.51f, 57.85f, 964.76f,
    396.0f, 383.71f, 75.17f, 966.83f,
    420.0f, 417.28f, 96.04f, 967.48f,
    456.0f, 451.39f, 132.39f, 965.17f,
    480.0f, 468.93f, 159.41f, 960.83f,
    510.0f, 484.75f, 193.35f, 952.65f,
    546.0f, 496.61f, 233.25f, 939.41f,
    582.0f, 502.68f, 271.85f, 923.19f,
    624.0f, 504.36f, 314.72f, 901.6f,
    666.0f, 501.89f, 354.62f, 878.34f,
    708.0f, 496.57f, 390.91f, 854.7f,
    744.0f, 490.75f, 418.51f, 835.26f,
    786.0f, 483.85f, 445.09f, 815.57f,
    858.0f, 473.36f, 476.83f, 790.47f,
    942.0f, 466.15f, 493.5f, 776.09f,
    970.0f, 465.6f, 494.56f, 775.1f,
    -1.0f, 465.6f, 494.56f, 775.1f
};

f32 camera_cut7_target_keys0[236] = {
    0.0f, -3.96f, 251.32f, 258.48f,
    6.0f, -4.22f, 250.68f, 258.12f,
    12.0f, -4.87f, 249.05f, 257.21f,
    18.0f, -5.88f, 246.59f, 255.81f,
    24.0f, -7.21f, 243.45f, 253.99f,
    30.0f, -8.82f, 239.78f, 251.8f,
    36.0f, -10.67f, 235.74f, 249.31f,
    42.0f, -12.73f, 231.41f, 246.58f,
    48.0f, -14.95f, 226.89f, 243.69f,
    54.0f, -17.3f, 222.25f, 240.68f,
    60.0f, -19.73f, 217.6f, 237.63f,
    66.0f, -22.24f, 212.97f, 234.59f,
    72.0f, -24.8f, 208.43f, 231.64f,
    78.0f, -27.41f, 204.06f, 228.89f,
    84.0f, -30.04f, 199.97f, 226.48f,
    90.0f, -32.68f, 196.25f, 224.28f,
    96.0f, -35.33f, 192.94f, 222.14f,
    102.0f, -37.95f, 190.0f, 220.03f,
    108.0f, -40.51f, 187.37f, 217.94f,
    114.0f, -42.97f, 185.0f, 215.86f,
    120.0f, -45.3f, 182.83f, 213.79f,
    126.0f, -47.47f, 180.82f, 211.74f,
    132.0f, -49.54f, 178.96f, 209.7f,
    138.0f, -51.51f, 177.23f, 207.66f,
    144.0f, -53.4f, 175.63f, 205.63f,
    150.0f, -55.21f, 174.15f, 203.61f,
    156.0f, -56.95f, 172.77f, 201.6f,
    162.0f, -58.63f, 171.49f, 199.59f,
    168.0f, -60.27f, 170.3f, 197.59f,
    174.0f, -61.85f, 169.18f, 195.59f,
    180.0f, -63.41f, 168.13f, 193.59f,
    186.0f, -64.94f, 167.14f, 191.6f,
    192.0f, -66.43f, 166.2f, 189.61f,
    210.0f, -70.69f, 163.73f, 183.64f,
    228.0f, -74.66f, 161.71f, 177.65f,
    246.0f, -78.35f, 160.04f, 171.63f,
    264.0f, -81.79f, 158.71f, 165.48f,
    282.0f, -84.96f, 157.62f, 159.35f,
    300.0f, -87.86f, 156.66f, 153.46f,
    318.0f, -90.46f, 155.76f, 148.0f,
    336.0f, -92.74f, 154.88f, 143.03f,
    354.0f, -94.7f, 154.04f, 138.5f,
    372.0f, -96.3f, 153.22f, 134.41f,
    396.0f, -97.75f, 152.18f, 129.57f,
    420.0f, -98.35f, 151.18f, 125.41f,
    456.0f, -98.3f, 149.83f, 120.38f,
    480.0f, -98.13f, 148.82f, 117.79f,
    510.0f, -97.63f, 147.0f, 115.4f,
    546.0f, -96.62f, 143.88f, 113.7f,
    582.0f, -95.23f, 139.95f, 113.1f,
    624.0f, -93.27f, 134.61f, 113.56f,
    666.0f, -91.06f, 128.8f, 114.96f,
    708.0f, -88.75f, 122.84f, 117.03f,
    744.0f, -86.82f, 117.92f, 119.07f,
    786.0f, -84.84f, 112.91f, 121.36f,
    858.0f, -82.28f, 106.51f, 124.67f,
    942.0f, -80.79f, 102.82f, 126.83f,
    970.0f, -80.68f, 102.56f, 126.99f,
    -1.0f, -80.68f, 102.56f, 126.99f
};

f32 camera_cut7_pos_keys1[64] = {
    0.0f, 494.45f, 43.34f, 918.46f,
    6.0f, 488.07f, 43.34f, 893.01f,
    12.0f, 462.9f, 43.34f, 841.56f,
    18.0f, 417.14f, 43.34f, 772.73f,
    24.0f, 348.95f, 43.34f, 687.72f,
    30.0f, 255.61f, 43.34f, 585.87f,
    36.0f, 187.94f, 43.34f, 516.25f,
    42.0f, 180.84f, 43.34f, 508.78f,
    48.0f, 180.47f, 43.34f, 513.0f,
    54.0f, 180.68f, 43.33f, 526.93f,
    60.0f, 181.33f, 43.25f, 571.3f,
    66.0f, 201.47f, 40.81f, 637.52f,
    72.0f, 240.94f, 36.36f, 725.3f,
    78.0f, 290.44f, 31.53f, 812.64f,
    80.0f, 306.4f, 30.67f, 845.94f,
    -1.0f, 306.4f, 30.67f, 845.94f
};

f32 camera_cut7_target_keys1[64] = {
    0.0f, -47.3f, 104.61f, 213.67f,
    6.0f, -47.3f, 104.46f, 213.89f,
    12.0f, -47.3f, 99.09f, 214.45f,
    18.0f, -47.3f, 90.58f, 215.21f,
    24.0f, -47.3f, 81.31f, 216.02f,
    30.0f, -47.3f, 73.21f, 216.73f,
    36.0f, -47.3f, 68.04f, 215.42f,
    42.0f, -47.29f, 66.45f, 215.04f,
    48.0f, -47.29f, 66.32f, 219.58f,
    54.0f, -47.29f, 66.28f, 233.22f,
    60.0f, -47.28f, 66.23f, 276.84f,
    66.0f, -47.28f, 66.19f, 321.55f,
    72.0f, -47.28f, 66.17f, 365.07f,
    78.0f, -47.28f, 66.17f, 387.26f,
    80.0f, -47.28f, 66.17f, 390.06f,
    -1.0f, -47.28f, 66.17f, 390.06f
};

f32 camera_cut4_pos_keys0[420] = {
    0.0f, 0.0f, -1296.4f, 522.2f,
    6.0f, 0.0f, -1296.4f, 522.2f,
    12.0f, 0.0f, -1296.4f, 522.2f,
    18.0f, 0.0f, -1296.4f, 522.2f,
    24.0f, 11.32f, -1285.67f, 517.7f,
    30.0f, 49.96f, -1249.03f, 502.32f,
    36.0f, 100.95f, -1200.69f, 482.03f,
    42.0f, 159.56f, -1145.12f, 458.71f,
    48.0f, 202.92f, -1104.65f, 441.99f,
    54.0f, 204.57f, -1104.77f, 442.75f,
    60.0f, 205.97f, -1104.88f, 443.39f,
    66.0f, 207.13f, -1104.97f, 443.9f,
    72.0f, 208.05f, -1105.04f, 444.29f,
    78.0f, 208.69f, -1105.09f, 444.55f,
    84.0f, 209.02f, -1105.11f, 444.66f,
    90.0f, 208.98f, -1105.11f, 444.6f,
    96.0f, 208.48f, -1105.07f, 444.34f,
    102.0f, 207.39f, -1104.98f, 443.82f,
    108.0f, 205.48f, -1104.84f, 442.98f,
    114.0f, 202.3f, -1104.6f, 441.7f,
    115.0f, 202.3f, -1104.6f, 441.7f,
    116.0f, 719.93f, -730.48f, -1008.84f,
    122.0f, 731.88f, -737.06f, -987.42f,
    128.0f, 748.53f, -744.37f, -948.82f,
    134.0f, 765.98f, -751.91f, -906.98f,
    140.0f, 783.67f, -759.57f, -863.96f,
    146.0f, 801.39f, -767.3f, -820.54f,
    152.0f, 819.03f, -775.08f, -777.12f,
    158.0f, 836.53f, -782.89f, -733.93f,
    164.0f, 853.84f, -790.73f, -691.11f,
    170.0f, 870.94f, -798.59f, -648.79f,
    176.0f, 887.81f, -806.46f, -607.04f,
    182.0f, 904.42f, -814.33f, -565.92f,
    188.0f, 920.77f, -822.21f, -525.49f,
    194.0f, 936.84f, -830.1f, -485.78f,
    200.0f, 952.62f, -837.98f, -446.84f,
    206.0f, 967.95f, -845.87f, -408.64f,
    212.0f, 981.88f, -853.75f, -370.87f,
    218.0f, 994.15f, -861.63f, -333.54f,
    224.0f, 1004.66f, -869.5f, -296.76f,
    230.0f, 1013.36f, -877.37f, -260.59f,
    236.0f, 1020.24f, -885.23f, -225.1f,
    242.0f, 1025.29f, -893.08f, -190.35f,
    248.0f, 1028.57f, -900.92f, -156.36f,
    254.0f, 1030.17f, -908.76f, -123.15f,
    260.0f, 1030.16f, -916.59f, -90.73f,
    266.0f, 1028.68f, -924.4f, -59.08f,
    272.0f, 1025.84f, -932.21f, -28.18f,
    278.0f, 1021.77f, -940.0f, 2.01f,
    284.0f, 1016.58f, -947.78f, 31.51f,
    290.0f, 1010.39f, -955.55f, 60.38f,
    296.0f, 1003.32f, -963.31f, 88.65f,
    302.0f, 995.45f, -971.05f, 116.35f,
    308.0f, 986.89f, -978.78f, 143.54f,
    314.0f, 977.71f, -986.49f, 170.25f,
    320.0f, 967.98f, -994.19f, 196.52f,
    326.0f, 957.78f, -1001.87f, 222.37f,
    332.0f, 947.17f, -1009.53f, 247.84f,
    338.0f, 936.18f, -1017.18f, 272.96f,
    344.0f, 924.87f, -1024.81f, 297.76f,
    350.0f, 913.28f, -1032.43f, 322.26f,
    356.0f, 901.44f, -1040.02f, 346.48f,
    362.0f, 889.39f, -1047.59f, 370.44f,
    368.0f, 877.15f, -1055.15f, 394.16f,
    374.0f, 864.74f, -1062.68f, 417.66f,
    380.0f, 852.18f, -1070.19f, 440.95f,
    386.0f, 838.89f, -1077.68f, 463.38f,
    392.0f, 824.51f, -1085.14f, 484.7f,
    398.0f, 809.01f, -1092.59f, 505.03f,
    404.0f, 792.33f, -1100.0f, 524.46f,
    410.0f, 774.44f, -1107.39f, 543.12f,
    416.0f, 755.3f, -1114.76f, 561.09f,
    422.0f, 734.85f, -1122.1f, 578.48f,
    428.0f, 713.07f, -1129.41f, 595.38f,
    434.0f, 689.91f, -1136.68f, 611.88f,
    440.0f, 665.31f, -1143.93f, 628.09f,
    446.0f, 639.25f, -1151.15f, 644.08f,
    452.0f, 611.66f, -1158.33f, 659.94f,
    458.0f, 582.52f, -1165.48f, 675.77f,
    464.0f, 551.77f, -1172.59f, 691.64f,
    470.0f, 519.35f, -1179.67f, 707.65f,
    476.0f, 485.24f, -1186.7f, 723.86f,
    482.0f, 449.36f, -1193.7f, 740.37f,
    488.0f, 411.68f, -1200.65f, 757.26f,
    494.0f, 373.21f, -1207.55f, 773.63f,
    500.0f, 337.23f, -1214.41f, 786.58f,
    506.0f, 303.53f, -1221.22f, 796.33f,
    512.0f, 271.56f, -1227.97f, 803.32f,
    518.0f, 240.77f, -1234.67f, 807.95f,
    524.0f, 210.57f, -1241.31f, 810.58f,
    530.0f, 180.3f, -1247.89f, 811.56f,
    536.0f, 149.31f, -1254.41f, 811.17f,
    542.0f, 116.87f, -1260.85f, 809.72f,
    548.0f, 82.25f, -1267.22f, 807.44f,
    554.0f, 44.67f, -1273.5f, 804.56f,
    560.0f, 3.31f, -1279.71f, 801.3f,
    566.0f, -42.69f, -1285.81f, 797.84f,
    572.0f, -93.06f, -1291.82f, 794.11f,
    578.0f, -135.14f, -1297.72f, 786.61f,
    584.0f, -168.41f, -1303.5f, 773.89f,
    590.0f, -196.99f, -1309.15f, 757.95f,
    596.0f, -225.31f, -1314.65f, 741.14f,
    602.0f, -258.61f, -1320.0f, 724.6f,
    608.0f, -304.01f, -1325.16f, 708.66f,
    -1.0f, -304.01f, -1325.16f, 708.66f
};

f32 camera_cut4_target_keys0[420] = {
    0.0f, 0.0f, -821.8f, 0.0f,
    6.0f, 0.0f, -821.8f, 0.0f,
    12.0f, 0.0f, -821.8f, 0.0f,
    18.0f, 0.0f, -821.8f, 0.0f,
    24.0f, 0.0f, -856.61f, 0.0f,
    30.0f, 0.0f, -975.49f, 0.0f,
    36.0f, 0.0f, -1132.35f, 0.0f,
    42.0f, 0.0f, -1312.64f, 0.0f,
    48.0f, 0.0f, -1444.3f, 0.0f,
    54.0f, 0.0f, -1444.84f, 0.0f,
    60.0f, 0.0f, -1445.29f, 0.0f,
    66.0f, 0.0f, -1445.65f, 0.0f,
    72.0f, 0.0f, -1445.93f, 0.0f,
    78.0f, 0.0f, -1446.12f, 0.0f,
    84.0f, 0.0f, -1446.2f, 0.0f,
    90.0f, 0.0f, -1446.17f, 0.0f,
    96.0f, 0.0f, -1445.98f, 0.0f,
    102.0f, 0.0f, -1445.62f, 0.0f,
    108.0f, 0.0f, -1445.03f, 0.0f,
    114.0f, 0.0f, -1444.1f, 0.0f,
    115.0f, 0.0f, -1444.1f, 0.0f,
    116.0f, 0.0f, -1148.13f, 0.0f,
    122.0f, 0.0f, -1149.69f, 0.0f,
    128.0f, 0.0f, -1151.24f, 0.0f,
    134.0f, 0.0f, -1152.79f, 0.0f,
    140.0f, 0.0f, -1154.34f, 0.0f,
    146.0f, 0.0f, -1155.9f, 0.0f,
    152.0f, 0.0f, -1157.45f, 0.0f,
    158.0f, 0.0f, -1159.0f, 0.0f,
    164.0f, 0.0f, -1160.55f, 0.0f,
    170.0f, 0.0f, -1162.1f, 0.0f,
    176.0f, 0.0f, -1163.66f, 0.0f,
    182.0f, 0.0f, -1165.21f, 0.0f,
    188.0f, 0.0f, -1166.76f, 0.0f,
    194.0f, 0.0f, -1168.31f, 0.0f,
    200.0f, 0.0f, -1169.87f, 0.0f,
    206.0f, 0.0f, -1171.42f, 0.0f,
    212.0f, 0.0f, -1172.97f, 0.0f,
    218.0f, 0.0f, -1174.52f, 0.0f,
    224.0f, 0.0f, -1176.07f, 0.0f,
    230.0f, 0.0f, -1177.63f, 0.0f,
    236.0f, 0.0f, -1179.18f, 0.0f,
    242.0f, 0.0f, -1180.73f, 0.0f,
    248.0f, 0.0f, -1182.28f, 0.0f,
    254.0f, 0.0f, -1183.84f, 0.0f,
    260.0f, 0.0f, -1185.39f, 0.0f,
    266.0f, 0.0f, -1186.94f, 0.0f,
    272.0f, 0.0f, -1188.49f, 0.0f,
    278.0f, 0.0f, -1190.04f, 0.0f,
    284.0f, 0.0f, -1191.6f, 0.0f,
    290.0f, 0.0f, -1193.15f, 0.0f,
    296.0f, 0.0f, -1194.7f, 0.0f,
    302.0f, 0.0f, -1196.25f, 0.0f,
    308.0f, 0.0f, -1197.81f, 0.0f,
    314.0f, 0.0f, -1199.36f, 0.0f,
    320.0f, 0.0f, -1200.91f, 0.0f,
    326.0f, 0.0f, -1202.46f, 0.0f,
    332.0f, 0.0f, -1204.02f, 0.0f,
    338.0f, 0.0f, -1205.57f, 0.0f,
    344.0f, 0.0f, -1207.12f, 0.0f,
    350.0f, 0.0f, -1208.67f, 0.0f,
    356.0f, 0.0f, -1210.22f, 0.0f,
    362.0f, 0.0f, -1211.78f, 0.0f,
    368.0f, 0.0f, -1213.33f, 0.0f,
    374.0f, 0.0f, -1214.88f, 0.0f,
    380.0f, 0.0f, -1216.43f, 0.0f,
    386.0f, 0.0f, -1217.99f, 0.0f,
    392.0f, 0.0f, -1219.54f, 0.0f,
    398.0f, 0.0f, -1221.09f, 0.0f,
    404.0f, 0.0f, -1222.64f, 0.0f,
    410.0f, 0.0f, -1224.19f, 0.0f,
    416.0f, 0.0f, -1225.75f, 0.0f,
    422.0f, 0.0f, -1227.3f, 0.0f,
    428.0f, 0.0f, -1228.85f, 0.0f,
    434.0f, 0.0f, -1230.4f, 0.0f,
    440.0f, 0.0f, -1231.96f, 0.0f,
    446.0f, 0.0f, -1233.51f, 0.0f,
    452.0f, 0.0f, -1235.06f, 0.0f,
    458.0f, 0.0f, -1236.61f, 0.0f,
    464.0f, 0.0f, -1238.16f, 0.0f,
    470.0f, 0.0f, -1239.72f, 0.0f,
    476.0f, 0.0f, -1241.27f, 0.0f,
    482.0f, 0.0f, -1242.82f, 0.0f,
    488.0f, 0.0f, -1244.37f, 0.0f,
    494.0f, 0.0f, -1245.93f, 0.0f,
    500.0f, 0.0f, -1247.48f, 0.0f,
    506.0f, 0.0f, -1249.03f, 0.0f,
    512.0f, 0.0f, -1250.58f, 0.0f,
    518.0f, 0.0f, -1252.13f, 0.0f,
    524.0f, 0.0f, -1253.69f, 0.0f,
    530.0f, 0.0f, -1255.24f, 0.0f,
    536.0f, 0.0f, -1256.79f, 0.0f,
    542.0f, 0.0f, -1258.34f, 0.0f,
    548.0f, 0.0f, -1259.9f, 0.0f,
    554.0f, 0.0f, -1261.45f, 0.0f,
    560.0f, 0.0f, -1263.0f, 0.0f,
    566.0f, 0.0f, -1264.55f, 0.0f,
    572.0f, 0.0f, -1266.1f, 0.0f,
    578.0f, 0.0f, -1267.66f, 0.0f,
    584.0f, 0.0f, -1269.21f, 0.0f,
    590.0f, 0.0f, -1270.76f, 0.0f,
    596.0f, 0.0f, -1272.31f, 0.0f,
    602.0f, 0.0f, -1273.87f, 0.0f,
    608.0f, 0.0f, -1275.42f, 0.0f,
    -1.0f, 0.0f, -1275.42f, 0.0f
};

f32 camera_cut4_pos_keys1[268] = {
    0.0f, 202.3f, -1104.6f, 441.7f,
    4.0f, 191.62f, -1122.58f, 419.26f,
    8.0f, 181.32f, -1139.94f, 397.39f,
    12.0f, 171.55f, -1156.42f, 376.29f,
    16.0f, 162.89f, -1171.06f, 356.84f,
    20.0f, 160.21f, -1175.68f, 347.24f,
    24.0f, 160.23f, -1175.56f, 343.73f,
    28.0f, 160.26f, -1175.42f, 340.77f,
    32.0f, 160.28f, -1175.27f, 338.2f,
    36.0f, 160.31f, -1175.13f, 335.98f,
    40.0f, 160.33f, -1175.01f, 334.11f,
    44.0f, 160.34f, -1174.91f, 332.62f,
    48.0f, 160.36f, -1174.83f, 331.54f,
    52.0f, 160.36f, -1174.78f, 330.94f,
    56.0f, 160.37f, -1174.77f, 330.91f,
    60.0f, 160.36f, -1174.8f, 331.57f,
    64.0f, 160.35f, -1174.89f, 333.13f,
    68.0f, 160.32f, -1175.04f, 335.97f,
    72.0f, 160.28f, -1175.28f, 340.79f,
    76.0f, 160.22f, -1175.65f, 349.57f,
    80.0f, 177.09f, -1149.71f, 469.69f,
    84.0f, 198.07f, -1113.46f, 705.81f,
    88.0f, 200.85f, -1138.49f, 875.93f,
    92.0f, 201.85f, -1108.34f, 902.05f,
    96.0f, 203.33f, -1125.97f, 917.09f,
    100.0f, 205.05f, -1117.16f, 927.31f,
    104.0f, 206.86f, -1129.61f, 934.56f,
    108.0f, 208.66f, -1109.67f, 939.67f,
    112.0f, 210.4f, -1151.57f, 943.1f,
    116.0f, 212.02f, -1155.58f, 945.11f,
    120.0f, 213.47f, -1165.01f, 945.88f,
    124.0f, 214.73f, -1162.92f, 945.49f,
    128.0f, 215.73f, -1157.15f, 943.98f,
    132.0f, 216.46f, -1184.47f, 941.36f,
    136.0f, 216.86f, -1198.4f, 937.57f,
    140.0f, 216.9f, -1182.99f, 932.51f,
    144.0f, 216.5f, -1209.29f, 926.81f,
    148.0f, 215.63f, -1202.69f, 921.17f,
    152.0f, 214.22f, -1214.24f, 915.55f,
    156.0f, 212.2f, -1209.23f, 909.93f,
    160.0f, 209.49f, -1233.17f, 904.24f,
    164.0f, 205.98f, -1221.52f, 898.44f,
    168.0f, 201.53f, -1263.06f, 892.46f,
    172.0f, 195.95f, -1225.5f, 886.22f,
    176.0f, 188.96f, -1269.89f, 879.61f,
    180.0f, 180.16f, -1256.53f, 872.5f,
    184.0f, 168.88f, -1298.08f, 864.66f,
    188.0f, 153.91f, -1276.76f, 855.73f,
    192.0f, 132.49f, -1292.22f, 845.02f,
    196.0f, 92.13f, -1307.22f, 830.83f,
    200.0f, 34.94f, -1327.9f, 813.04f,
    204.0f, -27.51f, -1347.96f, 792.43f,
    208.0f, -88.19f, -1361.12f, 769.46f,
    212.0f, -139.62f, -1362.99f, 745.11f,
    216.0f, -172.35f, -1361.21f, 723.38f,
    220.0f, -196.68f, -1357.71f, 704.72f,
    224.0f, -216.34f, -1352.82f, 688.89f,
    228.0f, -232.82f, -1346.84f, 675.67f,
    232.0f, -246.9f, -1340.1f, 664.82f,
    236.0f, -259.03f, -1332.91f, 656.1f,
    240.0f, -269.48f, -1325.59f, 649.3f,
    244.0f, -278.42f, -1318.44f, 644.17f,
    248.0f, -285.94f, -1311.8f, 640.48f,
    252.0f, -292.07f, -1305.96f, 637.99f,
    256.0f, -296.78f, -1301.25f, 636.49f,
    260.0f, -299.99f, -1297.98f, 635.74f,
    -1.0f, -299.99f, -1297.98f, 635.74f
};

f32 camera_cut4_target_keys1[268] = {
    0.0f, 0.0f, -1444.1f, 0.0f,
    4.0f, 0.0f, -1441.59f, 0.0f,
    8.0f, 0.01f, -1438.3f, 0.01f,
    12.0f, 0.03f, -1435.08f, 0.02f,
    16.0f, 0.05f, -1431.89f, 0.04f,
    20.0f, 0.08f, -1428.74f, 0.06f,
    24.0f, 0.11f, -1425.6f, 0.08f,
    28.0f, 0.14f, -1422.47f, 0.1f,
    32.0f, 0.17f, -1419.34f, 0.13f,
    36.0f, 0.21f, -1416.19f, 0.15f,
    40.0f, 0.25f, -1413.01f, 0.18f,
    44.0f, 0.28f, -1409.79f, 0.2f,
    48.0f, 0.31f, -1406.52f, 0.23f,
    52.0f, 0.35f, -1403.17f, 0.25f,
    56.0f, 0.38f, -1399.74f, 0.27f,
    60.0f, 0.4f, -1396.19f, 0.29f,
    64.0f, 0.42f, -1392.5f, 0.31f,
    68.0f, 0.44f, -1388.64f, 0.32f,
    72.0f, 0.45f, -1384.54f, 0.33f,
    76.0f, 0.45f, -1380.15f, 0.33f,
    80.0f, 0.42f, -1393.86f, 0.24f,
    84.0f, 0.34f, -1430.96f, 0.07f,
    88.0f, 0.21f, -1477.61f, -0.08f,
    92.0f, 0.07f, -1441.19f, -0.09f,
    96.0f, -0.07f, -1470.61f, 0.11f,
    100.0f, -0.23f, -1428.07f, 0.29f,
    104.0f, -0.4f, -1454.6f, 0.4f,
    108.0f, -0.58f, -1423.68f, 0.46f,
    112.0f, -0.77f, -1469.2f, 0.48f,
    116.0f, -0.97f, -1446.5f, 0.47f,
    120.0f, -1.18f, -1468.46f, 0.44f,
    124.0f, -1.38f, -1446.71f, 0.4f,
    128.0f, -1.59f, -1450.36f, 0.35f,
    132.0f, -1.8f, -1439.28f, 0.31f,
    136.0f, -2.01f, -1483.19f, 0.28f,
    140.0f, -2.21f, -1440.52f, 0.26f,
    144.0f, -2.41f, -1462.82f, 0.28f,
    148.0f, -2.6f, -1437.47f, 0.33f,
    152.0f, -2.78f, -1464.84f, 0.43f,
    156.0f, -2.95f, -1437.71f, 0.59f,
    160.0f, -3.11f, -1455.02f, 0.81f,
    164.0f, -3.26f, -1438.28f, 1.12f,
    168.0f, -3.38f, -1464.2f, 1.53f,
    172.0f, -3.49f, -1428.13f, 2.06f,
    176.0f, -3.58f, -1447.3f, 2.73f,
    180.0f, -3.65f, -1432.12f, 3.57f,
    184.0f, -3.7f, -1452.91f, 4.61f,
    188.0f, -3.72f, -1428.85f, 5.91f,
    192.0f, -3.71f, -1418.46f, 7.53f,
    196.0f, -3.65f, -1390.83f, 9.93f,
    200.0f, -3.52f, -1328.0f, 13.5f,
    204.0f, -3.33f, -1238.4f, 18.19f,
    208.0f, -3.09f, -1132.35f, 23.93f,
    212.0f, -2.8f, -1020.7f, 30.63f,
    216.0f, -2.48f, -915.83f, 38.18f,
    220.0f, -2.13f, -819.26f, 46.42f,
    224.0f, -1.77f, -729.87f, 55.18f,
    228.0f, -1.39f, -647.09f, 64.26f,
    232.0f, -1.02f, -570.65f, 73.44f,
    236.0f, -0.65f, -500.52f, 82.46f,
    240.0f, -0.31f, -436.81f, 91.07f,
    244.0f, 0.01f, -379.8f, 99.03f,
    248.0f, 0.3f, -329.92f, 106.06f,
    252.0f, 0.54f, -287.76f, 111.95f,
    256.0f, 0.73f, -254.14f, 116.49f,
    260.0f, 0.86f, -230.12f, 119.49f,
    -1.0f, 0.86f, -230.12f, 119.49f
};

Vec camera_shoulder_eye = {0.0f, 0.0f, 320.0f};

Vec camera_shoulder_look = {0.0f, 0.0f, -1000.0f};

CamLobbyRange camera_lobby_range_default = {15.0f, 200.0f, 120.0f, 440.0f};

CamLobbyRange camera_lobby_range_kind2 = {-150.0f, 80.0f, 250.0f, 750.0f};

CamLobbyRange camera_lobby_range_kind1 = {15.0f, 190.0f, 120.0f, 440.0f};

f32 camera_lobby_room_distance[9] = {
    490.0f, 352.0f, 480.0f, 747.0f, 412.0f, 412.0f, 412.0f, 642.0f,
    600.0f
};

/* Sends the lobby camera to `npc` with no look point. */
extern "C" void camera_lobby_npc_set(_LB_NPC* npc)
{
    camera_lobby_goal_set(npc, NULL, NULL, 0);
}

/* Disarms the current camera work's lobby goal. */
extern "C" void camera_lobby_disarm(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    work->lobby.goal.armed = 0;
}

/* Stores the lobby goal's talk lock. */
extern "C" void camera_talk_lock_set(u8 value)
{
    ((CamWork*)camera_work_get())->lobby.goal.talk_lock = value;
}

/* Reads the lobby goal's step. */
extern "C" u8 camera_mode_cur_get(void)
{
    return ((CamWork*)camera_work_get())->lobby.goal.step;
}

/* Sends the lobby camera home. */
extern "C" void camera_lobby_menu_enter(void)
{
    camera_lobby_npc_set(NULL);
}

/* Disarms the lobby goal. */
extern "C" void camera_lobby_goal_clear(void)
{
    camera_lobby_disarm();
}

/* Stores the lobby goal's manual flag. */
extern "C" void camera_lobby_manual_set(u8 value)
{
    ((CamWork*)camera_work_get())->lobby.goal.manual = value;
}

/* Sends the lobby camera to the fixed view `index` of the lobby view table. */
extern "C" void camera_lobby_view_set(u8 index, u8 snap)
{
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 look;
    Vec* view;

    view = camera_lobby_views[index];
    vec_to_mh_vec3(&pos, &view[0]);
    vec_to_mh_vec3(&look, &view[1]);
    camera_lobby_goal_set(NULL, &look, &pos, snap);
}

/* Disarms the lobby goal. */
extern "C" void camera_lobby_goal_release(void)
{
    camera_lobby_disarm();
}

/* Enters the lobby: resets the lobby g3d camera and puts the lobby camera under manual control. */
extern "C" void camera_lobby_enter(void)
{
    nw4r::g3d::Camera cam;
    s32 handle;

    camera_work_get();
    handle = scene_camera_get(5);
    word_copy_return_dst(&cam, &handle);
    word_read((s32*)&cam);
    camera_lobby_goal_set(NULL, NULL, NULL, 1);
}

/* Leaves the lobby: resets the area and lobby g3d cameras and sends the lobby camera back to its NPC. */
extern "C" void camera_lobby_leave(void)
{
    CamWork* work;
    nw4r::g3d::Camera area_cam;
    nw4r::g3d::Camera lobby_cam;
    s32 area_handle;
    s32 lobby_handle;

    work = (CamWork*)camera_work_get();
    area_handle = scene_camera_get(4);
    word_copy_return_dst(&area_cam, &area_handle);
    word_read((s32*)&area_cam);
    lobby_handle = scene_camera_get(5);
    word_copy_return_dst(&lobby_cam, &lobby_handle);
    word_read((s32*)&lobby_cam);
    camera_lobby_goal_set(work->lobby.goal.npc, NULL, NULL, 1);
}

/* Fits the lobby g3d camera's viewport to the lobby screen window and sets its perspective. */
extern "C" void camera_lobby_viewport_fit(void)
{
    nw4r::g3d::Camera cam;
    s32 handle;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
    f32 aspect;

    camera_work_get();
    handle = scene_camera_get(5);
    word_copy_return_dst(&cam, &handle);
    word_read((s32*)&cam);
    lb_screen_rect_get(&x, &y, &w, &h);
    aspect = (f32)w / (f32)h;
    y *= 0.93333334f;
    h *= 0.93333334f;
    x = (f32)x * (1.0f / hud_screen_width_get());
    w = (f32)w * (1.0f / hud_screen_width_get());
    camera_set_viewport(&cam, x, y, w, h);
    cam.SetPerspective(30.0f, aspect, 5.0f, 500000.0f);
}

/* Copies the area g3d camera's viewport to the lobby g3d camera and sets its perspective. */
extern "C" void camera_lobby_viewport_copy(void)
{
    f32 viewport[6]; /* x, y, width, height, near, far */
    nw4r::g3d::Camera area_cam;
    nw4r::g3d::Camera lobby_cam;
    s32 area_handle;
    s32 lobby_handle;

    camera_work_get();
    area_handle = scene_camera_get(4);
    word_copy_return_dst(&area_cam, &area_handle);
    lobby_handle = scene_camera_get(5);
    word_copy_return_dst(&lobby_cam, &lobby_handle);
    camera_get_viewport(&area_cam, &viewport[0], &viewport[1], &viewport[2], &viewport[3], &viewport[4], &viewport[5]);
    camera_set_viewport(&lobby_cam, viewport[0], viewport[1], viewport[2], viewport[3]);
    lobby_cam.SetPerspective(camera_fovy_get(), screen_aspect_get(), 5.0f, 500000.0f);
}

/* Resets the event camera: its view, its request and its four path vectors. */
extern "C" void camera_event_reset(CamWork* work)
{
    CamEvent* cam = &work->event;

    cam->pos = VEC3(0.0f, 30.0f, 50.0f);
    cam->target = VEC3(0.0f, 0.0f, 0.0f);
    cam->roll = 0.0f;
    cam->fovy = 55.0f;
    camera_scene_posture_init(3, 2);
    camera_view_apply(3, &cam->pos, &cam->target, cam->fovy, cam->roll);
    cam->mode = 0;
    cam->result = 0;
    cam->enemy = NULL;
    cam->active = 0;
    cam->flags = 0;
    cam->sub_step = 0;
    cam->step = 0;
    cam->timer_max = 0;
    cam->timer = 0;
    setVector3(&cam->pos_keys[0], 0.0f, 0.0f, 0.0f);
    setVector3(&cam->pos_keys[1], 0.0f, 0.0f, 0.0f);
    setVector3(&cam->target_keys[0], 0.0f, 0.0f, 0.0f);
    setVector3(&cam->target_keys[1], 0.0f, 0.0f, 0.0f);
    cam->talk_step = 0;
}

/* Sets one camera-slot bit: with `set` == 1 the bit for `slot` is raised, otherwise bit 7 is. */
extern "C" void camera_slot_bit_set(u8 slot, u8 set)
{
    CamWork* work = (CamWork*)camera_work_get();

    if (set == 1)
        work->slot_bits |= 1 << slot;
    else
        work->slot_bits |= 0x80;
}

/* Whether the indexed camera-slot bit is set. */
extern "C" bool camera_slot_bit_ck(CamWork* work, u8 slot)
{
    return (work->slot_bits & (1 << slot)) != 0;
}

/* Whether every server slot the camera-slot bits name is ready: the count of flagged slots not in state 4
 * equals the occupied slot count. */
extern "C" u32 camera_slots_ready_ck(CamWork* work)
{
    SysQuestMove* quest;
    s8 count;
    u8 bits;
    u8 i;

    count = 0;
    quest = (SysQuestMove*)get_move_work_adrs(0);
    if (quest == NULL)
        return 0;
    if (isServerSelectState() == 0)
        return 0;
    if (isReadyCountOne() == 0)
        return 0;
    bits = work->slot_bits;
    for (i = 0; i < 4; i++) {
        if ((bits & (1 << i)) != 0 && quest->slot_state_0x22DD[i] != 4)
            count++;
    }
    return countOccupiedServerSlots() == count;
}

/* Whether the high camera-slot bit is set. */
extern "C" bool camera_slot_all_ck(CamWork* work)
{
    return (work->slot_bits & 0x80) != 0;
}

/* Runs the event camera for one frame: the talk handshake of the lobby event demo, then the requested event
 * mode's script or demo-camera keys. */
extern "C" void camera_event_update(CamWork* work)
{
    CamEvent* cam = &work->event;
    _PLW* player;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    switch (cam->talk_step) {
    case 0:
        if ((u32)pl_id_bit_ck(player, 24) == 1) {
            if (event_demo_ck() == 1) {
                if (lb_server_ready_ck() == 1) {
                    if (camera_slot_bit_ck(work, player->chunk_ofs) == 0) {
                        lb_sub1a_send(player->chunk_ofs, 1);
                        cam->talk_step++;
                    }
                } else if (lb_server_leave_ck() == 1) {
                    camera_talk_reset();
                    fade_set(0, 2);
                }
            } else if (get_now_mapno() != 21 && (cam->flags & 8) == 0) {
                camera_talk_reset();
            }
        }
        break;
    case 1:
        if (camera_slots_ready_ck(work) == 1) {
            lb_sub1a_send(player->chunk_ofs, 2);
            cam->talk_step++;
        }
    case 2:
        if (camera_slot_all_ck(work) == 1) {
            camera_talk_reset();
            fade_set(0, 2);
        }
        break;
    }
    switch (cam->step) {
    case 0:
        if (work->mode_req == 0) {
            cam->active = 0;
            break;
        }
        cam->mode = work->mode_req;
        cam->enemy = work->mode_enemy;
        cam->step++;
        cam->sub_step = 0;
        cam->interp = 1;
        cam->pos_space = 4;
        cam->target_space = 4;
    case 1: {
        s32 result;

        work->mode_req = 0;
        if ((u32)camera_event_scripts[cam->mode] == 0xFFFFFFFF)
            result = camera_event_dcm_run(work, cam);
        else
            result = camera_event_script_run(work, cam);
        if (result <= 0) {
            cam->active = 1;
            if (result == 0)
                cam->result = 1;
            else
                cam->result = -1;
            break;
        }
        cam->step++;
    }
    case 2:
        cam->step = 0;
        cam->sub_step = 0;
        cam->mode = 0;
        cam->result = 0;
        cam->enemy = NULL;
        cam->flags = 0;
        cam->slot = 0;
        cam->active = 0;
        cam->talk_step = 0;
        break;
    }
    camera_view_apply(3, &cam->pos, &cam->target, cam->fovy, cam->roll);
}

/* Clears the event camera's request state. */
extern "C" void camera_talk_reset(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    work->event.step = 0;
    work->event.sub_step = 0;
    work->event.mode = 0;
    work->event.result = 0;
    work->event.enemy = NULL;
    work->event.flags = 0;
    work->event.slot = 0;
    work->event.talk_step = 0;
}

/* Posts the event mode `kind` for `enemy` (or none) unless the quest locks the camera or the monster is out
 * of the area; mode 12 starts with the 0x10 event flag. */
extern "C" void camera_mode_req(u8 kind, struct _ENEMY_WORK* enemy)
{
    CamWork* work = (CamWork*)camera_work_get();
    SysQuestMove* quest = (SysQuestMove*)get_move_work_adrs(0);

    if ((quest == NULL || quest->menu_lock_0x112 != 1) && (enemy == NULL || em_area_ck(enemy) != 0)) {
        work->event.step = 0;
        work->event.sub_step = 0;
        work->mode_req = kind;
        work->mode_enemy = enemy;
        work->event.frames = 0;
        work->event.active = 1;
        work->event.talk_step = 0;
        if (kind == 12)
            work->event.flags = 16;
        else
            work->event.flags = 0;
    }
}

/* Starts the kill cut on `enemy`: the monster's kind picks the event mode (the one kind with two shots picks by
 * its action state). */
extern "C" void camera_kill_cut_start(u8 id, struct _ENEMY_WORK* enemy)
{
    CamWork* work;
    SysQuestMove* quest;
    s16 frames;
    u8 mode;

    work = (CamWork*)camera_work_get();
    quest = (SysQuestMove*)get_move_work_adrs(0);
    frames = 0;
    if ((work->event.flags & 0x20) == 0 && quest_move_sub_state_ck() == 0 &&
        (quest == NULL || quest->menu_lock_0x112 != 1)) {
        system_copy_filter_request();
        if ((s32)enemy->team == 24) {
            if (em024_action11_state5_ck(enemy) == 0) {
                mode = 66;
                frames = 119;
            } else {
                mode = 65;
            }
        } else {
            mode = camera_kill_cut_mode[enemy->team];
            if (mode == 0xFF)
                return;
        }
        work->event.step = 0;
        work->event.sub_step = 0;
        work->mode_req = mode;
        work->mode_enemy = enemy;
        work->event.flags = 2;
        work->event.frames = frames;
        work->event.talk_step = 0;
    }
}

/* Requests event mode 2 with a 40 in the event flags. */
extern "C" void camera_mode2_req(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    camera_mode_req(2, 0);
    work->event.flags = 40;
}

/* Requests event mode 3 with an 8 in the event flags. */
extern "C" void camera_mode3_req(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    camera_mode_req(3, 0);
    work->event.flags = 8;
}

/* Requests the map's own event mode for the arena kinds when the player is not in a motion input. */
extern "C" void camera_arena_mode_req(void)
{
    u8 area;
    u8 mode;

    area = get_now_areano();
    if (Pl_motion_input_ck(0) != 1) {
        switch (stage_map_kind_get(get_now_mapno())) {
        case 6:
            if (area == 1)
                mode = 7;
            else
                mode = 8;
            break;
        case 7:
            mode = 9;
            break;
        case 8:
            mode = 10;
            break;
        case 11:
            mode = 11;
            break;
        case 9:
            if (area == 1)
                mode = 11;
            else
                mode = 10;
            break;
        default:
            return;
        }
        camera_mode_req(mode, NULL);
    }
}

/* Requests event mode 12 with the caller's argument. */
extern "C" void camera_mode12_set(struct _ENEMY_WORK* enemy)
{
    camera_mode_req(12, enemy);
}

/* Requests event mode 17. */
extern "C" void camera_lobby_mode_req(void)
{
    camera_mode_req(17, 0);
}

/* Requests `mode` with an 8 in the event flags. */
extern "C" void camera_demo_event_set(u8 mode, struct _ENEMY_WORK* enemy)
{
    CamWork* work = (CamWork*)camera_work_get();

    camera_mode_req(mode, enemy);
    work->event.flags = 8;
}

/* Requests event mode `base + 17`. */
extern "C" void camera_lobby_mode_offset_req(u32 base, struct _ENEMY_WORK* enemy)
{
    camera_mode_req((u8)(base + 17), enemy);
}

/* Returns the event camera's frame, one lower when `full` is set. */
extern "C" s16 camera_frame_get(u8 full)
{
    CamWork* work = (CamWork*)camera_work_get();

    if (full == 0)
        return work->event.timer;
    return (s16)(work->event.timer - 1);
}

/* Returns the event camera's script length. */
extern "C" s16 camera_event_length_get(void)
{
    return ((CamWork*)camera_work_get())->event.length;
}

/* Resets the event request and requests `mode`, but only while the event camera is active. */
extern "C" void camera_event_set(u8 mode, struct _ENEMY_WORK* enemy)
{
    if (camera_work_ck()) {
        camera_talk_reset();
        camera_mode_req(mode, enemy);
    }
}

/* Runs the event camera's script: on the first step it starts the script from the current view, then it steps
 * the interpreter until the script ends. */
extern "C" s32 camera_event_script_run(CamWork* work, CamEvent* cam)
{
    s32 result;

    switch (cam->sub_step) {
    case 0:
        cam->sub_step++;
        cam->mark = cam->script = (CamScriptOp*)camera_event_scripts[cam->mode];
        cam->pos = *(&get_camera_pos());
        cam->target = *(&get_camera_target_pos());
        cam->roll = camera_roll_get();
        cam->fovy = camera_fovy_get();
        cam->pos_keys[0] = cam->pos;
        cam->target_keys[0] = cam->target;
        cam->roll_start = (s16)(10430.378f * cam->roll);
        cam->fovy_start = (s16)(10430.378f * cam->fovy);
        cam->field_0xFC = 0;
        cam->field_0xF8 = 0.0f;
        cam->timer_max = -1;
        cam->timer = -1;
    case 1:
        result = camera_event_script_step(work, cam);
        if (result <= 0)
            break;
        cam->sub_step++;
    case 2:
        return 1;
    }
    return result;
}

/* The event camera's script interpreter: runs the script words until a wait, the end or an interrupt; 1 when
 * the script ended or was interrupted, 0 while it waits, -1 when it asks to hold. */
extern "C" s32 camera_event_script_step(CamWork* work, CamEvent* cam)
{
    CamScriptOp* next;
    s32 run;
    CamScriptOp* op;
    CamScriptOp* word;
    s32 result;

    cam->flags &= ~1;
    next = cam->script;
    run = 1;
    do {
        word = next;
        op = next;
        next = (CamScriptOp*)((u32*)next + op->size);
        switch (op->opcode) {
        case 0:
            cam->interp = (u8)op->bytes.arg;
            break;
        case 1:
            cam->pos_space = (u8)op->bytes.arg;
            cam->pos_arg = op->bytes.low;
            break;
        case 2:
            camera_script_pos_read(&cam->pos_keys[op->bytes.arg], cam, word);
            break;
        case 3:
            cam->target_space = (u8)op->bytes.arg;
            cam->target_arg = op->bytes.low;
            break;
        case 4:
            camera_script_target_read(&cam->target_keys[op->bytes.arg], cam, word);
            break;
        case 5:
            cam->field_0x89 = (u8)op->bytes.arg;
            break;
        case 6:
            cam->field_0x98 = op->value;
            break;
        case 7:
            cam->field_0xA0 = op->value;
            break;
        case 8:
            cam->field_0x9C = op->value;
            break;
        case 9:
            cam->field_0xA4 = op->value;
            break;
        case 10:
            cam->field_0x90 = 0.0625f * (f32)word->data[0];
            break;
        case 11:
            cam->field_0x94 = 0.0625f * (f32)word->data[0];
            break;
        case 12:
            cam->roll_start = op->value;
            break;
        case 13:
            cam->roll_end = op->value;
            break;
        case 14:
            cam->fovy_start = op->value;
            break;
        case 15:
            cam->fovy_end = op->value;
            break;
        case 16:
            cam->timer = cam->timer_max = op->value;
            break;
        case 17:
            cam->field_0xB8 = op->value;
            break;
        case 18:
            cam->field_0xBC = op->value;
            break;
        case 19:
            cam->field_0xC0 = op->value;
            break;
        case 20:
            cam->field_0xC2 = op->value;
            break;
        case 21:
            cam->field_0xC4 = op->value;
            break;
        case 22:
            cam->field_0xC8 = op->value;
            break;
        case 23:
            cam->field_0xCC = op->value;
            break;
        case 24:
            cam->field_0xCE = op->value;
            break;
        case 25:
            cam->field_0xD0 = op->value;
            break;
        case 26:
            cam->field_0xD4 = op->value;
            break;
        case 27:
            cam->field_0xD8 = op->value;
            break;
        case 28:
            cam->field_0xDC = op->value;
            break;
        case 29:
            cam->field_0xE0 = op->value;
            break;
        case 30:
            cam->field_0xE4 = op->value;
            break;
        case 31:
            cam->field_0xE8 = op->value;
            break;
        case 32:
            cam->field_0xEC = op->value;
            break;
        case 33:
            cam->field_0xF0[op->bytes.arg] = op->bytes.low;
            break;
        case 34:
            camera_event_channel_latch(cam, op->bytes.arg);
            break;
        case 35:
            cam->field_0xFC = (op->value >> 14) & 3;
            cam->field_0xF8 = 0.0009765625f * (f32)(op->value & 0x3FFF);
            break;
        case 36:
            cam->timer = cam->timer_max = op->value;
            cam->loop = next;
            break;
        case 37:
            if (op->bytes.arg != 0)
                camera_event_path_step(work, cam);
            cam->timer--;
            if (cam->timer_max <= 0 || cam->timer >= 0) {
                next = cam->loop;
                run = 0;
                result = 0;
            } else {
                cam->pos_keys[0] = cam->pos;
                cam->target_keys[0] = cam->target;
                cam->field_0x98 = cam->field_0xA0;
                cam->field_0x9C = cam->field_0xA4;
                cam->roll_start = cam->roll_end;
                cam->fovy_start = cam->fovy_end;
                cam->field_0xBC = 0;
                cam->field_0xC8 = 0;
                cam->field_0xD4 = 0;
                cam->field_0xE4 = 0;
                cam->field_0xC0 = cam->field_0xC2;
                cam->field_0xCC = cam->field_0xCE;
                cam->field_0xD8 = cam->field_0xDC;
                cam->field_0xE8 = cam->field_0xEC;
                cam->field_0xFC = 0;
                cam->field_0xF8 = 0.0f;
                cam->timer = -1;
                cam->timer_max = -1;
            }
            break;
        case 38:
            camera_event_path_step(work, cam);
            if (op->bytes.arg != 0) {
                next = cam->loop;
                run = 0;
                result = 0;
            }
            break;
        case 41:
            cam->flags |= 4;
            break;
        case 43:
            cam->mark = next;
            break;
        case 42:
            if (cam->mark != NULL)
                next = cam->mark;
            break;
        case 39:
        default:
            return 1;
        case 40:
            run = 0;
            result = -1;
            break;
        }
        if ((cam->flags & 1) != 0)
            return 1;
        cam->script = next;
    } while (run != 0);
    return result;
}

/* Reads a script point into `out`: the three 1/4096 coordinates, placed in the frame `pos_space` names (the
 * player's turned frame, the player's position, or the monster's). */
extern "C" void camera_script_pos_read(nw4r::math::VEC3* out, CamEvent* cam, CamScriptOp* op)
{
    _PLW* player;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    out->x = 0.00024414062f * (f32)op->data[0];
    out->y = 0.00024414062f * (f32)op->data[1];
    out->z = 0.00024414062f * (f32)op->data[2];
    switch (cam->pos_space) {
    case 0:
        rotVecY(out, player->field_0x058);
        *out = *(&(*out + player->vec_0x03C));
        break;
    case 1:
        *out = *(&(*out + player->vec_0x03C));
        break;
    case 3: {
        u32 angle;

        angle = 0;
        nw4r::math::VEC3 base(0.0f, 0.0f, 0.0f);
        camera_event_enemy_get(cam, &angle, &base);
        rotVecY(out, angle);
        *out = *(&(*out + base));
        break;
    }
    }
}

/* Reads a script look point into `out`, placed in the frame `target_space` names. */
extern "C" void camera_script_target_read(nw4r::math::VEC3* out, CamEvent* cam, CamScriptOp* op)
{
    _PLW* player;

    player = (_PLW*)get_move_work_adrs(2);
    player = &player[(s8)my_player_no()];
    out->x = 0.00024414062f * (f32)op->data[0];
    out->y = 0.00024414062f * (f32)op->data[1];
    out->z = 0.00024414062f * (f32)op->data[2];
    switch (cam->target_space) {
    case 0:
        rotVecY(out, player->field_0x058);
        *out = *(&(*out + player->vec_0x03C));
        break;
    case 1:
        *out = *(&(*out + player->vec_0x03C));
        break;
    case 3: {
        u32 angle;

        angle = 0;
        nw4r::math::VEC3 base(0.0f, 0.0f, 0.0f);
        camera_event_enemy_get(cam, &angle, &base);
        rotVecY(out, angle);
        if (camera_event_enemy_mode2_ck(cam) == 1) {
            out->x = base.x;
            out->y = base.y - out->y;
            out->z = base.z;
        } else if (camera_event_enemy_mode1_ck(cam) == 1) {
            *out = base;
        } else {
            *out = *(&(*out + base));
        }
        break;
    }
    }
}

/* Latches the end value of every event-camera channel `mask` selects into its start value. */
extern "C" void camera_event_channel_latch(CamEvent* cam, u32 mask)
{
    if ((mask & 1) != 0)
        cam->pos_keys[1] = cam->pos_keys[0];
    if ((mask & 2) != 0)
        cam->target_keys[1] = cam->target_keys[0];
    if ((mask & 4) != 0)
        cam->roll_end = cam->roll_start;
    if ((mask & 8) != 0)
        cam->fovy_end = cam->fovy_start;
    if ((mask & 0x10) != 0)
        cam->field_0xC2 = cam->field_0xC0;
    if ((mask & 0x20) != 0)
        cam->field_0xCE = cam->field_0xCC;
    if ((mask & 0x40) != 0)
        cam->field_0xDC = cam->field_0xD8;
    if ((mask & 0x80) != 0)
        cam->field_0xEC = cam->field_0xE8;
}

/* Moves the event camera along its path segment: the position and target blend by the timer, the camera is
 * kept out of the walls and the ground when the script asks for it, and the roll and field of view blend. */
extern "C" void camera_event_path_step(CamWork* work, CamEvent* cam)
{
    nw4r::math::MTX34 unused_mtx;
    u8 area;
    f32 t;
    f32 inv;

    nw4r::math::VEC3 unused_a;
    nw4r::math::VEC3 unused_b;
    nw4r::math::VEC3 hit;
    area = get_now_areano();
    if (cam->timer_max > 0)
        t = (f32)cam->timer / (f32)cam->timer_max;
    else
        t = 1.0f;
    inv = 1.0f - t;
    if ((s32)cam->interp == 1) {
        vec3_lerp(&cam->target, &cam->target_keys[0], &cam->target_keys[1], t);
        vec3_lerp(&cam->pos, &cam->pos_keys[0], &cam->pos_keys[1], t);
    }
    if ((cam->flags & 4) != 0) {
        f32 floor;

        if (coll_line_check(&cam->target, &cam->pos, 10.0f, &hit, 3, -5, area, 1) > 0)
            cam->pos = hit;
        floor = 30.0f + GetGroundHit(&cam->pos, -5, area);
        if (floor > cam->pos.y)
            cam->pos.y = floor;
        camera_water_clamp(cam, &cam->target);
    }
    cam->roll = 0.0000958738f * (f32)cam->roll_start * t + 0.0000958738f * (f32)cam->roll_end * inv;
    cam->fovy = (360.0f * (0.0000958738f * (f32)cam->fovy_start * t + 0.0000958738f * (f32)cam->fovy_end * inv)) /
                6.2831855f;
}

/* Copies the event monster's facing angle and position out, or raises the camera's no-target flag when
 * there is no live monster. */
extern "C" void camera_event_enemy_get(CamEvent* cam, u32* angle, nw4r::math::VEC3* pos)
{
    struct _ENEMY_WORK* enemy = cam->enemy;

    if (enemy != NULL && enemy->active != 0) {
        *angle = enemy->field_0x1C0;
        *pos = enemy->pos;
        return;
    }
    cam->flags |= 1;
}

/* Copies the event monster's two angles and its position out, or raises the camera's no-target flag
 * when there is no live monster. */
extern "C" void camera_event_enemy_angles_get(CamEvent* cam, u32* angle_a, u32* angle_b, nw4r::math::VEC3* pos)
{
    struct _ENEMY_WORK* enemy = cam->enemy;

    if (enemy != NULL && enemy->active != 0) {
        *angle_a = enemy->field_0x1BC;
        *angle_b = enemy->field_0x1C0;
        *pos = enemy->pos;
        return;
    }
    cam->flags |= 1;
}

/* Whether the event camera may frame its monster and the monster is alive in its first mode. */
extern "C" bool camera_event_enemy_mode1_ck(CamEvent* cam)
{
    struct _ENEMY_WORK* enemy;

    if ((cam->flags & 0x10) != 0)
        return false;
    enemy = cam->enemy;
    if (enemy != NULL && enemy->active != 0 && enemy->field_0x1E2 == 1)
        return true;
    return false;
}

/* Whether the event camera's monster is alive and in its second mode. */
extern "C" bool camera_event_enemy_mode2_ck(CamEvent* cam)
{
    struct _ENEMY_WORK* enemy = cam->enemy;

    if (enemy != NULL && enemy->active != 0 && enemy->field_0x1E2 == 1 && enemy->field_0x1E3 == 2)
        return true;
    return false;
}

/* Clears the demo-camera key buffers. */
extern "C" void camera_dcm_buffers_clear(void)
{
    u8 i;

    for (i = 0; i < 50; i++)
        stage_dcm_buffer_tbl[i] = NULL;
}

/* Runs the event camera from the demo-camera keys of its mode: finds the loaded key run, then plays it to its
 * end; 1 when it is done (or there are no keys). */
extern "C" s32 camera_event_dcm_run(CamWork* work, CamEvent* cam)
{
    s32 done;
    s32 i;

    done = 0;
    switch (cam->sub_step) {
    case 0:
        cam->keys = NULL;
        for (i = 0; camera_dcm_table[i].mode != 0xFFFF; i++) {
            if (cam->mode == camera_dcm_table[i].mode) {
                cam->keys = stage_dcm_buffer_tbl[i];
                cam->slot = i;
                break;
            }
        }
        if (cam->keys == NULL) {
            done = 1;
            break;
        }
        cam->length = camera_dcm_length_get(cam);
        cam->timer = cam->frames;
        cam->timer_max = 0;
        cam->sub_step++;
    case 1:
        camera_dcm_step(work, cam);
        if (cam->timer_max != 0) {
            cam->timer_max--;
            break;
        }
        cam->sub_step++;
    case 2:
        if (camera_dcm_step(work, cam) == 0) {
            cam->timer++;
            break;
        }
        cam->sub_step++;
    case 3:
        cam->timer = 0;
        done = 1;
        break;
    }
    return done;
}

/* Returns half the last frame of the event camera's key run, or zero when the run is empty. */
extern "C" s16 camera_dcm_length_get(CamEvent* cam)
{
    CamDcmKey* key = cam->keys;
    s32 value = 0;

    if (key->frame >= 0) {
        while (key->frame >= 0)
            key++;
        value = key[-1].frame;
    }
    return (s16)(value / 2);
}

/* Places the event camera at the demo-camera keys' frame (two frames per timer tick): on a key, or between the
 * two around it; then relative to the monster and out of the walls and the ground when the entry asks for it.
 * 1 when the run ended. */
extern "C" s32 camera_dcm_step(CamWork* work, CamEvent* cam)
{
    s32 frame;
    CamDcmKey* key;
    CamDcmEntry* entry;
    u32 pitch;
    u32 yaw;
    s32 loop;

    frame = cam->timer << 1;
    key = cam->keys;
    entry = &camera_dcm_table[cam->slot];
    pitch = 0;
    yaw = 0;
    loop = 0;
    nw4r::math::VEC3 base(0.0f, 0.0f, 0.0f);
    nw4r::math::VEC3 rel;
    if ((entry->flags & 8) != 0)
        loop = 1;
    while (key->frame >= 0) {
        if (frame == key->frame) {
            cam->pos = key->pos;
            cam->target = key->target;
            cam->roll = key->roll;
            cam->fovy = key->fovy;
            break;
        }
        if (frame < key->frame) {
            f32 t = (f32)(frame - key[-1].frame) / (f32)(key->frame - key[-1].frame);
            f32 d;

            rel = *(&(key->pos - key[-1].pos));
            vec3_scale_in_place(&rel, t);
            cam->pos = *(&(rel + key[-1].pos));
            rel = *(&(key->target - key[-1].target));
            vec3_scale_in_place(&rel, t);
            cam->target = *(&(rel + key[-1].target));
            d = key->roll - key[-1].roll;
            d *= t;
            cam->roll = d + key[-1].roll;
            d = key->fovy - key[-1].fovy;
            d *= t;
            cam->fovy = d + key[-1].fovy;
            break;
        }
        key++;
    }
    if (loop != 0 && key->frame < 0) {
        cam->pos = key[-1].pos;
        cam->target = key[-1].target;
        cam->roll = key[-1].roll;
        cam->fovy = key[-1].fovy;
    }
    if ((entry->flags & 1) != 0) {
        camera_event_enemy_angles_get(cam, &pitch, &yaw, &base);
        rotVecX(&cam->pos, pitch);
        rotVecX(&cam->target, pitch);
        rotVecY(&cam->pos, yaw);
        rotVecY(&cam->target, yaw);
        cam->pos = *(&(cam->pos + base));
        cam->target = *(&(cam->target + base));
    }
    if ((entry->flags & 2) != 0) {
        nw4r::math::VEC3 hit;
        f32 floor;

        if (coll_line_check(&cam->target, &cam->pos, 10.0f, &hit, 3, -5, get_now_areano(), 1) != 0)
            cam->pos = hit;
        floor = 10.0f + GetGroundHit(&cam->pos, -5, get_now_areano());
        if (floor > cam->pos.y)
            cam->pos.y = floor;
    }
    if (key->frame < 0)
        return loop == 0;
    return 0;
}

/* The 16-bit difference of two angles, shifted right. */
extern "C" s32 camera_angle_approach(u32 a, u32 b, u8 shift)
{
    return (s16)(a - b) >> shift;
}

/* The current camera's view matrix. */
CamMtx34 get_current_view_mtx(void)
{
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    CamMtx34 mtx;
    cam.GetCameraMtx(&mtx);
    return mtx;
}

/* Returns the current camera's projection matrix. */
extern "C" nw4r::math::MTX44 camera_proj_mtx_get(void)
{
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    nw4r::math::MTX44 out;
    camera_get_projection_mtx(&cam, &out);
    return out;
}

/* The current camera's world position. */
nw4r::math::VEC3 get_camera_pos(void)
{
    nw4r::math::VEC3 pos;
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    camera_get_position(&cam, &pos);
    return pos;
}

/* Returns the position of the camera `kind` names: the follow camera's, the area camera's, or zero. */
/* free: C linkage evidenced - the map row is the unmangled `camera_view_pos_get` */
extern "C" nw4r::math::VEC3 camera_view_pos_get(u8 kind)
{
    CamWork* work = (CamWork*)camera_work_get();

    switch (kind) {
    case 0:
        return work->follow.pos;
    case 4:
        return work->area.pos;
    default:
        return nw4r::math::VEC3(0.0f, 0.0f, 0.0f);
    }
}

/* Returns the current camera's target. */
extern "C" nw4r::math::VEC3 get_camera_target_pos(void)
{
    nw4r::math::VEC3 unused;
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    nw4r::g3d::Camera::PostureInfo info;
    camera_posture_get(&cam, &info);
    return info.mTarget;
}

/* The current camera's view direction: its target minus its position. */
nw4r::math::VEC3 get_camera_direction(void)
{
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 unused;
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    nw4r::g3d::Camera::PostureInfo info;
    camera_posture_get(&cam, &info);
    camera_get_position(&cam, &pos);
    return info.mTarget - pos;
}

/* Writes the current camera's two projection parameters at +0xB4 and +0xB8. */
extern "C" void camera_proj_params_get(f32* a, f32* b)
{
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    *a = camera_ref(&cam)->mProjC;
    *b = camera_ref(&cam)->mProjD;
}

/* The current camera's pitch, from its target to its position. */
extern "C" u32 camera_angle_x_get(void)
{
    nw4r::math::VEC3 rel;
    u32 pitch;
    u32 yaw;

    rel = *(&((get_camera_pos()) - (get_camera_target_pos())));
    calcVecAngXY(&rel, &pitch, &yaw);
    return pitch;
}

/* The current camera's yaw, from its target to its position. */
extern "C" s32 camera_angle_y_get(void)
{
    nw4r::math::VEC3 rel;
    u32 pitch;
    u32 yaw;

    rel = *(&((get_camera_pos()) - (get_camera_target_pos())));
    calcVecAngXY(&rel, &pitch, &yaw);
    return yaw;
}

/* The current camera's field of view. */
extern "C" f32 camera_fovy_get(void)
{
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    return camera_ref(&cam)->mProjA;
}

/* The current camera's roll. */
extern "C" f32 camera_roll_get(void)
{
    nw4r::g3d::Camera cam;
    void* handle;

    handle = scene_current_camera_get();
    word_copy_return_dst(&cam, &handle);
    return camera_ref(&cam)->mUnkA4;
}

/* Returns the low half of the view yaw. */
extern "C" u32 get_camera_rot_y(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    return (u16)work->view_yaw;
}

/* Returns the low half of the view pitch. */
extern "C" u32 get_camera_rot_x(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    return (u16)work->view_pitch;
}

/* Whether the map cell under the camera is one of the three underwater kinds and the camera is below the
 * water plane. */
extern "C" u32 camera_underwater_ck(void)
{
    CamWork* work = (CamWork*)camera_work_get();
    u16 cell = work->area_handle;

    if ((cell & 2) != 0 || (cell & 1) != 0 || (cell & 4) != 0) {
        if (get_camera_pos().y < 0.0f)
            return 1;
    }
    return 0;
}

/* Hands a camera view to the g3d camera `index`: its position, target and roll, and its field of view when it
 * has one. */
extern "C" void camera_view_apply(u8 index, nw4r::math::VEC3* pos, nw4r::math::VEC3* target, f32 fovy, f32 roll)
{
    nw4r::g3d::Camera cam;
    s32 handle;

    handle = scene_camera_get(index);
    word_copy_return_dst(&cam, &handle);
    nw4r::g3d::Camera::PostureInfo info;
    camera_posture_get(&cam, &info);
    info.mType = 2;
    info.mTarget = *target;
    info.mUnk28 = roll;
    camera_position_set(&cam, pos);
    cam.SetPosture(info);
    if (fovy > 0.0f)
        cam.SetPerspective(fovy, screen_aspect_get(), 5.0f, 500000.0f);
}

/* Moves the g3d camera to `pos` when there is one. */
extern "C" void camera_position_set(nw4r::g3d::Camera* cam, const nw4r::math::VEC3* pos)
{
    if (pos != NULL)
        cam->SetPosition(*pos);
}

/* Records the current camera's yaw and pitch in the camera work. */
extern "C" void camera_view_angles_update(CamWork* work)
{
    nw4r::math::VEC3 pos;
    nw4r::math::VEC3 target;
    nw4r::math::VEC3 dir;

    pos = *(&get_camera_pos());
    target = *(&get_camera_target_pos());
    work->view_yaw = calcVecAng2(&pos, &target);
    dir = *(&(target - pos));
    work->view_pitch = calcVecAngX(&dir);
}

/* Whether the follow camera may take the player's input: no event, demo, area camera, kill cut, dodge or
 * climb-up running, and the lock-on not in states 0, 1 or 3. */
extern "C" u32 camera_input_ok_ck(_PLW* player)
{
    if (camera_work_ck() == 1)
        return 0;
    if ((u8)event_demo_running_ck() != 0)
        return 0;
    if (camera_area_active_ck() == 1)
        return 0;
    if (camera_cut_active_ck() == 1)
        return 0;
    if (player->camera_lock_0x5E5 != 0)
        return 0;
    if (pl_camera_reset_ck(player, 0) == 1)
        return 0;
    if (camera_player_climb_ck(player, 1) == 1)
        return 0;
    if ((s8)camera_lock_state_get() == 0)
        return 0;
    if ((s8)camera_lock_state_get() == 1)
        return 0;
    return (s8)camera_lock_state_get() != 3;
}

/* Whether the aim camera is active while no event runs. */
extern "C" u32 camera_mode1_ck(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    if (camera_work_ck() == 1)
        return 0;
    return work->aim.active == 1;
}

/* Whether the event camera is active. */
extern "C" bool camera_work_ck(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    return work->event.active == 1;
}

/* Whether the area camera is active. */
extern "C" bool camera_area_active_ck(void)
{
    CamWork* work = (CamWork*)camera_work_get();

    return work->area.active == 1;
}

/* Arms one quake slot: the origin, the kind, the duration `camera_quake_frames` gives it and the level. */
extern "C" void camera_quake_arm(CamQuake* slot, const nw4r::math::VEC3* origin, u8 kind, u8 level)
{
    slot->active = 1;
    slot->kind = kind;
    slot->timer = camera_quake_frames[kind & 0x1F];
    slot->origin = *origin;
    slot->level = level;
}

/* Starts a camera quake at `origin` in the first quake slot. */
void set_quake_sub(u8 kind, nw4r::math::VEC3* origin)
{
    camera_quake_arm(&((CamWork*)camera_work_get())->quake[0], origin, kind, 0);
}

/* Starts the first quake slot from the zero vector, with the kind's high bit set. */
extern "C" void camera_quake_req(u8 kind)
{
    CamWork* work = (CamWork*)camera_work_get();
    nw4r::math::VEC3 origin;

    setVector3(&origin, 0.0f, 0.0f, 0.0f);
    camera_quake_arm(&work->quake[0], &origin, (u8)(kind | 0x80), 0);
}

/* Starts the first quake slot at the player when the player is the local one. */
extern "C" void camera_pl_quake_req(_PLW* player, u8 kind)
{
    CamQuake* slot = &((CamWork*)camera_work_get())->quake[0];

    if (pl_now_area_ck(player) != 0)
        camera_quake_arm(slot, &player->vec_0x03C, kind, 0);
}

/* Starts the first quake slot at the monster when it is in the player's area. */
extern "C" void camera_em_shake_req(struct _ENEMY_WORK* enemy, u32 kind)
{
    CamQuake* slot = &((CamWork*)camera_work_get())->quake[0];

    if (em_area_ck(enemy) != 0)
        camera_quake_arm(slot, &enemy->pos, kind, 0);
}

/* Starts the first quake slot at `pos` when the monster is in the player's area. */
extern "C" void camera_enemy_focus_pos_set(struct _ENEMY_WORK* enemy, s32 kind, nw4r::math::VEC3* pos)
{
    CamQuake* slot = &((CamWork*)camera_work_get())->quake[0];

    if (em_area_ck(enemy) != 0)
        camera_quake_arm(slot, pos, kind, 0);
}

/* Starts the first quake slot at `pos` with `level` when the monster is in the player's area. */
extern "C" void camera_quake_pos_req(struct _ENEMY_WORK* enemy, u8 kind, nw4r::math::VEC3* pos, u8 level)
{
    CamQuake* slot = &((CamWork*)camera_work_get())->quake[0];

    if (em_area_ck(enemy) != 0)
        camera_quake_arm(slot, pos, kind, level);
}

/* Starts the second quake slot at the player when the player is the local one. */
extern "C" void camera_pl_quake2_req(_PLW* player, u8 kind)
{
    CamQuake* slot = &((CamWork*)camera_work_get())->quake[1];

    if (pl_now_area_ck(player) != 0)
        camera_quake_arm(slot, &player->vec_0x03C, kind, 0);
}

/* Starts the third quake slot from the zero vector, with the kind's high bits set. */
extern "C" void camera_shake_req(u8 kind)
{
    CamWork* work = (CamWork*)camera_work_get();
    nw4r::math::VEC3 origin;

    setVector3(&origin, 0.0f, 0.0f, 0.0f);
    camera_quake_arm(&work->quake[2], &origin, (u8)(kind | 0xA0), 0);
}

#pragma push
#pragma optimization_level 4
/* Shakes the g3d camera `index` by one quake slot: the kind's amplitude on a sine of the slot's timer, faded by
 * the distance from the origin, as a lift and a sideways sway. */
extern "C" void camera_quake_apply(CamWork* work, CamQuake* slot, u8 index)
{
    if (slot->active != 0) {
        nw4r::math::VEC3 pos;
        nw4r::math::VEC3 target;
        nw4r::math::VEC3 sway;
        u16 cell;
        f32 height;
        u8 kind;
        s32 row;
        f32 amp;
        f32 side;

        pos = *(&get_camera_pos());
        target = *(&get_camera_target_pos());
        if (index == 1 && stage_water_surface_get(&pos, get_now_areano(), &cell, &height, 4) != 0 &&
            pos.y < 15.0f + height && pos.y > height - 15.0f)
            return;
        f32 fade;

        kind = slot->kind;
        row = kind & 0x1F;
        amp = (f32)camera_quake_amplitude[row];
        amp *= 1.0f - (1.0f + sinf((6.2831855f * (90.0f + 180.0f * ((f32)slot->timer / (f32)camera_quake_frames[row]))) /
                                   360.0f)) /
                          2.0f;
        if ((kind & 0x80) != 0) {
            fade = 1.0f;
        } else {
            f32 dist = vec3_distance(&slot->origin, &pos);
            f32 range = camera_quake_range[slot->level];

            if (dist > range)
                fade = 0.0f;
            else
                fade = 1.0f - dist * (1.0f / range);
        }
        amp *= fade;
        if (((slot->timer >> 1) & 1) != 0)
            amp = -amp;
        if ((slot->kind & 0x40) != 0 && slot->timer > camera_quake_frames[row] - camera_quake_frames[row] / 2) {
            side = amp / 2.0f;
            if (((slot->timer >> 1) & 2) != 0)
                side = -side;
        } else {
            side = 0.0f;
        }
        setVector3(&sway, side, 0.0f, 0.0f);
        rotVecY(&sway, camera_angle_y_get());
        sway.y = amp;
        pos += sway;
        target += sway;
        camera_view_apply(index, &pos, &target, camera_fovy_get(), camera_roll_get());
    }
}
#pragma pop

/* Ages the three quake timers by one and hands the slot the given camera selects to the per-slot update. */
extern "C" void camera_quake_update(LightWork* self, u8 index)
{
    s16 i;

    for (i = 0; i < 3; i++) {
        if (--self->channel[i].timer <= 0) {
            self->channel[i].enable = 0;
            self->channel[i].timer = 0;
        }
    }

    if (index == 3) {
        camera_quake_apply((CamWork*)self, (CamQuake*)&self->channel[2], index);
    } else if (index == 1) {
        camera_quake_apply((CamWork*)self, (CamQuake*)&self->channel[1], index);
    } else {
        camera_quake_apply((CamWork*)self, (CamQuake*)&self->channel[0], index);
    }
}

/* Keeps a camera view out of the water surface under it: pushes it up (or down) off the surface, with a margin
 * that grows with the view's downward pitch; 1 when it moved the camera. */
extern "C" u8 camera_water_clamp(CamView* cam, nw4r::math::VEC3* target)
{
    f32 lift;
    u16 cell;
    f32 height;

    lift = 0.0f;
    nw4r::math::VEC3 dir;
    if (target != NULL) {
        u16 pitch;

        dir = *(&(*target - cam->pos));
        pitch = calcVecAngX(&dir);
        if (pitch != 0 && pitch < 0x4000)
            lift = 6.0f * ((f32)pitch / 16384.0f);
    }
    if (stage_water_surface_get(&cam->pos, get_now_areano(), &cell, &height, 4) != 0) {
        if (camera_cut_active_ck() == 1) {
            if (cam->pos.y < 6.0f + height && cam->pos.y >= height - 60.0f)
                cam->pos.y = 6.0f + height;
        } else if (cam->pos.y >= height) {
            f32 top = 6.0f + height + lift;

            if (cam->pos.y < top) {
                cam->pos.y = top;
                return 1;
            }
        } else {
            f32 bottom = height - 6.0f + lift;

            if (cam->pos.y > bottom) {
                cam->pos.y = bottom;
                return 1;
            }
        }
    }
    return 0;
}

/* The quake tables: the duration and amplitude by kind, the reach by level; then the demo-camera file name. */
s16 camera_quake_frames[10] = {10, 20, 30, 40, 50, 30, 50, 10, 10, 30};

s16 camera_quake_amplitude[12] = {16, 12, 10, 10, 10, 32, 26, 10, 5, 22, 0, 0};

f32 camera_quake_range[4] = {2000.0f, 3000.0f, 4000.0f, 5000.0f};

char stage_dcm_path_format[15] = "07/dcm%03d.bin";

/* Formats the per-map demo-camera file name into the caller's buffer. */
extern "C" int stage_dcm_path_get(char* buffer, u8 mapno)
{
    return sprintf(buffer, stage_dcm_path_format, mapno);
}

/* Returns the current player's camera work: the second one in split screen for player 1, the first
 * otherwise. */
extern "C" LightWork* camera_work_get(void)
{
    if (screen_split_mode_ck() != 0 && (s8)my_player_no() != 0) {
        return (LightWork*)&camera_work[1];
    }
    return (LightWork*)&camera_work[0];
}

/* Runs camera_mode1_ck for the given player and puts the current player back afterwards. */
extern "C" u32 camera_mode1_ck_player(s8 player)
{
    s8 previous;
    u32 result;

    previous = my_player_no();
    my_player_no_set(player);
    result = camera_mode1_ck();
    my_player_no_set(previous);
    return result;
}

/* Runs camera_aim_zoom_get for the given player and puts the current player back afterwards. */
extern "C" u8 camera_aim_zoom_get_player(u32 unused, u8* out_mode, u8* out_zoom, f32* out_scale, s8 player)
{
    s8 previous;
    u8 result;

    previous = my_player_no();
    my_player_no_set(player);
    result = camera_aim_zoom_get(unused, out_mode, out_zoom, out_scale);
    my_player_no_set(previous);
    return result;
}

/* Runs camera_work_ck for the given player and puts the current player back afterwards. */
extern "C" void* camera_work_ck_player(s8 bank)
{
    s8 previous;
    void* result;

    previous = my_player_no();
    my_player_no_set(bank);
    result = (void*)(u32)camera_work_ck();
    my_player_no_set(previous);
    return result;
}

/* Starts the kill cut for both split-screen players whose camera position is not inside the stage. */
extern "C" void camera_kill_cut_start_split(u8 id, struct _ENEMY_WORK* arg)
{
    s8 previous;

    previous = my_player_no();

    my_player_no_set(0);
    if (!stage_pos_z_low_ck(&camera_work_get()->resource->entry)) {
        camera_kill_cut_start(id, arg);
    }

    my_player_no_set(1);
    if (!stage_pos_z_low_ck(&camera_work_get()->resource->entry)) {
        camera_kill_cut_start(id, arg);
    }

    my_player_no_set(previous);
}

/* The two camera works; the TU's `__sinit` (0x802BEEE0) constructs them with `__construct_array`, and the
 * record constructors follow it (0x802BEF00..0x802BF278). */
CamWork camera_work[2];

/* The demo-camera key buffers, one pointer per `camera_dcm_table` slot (null while not loaded; 50 slots). */
CamDcmKey* stage_dcm_buffer_tbl[50];

/* The empty area record the sets of maps without area cameras point at. */
CamAreaRec camera_area_rec_none;

/* The event-camera scripts by event mode: streams of 32-bit words, each opcode word giving the word count to the
 * next (CamScriptOp); a mode without a script plays its demo-camera keys instead. */
#define CAMERA_EVENT_SCRIPT_NONE ((u32*)0xFFFFFFFF)

u32 camera_event_script_mode00[2] = {0x00000127, 0x00000000};

u32 camera_event_script_mode01[76] = {
    0x00000129, 0x00010100, 0x00030101, 0x00030103, 0x00000402, 0xFFF38000,
    0x00032000, 0x0012C000, 0x00000404, 0x00000000, 0x0012C000, 0x00000000,
    0x0000010C, 0x238E010E, 0x00010402, 0xFFDA8000, 0x00032000, 0x001F4000,
    0x000E0122, 0x000A0124, 0x00010125, 0x00010402, 0xFFDA8000, 0x00032000,
    0x0012C000, 0x00010404, 0x00000000, 0x0012C000, 0x00000000, 0x00140124,
    0x00010125, 0x00000402, 0x0012C000, 0x001F4000, 0xFFDA8000, 0x00000404,
    0x00000000, 0x00064000, 0x00000000, 0x00010402, 0x001F4000, 0x001F4000,
    0xFFDA8000, 0x00020122, 0x001E0124, 0x00010125, 0x00000402, 0x00000000,
    0x00032000, 0x002BC000, 0x00000404, 0x00000000, 0x000C8000, 0x00000000,
    0x00010402, 0x001F4000, 0x002BC000, 0x001F4000, 0x00010404, 0x00000000,
    0x000C8000, 0x000C8000, 0x005A0124, 0x00010125, 0x00010402, 0x00190000,
    0x00320000, 0x0012C000, 0x00010404, 0x00000000, 0x000C8000, 0x000C8000,
    0x00960124, 0x00010125, 0x00000127, 0x00000000
};

u32 camera_event_script_mode02[36] = {
    0x00000129, 0x00010100, 0x00000101, 0x00000103, 0x0000010C, 0x2147010E,
    0x000C0122, 0x00500124, 0x00000402, 0x0012C000, 0x000B4000, 0x00064000,
    0x00000404, 0x00000000, 0x00078000, 0x00000000, 0x00010402, 0x00064000,
    0x000FA000, 0xFFF9C000, 0x00010404, 0x00000000, 0x00014000, 0x00000000,
    0x00010125, 0x00E60124, 0x00010402, 0xFFFCE000, 0x001F4000, 0xFFFB0000,
    0x00010404, 0x00000000, 0x0000A000, 0x00000000, 0x00010125, 0x00000127
};

u32 camera_event_script_mode03[94] = {
    0x00000129, 0x00010100, 0x00000101, 0x00000103, 0x0000010C, 0x2AAA010E,
    0x000C0122, 0x002D0124, 0x00000402, 0x00000000, 0x0001E000, 0xFFF6A000,
    0x00000404, 0x00000000, 0x00032000, 0x00000000, 0x00010402, 0x00000000,
    0x0012C000, 0xFFE70000, 0x00010404, 0x00000000, 0x00064000, 0x00000000,
    0x00010125, 0x002D0124, 0x00000402, 0x000C8000, 0x00014000, 0x000C8000,
    0x00000404, 0xFFED4000, 0x00032000, 0x00000000, 0x00010402, 0x000C8000,
    0x00028000, 0xFFF38000, 0x00010404, 0xFFED4000, 0x0001E000, 0x00064000,
    0x00010125, 0x001E0124, 0x00000402, 0x00064000, 0x00028000, 0x00190000,
    0x00000404, 0x00000000, 0x00064000, 0xFFF38000, 0x00010402, 0xFFF9C000,
    0x0002D000, 0x000C8000, 0x00010404, 0x00000000, 0x00064000, 0xFFF38000,
    0x00010125, 0x1C71010E, 0x1C71010F, 0x000A0124, 0x00000402, 0x00000000,
    0x00064000, 0x0000A000, 0x00000404, 0x00000000, 0x00032000, 0x00000000,
    0x00010402, 0x00000000, 0x00190000, 0x0000A000, 0x00010404, 0x00000000,
    0x00064000, 0x00000000, 0x00010125, 0x1555010D, 0x00320124, 0x00010402,
    0x00000000, 0x001C2000, 0x0000A000, 0x00010404, 0x00000000, 0x00064000,
    0x00000000, 0x00010125, 0x00000127, 0x00000000
};

u32 camera_event_script_mode04[98] = {
    0x00000129, 0x00010100, 0x00030101, 0x00030103, 0x0000010C, 0x238E010E,
    0x000C0122, 0x00230124, 0x00000402, 0xFFE70000, 0x000C8000, 0x00190000,
    0x00000404, 0x00000000, 0x00032000, 0x00000000, 0x00010122, 0x00020122,
    0x00010125, 0x001E0124, 0x00000402, 0x00032000, 0x00096000, 0xFFE0C000,
    0x00000404, 0x00000000, 0x0000A000, 0x00000000, 0x00030122, 0x00010125,
    0x001E0124, 0x00000402, 0x001F4000, 0x00032000, 0x00000000, 0x00000404,
    0x00000000, 0x0001E000, 0x00000000, 0x00030122, 0x00010125, 0x001E0124,
    0x00000402, 0x00064000, 0x00096000, 0x001F4000, 0x00000404, 0x00000000,
    0x00014000, 0x00000000, 0x00030122, 0x00010125, 0x003C0124, 0x00000402,
    0x00000000, 0x00190000, 0x0001E000, 0x00000404, 0x00000000, 0x00014000,
    0x00032000, 0x00010402, 0x00000000, 0x00190000, 0xFFFEC000, 0x00010404,
    0x00000000, 0x00014000, 0x00000000, 0x00010125, 0x1555010D, 0x000A0124,
    0x00000402, 0x00000000, 0x00190000, 0xFFFEC000, 0x00000404, 0x00000000,
    0x00014000, 0x00000000, 0x00010402, 0x00000000, 0x0028A000, 0xFFFEC000,
    0x00020122, 0x00010125, 0x2000010D, 0x00140124, 0x00010402, 0x00000000,
    0x002BC000, 0xFFFEC000, 0x00010404, 0x00000000, 0x00014000, 0x00000000,
    0x00010125, 0x00000127
};

u32 camera_event_script_mode05[98] = {
    0x00000129, 0x00010100, 0x00030101, 0x00030103, 0x0000010C, 0x238E010E,
    0x000C0122, 0x001E0124, 0x00000402, 0xFFF38000, 0x000C8000, 0x000C8000,
    0x00000404, 0x00000000, 0x00032000, 0x00000000, 0x00010122, 0x00020122,
    0x00010125, 0x001E0124, 0x00000402, 0x00032000, 0x00096000, 0xFFED4000,
    0x00000404, 0x00000000, 0x0000A000, 0x00000000, 0x00030122, 0x00010125,
    0x001E0124, 0x00000402, 0x0012C000, 0x00032000, 0x00000000, 0x00000404,
    0x00000000, 0x0001E000, 0x00000000, 0x00030122, 0x00010125, 0x001E0124,
    0x00000402, 0x00064000, 0x00096000, 0x0012C000, 0x00000404, 0x00000000,
    0x00014000, 0x00000000, 0x00030122, 0x00010125, 0x003C0124, 0x00000402,
    0x00000000, 0x000C8000, 0x0001E000, 0x00000404, 0x00000000, 0x00014000,
    0x00032000, 0x00010402, 0x00000000, 0x000C8000, 0xFFFEC000, 0x00010404,
    0x00000000, 0x00014000, 0x00000000, 0x00010125, 0x1555010D, 0x000A0124,
    0x00000402, 0x00000000, 0x000C8000, 0xFFFEC000, 0x00000404, 0x00000000,
    0x00014000, 0x00000000, 0x00010402, 0x00000000, 0x001C2000, 0xFFFEC000,
    0x00020122, 0x00010125, 0x2000010D, 0x00140124, 0x00010402, 0x00000000,
    0x001F4000, 0xFFFEC000, 0x00010404, 0x00000000, 0x00014000, 0x00000000,
    0x00010125, 0x00000127
};

u32 camera_event_script_mode06[51] = {
    0x00000129, 0x00010100, 0x00030101, 0x00030103, 0x0000010C, 0x238E010E,
    0x000C0122, 0x000A0124, 0x00000402, 0xFFF9C000, 0x0000A000, 0xFFF9C000,
    0x00000404, 0x00000000, 0x0000A000, 0x00000000, 0x00010402, 0xFFED4000,
    0x00032000, 0xFFF38000, 0x00020122, 0x00010125, 0x00140124, 0x00010402,
    0xFFEA2000, 0x0003C000, 0xFFF24000, 0x00010404, 0x00000000, 0x0000A000,
    0x00000000, 0x00010125, 0x005A0124, 0x00000402, 0x00064000, 0x00064000,
    0x000C8000, 0x00000404, 0xFFFCE000, 0x00014000, 0x00000000, 0x00010402,
    0xFFF9C000, 0x0015E000, 0x000FA000, 0x00010404, 0x00032000, 0x00014000,
    0x00000000, 0x00010125, 0x00000127
};

u32 camera_event_script_mode07[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFF92A000, 0x00515000,
    0x001DE000, 0x00000404, 0xFF9F7000, 0x004F5000, 0x00045000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x01900124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode08[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0x0139A000, 0x00786000,
    0xFF20D000, 0x00000404, 0x014BC000, 0x00722000, 0xFF361000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x01900124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode09[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFE3ED000, 0xFA068000,
    0xFF40B000, 0x00000404, 0xFE5CB000, 0xF9E8A000, 0xFF7B1000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x01900124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode10[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0x0055A000, 0x00530000,
    0xFF725000, 0x00000404, 0x0044D000, 0x00470000, 0xFF5FC000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x01900124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode11[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFF94B000, 0xFFFA4000,
    0xFFB12000, 0x00000404, 0xFFACF000, 0xFFEC5000, 0xFFA44000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x01900124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode12[106] = {
    0x00000129, 0x00010100, 0x00000101, 0x00000103, 0x0000010C, 0x31C7010E,
    0x0000010D, 0x31C7010F, 0x000A0124, 0x00000402, 0x00000000, 0x0003C000,
    0x000C8000, 0x00000404, 0x00000000, 0x000B4000, 0x00000000, 0x00010402,
    0xFFC18000, 0x0003C000, 0x00708000, 0x00020122, 0x00010125, 0x003C0124,
    0x00010402, 0xFF830000, 0x001F4000, 0x003E8000, 0x00010404, 0x00000000,
    0x0003C000, 0x00000000, 0x00010125, 0x00030101, 0x00030103, 0x003C0124,
    0x00000402, 0x004B0000, 0x00038000, 0x00032000, 0x00000404, 0x00000000,
    0x00000000, 0x00000000, 0x00010402, 0x004B0000, 0x00038000, 0x001F4000,
    0x00010404, 0x00000000, 0x00000000, 0x00000000, 0x00010125, 0x00000101,
    0x00000103, 0x003C0124, 0x00000402, 0x00064000, 0x000B4000, 0x0012C000,
    0x00000404, 0x00000000, 0x0000A000, 0x00000000, 0x00010402, 0xFFF9C000,
    0x000B4000, 0x0012C000, 0x00020122, 0x00010125, 0x001E0124, 0x00000402,
    0x00064000, 0x00082000, 0xFFE0C000, 0x00000404, 0x00000000, 0x00096000,
    0x00000000, 0x00010402, 0x00064000, 0x00082000, 0x00000000, 0x00020122,
    0x00010125, 0x00030101, 0x00030103, 0x005A0124, 0x00000402, 0x001F4000,
    0x001F4000, 0x00190000, 0x00000404, 0x00000000, 0x000FA000, 0x00000000,
    0x00010402, 0x001F4000, 0x001F4000, 0x0012C000, 0x00010404, 0x00000000,
    0x000FA000, 0x00000000, 0x00010125, 0x00000127
};

u32 camera_event_script_mode13[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFFE0C000, 0x001E3000,
    0xFFF63000, 0x00000404, 0xFFE0C000, 0x0011A000, 0xFFCCF000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x012C0124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode14[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFFDF7000, 0x0021B000,
    0x0006E000, 0x00000404, 0xFFE0C000, 0x00121000, 0xFFDED000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x012C0124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode15[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0x00293000, 0x001D8000,
    0x00035000, 0x00000404, 0x00293000, 0x000F5000, 0xFFDAB000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x012C0124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode16[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFFF72000, 0x00307000,
    0xFFA86000, 0x00000404, 0xFFF72000, 0x0023D000, 0xFF7F2000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x012C0124, 0x00010125, 0x00000127
};

u32 camera_event_script_mode17[17] = {
    0x00010100, 0x00040101, 0x00040103, 0x00000402, 0xFFFDA000, 0x001D1000,
    0x00115000, 0x00000404, 0xFFFDA000, 0x00107000, 0xFFE82000, 0x0000010C,
    0x238E010E, 0x000F0122, 0x07080124, 0x00010125, 0x00000127
};

u32* camera_event_scripts[67] = {
    camera_event_script_mode00,
    camera_event_script_mode01,
    camera_event_script_mode02,
    camera_event_script_mode03,
    camera_event_script_mode04,
    camera_event_script_mode05,
    camera_event_script_mode06,
    camera_event_script_mode07,
    camera_event_script_mode08,
    camera_event_script_mode09,
    camera_event_script_mode10,
    camera_event_script_mode11,
    camera_event_script_mode12,
    camera_event_script_mode13,
    camera_event_script_mode14,
    camera_event_script_mode15,
    camera_event_script_mode16,
    camera_event_script_mode17,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
    CAMERA_EVENT_SCRIPT_NONE,
};

u8 camera_kill_cut_mode[44] = {
    255, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5,
    5, 4, 5, 4, 1, 1, 5, 1, 1, 63, 1,
    5, 5, 1, 59, 6, 5, 5, 5, 6, 6, 5,
    6, 5, 6, 6, 6, 6, 6, 255, 0, 0, 0
};

CamDcmEntry camera_dcm_table[51] = {
    {0x0, 0x0},
    {0x12, 0x0},
    {0x13, 0x0},
    {0x14, 0x0},
    {0x15, 0x0},
    {0x16, 0x0},
    {0x17, 0x0},
    {0x18, 0x0},
    {0x19, 0x0},
    {0x1A, 0x0},
    {0x1B, 0x0},
    {0x1C, 0x0},
    {0x1D, 0x0},
    {0x1E, 0x0},
    {0x1F, 0x0},
    {0x20, 0x0},
    {0x21, 0x0},
    {0x22, 0x0},
    {0x23, 0x0},
    {0x24, 0x0},
    {0x25, 0x0},
    {0x26, 0x0},
    {0x27, 0x0},
    {0x28, 0x0},
    {0x29, 0x0},
    {0x2A, 0x0},
    {0x2B, 0x0},
    {0x2C, 0x0},
    {0x2D, 0x0},
    {0x2E, 0x0},
    {0x2F, 0x0},
    {0x30, 0x0},
    {0x31, 0x0},
    {0x32, 0x0},
    {0x33, 0x0},
    {0x34, 0x0},
    {0x35, 0x0},
    {0x36, 0x0},
    {0x37, 0x0},
    {0x38, 0x0},
    {0x39, 0x0},
    {0x3A, 0x0},
    {0x3B, 0x1},
    {0x3C, 0x0},
    {0x3D, 0x0},
    {0x3E, 0x0},
    {0x3F, 0x1},
    {0x40, 0x0},
    {0x41, 0xB},
    {0x42, 0x3},
    {0xFFFF, 0x0},
};

CamAreaSet camera_area_set_none[1] = {{-1, 0, {0}, &camera_area_rec_none}};

CamAreaRec camera_area_recs_m21_a0[2] = {{0, 0, {0}, {{
    {-1000.0f, -5.0f, 250.0f},
    {-1000.0f, -5.0f, 2000.0f},
    {1000.0f, -5.0f, 2000.0f},
    {1000.0f, -5.0f, 250.0f},
}, 500.0f}, {1300.0f, 530.0f, 20.0f, 0.0f}, 1, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f}, {1, 0, {0}, {{
    {-4000.0f, -5.0f, -2000.0f},
    {-4000.0f, -5.0f, 250.0f},
    {4000.0f, -5.0f, 250.0f},
    {4000.0f, -5.0f, -2000.0f},
}, 500.0f}, {850.0f, 170.0f, 340.0f, 0.0f}, 1, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaRec camera_area_recs_m21_a1[6] = {
    {0, 0, {0}, {{
    {-300.0f, 0.0f, 400.0f},
    {-300.0f, 0.0f, 2000.0f},
    {600.0f, 0.0f, 2000.0f},
    {600.0f, 0.0f, 400.0f},
}, 500.0f}, {690.0f, 170.0f, 352.0f, 0.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {1, 0, {0}, {{
    {100.0f, 0.0f, -1100.0f},
    {100.0f, 0.0f, 400.0f},
    {2000.0f, 0.0f, 400.0f},
    {2000.0f, 0.0f, -1100.0f},
}, 500.0f}, {690.0f, 170.0f, 343.0f, 0.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {2, 0, {0}, {{
    {-1000.0f, 0.0f, -4000.0f},
    {-1000.0f, 0.0f, 400.0f},
    {100.0f, 0.0f, 400.0f},
    {100.0f, 0.0f, -4000.0f},
}, 500.0f}, {690.0f, 170.0f, 343.0f, 5.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {3, 0, {0}, {{
    {2000.0f, 0.0f, -4000.0f},
    {2000.0f, 0.0f, 400.0f},
    {4000.0f, 0.0f, 400.0f},
    {4000.0f, 0.0f, -4000.0f},
}, 700.0f}, {690.0f, 170.0f, 343.0f, 355.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {4, 0, {0}, {{
    {1000.0f, 0.0f, -3000.0f},
    {1000.0f, 0.0f, -1100.0f},
    {1900.0f, 0.0f, -1100.0f},
    {1900.0f, 0.0f, -3000.0f},
}, 700.0f}, {690.0f, 170.0f, 350.0f, 0.0f}, 40, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {5, 0, {0}, {{
    {100.0f, 500.0f, -3000.0f},
    {100.0f, 500.0f, -1100.0f},
    {2200.0f, 500.0f, -1100.0f},
    {2200.0f, 500.0f, -3000.0f},
}, 500.0f}, {690.0f, 170.0f, 343.0f, 0.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
};

CamAreaRec camera_area_recs_m21_a2[3] = {
    {0, 0, {0}, {{
    {-8000.0f, -1000.0f, -8000.0f},
    {-8000.0f, -1000.0f, 8000.0f},
    {8000.0f, -1000.0f, 8000.0f},
    {8000.0f, -1000.0f, -8000.0f},
}, 4000.0f}, {690.0f, 170.0f, 343.0f, 0.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f},
    {0, 3, {0}, {{
    {-1000.0f, -100.0f, -1000.0f},
    {-1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, -1000.0f},
}, 1000.0f}, {600.0f, 120.0f, 340.0f, 350.0f}, 1, {0}, {-200.0f, 0.0f, 500.0f}, 500.0f, 1000.0f, 400.0f},
    {0, 3, {0}, {{
    {-1000.0f, -100.0f, -1000.0f},
    {-1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, -1000.0f},
}, 1000.0f}, {530.0f, 120.0f, 338.0f, 16.0f}, 1, {0}, {0.0f, 0.0f, 0.0f}, 700.0f, 1000.0f, 800.0f},
};

CamAreaSet camera_area_set_m21[9] = {
    {0, 2, {0}, camera_area_recs_m21_a0},
    {1, 6, {0}, camera_area_recs_m21_a1},
    {2, 1, {0}, camera_area_recs_m21_a2},
    {3, 1, {0}, camera_area_recs_m21_a2},
    {4, 1, {0}, camera_area_recs_m21_a2},
    {5, 1, {0}, &camera_area_recs_m21_a2[1]},
    {6, 1, {0}, &camera_area_recs_m21_a2[2]},
    {7, 1, {0}, camera_area_recs_m21_a2},
    {8, 1, {0}, camera_area_recs_m21_a2},
};

CamAreaRec camera_area_recs_m22_a0[1] = {{0, 0, {0}, {{
    {-6000.0f, -100.0f, -4000.0f},
    {-6000.0f, -100.0f, 4000.0f},
    {6000.0f, -100.0f, 4000.0f},
    {6000.0f, -100.0f, -4000.0f},
}, 800.0f}, {690.0f, 170.0f, 343.0f, 0.0f}, 60, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaRec camera_area_recs_m22_a2[2] = {{0, 0, {0}, {{
    {1250.0f, -100.0f, 0.0f},
    {1250.0f, -100.0f, 1100.0f},
    {2000.0f, -100.0f, 1100.0f},
    {2000.0f, -100.0f, 0.0f},
}, 800.0f}, {670.0f, 170.0f, 357.0f, 13.0f}, 1, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f}, {1, 0, {0}, {{
    {-6000.0f, -100.0f, -4000.0f},
    {-6000.0f, -100.0f, 4000.0f},
    {6000.0f, -100.0f, 4000.0f},
    {6000.0f, -100.0f, -4000.0f},
}, 800.0f}, {690.0f, 170.0f, 343.0f, 0.0f}, 1, {0}, {0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m22[3] = {
    {0, 1, {0}, camera_area_recs_m22_a0},
    {1, 1, {0}, camera_area_recs_m22_a0},
    {2, 2, {0}, camera_area_recs_m22_a2},
};

CamAreaRec camera_area_recs_m01[1] = {{0, 1, {0}, {{
    {-217.0f, 0.0f, -354.0f},
    {-326.0f, 0.0f, 261.0f},
    {252.0f, 0.0f, 734.0f},
    {602.0f, 0.0f, -617.0f},
}, 500.0f}, {0.0f, 170.0f, 0.0f, 0.0f}, 50, {0}, {-514.0f, 520.0f, 5.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m01[13] = {
    {0, 1, {0}, camera_area_recs_m01},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
    {4, 0, {0}, &camera_area_rec_none},
    {5, 0, {0}, &camera_area_rec_none},
    {6, 0, {0}, &camera_area_rec_none},
    {7, 0, {0}, &camera_area_rec_none},
    {8, 0, {0}, &camera_area_rec_none},
    {9, 0, {0}, &camera_area_rec_none},
    {10, 0, {0}, &camera_area_rec_none},
    {11, 0, {0}, &camera_area_rec_none},
    {12, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m02[1] = {{0, 1, {0}, {{
    {-163.0f, -200.0f, 17.0f},
    {-163.0f, -200.0f, 819.0f},
    {680.0f, -200.0f, 819.0f},
    {680.0f, -200.0f, 17.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {423.0f, 221.0f, -217.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m02[12] = {
    {0, 1, {0}, camera_area_recs_m02},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
    {4, 0, {0}, &camera_area_rec_none},
    {5, 0, {0}, &camera_area_rec_none},
    {6, 0, {0}, &camera_area_rec_none},
    {7, 0, {0}, &camera_area_rec_none},
    {8, 0, {0}, &camera_area_rec_none},
    {9, 0, {0}, &camera_area_rec_none},
    {10, 0, {0}, &camera_area_rec_none},
    {11, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m03[1] = {{0, 1, {0}, {{
    {-2560.0f, 0.0f, -1491.0f},
    {-2738.0f, 0.0f, -810.0f},
    {-1973.0f, 0.0f, -708.0f},
    {-1973.0f, 0.0f, -1491.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {-2485.0f, 345.0f, -585.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m03[11] = {
    {0, 1, {0}, camera_area_recs_m03},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
    {4, 0, {0}, &camera_area_rec_none},
    {5, 0, {0}, &camera_area_rec_none},
    {6, 0, {0}, &camera_area_rec_none},
    {7, 0, {0}, &camera_area_rec_none},
    {8, 0, {0}, &camera_area_rec_none},
    {9, 0, {0}, &camera_area_rec_none},
    {10, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m04[1] = {{0, 1, {0}, {{
    {-831.0f, 0.0f, -909.0f},
    {-831.0f, 0.0f, -423.0f},
    {60.0f, 0.0f, -567.0f},
    {60.0f, 0.0f, -9091.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {-295.0f, 354.0f, -180.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m04[10] = {
    {0, 1, {0}, camera_area_recs_m04},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
    {4, 0, {0}, &camera_area_rec_none},
    {5, 0, {0}, &camera_area_rec_none},
    {6, 0, {0}, &camera_area_rec_none},
    {7, 0, {0}, &camera_area_rec_none},
    {8, 0, {0}, &camera_area_rec_none},
    {9, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m05[1] = {{0, 1, {0}, {{
    {-2087.0f, -100.0f, 280.0f},
    {-1765.0f, -100.0f, 1183.0f},
    {-1052.0f, -100.0f, 716.0f},
    {-1464.0f, -100.0f, 209.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {-956.0f, 288.0f, 300.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m05[11] = {
    {0, 1, {0}, camera_area_recs_m05},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
    {4, 0, {0}, &camera_area_rec_none},
    {5, 0, {0}, &camera_area_rec_none},
    {6, 0, {0}, &camera_area_rec_none},
    {7, 0, {0}, &camera_area_rec_none},
    {8, 0, {0}, &camera_area_rec_none},
    {9, 0, {0}, &camera_area_rec_none},
    {10, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m06[1] = {{0, 3, {0}, {{
    {-1000.0f, -100.0f, -1000.0f},
    {-1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, 1000.0f},
    {1000.0f, -100.0f, -1000.0f},
}, 1000.0f}, {550.0f, 150.0f, 350.0f, 180.0f}, 1, {0}, {-200.0f, 0.0f, -270.0f}, 410.0f, 350.0f, 540.0f}};

CamAreaSet camera_area_set_m06[3] = {
    {0, 1, {0}, camera_area_recs_m06},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m07[1] = {{0, 1, {0}, {{
    {-2689.0f, 500.0f, -642.0f},
    {-2563.0f, 500.0f, 383.0f},
    {-1458.0f, 500.0f, 259.0f},
    {-1488.0f, 500.0f, -694.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {-1144.0f, 1071.0f, -257.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m07[4] = {
    {0, 1, {0}, camera_area_recs_m07},
    {1, 0, {0}, &camera_area_rec_none},
    {2, 0, {0}, &camera_area_rec_none},
    {3, 0, {0}, &camera_area_rec_none},
};

CamAreaRec camera_area_recs_m08[1] = {{0, 1, {0}, {{
    {-165.0f, -100.0f, -2311.0f},
    {-60.0f, -100.0f, -1735.0f},
    {589.0f, -100.0f, -1818.0f},
    {577.0f, -100.0f, -2328.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {286.0f, 307.0f, -1509.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m08[2] = {{0, 1, {0}, camera_area_recs_m08}, {1, 0, {0}, &camera_area_rec_none}};

CamAreaRec camera_area_recs_m09[2] = {{0, 1, {0}, {{
    {9675.0f, -100.0f, -16811.0f},
    {9760.0f, -100.0f, -16192.0f},
    {10519.0f, -100.0f, -16279.0f},
    {10514.0f, -100.0f, -16879.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {10169.0f, 307.0f, -15951.0f}, 0.0f, 0.0f, 0.0f}, {0, 1, {0}, {{
    {3977.0f, -100.0f, -16518.0f},
    {4044.0f, -100.0f, -15839.0f},
    {4763.0f, -100.0f, -15925.0f},
    {4797.0f, -100.0f, -16586.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {4451.0f, 307.0f, -15589.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m09[2] = {{0, 1, {0}, camera_area_recs_m09}, {1, 1, {0}, &camera_area_recs_m09[1]}};

CamAreaRec camera_area_recs_m10[1] = {{0, 1, {0}, {{
    {-1135.0f, -100.0f, -517.0f},
    {-1143.0f, -100.0f, -202.0f},
    {-524.0f, -100.0f, 250.0f},
    {-475.0f, -100.0f, -469.0f},
}, 500.0f}, {0.0f, 160.0f, 0.0f, 0.0f}, 50, {0}, {-252.0f, 361.0f, 3.0f}, 0.0f, 0.0f, 0.0f}};

CamAreaSet camera_area_set_m10[2] = {{0, 1, {0}, camera_area_recs_m10}, {1, 0, {0}, &camera_area_rec_none}};

CamAreaSet* camera_area_sets[24] = {
    camera_area_set_none,
    camera_area_set_m01,
    camera_area_set_m02,
    camera_area_set_m03,
    camera_area_set_m04,
    camera_area_set_m05,
    camera_area_set_m06,
    camera_area_set_m07,
    camera_area_set_m08,
    camera_area_set_m09,
    camera_area_set_m10,
    camera_area_set_m08,
    camera_area_set_m01,
    camera_area_set_m02,
    camera_area_set_m03,
    camera_area_set_m04,
    camera_area_set_m05,
    camera_area_set_m06,
    camera_area_set_m07,
    camera_area_set_m08,
    camera_area_set_m08,
    camera_area_set_m21,
    camera_area_set_m22,
    NULL,
};

Vec camera_lobby_view_0[2] = {{-45.0f, 349.0f, 697.0f}, {-45.0f, 230.0f, 72.0f}};

Vec camera_lobby_view_1[2] = {{67.0f, 308.0f, 729.0f}, {165.0f, 103.0f, 172.0f}};

Vec camera_lobby_view_2[2] = {{516.0f, 268.0f, 587.0f}, {354.0f, 184.0f, 21.0f}};

Vec camera_lobby_view_3[2] = {{-83.0f, 383.0f, 776.0f}, {-83.0f, 181.0f, 116.0f}};

Vec camera_lobby_view_4[2] = {{1333.0f, 403.0f, -122.0f}, {1333.0f, 343.0f, -318.0f}};

Vec* camera_lobby_views[6] = {
    camera_lobby_view_0,
    camera_lobby_view_1,
    camera_lobby_view_2,
    camera_lobby_view_3,
    camera_lobby_view_4,
    NULL,
};
