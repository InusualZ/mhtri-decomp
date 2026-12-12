---
id: 342
title: Preserve a byte test at the join of two track-selection paths
status: works
problem: MWCC drops a byte mask before a zero test when the same local supplies the next call argument and store.
tags: [source-shape, allocator]
applies: [Wii/1.3]
demo:
related: [39, 261]
---

# 342. Preserve a byte test at the join of two track-selection paths

In `snd_quest_frame_begin`, both predecessors of the track-change block
load the selected track with `lbzx`. Retail tests its low byte in r0 and
passes the original r27 to the audio request. The first reconstruction
tested r27 directly and came out four bytes short.

The MWCC dump showed the mask immediately after common subexpression
elimination. Constant propagation replaced it with a move. Casting the
local to a byte again gave the same result.

Keep the selected byte in a local for the zero test and the environment
track record. Use the array entry directly for the request and the
current-track record. The array is local and its address never escapes.
MWCC keeps the original register across the calls.

```cpp
track = tracks[mode];
if (track == 0) {
    bgm_ch_req(0, 1);
    work->env_state = 3;
} else {
    bgm_ch_req(0, tracks[mode]);
    bgm_ch_req(0, 4);
    work->ch_cur_track[0] = tracks[mode];
    work->env_state = 1;
}
```

This restored `clrlwi r0,r27,24` at +0x2CC. All 1,832 bytes and 62
relocations matched, and the other 47 functions kept their code and
relocation targets.
