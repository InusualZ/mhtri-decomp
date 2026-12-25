/* `screen_tex_draw` (0x80058BD0), defined by `screen_filter.cpp` (leaf header, rule 2): the captured screen image as one
 * full-screen quad. */
#ifndef MHTRI_SCREEN_TEX_DRAW_H
#define MHTRI_SCREEN_TEX_DRAW_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void screen_tex_draw(u8 mode);

#ifdef __cplusplus
}
#endif

#endif /* MHTRI_SCREEN_TEX_DRAW_H */
