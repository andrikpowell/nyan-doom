/* Emacs style mode select   -*- C -*-
 *-----------------------------------------------------------------------------
 *
 *
 *  PrBoom: a Doom port merged with LxDoom and LSDLDoom
 *  based on BOOM, a modified and improved DOOM engine
 *  Copyright (C) 1999 by
 *  id Software, Chi Hoang, Lee Killough, Jim Flynn, Rand Phares, Ty Halderman
 *  Copyright (C) 1999-2000 by
 *  Jess Haas, Nicolas Kalkhof, Colin Phipps, Florian Schulze
 *  Copyright 2005, 2006 by
 *  Florian Schulze, Colin Phipps, Neil Stevens, Andrey Budko
 *
 *  This program is free software; you can redistribute it and/or
 *  modify it under the terms of the GNU General Public License
 *  as published by the Free Software Foundation; either version 2
 *  of the License, or (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA
 *  02111-1307, USA.
 *
 * DESCRIPTION:
 *  Gamma correction LUT.
 *  Color range translation support
 *  Functions to draw patches (by post) directly to screen.
 *  Functions to blit a block to the screen.
 *
 *-----------------------------------------------------------------------------*/

#ifndef __V_VIDEO__
#define __V_VIDEO__

#include <SDL3/SDL.h>

#include "doomtype.h"
#include "doomdef.h"
// Needed because we are refering to patches.
#include "r_data.h"
#include "dsda/tranmap.h"

//
// VIDEO
//

// DWF 2012-05-10
// SetRatio sets the following global variables based on window geometry and
// user preferences. The integer ratio is hardly used anymore, so further
// simplification may be in order.
void SetRatio(int width, int height);
extern dboolean tallscreen;
extern unsigned int ratio_multiplier, ratio_scale;
extern float gl_ratio;
extern int psprite_offset; // Needed for "tallscreen" modes

#define CENTERY     (SCREENHEIGHT/2)

// Screen 0 is the screen updated by I_Update screen.
// Screen 1 is an extra buffer.

// array of pointers to color translation tables
extern const byte *colrngs[];

// symbolic indices into color translation table pointer array
typedef enum
{
  CR_DEFAULT,
  CR_BRICK,
  CR_TAN,
  CR_GRAY,
  CR_GREEN,
  CR_BROWN,
  CR_GOLD,
  CR_RED,
  CR_BLUE,
  CR_ORANGE,
  CR_YELLOW,
  CR_LIGHTBLUE,
  CR_BLACK,
  CR_PURPLE,
  CR_WHITE,
  CR_HUD_LIMIT,

  // Dark variants
  CR_DARKEN = CR_HUD_LIMIT,
  CR_DARKEN_LIMIT = CR_DARKEN + CR_HUD_LIMIT,

  // Light variants
  CR_LIGHTEN = CR_DARKEN_LIMIT,
  CR_LIGHTEN_LIMIT = CR_LIGHTEN + CR_HUD_LIMIT,

  // Bright variants
  CR_BRIGHT = CR_LIGHTEN_LIMIT,
  CR_BRIGHT_LIMIT = CR_BRIGHT + CR_HUD_LIMIT,

  // Blood
  CR_BLOOD = CR_BRIGHT_LIMIT,
  CR_BLOOD_GRAY = CR_BLOOD,
  CR_BLOOD_GREEN,
  CR_BLOOD_BLUE,
  CR_BLOOD_YELLOW,
  CR_BLOOD_BLACK,
  CR_BLOOD_PURPLE,
  CR_BLOOD_WHITE,
  CR_BLOOD_ORANGE,
  CR_BLOOD_LIMIT,

  // Shadow
  CR_SHADOW = CR_BLOOD_LIMIT,
  CR_LIMIT,
} crange_idx_e;
//jff 1/16/98 end palette color range additions

typedef struct {
  byte *data;          // pointer to the screen content
  dboolean not_on_heap; // if set, no malloc or free is preformed and
                       // data never set to NULL. Used i.e. with SDL doublebuffer.
  int width;           // the width of the surface
  int height;          // the height of the surface, used when mallocing
  int pitch;      // tha actual width of one line, used when mallocing
} screeninfo_t;

typedef enum
{
  FG, // main
  BG,
  WIPE_SRC,
  WIPE_DST,
  WIPE_TEMP,
  NUM_SCREENS,
} screenbuffer_t;

extern screeninfo_t screens[NUM_SCREENS];
extern int          usegamma;

// Varying bit-depth support -POPE
//
// For bilinear filtering, each palette color is pre-weighted and put in a
// table for fast blending operations. These macros decide how many weights
// to create for each color. The lower the number, the lower the blend
// accuracy, which can produce very bad artifacts in texture filtering.
#define VID_NUMCOLORWEIGHTS 64
#define VID_COLORWEIGHTMASK (VID_NUMCOLORWEIGHTS-1)
#define VID_COLORWEIGHTBITS 6

// [XA] size of a single palette within PLAYPAL:
//      256 colors * 3 bytes per color = 768
#define PALETTE_SIZE 768

// [XA] wonder why this was never a constant... silly id. :P
#define NUM_GAMMA_LEVELS 5

// The available bit-depth modes
typedef enum {
  VID_MODESW,
  VID_MODEGL
} video_mode_t;

typedef enum {
  INVULN_SKY_DEFAULT,
  INVULN_SKY_MBF,
  INVULN_SKY_VANILLA,
} invuln_sky_t;

void V_InitMode(video_mode_t mode);

// video mode query interface
dboolean V_IsSoftwareMode(void);
dboolean V_IsOpenGLMode(void);

// [XA] indexed lightmode query interface
dboolean V_IsUILightmodeIndexed(void);
dboolean V_IsAutomapLightmodeIndexed(void);
dboolean V_IsMenuLightmodeIndexed(void);

//jff 4/24/98 loads color translation lumps
const byte *V_GrayInvulnColormap(void);

void V_InitFlexTranTable(void);

// Allocates buffer screens, call before R_Init.
void V_Init (void);

// V_BeginUIDraw
typedef void(*V_BeginUIDraw_f)(void);
extern V_BeginUIDraw_f V_BeginUIDraw;

// V_EndUIDraw
typedef void(*V_EndUIDraw_f)(void);
extern V_EndUIDraw_f V_EndUIDraw;

// V_BeginAutomapDraw
typedef void(*V_BeginAutomapDraw_f)(void);
extern V_BeginAutomapDraw_f V_BeginAutomapDraw;

// V_EndAutomapDraw
typedef void(*V_EndAutomapDraw_f)(void);
extern V_EndAutomapDraw_f V_EndAutomapDraw;

// V_BeginMenuDraw
typedef void(*V_BeginMenuDraw_f)(void);
extern V_BeginMenuDraw_f V_BeginMenuDraw;

// V_EndMenuDraw
typedef void(*V_EndMenuDraw_f)(void);
extern V_EndMenuDraw_f V_EndMenuDraw;

// V_CopyRect
typedef void (*V_CopyRect_f)(int srcscrn, int destscrn,
                             int x, int y,
                             int width, int height,
                             enum patch_translation_e flags);
extern V_CopyRect_f V_CopyRect;

void V_CopyScreen(int srcscrn, int destscrn);

// V_FillRect
typedef void (*V_FillRectGen_f)(int scrn, int x, int y,
                             int width, int height, byte colour);
extern V_FillRectGen_f V_FillRectGen;
#define V_FillRect(x,y,w,h,c) V_FillRectGen(FG,x,y,w,h,c)
#define V_FillRectBG(x,y,w,h,c) V_FillRectGen(BG,x,y,w,h,c)

// V_FillRectTrans
typedef void (*V_FillRectTrans_f)(int scrn, int x, int y,
                             int width, int height, byte colour, int trans);
extern V_FillRectTrans_f V_FillRectTrans;
#define V_FillRectTransMenu(x,y,w,h,c) V_FillRectTrans(FG,x,y,w,h,c,menu_ui_filter_pct)
#define V_FillRectTransMenuBG(x,y,w,h,c) V_FillRectTrans(BG,x,y,w,h,c,menu_ui_filter_pct)

typedef void (*V_FillRectShaded_f)(int x, int y, int width, int height, int start_shade, int end_shade, int vertical);
extern V_FillRectShaded_f V_FillRectShaded;

// CPhipps - patch drawing
// Consolidated into the 3 really useful functions:

typedef enum
{
  PATCH_NORMAL,
  PATCH_FULLSCREEN,
} patch_fullscreen_t;

#define CROP_NULL ((patch_crop_t){0})
#define CROP_NULL_FLOAT ((patch_cropf_t){0.f})
#define SCALE_1X (1.0f)
#define ALPHA_FULL (100)

extern patch_cropf_t V_PatchCropToFloat(patch_crop_t crop);
extern patch_crop_t V_PatchCropToInt(patch_cropf_t crop);

// V_DrawNumPatchGen - Draws the patch from lump num
typedef void (*V_DrawNumPatchGen_f)(int x, int y, int scrn,
                                 int lump, dboolean center, patch_crop_t crop,
                                 int cm, int fade_alpha, float scale,
                                 enum patch_translation_e flags);
extern V_DrawNumPatchGen_f V_DrawNumPatchGen;

typedef void (*V_DrawNumPatchGenPrecise_f)(float x, float y, int scrn,
                                 int lump, dboolean center, patch_cropf_t crop,
                                 int cm, int fade_alpha, float scale,
                                 enum patch_translation_e flags);
extern V_DrawNumPatchGenPrecise_f V_DrawNumPatchGenPrecise;

// V_DrawNumPatch - Draws the patch from lump "num"
#define V_DrawNumPatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNumPatchPrecise(x,y,n,t,f) V_DrawNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNumPatchBG(x,y,n,t,f) V_DrawNumPatchGen(x,y,BG,n,PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)

// V_DrawNamePatch - Draws the patch from lump "name"
#define V_DrawNamePatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNamePatchPrecise(x,y,n,t,f) V_DrawNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNamePatchBG(x,y,n,t,f) V_DrawNumPatchGen(x,y,BG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)

// These functions center patches if width > 320 :
#define V_DrawNumPatchFS(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_FULLSCREEN,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNumPatchPreciseFS(x,y,n,t,f) V_DrawNumPatchGenPrecise(x,y,FG,n,PATCH_FULLSCREEN,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNamePatchFS(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_FULLSCREEN,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawNamePatchPreciseFS(x,y,n,t,f) V_DrawNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_FULLSCREEN,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)

#define V_DrawNumPatchCrop(x,y,n,c,t,f)V_DrawNumPatchGen(x, y, FG, n, PATCH_NORMAL, c, t, ALPHA_FULL, SCALE_1X, f);
#define V_DrawNumPatchCropBG(x,y,n,c,t,f)V_DrawNumPatchGen(x, y, BG, n, PATCH_NORMAL, c, t, ALPHA_FULL, SCALE_1X, f);
#define V_DrawNumPatchPreciseCrop(x,y,n,c,t,f)V_DrawNumPatchGenPrecise(x, y, FG, n, PATCH_NORMAL, c, t, ALPHA_FULL, SCALE_1X, f);
#define V_DrawNamePatchPreciseCrop(x,y,n,c,t,f)V_DrawNumPatchGenPrecise(x, y, FG, W_GetNumForName(n), PATCH_NORMAL, c, t, ALPHA_FULL, SCALE_1X, f);

#define V_DrawFadeNumPatch(x,y,n,t,a,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_NORMAL,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawFadeNumPatchPrecise(x,y,n,t,a,f) V_DrawNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,CROP_NULL_FLOAT,t,a,SCALE_1X,f)
#define V_DrawFadeNamePatch(x,y,n,t,a,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawFadeNamePatchPrecise(x,y,n,t,a,f) V_DrawNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL_FLOAT,t,a,SCALE_1X,f)

#define V_DrawTransNumPatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f|VPT_TRANSMAP)
#define V_DrawTransNamePatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f|VPT_TRANSMAP)

#define V_DrawReverseTransNumPatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f|VPT_TRANSMAP_REVERSE)
#define V_DrawReverseTransNamePatch(x,y,n,t,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f|VPT_TRANSMAP_REVERSE)

// Scaled
#define V_DrawScaledNumPatch(x,y,n,t,s,f) V_DrawNumPatchGen(x,y,FG,n,PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,s,f)
#define V_DrawScaledNumPatchPrecise(x,y,n,t,s,f) V_DrawNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,CROP_NULL_FLOAT,t,ALPHA_FULL,s,f)
#define V_DrawScaledNamePatch(x,y,n,t,s,f) V_DrawNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL,t,ALPHA_FULL,s,f)
#define V_DrawScaledNamePatchPrecise(x,y,n,t,s,f) V_DrawNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,CROP_NULL_FLOAT,t,ALPHA_FULL,s,f)

#define V_DrawScaledNumPatchPreciseCrop(x,y,n,c,t,s,f) V_DrawNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,c,t,ALPHA_FULL,s,f)
#define V_DrawScaledNamePatchPreciseCrop(x,y,n,c,t,s,f) V_DrawNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,c,t,ALPHA_FULL,s,f)

typedef enum
{
  SHADOW_OFF,
  SHADOW_ALWAYS_DEFAULT,
  SHADOW_ALWAYS_RAVEN,
  SHADOW_EXTRA,
} patch_shadow_t;

// V_DrawNumPatchGen - Draws the patch from lump num
typedef void (*V_DrawShadowedNumPatchGen_f)(int x, int y, int scrn,
                                 int lump, dboolean center, int shadowtype,
                                 patch_crop_t crop, int cm, int fade_alpha,
                                 float scale, enum patch_translation_e flags);
extern V_DrawShadowedNumPatchGen_f V_DrawShadowedNumPatchGen;

typedef void (*V_DrawShadowedNumPatchGenPrecise_f)(float x, float y, int scrn,
                                 int lump, dboolean center, int shadowtype,
                                 patch_cropf_t crop, int cm, int fade_alpha,
                                 float scale, enum patch_translation_e flags);
extern V_DrawShadowedNumPatchGenPrecise_f V_DrawShadowedNumPatchGenPrecise;

// V_DrawShadowedNumPatch
#define V_DrawShadowedNumPatch(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNumPatchPrecise(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNamePatch(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNamePatchPrecise(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)

#define V_DrawShadowedNumPatchAdv(x,y,n,s,t,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_NORMAL,s,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNumPatchPreciseAdv(x,y,n,s,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,s,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNamePatchAdv(x,y,n,s,t,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,s,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawShadowedNamePatchPreciseAdv(x,y,n,s,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,s,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)

#define V_DrawScaledShadowedNumPatchPreciseCrop(x,y,n,c,t,s,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,c,t,ALPHA_FULL,s,f)
#define V_DrawScaledShadowedNamePatchPreciseCrop(x,y,n,c,t,s,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_ALWAYS_RAVEN,c,t,ALPHA_FULL,s,f)

// V_DrawMenuNumPatch
#define V_DrawMenuNumPatch(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNumPatchPrecise(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNamePatch(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNamePatchPrecise(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)

#define V_DrawMenuNumPatchFS(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_FULLSCREEN,SHADOW_EXTRA,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNamePatchFS(x,y,n,t,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_FULLSCREEN,SHADOW_EXTRA,CROP_NULL,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNumPatchPreciseFS(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_FULLSCREEN,SHADOW_EXTRA,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)
#define V_DrawMenuNamePatchPreciseFS(x,y,n,t,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_FULLSCREEN,SHADOW_EXTRA,CROP_NULL_FLOAT,t,ALPHA_FULL,SCALE_1X,f)

// V_DrawMenuFadeNumPatch
#define V_DrawMenuFadeNumPatch(x,y,n,t,a,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNumPatchPrecise(x,y,n,t,a,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL_FLOAT,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNamePatch(x,y,n,t,a,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNamePatchPrecise(x,y,n,t,a,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,SHADOW_EXTRA,CROP_NULL_FLOAT,t,a,SCALE_1X,f)

#define V_DrawMenuFadeNumPatchAdv(x,y,n,s,t,a,f) V_DrawShadowedNumPatchGen(x,y,FG,n,PATCH_NORMAL,s,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNumPatchPreciseAdv(x,y,n,s,t,a,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,n,PATCH_NORMAL,s,CROP_NULL_FLOAT,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNamePatchAdv(x,y,n,s,t,a,f) V_DrawShadowedNumPatchGen(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,s,CROP_NULL,t,a,SCALE_1X,f)
#define V_DrawMenuFadeNamePatchPreciseAdv(x,y,n,s,t,a,f) V_DrawShadowedNumPatchGenPrecise(x,y,FG,W_GetNumForName(n),PATCH_NORMAL,s,CROP_NULL_FLOAT,t,a,SCALE_1X,f)


/* cph -
 * Functions to return width & height of a patch.
 * Doesn't really belong here, but is often used in conjunction with
 * this code.
 */
#define V_NamePatchWidth(name) R_NumPatchWidth(W_GetNumForName(name))
#define V_NamePatchHeight(name) R_NumPatchHeight(W_GetNumForName(name))

// e6y
typedef void (*V_FillFlat_f)(int lump, int scrn, int x, int y, int width, int height, enum patch_translation_e flags);
extern V_FillFlat_f V_FillFlat;
#define V_FillNameFlat(flatname, x, y, width, height, flags) \
  V_FillFlat(R_FlatNumForName(flatname), FG, (x), (y), (width), (height), (flags))
#define V_FillNumFlat(lump, x, y, width, height, flags) \
  V_FillFlat((lump), FG, (x), (y), (width), (height), (flags))
#define V_FillNumFlatBG(lump, x, y, width, height, flags) \
  V_FillFlat((lump), BG, (x), (y), (width), (height), (flags))

// FillFlat (with offsets)
#define V_FillNameFlatAdv(flatname, x, y, width, height, x_offset, y_offset, flags) \
  V_FillRaw((firstflat+R_FlatNumForName(flatname)), FG, (x), (y), 64, 64, (width), (height), (x_offset), (y_offset), (flags))
#define V_FillNumFlatAdv(flatname, x, y, width, height, x_offset, y_offset, flags) \
  V_FillRaw((firstflat+flatname), FG, (x), (y), 64, 64, (width), (height), (x_offset), (y_offset), (flags))

// FillRaw
typedef void (*V_FillRaw_f)(int lump, int scrn, int x, int y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags);
extern V_FillRaw_f V_FillRaw;
#define V_FillNameRaw(name, x, y, lumpwidth, lumpheight, width, height, flags) \
  V_FillRaw(W_GetNumForName(name), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), 0, 0, (flags))
#define V_FillNumRaw(lump, x, y, lumpwidth, lumpheight, width, height, flags) \
  V_FillRaw((lump), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), 0, 0, (flags))

// FillRawPrecise
typedef void (*V_FillRawPrecise_f)(int lump, int scrn, float x, float y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags);
extern V_FillRawPrecise_f V_FillRawPrecise;
#define V_FillNameRawPrecise(name, x, y, lumpwidth, lumpheight, width, height, flags) \
  V_FillRawPrecise(W_GetNumForName(name), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), 0, 0, (flags))
#define V_FillNumRawPrecise(lump, x, y, lumpwidth, lumpheight, width, height, flags) \
  V_FillRawPrecise((lump), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), 0, 0, (flags))

// FillRaw (with offsets)
#define V_FillNameRawAdv(name, x, y, lumpwidth, lumpheight, width, height, x_offset, y_offset, flags) \
  V_FillRaw(W_GetNumForName(name), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), (x_offset), (y_offset), (flags))
#define V_FillNumRawAdv(lump, x, y, lumpwidth, lumpheight, width, height, x_offset, y_offset, flags) \
  V_FillRaw((lump), FG, (x), (y), (lumpwidth), (lumpheight), (width), (height), (x_offset), (y_offset), (flags))

typedef void (*V_FillPatch_f)(int lump, int scrn, int x, int y, int width, int height, enum patch_translation_e flags);
extern V_FillPatch_f V_FillPatch;
#define V_FillNamePatch(name, x, y, width, height, flags) \
  V_FillPatch(W_GetNumForName(name), FG, (x), (y), (width), (height), (flags))
#define V_FillNumPatch(lump, x, y, width, height, flags) \
  V_FillPatch((lump), FG, (x), (y), (width), (height), (flags))
#define V_FillNumPatchBG(lump, x, y, width, height, flags) \
  V_FillPatch((lump), BG, (x), (y), (width), (height), (flags))


/* cphipps 10/99: function to tile a flat over the screen */
#define V_DrawBackgroundName(flatname) \
  V_FillNameFlat((flatname), 0, 0, SCREENWIDTH, SCREENHEIGHT, VPT_STRETCH)
#define V_DrawBackgroundNum(lump) \
  V_FillNumFlat((lump), 0, 0, SCREENWIDTH, SCREENHEIGHT, VPT_STRETCH)
  
#define V_DrawBackgroundSwirlName(flatname) \
  V_FillNameFlat((flatname), 0, 0, SCREENWIDTH, SCREENHEIGHT, (enum patch_translation_e)(VPT_STRETCH | VPT_SWIRL))
#define V_DrawBackgroundSwirlNum(lump) \
  V_FillNumFlat((lump), 0, 0, SCREENWIDTH, SCREENHEIGHT, (enum patch_translation_e)(VPT_STRETCH | VPT_SWIRL))

typedef void (*V_DrawShaded_f)(int x, int y, int width, int height, int shade);
extern V_DrawShaded_f V_DrawShaded;

typedef void (*V_DrawDithered_f)(int x, int y, int width, int height);
extern V_DrawDithered_f V_DrawDithered;

// CPhipps - function to set the palette to palette number pal.
void V_TouchPalette(void);
void V_SetPalette(int pal);
void V_SetPlayPal(int playpal_i);
void V_InitPlayPal(void);

void V_SetDynamicPalette(const byte *pal);
void V_ClearDynamicPalette(void);

// Alt-Enter: fullscreen <-> windowed
void V_ToggleFullscreen(void);
void V_ChangeScreenResolution(void);

extern int dsda_MenuTranslucency(void);
extern int dsda_ShadowTranslucency(void);
extern int dsda_ExHudTranslucency(void);

// CPhipps - function to plot a pixel

// V_PlotPixel
typedef void (*V_PlotPixel_f)(int,int,byte);
extern V_PlotPixel_f V_PlotPixel;

typedef struct
{
  int x, y;
  float fx, fy;
} fpoint_t;

typedef struct
{
  fpoint_t a, b;
} fline_t;

// V_DrawLine
typedef void (*V_DrawLine_f)(fline_t* fl, int color);
extern V_DrawLine_f V_DrawLine;

// V_DrawLineWu
typedef void (*V_DrawLineWu_f)(fline_t* fl, int color);
extern V_DrawLineWu_f V_DrawLineWu;

// V_PlotPixelWu
typedef void (*V_PlotPixelWu_f)(int x, int y, byte color, int weight);
extern V_PlotPixelWu_f V_PlotPixelWu;

void V_AllocScreen(screeninfo_t *scrn);
void V_AllocScreens();
void V_FreeScreen(screeninfo_t *scrn);
void V_FreeScreens();

const unsigned char* V_GetPlaypal(void);
void V_FreePlaypal(void);

// [XA] get number of palettes in the current playpal
int V_GetPlaypalCount(void);

SDL_Color V_GetPatchColor (int lumpnum);

// e6y: wide-res
void V_ClearBorderbox(const char* lump, int screenfill);
#define V_ClearBorder(lumpname) \
  V_ClearBorderbox(lumpname, true)
#define V_ClearBorderNoFill(lumpname) \
  V_ClearBorderbox(lumpname, false)

void V_GetWideRect(int *x, int *y, int *w, int *h, enum patch_translation_e flags);

int V_BestColor(const unsigned char *palette, int r, int g, int b);
void V_ZDoomGetColor(const char *string, int *r, int *g, int *b);

// [FG] colored blood and gibs
int V_BloodColor(int blood);

#include "gl_struct.h"

void V_FillRectVPT(int x, int y, int width, int height, byte color, enum patch_translation_e flags);
int V_FillHeightVPT(int y, int height, byte color, enum patch_translation_e flags);

// heretic

void V_DrawRawScreen(const char *lump_name);
void V_DrawRawScreenOffset(const char *lump_name, float x_offset, float y_offset, enum patch_translation_e flags);

#endif
