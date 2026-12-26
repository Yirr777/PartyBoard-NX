#ifndef PORT_WIDESCREEN_H
#define PORT_WIDESCREEN_H

// Anamorphic 16:9, the C version of Dolphin's "$16:9 Widescreen" Gecko code for GMPE01
// (Data/Sys/GameSettings/GMPE01.ini). The game still draws its 640x480 frame; Aurora stretches it
// to the screen (AURORA_VIEWPORT_STRETCH), so the game draws everything 3/4 as wide:
//  - 3D: every perspective is widened by 4/3 (__MTXAspectScale in Aurora's matrix library).
//  - 2D: the 576-wide sprite and window space becomes -96..672, so 0..576 is the middle 4:3 part;
//    the 640-wide print space becomes 0..853.
//  - HUD that the code moves to the edges goes through HuWideX.
// docs/port-notes.md lists each line of the code and where it is done here.

#include "version.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern SHARED_SYM int PartyBoard_Widescreen;
// How full-screen 4:3 pictures (menu backdrops and movies) show in 16:9, the same for both so a
// movie that leads from one menu to the next lines up with them (- menu > Video):
#define HU_WIDE_BACKDROP_ORIGINAL 0 // 4:3 in the middle, with side bars (as Sunshine's and Luigi's Mansion's ports)
#define HU_WIDE_BACKDROP_STRETCH 1  // stretched to the 16:9 width
#define HU_WIDE_BACKDROP_ZOOM 2     // enlarged to the 16:9 width, top and bottom cropped
// The default: the movies, and the menus that a movie leads into or out of (the title screen, the
// mode and file select, the credits), keep 4:3; every other menu backdrop is zoomed.
#define HU_WIDE_BACKDROP_AUTO 3
extern SHARED_SYM int PartyBoard_WideBackdrops;
// What a full-screen picture does now (never AUTO): movie says whether it is a movie frame.
int PartyBoard_BackdropModeNow(int movie);
// GlobalCounter + 1 of the last frame that drew a full-screen 4:3 picture left in the middle
// (0: never). While one shows, the 3D cameras keep to its 4:3 part too (Hu3DCameraSet), so a
// title screen's characters don't stand out over the side bars.
extern SHARED_SYM uint32_t PartyBoard_BackdropFrame;
extern SHARED_SYM uint32_t GlobalCounter;
// That picture's x span in the 2D (576-wide) space: some are wider than 4:3 (640 of 576).
extern SHARED_SYM float PartyBoard_BackdropX0, PartyBoard_BackdropX1;

void PartyBoard_SetWidescreen(int enable);

#ifdef __cplusplus
}
#endif

#define HU_WIDE_SCALE (4.0f / 3.0f)
// The 2D (576-wide) screen's left and right edges.
#define HU_WIDE_DISP_LEFT (PartyBoard_Widescreen ? -96.0f : 0.0f)
#define HU_WIDE_DISP_RIGHT (PartyBoard_Widescreen ? 672.0f : 576.0f)
// The print (640-wide) screen's right edge.
#define HU_WIDE_FB_RIGHT (PartyBoard_Widescreen ? (640.0f * HU_WIDE_SCALE) : 640.0f)
// The 3D aspect scale.
#define HU_WIDE_ASPECT (PartyBoard_Widescreen ? HU_WIDE_SCALE : 1.0f)

// Moves a 2D x toward the screen edges, keeping the centre (288) in place.
static inline float HuWideX(float x)
{
    return PartyBoard_Widescreen ? x * HU_WIDE_SCALE - 96.0f : x;
}

// A 2D model-view matrix whose drawing spans the whole 576-wide screen (a menu backdrop, a movie)
// follows PartyBoard_WideBackdrops: left as it is (4:3 in the middle), stretched over the 16:9
// width, or enlarged by 4/3 about the screen's centre (288, 240) so it fills the width without
// changing shape. left/right are the drawing's own x edges. Anything narrower, or rotated, keeps
// its shape. Fades are not drawn through here and always cover the whole screen.
static inline void HuWideBackdropMtxFor(float m[3][4], float left, float right, int movie)
{
    float x0, x1, t;
    int mode;
    if (!PartyBoard_Widescreen || m[0][1] != 0.0f || m[1][0] != 0.0f) {
        return;
    }
    x0 = m[0][0] * left + m[0][3];
    x1 = m[0][0] * right + m[0][3];
    if (x0 > x1) {
        t = x0;
        x0 = x1;
        x1 = t;
    }
    if (x0 <= 8.0f && x1 >= 576.0f - 8.0f) {
        mode = PartyBoard_BackdropModeNow(movie);
        if (mode == HU_WIDE_BACKDROP_ORIGINAL) {
            if (PartyBoard_BackdropFrame != GlobalCounter + 1) {
                PartyBoard_BackdropX0 = x0;
                PartyBoard_BackdropX1 = x1;
            } else {
                PartyBoard_BackdropX0 = x0 < PartyBoard_BackdropX0 ? x0 : PartyBoard_BackdropX0;
                PartyBoard_BackdropX1 = x1 > PartyBoard_BackdropX1 ? x1 : PartyBoard_BackdropX1;
            }
            PartyBoard_BackdropFrame = GlobalCounter + 1;
            return;
        }
        m[0][0] *= HU_WIDE_SCALE;
        m[0][2] *= HU_WIDE_SCALE;
        m[0][3] = (m[0][3] - 288.0f) * HU_WIDE_SCALE + 288.0f;
        if (mode == HU_WIDE_BACKDROP_ZOOM) {
            m[1][1] *= HU_WIDE_SCALE;
            m[1][2] *= HU_WIDE_SCALE;
            m[1][3] = (m[1][3] - 240.0f) * HU_WIDE_SCALE + 240.0f;
        }
    }
}

static inline void HuWideBackdropMtx(float m[3][4], float left, float right)
{
    HuWideBackdropMtxFor(m, left, right, 0);
}

// While a full-screen picture shows left as it is (this frame or the last), the 3D and the sprites
// keep to its span, as on the original 4:3 screen, instead of spilling over the side bars: narrows
// a scissor of a fbWidth-wide framebuffer. Returns whether it did.
static inline int HuWideBackdropClip(int *x, int *w, int fbWidth)
{
    float scale;
    int left, right, x0, x1;
    if (!PartyBoard_Widescreen || PartyBoard_BackdropFrame == 0
        || GlobalCounter + 1 - PartyBoard_BackdropFrame > 1) {
        return 0;
    }
    scale = fbWidth / (HU_WIDE_DISP_RIGHT - HU_WIDE_DISP_LEFT);
    left = (int)((PartyBoard_BackdropX0 - HU_WIDE_DISP_LEFT) * scale + 0.5f);
    right = (int)((PartyBoard_BackdropX1 - HU_WIDE_DISP_LEFT) * scale + 0.5f);
    x0 = *x > left ? *x : left;
    x1 = *x + *w < right ? *x + *w : right;
    if (x1 <= x0) {
        return 0;
    }
    *x = x0;
    *w = x1 - x0;
    return 1;
}

#endif
