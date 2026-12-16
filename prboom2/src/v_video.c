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
 *  Gamma correction LUT stuff.
 *  Color range translation support
 *  Functions to draw patches (by post) directly to screen.
 *  Functions to blit a block to the screen.
 *
 *-----------------------------------------------------------------------------
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include <assert.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>

#include "am_map.h"
#include "doomdef.h"
#include "doomstat.h"
#include "r_main.h"
#include "r_draw.h"
#include "r_patch.h"
#include "r_swirl.h"
#include "m_bbox.h"
#include "w_wad.h"   /* needed for color translation lump lookup */
#include "v_video.h"
#include "i_video.h"
#include "lprintf.h"
#include "st_stuff.h"
#include "e6y.h"

#include "dsda/animinfo.h"
#include "dsda/configuration.h"
#include "dsda/cr_table.h"
#include "dsda/exhud.h"
#include "dsda/global.h"
#include "dsda/palette.h"
#include "dsda/settings.h"
#include "dsda/stretch.h"
#include "dsda/tranmap.h"
#include "dsda/text_color.h"
#include "dsda/mapinfo/hexen.h"

// DWF 2012-05-10
// SetRatio sets the following global variables based on window geometry and
// user preferences. The integer ratio is hardly used anymore, so further
// simplification may be in order.
dboolean tallscreen;
unsigned int ratio_multiplier, ratio_scale;
float gl_ratio;
int psprite_offset; // Needed for "tallscreen" modes


// Each screen is [SCREENWIDTH*SCREENHEIGHT];
screeninfo_t screens[NUM_SCREENS];

/* jff 4/24/98 initialize this at runtime */
const byte *colrngs[CR_LIMIT];
static byte *color_translation_table;
static byte ui_shademap[31][256];
static byte gray_invuln_colormap[256];

int usegamma;

int V_BloodColor(int blood)
{
  if (blood < 1 || blood > 8)
    return 0;

  return CR_BLOOD + blood - 1;
}

// haleyjd: DOSDoom-style single translucency lookup-up table
// generation code. This code has a 32k (plus a bit more)
// footprint but allows a much wider range of translucency effects
// than BOOM-style translucency. This will be used for particles,
// for variable mapthing trans levels, and for screen patches.

// haleyjd: Updated 06/21/08 to use 32k lookup, mainly to fix
// additive translucency. Note this code is included in Odamex and
// so it can be considered GPL as used here, rather than BSD. But,
// I don't care either way. It is effectively dual-licensed I suppose.

unsigned int Col2RGB8[65][256];
byte RGB32k[32][32][32];

#define MAKECOLOR(a) (((a)<<3)|((a)>>2))

void V_InitFlexTranTable(void)
{
  static int flexTranInit = false;

  if (!flexTranInit)
  {
    int r, g, b, x, y, pos;
    const unsigned char *palette = V_GetPlaypal();

    // mark that we've initialized the flex tran table
    flexTranInit = true;

    // build RGB table
    for(r = 0; r < 32; r++)
    {
      for(g = 0; g < 32; g++)
      {
        for(b = 0; b < 32; b++)
        {
          RGB32k[r][g][b] = V_BestColor(palette,
            MAKECOLOR(r), MAKECOLOR(g), MAKECOLOR(b));
        }
      }
    }

    // build lookup table
    for(x = 0; x < 65; x++)
    {
      pos = 0;
      for(y = 0; y < 256; y++)
      {
        Col2RGB8[x][y] =
          (((palette[pos + 0] * x) >> 4) << 20) |
          ((palette[pos + 1] * x) >> 4) |
          (((palette[pos + 2] * x) >> 4) << 10);

        pos += 3;
      }
    }
  }
}

//
// Shade Colormap - Used by Heretic Stbar and Automap/menu fade
//

static const byte *V_ShadeColormap(int shade)
{
  shade = CLAMP(shade, 0, 30);  // 31 is invuln
  return ui_shademap[shade];
}

static void V_UpdateShadeColormap(void)
{
  int i;
  const byte *playpal = V_GetPlaypal();

  for (i = 0; i < 256; ++i)
  {
    int shade;
    int r = playpal[i * 3 + 0];
    int g = playpal[i * 3 + 1];
    int b = playpal[i * 3 + 2];

    ui_shademap[0][i] = i;

    for (shade = 1; shade <= 30; ++shade)
    {
      int light = 30 - shade;

      ui_shademap[shade][i] = V_BestColor(
        playpal,
        r * light / 30,
        g * light / 30,
        b * light / 30
      );
    }
  }
}

static void V_UpdateInvulnColormap(void)
{
  int i;
  const byte *playpal = V_GetPlaypal();

  for (i = 0; i < 256; ++i)
  {
    int r = playpal[i * 3 + 0];
    int g = playpal[i * 3 + 1];
    int b = playpal[i * 3 + 2];
    int gray = (r * 299 + g * 587 + b * 114) / 1000;

    gray_invuln_colormap[i] = V_BestColor(playpal, gray, gray, gray);
  }
}

static void V_UpdateColormaps(void)
{
  V_UpdateShadeColormap();    // Update automap / menu overlay
  V_UpdateInvulnColormap();   // Update gray invulnerability
}

const byte *V_GrayInvulnColormap(void)
{
  return gray_invuln_colormap;
}

static void V_UpdateColorTranslation(void)
{
  int i;

  if (color_translation_table)
    Z_Free(color_translation_table);

  color_translation_table = dsda_GenerateCRTable();

  for (i = 0; i < CR_LIMIT; ++i)
    colrngs[i] = color_translation_table + 256 * i;

  dsda_RefreshTextColors();
}

//
// V_CopyRect
//
// Copies a source rectangle in a screen buffer to a destination
// rectangle in another screen buffer. Source origin in srcx,srcy,
// destination origin in destx,desty, common size in width and height.
// Source buffer specfified by srcscrn, destination buffer by destscrn.
//
// Marks the destination rectangle on the screen dirty.
//
// No return.
//
static void FUNC_V_CopyRect(int srcscrn, int destscrn,
                int x, int y, int width, int height,
                enum patch_translation_e flags)
{
  byte *src;
  byte *dest;

  if (flags & VPT_STRETCH_MASK)
  {
    stretch_param_t *params;
    int sx = x;
    int sy = y;

    params = dsda_StretchParams(flags);

    x  = params->video->x1lookup[x];
    y  = params->video->y1lookup[y];
    width  = params->video->x2lookup[sx + width - 1] - x + 1;
    height = params->video->y2lookup[sy + height - 1] - y + 1;
    x += params->deltax1;
    y += params->deltay1;
  }

  if (x < 0)
  {
    width += x;
    x = 0;
  }

  if (x + width > SCREENWIDTH)
  {
    width = SCREENWIDTH - x;
  }

  if (y < 0)
  {
    height += y;
    y = 0;
  }

  if (y + height > SCREENHEIGHT)
  {
    height = SCREENHEIGHT - y;
  }

  if (width <= 0 || height <= 0)
  {
    return;
  }

  src = screens[srcscrn].data + y + x*screens[srcscrn].pitch;
  dest = screens[destscrn].data + y + x*screens[destscrn].pitch;

  for ( ; width > 0 ; width--)
    {
      memcpy (dest, src, height);
      src += screens[srcscrn].pitch;
      dest += screens[destscrn].pitch;
    }
}

static void FUNC_V_FillRaw(int lump, int scrn, int x, int y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  int x0, y0;
  int x1, y1;
  int w, h;
  int xoff, yoff;
  
  // Clipping Stuff
  {
    x0 = x;
    y0 = y;
    x1 = x + width;
    y1 = y + height;

    if (x0 < 0)
      x0 = 0;

    if (y0 < 0)
      y0 = 0;

    if (x1 > SCREENWIDTH)
      x1 = SCREENWIDTH;

    if (y1 > SCREENHEIGHT)
      y1 = SCREENHEIGHT;

    w = x1 - x0;
    h = y1 - y0;

    if (w <= 0 || h <= 0)
      return;

    xoff = x0 - x + x_offset;
    yoff = y0 - y + y_offset;
  }

  // Actual Drawing Stuff
  {
    int sx, sy, src_x_offset, src_y_offset;
    const byte *data;
    int pitch = screens[scrn].pitch;
    byte *dest = screens[scrn].data + x0 * pitch + y0;
    dboolean swirling_flat = flags & VPT_SWIRL;
    const byte *row;

    // Ratio Correction
    stretch_param_t* stretch = dsda_StretchParams(flags);
    float ratio_x = stretch->video->width / 320.f;
    float ratio_y = stretch->video->height / 200.f;
    
    // Swirl?
    if (swirling_flat)
      data = R_DistortedFlat(lump, true);
    else
      data = W_LumpByNum(lump);

    for (sx = 0; sx < w; ++sx)
    {
      src_x_offset = (int)((sx + xoff) / ratio_x) % lumpwidth;

      for (sy = 0; sy < h; ++sy)
      {
        src_y_offset = (int)((sy + yoff) / ratio_y) % lumpheight;
        row = data + src_y_offset * lumpwidth;
        dest[sx * pitch + sy] = row[src_x_offset];
      }
    }
  }
}

patch_cropf_t V_PatchCropToFloat(patch_crop_t crop)
{
  return (patch_cropf_t){
    (float)crop.top,
    (float)crop.bottom,
    (float)crop.left,
    (float)crop.right
  };
}

patch_crop_t V_PatchCropToInt(patch_cropf_t crop)
{
  return (patch_crop_t){
    (int)crop.top,
    (int)crop.bottom,
    (int)crop.left,
    (int)crop.right
  };
}

static void FUNC_V_FillRawPrecise(int lump, int scrn, float x, float y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  FUNC_V_FillRaw(lump, scrn, (int)x, (int)y, lumpwidth, lumpheight, width, height, x_offset, y_offset, flags);
}

static void FUNC_V_FillFlat(int lump, int scrn, int x, int y, int width, int height, enum patch_translation_e flags)
{
  FUNC_V_FillRaw(lump + firstflat, scrn, x, y, 64, 64, width, height, x, y, flags);
}

static void FUNC_V_FillPatch(int lump, int scrn, int x, int y, int width, int height, enum patch_translation_e flags)
{
  int sx, sy, w, h;
  patch_crop_t crop = {0};

  w = R_NumPatchWidth(lump);
  h = R_NumPatchHeight(lump);

  for (sy = y; sy < y + height; sy += h)
  {
    int remaining_height = (y + height) - sy;
    int patch_draw_height = MIN(h, remaining_height);

    for (sx = x; sx < x + width; sx += w)
    {
      int remaining_width = (x + width) - sx;
      int patch_draw_width = MIN(w, remaining_width);

      crop.right  = w - patch_draw_width;    // pixels to crop from right
      crop.bottom = h - patch_draw_height;   // pixels to crop from bottom

      V_DrawNumPatchCropBG(sx, sy, lump, crop, CR_DEFAULT, flags);
    }
  }
}

//
// V_Init
//
// Allocates the 4 full screen buffers in low DOS memory
// No return
//

void V_Init (void)
{
  int  i;

  // reset the all
  for (i = 0; i<NUM_SCREENS; i++) {
    screens[i].data = NULL;
    screens[i].not_on_heap = false;
    screens[i].width = 0;
    screens[i].height = 0;
    screens[i].pitch = 0;
  }
}

//
// V_DrawMemPatch
//
// CPhipps - unifying patch drawing routine, handles all cases and combinations
//  of stretching, flipping and translating
//
// This function is big, hopefully not too big that gcc can't optimise it well.
// In fact it packs pretty well, there is no big performance lose for all this merging;
// the inner loops themselves are just the same as they always were
// (indeed, laziness of the people who wrote the 'clones' of the original V_DrawPatch
//  means that their inner loops weren't so well optimised, so merging code may even speed them).
//

static void V_GetPatchCropColumns(const rpatch_t *patch, patch_crop_t crop,
                                  int flags, int *start_col, int *end_col)
{
  int w = patch->width - 1;

  *start_col = crop.left;
  *end_col = patch->width - crop.right - 1;

  if (flags & VPT_FLIP)
  {
    int tmp = *start_col;
    *start_col = w - *end_col;
    *end_col = w - tmp;
  }
}

static dboolean V_CropPatchPost(const rpatch_t *patch, const rpost_t *post,
                                patch_crop_t crop, int *draw_start, int *draw_end)
{
  int post_start = post->topdelta;
  int post_end = post_start + post->length;
  int crop_end = patch->height - crop.bottom;

  *draw_start = post_start < crop.top ? crop.top : post_start;
  *draw_end = post_end > crop_end ? crop_end : post_end;

  return *draw_end > *draw_start;
}

static void V_DrawPatch(int x, int y, int scrn, const rpatch_t *patch,
        const byte *transmap, const byte *colortr, patch_crop_t crop,
        enum patch_translation_e flags)
{
    int    col;
    int    pitch = screens[scrn].pitch;
    int    w = patch->width;
    int    start_col, end_col;
    int    y_start = y + crop.top;
    int    y_end = y + patch->height - crop.bottom;
    int    y_limit = (flags & VPT_STRETCH) ? 200 : SCREENHEIGHT;

    int TR = flags & VPT_COLOR;
    int TL = flags & VPT_TRANSMAP;
    int REVERSE_TL = flags & VPT_TRANSMAP_REVERSE;

    // Crop top to the vertical screen bounds
    if (y_start < 0)
      crop.top = -y;

    if (y_end > y_limit)
      crop.bottom = y + patch->height - y_limit;

    w--; // CPhipps - note: w = width-1 now, speeds up flipping

    V_GetPatchCropColumns(patch, crop, flags, &start_col, &end_col);

    for (col = start_col; col <= end_col; col++) {
      int i;
      int screen_x = x + col;
      const int colindex = (flags & VPT_FLIP) ? (w - col) : (col);
      const rcolumn_t *column = R_GetPatchColumn(patch, colindex);
      byte *destcolumn;

      if (screen_x < 0)
        continue;
      if (screen_x >= SCREENWIDTH)
        break;

      destcolumn = screens[scrn].data + screen_x * pitch;

      // step through the posts in a column
      for (i=0; i<column->numPosts; i++) {
        const rpost_t *post = &column->posts[i];
        int draw_start, draw_end;
        const byte *source;
        byte *dest;
        int count;

        if (!V_CropPatchPost(patch, post, crop, &draw_start, &draw_end))
          continue;

        // killough 2/21/98: Unrolled and performance-tuned
        source = column->pixels + draw_start;
        dest = destcolumn + y + draw_start;
        count = draw_end - draw_start;

     // both translucent and color translated
        if (TR && TL) {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              s0 = transmap[(dest[0] << 8) + colortr[s0]];
              s1 = transmap[(dest[1] << 8) + colortr[s1]];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              s0 = transmap[(dest[0] << 8) + colortr[s0]];
              s1 = transmap[(dest[1] << 8) + colortr[s1]];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = transmap[(*dest<<8)+colortr[*source++]];
              dest++;
            } while (--count);
        }
     // both reverse translucent and color translated
        else if (TR && REVERSE_TL) {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              s0 = transmap[dest[0] + (colortr[s0] << 8)];
              s1 = transmap[dest[1] + (colortr[s1] << 8)];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              s0 = transmap[dest[0] + (colortr[s0] << 8)];
              s1 = transmap[dest[1] + (colortr[s1] << 8)];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = transmap[*dest + (colortr[*source] << 8)];
              source++;
              dest++;
            } while (--count);
        }
    // color translated patch
        else if (TR) {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              s0 = colortr[s0];
              s1 = colortr[s1];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              s0 = colortr[s0];
              s1 = colortr[s1];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = colortr[*source++];
              dest++;
            } while (--count);
        }
    // reverse translucent patch
        else if (REVERSE_TL) {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              s0 = transmap[(dest[0] << 8) + s0];
              s1 = transmap[(dest[1] << 8) + s1];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              s0 = transmap[(dest[0] << 8) + s0];
              s1 = transmap[(dest[1] << 8) + s1];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = transmap[*dest+(*source<<8)];
              source++;
              dest++;
            } while (--count);
        }
    // translucent patch
        else if (TL) {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              s0 = transmap[(dest[0] << 8) + s0];
              s1 = transmap[(dest[1] << 8) + s1];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              s0 = transmap[(dest[0] << 8) + s0];
              s1 = transmap[(dest[1] << 8) + s1];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = transmap[(*dest<<8)+*source++];
              dest++;
            } while (--count);
        }
    // normal patch
        else {
          if ((count-=4)>=0)
            do {
              register byte s0,s1;
              s0 = source[0];
              s1 = source[1];
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
              s0 = source[2];
              s1 = source[3];
              source += 4;
              dest[0] = s0;
              dest[1] = s1;
              dest += 2;
            } while ((count-=4)>=0);
          if (count+=4)
            do {
              *dest = *source++;
              dest++;
            } while (--count);
        }
      }
    }
}

//
//
// V_StretchX() / V_StretchY()
//
// Convert coordinates from 320×200 into framebuffer coordinates
//
//

static int V_StretchX(float x, const stretch_param_t *params)
{
  int scaled_start, scaled_end, scaled_pixel_width;
  float subpixel_pos;

  // find the pixel for lookups (since they use ints)
  float ix_f = floorf(x);
  int ix = (int)ix_f;

  // if outside 320 range...
  if (x < 0.0f || x > 320.0f)
    return (int)lroundf(x * (params->video->width / 320.0f));

  scaled_start = params->video->x1lookup[ix];
  scaled_end   = params->video->x2lookup[ix];

  // If exactly at 320...
  if (ix == 320)
    return scaled_start;

  // If in traditional 320x200 space
  subpixel_pos = x - ix;
  scaled_pixel_width = (scaled_end - scaled_start + 1);

  return scaled_start + (int)lroundf(subpixel_pos * scaled_pixel_width);
}

static int V_StretchY(float y, const stretch_param_t *params)
{
  int scaled_start, scaled_end, scaled_pixel_height;
  float subpixel_pos;

  // find the pixel for lookups (since they use ints)
  float iy_f = floorf(y);
  int iy = (int)iy_f;

  // if outside 200 range...
  if (y < 0.0f || y > 200.0f)
    return (int)lroundf(y * params->video->height / 200.0f);

  scaled_start = params->video->y1lookup[iy];
  scaled_end   = params->video->y2lookup[iy];

  // If exactly at 200...
  if (iy == 200)
    return scaled_start;

  // If in traditional 320x200 space
  subpixel_pos = y - iy;
  scaled_pixel_height = (scaled_end - scaled_start + 1);

  return scaled_start + (int)lroundf(subpixel_pos * scaled_pixel_height);
}

//
//
// V_GetStretchPatchX() / V_GetStretchPatchY()
//
// Keep int lookup scaling + add subpixel offset
//
//

static int V_GetStretchPatchX(float x, float offset, const stretch_param_t *params,
                              float scale, dboolean precise, dboolean stretch)
{
  int ix;
  float ix_f;
  int scaled_offset;
  int subpixel_offset;
  float scaled_offset_f;

  if (!stretch)
  {
    scaled_offset_f = ceilf(x + offset * scale);
    return (int)scaled_offset_f;
  }

  // find the pixel for lookups (since they use ints)
  ix_f = floorf(x);
  ix = (int)ix_f;

  // Scale offset directly for precise / resized patches
  if (precise || scale != 1.0f)
  {
    scaled_offset_f = ceilf(offset * scale * (params->video->width / 320.0f));
    scaled_offset = (int)scaled_offset_f;
    return V_StretchX(x, params) + scaled_offset;
  }

  // Keep int lookup scaling + add subpixel offset
  subpixel_offset = V_StretchX(x, params) - V_StretchX((float)ix, params);
  return V_StretchX(ix + offset, params) + subpixel_offset;
}

static int V_GetStretchPatchY(float y, float offset, const stretch_param_t *params,
                              float scale, dboolean precise, dboolean stretch)
{
  int iy;
  float iy_f;
  int scaled_offset;
  int subpixel_offset;
  float scaled_offset_f;

  if (!stretch)
  {
    scaled_offset_f = ceilf(y + offset * scale);
    return (int)scaled_offset_f;
  }

  // find the pixel for lookups (since they use ints)
  iy_f = floorf(y);
  iy = (int)iy_f;

  // Scale offset directly for precise / resized patches
  if (precise || scale != 1.0f)
  {
    scaled_offset_f = ceilf(offset * scale * (params->video->height / 200.0f));
    scaled_offset = (int)scaled_offset_f;
    return V_StretchY(y, params) + scaled_offset;
  }

  // Keep int lookup scaling + add subpixel offset
  subpixel_offset = V_StretchY(y, params) - V_StretchY((float)iy, params);
  return V_StretchY(iy + offset, params) + subpixel_offset;
}

static patch_crop_t V_GetPatchStretchCrop(float x, float y, const rpatch_t *patch,
        patch_cropf_t crop, float scale, dboolean precise,
        stretch_param_t *params, enum patch_translation_e flags, dboolean stretch)
{
  patch_crop_t crop_stretch;
  int crop_deltay1 = params->deltay1;

  crop_stretch.top    = V_GetStretchPatchY(y, (float)crop.top, params, scale, precise, stretch);
  crop_stretch.bottom = V_GetStretchPatchY(y, (float)(patch->height - crop.bottom), params, scale, precise, stretch);
  crop_stretch.left   = V_GetStretchPatchX(x, (float)crop.left, params, scale, precise, stretch);
  crop_stretch.right  = V_GetStretchPatchX(x, (float)(patch->width - crop.right), params, scale, precise, stretch);

  if (TOP_ALIGNMENT(flags & VPT_STRETCH_MASK))
    crop_deltay1 += global_patch_top_offset;

  if (stretch)
  {
    crop_stretch.left   += params->deltax1;
    crop_stretch.right  += params->deltax2;
    crop_stretch.top    += crop_deltay1;
    crop_stretch.bottom += crop_deltay1;
  }

  return crop_stretch;
}

static void V_DrawPatchStretch(float fx, float fy, int scrn, const rpatch_t *patch,
        const byte *transmap, const byte *colortr,
        patch_cropf_t crop, float scale, dboolean precise,
        enum patch_translation_e flags)
{
    // CPhipps - move stretched patch drawing code here
    //         - reformat initialisers, move variables into inner blocks

    int   col;
    int   w = (patch->width << 16) - 1; // CPhipps - -1 for faster flipping
    int   left, right, top, bottom;
    int   fuzzheight = 1;
    int   DXI, DYI;
    int   deltay1;
    dboolean stretch = flags & VPT_STRETCH_MASK;
    R_DrawColumn_f colfunc;
    draw_column_vars_t dcvars;
    draw_vars_t olddrawvars = drawvars;
    stretch_param_t *params = dsda_StretchParams(flags);

    int TR = flags & VPT_COLOR;
    int TL = flags & VPT_TRANSMAP;
    int REVERSE_TL = flags & VPT_TRANSMAP_REVERSE;
    int fuzz = flags & VPT_FUZZ;

    // If not 1.0 scale, use precise logic
    if (scale != 1.0f)
      precise = true;

    // [AR] Convert to non-precise coordinates
    if (!(flags & VPT_STRETCH_MASK) && !precise)
    {
      fx = (float)(int)fx;
      fy = (float)(int)fy;
    }

    R_SetDefaultDrawColumnVars(&dcvars);

    drawvars.topleft = screens[scrn].data;
    drawvars.pitch = screens[scrn].pitch;

    if (fuzz) {
      R_SetFuzzColumnMode();
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_FUZZ, RDRAW_FILTER_NONE);
      dcvars.colormap = NULL;
    }
    else if (TR && TL) {     // both translucent and color translated
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_TRTL, RDRAW_FILTER_NONE);
      dcvars.translation = colortr;
      tranmap = transmap;
    }
    else if (TR && REVERSE_TL) {     // both translucent and color translated
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_ALT_TRTL, RDRAW_FILTER_NONE);
      dcvars.translation = colortr;
      tranmap = transmap;
    }
    else if (TR) {    // color translated patch
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_TRANSLATED, RDRAW_FILTER_NONE);
      dcvars.translation = colortr;
    }
    else if (REVERSE_TL) {     // both translucent and color translated
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_ALT_TL, RDRAW_FILTER_NONE);
      tranmap = transmap;
    }
    else if (TL) {    // translucent patch
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_TRANSLUCENT, RDRAW_FILTER_NONE);
      tranmap = transmap;
    }
    else {    // normal patch
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_STANDARD, RDRAW_FILTER_NONE);
    }

    DXI = MAX(1, (int)lroundf((stretch ? params->video->xstep : FRACUNIT) / scale));
    DYI = MAX(1, (int)lroundf((stretch ? params->video->ystep : FRACUNIT) / scale));

    // Convert crop into stretched screen-space
    dcvars.crop = V_GetPatchStretchCrop(fx, fy, patch, crop, scale, precise, params, flags, stretch);

    // Get full patch bounds for source stepping
    top     = V_GetStretchPatchY(fy, 0.0f, params, scale, precise, stretch);
    bottom  = V_GetStretchPatchY(fy, (float)patch->height, params, scale, precise, stretch) - 1;
    left    = V_GetStretchPatchX(fx, 0.0f, params, scale, precise, stretch);
    right   = V_GetStretchPatchX(fx, (float)patch->width, params, scale, precise, stretch) - 1;

    deltay1 = stretch ? params->deltay1 : 0;

    if (TOP_ALIGNMENT(flags & VPT_STRETCH_MASK))
      deltay1 += global_patch_top_offset;

    if (stretch)
    {
      left   += params->deltax1;
      right  += params->deltax2;
    }
    top    += deltay1;
    bottom += deltay1;

    dcvars.texheight = patch->height;
    dcvars.iscale = DYI;
    dcvars.drawingmasked = MAX(patch->width, patch->height);

    if (fuzz) {
      dcvars.drawingmasked = 1;
      fuzzheight = dcvars.crop.bottom - dcvars.crop.top + 1;

      if (fuzzheight < 1)
        fuzzheight = 1;

      R_ResetFuzzCol(fuzzheight);
    }

    col = 0;

    for (dcvars.x=left; dcvars.x<=right; dcvars.x++, col+=DXI) {
      int i;
      const int colindex = (flags & VPT_FLIP) ? ((w - col)>>16): (col>>16);
      const rcolumn_t *column = R_GetPatchColumn(patch, colindex);
      const rcolumn_t *prevcolumn = R_GetPatchColumn(patch, colindex-1);
      const rcolumn_t *nextcolumn = R_GetPatchColumn(patch, colindex+1);

      // ignore this column if it's to the left of our clampRect
      if (dcvars.x < 0)
        continue;
      if (dcvars.x >= SCREENWIDTH)
        break;

      // don't draw past patch crop
      if (dcvars.x < dcvars.crop.left)
        continue;
      if (dcvars.x >= dcvars.crop.right)
        break;

      if (fuzz)
        R_CheckFuzzCol(dcvars.x, fuzzheight);

      // step through the posts in a column
      for (i=0; i<column->numPosts; i++) {
        const rpost_t *post = &column->posts[i];
        dboolean clipped_top = false;
        int yoffset = 0;

        // Unstretched fuzz patch
        if (!(flags & VPT_STRETCH_MASK) && !precise)
        {
          int y = (int)fy;

          dcvars.yl = y + post->topdelta;
          dcvars.yh = ((((y + post->topdelta + post->length) << 16) - (FRACUNIT>>1))>>FRACBITS);
        }
        // [AR] Convert post bounds into stretched screen-space
        // This is more precise over the old int method
        else
        {
          dcvars.yl = V_GetStretchPatchY(fy, (float)post->topdelta, params, scale, precise, stretch) + deltay1;
          dcvars.yh = V_GetStretchPatchY(fy, (float)(post->topdelta + post->length), params, scale, precise, stretch) - 1 + deltay1;
        }
        dcvars.edgeslope = post->slope;

        if ((dcvars.yh < 0) || (dcvars.yh < top))
          continue;
        if ((dcvars.yl >= SCREENHEIGHT) || (dcvars.yl >= bottom))
          continue;

        if (dcvars.yh >= bottom) {
          //dcvars.yh = bottom-1;
          dcvars.edgeslope &= ~RDRAW_EDGESLOPE_BOT_MASK;
        }
        if (dcvars.yh >= SCREENHEIGHT) {
          dcvars.yh = SCREENHEIGHT-1;
          dcvars.edgeslope &= ~RDRAW_EDGESLOPE_BOT_MASK;
        }

        if (dcvars.yl < 0) {
          float offset = ceilf((0 - dcvars.yl) * 200.0f / params->video->height / scale);
          yoffset = (int)offset;
          clipped_top = true;
          dcvars.yl = 0;
          dcvars.edgeslope &= ~RDRAW_EDGESLOPE_TOP_MASK;
        }
        if (dcvars.yl < top) {
          float offset = ceilf((top - dcvars.yl) * 200.0f / params->video->height / scale);
          yoffset = (int)offset;
          clipped_top = true;
          dcvars.yl = top;
          dcvars.edgeslope &= ~RDRAW_EDGESLOPE_TOP_MASK;
        }

        // [AR] Fix precise clipping on the top of the screen
        if (clipped_top && precise)
        {
          int64_t sourcefrac = (int64_t)(dcvars.yl - top) * DYI;

          yoffset = (int)(sourcefrac >> FRACBITS) - post->topdelta;
          yoffset = MAX(0, yoffset);
        }

        dcvars.source = column->pixels + post->topdelta + yoffset;
        dcvars.prevsource = prevcolumn ? prevcolumn->pixels + post->topdelta + yoffset: dcvars.source;
        dcvars.nextsource = nextcolumn ? nextcolumn->pixels + post->topdelta + yoffset: dcvars.source;

        dcvars.texturemid = -((dcvars.yl-centery)*dcvars.iscale);

        //e6y
        if (precise) // [AR] Precise bounds already account for deltay1
          dcvars.dy = top;
        else
          dcvars.dy = deltay1;
        dcvars.flags |= DRAW_COLUMN_ISPATCH;

        colfunc(&dcvars);
      }
    }

    drawvars = olddrawvars;
}

typedef struct {
  dboolean active;
  int trans;          // final translucency
  int trans_base;     // initial translucency
  int shadow_offset;
  const byte *colortr;
  const byte *transmap;
  enum patch_translation_e flags;
} v_patchinfo_t;

#define NO_TRANS -1

static void V_SetTransmap(v_patchinfo_t *p, int shadowtype, dboolean is_shadow, int fade_alpha) {
  extern int dsda_ExHudTranslucency(void);
  int final_trans;

  p->trans_base = 100;
  p->trans = NO_TRANS;
  p->transmap = NULL;

  // Add translucency
  if (is_shadow)
  {
    p->trans_base = (shadowtype == SHADOW_ALWAYS_RAVEN) ? shadow_raven_filter_pct : shadow_ui_filter_pct;

    // Shadow always has translucency
    if (!(p->flags & VPT_TRANSMAP))
      p->flags |= VPT_TRANSMAP;
  }
  else
  {
    if (p->flags & VPT_TRANSMAP)
      p->trans_base = tran_filter_pct;
    else if (p->flags & VPT_TRANSMAP_REVERSE)
      p->trans_base = tran_filter_pct; // software already reverses through render path
  }

  // ExHUD translucency logic
  if ((p->flags & VPT_EX_TRANS) && dsda_ExHudTranslucency())
  {
    if (is_shadow)
      p->trans_base = (shadowtype == SHADOW_ALWAYS_RAVEN) ? exhud_shadow_raven_filter_pct : exhud_shadow_ui_filter_pct;
    else if (p->flags & VPT_TRANSMAP)
      p->trans_base = exhud_tran_filter_pct;
    else if (p->flags & VPT_TRANSMAP_REVERSE)
      p->trans_base = exhud_tran_reverse_filter_pct;
    else
      p->trans_base = exhud_opaque_filter_pct;

    // If using ExHUD translucency, make sure translucency is active
    if (!(p->flags & VPT_TRANSMAP))
      p->flags |= VPT_TRANSMAP;
  }

  if (p->trans_base >= 99) p->trans_base = 100;
  if (p->trans_base <= 1)  p->trans_base = 0;

  // Do fade logic
  {
    fade_alpha = CLAMP(fade_alpha, 0, 100);

    if (fade_alpha >= 100)
      final_trans = p->trans_base;
    else if (fade_alpha <= 0)
      final_trans = 0;
    else
      final_trans = (p->trans_base * fade_alpha + 50) / 100;
  }

  // Set translucency
  p->trans = final_trans;

  // If fade, add translucency
  if (p->trans > 0 && p->trans < 99)
  {
    if (!(p->flags & VPT_TRANSMAP))
      p->flags |= VPT_TRANSMAP;
  }

  // if close, just go with 100
  if (p->trans >= 99)
  {
    p->trans = NO_TRANS;
    p->flags &= ~(VPT_TRANSMAP | VPT_TRANSMAP_REVERSE);
    p->transmap = NULL;
  }
  // Invisible
  else if (p->trans <= 0)
  {
    p->trans = 0;
    p->transmap = NULL;
  }

  if (p->trans > 0 && p->trans != NO_TRANS)
    p->transmap = dsda_TranMap_Custom(p->trans);
}

v_patchinfo_t V_GetMainDrawInfo(int cm, enum patch_translation_e flags, int fade_alpha)
{
  v_patchinfo_t patch = { 0 };

  patch.flags = flags;

  // color translation
  if (cm == CR_DEFAULT)
    patch.colortr = &colormaps[0][0];
  else if (cm == CR_SHADOW)
    patch.colortr = colrngs[CR_SHADOW];
  else if (cm == CR_LIGHTEN)
    patch.colortr = colrngs[CR_LIGHTEN];
  else if (cm == CR_BRIGHT)
    patch.colortr = colrngs[CR_BRIGHT];
  else if (cm == CR_DARKEN)
    patch.colortr = &colormaps[0][256 * 15];
  else if (cm < CR_LIMIT)
    patch.colortr = colrngs[cm];
  else
    patch.colortr = translationtables + 256*((cm - CR_LIMIT) - 1);

  // CPhipps - null translation pointer => no translation
  if (!patch.colortr)
    patch.flags &= ~VPT_COLOR;

  V_SetTransmap(&patch, 0, false, fade_alpha);

  return patch;
}

static int V_GetShadowOffset(int shadowtype)
{
  if (shadowtype == SHADOW_ALWAYS_RAVEN)
    return 2;
  else if ((shadowtype == SHADOW_ALWAYS_DEFAULT) ||
           (shadowtype == SHADOW_EXTRA && dsda_ShadowTranslucency()))
    return 1;

  return 0;
}

v_patchinfo_t V_GetShadowDrawInfo(int shadowtype, enum patch_translation_e flags, int fade_alpha) {
  v_patchinfo_t shadow = { 0 };

  shadow.shadow_offset = V_GetShadowOffset(shadowtype);

  if (!shadowtype || !shadow.shadow_offset)
  {
    shadow.shadow_offset = 0;
    shadow.active = false;
    return shadow;
  }

  shadow.active = true;
  shadow.colortr = colrngs[CR_SHADOW];
  shadow.flags = flags | VPT_SHADOW;

  // Shadow always has color
  if (!(shadow.flags & VPT_COLOR))
    shadow.flags |= VPT_COLOR;

  V_SetTransmap(&shadow, shadowtype, true, fade_alpha);

  return shadow;
}

static void V_DrawMemPatch(float fx, float fy, int scrn, const rpatch_t *patch,
        dboolean precise, dboolean center, int shadowtype, patch_cropf_t crop,
        int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  v_patchinfo_t patchinfo  = {0};
  v_patchinfo_t shadowinfo = {0};
  float shadow_x, shadow_y;
  int fuzz = flags & VPT_FUZZ;

  // If not 1.0 scale, use precise logic
  if (scale != 1.0f)
    precise = true;

  // Avoid out-of-bounds errors for full transparent patches
  if (patch->flags & PATCH_ISEMPTY || scale <= 0.0f)
    return;

  // Apply scaled patch offsets
  if (!(flags & VPT_NOOFFSET))
  {
    fy -= patch->topoffset * scale;
    fx -= patch->leftoffset * scale;
  }

  // CPhipps - auto-no-stretch if not high-res
  if ((flags & VPT_STRETCH_MASK) && SCREEN_320x200 && !precise)
    flags &= ~VPT_STRETCH_MASK;

  // Clamp crop values if they exceed patch size
  if (crop.left + crop.right >= patch->width) {
      crop.left   = 0;
      crop.right  = 0;
  }

  if (crop.top + crop.bottom >= patch->height) {
      crop.top    = 0;
      crop.bottom = 0;
  }

  // [FG] automatically center wide patches without horizontal offset
  if (center)
  {
    if (patch->width * scale > 320.0f && patch->leftoffset == 0)
      fx -= (patch->width * scale - 320.0f) / 2.0f;
  }

  patchinfo  = V_GetMainDrawInfo(cm, flags, fade_alpha);
  shadowinfo = V_GetShadowDrawInfo(shadowtype, flags, fade_alpha);

  // Disable drawing if invisible
  if (patchinfo.trans == 0)
    return;

  // Disable shadow if shadow is invisible
  if (shadowinfo.active && shadowinfo.trans == 0)
    shadowinfo.active = false;

  // Offset shadow position
  shadow_x = fx + shadowinfo.shadow_offset;
  shadow_y = fy + shadowinfo.shadow_offset;

  // Draw scaled / resized / fuzz patches with pipelines
  if ((flags & VPT_STRETCH_MASK) || precise || fuzz) {
    if (shadowinfo.active)
      V_DrawPatchStretch(shadow_x, shadow_y, scrn, patch, shadowinfo.transmap, shadowinfo.colortr, crop, scale, precise, shadowinfo.flags);
    V_DrawPatchStretch(fx, fy, scrn, patch, patchinfo.transmap, patchinfo.colortr, crop, scale, precise, patchinfo.flags);
  }

  // else draw patch unscaled
  else {
    if (shadowinfo.active)
      V_DrawPatch((int)shadow_x, (int)shadow_y, scrn, patch, shadowinfo.transmap, shadowinfo.colortr, V_PatchCropToInt(crop), shadowinfo.flags);
    V_DrawPatch((int)fx, (int)fy, scrn, patch, patchinfo.transmap, patchinfo.colortr, V_PatchCropToInt(crop), patchinfo.flags);
  }
}

static void V_DrawMemPatchPrecise(float fx, float fy, int scrn, const rpatch_t *patch,
        dboolean center, int shadowtype, patch_cropf_t crop,
        int cm, int fade_alpha, float scale,
        enum patch_translation_e flags)
{
  V_DrawMemPatch(fx, fy, scrn, patch, true, center, shadowtype, crop, cm, fade_alpha, scale, flags);
}

static void V_DrawMemPatchInt(int x, int y, int scrn, const rpatch_t *patch,
        dboolean center, int shadowtype, patch_crop_t crop,
        int cm, int fade_alpha, float scale,
        enum patch_translation_e flags)
{
  V_DrawMemPatch((float)x, (float)y, scrn, patch, false, center, shadowtype, V_PatchCropToFloat(crop), cm, fade_alpha, scale, flags);
}


//
// V_ClipToScreen
//
// Transposed buffer now causes some functions to overwrite the x
// So we need to adjust this now
static dboolean V_ClipToScreen(int scrn, int *x, int *y, int *width, int *height)
{
  if (*x < 0)
  {
    *width += *x;
    *x = 0;
  }

  if (*y < 0)
  {
    *height += *y;
    *y = 0;
  }

  if (*x >= screens[scrn].width || *y >= screens[scrn].height ||
      *width <= 0 || *height <= 0)
    return false;

  *width = MIN(*width, screens[scrn].width - *x);
  *height = MIN(*height, screens[scrn].height - *y);

  return true;
}

//
// FUNC_V_DrawShaded
//
// Adapted from Woof.
//
// This uses a dark colormap to create
// a dark faded background under menus.
//

static void FUNC_V_DrawShaded(int x, int y, int width, int height, int shade)
{ 
  byte* dest;
  const byte *shademap;
  int ix;

  if (!V_ClipToScreen(FG, &x, &y, &width, &height))
    return;

  shademap = V_ShadeColormap(shade);

  for (ix = x; ix < x + width; ++ix)
  {
    int count = height;
    dest = screens[FG].data + y + ix * screens[FG].pitch;

    // [AR] Unroll for more performance
    while (count >= 8)
    {
      dest[0] = shademap[dest[0]];
      dest[1] = shademap[dest[1]];
      dest[2] = shademap[dest[2]];
      dest[3] = shademap[dest[3]];
      dest[4] = shademap[dest[4]];
      dest[5] = shademap[dest[5]];
      dest[6] = shademap[dest[6]];
      dest[7] = shademap[dest[7]];

      dest += 8;
      count -= 8;
    }

    while (count--)
    {
      *dest = shademap[*dest];
      ++dest;
    }
  }
}

static void FUNC_V_DrawDithered(int x, int y, int width, int height)
{
  // Quake's software overlay
  // 4 pixels wide, 2 pixels tall
  //
  // 0 = transparent
  // 1 = black
  static const byte dither_pattern[2][4] = {
    { 0, 1, 1, 1 },
    { 1, 1, 0, 1 }
  };

  int ix;
  const int scale_w = 640;
  const int scale_h = 400;
  const int scale = MAX(1, MIN((SCREENWIDTH + scale_w / 2) / scale_w,
                               (SCREENHEIGHT + scale_h / 2) / scale_h));

  if (!V_ClipToScreen(FG, &x, &y, &width, &height))
    return;

  for (ix = x; ix < x + width; ++ix)
  {
    byte *dest = screens[FG].data + y + ix * screens[FG].pitch;
    const int pattern_x = (ix / scale) % 4;

    if (dither_pattern[0][pattern_x] && dither_pattern[1][pattern_x])
    {
      memset(dest, playpal_darkest, height);
    }
    else
    {
      int iy = y;

      while (iy < y + height)
      {
        const int lines = MIN(scale - iy % scale, y + height - iy);

        if (dither_pattern[(iy / scale) % 2][pattern_x])
          memset(dest, playpal_darkest, lines);

        dest += lines;
        iy += lines;
      }
    }
  }
}

// CPhipps - some simple, useful wrappers for that function, for drawing patches from wads

// CPhipps - GNU C only suppresses generating a copy of a function if it is
// static inline; other compilers have different behaviour.
// This inline is _only_ for the function below

static void FUNC_V_DrawNumPatch(int x, int y, int scrn, int lump, dboolean center,
         patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  V_DrawMemPatchInt(x, y, scrn, R_PatchByNum(lump), center, false, crop, cm, fade_alpha, scale, flags);
}

static void FUNC_V_DrawNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center,
         patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  V_DrawMemPatchPrecise(x, y, scrn, R_PatchByNum(lump), center, false, crop, cm, fade_alpha, scale, flags);
}

static void FUNC_V_DrawShadowedNumPatch(int x, int y, int scrn, int lump, dboolean center, int shadowtype,
         patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  V_DrawMemPatchInt(x, y, scrn, R_PatchByNum(lump), center, shadowtype, crop, cm, fade_alpha, scale, flags);
}

static void FUNC_V_DrawShadowedNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center, int shadowtype,
         patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  V_DrawMemPatchPrecise(x, y, scrn, R_PatchByNum(lump), center, shadowtype, crop, cm, fade_alpha, scale, flags);
}

static int currentPaletteIndex = 0;

void V_TouchPalette(void)
{
  V_SetPalette(currentPaletteIndex);
}

//
// V_SetPalette
//
// CPhipps - New function to set the palette to palette number pal.
// Handles loading of PLAYPAL and calls I_SetPalette

void V_SetPalette(int pal)
{
  currentPaletteIndex = pal;

  if (V_IsOpenGLMode()) {
    gld_SetPalette(pal);
  } else {
    I_SetPalette(pal);
  }
}

void V_UpdateStbarColor(void)
{
  void D_MustFillBackScreen();
  D_MustFillBackScreen();
}

static void V_ApplyPlayPal(int playpal_i)
{
  dsda_SetPlayPal(playpal_i);
  R_UpdatePlayPal();
  V_SetPalette(currentPaletteIndex);

  V_UpdateColorTranslation(); // 4/24/98 load color translation lumps
  V_UpdateColormaps();        // Update overlay / gray invuln
  dsda_RefreshTranMaps();     // Update shadows / translucency
  V_UpdateStbarColor();       // Update stbar background color
}

void V_SetPlayPal(int playpal_i)
{
  V_ApplyPlayPal(playpal_i);

  if (V_IsOpenGLMode())
  {
    gld_FlushTextures();
  }
}

void V_InitPlayPal(void)
{
  V_ApplyPlayPal(playpal_default);

  // Don't flush textures before OpenGL is ready (fix macOS crash)
}

const byte *dynamic_palette;

void V_SetDynamicPalette(const byte *pal)
{
  dynamic_palette = pal;
  V_TouchPalette();
}

void V_ClearDynamicPalette(void)
{
  dynamic_palette = NULL;
  V_TouchPalette();
}

//
// V_FillRect
//
// CPhipps - New function to fill a rectangle with a given colour
static void V_FillRect8(int scrn, int x, int y, int width, int height, byte colour)
{
  byte* dest = screens[scrn].data + y + x*screens[scrn].pitch;
  while (width--) {
    memset(dest, colour, height);
    dest += screens[scrn].pitch;
  }
}

static void V_FillRectTrans8(int scrn, int x, int y, int width, int height, byte colour, int trans)
{
  const byte *transmap;
  byte* dest;
  int ix, iy;

  transmap = dsda_TranMap_Custom(P_ConvertTrans(trans));

  if (!transmap)
    return;

  for (ix = x; ix < x + width; ++ix)
  {
    dest = screens[scrn].data + y + ix * screens[scrn].pitch;

    for (iy = 0; iy < height; ++iy)
      dest[iy] = transmap[(dest[iy] << 8) | colour];
  }
}

static void FUNC_V_FillRectTrans(int scrn, int x, int y, int width, int height, byte colour, int trans)
{
  if (!V_ClipToScreen(scrn, &x, &y, &width, &height))
    return;

  if (!dsda_MenuTranslucency() || trans >= 99)
    V_FillRect8(scrn, x, y, width, height, colour);
  else
    V_FillRectTrans8(scrn, x, y, width, height, colour, trans);
}

//
// First, I tried to implement V_ShadeLine from Vanilla Heretic.
// Problem is that due to the x/y lookuptables, sometimes
// the shadow would result in weird behaviours under
// the resolutions 426x200 / 640x400.
//
// V_FillRectShaded() fixes these issues
// as well as being more useful
//
void FUNC_V_FillRectShaded(int x, int y, int w, int h, int start_shade, int end_shade, int vertical)
{
  byte *dest;
  int pitch = screens[FG].pitch;

  int blocks = vertical ? h : w;
  if (blocks <= 1) return;

  for (int i = 0; i < w; i++)
  {
    dest = screens[FG].data + y + (x + i) * pitch;

    // Split gradients to avoid extra column shade calculations
    if (vertical)
    {
      for (int j = 0; j < h; j++)
      {
        int shade = start_shade + ((end_shade - start_shade) * j) / (blocks - 1);
        const byte *shades = V_ShadeColormap(9 + shade * 2);

        dest[j] = shades[dest[j]];
      }
    }
    else
    {
      int shade = start_shade + ((end_shade - start_shade) * i) / (blocks - 1);
      const byte *shades = V_ShadeColormap(9 + shade * 2);

      for (int j = 0; j < h; j++)
        dest[j] = shades[dest[j]];
    }
  }
}

static void WRAP_V_DrawLine(fline_t* fl, int color);
static void V_PlotPixel8(int x, int y, byte color);

static void WRAP_V_DrawLineWu(fline_t* fl, int color);
static void V_PlotPixelWu8(int x, int y, byte color, int weight);

static void WRAP_gld_BeginUIDraw(void)
{
  gld_BeginUIDraw();
}
static void WRAP_gld_EndUIDraw(void)
{
  gld_EndUIDraw();
}
static void WRAP_gld_BeginAutomapDraw(void)
{
  gld_BeginAutomapDraw();
}
static void WRAP_gld_EndAutomapDraw(void)
{
  gld_EndAutomapDraw();
}
static void WRAP_gld_BeginMenuDraw(void)
{
  gld_BeginMenuDraw();
}
static void WRAP_gld_EndMenuDraw(void)
{
  gld_EndMenuDraw();
}
static void WRAP_gld_FillRect(int scrn, int x, int y, int width, int height, byte colour)
{
  gld_FillBlock(x,y,width,height,colour,100);
}
static void WRAP_gld_FillRectTrans(int scrn, int x, int y, int width, int height, byte colour, int trans)
{
  int alpha = dsda_MenuTranslucency() ? trans : 100;

  gld_FillBlock(x,y,width,height,colour,alpha);
}
static void WRAP_gld_FillRectShaded(int x, int y, int w, int h, int start_shade, int end_shade, int vertical) {
  gld_FillBlockShaded(x,y,w,h,start_shade,end_shade,vertical);
}
static void WRAP_gld_CopyRect(int srcscrn, int destscrn, int x, int y, int width, int height, enum patch_translation_e flags)
{
}
static void WRAP_gld_FillRaw(int lump, int n, int x, int y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  gld_FillRaw(lump, x, y, lumpwidth, lumpheight, width, height, x_offset, y_offset, flags);
}
static void WRAP_gld_FillRawPrecise(int lump, int n, float x, float y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  gld_FillRaw_f(lump, x, y, lumpwidth, lumpheight, width, height, x_offset, y_offset, flags);
}
static void WRAP_gld_FillFlat(int lump, int n, int x, int y, int width, int height, enum patch_translation_e flags)
{
  gld_FillFlat(lump, x, y, width, height, flags);
}
static void WRAP_gld_FillPatch(int lump, int n, int x, int y, int width, int height, enum patch_translation_e flags)
{
  gld_FillPatch(lump, x, y, width, height, flags);
}
static void WRAP_gld_DrawNumPatch(int x, int y, int scrn, int lump, dboolean center, patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  gld_DrawNumPatch(x,y,lump,center,false,crop,cm,fade_alpha,scale,flags);
}
static void WRAP_gld_DrawNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center, patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  gld_DrawNumPatch_f(x,y,lump,center,false,crop,cm,fade_alpha,scale,flags);
}
static void WRAP_gld_DrawShadowedNumPatch(int x, int y, int scrn, int lump, dboolean center, int shadowtype, patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  int offset = V_GetShadowOffset(shadowtype);

  if (offset > 0)
    gld_DrawNumPatch(x+offset,y+offset,lump,center,offset,crop,cm,fade_alpha,scale,flags|VPT_SHADOW); // draw offset shadow

  gld_DrawNumPatch(x,y,lump,center,false,crop,cm,fade_alpha,scale,flags);
}
static void WRAP_gld_DrawShadowedNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center, int shadowtype, patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  int offset = V_GetShadowOffset(shadowtype);

  if (offset > 0)
    gld_DrawNumPatch_f(x+offset,y+offset,lump,center,offset,crop,cm,fade_alpha,scale,flags|VPT_SHADOW); // draw offset shadow

  gld_DrawNumPatch_f(x,y,lump,center,false,crop,cm,fade_alpha,scale,flags);
}
static void V_PlotPixelGL(int x, int y, byte color) {
  gld_DrawPoint(x, y, color);
}
static void V_PlotPixelWuGL(int x, int y, byte color, int weight) {
  V_PlotPixelGL(x, y, color);
}
static void WRAP_gld_DrawLine(fline_t* fl, int color)
{
  gld_DrawLine_f(fl->a.fx, fl->a.fy, fl->b.fx, fl->b.fy, color);
}
static void WRAP_gld_DrawShaded(int x, int y, int width, int height, int shade)
{
  gld_DrawShaded(x, y, width, height, shade);
}
static void WRAP_gld_DrawDithered(int x, int y, int width, int height)
{
  gld_DrawDithered(x, y, width, height);
}

static void NULL_BeginUIDraw(void) {}
static void NULL_EndUIDraw(void) {}
static void NULL_BeginAutomapDraw(void) {}
static void NULL_EndAutomapDraw(void) {}
static void NULL_BeginMenuDraw(void) {}
static void NULL_EndMenuDraw(void) {}
static void NULL_FillRect(int scrn, int x, int y, int width, int height, byte colour) {}
static void NULL_FillRectTrans(int scrn, int x, int y, int width, int height, byte colour, int trans) {}
static void NULL_FillRectShaded(int x, int y, int width, int height, int start_shade, int end_shade, int vertical) {}
static void NULL_CopyRect(int srcscrn, int destscrn, int x, int y, int width, int height, enum patch_translation_e flags) {}
static void NULL_FillFlat(int lump, int n, int x, int y, int width, int height, enum patch_translation_e flags) {}
static void NULL_FillRaw(int lump, int n, int x, int y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags) {}
static void NULL_FillRawPrecise(int lump, int n, float x, float y, int lumpwidth, int lumpheight, int width, int height, int x_offset, int y_offset, enum patch_translation_e flags) {}
static void NULL_FillPatch(int lump, int n, int x, int y, int width, int height, enum patch_translation_e flags) {}
static void NULL_DrawNumPatch(int x, int y, int scrn, int lump, dboolean center, patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags) {}
static void NULL_DrawNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center, patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags) {}
static void NULL_DrawShadowedNumPatch(int x, int y, int scrn, int lump, dboolean center, int shadow, patch_crop_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags) {}
static void NULL_DrawShadowedNumPatchPrecise(float x, float y, int scrn, int lump, dboolean center, int shadow, patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags) {}
static void NULL_PlotPixel(int x, int y, byte color) {}
static void NULL_PlotPixelWu(int x, int y, byte color, int weight) {}
static void NULL_DrawLine(fline_t* fl, int color) {}
static void NULL_DrawLineWu(fline_t* fl, int color) {}
static void NULL_DrawShaded(int x, int y, int width, int height, int shade) {}
static void NULL_DrawDithered(int x, int y, int width, int height) {}

static video_mode_t current_videomode = VID_MODESW;

V_BeginUIDraw_f V_BeginUIDraw = NULL_BeginUIDraw;
V_EndUIDraw_f V_EndUIDraw = NULL_EndUIDraw;
V_BeginUIDraw_f V_BeginAutomapDraw = NULL_BeginAutomapDraw;
V_EndUIDraw_f V_EndAutomapDraw = NULL_EndAutomapDraw;
V_BeginUIDraw_f V_BeginMenuDraw = NULL_BeginMenuDraw;
V_EndUIDraw_f V_EndMenuDraw = NULL_EndMenuDraw;
V_CopyRect_f V_CopyRect = NULL_CopyRect;
V_FillRectGen_f V_FillRectGen = NULL_FillRect;
V_FillRectTrans_f V_FillRectTrans = NULL_FillRectTrans;
V_FillRectShaded_f V_FillRectShaded = NULL_FillRectShaded;
V_DrawNumPatchGen_f V_DrawNumPatchGen = NULL_DrawNumPatch;
V_DrawNumPatchGenPrecise_f V_DrawNumPatchGenPrecise = NULL_DrawNumPatchPrecise;
V_DrawShadowedNumPatchGen_f V_DrawShadowedNumPatchGen = NULL_DrawShadowedNumPatch;
V_DrawShadowedNumPatchGenPrecise_f V_DrawShadowedNumPatchGenPrecise = NULL_DrawShadowedNumPatchPrecise;
V_FillFlat_f V_FillFlat = NULL_FillFlat;
V_FillRaw_f V_FillRaw = NULL_FillRaw;
V_FillRawPrecise_f V_FillRawPrecise = NULL_FillRawPrecise;
V_FillPatch_f V_FillPatch = NULL_FillPatch;
V_PlotPixel_f V_PlotPixel = NULL_PlotPixel;
V_PlotPixelWu_f V_PlotPixelWu = NULL_PlotPixelWu;
V_DrawLine_f V_DrawLine = NULL_DrawLine;
V_DrawLineWu_f V_DrawLineWu = NULL_DrawLineWu;
V_DrawShaded_f V_DrawShaded = NULL_DrawShaded;
V_DrawDithered_f V_DrawDithered = NULL_DrawDithered;

//
// V_InitMode
//
void V_InitMode(video_mode_t mode) {
  switch (mode) {
    case VID_MODESW:
      lprintf(LO_DEBUG, "V_InitMode: using software video mode\n");
      V_BeginUIDraw = NULL_BeginUIDraw; // [XA] no-op in software
      V_EndUIDraw = NULL_EndUIDraw; // [XA] ditto for the other begin/ends
      V_BeginAutomapDraw = NULL_BeginAutomapDraw;
      V_EndAutomapDraw = NULL_EndAutomapDraw;
      V_BeginMenuDraw = NULL_BeginMenuDraw;
      V_EndMenuDraw = NULL_EndMenuDraw;
      V_CopyRect = FUNC_V_CopyRect;
      V_FillRectGen = V_FillRect8;
      V_FillRectTrans = FUNC_V_FillRectTrans;
      V_FillRectShaded = FUNC_V_FillRectShaded;
      V_DrawNumPatchGen = FUNC_V_DrawNumPatch;
      V_DrawNumPatchGenPrecise = FUNC_V_DrawNumPatchPrecise;
      V_DrawShadowedNumPatchGen = FUNC_V_DrawShadowedNumPatch;
      V_DrawShadowedNumPatchGenPrecise = FUNC_V_DrawShadowedNumPatchPrecise;
      V_FillFlat = FUNC_V_FillFlat;
      V_FillRaw = FUNC_V_FillRaw;
      V_FillRawPrecise = FUNC_V_FillRawPrecise;
      V_FillPatch = FUNC_V_FillPatch;
      V_PlotPixel = V_PlotPixel8;
      V_PlotPixelWu = V_PlotPixelWu8;
      V_DrawLine = WRAP_V_DrawLine;
      V_DrawLineWu = WRAP_V_DrawLineWu;
      V_DrawShaded = FUNC_V_DrawShaded;
      V_DrawDithered = FUNC_V_DrawDithered;
      current_videomode = VID_MODESW;
      break;
    case VID_MODEGL:
      lprintf(LO_DEBUG, "V_InitMode: using OpenGL video mode\n");
      V_BeginUIDraw = WRAP_gld_BeginUIDraw;
      V_EndUIDraw = WRAP_gld_EndUIDraw;
      V_BeginAutomapDraw = WRAP_gld_BeginAutomapDraw;
      V_EndAutomapDraw = WRAP_gld_EndAutomapDraw;
      V_BeginMenuDraw = WRAP_gld_BeginMenuDraw;
      V_EndMenuDraw = WRAP_gld_EndMenuDraw;
      V_CopyRect = WRAP_gld_CopyRect;
      V_FillRectGen = WRAP_gld_FillRect;
      V_FillRectTrans = WRAP_gld_FillRectTrans;
      V_FillRectShaded = WRAP_gld_FillRectShaded;
      V_DrawNumPatchGen = WRAP_gld_DrawNumPatch;
      V_DrawNumPatchGenPrecise = WRAP_gld_DrawNumPatchPrecise;
      V_DrawShadowedNumPatchGen = WRAP_gld_DrawShadowedNumPatch;
      V_DrawShadowedNumPatchGenPrecise = WRAP_gld_DrawShadowedNumPatchPrecise;
      V_FillFlat = WRAP_gld_FillFlat;
      V_FillRaw = WRAP_gld_FillRaw;
      V_FillRawPrecise = WRAP_gld_FillRawPrecise;
      V_FillPatch = WRAP_gld_FillPatch;
      V_PlotPixel = V_PlotPixelGL;
      V_PlotPixelWu = V_PlotPixelWuGL;
      V_DrawLine = WRAP_gld_DrawLine;
      V_DrawLineWu = WRAP_gld_DrawLine;
      V_DrawShaded = WRAP_gld_DrawShaded;
      V_DrawDithered = WRAP_gld_DrawDithered;
      current_videomode = VID_MODEGL;
      break;
  }
}

dboolean V_IsSoftwareMode(void) {
  return current_videomode == VID_MODESW;
}

dboolean V_IsOpenGLMode(void) {
  return current_videomode == VID_MODEGL;
}

dboolean V_IsUILightmodeIndexed(void) {
  return gl_ui_lightmode_indexed;
}

dboolean V_IsAutomapLightmodeIndexed(void) {
  return gl_automap_lightmode_indexed;
}

dboolean V_IsMenuLightmodeIndexed(void) {
  return gl_menu_lightmode_indexed;
}

void V_CopyScreen(int srcscrn, int destscrn)
{
  V_CopyRect(srcscrn, destscrn, 0, 0, SCREENWIDTH, SCREENHEIGHT, VPT_NONE);
}

//
// V_AllocScreen
//
void V_AllocScreen(screeninfo_t *scrn) {
  if (!scrn->not_on_heap)
    if ((scrn->pitch * scrn->width) > 0)
      //e6y: Clear the screen to black.
      scrn->data = Z_Calloc(scrn->pitch*scrn->width, 1);
}

//
// V_AllocScreens
//
void V_AllocScreens(void) {
  int i;

  for (i=0; i<NUM_SCREENS; i++)
    V_AllocScreen(&screens[i]);
}

//
// V_FreeScreen
//
void V_FreeScreen(screeninfo_t *scrn) {
  if (!scrn->not_on_heap) {
    Z_Free(scrn->data);
    scrn->data = NULL;
  }
}

//
// V_FreeScreens
//
void V_FreeScreens(void) {
  int i;

  for (i=0; i<NUM_SCREENS; i++)
    V_FreeScreen(&screens[i]);
}

//
// V_PlotPixel
//

static void V_PlotPixel8_1px(int x, int y, byte color) {
  screens[FG].data[y+screens[FG].pitch*x] = color;
}

#define FRACMASK (FRACUNIT - 1)

static void V_PlotCircle8(int cx, int cy, int thickness, byte color)
{
  fixed_t radius, radius_sq;
  int row_radius;
  int dy;

  radius = thickness * FRACUNIT / 2;
  radius_sq = (fixed_t)(((int64_t)radius * radius) >> FRACBITS);
  row_radius = (radius + FRACMASK) >> FRACBITS;

  for (dy = -row_radius; dy <= row_radius; ++dy)
  {
    int y;
    fixed_t ydist, ydist_sq;
    fixed_t inside;
    fixed_t halfwidth;
    int x0, x1;
    byte *col;
    int x;

    y = cy + dy;

    // screen clamp (row)
    if (y < 0 || y >= screens[FG].height)
      continue;

    // Distance from center to this row at pixel center
    ydist = (dy << FRACBITS) + FRACUNIT/2;
    ydist_sq = (fixed_t)(((int64_t)ydist * ydist) >> FRACBITS);

    if (ydist_sq > radius_sq)
      continue;

    inside = radius_sq - ydist_sq;
    if (inside < 0) continue;
    halfwidth = (fixed_t)(sqrt((double)inside * (double)FRACUNIT) + 0.5);

    x0 = cx + ((-halfwidth + FRACUNIT/2) >> FRACBITS);
    x1 = cx + (( halfwidth - FRACUNIT/2) >> FRACBITS);

    // Quick screen bounds check
    if (x1 < 0 || x0 >= screens[FG].width)
      continue;

    // screen clamp (col)
    if (x0 < 0) x0 = 0;
    if (x1 >= screens[FG].width) x1 = screens[FG].width - 1;

    col = screens[FG].data + y + screens[FG].pitch * x0;

    for (x = x0; x <= x1; ++x)
    {
      *col = color;
      col += screens[FG].pitch;
    }
  }
}

static void V_PlotPixel8(int x, int y, byte color)
{
  int thickness = AM_GetLineWeight();

  if (thickness > 1)
    V_PlotCircle8(x, y, thickness, color);
  else
    V_PlotPixel8_1px(x, y, color);
}

#define PUTDOT(xx,yy,cc) V_PlotPixel(xx,yy,(byte)cc)

//
// WRAP_V_DrawLine()
//
// Draw a line in the frame buffer.
// Classic Bresenham w/ whatever optimizations needed for speed
//
// Passed the frame coordinates of line, and the color to be drawn
// Returns nothing
//
static void WRAP_V_DrawLine_1px(fline_t* fl, int color)
{
  register int x;
  register int y;
  register int dx;
  register int dy;
  register int sx;
  register int sy;
  register int ax;
  register int ay;
  register int d;

#ifdef RANGECHECK         // killough 2/22/98
  static int fuck = 0;

  // For debugging only
  if
  (
       fl->a.x < 0 || fl->a.x >= SCREENWIDTH
    || fl->a.y < 0 || fl->a.y >= SCREENHEIGHT
    || fl->b.x < 0 || fl->b.x >= SCREENWIDTH
    || fl->b.y < 0 || fl->b.y >= SCREENHEIGHT
  )
  {
    //jff 8/3/98 use logical output routine
    lprintf(LO_DEBUG, "fuck %d \r", fuck++);
    return;
  }
#endif

  dx = fl->b.x - fl->a.x;
  ax = 2 * (dx<0 ? -dx : dx);
  sx = dx<0 ? -1 : 1;

  dy = fl->b.y - fl->a.y;
  ay = 2 * (dy<0 ? -dy : dy);
  sy = dy<0 ? -1 : 1;

  x = fl->a.x;
  y = fl->a.y;

  if (ax > ay)
  {
    d = ay - ax/2;
    while (1)
    {
      PUTDOT(x,y,color);
      if (x == fl->b.x) return;
      if (d>=0)
      {
        y += sy;
        d -= ax;
      }
      x += sx;
      d += ay;
    }
  }
  else
  {
    d = ax - ay/2;
    while (1)
    {
      PUTDOT(x, y, color);
      if (y == fl->b.y) return;
      if (d >= 0)
      {
        x += sx;
        d -= ay;
      }
      y += sy;
      d += ax;
    }
  }
}

static void V_DrawVerticalSpan8(int x, int y0, int y1, byte color)
{
  byte *p;

  if (x < 0 || x >= screens[FG].width) return;
  if (y0 < 0) y0 = 0;
  if (y1 >= screens[FG].height) y1 = screens[FG].height - 1;
  if (y0 > y1) return;

  p = screens[FG].data + y0 + x * screens[FG].pitch;
  memset(p, color, (y1 - y0 + 1));
}

static void V_DrawHorizontalSpan8(int y, int x0, int x1, byte color)
{
  byte *p;
  int pitch;
  int x;

  if (y < 0 || y >= screens[FG].height) return;
  if (x0 < 0) x0 = 0;
  if (x1 >= screens[FG].width) x1 = screens[FG].width - 1;
  if (x0 > x1) return;

  p = screens[FG].data + y + x0 * screens[FG].pitch;
  pitch = screens[FG].pitch;

  for (x = x0; x <= x1; ++x)
  {
    *p = color;
    p += pitch;
  }
}

static void WRAP_V_DrawLine_Thick(fline_t *fl, int color, int thickness)
{
  int x0, x1, y0, y1;
  int dx, dy;
  int sx, sy;
  int xlen, ylen;
  int half;
  byte col;

  // Calculate line lengths
  xlen = fl->b.x - fl->a.x;
  if (xlen < 0) xlen = -xlen;
  ylen = fl->b.y - fl->a.y;
  if (ylen < 0) ylen = -ylen;

  // Draw circle if line is too short, then exit
  if (xlen <= 2 && ylen <= 2)
  {
    // middle of circle coordinates
    int mx = (fl->a.x + fl->b.x) / 2;
    int my = (fl->a.y + fl->b.y) / 2;

    PUTDOT(mx, my, color);
    return;
  }

  // Line points
  x0 = fl->a.x;
  y0 = fl->a.y;
  x1 = fl->b.x;
  y1 = fl->b.y;

  // Set up line info
  dx = x1 - x0;
  sx = (dx < 0) ? -1 : 1;
  dx = (dx < 0) ? -dx : dx;
  dy = y1 - y0;
  sy = (dy < 0) ? -1 : 1;
  dy = (dy < 0) ? -dy : dy;

  // line properties
  half = thickness / 2;
  col = (byte)color;

  // Draw spans instead of lines
  if (dx >= dy)
  {
    int erroracc = dx / 2;
    int erroradj = dy;

    for (;;)
    {
      V_DrawVerticalSpan8(x0, y0 - half, y0 + (thickness - half - 1), col);

      if (x0 == x1) break;

      erroracc -= erroradj;
      if (erroracc < 0)
      {
        y0 += sy;
        erroracc += dx;
      }
      x0 += sx;
    }
  }
  else
  {
    int erroracc = dy / 2;
    int erroradj = dx;

    for (;;)
    {
      V_DrawHorizontalSpan8(y0, x0 - half, x0 + (thickness - half - 1), col);

      if (y0 == y1) break;

      erroracc -= erroradj;
      if (erroracc < 0)
      {
        x0 += sx;
        erroracc += dy;
      }
      y0 += sy;
    }
  }

  // Draw points on the ends (optimisation: skip on small lines)
  if (xlen + ylen >= 3)
  {
    PUTDOT(fl->a.x, fl->a.y, color);
    PUTDOT(fl->b.x, fl->b.y, color);
  }
}

// Change rendering path based on thickness
void WRAP_V_DrawLine(fline_t *fl, int color)
{
  int thickness = AM_GetLineWeight();

  if (thickness > 1)
    WRAP_V_DrawLine_Thick(fl, color, thickness);
  else
    WRAP_V_DrawLine_1px(fl, color);
}

extern SDL_Surface *screen;
#define RGB2COLOR(r, g, b)\
  ((r >> screen->format->Rloss) << screen->format->Rshift) |\
  ((g >> screen->format->Gloss) << screen->format->Gshift) |\
  ((b >> screen->format->Bloss) << screen->format->Bshift)\

// Given 65536, we need 2048; 65536 / 2048 == 32 == 2^5
// Why 2048? ANG90 == 0x40000000 which >> 19 == 0x800 == 2048.
// The trigonometric correction is based on an angle from 0 to 90.
#define wu_fineshift 5

#define wu_weightbits 6

// Given 64 levels in the Col2RGB8 table, 65536 / 64 == 1024 == 2^10
#define wu_fixedshift (16-wu_weightbits)

//
// V_PlotPixelWu
//
// haleyjd 06/13/09: Pixel plotter for Wu line drawing.
//
static void V_PlotPixelWu8_1px(int x, int y, byte color, int weight)
{
  unsigned int bg_color = screens[FG].data[y + screens[FG].pitch * x];
  unsigned int *fg2rgb = Col2RGB8[weight];
  unsigned int *bg2rgb = Col2RGB8[64 - weight];
  unsigned int fg = fg2rgb[color];
  unsigned int bg = bg2rgb[bg_color];

  fg = (fg + bg) | 0x1f07c1f;
  V_PlotPixel(x, y, RGB32k[0][0][fg & (fg >> 15)]);
}

// Change rendering path based on thickness
static void V_PlotPixelWu8(int x, int y, byte color, int weight)
{
  if ((unsigned)x >= (unsigned)screens[FG].width ||
      (unsigned)y >= (unsigned)screens[FG].height)
    return;

  V_PlotPixelWu8_1px(x, y, color, weight);
}

//
// WRAP_V_DrawLineWu
//
// haleyjd 06/12/09: Wu line drawing for the automap, with trigonometric
// brightness correction by SoM. I call this the Wu-McGranahan line drawing
// algorithm.
//
void WRAP_V_DrawLineWu_1px(fline_t *fl, int color)
{
  unsigned short erroracc, erroradj, erroracctmp;
  int dx, dy, xdir = 1;
  int x, y;

  // swap end points if necessary
  if(fl->a.y > fl->b.y)
  {
    fpoint_t tmp = fl->a;

    fl->a = fl->b;
    fl->b = tmp;
  }

  // determine change in x, y and direction of travel
  dx = fl->b.x - fl->a.x;
  dy = fl->b.y - fl->a.y;

  if(dx < 0)
  {
    dx   = -dx;
    xdir = -xdir;
  }

  // detect special cases -- horizontal, vertical, and 45 degrees;
  // revert to Bresenham
  if(dx == 0 || dy == 0 || dx == dy)
  {
    V_DrawLine(fl, color);
    return;
  }

  // draw first pixel
  PUTDOT(fl->a.x, fl->a.y, color);

  x = fl->a.x;
  y = fl->a.y;

  if(dy > dx)
  {
    // line is y-axis major.
    erroracc = 0;
    erroradj = (unsigned short)(((unsigned int)dx << 16) / (unsigned int)dy);

    while(--dy)
    {
      erroracctmp = erroracc;

      erroracc += erroradj;

      // if error has overflown, advance x coordinate
      if(erroracc <= erroracctmp)
        x += xdir;

      y += 1; // advance y

      // the trick is in the trig!
      V_PlotPixelWu(x, y, (byte)color,
        finecosine[erroracc >> wu_fineshift] >> wu_fixedshift);
      V_PlotPixelWu(x + xdir, y, (byte)color,
        finesine[erroracc >> wu_fineshift] >> wu_fixedshift);
    }
  }
  else
  {
    // line is x-axis major.
    erroracc = 0;
    erroradj = (unsigned short)(((unsigned int)dy << 16) / (unsigned int)dx);

    while(--dx)
    {
      erroracctmp = erroracc;

      erroracc += erroradj;

      // if error has overflown, advance y coordinate
      if(erroracc <= erroracctmp)
        y += 1;

      x += xdir; // advance x

      // the trick is in the trig!
      V_PlotPixelWu(x, y, (byte)color,
        finecosine[erroracc >> wu_fineshift] >> wu_fixedshift);
      V_PlotPixelWu(x, y + 1, (byte)color,
        finesine[erroracc >> wu_fineshift] >> wu_fixedshift);
    }
  }

  // draw last pixel
  PUTDOT(fl->b.x, fl->b.y, color);
}

#define PLOT_PIXEL_CLIPPED(x, y, color) \
  do { \
    if ((unsigned)(x) < (unsigned)screens[FG].width && \
        (unsigned)(y) < (unsigned)screens[FG].height) \
      V_PlotPixel8_1px((x), (y), (color)); \
  } while (0)

#define PLOT_WU_CLIPPED(x, y, color, weight) \
  do { \
    if ((unsigned)(x) < (unsigned)screens[FG].width && \
        (unsigned)(y) < (unsigned)screens[FG].height) \
      V_PlotPixelWu8_1px((x), (y), (color), (weight)); \
  } while (0)

// Slightly based on Woof's multisampling thick lines, but tweaked to work with our Wu method
static void WRAP_V_DrawLineWu_Thick(fline_t *fl, int color, int weight)
{
  int x1 = fl->a.x;
  int y1 = fl->a.y;
  int x2 = fl->b.x;
  int y2 = fl->b.y;

  int dx, dy;
  int xpxl1, xpxl2;
  int ypxl1, ypxl2;
  int width_int;
  int x;

  fixed_t gradient;
  fixed_t width;
  fixed_t intery;
  fixed_t yend;
  fixed_t fpart;
  fixed_t rfpart;

  dboolean steep;

  steep = D_abs(y2 - y1) > D_abs(x2 - x1);

  // Swap axes for steep lines
  if (steep)
  {
    int temp;

    temp = x1; x1 = y1; y1 = temp;
    temp = x2; x2 = y2; y2 = temp;
  }

  // Always draw left to right
  if (x1 > x2)
  {
    int temp;

    temp = x1; x1 = x2; x2 = temp;
    temp = y1; y1 = y2; y2 = temp;
  }

  dx = x2 - x1;
  dy = y2 - y1;

  // Round caps
  if (!dx)
  {
    V_PlotCircle8(fl->a.x, fl->a.y, weight, (byte)color);
    return;
  }

  gradient = (fixed_t)(((int64_t)dy << FRACBITS) / dx);

  width = (fixed_t)(weight * sqrt(1.0 + (double)dy * dy / ((double)dx * dx)) * FRACUNIT);
  width_int = width >> FRACBITS;

  if (width_int < 1)
    width_int = 1;

  //
  // First endpoint
  //

  xpxl1 = x1;
  yend = (y1 << FRACBITS) - ((width - FRACUNIT) >> 1);

  ypxl1 = yend >> FRACBITS;

  fpart = yend & FRACMASK;
  rfpart = FRACUNIT - fpart;

  if (steep)
  {
    int x = ypxl1;
    int y = xpxl1;
    int i;

    PLOT_WU_CLIPPED(x, y, color, (int)(((int64_t)rfpart * 32) >> FRACBITS));

    for (i = 1; i < width_int; ++i)
      PLOT_PIXEL_CLIPPED(x + i, y, color);

    PLOT_WU_CLIPPED(x + width_int, y, color, (int)(((int64_t)fpart * 32) >> FRACBITS));
  }
  else
  {
    int x = xpxl1;
    int y = ypxl1;
    int i;

    PLOT_WU_CLIPPED(x, y, color, (int)(((int64_t)rfpart * 32) >> FRACBITS));

    for (i = 1; i < width_int; ++i)
      PLOT_PIXEL_CLIPPED(x, y + i, color);

    PLOT_WU_CLIPPED(x, y + width_int, color, (int)(((int64_t)fpart * 32) >> FRACBITS));
  }

  intery = yend + gradient;

  //
  // Second endpoint
  //

  xpxl2 = x2;

  yend = (y2 << FRACBITS) - ((width - FRACUNIT) >> 1);

  ypxl2 = yend >> FRACBITS;

  fpart = yend & FRACMASK;
  rfpart = FRACUNIT - fpart;

  if (steep)
  {
    int sx = ypxl2;
    int sy = xpxl2;
    int i;

    PLOT_WU_CLIPPED(sx, sy, color, (int)(((int64_t)rfpart * 32) >> FRACBITS));

    for (i = 1; i < width_int; ++i)
      PLOT_PIXEL_CLIPPED(sx + i, sy, color);

    PLOT_WU_CLIPPED(sx + width_int, sy, color, (int)(((int64_t)fpart * 32) >> FRACBITS));
  }
  else
  {
    int sx = xpxl2;
    int sy = ypxl2;
    int i;

    PLOT_WU_CLIPPED(sx, sy, color, (int)(((int64_t)rfpart * 32) >> FRACBITS));

    for (i = 1; i < width_int; ++i)
      PLOT_PIXEL_CLIPPED(sx, sy + i, color);

    PLOT_WU_CLIPPED(sx, sy + width_int, color, (int)(((int64_t)fpart * 32) >> FRACBITS));
  }

  //
  // Main body
  //

  for (x = xpxl1 + 1; x < xpxl2; ++x)
  {
    int y;
    int i;
    int weight1;
    int weight2;

    y = intery >> FRACBITS;

    fpart = intery & FRACMASK;
    rfpart = FRACUNIT - fpart;

    // Convert to Wu 64
    weight1 = (int)(((int64_t)rfpart * 64) >> FRACBITS);
    weight2 = (int)(((int64_t)fpart * 64)  >> FRACBITS);

    if (steep)
    {
      PLOT_WU_CLIPPED(y, x, color, weight1);

      for (i = 1; i < width_int; ++i)
        PLOT_PIXEL_CLIPPED(y + i, x, color);

      PLOT_WU_CLIPPED(y + width_int, x, color, weight2);
    }
    else
    {
      PLOT_WU_CLIPPED(x, y, color, weight1);

      for (i = 1; i < width_int; ++i)
        PLOT_PIXEL_CLIPPED(x, y + i, color);

      PLOT_WU_CLIPPED(x, y + width_int, color, weight2);
    }

    intery += gradient;
  }
}

// Change rendering path based on thickness
void WRAP_V_DrawLineWu(fline_t *fl, int color)
{
  int thickness = AM_GetLineWeight();

  if (thickness > 1)
    WRAP_V_DrawLine_Thick(fl, color, thickness);
  else
    WRAP_V_DrawLineWu_1px(fl, color);
}

const unsigned char* V_GetPlaypal(void)
{
  dsda_playpal_t* playpal_data;

  playpal_data = dsda_PlayPalData(playpal_index);

  if (!playpal_data->lump)
  {
    int lump = W_GetNumForName(playpal_data->lump_name);
    const byte *data = W_LumpByNum(lump);
    playpal_data->length = W_LumpLength(lump);
    playpal_data->lump = Z_Malloc(playpal_data->length);
    memcpy(playpal_data->lump, data, playpal_data->length);
  }

  return playpal_data->lump;
}

void V_FreePlaypal(void)
{
  dsda_FreeAllPlayPals();
}

int V_GetPlaypalCount(void)
{
  V_GetPlaypal(); // ensure playpal data is initialized
  return (dsda_PlayPalData(playpal_index)->length / PALETTE_SIZE);
}

//
// V_GetPatchColor
// Get the color of patch /
// RAW graphic via lumpnum
//

SDL_Color V_GetPatchColor (int lumpnum)
{
  SDL_Color col = { 0, 0, 0 };
  int r = 0, g = 0, b = 0;
  const unsigned char *playpal = V_GetPlaypal();
  int x, y, pixel_cnt = 0;
  const byte* lump;
  short width;

  lump = W_LumpByNum(lumpnum);

  // Doom Patch format
  if (R_IsPatchLump(lumpnum))
  {
    const rpatch_t *patch = R_PatchByNum(lumpnum);

    for (x = 0; x < patch->width; ++x) {
      const rcolumn_t *column = &patch->columns[x];
      int post;

      // Only calculate for the leftmost and rightmost 16 columns
      if (patch->width > 32 && x > 16 && x < patch->width - 16)
        continue;

      for (post = 0; post < column->numPosts; ++post) {
        const rpost_t *p = &column->posts[post];

        for (y = 0; y < p->length; ++y) {
          byte entry = column->pixels[p->topdelta + y];
          r += playpal[3 * entry + 0];
          g += playpal[3 * entry + 1];
          b += playpal[3 * entry + 2];
          pixel_cnt++;
        }
      }
    }
  }
  // RAW Screen format (Heretic / Hexen)
  else
  {
    width = W_LumpLength(lumpnum) / 200;

    for (x = 0; x < width; ++x) {
      // Only calculate for the leftmost and rightmost 16 columns
      if (width > 32 && x > 16 && x < width - 16)
        continue;

      // Get RGB values per pixel
      // Only need to check 200 height
      for (y = 0; y < 200; ++y) {
        byte entry = lump[y * width + x];
        r += playpal[3 * entry + 0];
        g += playpal[3 * entry + 1];
        b += playpal[3 * entry + 2];
        pixel_cnt++;
      }
    }
  }

  // Avoid transparent pixel crash
  if (pixel_cnt < 1)
    pixel_cnt = 1;

  // Average RGB values
  col.r = r / pixel_cnt;
  col.g = g / pixel_cnt;
  col.b = b / pixel_cnt;

  return col;
}

static byte V_GetBorderColor(const char* lump)
{
  static int prevlump = -1;
  static int prevpalette = -1;
  static byte col;

  int lumpnum = W_GetNumForName(lump);
  int palette = dsda_PlayPalIndex();

  if (animateLumps)
    lumpnum = N_GetPatchAnimateNum(lump, true);

  if (prevlump != lumpnum || prevpalette != palette)
  {
    const unsigned char *playpal = V_GetPlaypal();
    SDL_Color patch_color = V_GetPatchColor(lumpnum);
    int r = patch_color.r;
    int g = patch_color.g;
    int b = patch_color.b;

    // Desaturate colours
    r /= 2;
    g /= 2;
    b /= 2;

    // Convert to palette
    col = V_BestColor(playpal, r, g, b);
    prevlump = lumpnum;
    prevpalette = palette;
  }

  return col;
}

static void V_DrawBorder(byte pillarboxcolor, int screenfill)
{
  int bordtop, bordbottom, bordleft, bordright;

  bordleft = wide_offsetx;
  bordright = wide_offset2x - wide_offsetx;
  bordtop = wide_offsety;
  bordbottom = wide_offset2y - wide_offsety;

  if (screenfill)
  {
    // Draw color under image - fixes eternall.wad's partly transparent CREDIT
    V_FillRect(0, 0, SCREENWIDTH, SCREENHEIGHT, pillarboxcolor);
    return;
  }

  if (bordtop > 0)
  {
    // Top
    V_FillRect(0, 0, SCREENWIDTH, bordtop, pillarboxcolor);
    // Bottom
    V_FillRect(0, SCREENHEIGHT - bordbottom, SCREENWIDTH, bordbottom, pillarboxcolor);
  }

  if (bordleft > 0)
  {
    // Left
    V_FillRect(0, bordtop, bordleft, SCREENHEIGHT - bordbottom - bordtop, pillarboxcolor);
    // Right
    V_FillRect(SCREENWIDTH - bordright, bordtop, bordright, SCREENHEIGHT - bordbottom - bordtop, pillarboxcolor);
  }
}

void V_ClearBorderbox(const char* lump, int screenfill)
{
  dboolean ColorBorder = dsda_IntConfig(dsda_config_colored_borderbox) && (lump != NULL);

  if (render_stretch_hud == patch_stretch_fit_to_width)
    return;

  V_DrawBorder(ColorBorder ? V_GetBorderColor(lump) : 0, screenfill);
}

// DWF 2012-05-10
// Euclid's algorithm to find the greatest common divisor.
static unsigned int gcd (unsigned int n, unsigned int d) { return (d ? gcd(d, n%d) : n); }

// DWF 2012-05-10
// Reduce aspect ratio fractions to make the log messages nicer.  Even if
// integer math were still being used for FPS scaling, this would not
// necessarily speed it up, but it does no harm.
// Order of parameters (numerator, denominator) doesn't matter.
static void ReduceFraction (unsigned *num1, unsigned *num2)
{
  unsigned int g;
  assert(*num1 || *num2);
  g = gcd (*num1, *num2);
  *num1 /= g;
  *num2 /= g;
}

// DWF 2012-05-01
// C substitute for C++ std::swap.
static void swap(unsigned int *num1, unsigned int *num2)
{
  unsigned int temp = *num1;
  *num1 = *num2;
  *num2 = temp;
}

// DWF 2012-05-01
// Set global variables for video scaling.
void SetRatio(int width, int height)
{
  lprintf(LO_DEBUG, "SetRatio: width/height parameters %dx%d\n", width, height);

  ratio_multiplier = width;
  ratio_scale = height;
  ReduceFraction(&ratio_multiplier, &ratio_scale);

  // The terms storage aspect ratio, pixel aspect ratio, and display aspect
  // ratio came from Wikipedia.  SAR x PAR = DAR
  lprintf(LO_DEBUG, "SetRatio: storage aspect ratio %u:%u\n", ratio_multiplier, ratio_scale);
  if (height == 200 || height == 400 || !dsda_IntConfig(dsda_config_aspect_ratio_correction))
  {
    lprintf(LO_DEBUG, "SetRatio: recognized VGA mode with pixel aspect ratio 5:6\n");
    ratio_multiplier = width * 5;
    ratio_scale = height * 6;
    ReduceFraction(&ratio_multiplier, &ratio_scale);
  }
  else
  {
    lprintf(LO_DEBUG, "SetRatio: assuming square pixels\n");
  }
  lprintf(LO_DEBUG, "SetRatio: display aspect ratio %u:%u\n", ratio_multiplier, ratio_scale);

  // If user wants to force aspect ratio, let them.
  {
    unsigned int new_multiplier = ratio_multiplier;
    unsigned int new_scale = ratio_scale;
    int render_aspect = dsda_IntConfig(dsda_config_render_aspect);

    // Hardcoded to match render_aspects_list
    switch (render_aspect)
    {
      case 0:
        break;
      case 1:
        new_multiplier = 16;
        new_scale = 9;
        break;
      case 2:
        new_multiplier = 16;
        new_scale = 10;
        break;
      case 3:
        new_multiplier = 4;
        new_scale = 3;
        break;
      case 4:
        new_multiplier = 5;
        new_scale = 4;
        break;
      default:
        lprintf(LO_ERROR, "SetRatio: render_aspect has invalid value %d\n", render_aspect);
    }

    if (ratio_multiplier != new_multiplier || ratio_scale != new_scale)
    {
      lprintf(LO_DEBUG, "SetRatio: overruled by user configuration setting\n");
      ratio_multiplier = new_multiplier;
      ratio_scale = new_scale;
      lprintf(LO_DEBUG, "SetRatio: revised display aspect ratio %u:%u\n", ratio_multiplier, ratio_scale);
    }
  }

  gl_ratio = RMUL * ratio_multiplier / ratio_scale;
  lprintf(LO_DEBUG, "SetRatio: gl_ratio %f\n", gl_ratio);

  // Calculate modified multiplier following the pattern of the old
  // BaseRatioSizes table in PrBoom-Plus 2.5.1.3.
  swap(&ratio_multiplier, &ratio_scale);
  ratio_multiplier *= 4;
  ratio_scale *= 3;
  ReduceFraction(&ratio_multiplier, &ratio_scale);

  tallscreen = (ratio_scale < ratio_multiplier);
  if (tallscreen)
  {
    float ratio_quotient = (float)ratio_multiplier/ratio_scale;
    float ratio_percentage = (ratio_quotient - 1) * 100.0f;
    psprite_offset = (int)(ratio_percentage*FRACUNIT);

    lprintf(LO_DEBUG, "SetRatio: tallscreen aspect recognized; flipping multiplier\n");
    swap(&ratio_multiplier, &ratio_scale);
  }
  else
  {
    psprite_offset = 0;
  }
  lprintf(LO_DEBUG, "SetRatio: multiplier %u/%u\n", ratio_multiplier, ratio_scale);

  // The rest is carried over from CheckRatio in PrBoom-Plus 2.5.1.3.
  if (tallscreen)
  {
    WIDE_SCREENWIDTH = SCREENWIDTH;
    WIDE_SCREENHEIGHT = SCREENHEIGHT * ratio_multiplier / ratio_scale;
  }
  else
  {
    WIDE_SCREENWIDTH = SCREENWIDTH * ratio_multiplier / ratio_scale;
    WIDE_SCREENHEIGHT = SCREENHEIGHT;
  }

  WIDE_SCREENWIDTH = MAX(1, WIDE_SCREENWIDTH);
  WIDE_SCREENHEIGHT = MAX(1, WIDE_SCREENHEIGHT);

  yaspectmul = Scale((320<<FRACBITS), WIDE_SCREENHEIGHT, 200 * WIDE_SCREENWIDTH);

  dsda_EvaluatePatchScale();

  SCREEN_320x200 =
    (SCREENWIDTH == 320) && (SCREENHEIGHT == 200) &&
    (WIDE_SCREENWIDTH == 320) && (WIDE_SCREENHEIGHT == 200);
}

void V_GetWideRect(int *x, int *y, int *w, int *h, enum patch_translation_e flags)
{
  stretch_param_t *params = dsda_StretchParams(flags);
  int sx = *x;
  int sy = *y;

  *x = params->video->x1lookup[*x];
  *y = params->video->y1lookup[*y];
  *w = params->video->x2lookup[sx + *w - 1] - *x + 1;
  *h = params->video->y2lookup[sy + *h - 1] - *y + 1;
  *x += params->deltax1;
  *y += params->deltay1;
}

//
// V_BestColor
//
// Adapted from zdoom -- thanks to Randy Heit.
//
// This always assumes a 256-color palette;
// it's intended for use in startup functions to match hard-coded
// color values to the best fit in the game's palette (allows
// cross-game usage among other things).
//
int V_BestColor(const unsigned char *palette, int r, int g, int b)
{
  int color;

  // use color 0 as a worst-case match for any color
  int bestcolor = 0;
  int bestdist = 257 * 257 + 257 * 257 + 257 * 257;

  for (color = 0; color < 256; color++)
  {
    int dr, dg, db, dist;

    dr = r - *palette++;
    dg = g - *palette++;
    db = b - *palette++;

    dist = dr * dr + dg * dg + db * db;

    if (dist < bestdist)
    {
      // exact match
      if (dist == 0)
        return color;

      bestdist = dist;
      bestcolor = color;
    }
  }

  return bestcolor;
}

//
// V_BestColor
//
// Adapted from zdoom -- thanks to Randy Heit.
//
// This gets colors from a string (hex or RGB)
// It also understands X11 color names used by ZDoom
// This is required for STARTUP color support
//
static int V_ParseZDoomHex(const char *hex)
{
  int result = 0;
  const char *start = hex;

  while (*hex)
  {
    result <<= 4;
    if (*hex >= '0' && *hex <= '9')
      result += *hex - '0';
    else if (*hex >= 'a' && *hex <= 'f')
      result += 10 + *hex - 'a';
    else if (*hex >= 'A' && *hex <= 'F')
      result += 10 + *hex - 'A';
    else
    {
      lprintf(LO_WARN, "Bad hex number: %s\n", start);
      return 0;
    }
    ++hex;
  }

  return result;
}

static dboolean V_ZDoomColorNameMatches(const char *candidate, size_t length, const char *name)
{
  size_t i;

  if (length != strlen(name))
    return false;

  for (i = 0; i < length; ++i)
    if (tolower((unsigned char)candidate[i]) != tolower((unsigned char)name[i]))
      return false;

  return true;
}

static dboolean V_ZDoomGetColorStringByName(const char *name, int color[3])
{
  int lump = W_CheckNumForName("X11R6RGB");
  const char *cursor;
  const char *end;

  if (lump == LUMP_NOT_FOUND)
  {
    lprintf(LO_WARN, "X11R6RGB lump not found\n");
    return false;
  }

  cursor = W_LumpByNum(lump);
  end = cursor + W_LumpLength(lump);

  while (cursor < end)
  {
    const char *line_end = cursor;
    const char *name_start;
    const char *name_end;
    int component;

    while (line_end < end && *line_end != '\n')
      ++line_end;
    while (cursor < line_end && *cursor <= ' ')
      ++cursor;

    if (cursor == line_end || *cursor == '!')
    {
      cursor = line_end + (line_end < end);
      continue;
    }

    for (component = 0; component < 3; ++component)
    {
      int value = 0;

      while (cursor < line_end && *cursor <= ' ')
        ++cursor;
      if (cursor == line_end || !isdigit((unsigned char)*cursor))
        break;
      while (cursor < line_end && isdigit((unsigned char)*cursor))
      {
        value = value * 10 + *cursor - '0';
        ++cursor;
      }
      color[component] = value;
    }

    if (component != 3)
    {
      lprintf(LO_WARN, "X11R6RGB lump is corrupt\n");
      return false;
    }

    while (cursor < line_end && *cursor <= ' ')
      ++cursor;
    name_start = cursor;
    name_end = line_end;
    while (name_end > name_start && name_end[-1] <= ' ')
      --name_end;

    if (V_ZDoomColorNameMatches(name_start, name_end - name_start, name))
      return true;

    cursor = line_end + (line_end < end);
  }

  return false;
}

void V_ZDoomGetColor(const char *string, int *red, int *green, int *blue)
{
  int color[3];
  char value[3] = { 0, 0, 0 };
  const char *p = string;
  int i;

  if (V_ZDoomGetColorStringByName(p, color))
  {
    *red = color[0];
    *green = color[1];
    *blue = color[2];
    return;
  }

  if (*p == '#')
  {
    size_t length = strlen(p);

    if (length == 7)
    {
      for (i = 0; i < 3; ++i)
      {
        value[0] = p[1 + i * 2];
        value[1] = p[2 + i * 2];
        color[i] = V_ParseZDoomHex(value);
      }
    }
    else if (length == 4)
    {
      for (i = 0; i < 3; ++i)
      {
        value[0] = value[1] = p[1 + i];
        color[i] = V_ParseZDoomHex(value);
      }
    }
    else
      color[0] = color[1] = color[2] = 0;
  }
  else if (strlen(p) == 6)
  {
    char *end;
    long packed = strtol(p, &end, 16);

    if (!*end)
    {
      color[0] = (packed >> 16) & 0xff;
      color[1] = (packed >> 8) & 0xff;
      color[2] = packed & 0xff;
    }
    else
      goto spaced;
  }
  else
  {
  spaced:
    for (i = 0; i < 3; ++i)
    {
      int length = 0;

      while (*p <= ' ' && *p)
        ++p;
      while (*p > ' ')
      {
        if (length < 2)
          value[length] = *p;
        ++length;
        ++p;
      }

      if (!length)
        color[i] = 0;
      else
      {
        if (length == 1)
          value[1] = value[0];
        color[i] = V_ParseZDoomHex(value);
      }
    }
  }

  *red = color[0];
  *green = color[1];
  *blue = color[2];
}

// Alt-Enter: fullscreen <-> windowed
void V_ToggleFullscreen(void)
{
  dsda_UpdateIntConfig(dsda_config_use_fullscreen, !desired_fullscreen, true);
}

void V_ChangeScreenResolution(void)
{
  I_UpdateVideoMode();

  if (V_IsOpenGLMode())
  {
    gld_PreprocessLevel();
  }
}

void V_FillRectVPT(int x, int y, int width, int height, byte color, enum patch_translation_e flags)
{
  V_GetWideRect(&x, &y, &width, &height, flags);
  V_FillRect(x, y, width, height, color);
}

int V_FillHeightVPT(int y, int height, byte color, enum patch_translation_e flags)
{
  stretch_param_t *params = dsda_StretchParams(flags);
  int sy = y;

  y = params->video->y1lookup[y];
  height = params->video->y2lookup[sy + height - 1] - y + 1;
  y += params->deltay1;
  V_FillRect(0, y, SCREENWIDTH, height, color);

  return height;
}

//
//
// Heretic / Hexen
//
//

void V_DrawRawScreen(const char *lump_name)
{
  // e6y: wide-res
  V_ClearBorder(lump_name);

  V_DrawRawScreenOffset(lump_name, 0, 0, VPT_STRETCH);
}

void V_DrawRawScreenOffset(const char *lump_name, float x_offset, float y_offset, enum patch_translation_e flags)
{
  int lump_num = W_CheckNumForName(lump_name);
  int lumpheight = 200;
  int lumpwidth = W_LumpLength(lump_num) / lumpheight;

  if (!R_IsPatchLump(lump_num))
  {
    stretch_param_t* stretch;
    float ratio_x, ratio_y;
    float x, y;
    int width = lumpwidth;
    int height = lumpheight;

    if (flags & VPT_STRETCH_MASK)
    {
      // ratio Correction
      stretch = dsda_StretchParams(flags);
      ratio_x = stretch->video->width / 320.f;
      ratio_y = stretch->video->height / 200.f;

      // scale variables based on ratio factors
      width = (int)(lumpwidth * ratio_x);
      height = (int)(lumpheight * ratio_y);

      x = stretch->deltax1 + x_offset * ratio_x;

      // Center wide raw screens
      if (lumpwidth > 320)
        x -= (lumpwidth - 320) * ratio_x / 2.0f;

      y = stretch->deltay1 + y_offset * ratio_y;
    }
    else
    {
      x = x_offset;
      y = y_offset;
    }

    // draw the RAW screen
    V_FillNumRawPrecise(lump_num, x, y, lumpwidth, lumpheight, width, height, flags);
  }
  else
  {
    // custom widescreen assets are a different format
    V_DrawNamePatchPreciseFS(x_offset, y_offset, lump_name, CR_DEFAULT, flags);
  }
}
