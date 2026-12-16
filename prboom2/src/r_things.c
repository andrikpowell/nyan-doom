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
 *  Refresh of things, i.e. objects represented by sprites.
 *
 *-----------------------------------------------------------------------------*/

#include "doomstat.h"
#include "w_wad.h"
#include "r_main.h"
#include "r_bsp.h"
#include "r_segs.h"
#include "r_draw.h"
#include "r_things.h"
#include "r_fps.h"
#include "v_video.h"
#include "p_pspr.h"
#include "lprintf.h"
#include "e6y.h"//e6y

#include "dsda/configuration.h"
#include "dsda/render_stats.h"
#include "dsda/settings.h"

#define BASEYCENTER 100

static int *clipbot = NULL; // killough 2/8/98: // dropoff overflow
static int *cliptop = NULL; // change to MAX_*  // dropoff overflow

//
// Sprite rotation 0 is facing the viewer,
//  rotation 1 is one angle turn CLOCKWISE around the axis.
// This is not the same as the angle,
//  which increases counter clockwise (protractor).
// There was a lot of stuff grabbed wrong, so I changed it...
//

fixed_t pspriteiscale;
// proff 11/06/98: Added for high-res
fixed_t pspritexscale;
fixed_t pspriteyscale;
fixed_t pspriteiyscale;

static const lighttable_t **spritelights;        // killough 1/25/98 made static

//e6y: added for GL
float pspriteyscale_f;
float pspritexscale_f;

typedef struct drawseg_xrange_item_s
{
  short x1, x2;
  drawseg_t *user;
} drawseg_xrange_item_t;

typedef struct drawsegs_xrange_s
{
  drawseg_xrange_item_t *items;
  int count;
} drawsegs_xrange_t;

#define DS_RANGE_LEVELS 6
#define DS_RANGES_COUNT ((1 << DS_RANGE_LEVELS) - 1)
static drawsegs_xrange_t drawsegs_xranges[DS_RANGES_COUNT];

static drawseg_xrange_item_t *drawsegs_xrange;
static unsigned int drawsegs_xrange_size = 0;
static int drawsegs_xrange_count = 0;

// constant arrays
//  used for psprite clipping and initializing clipping

// e6y: resolution limitation is removed
int *negonearray;        // killough 2/8/98: // dropoff overflow
int *screenheightarray;  // change to MAX_* // dropoff overflow

//
// INITIALIZATION FUNCTIONS
//

// variables used to look up and range check thing_t sprites patches

spritedef_t *sprites;

#define MAX_SPRITE_FRAMES 30          /* Macroized -- killough 1/25/98 */

static spriteframe_t sprtemp[MAX_SPRITE_FRAMES];
static int maxframe;

void R_InitSpritesRes(void)
{
  if (xtoviewangle) Z_Free(xtoviewangle);
  if (linearskyangle) Z_Free (linearskyangle);
  if (negonearray) Z_Free(negonearray);
  if (screenheightarray) Z_Free(screenheightarray);

  xtoviewangle = Z_Calloc(1, (SCREENWIDTH + 1) * sizeof(*xtoviewangle));
  linearskyangle = Z_Calloc(1, (SCREENWIDTH + 1) * sizeof(*linearskyangle));
  negonearray = Z_Calloc(1, SCREENWIDTH * sizeof(*negonearray));
  screenheightarray = Z_Calloc(1, SCREENWIDTH * sizeof(*screenheightarray));

  if (clipbot) Z_Free(clipbot);

  clipbot = Z_Calloc(1, 2 * SCREENWIDTH * sizeof(*clipbot));
  cliptop = clipbot + SCREENWIDTH;
}

void R_UpdateVisSpriteTranMap(vissprite_t *vis, mobj_t *thing)
{
  if (thing && thing->tranmap)
    vis->tranmap = thing->tranmap;
  else if (vis->mobjflags & g_mf_translucent ||
           vis->mobjflags & g_mf_translucent_reverse)
    vis->tranmap = main_tranmap;
  else
    vis->tranmap = NULL;
}

//
// R_InstallSpriteLump
// Local function for R_InitSprites.
//

static void R_InstallSpriteLump(int lump, unsigned frame,
                                char rot, dboolean flipped)
{
  unsigned int rotation;

  if (rot >= '0' && rot <= '9')
  {
    rotation = rot - '0';
  }
  else if (rot >= 'A')
  {
    rotation = rot - 'A' + 10;
  }
  else
  {
    rotation = 17;
  }

  if (frame >= MAX_SPRITE_FRAMES || rotation > 16)
    I_Error("R_InstallSpriteLump: Bad frame characters in lump %i", lump);

  if ((int) frame > maxframe)
    maxframe = frame;

  if (rotation == 0)
    {    // the lump should be used for all rotations
      int r;
      for (r = 14; r >= 0; r -= 2)
        if (sprtemp[frame].lump[r] == -1)
          {
            sprtemp[frame].lump[r] = lump - firstspritelump;
            sprtemp[frame].flip[r] = (byte)flipped;
            sprtemp[frame].rotate = false; //jff 4/24/98 if any subbed, rotless
          }
      return;
    }

  // the lump is only used for one rotation

  if (rotation <= 8)
  {
    rotation = (rotation - 1) * 2;
  }
  else
  {
    rotation = (rotation - 9) * 2 + 1;
  }

  if (sprtemp[frame].lump[rotation] == -1)
    {
      sprtemp[frame].lump[rotation] = lump - firstspritelump;
      sprtemp[frame].flip[rotation] = (byte)flipped;
      sprtemp[frame].rotate = true; //jff 4/24/98 only change if rot used
    }
}

//
// R_InitSpriteDefs
// Pass a null terminated list of sprite names
// (4 chars exactly) to be used.
//
// Builds the sprite rotation matrixes to account
// for horizontally flipped sprites.
//
// Will report an error if the lumps are inconsistent.
// Only called at startup.
//
// Sprite lump names are 4 characters for the actor,
//  a letter for the frame, and a number for the rotation.
//
// A sprite that is flippable will have an additional
//  letter/number appended.
//
// The rotation character can be 0 to signify no rotations.
//
// 1/25/98, 1/31/98 killough : Rewritten for performance
//
// Empirically verified to have excellent hash
// properties across standard Doom sprites:

#define R_SpriteNameHash(s) ((unsigned)((s)[0]-((s)[1]*3-(s)[3]*2-(s)[2])*2))

static void R_InitSpriteDefs(const char * const * namelist)
{
  size_t numentries = lastspritelump-firstspritelump+1;
  struct { int index, next; } *hash;
  int i;

  if (!numentries || !*namelist)
    return;

  sprites = Z_Calloc(num_sprites, sizeof(*sprites));

  // Create hash table based on just the first four letters of each sprite
  // killough 1/31/98

  hash = Z_Malloc(sizeof(*hash)*numentries); // allocate hash table

  for (i=0; (size_t)i<numentries; i++)             // initialize hash table as empty
    hash[i].index = -1;

  for (i=0; (size_t)i<numentries; i++)             // Prepend each sprite to hash chain
    {                                      // prepend so that later ones win
      int j = R_SpriteNameHash(lumpinfo[i+firstspritelump].name) % numentries;
      hash[i].next = hash[j].index;
      hash[j].index = i;
    }

  // scan all the lump names for each of the names,
  //  noting the highest frame letter.

  for (i=0 ; i<num_sprites ; i++)
    {
      int k;
      int rot;
      const char *spritename;
      int j;

      spritename = namelist[i];
      if (!spritename)
        continue;

      j = hash[R_SpriteNameHash(spritename) % numentries].index;
      if (j >= 0)
        {
          memset(sprtemp, -1, sizeof(sprtemp));
          for (k = 0; k < MAX_SPRITE_FRAMES; k++)
            memset(sprtemp[k].flip, 0, sizeof(sprtemp[k].flip));

          maxframe = -1;
          do
            {
              register lumpinfo_t *lump = lumpinfo + j + firstspritelump;

              // Fast portable comparison -- killough
              // (using int pointer cast is nonportable):

              if (!((lump->name[0] ^ spritename[0]) |
                    (lump->name[1] ^ spritename[1]) |
                    (lump->name[2] ^ spritename[2]) |
                    (lump->name[3] ^ spritename[3])))
                {
                  R_InstallSpriteLump(j+firstspritelump,
                                      lump->name[4] - 'A',
                                      lump->name[5],
                                      false);
                  if (lump->name[6])
                    R_InstallSpriteLump(j+firstspritelump,
                                        lump->name[6] - 'A',
                                        lump->name[7],
                                        true);
                }
            }
          while ((j = hash[j].next) >= 0);

          // check the frames that were found for completeness
          if ((sprites[i].numframes = ++maxframe))  // killough 1/31/98
            {
              int frame;
              for (frame = 0; frame < maxframe; frame++)
              {
                switch (sprtemp[frame].rotate)
                  {
                  case -1:
                    // no rotations were found for that frame at all
                    //I_Error ("R_InitSprites: No patches found "
                    //         "for %.8s frame %c", namelist[i], frame+'A');
                    break;

                  case 0:
                    // only the first rotation is needed
                    for (rot = 1; rot < 16; rot++)
                    {
                      sprtemp[frame].lump[rot] = sprtemp[frame].lump[0];
                      // If the frame is flipped, they all should be
                      sprtemp[frame].flip[rot] = sprtemp[frame].flip[0];
                    }
                    break;

                  case 1:
                    // must have all 8 frames
                    for (rot = 0; rot < 8; rot++)
                    {
                      if (sprtemp[frame].lump[rot * 2 + 1] == -1)
                      {
                        sprtemp[frame].lump[rot * 2 + 1] = sprtemp[frame].lump[rot * 2];
                        sprtemp[frame].flip[rot * 2 + 1] = sprtemp[frame].flip[rot * 2];
                      }
                      if (sprtemp[frame].lump[rot * 2] == -1)
                      {
                        sprtemp[frame].lump[rot * 2] = sprtemp[frame].lump[rot * 2 + 1];
                        sprtemp[frame].flip[rot * 2] = sprtemp[frame].flip[rot * 2 + 1];
                      }

                    }
                    for (rot = 0; rot < 16; rot++)
                    {
                      if (sprtemp[frame].lump[rot] == -1)
                        I_Error ("R_InitSprites: Sprite %.8s frame %c "
                                 "is missing rotations",
                                 namelist[i], frame+'A');
                    }
                    break;
                  }
              }

              for (frame = 0; frame < maxframe; frame++)
              {
                if (sprtemp[frame].rotate == -1)
                {
                  memset(&sprtemp[frame].lump, 0, sizeof(sprtemp[0].lump));
                  memset(&sprtemp[frame].flip, 0, sizeof(sprtemp[0].flip));
                  sprtemp[frame].rotate = 0;
                }
              }

              // allocate space for the frames present and copy sprtemp to it
              sprites[i].spriteframes =
                Z_Malloc (maxframe * sizeof(spriteframe_t));
              memcpy (sprites[i].spriteframes, sprtemp,
                      maxframe*sizeof(spriteframe_t));
            }
        }
    }
  Z_Free(hash);             // free hash table
}

//
// GAME FUNCTIONS
//

static vissprite_t *vissprites, **vissprite_ptrs;  // killough
static int num_vissprite, num_vissprite_total, num_vissprite_alloc, num_vissprite_ptrs;
static vissprite_t overflow_vissprite;

//
// R_InitSprites
// Called at program start.
//

void R_InitSprites(const char * const *namelist)
{
  int i;
  for (i=0; i<SCREENWIDTH; i++)    // killough 2/8/98
    negonearray[i] = -1;
  R_InitSpriteDefs(namelist);
}

//
// R_ClearSprites
// Called at frame start.
//

void R_ClearSprites (void)
{
  num_vissprite = 0;            // killough
  num_vissprite_total = 0;
}

//
// R_NewVisSprite
//

static vissprite_t *R_NewVisSprite(void)
{
  ++num_vissprite_total;

  if (dsda_VanillaSpriteLimit() && num_vissprite >= 128)
    return &overflow_vissprite;

  if (num_vissprite >= num_vissprite_alloc)             // killough
    {
      size_t num_vissprite_alloc_prev = num_vissprite_alloc;

      num_vissprite_alloc = num_vissprite_alloc ? num_vissprite_alloc*2 : 128;
      vissprites = Z_Realloc(vissprites,num_vissprite_alloc*sizeof(*vissprites));

      //e6y: set all fields to zero
      memset(vissprites + num_vissprite_alloc_prev, 0,
        (num_vissprite_alloc - num_vissprite_alloc_prev)*sizeof(*vissprites));
    }
 return vissprites + num_vissprite++;
}

//
// R_DrawMaskedColumn
// Used for sprites and masked mid textures.
// Masked means: partly transparent, i.e. stored
//  in posts/runs of opaque pixels.
//

int   *mfloorclip;   // dropoff overflow
int   *mceilingclip; // dropoff overflow
fixed_t spryscale;
int64_t sprtopscreen;
int colheight; // Scaled software fuzz

void R_DrawMaskedColumn(
  const rpatch_t *patch,
  R_DrawColumn_f colfunc,
  draw_column_vars_t *dcvars,
  const rcolumn_t *column,
  const rcolumn_t *prevcolumn,
  const rcolumn_t *nextcolumn
)
{
  int     i;
  int64_t     topscreen;
  int64_t     bottomscreen;
  fixed_t basetexturemid = dcvars->texturemid;
  dboolean tutti_frutti = false;

  colheight = 0;

  dcvars->texheight = patch->height; // killough 11/98

  // Draw the full Medusa post without wrapping at the texture height
  if (dcvars->flags & DRAW_COLUMN_MEDUSA)
    dcvars->texheight = column->posts[0].length;

  if ((dcvars->flags & DRAW_COLUMN_WALLTEXTURE) && dsda_VanillaTextureEmulation())
    tutti_frutti = true;

  for (i=0; i<column->numPosts; i++) {
      const rpost_t *post = &column->posts[i];

      // calculate unclipped screen coordinates for post
      topscreen = sprtopscreen + (int64_t)spryscale*post->topdelta;
      bottomscreen = topscreen + (int64_t)spryscale*post->length;

      // get full height of playersprite
      dcvars->pspritepostheight = dcvars->isplayersprite ? post->length : 0;

      dcvars->yl = (int)((topscreen+FRACUNIT-1)>>FRACBITS);
      dcvars->yh = (int)((bottomscreen-1)>>FRACBITS);

      if (dcvars->yh >= mfloorclip[dcvars->x])
        dcvars->yh = mfloorclip[dcvars->x]-1;

      if (dcvars->yl <= mceilingclip[dcvars->x])
        dcvars->yl = mceilingclip[dcvars->x]+1;

      if (dcvars->yh >= dcvars->baseclip && dcvars->baseclip != -1)
        dcvars->yh = dcvars->baseclip;

      // killough 3/2/98, 3/27/98: Failsafe against overflow/crash:
      if (dcvars->yl >= 0 && dcvars->yl <= dcvars->yh && dcvars->yh < viewheight)
        {

          if (tutti_frutti)
          {
            dcvars->source     = (column->vanilla_pixels     ? column->vanilla_pixels     : column->pixels)     + post->topdelta;
            dcvars->prevsource = (prevcolumn->vanilla_pixels ? prevcolumn->vanilla_pixels : prevcolumn->pixels) + post->topdelta;
            dcvars->nextsource = (nextcolumn->vanilla_pixels ? nextcolumn->vanilla_pixels : nextcolumn->pixels) + post->topdelta;
          }
          else
          {
            dcvars->source     = column->pixels + post->topdelta;
            dcvars->prevsource = prevcolumn->pixels + post->topdelta;
            dcvars->nextsource = nextcolumn->pixels + post->topdelta;
          }

          dcvars->texturemid = basetexturemid - (post->topdelta<<FRACBITS);

          dcvars->edgeslope = post->slope;
          // Drawn by either R_DrawColumn
          //  or (SHADOW) R_DrawFuzzColumn.
          dcvars->drawingmasked = 1; // POPE
          colfunc (dcvars);
          dcvars->drawingmasked = 0; // POPE

          colheight += dcvars->yh - dcvars->yl + 1;
        }
    }
  dcvars->texturemid = basetexturemid;
}

static void R_SetSpritelights(int lightlevel, int tint)
{
  int lightnum;

  // Enhanced Light Amp - Allow dark areas to be seen
  if (nyan_liteamp && (lightlevel <= 64))
    lightlevel = 64;

  lightnum = (lightlevel >> LIGHTSEGSHIFT) + (extralight * LIGHTBRIGHT);

  if (nyan_liteamp)
    lightnum += NYAN_LITESCALE;

  // ID24 per-sector colormaps
  spritelights = tint ? c_scalelight[tint][CLAMP(lightnum, 0, LIGHTLEVELS - 1)]
                      : scalelight[CLAMP(lightnum, 0, LIGHTLEVELS - 1)];
}

static void R_UpdateFuzzCellSize(vissprite_t *vis)
{
    const rpatch_t *patch       = R_PatchByNum(vis->patch + firstspritelump);
    int sprite_height           = LittleShort(patch->height);
    float sprite_screen_height  = (float)(sprite_height * (vis->scale / FRACUNIT));
    float screen_space_factor;
    float base_fuzzcellsize;

    // Skip scaling when set to default
    if (dsda_IntConfig(dsda_config_fuzzscale) == 0)
    {
      scaled_fuzzcellsize = fuzzcellsize;
      return;
    }

    // Set screen height to match sprite height
    if (vis->scale == 0)
      sprite_screen_height = (float)sprite_height;

    // Dynamically adjust minimum fuzz size based on screen height (resolution)
    screen_space_factor   = sprite_screen_height / (float)sprite_height;
    base_fuzzcellsize     = screen_space_factor / 3;

    // distance fuzz limit for higher resolutions
    if (base_fuzzcellsize < (float)min_fuzzcellsize)
      base_fuzzcellsize = (float)min_fuzzcellsize;

    // clamp fuzz
    if (base_fuzzcellsize < 1) base_fuzzcellsize = 1;
    if (base_fuzzcellsize > base_fuzzcellsize * 3) base_fuzzcellsize = base_fuzzcellsize * 3;
    
    // update fuzzcellsize
    scaled_fuzzcellsize = (int)(base_fuzzcellsize);
}


//
// R_DrawVisSprite
//  mfloorclip and mceilingclip should also be set.
//
// CPhipps - new wad lump handling, *'s to const*'s
static void R_DrawVisSprite(vissprite_t *vis)
{
  int      texturecolumn;
  fixed_t  frac;
  const rpatch_t *patch = R_PatchByNum(vis->patch+firstspritelump);
  R_DrawColumn_f colfunc;
  draw_column_vars_t dcvars;
  int isColor = 0;
  int isTranslucenct = 0;
  int hexen_reverse_trans = 0;

  R_SetDefaultDrawColumnVars(&dcvars);

  dcvars.colormap = vis->colormap;

  if (vis->mobjflags & MF_PLAYERSPRITE)
    dcvars.isplayersprite = true;

  // Add second Hexen translucent function
  if (hexen && vis->mobjflags & MF_SHADOW)
    hexen_reverse_trans++;

  // killough 4/11/98: rearrange and handle translucent sprites
  // mixed with translucent/non-translucenct 2s normals

  if (!dcvars.colormap)   // NULL colormap = shadow draw
  {
    R_SetFuzzColumnMode();
    if (vis->mobjflags & MF_PLAYERSPRITE) // Don't scale fuzz for player weapon sprites
    {
      R_ResetFuzzCol(colheight); // Reset fuzz column for new sprite
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_FUZZ, RDRAW_FILTER_POINT);    // killough 3/14/98
    }
    else // Nyan distance scaled fuzz
    {
      R_ResetFuzzColScaled(colheight);  // Reset fuzz column for new sprite
      R_UpdateFuzzCellSize(vis);
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_FUZZ_SCALED, RDRAW_FILTER_POINT);
    }
  }
  else
  {
    if (vis->color || vis->mobjflags & MF_TRANSLATION)
    {
      if (vis->color)
        dcvars.translation = colrngs[vis->color];
      else
      {
        dcvars.translation = translationtables - 256 +
          (raven ? ((vis->pclass - 1) * ((g_maxplayers - 1) * 256)) : 0) +
          ((vis->mobjflags & MF_TRANSLATION) >> (MF_TRANSSHIFT - 8) );
      }
      isColor++;
    }

    if (vis->tranmap)
    {
      tranmap = vis->tranmap;
      isTranslucenct++;
    }

    if (isColor && isTranslucenct)
      colfunc = R_GetDrawColumnFunc(hexen_reverse_trans ? RDC_PIPELINE_ALT_TRTL : RDC_PIPELINE_TRTL, RDRAW_FILTER_POINT);
    else if (isTranslucenct)
      colfunc = R_GetDrawColumnFunc(hexen_reverse_trans ? RDC_PIPELINE_ALT_TL : RDC_PIPELINE_TRANSLUCENT, RDRAW_FILTER_POINT);
    else if (isColor)
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_TRANSLATED, RDRAW_FILTER_POINT);
    else
      colfunc = R_GetDrawColumnFunc(RDC_PIPELINE_STANDARD, RDRAW_FILTER_POINT); // killough 3/14/98, 4/11/98
  }

// proff 11/06/98: Changed for high-res
  dcvars.iscale = FixedDiv (FRACUNIT, vis->scale);
  dcvars.texturemid = vis->texturemid;
  frac = vis->startfrac;
  spryscale = vis->scale;
  sprtopscreen = centeryfrac - FixedMul64(dcvars.texturemid, spryscale);

  // check to see if weapon is a vissprite
  if(vis->mobjflags & MF_PLAYERSPRITE)
  {
    // [FG] fix garbage lines at the top of weapon sprites
    dcvars.iscale = pspriteiyscale;
    dcvars.texturemid += FixedMul(((centery - viewheight/2)<<FRACBITS), dcvars.iscale);
    sprtopscreen += (viewheight/2 - centery)<<FRACBITS;
  }

  if (vis->floorclip && !(vis->mobjflags & MF_PLAYERSPRITE))
  {
    int64_t sprbotscreen = sprtopscreen + (int64_t)LittleShort(patch->height) * spryscale;
    dcvars.baseclip = (int)((sprbotscreen - FixedMul64(vis->floorclip, spryscale)) >> FRACBITS);
  }

  for (dcvars.x=vis->x1 ; dcvars.x<=vis->x2 ; dcvars.x++, frac += vis->xiscale)
    {
      texturecolumn = frac>>FRACBITS;

      if (!dcvars.colormap) R_CheckFuzzCol(dcvars.x, colheight);

      R_DrawMaskedColumn(
        patch,
        colfunc,
        &dcvars,
        R_GetPatchColumnClamped(patch, texturecolumn),
        R_GetPatchColumnClamped(patch, texturecolumn-1),
        R_GetPatchColumnClamped(patch, texturecolumn+1)
      );
    }
}

int r_near_clip_plane = MINZ;

void R_SetClipPlanes(void)
{
  // thing is behind view plane?
  if ((V_IsOpenGLMode()) && (HaveMouseLook() || (render_fov > FOV90) && (simple_shadows.loaded)))
  {
    r_near_clip_plane = -(FRACUNIT * MAX(64, simple_shadows.max_radius));
  }
  else
  {
    r_near_clip_plane = MINZ;
  }
}

//
// R_ProjectSprite
// Generates a vissprite for a thing if it might be visible.
//

dboolean LevelUseFullBright = true;

static void R_ProjectSprite (mobj_t* thing, int lightlevel)
{
  dboolean  first_person;
  fixed_t   gzt, gzb;               // killough 3/27/98
  fixed_t   tx;
  fixed_t   xscale;
  int       x1;
  int       x2;
  spritedef_t   *sprdef;
  spriteframe_t *sprframe;
  int       lump;
  dboolean   flip;
  vissprite_t *vis;
  fixed_t   iscale;
  int heightsec;      // killough 3/27/98
  sector_t *sec;
  int tint;

  // transform the origin point
  //e6y
  fixed_t tr_x, tr_y;
  fixed_t fx, fy, fz;
  fixed_t gxt, gyt;
  fixed_t tz, tz2;
  int width;

  if (thing->flags2 & MF2_DONTDRAW)
  {
    return;
  }

  if (V_IsOpenGLMode())
  {
    gld_ProjectSprite(thing, lightlevel);
    return;
  }

  if (R_ViewInterpolation())
  {
    fx = thing->PrevX + FixedMul (tic_vars.frac, thing->x - thing->PrevX);
    fy = thing->PrevY + FixedMul (tic_vars.frac, thing->y - thing->PrevY);
    fz = thing->PrevZ + FixedMul (tic_vars.frac, thing->z - thing->PrevZ);
  }
  else
  {
    fx = thing->x;
    fy = thing->y;
    fz = thing->z;
  }

  tr_x = fx - viewx;
  tr_y = fy - viewy;

  gxt = FixedMul(tr_x,viewcos);
  gyt = -FixedMul(tr_y,viewsin);

  tz = gxt-gyt;

  // thing is behind view plane?
  if (tz < r_near_clip_plane)
    return;

  xscale = FixedDiv(projection, tz);

  gxt = -FixedMul(tr_x,viewsin);
  gyt = FixedMul(tr_y,viewcos);
  tx = -(gyt+gxt);

  // too far off the side?
  if (D_abs(tx) > ((int64_t) tz << 2))
    return;

    // decide which patch to use for sprite relative to player
#ifdef RANGECHECK
  if ((unsigned) thing->sprite >= (unsigned)num_sprites)
    I_Error ("R_ProjectSprite: Invalid sprite number %i", thing->sprite);
#endif

  sprdef = &sprites[thing->sprite];

#ifdef RANGECHECK
  if ((thing->frame&FF_FRAMEMASK) >= sprdef->numframes)
    I_Error ("R_ProjectSprite: Invalid sprite frame %i : %i", thing->sprite,
             thing->frame);
#endif

  if (!sprdef->spriteframes)
    I_Error ("R_ProjectSprite: Missing spriteframes %i : %i", thing->sprite,
             thing->frame);

  sprframe = &sprdef->spriteframes[thing->frame & FF_FRAMEMASK];

  if (sprframe->rotate)
    {
      // choose a different rotation based on player view
      angle_t rot;
      angle_t ang = R_PointToAngle2(viewx, viewy, fx, fy);
      angle_t frame_ang = dsda_FlipLevels() ? thing->angle - ang : ang - thing->angle;
      if (sprframe->lump[0] == sprframe->lump[1])
      {
        rot = (frame_ang + (angle_t)(ANG45/2)*9) >> 28;
      }
      else
      {
        rot = (frame_ang + (angle_t)(ANG45 / 2) * 9 -
          (angle_t)(ANG180 / 16)) >> 28;
      }
      lump = sprframe->lump[rot];
      flip = (dboolean)sprframe->flip[rot];
    }
  else
    {
      // use single rotation for all views
      lump = sprframe->lump[0];
      flip = (dboolean)sprframe->flip[0];
    }

    // [crispy] randomly flip corpse, blood and death animation sprites
    if (dsda_AllowMirroredCorpses() &&
      (thing->flags_extra & MFX_MIRROREDCORPSE) &&
      !(thing->flags & (MF_SHOOTABLE | MF_SPECIAL)) &&
      (thing->intflags & MIF_FLIP))
    {
      flip = !flip;
    }

    if (dsda_FlipLevels())
      flip = !flip;

  {
    const rpatch_t* patch = R_PatchByNum(lump+firstspritelump);
    thing->patch_width = patch->width;

    /* calculate edges of the shape
     * cph 2003/08/1 - fraggle points out that this offset must be flipped
     * if the sprite is flipped; e.g. FreeDoom imp is messed up by this. */
    if (flip) {
      tx -= (patch->width - patch->leftoffset) << FRACBITS;
    } else {
      tx -= patch->leftoffset << FRACBITS;
    }
    x1 = (centerxfrac + FixedMul(tx,xscale)) >> FRACBITS;

    tx += patch->width<<FRACBITS;
    x2 = ((centerxfrac + FixedMul (tx,xscale) - FRACUNIT/2) >> FRACBITS);

    gzt = fz + (patch->topoffset << FRACBITS);
    gzb = gzt - (patch->height << FRACBITS);
    width = patch->width;
  }

  // off the side?
  if (x1 > viewwidth || x2 < 0)
    return;

  // [RH] Reject sprites that are off the top or bottom of the screen
  tz2 = FixedMul(tr_x, viewtancos) + FixedMul(tr_y, viewtansin);
  if (FixedMul(globaluclip, tz2) > viewz - gzb ||
    FixedMul(globaldclip, tz2) < viewz - gzt)
  {
    return;
  }

    // killough 3/27/98: exclude things totally separated
    // from the viewer, by either water or fake ceilings
    // killough 4/11/98: improve sprite clipping for underwater/fake ceilings

  heightsec = thing->subsector->sector->heightsec;

  if (heightsec != -1)   // only clip things which are in special sectors
    {
      int phs = viewplayer->mo->subsector->sector->heightsec;
      if (phs != -1 && viewz < sectors[phs].floorheight ?
          fz >= sectors[heightsec].floorheight :
          gzt < sectors[heightsec].floorheight)
        return;
      if (phs != -1 && viewz > sectors[phs].ceilingheight ?
          gzt < sectors[heightsec].ceilingheight &&
          viewz >= sectors[heightsec].ceilingheight :
          fz >= sectors[heightsec].ceilingheight)
        return;
    }

  // e6y
  // Don't draw the viewed player in first person
  first_person = !P_WalkCameraDetached() && !R_ChasecamOn();

  if (thing == players[displayplayer].mo && first_person)
    return;

  // store information in a vissprite
  vis = R_NewVisSprite ();

  vis->gx = fx;
  vis->gy = fy;
  vis->gz = fz;

  //vis->isplayersprite = false; // e6y

  // killough 3/27/98: save sector for special clipping later
  vis->heightsec = heightsec;

  vis->mobjflags = thing->flags;
  vis->mobjflags_extra = thing->flags_extra;
// proff 11/06/98: Changed for high-res
  vis->scale = FixedDiv(projectiony, tz);
  vis->gzt = gzt;                          // killough 3/27/98

  if (heretic)
  {
    if (thing->flags2 & MF2_FEETARECLIPPED
        && vis->gz <= thing->subsector->sector->floorheight)
    {
      vis->floorclip = 10 << FRACBITS;
    }
    else
      vis->floorclip = 0;
  }
  else if (hexen)
  {
    if (thing->flags & MF_TRANSLATION)
    {
      if (thing->player)
      {
        vis->pclass = thing->player->pclass;
      }
      else
      {
        vis->pclass = thing->special1.i;
      }
      if (vis->pclass > 3)
      {
        vis->pclass = 1;
      }
    }
    // foot clipping
    vis->floorclip = thing->floorclip;
  }
  else
  {
    vis->floorclip = 0;
  }

  vis->texturemid = vis->gzt - viewz - vis->floorclip;
  vis->x1 = x1 < 0 ? 0 : x1;
  vis->x2 = x2 >= viewwidth ? viewwidth-1 : x2;
  iscale = FixedDiv (FRACUNIT, xscale);
  vis->color = thing->color;

  if (flip)
    {
      vis->startfrac = (width<<FRACBITS)-1;
      vis->xiscale = -iscale;
    }
  else
    {
      vis->startfrac = 0;
      vis->xiscale = iscale;
    }

  if (vis->x1 > x1)
    vis->startfrac += vis->xiscale*(vis->x1-x1);
  vis->patch = lump;

  sec = thing->subsector->sector;

  // ID24 per-sector colormaps
  tint = sec->floorlightsec == -1 ? sec->tint
                                  : sectors[sec->floorlightsec].tint;

  R_SetSpritelights(lightlevel, tint);

  // get light level
  if (thing->flags & g_mf_shadow_fuzz)
      vis->colormap = NULL;             // shadow draw
  else if (fixedcolormap && !nyan_liteamp)
    vis->colormap = fixedcolormap;      // fixed map
  else if (LevelUseFullBright && thing->frame & FF_FULLBRIGHT && tint)
    vis->colormap = colormaps[tint];    // ID24 Colormaps
  else if (LevelUseFullBright && thing->frame & FF_FULLBRIGHT)
    vis->colormap = fullcolormap;     // full bright  // killough 3/20/98
  else
    {      // diminished light
      int index = (int)(((int64_t)xscale * 160 / wide_centerx) >> (LIGHTSCALESHIFT));
      if (index >= MAXLIGHTSCALE)
        index = MAXLIGHTSCALE - 1;
      vis->colormap = spritelights[index];
    }

  R_UpdateVisSpriteTranMap(vis, thing);
}

static int R_SpriteLightLevel(sector_t *sec)
{
  sector_t tempsec;
  int floorlightlevel;
  int ceilinglightlevel;

  if (compatibility_level <= boom_202_compatibility)
    return sec->lightlevel;

  R_FakeFlat(sec, &tempsec, &floorlightlevel, &ceilinglightlevel, NULL, NULL, false);
  return (floorlightlevel + ceilinglightlevel) / 2;
}

// [AR] Nearby Sprites Array Stuff
static mobj_t **nearby_sprites = NULL;
static int num_nearby_sprites = 0;
static int nearby_sprites_alloc = 0;

static void R_ClearNearbySprites(void)
{
  num_nearby_sprites = 0;
}

static void R_AddNearbySprite(mobj_t *thing)
{
  if (num_nearby_sprites >= nearby_sprites_alloc)
  {
    size_t num_nearby_sprite_alloc_prev = nearby_sprites_alloc;

    nearby_sprites_alloc = nearby_sprites_alloc ? nearby_sprites_alloc * 2 : 128;
    nearby_sprites = Z_Realloc(nearby_sprites, nearby_sprites_alloc * sizeof(*nearby_sprites));

    memset(nearby_sprites + num_nearby_sprite_alloc_prev, 0,
      (nearby_sprites_alloc - num_nearby_sprite_alloc_prev) * sizeof(*nearby_sprites));
  }

  nearby_sprites[num_nearby_sprites++] = thing;
}

//
// R_AddSprites
// During BSP traversal, this adds sprites by sector.
//
// killough 9/18/98: add lightlevel as parameter, fixing underwater lighting
void R_AddSprites(subsector_t* subsec, int lightlevel)
{
  sector_t* sec=subsec->sector;
  mobj_t *thing;

  if (compatibility_level <= boom_202_compatibility)
    lightlevel = sec->lightlevel;

  // Handle all things in sector.

  if (dsda_ShowAliveMonsters() && V_IsOpenGLMode())
  {
    if (dsda_ShowAliveMonsters() == 1)
    {
      for (thing = sec->thinglist; thing; thing = thing->snext)
      {
        if (!ALIVE(thing))
          R_ProjectSprite(thing, lightlevel);
      }
    }
  }
  else
  {
    for (thing = sec->thinglist; thing; thing = thing->snext)
    {
      R_ProjectSprite(thing, lightlevel);
    }
  }

  if (dsda_DrawNearbySprites() && !dsda_VanillaSpriteLimit())
  {
    if (V_IsOpenGLMode())
      return;

    for (msecnode_t *n = sec->touching_thinglist; n; n = n->m_snext)
    {
      thing = n->m_thing;

      // [FG] sprites in sector have already been projected
      if (thing->subsector->sector->validcount != validcount)
      {
        R_AddNearbySprite(thing);
      }
    }
  }
}

void R_NearbySprites(void)
{
  if (V_IsOpenGLMode())
    return;

  for (int i = 0; i < num_nearby_sprites; i++)
  {
    mobj_t *thing = nearby_sprites[i];
    sector_t *sec = thing->subsector->sector;

    // [FG] sprites in sector have already been projected
    if (sec->validcount != validcount)
    {
      R_ProjectSprite(thing, sec->lightlevel);
    }
  }

  R_ClearNearbySprites();
}

//
// R_AddAllAliveMonstersSprites
// Add all alive monsters.
//
void R_AddAllAliveMonstersSprites(void)
{
  int i;
  sector_t* sec;
  mobj_t *thing;

  for (i = 0; i < numsectors; i++)
  {
    sec = &sectors[i];
    for (thing = sec->thinglist; thing; thing = thing->snext)
    {
      if (ALIVE(thing))
      {
        thing->flags |= MF_NO_DEPTH_TEST;
        R_ProjectSprite(thing, 255);
        thing->flags &= ~MF_NO_DEPTH_TEST;
      }
    }
  }
}

// [crispy] apply bobbing (or centering) to the player's weapon sprite
static void R_ApplyWeaponBob (fixed_t *sx, dboolean bobx, fixed_t *sy, dboolean boby)
{
	const angle_t angle = (128 * leveltime) & FINEMASK;
	fixed_t bob = viewplayer->bob * dsda_WeaponBob() / 4;

	if (sx)
	{
		*sx = FRACUNIT;

		if (bobx)
		{
			 *sx += FixedMul(bob, finecosine[angle]);
		}
	}

	if (sy)
	{
		*sy = 32 * FRACUNIT; // [crispy] WEAPONTOP

		if (boby)
		{
			*sy += FixedMul(bob, finesine[angle & (FINEANGLES / 2 - 1)]);
		}
	}
}

// [AR] Moved weapon bobbing logic out of main drawing function
static void R_SetupWeaponBob(pspdef_t *psp, fixed_t *psp_sx, fixed_t *psp_sy)
{
    int weapon_attack_alignment = dsda_IntConfig(dsda_config_weapon_attack_alignment);

    // [crispy] don't align swiping weapons
    const dboolean swiping_weapon = hexen && (viewplayer->pclass == PCLASS_FIGHTER ||
                                             (viewplayer->pclass == PCLASS_CLERIC &&
                                             viewplayer->readyweapon == wp_first));

    // [crispy] don't center vertically during lowering and raising states
    const dboolean raise_or_lower = (viewplayer->switching != weapswitch_none);

    // [AR] Instead of checking weaponready directly, check if player is idle instead.
    const dboolean weapon_ready_state = !raise_or_lower && !viewplayer->attackdown;

    // Player must be alive - fixes lingering flash states
    const dboolean is_alive       = (viewplayer->playerstate == PST_LIVE);

    // Continuous bobbing
    const dboolean forced_bobbing = (weapon_attack_alignment == CENTERWEAPON_BOB);

    // Misc Offsets
    const dboolean x_offset       = (psp->state->misc1);
    const dboolean y_offset       = (hexen ? psp->state->misc2 :
                                     x_offset && psp->state->misc2);

    // If no weapon bobbing (and not hexen swiping weapon)
    if (!dsda_WeaponBob() && !(swiping_weapon && viewplayer->attackdown))
    {
      static fixed_t last_sy = 32 * FRACUNIT;

      *psp_sx = FRACUNIT;

      if (!raise_or_lower)
      {
        last_sy = psp->sy;
        *psp_sy = 32 * FRACUNIT;
      }
      else if (viewplayer->switching == weapswitch_lowering)
      {
        // We want to move smoothly from where we were
        *psp_sy -= (last_sy - 32 * FRACUNIT);
      }
    }
    else if (weapon_attack_alignment && viewplayer->attackdown)
    {
      // [crispy] center the weapon sprite horizontally and vertically
      if (!x_offset)
        R_ApplyWeaponBob(psp_sx, forced_bobbing, NULL, false);

      // y_offset "centering" or "push up"
      if (weapon_attack_alignment >= CENTERWEAPON_HORVER &&
          !raise_or_lower && !swiping_weapon && is_alive)
      {
        if (forced_bobbing)
          R_ApplyWeaponBob(NULL, false, psp_sy, true);

        // bob for centered horiz/vertical, unless y-offset
        else if (!y_offset)
          R_ApplyWeaponBob(NULL, false, psp_sy, false);
      }
    }
    else if (weapon_ready_state && movement_smooth)
    {
      // Interpolate bobbing for animated weapons (Chainsaw)
      R_ApplyWeaponBob(psp_sx, true, psp_sy, true);
    }
    else if (weapon_ready_state && dsda_WeaponBob() < 4)
    {
      // Always apply Weaponbob when using bobbing increments
      R_ApplyWeaponBob(psp_sx, true, psp_sy, true);
    }
}

//
// R_DrawPSprite
//

// heretic + hexen
static int Full_Raven_PSpriteSY[NUMCLASSES][NUMWEAPONS] = {
  {
    0,                          // staff
    5 * FRACUNIT,               // goldwand
    15 * FRACUNIT,              // crossbow
    15 * FRACUNIT,              // blaster
    15 * FRACUNIT,              // skullrod
    15 * FRACUNIT,              // phoenix rod
    15 * FRACUNIT,              // mace
    15 * FRACUNIT,              // gauntlets
    15 * FRACUNIT               // beak
  },
  {0, -12 * FRACUNIT, -10 * FRACUNIT, 10 * FRACUNIT}, // Fighter
  {-8 * FRACUNIT, 10 * FRACUNIT, 10 * FRACUNIT, 0}, // Cleric
  {9 * FRACUNIT, 20 * FRACUNIT, 20 * FRACUNIT, 20 * FRACUNIT}, // Mage
  {10 * FRACUNIT, 10 * FRACUNIT, 10 * FRACUNIT, 10 * FRACUNIT} // Pig
};

static fixed_t R_WeaponZoomOffset(void)
{
  float offset = render_fov_current - render_fov;

  return offset < 0.0f ? (fixed_t)(offset * FRACUNIT / 2.0f) : 0;
}

static float R_UpperWeaponOffset(pspdef_t *psp)
{
  dboolean state_offset;
  float pitch_upper_offset;

  state_offset = hexen ? psp->state->misc2 :
                         psp->state->misc1;

  pitch_upper_offset = R_StatusBarVisible() &&
                       !state_offset ? 12.0f : 0.0f;

  // Account for heretic / hexen weapon alignments
  if (raven && pitch_upper_offset > 0.0f)
  {
    pitch_upper_offset -= (float)Full_Raven_PSpriteSY[viewplayer->pclass][players[consoleplayer].readyweapon] / FRACUNIT;

    if (pitch_upper_offset < 0.0f)
      pitch_upper_offset = 0.0f;
  }

  return pitch_upper_offset;
}

static fixed_t R_WeaponPitchOffset(pspdef_t *psp)
{
  const float max_offset = 12.0f;
  float offset;
  float upper_offset;

  if (!dsda_IntConfig(nyan_config_weapon_freelook_tilt))
    return 0;

  offset = (R_StatusBarVisible() ? 0.0f : -4.0f) +
    (float)(int)viewpitch / (float)ANG1 / 30.0f * max_offset;
  upper_offset = R_UpperWeaponOffset(psp);

  if (offset < -max_offset) offset = -max_offset;
  if (offset > upper_offset) offset = upper_offset;

  return (fixed_t)(offset * FRACUNIT);
}

static void R_DrawPSprite (pspdef_t *psp, int tint)
{
  int           x1, x2;
  int           gx1;
  spritedef_t   *sprdef;
  spriteframe_t *sprframe;
  int           lump;
  dboolean       flip;
  vissprite_t   *vis;
  vissprite_t   avis;
  int           width;
  fixed_t       topoffset;
  fixed_t       psp_sx = psp->sx;
  fixed_t       psp_sy = psp->sy;

  // decide which patch to use

#ifdef RANGECHECK
  if ( (unsigned)psp->state->sprite >= (unsigned)num_sprites)
    I_Error ("R_ProjectSprite: Invalid sprite number %i", psp->state->sprite);
#endif

  sprdef = &sprites[psp->state->sprite];

#ifdef RANGECHECK
  if ( (psp->state->frame & FF_FRAMEMASK)  >= sprdef->numframes)
    I_Error ("R_ProjectSprite: Invalid sprite frame %i : %li",
             psp->state->sprite, psp->state->frame);
#endif

  sprframe = &sprdef->spriteframes[psp->state->frame & FF_FRAMEMASK];

  lump = sprframe->lump[0];
  flip = (dboolean) sprframe->flip[0];

  // [AR] Set up weapon bobbing
  R_SetupWeaponBob(psp, &psp_sx, &psp_sy);

  {
    const rpatch_t* patch = R_PatchByNum(lump+firstspritelump);
    // calculate edges of the shape
    fixed_t       tx;
    tx = psp_sx-160*FRACUNIT;

    tx -= patch->leftoffset<<FRACBITS;
    x1 = (centerxfrac + FixedMul (tx,pspritexscale))>>FRACBITS;

    // [AR] opengl weapon alignment
    gx1 = x1;

    tx += patch->width<<FRACBITS;
    x2 = ((centerxfrac + FixedMul (tx, pspritexscale) ) >>FRACBITS) - 1;

    width = patch->width;
    topoffset = patch->topoffset<<FRACBITS;
  }

  // store information in a vissprite
  vis = &avis;
  vis->mobjflags = MF_PLAYERSPRITE;
  vis->mobjflags_extra = 0;
  vis->pclass = 0;
  vis->floorclip = 0;
   // killough 12/98: fix psprite positioning problem
  vis->texturemid = (BASEYCENTER<<FRACBITS) /* +  FRACUNIT/2 */ -
                    (psp_sy-topoffset);

  if (R_FullView() && raven)
  {
    vis->texturemid -= Full_Raven_PSpriteSY[viewplayer->pclass][players[consoleplayer].readyweapon];
  }

  // [AR] Lower weapon based on zoom
  vis->texturemid += R_WeaponZoomOffset();

  // [AR] Move weapon based on view pitch
  vis->texturemid += R_WeaponPitchOffset(psp);

  // Move the weapon down for 1280x1024.
  vis->texturemid -= psprite_offset;

  vis->x1 = x1;
  vis->x2 = x2;

  // [AR] opengl weapon alignment
  vis->gx1 = gx1;

// proff 11/06/98: Added for high-res
  vis->scale = pspriteyscale;
  vis->color = 0;

  if (flip)
    {
      vis->xiscale = -pspriteiscale;
      vis->startfrac = (width<<FRACBITS)-1;
    }
  else
    {
      vis->xiscale = pspriteiscale;
      vis->startfrac = 0;
    }

  vis->patch = lump;

  if (viewplayer->powers[pw_invisibility] > 4*32
      || viewplayer->powers[pw_invisibility] & 8)
  {
    if (heretic)
    {
      vis->mobjflags |= MF_SHADOW;
      vis->colormap = spritelights[MAXLIGHTSCALE-1];
    }
    else
    {
      vis->colormap = NULL;                    // shadow draw
    }
  }
  else if (viewplayer->powers[pw_invulnerability] && viewplayer->pclass == PCLASS_CLERIC)
  {
    vis->colormap = spritelights[MAXLIGHTSCALE - 1];
    if (viewplayer->powers[pw_invulnerability] > 4 * 32)
    {
      if (viewplayer->mo->flags2 & MF2_DONTDRAW)
      {                   // don't draw the psprite
        vis->mobjflags |= MF_SHADOW;
      }
      else if (viewplayer->mo->flags & MF_SHADOW)
      {
        vis->mobjflags |= MF_ALTSHADOW;
      }
    }
    else if (viewplayer->powers[pw_invulnerability] & 8)
    {
      vis->mobjflags |= MF_SHADOW;
    }
  }
  else if (fixedcolormap)
    vis->colormap = fixedcolormap;           // fixed color
  else if (psp->state->frame & FF_FULLBRIGHT && tint)
    vis->colormap = colormaps[tint];        // ID24 Colormaps
  else if (psp->state->frame & FF_FULLBRIGHT)
    vis->colormap = fullcolormap;            // full bright // killough 3/20/98
  else
    // e6y: original code is restored
    vis->colormap = spritelights[MAXLIGHTSCALE-1];  // local light

  R_UpdateVisSpriteTranMap(vis, NULL);

  //e6y: interpolation for weapon bobbing
  if (movement_smooth)
  {
    typedef struct interpolate_s
    {
      int x1;
      int x1_prev;
      int gx1;
      int gx1_prev;
      int texturemid;
      int texturemid_prev;
      int lump;
    } psp_interpolate_t;

    static psp_interpolate_t psp_inter;

    if (realframe)
    {
      psp_inter.x1 = psp_inter.x1_prev;
      psp_inter.gx1 = psp_inter.gx1_prev;
      psp_inter.texturemid = psp_inter.texturemid_prev;
    }

    psp_inter.x1_prev = vis->x1;
    psp_inter.gx1_prev = vis->gx1;
    psp_inter.texturemid_prev = vis->texturemid;

    // Do not interpolate on the first tic of the level
    if (leveltime > 1)
    {
      // Interpolate weapon only when not changing screensize
      if (lump == psp_inter.lump && weapon_smooth)
      {
        int deltax = vis->x2 - vis->x1;
        vis->x1 = psp_inter.x1 + FixedMul (tic_vars.frac, (vis->x1 - psp_inter.x1));
        vis->x2 = vis->x1 + deltax;
        vis->gx1 = psp_inter.gx1 + FixedMul(tic_vars.frac, (vis->gx1 - psp_inter.gx1));
        vis->texturemid = psp_inter.texturemid + FixedMul (tic_vars.frac, (vis->texturemid - psp_inter.texturemid));
      }
      else
      {
        psp_inter.x1 = vis->x1;
        psp_inter.gx1 = vis->gx1;
        psp_inter.texturemid = vis->texturemid;
        psp_inter.lump=lump;
      }
    }
  }

  if (dsda_HideWeapon())
    return;

  if (dsda_CameraMode())
    return;

  // [AR] Clip bounds after interpolation

  // off the side
  // [AR] this is fine for software, but opengl needs unclipped x1 (gx1) for drawing quad
  if (vis->x2 < 0 || vis->x1 >= viewwidth)
    return;

  if (vis->x1 < 0)
  {
    vis->startfrac -= vis->xiscale * vis->x1;
    vis->x1 = 0;
  }

  if (vis->x2 >= viewwidth)
    vis->x2 = viewwidth - 1;

  // proff 11/99: don't use software stuff in OpenGL
  if (V_IsSoftwareMode())
  {
    R_DrawVisSprite(vis);
  }
  else
  {
    int lightlevel;

    if ((vis->colormap==fixedcolormap) || (vis->colormap==fullcolormap))
      lightlevel=255;
    else
    {
      lightlevel = R_SpriteLightLevel(viewplayer->mo->subsector->sector) + (extralight << LIGHTSEGSHIFT);

      if (lightlevel < 0)
        lightlevel = 0;
      else if (lightlevel >= 255)
        lightlevel = 255;
    }
    gld_DrawWeapon(lump,vis,flip,lightlevel,tint);
  }
}

//
// R_DrawPlayerSprites
//

void R_DrawPlayerSprites(void)
{
  int i;
  int tint;
  pspdef_t *psp;
  sector_t *sector;

  if (walkcamera.type != walkcamera_off || R_ChasecamOn())
    return;

  sector = viewplayer->mo->subsector->sector;

  // ID24 Colormaps
  tint = sector->floorlightsec == -1 ? sector->tint
                                     : sectors[sector->floorlightsec].tint;

  // get light level
  R_SetSpritelights(R_SpriteLightLevel(sector), tint);

  // clip to screen bounds
  mfloorclip = screenheightarray;
  mceilingclip = negonearray;

  // add all active psprites
  for (i=0, psp=viewplayer->psprites; i<NUMPSPRITES; i++,psp++)
    if (psp->state)
      R_DrawPSprite (psp, tint);
}

//
// R_SortVisSprites
//
// Rewritten by Lee Killough to avoid using unnecessary
// linked lists, and to use faster sorting algorithm.
//

#ifdef DJGPP

// killough 9/22/98: inlined memcpy of pointer arrays
// CPhipps - added memory as modified
#define bcopyp(d, s, n) asm(" cld; rep; movsl;" :: "D"(d), "S"(s), "c"(n) : "%cc", "%esi", "%edi", "%ecx", "memory")

#else

#define bcopyp(d, s, n) memcpy(d, s, (n) * sizeof(void *))

#endif

// killough 9/2/98: merge sort

static void msort(vissprite_t **s, vissprite_t **t, int n)
{
  if (n >= 16)
    {
      int n1 = n/2, n2 = n - n1;
      vissprite_t **s1 = s, **s2 = s + n1, **d = t;

      msort(s1, t, n1);
      msort(s2, t, n2);

      while ((*s1)->scale > (*s2)->scale ?
             (*d++ = *s1++, --n1) : (*d++ = *s2++, --n2));

      if (n2)
        bcopyp(d, s2, n2);
      else
        bcopyp(d, s1, n1);

      bcopyp(s, t, n);
    }
  else
    {
      int i;
      for (i = 1; i < n; i++)
        {
          vissprite_t *temp = s[i];
          if (s[i-1]->scale < temp->scale)
            {
              int j = i;
              while ((s[j] = s[j-1])->scale < temp->scale && --j);
              s[j] = temp;
            }
        }
    }
}

void R_SortVisSprites (void)
{
  if (num_vissprite)
    {
      int i = num_vissprite;

      // If we need to allocate more pointers for the vissprites,
      // allocate as many as were allocated for sprites -- killough
      // killough 9/22/98: allocate twice as many

      if (num_vissprite_ptrs < num_vissprite*2)
        {
          Z_Free(vissprite_ptrs);  // better than realloc -- no preserving needed
          vissprite_ptrs = Z_Malloc((num_vissprite_ptrs = num_vissprite_alloc*2)
                                  * sizeof *vissprite_ptrs);
        }

      while (--i>=0)
        vissprite_ptrs[num_vissprite-i-1] = vissprites+i;

      // killough 9/22/98: replace qsort with merge sort, since the keys
      // are roughly in order to begin with, due to BSP rendering.

      msort(vissprite_ptrs, vissprite_ptrs + num_vissprite, num_vissprite);
    }
}

//
// R_DrawSprite
//

// [R&R] Skip masked-seg setup when no columns remain to draw
// Avoids unnecessary texture, lighting, and scale setup
// This improved midtex performance on "Eye Juice" map10
static void R_RenderMaskedSegRangeIfNeeded(drawseg_t *ds, int x1, int x2)
{
  int x;

  for (x = x1; x <= x2; x++)
    if (ds->maskedtexturecol[x] != INT_MAX)
      break;

  if (x <= x2)
    R_RenderMaskedSegRange(ds, x1, x2);
}

static void R_DrawSprite (vissprite_t* spr, int clip_level)
{
  drawseg_t *ds;
  int     x;
  int     r1;
  int     r2;
  fixed_t scale;
  fixed_t lowscale;

  for (x = spr->x1 ; x<=spr->x2 ; x++)
    clipbot[x] = -2;
  for (x = spr->x1 ; x<=spr->x2 ; x++)
    cliptop[x] = -2;

  // Scan drawsegs from end to start for obscuring segs.
  // The first drawseg that has a greater scale is the clip seg.

  // Modified by Lee Killough:
  // (pointer check was originally nonportable
  // and buggy, by going past LEFT end of array):

  // e6y: optimization
  if (drawsegs_xrange_size)
  {
    const drawseg_xrange_item_t *curr = drawsegs_xrange;
    const drawseg_xrange_item_t *last = curr + drawsegs_xrange_count;
    while (curr < last)
    {
      // determine if the drawseg obscures the sprite
      if (curr->x1 > spr->x2 || curr->x2 < spr->x1)
      {
        curr++;
        continue;      // does not cover sprite
      }

      ds = curr->user;

      if (ds->scale1 > ds->scale2)
      {
        lowscale = ds->scale2;
        scale = ds->scale1;
      }
      else
      {
        lowscale = ds->scale1;
        scale = ds->scale2;
      }

      if (scale < spr->scale || (lowscale < spr->scale &&
        !R_PointOnSegSide (spr->gx, spr->gy, ds->curline)))
      {
        if (ds->maskedtexturecol)       // masked mid texture?
        {
          r1 = ds->x1 < spr->x1 ? spr->x1 : ds->x1;
          r2 = ds->x2 > spr->x2 ? spr->x2 : ds->x2;
          R_RenderMaskedSegRangeIfNeeded(ds, r1, r2);
        }
        curr++;
        continue;               // seg is behind sprite
      }

      r1 = ds->x1 < spr->x1 ? spr->x1 : ds->x1;
      r2 = ds->x2 > spr->x2 ? spr->x2 : ds->x2;

      // clip this piece of the sprite
      // killough 3/27/98: optimized and made much shorter

      if (ds->silhouette&SIL_BOTTOM && spr->gz < ds->bsilheight) //bottom sil
        for (x=r1 ; x<=r2 ; x++)
          if (clipbot[x] == -2)
            clipbot[x] = ds->sprbottomclip[x];

      if (ds->silhouette&SIL_TOP && spr->gzt > ds->tsilheight)   // top sil
        for (x=r1 ; x<=r2 ; x++)
          if (cliptop[x] == -2)
            cliptop[x] = ds->sprtopclip[x];

      curr++;
    }
  }

  // killough 3/27/98:
  // Clip the sprite against deep water and/or fake ceilings.
  // killough 4/9/98: optimize by adding mh
  // killough 4/11/98: improve sprite clipping for underwater/fake ceilings
  // killough 11/98: fix disappearing sprites

  if (spr->heightsec != -1)  // only things in specially marked sectors
    {
      fixed_t h,mh;
      int phs = viewplayer->mo->subsector->sector->heightsec;
      if ((mh = sectors[spr->heightsec].floorheight) > spr->gz &&
          (h = centeryfrac - FixedMul(mh-=viewz, spr->scale)) >= 0 &&
          (h >>= FRACBITS) < viewheight) {
        if (mh <= 0 || (phs != -1 && viewz > sectors[phs].floorheight))
          {                          // clip bottom
            for (x=spr->x1 ; x<=spr->x2 ; x++)
              if (clipbot[x] == -2 || h < clipbot[x])
                clipbot[x] = h;
          }
        else                        // clip top
    if (phs != -1 && viewz <= sectors[phs].floorheight) // killough 11/98
      for (x=spr->x1 ; x<=spr->x2 ; x++)
        if (cliptop[x] == -2 || h > cliptop[x])
    cliptop[x] = h;
      }

      if ((mh = sectors[spr->heightsec].ceilingheight) < spr->gzt &&
          (h = centeryfrac - FixedMul(mh-viewz, spr->scale)) >= 0 &&
          (h >>= FRACBITS) < viewheight) {
        if (phs != -1 && viewz >= sectors[phs].ceilingheight)
          {                         // clip bottom
            for (x=spr->x1 ; x<=spr->x2 ; x++)
              if (clipbot[x] == -2 || h < clipbot[x])
                clipbot[x] = h;
          }
        else                       // clip top
          for (x=spr->x1 ; x<=spr->x2 ; x++)
            if (cliptop[x] == -2 || h > cliptop[x])
              cliptop[x] = h;
      }
    }
  // killough 3/27/98: end special clipping for deep water / fake ceilings

  // all clipping has been performed, so draw the sprite
  // check for unclipped columns

  for (x = spr->x1 ; x<=spr->x2 ; x++)
    if (clipbot[x] == -2)
      clipbot[x] = viewheight;

  for (x = spr->x1 ; x<=spr->x2 ; x++)
    if (cliptop[x] == -2)
      cliptop[x] = -1;

  mfloorclip = clipbot;
  mceilingclip = cliptop;
  R_DrawVisSprite (spr);
}

//
// R_DrawMasked
//

static int R_DrawSegRangeRegion(int x, int regions)
{
  int region = x * regions / viewwidth;

  if (region < 0)
    return 0;
  if (region >= regions)
    return regions - 1;

  return region;
}

void R_DrawMasked(void)
{
  int i;
  drawseg_t *ds;

  R_SortVisSprites();

  // e6y
  // Reducing of cache misses in the following R_DrawSprite()
  // Makes sense for scenes with huge amount of drawsegs.
  // ~12% of speed improvement on epic.wad map05
  for(i = 0; i < DS_RANGES_COUNT; i++)
    drawsegs_xranges[i].count = 0;

  if (num_vissprite > 0)
  {
    if (drawsegs_xrange_size < maxdrawsegs)
    {
      drawsegs_xrange_size = 2 * maxdrawsegs;
      for(i = 0; i < DS_RANGES_COUNT; i++)
      {
        drawsegs_xranges[i].items = Z_Realloc(
          drawsegs_xranges[i].items,
          drawsegs_xrange_size * sizeof(drawsegs_xranges[i].items[0]));
      }
    }
    for (ds = ds_p; ds-- > drawsegs;)
    {
      if (ds->silhouette || ds->maskedtexturecol)
      {
        // [AR] Replace the old two-half xrange split with up to 32 screen regions.
        // This improved sprite performance on D2ICO.wad MAP23.

        drawseg_xrange_item_t item;
        int level;

        item.x1 = ds->x1;
        item.x2 = ds->x2;
        item.user = ds;

        for (level = 0; level < DS_RANGE_LEVELS; level++)
        {
          const int regions = 1 << level;
          const int offset = regions - 1;
          const int first = R_DrawSegRangeRegion(ds->x1, regions);
          const int last = R_DrawSegRangeRegion(ds->x2, regions);
          int region;

          for (region = first; region <= last; region++)
          {
            drawsegs_xranges[offset + region].items[
              drawsegs_xranges[offset + region].count++] = item;
          }
        }
      }
    }
  }

  // draw all vissprites back to front

  dsda_RecordVisSprites(num_vissprite_total);

  for (i = num_vissprite ;--i>=0; )
  {
    vissprite_t* spr = vissprite_ptrs[i];
    int level;
    int range = 0;

    // Use the smallest screen region containing the sprite
    for (level = DS_RANGE_LEVELS - 1; level > 0; level--)
    {
      const int regions = 1 << level;
      const int first = R_DrawSegRangeRegion(spr->x1, regions);
      const int last = R_DrawSegRangeRegion(spr->x2, regions);

      if (first == last)
      {
        range = regions - 1 + first;
        break;
      }
    }

    drawsegs_xrange = drawsegs_xranges[range].items;
    drawsegs_xrange_count = drawsegs_xranges[range].count;

    R_DrawSprite(spr, level);
  }

  // render any remaining masked mid textures

  // Modified by Lee Killough:
  // (pointer check was originally nonportable
  // and buggy, by going past LEFT end of array):

  //    for (ds=ds_p-1 ; ds >= drawsegs ; ds--)    old buggy code

  for (ds=ds_p ; ds-- > drawsegs ; )  // new -- killough
    if (ds->maskedtexturecol)
      R_RenderMaskedSegRange(ds, ds->x1, ds->x2);

  // draw the psprites on top of everything
  // draw psprites later if flipped levels
  if (!dsda_FlipLevels())
    R_DrawPlayerSprites ();
}
