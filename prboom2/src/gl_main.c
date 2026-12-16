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
 *  Copyright 2007 by
 *  Andrey Budko, Roman Marchenko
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
 *
 *---------------------------------------------------------------------
 */

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#include "gl_opengl.h"

#include "z_zone.h"
#include <math.h>
#include <SDL3/SDL.h>
#include "doomtype.h"
#include "w_wad.h"
#include "d_event.h"
#include "v_video.h"
#include "doomstat.h"
#include "r_bsp.h"
#include "r_main.h"
#include "r_draw.h"
#include "r_sky.h"
#include "r_plane.h"
#include "r_data.h"
#include "r_segs.h"
#include "r_things.h"
#include "r_fps.h"
#include "p_maputl.h"
#include "m_bbox.h"
#include "lprintf.h"
#include "gl_intern.h"
#include "gl_struct.h"
#include "p_spec.h"
#include "i_system.h"
#include "i_video.h"
#include "i_main.h"
#include "am_map.h"
#include "sc_man.h"
#include "st_stuff.h"
#include "hu_stuff.h"
#include "e6y.h"//e6y

#include "dsda/configuration.h"
#include "dsda/map_format.h"
#include "dsda/render_stats.h"
#include "dsda/settings.h"
#include "dsda/stretch.h"
#include "dsda/tranmap.h"
#include "dsda/gl/render_scale.h"

int gl_preprocessed = false;

int gl_spriteindex;
int scene_has_overlapped_sprites;

float gldepthmin, gldepthmax;

dboolean invul_cm;
float bw_red = 0.3f;
float bw_green = 0.59f;
float bw_blue = 0.11f;

GLfloat gl_texture_filter_anisotropic;

extern int gld_paletteIndex;

//sprites
const float gl_spriteclip_threshold_f = 10.f / MAP_COEFF;

GLfloat gl_whitecolor[4]={1.0f,1.0f,1.0f,1.0f};

float xCamera,yCamera,zCamera;
TAnimItemParam *anim_flats = NULL;
TAnimItemParam *anim_textures = NULL;

void SetFrameTextureMode(void)
{
  if (SceneInTexture)
  {
    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
  }

  glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
  glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
  glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_ALPHA, GL_SRC_ALPHA);
}

const int gl_colorbuffer_bits = 32;
const int gl_depthbuffer_bits = 24;
int gl_render_multisampling;

void gld_MultisamplingInit(void)
{
  gl_render_multisampling = dsda_IntConfig(dsda_config_gl_render_multisampling);
  gl_render_multisampling -= (gl_render_multisampling % 2);

  if (gl_render_multisampling)
  {
    SDL_GL_SetAttribute( SDL_GL_BUFFER_SIZE, gl_colorbuffer_bits );
    SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, gl_depthbuffer_bits );
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLESAMPLES, gl_render_multisampling );
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLEBUFFERS, 1 );
  }
  else
  {
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLESAMPLES, 0 );
    SDL_GL_SetAttribute( SDL_GL_MULTISAMPLEBUFFERS, 0 );
  }
}

void gld_MultisamplingSet(void)
{
  if (gl_render_multisampling)
  {
    extern int map_use_multisampling;

    int use_multisampling = map_use_multisampling || !automap_solid;

    gld_EnableMultisample(use_multisampling);
  }
}

void gld_Init(int width, int height)
{
  GLfloat params[4]={0.0f,0.0f,1.0f,0.0f};

  lprintf(LO_DEBUG, "GL_VENDOR: %s\n",glGetString(GL_VENDOR));
  lprintf(LO_DEBUG, "GL_RENDERER: %s\n",glGetString(GL_RENDERER));
  lprintf(LO_DEBUG, "GL_VERSION: %s\n",glGetString(GL_VERSION));
  lprintf(LO_DEBUG, "GL_EXTENSIONS:\n");
  {
    char ext_name[256];
    const char *extensions = (const char*)glGetString(GL_EXTENSIONS);
    const char *rover = extensions;
    const char *p = rover;

    while (*rover)
    {
      size_t len = 0;
      p = rover;
      while (*p && *p != ' ')
      {
        p++;
        len++;
      }
      if (*p)
      {
        len = MIN(len, sizeof(ext_name)-1);
        memset(ext_name, 0, sizeof(ext_name));
        strncpy(ext_name, rover, len);
        lprintf(LO_DEBUG,"\t%s\n", ext_name);
      }
      rover = p;
      while (*rover && *rover == ' ')
        rover++;
    }
  }

  gld_InitOpenGL();

  dsda_GLSetRenderViewport();
  dsda_GLSetRenderViewportScissor();

  glClearColor(0.0f, 0.5f, 0.5f, 1.0f);
  glClearDepth(1.0f);

  glEnable(GL_BLEND);
  glEnable(GL_DEPTH_CLAMP_NV);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glHint(GL_PERSPECTIVE_CORRECTION_HINT, GL_NICEST); // proff_dis
  glShadeModel(GL_FLAT);
  gld_EnableTexture2D(GL_TEXTURE0_ARB, true);
  glDepthFunc(GL_LEQUAL);
  glEnable(GL_ALPHA_TEST);
  glAlphaFunc(GL_GREATER, 0.0f);
  glDisable(GL_CULL_FACE);
  glTexEnvf(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);

  glTexGenfv(GL_Q,GL_EYE_PLANE,params);
  glTexGenf(GL_S,GL_TEXTURE_GEN_MODE,GL_EYE_LINEAR);
  glTexGenf(GL_T,GL_TEXTURE_GEN_MODE,GL_EYE_LINEAR);
  glTexGenf(GL_Q,GL_TEXTURE_GEN_MODE,GL_EYE_LINEAR);

  //e6y
  glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
  gld_Finish();
  glClear(GL_COLOR_BUFFER_BIT);
  glClearColor(0.0f, 0.5f, 0.5f, 1.0f);

  gld_InitLightTable();
  gld_InitSky();
  glsl_Init();
  gld_FlushTextures(); // TODO: should this be here?
  M_ChangeSkyMode();
  gld_InitShadows();

  gld_InitMapPics();

  // Create FBO object and associated render targets
  gld_InitFBO();
  I_AtExit(gld_FreeScreenSizeFBO, true, "gld_FreeScreenSizeFBO", exit_priority_normal);

  gld_ResetLastTexture();

  I_AtExit(gld_CleanMemory, true, "gld_CleanMemory", exit_priority_normal); //e6y
}

void gld_InitCommandLine(void)
{
}

//
// Textured automap
//

static int C_DECL dicmp_visible_subsectors_by_pic(const void *a, const void *b)
{
  return (*((const subsector_t *const *)b))->sector->floorpic -
         (*((const subsector_t *const *)a))->sector->floorpic;
}

static int gld_MapSkyTexture(sector_t *sector)
{
  int sky = sector->floorsky;

  if (sky & PL_SKYFLAT_LINE)
  {
    const line_t *line = &lines[sky & ~PL_SKYFLAT_LINE];
    const side_t *side = &sides[line->sidenum[0]];

    return texturetranslation[side->toptexture];
  }

  if (sky & PL_SKYFLAT_SECTOR)
    return sky & ~PL_SKYFLAT_SECTOR;

  return texturetranslation[skytexture];
}

static int visible_subsectors_count_prev = -1;
void gld_ResetTexturedAutomap(void)
{
  visible_subsectors_count_prev = -1;
}

static int map_textured_trans;
static int map_textured_overlay_trans;
static int map_lines_overlay_trans;

void gld_ResetAutomapTransparency(void)
{
  map_textured_trans = dsda_IntConfig(dsda_config_map_textured_trans);
  map_textured_overlay_trans = dsda_IntConfig(dsda_config_map_textured_overlay_trans);
  map_lines_overlay_trans = dsda_IntConfig(dsda_config_map_lines_overlay_trans);
}

void gld_MapDrawSubsectors(player_t *plr, int fx, int fy, fixed_t mx, fixed_t my, int fw, int fh, fixed_t scale)
{
  static subsector_t **visible_subsectors = NULL;
  static int visible_subsectors_size = 0;
  int visible_subsectors_count;

  int i;
  float alpha;
  float coord_scale;
  GLTexture *gltexture;
  
  dboolean swirling_flat;
  int gl_flat_index;

  alpha = (float)((automap_overlay > 0) ? map_textured_overlay_trans : map_textured_trans) / 100.0f;
  if (alpha == 0)
    return;

  if (numsubsectors > visible_subsectors_size)
  {
    visible_subsectors_size = numsubsectors;
    visible_subsectors = Z_Realloc(visible_subsectors, visible_subsectors_size * sizeof(visible_subsectors[0]));
  }

  visible_subsectors_count = 0;
  if (dsda_RevealAutomap())
  {
    visible_subsectors_count = numsubsectors;
  }
  else
  {
    for (i = 0; i < numsubsectors; i++)
    {
      visible_subsectors_count += map_subsectors[i];
    }
  }

  // Do not sort static visible_subsectors array at all
  // if there are no new visible subsectors.
  if (visible_subsectors_count != visible_subsectors_count_prev)
  {
    visible_subsectors_count_prev = visible_subsectors_count;

    visible_subsectors_count = 0;
    for (i = 0; i < numsubsectors; i++)
    {
      if (map_subsectors[i] || dsda_RevealAutomap())
      {
        visible_subsectors[visible_subsectors_count++] = &subsectors[i];
      }
    }

    // sort subsectors by texture
    qsort(visible_subsectors, visible_subsectors_count,
      sizeof(visible_subsectors[0]), dicmp_visible_subsectors_by_pic);
  }

  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  dsda_GLSetScreenSpaceScissor(fx, fy, fw, fh);
  glEnable(GL_SCISSOR_TEST);

  // Look "down" at the floor, since subsector flats extend along x and z coordinates
  glRotatef(-90.0, 1.0f, 0.0f, 0.0f);

  if (automap_rotate)
  {
    float pivotx = (float)(fx + fw / 2);
    float pivoty = (float)(fy + fh / 2);

    float rot = (float)(ANG90 - viewangle) / (float)(1u << 31) * 180.0f;

    // Apply the automap's rotation to the vertexes.
    glTranslatef(pivotx, 0.0f, pivoty);
    glRotatef(rot, 0.0f, 1.0f, 0.0f);
    glTranslatef(-pivotx, 0.0f, -pivoty);
  }

  glTranslatef(
    (float)fx - (float)mx / (float)FRACUNIT * (float)scale / (float)FRACUNIT,
    0,
    (float)fy + (float)fh + (float)my / (float)FRACUNIT * (float)scale / (float)FRACUNIT);
  coord_scale = (float)scale / (float)(1<<FRACTOMAPBITS) / (float)FRACUNIT * MAP_COEFF;
  glScalef(-coord_scale, 1.0, -coord_scale);

  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glEnableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);

  if (gl_ext_arb_vertex_buffer_object)
    GLEXT_glBindBufferARB(GL_ARRAY_BUFFER, flats_vbo_id);
  glVertexPointer(3, GL_FLOAT, sizeof(flats_vbo[0]), flats_vbo_x);
  glTexCoordPointer(2, GL_FLOAT, sizeof(flats_vbo[0]), flats_vbo_u);

  for (i = 0; i < visible_subsectors_count; i++)
  {
    subsector_t *sub = visible_subsectors[i];
    int ssidx = (int)(sub - subsectors);
    dboolean sky_flat;

    if (sub->sector->bbox[BOXLEFT] > am_frame.bbox[BOXRIGHT] ||
      sub->sector->bbox[BOXRIGHT] < am_frame.bbox[BOXLEFT] ||
      sub->sector->bbox[BOXBOTTOM] > am_frame.bbox[BOXTOP] ||
      sub->sector->bbox[BOXTOP] < am_frame.bbox[BOXBOTTOM] ||
      sub->sector->flags & SECF_HIDDEN)
    {
      continue;
    }
    
    sky_flat = sub->sector->floorpic == skyflatnum;

    if (sky_flat)
    {
      gltexture = gld_RegisterTexture(gld_MapSkyTexture(sub->sector), true, true, V_IsUILightmodeIndexed(), false);
      swirling_flat = false;
    }
    else
    {
      swirling_flat = P_IsSwirlingFlat(sub->sector->floorpic);
      gl_flat_index = swirling_flat ? P_FlatIndexFromLump(sub->sector->floorpic) : flattranslation[sub->sector->floorpic];

      gltexture = gld_RegisterFlat(gl_flat_index, true, V_IsUILightmodeIndexed());
    }

    if (gltexture)
    {
      sector_t tempsec;
      int floorlight;
      float light;
      dboolean transform;
      int loopnum;

      // For lighting and texture determination
      sector_t *sec = R_FakeFlat(sub->sector, &tempsec, &floorlight, NULL, NULL, NULL, false);

      if (swirling_flat)
        gld_BindSwirlFlat(gltexture, false, 0);
      else if (sky_flat)
        gld_BindTexture(gltexture, 0, false);
      else
        gld_BindFlat(gltexture, 0);

      light = gld_Calc2DLightLevel(floorlight);
      gld_StaticLightAlpha(light, alpha);

      transform = sec->floor_xoffs ||
                  sec->floor_yoffs ||
                  sec->floor_rotation ||
                  sec->floor_xscale != FRACUNIT ||
                  sec->floor_yscale != FRACUNIT ||
                  sky_flat;

      if (transform)
      {
        float uoffs;
        float voffs;
        float rotation;
        float xscale;
        float yscale;

        uoffs = (float) sec->floor_xoffs / (64 * FRACUNIT);
        voffs = (float) sec->floor_yoffs / (64 * FRACUNIT);
        rotation = ((float) sec->floor_rotation / ANG45) * 45;
        xscale = (float) sec->floor_xscale / FRACUNIT;
        yscale = (float) sec->floor_yscale / FRACUNIT;

        glMatrixMode(GL_TEXTURE);
        glPushMatrix();

        if (sky_flat)
        {
          glScalef(64.0f / gltexture->realtexwidth,
                   64.0f / gltexture->realtexheight,
                   1.0f);
        }

        glScalef(xscale, yscale, 1.f);
        glTranslatef(uoffs, voffs, 0.f);
        glRotatef(-rotation, 0.f, 0.f, 1.f);
      }

      for (loopnum = 0; loopnum < subsectorloops[ssidx].loopcount; loopnum++)
      {
        GLLoopDef *currentloop = &subsectorloops[ssidx].loops[loopnum];

        glDrawArrays(currentloop->mode,currentloop->vertexindex,currentloop->vertexcount);
      }

      if (transform)
      {
        glPopMatrix();
      }
    }
  }

  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
  glDisable(GL_SCISSOR_TEST);

  if (gl_ext_arb_vertex_buffer_object)
    GLEXT_glBindBufferARB(GL_ARRAY_BUFFER, 0);

  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);
}

void gld_DrawTriangleStrip(GLWall *wall, gl_strip_coords_t *c)
{
  glBegin(GL_TRIANGLE_STRIP);

  glTexCoord2fv((const GLfloat*)&c->t[0]);
  glVertex3fv((const GLfloat*)&c->v[0]);

  glTexCoord2fv((const GLfloat*)&c->t[1]);
  glVertex3fv((const GLfloat*)&c->v[1]);

  glTexCoord2fv((const GLfloat*)&c->t[2]);
  glVertex3fv((const GLfloat*)&c->v[2]);

  glTexCoord2fv((const GLfloat*)&c->t[3]);
  glVertex3fv((const GLfloat*)&c->v[3]);

  glEnd();
}

void gld_BeginUIDraw(void)
{
  gld_InitColormapTextures(true);
  glsl_PushMainShader();
  gl_ui_lightmode_indexed = true;
}

void gld_EndUIDraw(void)
{
  gl_ui_lightmode_indexed = false;
  glsl_PopMainShader();
}

void gld_BeginAutomapDraw(void)
{
  gld_InitColormapTextures(true);
  glsl_PushNullShader();
  gl_automap_lightmode_indexed = true;
}

void gld_EndAutomapDraw(void)
{
  gl_automap_lightmode_indexed = false;
  glsl_PopNullShader();
}

void gld_BeginMenuDraw(void)
{
  gld_InitColormapTextures(true);
  glsl_PushNullShader();
  gl_menu_lightmode_indexed = true;
}

void gld_EndMenuDraw(void)
{
  gl_menu_lightmode_indexed = false;
  glsl_PopNullShader();
}

static float gld_GetAlpha(int shadowtype, int fade_alpha, enum patch_translation_e flags)
{
  int base_alpha;
  int final_alpha;
  extern int dsda_ExHudTranslucency(void);

  fade_alpha = CLAMP(fade_alpha, 0, 100);
  if (fade_alpha <= 0)
    return 0.0f;

  // default
  base_alpha = 100;

  // apply translucency
  if (flags & VPT_SHADOW)
    base_alpha = (shadowtype == SHADOW_ALWAYS_RAVEN) ?  shadow_raven_filter_pct : shadow_ui_filter_pct;
  else if (flags & VPT_TRANSMAP)
    base_alpha = tran_filter_pct;
  else if (flags & VPT_TRANSMAP_REVERSE)
    base_alpha = gl_tran_reverse_filter_pct;

  // apply translucency under exhud
  if ((flags & VPT_EX_TRANS) && dsda_ExHudTranslucency())
  {
    if (flags & VPT_SHADOW)
      base_alpha = (shadowtype == SHADOW_ALWAYS_RAVEN) ? exhud_shadow_raven_filter_pct : exhud_shadow_ui_filter_pct;
    else if (flags & VPT_TRANSMAP)
      base_alpha = exhud_tran_filter_pct;
    else if (flags & VPT_TRANSMAP_REVERSE)
      base_alpha = gl_exhud_tran_reverse_filter_pct;
    else
      base_alpha = exhud_opaque_filter_pct;
  }

  // if close, just go wtih 100 or 0
  if (base_alpha >= 99) base_alpha = 100;
  if (base_alpha <= 1)  base_alpha = 0;

  // Apply fade
  if (fade_alpha < 100)
    final_alpha = (base_alpha * fade_alpha + 50) / 100;
  else
    final_alpha = base_alpha;

  if (final_alpha <= 0)   return 0.0f;
  if (final_alpha >= 100) return 1.0f;

  return (float)final_alpha / 100.0f;
}

// [XA] some UI functions may run before fullcolormap has
// been initialized, since that's is done in SetupFrame;
// use colormaps[0] as a fallback in such a case.
const lighttable_t *gld_GetActiveColormap()
{
  if (V_IsUILightmodeIndexed() || V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed())
    return colormaps[0];
  else if (fixedcolormap)
    return fixedcolormap;
  else if (fullcolormap)
    return fullcolormap;
  else
    return colormaps[0];
}

// [XA] quicky indexed color-lookup function for a couple
// of things that aren't done in the shader for the indexed
// lightmode. ideally this will go away in the future.
color_rgb_t gld_LookupIndexedColor(int index, dboolean usecolormap)
{
  color_rgb_t color;
  const unsigned char *playpal;

  if (usecolormap)
  {
    int gtlump = W_CheckNumForName2("GAMMATBL", ns_prboom);
    const byte * gtable = (const byte*)W_LumpByNum(gtlump) + 256 * usegamma;
    const lighttable_t *colormap = gld_GetActiveColormap();

    playpal = V_GetPlaypal() + (gld_paletteIndex*PALETTE_SIZE);

    color.r = gtable[playpal[colormap[index] * 3 + 0]];
    color.g = gtable[playpal[colormap[index] * 3 + 1]];
    color.b = gtable[playpal[colormap[index] * 3 + 2]];
  }
  else
  {
    playpal = V_GetPlaypal();

    color.r = playpal[3 * index + 0];
    color.g = playpal[3 * index + 1];
    color.b = playpal[3 * index + 2];
  }

  return color;
}

void gld_StartFuzz(int sprite, float ratio)
{
  color_rgb_t color;

  // Required for fuzz menu patches to work
  if (!gld_FuzzTextureExist())
    gld_InitFuzzTexture();

  // shader init
  glsl_PushFuzzShader(gametic, sprite, ratio);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  // for indexed lightmode, the fuzz color needs to take
  // pain/item fades and gamma into account, so do a color
  // lookup based on the closest-to-black color index.
  color = gld_LookupIndexedColor(invul_cm ? playpal_lightest : playpal_darkest, true);
  glColor3f((float)color.r/255.0f,
            (float)color.g/255.0f,
            (float)color.b/255.0f);
}

void gld_EndFuzz()
{
  glsl_PopFuzzShader();
}

void gld_DrawNumPatch_f(float x, float y, int lump, dboolean center, int shadowtype, patch_cropf_t crop, int cm, int fade_alpha, float scale, enum patch_translation_e flags)
{
  GLTexture *gltexture;
  float fU1,fU2,fV1,fV2;
  float crop_u1, crop_u2, crop_v1, crop_v2;
  float crop_width, crop_height, x_crop, y_crop;
  float width,height;
  float xpos, ypos;
  float alpha;
  int cmap;
  int leftoffset, topoffset;
  dboolean fuzz = (flags & VPT_FUZZ);

  // Add shadow properties
  if (flags & VPT_SHADOW)
  {
    flags |= VPT_COLOR;
    cm = CR_SHADOW;
  }

  // Add translucency
  alpha = gld_GetAlpha(shadowtype, fade_alpha, flags);

  // if invisible, return
  if (alpha <= 0.0f)
    return;

  // if too small, return
  if (scale <= 0.0f)
    return;

  // calculate ALT translucency as smaller translucency
  if (alpha < 1.0f)
  {
    flags &= ~VPT_TRANSMAP_REVERSE;
    flags |= VPT_TRANSMAP;
  }

  cmap = ((flags & VPT_COLOR) ? cm : CR_DEFAULT);
  gltexture=gld_RegisterPatch(lump, cmap, false, V_IsUILightmodeIndexed());
  gld_BindPatch(gltexture, cmap);

  if (!gltexture)
    return;

  // Clamp crop values if they exceed patch size
  if (crop.left + crop.right >= gltexture->width)
    crop.left = crop.right = 0;

  if (crop.top + crop.bottom >= gltexture->height)
    crop.top = crop.bottom = 0;

  // Calculate crop factors
  {
    crop_u1 = ((float)crop.left / gltexture->realtexwidth) * gltexture->scalexfac;
    crop_u2 = ((float)(gltexture->realtexwidth - crop.right) / gltexture->realtexwidth) * gltexture->scalexfac;
    crop_v1 = ((float)crop.top / gltexture->realtexheight) * gltexture->scaleyfac;
    crop_v2 = ((float)(gltexture->realtexheight - crop.bottom) / gltexture->realtexheight) * gltexture->scaleyfac;

    crop_width  = gltexture->realtexwidth  * (crop_u2 - crop_u1);
    crop_height = gltexture->realtexheight * (crop_v2 - crop_v1);
    x_crop = crop_u1 * gltexture->realtexwidth;
    y_crop = crop_v1 * gltexture->realtexheight;
  }

  fV1 = crop_v1;
  fV2 = crop_v2;

  if (flags & VPT_FLIP)
  {
    fU1=crop_u2;
    fU2=crop_u1;
  }
  else
  {
    fU1=crop_u1;
    fU2=crop_u2;
  }

  if (flags & VPT_NOOFFSET)
  {
    leftoffset = 0;
    topoffset = 0;
  }
  else
  {
    leftoffset = gltexture->leftoffset;
    topoffset = gltexture->topoffset;
  }

  // [FG] automatically center wide patches without horizontal offset
  if (center)
  {
    if (gltexture->width * scale > 320.0f && leftoffset == 0)
      x -= (gltexture->width * scale - 320.0f) / 2.0f;
  }

  if (flags & VPT_STRETCH_MASK)
  {
    stretch_param_t *params = dsda_StretchParams(flags);

    xpos   = (float)((x + (-leftoffset + x_crop) * scale) * params->video->width)  / 320.0f + params->deltax1;
    ypos   = (float)((y + (-topoffset + y_crop) * scale)  * params->video->height) / 200.0f + params->deltay1;
    width  = (float)(crop_width * scale * params->video->width)  / 320.0f;
    height = (float)(crop_height * scale * params->video->height) / 200.0f;

    if (TOP_ALIGNMENT(flags & VPT_STRETCH_MASK))
      ypos += global_patch_top_offset;
  }
  else
  {
    xpos   = x + (-leftoffset + x_crop) * scale;
    ypos   = y + (-topoffset + y_crop) * scale;
    width  = crop_width * scale;
    height = crop_height * scale;
  }

  if (fuzz)
    gld_StartFuzz(-1, 0);

  // e6y
  // This is a workaround for some on-board Intel video cards.
  // Do you know more elegant solution?
  if (!fuzz)
    glColor4f(1.0f, 1.0f, 1.0f, alpha);

  glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(fU1, fV1); glVertex2f((xpos),(ypos));
    glTexCoord2f(fU1, fV2); glVertex2f((xpos),(ypos+height));
    glTexCoord2f(fU2, fV1); glVertex2f((xpos+width),(ypos));
    glTexCoord2f(fU2, fV2); glVertex2f((xpos+width),(ypos+height));
  glEnd();

  if (fuzz)
  {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(1.0f, 1.0f, 1.0f);
    gld_EndFuzz();
  }
}

void gld_DrawNumPatch(int x, int y, int lump, dboolean center, int shadowtype, patch_crop_t crop, int cm, int alpha, float scale, enum patch_translation_e flags)
{
  gld_DrawNumPatch_f((float)x, (float)y, lump, center, shadowtype, V_PatchCropToFloat(crop), cm, alpha, scale, flags);
}

void gld_FillRaw_f(int lump, float x, float y, int src_width, int src_height, int dst_width, int dst_height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  GLTexture *gltexture;
  float fU1, fU2, fV1, fV2;
  float uOffset, vOffset;
  dboolean swirling_flat = flags & VPT_SWIRL;

  //e6y: Boom colormap should not be applied for background
  int saved_boom_cm = boom_cm;
  boom_cm = 0;

  gltexture = gld_RegisterRaw(lump, src_width, src_height, false, V_IsUILightmodeIndexed());

  // Swirl?
  if (swirling_flat)
    gld_BindSwirlFlat(gltexture, true, 0);
  else
    gld_BindRaw(gltexture, 0);

  //e6y
  boom_cm = saved_boom_cm;

  if (!gltexture)
    return;

  fU1 = 0;
  fV1 = 0;

  uOffset = 0;
  vOffset = 0;

  // [XA] ...this flag means "stretch". welp.
  if (flags & VPT_STRETCH_REAL)
  {
    fU2 = 1.0f;
    fV2 = 1.0f;
  }
  else if (flags & VPT_STRETCH)
  {
    stretch_param_t *params = dsda_StretchParams(flags);

    fU2 = (float)dst_width / (float)gltexture->realtexwidth / (params->video->width / 320.f);
    fV2 = (float)dst_height / (float)gltexture->realtexheight / (params->video->height / 200.f);

    uOffset = (float)x_offset / (float)gltexture->realtexwidth / (params->video->width / 320.f);
    vOffset = (float)y_offset / (float)gltexture->realtexheight / (params->video->height / 200.f);
  }
  else
  {
    fU2 = (float)dst_width / (float)gltexture->realtexwidth;
    fV2 = (float)dst_height / (float)gltexture->realtexheight;

    uOffset = (float)x_offset / (float)gltexture->realtexwidth;
    vOffset = (float)y_offset / (float)gltexture->realtexheight;
  }

  // Add Offsets
  fU1 += uOffset;
  fU2 += uOffset;
  fV1 += vOffset;
  fV2 += vOffset;

  glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(fU1, fV1); glVertex2f((float)(x),(float)(y));
    glTexCoord2f(fU1, fV2); glVertex2f((float)(x),(float)(y + dst_height));
    glTexCoord2f(fU2, fV1); glVertex2f((float)(x + dst_width),(float)(y));
    glTexCoord2f(fU2, fV2); glVertex2f((float)(x + dst_width),(float)(y + dst_height));
  glEnd();
}

void gld_FillRaw(int lump, int x, int y, int src_width, int src_height, int dst_width, int dst_height, int x_offset, int y_offset, enum patch_translation_e flags)
{
  gld_FillRaw_f(lump, (float)x, (float)y, src_width, src_height, dst_width, dst_height, x_offset, y_offset, flags);
}

void gld_FillPatch(int lump, int x, int y, int width, int height, enum patch_translation_e flags)
{
  int sx, sy, w, h;
  int scaled_x, scaled_y;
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

      crop.right  = w - patch_draw_width;
      crop.bottom = h - patch_draw_height;

      scaled_x = sx;
      scaled_y = sy;

      gld_DrawNumPatch(scaled_x, scaled_y, lump, false, false, crop, CR_DEFAULT, 100, 1.0f, flags);
    }
  }
}

static void gld_AddMapLinePoints(float x0, float y0, float x1, float y1, float thickness, color_rgb_t color, unsigned char a)
{
  // Skip endpoints for lines smaller than 1px
  if (thickness * 2.0f * MIN(gl_scale_x, gl_scale_y) <= 1.0f)
    return;

  for (int i = 0; i < 2; ++i)
  {
    map_point_t *point = M_ArrayGetNewItem(&map_line_points, sizeof(*point));

    point->x = i ? x1 : x0;
    point->y = i ? y1 : y0;
    point->r = color.r;
    point->g = color.g;
    point->b = color.b;
    point->a = a;
  }
}

void gld_DrawLine_f(float x0, float y0, float x1, float y1, int BaseColor)
{
  color_rgb_t color;
  unsigned char a;
  map_line_t *line;
  float thickness, length;
  float dx, dy, px, py;

  // Set line thickness
  thickness = AM_GetLineWeight() * 0.5f;

  a = ((automap_overlay == 1) ? map_lines_overlay_trans * 255 / 100 : 255);
  if (a == 0)
    return;

  color = gld_LookupIndexedColor(BaseColor, V_IsUILightmodeIndexed() || V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());

  line = M_ArrayGetNewItem(&map_lines, sizeof(*line));

  dx = x1 - x0;
  dy = y1 - y0;

  length = sqrtf(dx * dx + dy * dy);

  if (length == 0.0f)
    return;

  dx /= length;
  dy /= length;

  px = -dy * thickness;
  py = dx * thickness;

  // Set points for shape
  line->point[0].x = x0 + px;
  line->point[0].y = y0 + py;

  line->point[1].x = x0 - px;
  line->point[1].y = y0 - py;

  line->point[2].x = x1 - px;
  line->point[2].y = y1 - py;

  line->point[3].x = x1 + px;
  line->point[3].y = y1 + py;

  for (int i = 0; i < 4; ++i)
  {
    line->point[i].r = color.r;
    line->point[i].g = color.g;
    line->point[i].b = color.b;
    line->point[i].a = a;
  }

  // Add end points
  gld_AddMapLinePoints(x0, y0, x1, y1, thickness, color, a);
}

void gld_DrawLine(int x0, int y0, int x1, int y1, int BaseColor)
{
  gld_DrawLine_f((float)x0, (float)y0, (float)x1, (float)y1, BaseColor);
}

void gld_DrawPoint(int x, int y, int BaseColor)
{
  float thickness = AM_GetLineWeight() * 0.5f;
  color_rgb_t rgb = gld_LookupIndexedColor(BaseColor, V_IsUILightmodeIndexed() || V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());
  map_point_t v[6];

  unsigned char a = ((automap_overlay == 1) ? map_lines_overlay_trans * 255 / 100 : 255);
  if (a == 0)
    return;

  v[0].x = x - thickness; v[0].y = y - thickness;
  v[1].x = x + thickness; v[1].y = y - thickness;
  v[2].x = x + thickness; v[2].y = y + thickness;

  v[3].x = x + thickness; v[3].y = y + thickness;
  v[4].x = x - thickness; v[4].y = y + thickness;
  v[5].x = x - thickness; v[5].y = y - thickness;

  for (int i = 0; i < 6; i++) {
    v[i].r = rgb.r;
    v[i].g = rgb.g;
    v[i].b = rgb.b;
    v[i].a = a;
  }

  glEnableClientState(GL_VERTEX_ARRAY);
  glEnableClientState(GL_COLOR_ARRAY);
  glDisable(GL_TEXTURE_2D);

  glVertexPointer(2, GL_FLOAT, sizeof(map_point_t), &v[0].x);
  glColorPointer(4, GL_UNSIGNED_BYTE, sizeof(map_point_t), &v[0].r);
  glDrawArrays(GL_TRIANGLES, 0, 6);

  glEnable(GL_TEXTURE_2D);
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);
}

int gld_Shadow(void)
{
  return tran_filter_pct;
}

int gld_AltShadow(void)
{
  return tran_reverse_filter_pct;
}

// [AR] More accurately match colormap light levels for player sprites
// Selects the same colormap row as software, instead of relying on indexLight(gl_FragCoord.z)
static void gld_ApplyPSpriteColormap(const lighttable_t *lightcolormap, int tint)
{
  const lighttable_t *basecolormap = tint ? colormaps[tint] : fullcolormap;
  int row;

  if (lightcolormap == fixedcolormap || lightcolormap == fullcolormap)
    row = 0;
  else
    row = lightcolormap ? (int)(lightcolormap - basecolormap) / 256 : 0;

  row = CLAMP(row, 0, NUMCOLORMAPLVLS - 1);
  glsl_SetPSpriteLightColormap(row);
}

void gld_DrawWeapon(int weaponlump, vissprite_t *vis, dboolean flip, int lightlevel, int tint)
{
  GLTexture *gltexture;
  float fU1,fU2,fV1,fV2;
  float fy1, fy2;
  float x1,y1,x2,y2;
  float light;

  // ID24 per-sector colormaps
  gld_SetTintColormap(tint);

  gltexture=gld_RegisterPatch(firstspritelump+weaponlump, CR_DEFAULT, false, true);
  if (!gltexture)
    return;
  gld_BindPatch(gltexture, CR_DEFAULT);
  fU1=0;
  fV1=0;
  fU2=gltexture->scalexfac;
  fV2=gltexture->scaleyfac;
  // [AR] Allow flipped weapon sprites (ex: PUNGB0E0)
  if (flip)
  {
    fU1 = gltexture->scalexfac;
    fU2 = 0;
  }
  // e6y
  // More precise weapon drawing:
  // Shotgun from DSV3_War looks correctly now. Especially during movement.
  // There is no more line of graphics under certain weapons.
  //
  // [AR] fix wide opengl weapons alignment
  x1 = (float)(viewwindowx + vis->gx1);
  x2 = roundf(x1 + gltexture->realtexwidth * pspritexscale_f);
  fy1 = (float)(viewwindowy + centery) - ((float)vis->texturemid / (float)FRACUNIT) * pspriteyscale_f;
  fy2 = fy1 + gltexture->realtexheight * pspriteyscale_f;
  y1 = roundf(fy1);
  y2 = roundf(fy2);
  // e6y: don't do the gamma table correction on the lighting
  light = (float)lightlevel / 255.0f;
  gld_ApplyPSpriteColormap(vis->colormap, tint);

  // e6y
  // Fix of no warning (flashes between shadowed and solid)
  // when invisibility is about to go
  if (/*(viewplayer->mo->flags & MF_SHADOW) && */!vis->colormap)
  {
    gld_StartFuzz(-1, 0);
  }
  else
  {
    // we want to use vis->mobjflags and not viewplayer->mo->flags
    // because the flags are different.
    // this makes the cleric work correctly with invuln.
    if (vis->mobjflags & g_mf_translucent_reverse)
      gld_StaticLightAlpha(light, gld_AltShadow() * 0.01f);
    else if (vis->mobjflags & g_mf_translucent)
      gld_StaticLightAlpha(light, gld_Shadow() * 0.01f);
    else
      gld_StaticLight(light);
  }
  glBegin(GL_TRIANGLE_STRIP);
  glTexCoord2f(fU1, fV1);
  glVertex2f(x1, y1);
  glTexCoord2f(fU1, fV2);
  glVertex2f(x1, y2);
  glTexCoord2f(fU2, fV1);
  glVertex2f(x2, y1);
  glTexCoord2f(fU2, fV2);
  glVertex2f(x2, y2);
  glEnd();
  if(!vis->colormap)
  {
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  }
  glColor3f(1.0f,1.0f,1.0f);
  if (/*(viewplayer->mo->flags & MF_SHADOW) && */!vis->colormap)
    gld_EndFuzz();
  glsl_ClearPSpriteLightColormap();
}

void gld_FillBlock(int x, int y, int width, int height, int col, int trans_percent)
{
  color_rgb_t color = gld_LookupIndexedColor(col, V_IsUILightmodeIndexed() || V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());

  glsl_PushNullShader();

  gld_EnableTexture2D(GL_TEXTURE0_ARB, false);

  glColor4f((float)color.r/255.0f,
            (float)color.g/255.0f,
            (float)color.b/255.0f,
            (float)trans_percent*0.01f);

  glBegin(GL_TRIANGLE_STRIP);
    glVertex2i( x, y );
    glVertex2i( x, y+height );
    glVertex2i( x+width, y );
    glVertex2i( x+width, y+height );
  glEnd();
  glColor3f(1.0f,1.0f,1.0f);
  gld_EnableTexture2D(GL_TEXTURE0_ARB, true);

  glsl_PopNullShader();
}

void gld_FillBlockShaded(int x, int y, int w, int h, int start_shade, int end_shade, int vertical)
{
  color_rgb_t color = gld_LookupIndexedColor(playpal_darkest, V_IsUILightmodeIndexed() || V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());
  int steps, shade;
  int x_pos, y_pos;

  glsl_PushNullShader();
  gld_EnableTexture2D(GL_TEXTURE0_ARB, false);

  glBegin(GL_TRIANGLE_STRIP);

  steps = vertical ? h + 1 : w + 1;
  if (steps <= 1)
    return;

  for (int i = 0; i < steps; i++)
  {
    shade = start_shade + ((end_shade - start_shade) * i) / (steps - 1);

    glColor4f(color.r / 255.0f,
              color.g / 255.0f,
              color.b / 255.0f,
              ((float)shade / 7.0f) * 0.6f);

    if (vertical)
    {
      y_pos = y + i;
      glVertex2i(x, y_pos);
      glVertex2i(x + w, y_pos);
    }
    else
    {
      x_pos = x + i;
      glVertex2i(x_pos, y);
      glVertex2i(x_pos, y + h);
    }
  }

  glEnd();

  glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
  gld_EnableTexture2D(GL_TEXTURE0_ARB, true);
  glsl_PopNullShader();
}

void gld_DrawShaded(int x, int y, int width, int height, int shade)
{
  color_rgb_t color = gld_LookupIndexedColor(playpal_darkest, V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());

  glsl_PushNullShader();

  gld_EnableTexture2D(GL_TEXTURE0_ARB, false);

  glColor4f((float)color.r/255.0f,
            (float)color.g/255.0f,
            (float)color.b/255.0f,
            (float)shade/30);

  glBegin(GL_TRIANGLE_STRIP);
    glVertex2i( x, y );
    glVertex2i( x, y+height );
    glVertex2i( x+width, y );
    glVertex2i( x+width, y+height );
  glEnd();
  glColor4f(1.0f,1.0f,1.0f,1.0f);
  gld_EnableTexture2D(GL_TEXTURE0_ARB, true);

  glsl_PopNullShader();
}

static GLuint dither_texture = 0;

dboolean gld_DitherTextureExist(void)
{
  return (dither_texture == 0) ? false : true;
}

void gld_InitDitherTexture(void)
{
  if (dither_texture == 0)
  {
    // Quake's software overlay
    // 4 pixels wide, 2 pixels tall
    //
    // 0   = transparent
    // 255 = black
    static const GLubyte dither_pattern[2][4] = {
      {   0, 255, 255, 255 },
      { 255, 255,   0, 255 }
    };

    glGenTextures(1, &dither_texture);
    glBindTexture(GL_TEXTURE_2D, dither_texture);

    glTexParameteri(GL_TEXTURE_2D, GL_GENERATE_MIPMAP, GL_FALSE);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA,
                4, 2, 0, GL_ALPHA,
                GL_UNSIGNED_BYTE, dither_pattern);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
  }
}

void gld_DrawDithered(int x, int y, int width, int height)
{
  color_rgb_t color = gld_LookupIndexedColor(playpal_darkest, V_IsAutomapLightmodeIndexed() || V_IsMenuLightmodeIndexed());

  // Match 640x480 scale if larger
  const int scale_w = 640;
  const int scale_h = 400;
  const int scale = MAX(1, MIN((SCREENWIDTH + scale_w / 2) / scale_w,
                               (SCREENHEIGHT + scale_h / 2) / scale_h));

  const float fU1 = (float)x / (4 * scale);
  const float fV1 = (float)y / (2 * scale);
  const float fU2 = (float)(x + width) / (4 * scale);
  const float fV2 = (float)(y + height) / (2 * scale);

  glsl_PushNullShader();

  gld_EnableTexture2D(GL_TEXTURE0_ARB, true);

  if (!gld_DitherTextureExist())
    gld_InitDitherTexture();

  glBindTexture(GL_TEXTURE_2D, dither_texture);

  glColor4f((float)color.r / 255.0f,
            (float)color.g / 255.0f,
            (float)color.b / 255.0f,
            1.0f);

  glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(fU1, fV1); glVertex2i(x, y);
    glTexCoord2f(fU1, fV2); glVertex2i(x, y + height);
    glTexCoord2f(fU2, fV1); glVertex2i(x + width, y);
    glTexCoord2f(fU2, fV2); glVertex2i(x + width, y + height);
  glEnd();

  glColor4f(1.0f, 1.0f, 1.0f, 1.0f);

  // Since we bind a texture, reset the last texture
  // so we don't mess with level texture bindings
  gld_ResetLastTexture();

  glsl_PopNullShader();
}

void gld_CleanDitherTexture(void)
{
  if (dither_texture)
  {
    glDeleteTextures(1, &dither_texture);
    dither_texture = 0;
  }
}

void gld_SetPalette(int palette)
{
  static int last_palette = 0;

  if (palette < 0)
    palette = last_palette;
  last_palette = palette;

  // [XA] store the current palette so
  // the indexed lightmode can use it.
  gld_SetIndexedPalette(palette);
}

unsigned char *gld_ReadScreen(void)
{ // NSM convert to static
  static unsigned char *scr = NULL;
  static unsigned char *buffer = NULL;
  static int scr_size = 0;

  int src_row, dest_row, size, pixels_per_row;

  pixels_per_row = renderer_rect.w * 3;
  size = pixels_per_row * renderer_rect.h;
  if (!scr || size > scr_size)
  {
    scr_size = size;
    scr = Z_Realloc(scr, size);
    buffer = Z_Realloc(buffer, size);
  }

  if (buffer && scr)
  {
    GLint pack_aligment;
    glGetIntegerv(GL_PACK_ALIGNMENT, &pack_aligment);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);

    glFlush();
    glReadPixels(0, 0, renderer_rect.w, renderer_rect.h, GL_RGB, GL_UNSIGNED_BYTE, scr);

    glPixelStorei(GL_PACK_ALIGNMENT, pack_aligment);

    // GL textures are bottom up, so copy the rows in reverse to flip vertically
    for (src_row = renderer_rect.h - 1, dest_row = 0; src_row >= 0; --src_row, ++dest_row)
    {
      memcpy(&buffer[dest_row * pixels_per_row],
              &scr[src_row * pixels_per_row],
              pixels_per_row);
    }
  }

  return buffer;
}

GLvoid gld_Set2DMode(void)
{
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glOrtho(
    (GLdouble) 0,
    (GLdouble) SCREENWIDTH,
    (GLdouble) SCREENHEIGHT,
    (GLdouble) 0,
    (GLdouble) -1.0,
    (GLdouble) 1.0
  );
  glDisable(GL_DEPTH_TEST);
}

void gld_InitDrawScene(void)
{
  gld_ResetDrawInfo();
}

void gld_Finish(void)
{
  gld_Set2DMode();
  I_HandleCapture();
  SDL_GL_SwapWindow(sdl_window);
}

GLuint flats_vbo_id = 0; // ID of VBO

vbo_xyz_uv_t *flats_vbo = NULL;

GLSeg *gl_segs=NULL;
GLSeg *gl_lines=NULL;

int rendermarker=0;
byte *segrendered; // true if sector rendered (only here for malloc)
int *linerendered[2]; // true if linedef rendered (only here for malloc)

float roll     = 0.0f;
float yaw      = 0.0f;
float inv_yaw  = 0.0f;
float pitch    = 0.0f;
float cos_inv_yaw, sin_inv_yaw;
float paperitems_pitch;
float cos_paperitems_pitch, sin_paperitems_pitch;

#define __glPi 3.14159265358979323846

void gld_Clear(void)
{
  int clearbits = 0;

  // flashing red HOM indicators
  if (dsda_IntConfig(dsda_config_flashing_hom))
  {
    clearbits |= GL_COLOR_BUFFER_BIT;
    glClearColor (gametic % 20 < 9 ? 1.0f : 0.0f, 0.0f, 0.0f, 1.0f);
  }

  if (gl_use_stencil)
    clearbits |= GL_STENCIL_BUFFER_BIT;

  clearbits |= GL_DEPTH_BUFFER_BIT;

  if (clearbits)
    glClear(clearbits);
}

void gld_StartDrawScene(void)
{
  gld_MultisamplingSet();

  gld_SetPalette(-1);

  glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
  glScissor(viewwindowx, SCREENHEIGHT - (viewheight + viewwindowy), viewwidth, viewheight);
  glEnable(GL_SCISSOR_TEST);
  // Player coordinates
  xCamera=-(float)viewx/MAP_SCALE;
  yCamera=(float)viewy/MAP_SCALE;
  zCamera=(float)viewz/MAP_SCALE;

  yaw=270.0f-(float)(viewangle>>ANGLETOFINESHIFT)*360.0f/FINEANGLES;
  inv_yaw=180.0f-yaw;
  cos_inv_yaw = (float)cos(inv_yaw * M_PI / 180.f);
  sin_inv_yaw = (float)sin(inv_yaw * M_PI / 180.f);

  gl_spriteindex = 0;

  pitch = ANGLE_T_TO_PITCH_F(viewpitch);
  viewPitch = (pitch > 180 ? pitch - 360 : pitch);
  paperitems_pitch = ((pitch > 87.0f && pitch <= 90.0f) ? 87.0f : pitch);

  skyXShift = (float) viewangle / (float) ANGLE_MAX;

  if (skystretch)
    skyYShift = CLAMP(viewPitch, -25.0f / skyscale, 180.0f) / 360.0f;
  else
    skyYShift = viewPitch / 360.0f;

  cos_paperitems_pitch = (float)cos(paperitems_pitch * M_PI / 180.f);
  sin_paperitems_pitch = (float)sin(paperitems_pitch * M_PI / 180.f);

  gld_InitFrameSky();

  invul_cm = (players[displayplayer].fixedcolormap == 32);

  // elim - Always enabled (when supported) for upscaling with GL exclusive disabled
  SceneInTexture = gl_ext_framebuffer_object;

  // Vortex: Set FBO object
  if (SceneInTexture)
  {
    GLEXT_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, glSceneImageFBOTexID);
  }

  SetFrameTextureMode();

  gld_Clear();

  glEnable(GL_DEPTH_TEST);

  glMatrixMode(GL_PROJECTION);
  glLoadMatrixf(projMatrix);

  glMatrixMode(GL_MODELVIEW);
  glLoadMatrixf(modelMatrix);

  gld_InitColormapTextures(false);
  gld_InitFuzzTexture();

  rendermarker++;
  scene_has_overlapped_sprites = false;
}

void gld_EndDrawScene(void)
{
  const dboolean flip_scene = dsda_FlipLevels() && SceneInTexture;

  glDisable(GL_POLYGON_SMOOTH);

  glViewport(0, 0, SCREENWIDTH, SCREENHEIGHT);
  gld_Set2DMode();

  if (!flip_scene)
  {
    glsl_PushMainShader();
    R_DrawPlayerSprites();
    glsl_PopMainShader();
  }

  // e6y
  // Effect of invulnerability uses a colormap instead of hard-coding now
  // See nuts.wad
  // http://www.doomworld.com/idgames/index.php?id=11402

  // Vortex: Black and white effect
  if (SceneInTexture)
  {
    const float fU1 = flip_scene ? 1.0f : 0.0f;
    const float fU2 = flip_scene ? 0.0f : 1.0f;
    const float fV1 = 1.0f;
    const float fV2 = 0.0f;

    // Vortex: Restore original RT
    GLEXT_glBindFramebufferEXT(GL_FRAMEBUFFER_EXT, 0);

    glBindTexture(GL_TEXTURE_2D, glSceneImageTextureFBOTexID);

    // Setup blender
    glColor3f(1.0f, 1.0f, 1.0f);

    // Setup GL camera for drawing the render texture
    dsda_GLFullscreenOrtho2D();
    dsda_GLSetRenderViewport();
    // elim - Prevent undrawn parts of game scene texture being rendered into the viewport
    dsda_GLSetRenderSceneScissor();
    glBegin(GL_TRIANGLE_STRIP);
    {
      glTexCoord2f(fU1, fV1); glVertex2f(0.0f, 0.0f);
      glTexCoord2f(fU1, fV2); glVertex2f(0.0f, (float)renderer_rect.h);
      glTexCoord2f(fU2, fV1); glVertex2f((float)renderer_rect.w, 0.0f);
      glTexCoord2f(fU2, fV2); glVertex2f((float)renderer_rect.w, (float)renderer_rect.h);
    }
    glEnd();

    gld_Set2DMode();

    // Draw psprites after level flip
    if (flip_scene)
    {
      glsl_PushMainShader();
      R_DrawPlayerSprites();
      glsl_PopMainShader();
    }

    // elim - Set the scissor back to the full viewport so post-scene draws can happen (ie StatusBar)
    dsda_GLSetRenderViewportScissor();

    glTexEnvi(GL_TEXTURE_ENV,GL_TEXTURE_ENV_MODE,GL_MODULATE);
  }

  glColor3f(1.0f,1.0f,1.0f);
  glDisable(GL_SCISSOR_TEST);
  glDisable(GL_ALPHA_TEST);
}

static void gld_AddDrawWallItem(GLDrawItemType itemtype, void *itemdata)
{
  gld_AddDrawItem(itemtype, itemdata);
}

/*****************
 *               *
 * Walls         *
 *               *
 *****************/

static void gld_DrawWall(GLWall *wall)
{
  unsigned int flags;

  dsda_RecordDrawSeg();

  // ID24 per-sector colormaps
  if (wall->flag >= GLDWF_SKY)
    gld_ClearTintColormap();
  else
    gld_SetTintColormap(wall->tint);

  // Do not repeat middle texture vertically
  // to avoid visual glitches for textures with holes
  if ((wall->flag == GLDWF_M2S) && (wall->flag < GLDWF_SKY))
    flags = GLTEXTURE_CLAMPY;
  else
    flags = 0;

  gld_BindTexture(wall->gltexture, flags, false);

  if (!wall->gltexture)
  {
    glColor4f(1.0f,0.0f,0.0f,1.0f);
  }

  if ((wall->flag == GLDWF_TOPFLUD) || (wall->flag == GLDWF_BOTFLUD))
  {
    gl_strip_coords_t c;

    gld_BindFlat(wall->gltexture, 0);

    gld_SetupFloodStencil(wall);
    gld_SetupFloodedPlaneCoords(wall, &c);
    gld_SetupFloodedPlaneLight(wall);
    gld_DrawTriangleStrip(wall, &c);

    gld_ClearFloodStencil(wall);
  }
  else
  {
    gld_StaticLightAlpha(wall->light, wall->alpha);

    glBegin(GL_TRIANGLE_FAN);

    // lower left corner
    glTexCoord2f(wall->ul,wall->vb);
    glVertex3f(wall->glseg->x1,wall->ybottom,wall->glseg->z1);

    // split left edge of wall
    if (!wall->glseg->fracleft)
      gld_SplitLeftEdge(wall);

    // upper left corner
    glTexCoord2f(wall->ul,wall->vt);
    glVertex3f(wall->glseg->x1,wall->ytop,wall->glseg->z1);

    // upper right corner
    glTexCoord2f(wall->ur,wall->vt);
    glVertex3f(wall->glseg->x2,wall->ytop,wall->glseg->z2);

    // split right edge of wall
    if (!wall->glseg->fracright)
      gld_SplitRightEdge(wall);

    // lower right corner
    glTexCoord2f(wall->ur,wall->vb);
    glVertex3f(wall->glseg->x2,wall->ybottom,wall->glseg->z2);

    glEnd();
  }
}

static void gld_CalculateWallY(GLWall *wall, float *lineheight,
                               fixed_t floor_height, fixed_t ceiling_height)
{
  wall->ytop = (float) ceiling_height / (float) MAP_SCALE;
  wall->ybottom = (float) floor_height / (float) MAP_SCALE;
  *lineheight = (float) fabs((float) (ceiling_height - floor_height) / FRACUNIT);
}

static void gld_CalculateWallU(GLWall *wall, seg_t *seg, int backseg,
                               float linelength, fixed_t specific_offset)
{
  float scaled_texwidth;
  float scaled_textureoffset;

  scaled_texwidth = (float) wall->gltexture->buffer_width / wall->xscale;
  scaled_textureoffset =
    (float) (seg->sidedef->textureoffset + specific_offset) / wall->xscale / FRACUNIT;

  if (backseg)
  {
    wall->ur = scaled_textureoffset / scaled_texwidth;
    wall->ul = wall->ur + linelength / scaled_texwidth;
  }
  else
  {
    wall->ul = scaled_textureoffset / scaled_texwidth;
    wall->ur = wall->ul + linelength / scaled_texwidth;
  }
}

static void gld_CalculateWallV(GLWall *wall, seg_t *seg, int peg,
                               float lineheight, fixed_t specific_offset)
{
  float scaled_texheight;
  float scaled_rowoffset;

  scaled_texheight = (float) wall->gltexture->buffer_height / wall->yscale;
  scaled_rowoffset =
    (float) (seg->sidedef->rowoffset + specific_offset) / wall->yscale / FRACUNIT;

  if (peg)
  {
    wall->vb = scaled_rowoffset / scaled_texheight + wall->gltexture->scaleyfac;
    wall->vt = wall->vb - lineheight / scaled_texheight;
  }
  else
  {
    wall->vt = scaled_rowoffset / scaled_texheight + wall->gltexture->scaleyfac;
    wall->vb = wall->vt + lineheight / scaled_texheight;
  }
}

void gld_AddWall(seg_t *seg)
{
  extern sector_t *poly_frontsector;
  extern dboolean poly_add_line;
  GLWall wall;
  GLTexture *temptex;
  sector_t *frontsector;
  sector_t *backsector;
  sector_t ftempsec; // needed for R_FakeFlat
  sector_t btempsec; // needed for R_FakeFlat
  float lineheight, linelength;
  int base_lightlevel;
  int backseg;
  dboolean fix_sky_bleed = false;

  int side = (seg->sidedef == &sides[seg->linedef->sidenum[0]] ? 0 : 1);
  if (linerendered[side][seg->linedef->iLineID] == rendermarker)
    return;
  linerendered[side][seg->linedef->iLineID] = rendermarker;
  linelength = lines[seg->linedef->iLineID].texel_length;
  wall.glseg=&gl_lines[seg->linedef->iLineID];
  backseg = seg->sidedef != &sides[seg->linedef->sidenum[0]];

  if (poly_add_line)
  {
    int i = seg->linedef->iLineID;
    // hexen_note: find some way to do this only on update?
    gl_lines[i].x1=-(float)lines[i].v1->x/(float)MAP_SCALE;
    gl_lines[i].z1= (float)lines[i].v1->y/(float)MAP_SCALE;
    gl_lines[i].x2=-(float)lines[i].v2->x/(float)MAP_SCALE;
    gl_lines[i].z2= (float)lines[i].v2->y/(float)MAP_SCALE;

    if (!poly_frontsector)
      return;
    frontsector=R_FakeFlat(poly_frontsector, &ftempsec, NULL, NULL, NULL, NULL, false); // for boom effects
  }
  else
  {
    if (!seg->frontsector)
      return;
    frontsector=R_FakeFlat(seg->frontsector, &ftempsec, NULL, NULL, NULL, NULL, false); // for boom effects
  }

  if (!frontsector)
    return;

  // ID24 per-sector colormaps
  wall.tint = frontsector->tint;

  // Enhanced Light Amp - Allow dark areas to be seen
  if(nyan_liteamp && (frontsector->lightlevel <= 64))
    frontsector->lightlevel = 64;

  base_lightlevel = frontsector->lightlevel + gld_GetGunFlashLight();

  R_AddContrast(seg, &base_lightlevel);

  wall.alpha=1.0f;
  wall.gltexture=NULL;
  wall.seg = seg; //e6y

  if (!seg->backsector) /* onesided */
  {
    wall.light = gld_CalcLightLevel(R_MidLightLevel(seg->sidedef, base_lightlevel));
    wall.xscale = (float) seg->sidedef->scalex_mid / FRACUNIT;
    wall.yscale = (float) seg->sidedef->scaley_mid / FRACUNIT;

    if (frontsector->ceilingpic==skyflatnum)
    {
      wall.ytop=MAXCOORD*2; // Simply using MAXCOORD would result in HOM when the floor is at a height close to the limit
      wall.ybottom=(float)frontsector->ceilingheight/MAP_SCALE;
      gld_AddSkyTexture(&wall, frontsector->ceilingsky, frontsector->ceilingsky, frontsector, SKY_CEILING);
    }
    if (frontsector->floorpic==skyflatnum)
    {
      wall.ytop=(float)frontsector->floorheight/MAP_SCALE;
      wall.ybottom=-MAXCOORD*2;  // Simply using MAXCOORD would result in HOM when the ceiling is at a height close to the limit
      gld_AddSkyTexture(&wall, frontsector->floorsky, frontsector->floorsky, frontsector, SKY_FLOOR);
    }
    temptex=gld_RegisterTexture(texturetranslation[seg->sidedef->midtexture], true, false, true, false);
    if (temptex && frontsector->ceilingheight > frontsector->floorheight)
    {
      wall.gltexture=temptex;
      wall.flag = GLDWF_M1S;
      gld_CalculateWallY(&wall, &lineheight, frontsector->floorheight, frontsector->ceilingheight);
      gld_CalculateWallU(&wall, seg, backseg, linelength, seg->sidedef->textureoffset_mid);
      gld_CalculateWallV(&wall, seg, seg->linedef->flags & ML_DONTPEGBOTTOM, lineheight,
                         seg->sidedef->rowoffset_mid);
      gld_AddDrawWallItem(GLDIT_WALL, &wall);
    }
  }
  else /* twosided */
  {
    sector_t *fs, *bs;
    int toptexture, midtexture, bottomtexture;
    fixed_t floor_height,ceiling_height;
    fixed_t max_floor, min_floor;
    fixed_t max_ceiling, min_ceiling;
    //fixed_t max_floor_tex, min_ceiling_tex;

    backsector=R_FakeFlat(seg->backsector, &btempsec, NULL, NULL, NULL, NULL, true); // for boom effects
    if (!backsector)
      return;

    if (frontsector->floorheight > backsector->floorheight)
    {
      max_floor = frontsector->floorheight;
      min_floor = backsector->floorheight;
    }
    else
    {
      max_floor = backsector->floorheight;
      min_floor = frontsector->floorheight;
    }

    if (frontsector->ceilingheight > backsector->ceilingheight)
    {
      max_ceiling = frontsector->ceilingheight;
      min_ceiling = backsector->ceilingheight;
    }
    else
    {
      max_ceiling = backsector->ceilingheight;
      min_ceiling = frontsector->ceilingheight;
    }

    if (backseg)
    {
      fs = backsector;
      bs = frontsector;
    }
    else
    {
      fs = frontsector;
      bs = backsector;
    }

    toptexture = texturetranslation[seg->sidedef->toptexture];
    midtexture = texturetranslation[seg->sidedef->midtexture];
    bottomtexture = texturetranslation[seg->sidedef->bottomtexture];

    /* toptexture */
    ceiling_height=frontsector->ceilingheight;
    floor_height=backsector->ceilingheight;
    wall.light = gld_CalcLightLevel(R_TopLightLevel(seg->sidedef, base_lightlevel));
    wall.xscale = (float) seg->sidedef->scalex_top / FRACUNIT;
    wall.yscale = (float) seg->sidedef->scaley_top / FRACUNIT;
    if (frontsector->ceilingpic==skyflatnum)// || backsector->ceilingpic==skyflatnum)
    {
      wall.ytop= MAXCOORD*2;
      if (
          // e6y
          // There is no more HOM in the starting area on Memento Mori map29 and on map30.
          // Old code:
          // (backsector->ceilingheight==backsector->floorheight) &&
          // (backsector->ceilingpic==skyflatnum)
          (backsector->ceilingpic==skyflatnum) &&
          (backsector->ceilingheight<=backsector->floorheight)
         )
      {
        fixed_t specific_rowoffset;

        specific_rowoffset = seg->sidedef->rowoffset + seg->sidedef->rowoffset_top;

        // e6y
        // There is no more visual glitches with sky on Icarus map14 sector 187
        // Old code: wall.ybottom=(float)backsector->floorheight/MAP_SCALE;
        wall.ybottom=((float)(backsector->floorheight +
          (specific_rowoffset > 0 ? specific_rowoffset : 0)))/MAP_SCALE;
        gld_AddSkyTexture(&wall, frontsector->ceilingsky, backsector->ceilingsky, frontsector, SKY_CEILING);
      }
      else
      {
        if (bs->ceilingpic == skyflatnum && fs->ceilingpic != skyflatnum &&
          toptexture == NO_TEXTURE && midtexture == NO_TEXTURE)
        {
          wall.ybottom=(float)min_ceiling/MAP_SCALE;
          if (bs->ceilingheight < fs->floorheight)
          {
            fix_sky_bleed = true;
          }
          gld_AddSkyTexture(&wall, frontsector->ceilingsky, backsector->ceilingsky, frontsector, SKY_CEILING);
        }
        else
        {
          if (((backsector->ceilingpic != skyflatnum && toptexture != NO_TEXTURE) && midtexture == NO_TEXTURE) ||
            backsector->ceilingpic != skyflatnum ||
            backsector->ceilingheight <= frontsector->floorheight)
          {
            if (frontsector->ceilingpic == skyflatnum && frontsector->ceilingheight < backsector->floorheight)
            {
              wall.ybottom=(float)min_ceiling/MAP_SCALE;
              fix_sky_bleed = true;
            }
            else
            {
              wall.ybottom=(float)max_ceiling/MAP_SCALE;
            }
            gld_AddSkyTexture(&wall, frontsector->ceilingsky, backsector->ceilingsky, frontsector, SKY_CEILING);
          }
        }
      }
    }
    if (floor_height<ceiling_height)
    {
      if (!((frontsector->ceilingpic==skyflatnum) && (backsector->ceilingpic==skyflatnum)))
      {
        temptex=gld_RegisterTexture(toptexture, true, false, true, false);
        if (!temptex && gl_use_stencil && backsector &&
          !(seg->linedef->r_flags & RF_ISOLATED) &&
          /*frontsector->ceilingpic != skyflatnum && */backsector->ceilingpic != skyflatnum &&
          !(backsector->flags & NULL_SECTOR) &&
          backsector->floorheight < backsector->ceilingheight)
        {
          wall.ytop=((float)(ceiling_height)/(float)MAP_SCALE);
          wall.ybottom=((float)(floor_height)/(float)MAP_SCALE);
          if (wall.ybottom >= zCamera)
          {
            wall.flag=GLDWF_TOPFLUD;
            temptex=gld_RegisterFlat(P_FlatIndexFromLump(seg->backsector->ceilingpic), true, true);
            if (temptex)
            {
              wall.gltexture=temptex;
              gld_AddDrawWallItem(GLDIT_FWALL, &wall);
            }
          }
        }
        else
        if (temptex)
        {
          wall.gltexture=temptex;
          wall.flag = GLDWF_TOP;
          gld_CalculateWallY(&wall, &lineheight, floor_height, ceiling_height);
          gld_CalculateWallU(&wall, seg, backseg, linelength, seg->sidedef->textureoffset_top);
          gld_CalculateWallV(&wall, seg, !(seg->linedef->flags & ML_DONTPEGTOP), lineheight,
                             seg->sidedef->rowoffset_top);
          gld_AddDrawWallItem(GLDIT_WALL, &wall);
        }
      }
    }

    /* midtexture */
    //e6y
    if (!raven && comp[comp_maskedanim])
      temptex=gld_RegisterTexture(seg->sidedef->midtexture, true, false, true, false);
    else
      // e6y
      // Animated middle textures with a zero index should be forced
      // See spacelab.wad (http://www.doomworld.com/idgames/index.php?id=6826)
      temptex=gld_RegisterTexture(midtexture, true, true, true, false);

    if (temptex && seg->sidedef->midtexture != NO_TEXTURE && backsector->ceilingheight>frontsector->floorheight)
    {
      int top, bottom;
      fixed_t scaled_texheight;
      fixed_t scaled_rowoffset;
      dboolean wrapmidtex;

      wall.light = gld_CalcLightLevel(R_MidLightLevel(seg->sidedef, base_lightlevel));
      wall.xscale = (float) seg->sidedef->scalex_mid / FRACUNIT;
      wall.yscale = (float) seg->sidedef->scaley_mid / FRACUNIT;
      wall.gltexture=temptex;

      scaled_texheight = (fixed_t) ((wall.gltexture->realtexheight << FRACBITS) / wall.yscale);
      scaled_rowoffset = (fixed_t) ((seg->sidedef->rowoffset + seg->sidedef->rowoffset_mid) / wall.yscale);

      wrapmidtex = seg->sidedef->flags & SF_WRAPMIDTEX || seg->linedef->flags & ML_WRAPMIDTEX;

      if (wrapmidtex)
      {
        fixed_t real_ceiling_height;

        floor_height = MAX(seg->frontsector->floorheight, seg->backsector->floorheight);
        real_ceiling_height = MIN(seg->frontsector->ceilingheight, seg->backsector->ceilingheight);

        if (seg->linedef->flags & ML_DONTPEGBOTTOM)
        {
          ceiling_height = floor_height + scaled_rowoffset;
        }
        else
        {
          ceiling_height = real_ceiling_height + scaled_rowoffset;
        }

        while (ceiling_height < real_ceiling_height)
          ceiling_height += scaled_texheight;
      }
      else
      {
        if (seg->linedef->flags & ML_DONTPEGBOTTOM)
        {
          floor_height = MAX(seg->frontsector->floorheight, seg->backsector->floorheight) +
                         scaled_rowoffset;
          ceiling_height = floor_height + scaled_texheight;
        }
        else
        {
          ceiling_height = MIN(seg->frontsector->ceilingheight, seg->backsector->ceilingheight) +
                           scaled_rowoffset;
          floor_height = ceiling_height - scaled_texheight;
        }
      }

      // Depending on missing textures and possible plane intersections
      // decide which planes to use for the polygon
      if (seg->frontsector != seg->backsector ||
        seg->frontsector->heightsec != -1)
      {
        sector_t *f, *b;

        f = (seg->frontsector->heightsec == -1 ? seg->frontsector : &ftempsec);
        b = (seg->backsector->heightsec == -1 ? seg->backsector : &btempsec);

        // Set up the top
        if (frontsector->ceilingpic != skyflatnum ||
            backsector->ceilingpic != skyflatnum)
        {
          if (toptexture == NO_TEXTURE)
            // texture is missing - use the higher plane
            top = MAX(f->ceilingheight, b->ceilingheight);
          else
            top = MIN(f->ceilingheight, b->ceilingheight);
        }
        else
          top = ceiling_height;

        // Set up the bottom
        if (frontsector->floorpic != skyflatnum ||
            backsector->floorpic != skyflatnum ||
            frontsector->floorheight != backsector->floorheight)
        {
          if (seg->sidedef->bottomtexture == NO_TEXTURE)
            // texture is missing - use the lower plane
            bottom = MIN(f->floorheight, b->floorheight);
          else
            // normal case - use the higher plane
            bottom = MAX(f->floorheight, b->floorheight);
        }
        else
        {
          bottom = floor_height;
        }

        //let's clip away some unnecessary parts of the polygon
        if (ceiling_height < top)
          top = ceiling_height;
        if (floor_height > bottom)
          bottom = floor_height;
      }
      else
      {
        // both sides of the line are in the same sector
        top = ceiling_height;
        bottom = floor_height;
      }

      if (top <= bottom)
        goto bottomtexture;

      wall.ytop = (float)top/(float)MAP_SCALE;
      wall.ybottom = (float)bottom/(float)MAP_SCALE;

      if (!wrapmidtex)
        wall.flag = GLDWF_M2S;

      gld_CalculateWallU(&wall, seg, backseg, linelength, seg->sidedef->textureoffset_mid);

      wall.vt = (float) (-top + ceiling_height) / (float) scaled_texheight;
      wall.vb = (float) (-bottom + ceiling_height) / (float) scaled_texheight;

      wall.alpha = seg->linedef->alpha;
      gld_AddDrawWallItem((wall.alpha == 1.0f ? GLDIT_MWALL : GLDIT_TWALL), &wall);
      wall.alpha = 1.0f;
    }
bottomtexture:
    /* bottomtexture */
    ceiling_height=backsector->floorheight;
    floor_height=frontsector->floorheight;
    wall.light = gld_CalcLightLevel(R_BottomLightLevel(seg->sidedef, base_lightlevel));
    wall.xscale = (float) seg->sidedef->scalex_bottom / FRACUNIT;
    wall.yscale = (float) seg->sidedef->scaley_bottom / FRACUNIT;
    if (frontsector->floorpic==skyflatnum)
    {
      wall.ybottom=-MAXCOORD*2;
      if (
          (backsector->ceilingheight==backsector->floorheight) &&
          (backsector->floorpic==skyflatnum) &&
          (bottomtexture == NO_TEXTURE)
         )
      {
        wall.ytop=(float)backsector->floorheight/MAP_SCALE;
        gld_AddSkyTexture(&wall, frontsector->floorsky, backsector->floorsky, frontsector, SKY_FLOOR);
      }
      else
      {
        if (bottomtexture == NO_TEXTURE && midtexture == NO_TEXTURE)
        {
          wall.ytop=(float)max_floor/MAP_SCALE;
          gld_AddSkyTexture(&wall, frontsector->floorsky, backsector->floorsky, frontsector, SKY_CEILING);
        }
        else
        {
          if ((bottomtexture != NO_TEXTURE && midtexture == NO_TEXTURE) ||
            backsector->floorpic != skyflatnum ||
            backsector->floorheight >= frontsector->ceilingheight)
          {
            wall.ytop=(float)min_floor/MAP_SCALE;
            gld_AddSkyTexture(&wall, frontsector->floorsky, backsector->floorsky, frontsector, SKY_FLOOR);
          }
        }
      }
    }
    if (floor_height<ceiling_height)
    {
      temptex=gld_RegisterTexture(bottomtexture, true, false, true, false);
      if (!temptex && gl_use_stencil && backsector &&
        !(seg->linedef->r_flags & RF_ISOLATED) &&
        /*frontsector->floorpic != skyflatnum && */backsector->floorpic != skyflatnum &&
        !(backsector->flags & NULL_SECTOR) &&
        backsector->floorheight < backsector->ceilingheight)
      {
        wall.ytop=((float)(ceiling_height)/(float)MAP_SCALE);
        wall.ybottom=((float)(floor_height)/(float)MAP_SCALE);
        if (wall.ytop <= zCamera)
        {
          wall.flag = GLDWF_BOTFLUD;
          temptex=gld_RegisterFlat(P_FlatIndexFromLump(seg->backsector->floorpic), true, true);
          if (temptex)
          {
            wall.gltexture=temptex;
            gld_AddDrawWallItem(GLDIT_FWALL, &wall);
          }
        }
      }
      else
      if (temptex)
      {
        fixed_t rowoffset = seg->sidedef->rowoffset;
        fixed_t specific_rowoffset;
        wall.gltexture=temptex;
        wall.flag = GLDWF_BOT;
        if (fix_sky_bleed)
        {
          ceiling_height = MIN(frontsector->ceilingheight, backsector->ceilingheight);
          seg->sidedef->rowoffset += (MAX(frontsector->floorheight, backsector->floorheight) - min_ceiling);
        }

        specific_rowoffset = seg->sidedef->rowoffset_bottom;
        if (seg->linedef->flags & ML_DONTPEGBOTTOM)
          specific_rowoffset += frontsector->ceilingheight - floor_height;

        if (ceiling_height > backsector->ceilingheight)
        {
          if (!(seg->linedef->flags & ML_DONTPEGBOTTOM))
            specific_rowoffset -= backsector->ceilingheight - ceiling_height;
          ceiling_height = backsector->ceilingheight;
        }

        gld_CalculateWallY(&wall, &lineheight, floor_height, ceiling_height);
        gld_CalculateWallU(&wall, seg, backseg, linelength, seg->sidedef->textureoffset_bottom);
        gld_CalculateWallV(&wall, seg, seg->linedef->flags & ML_DONTPEGBOTTOM, lineheight,
                           specific_rowoffset);
        gld_AddDrawWallItem(GLDIT_WALL, &wall);
        seg->sidedef->rowoffset = rowoffset;
      }
    }
  }
}

/*****************
 *               *
 * Flats         *
 *               *
 *****************/

static void gld_DrawFlat(GLFlat *flat)
{
  int loopnum; // current loop number
  GLLoopDef *currentloop; // the current loop
  int has_offset;
  unsigned int flags = 0;

  dsda_RecordVisPlane();

  // ID24 per-sector colormaps
  gld_SetTintColormap(flat->tint);

  has_offset = (flat->flags & GLFLAT_HAVE_TRANSFORM);

  if (flat->flags & GLFLAT_SWIRL)
    gld_BindSwirlFlat(flat->gltexture, false, flags);
  else
    gld_BindFlat(flat->gltexture, flags);

  gld_StaticLightAlpha(flat->light, flat->alpha);

  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glTranslatef(0.0f,flat->z,0.0f);

  if (has_offset)
  {
    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glScalef(flat->xscale, flat->yscale, 1.f);
    glTranslatef(flat->uoffs, flat->voffs, 0.f);
    glRotatef(-flat->rotation, 0.f, 0.f, 1.f);
  }

  if (flat->sectornum>=0)
  {
    // go through all loops of this sector
    for (loopnum=0; loopnum<sectorloops[flat->sectornum].loopcount; loopnum++)
    {
      // set the current loop
      currentloop=&sectorloops[flat->sectornum].loops[loopnum];
      glDrawArrays(currentloop->mode,currentloop->vertexindex,currentloop->vertexcount);
    }
  }

  if (has_offset)
  {
    glPopMatrix();
  }

  glMatrixMode(GL_MODELVIEW);
  glPopMatrix();
}

// gld_AddFlat
//
// This draws on flat for the sector "num"
// The ceiling boolean indicates if the flat is a floor(false) or a ceiling(true)

static void gld_AddFlat(int sectornum, dboolean ceiling, visplane_t *plane)
{
  sector_t *sector; // the sector we want to draw
  sector_t tempsec; // needed for R_FakeFlat
  int floorlightlevel;      // killough 3/16/98: set floor lightlevel
  int ceilinglightlevel;    // killough 4/11/98
  GLFlat flat;

  // Swirling flats
  dboolean swirling_flat;
  int gl_flat_index;
  
  if (sectornum<0)
    return;
  flat.sectornum=sectornum;
  sector=&sectors[sectornum]; // get the sector
  sector=R_FakeFlat(sector, &tempsec, &floorlightlevel, &ceilinglightlevel, NULL, NULL, false); // for boom effects
  flat.tint = plane->tint; // get tint from plane, and not fake floor
  flat.flags = (ceiling ? GLFLAT_CEILING : 0);

  if (plane->picnum & PL_SKYFLAT || plane->picnum == skyflatnum) // don't draw if sky
    return;

  // Enhanced Light Amp - Allow dark areas to be seen
  if(nyan_liteamp && (plane->lightlevel <= 64))
    plane->lightlevel = 64;
    
  swirling_flat = P_IsSwirlingFlat(plane->picnum);
  gl_flat_index = swirling_flat ? P_FlatIndexFromLump(plane->picnum) : flattranslation[plane->picnum];

  if (!ceiling) // if it is a floor ...
  {
    // get the texture. flattranslation is maintained by doom and
    // contains the number of the current animation frame
    flat.gltexture=gld_RegisterFlat(gl_flat_index, true, true);
    if (!flat.gltexture)
      return;

    // get the lightlevel from floorlightlevel
    flat.light=gld_CalcLightLevel(plane->lightlevel+gld_GetGunFlashLight());
    // calculate texture offsets
    if (sector->floor_xoffs | sector->floor_yoffs)
    {
      flat.flags |= GLFLAT_HAVE_TRANSFORM;
      flat.uoffs=(float)sector->floor_xoffs/(float)(FRACUNIT*64);
      flat.voffs=(float)sector->floor_yoffs/(float)(FRACUNIT*64);
    }
    else
    {
      flat.uoffs=0.0f;
      flat.voffs=0.0f;

      if (map_format.hexen)
      {
        int scrollOffset = leveltime >> 1 & 63;

        switch (plane->special)
        {                       // Handle scrolling flats
          case 201:
          case 202:
          case 203:          // Scroll_North_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) (scrollOffset << (plane->special - 201) & 63) / 64;
            break;
          case 204:
          case 205:
          case 206:          // Scroll_East_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.uoffs = (float) ((63 - scrollOffset) << (plane->special - 204) & 63) / 64;
            break;
          case 207:
          case 208:
          case 209:          // Scroll_South_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) ((63 - scrollOffset) << (plane->special - 207) & 63) / 64;
            break;
          case 210:
          case 211:
          case 212:          // Scroll_West_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.uoffs = (float) (scrollOffset << (plane->special - 210) & 63) / 64;
            break;
          case 213:
          case 214:
          case 215:          // Scroll_NorthWest_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) (scrollOffset << (plane->special - 213) & 63) / 64;
            flat.uoffs = (float) (scrollOffset << (plane->special - 213) & 63) / 64;
            break;
          case 216:
          case 217:
          case 218:          // Scroll_NorthEast_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) (scrollOffset << (plane->special - 216) & 63) / 64;
            flat.uoffs = (float) ((63 - scrollOffset) << (plane->special - 216) & 63) / 64;
            break;
          case 219:
          case 220:
          case 221:          // Scroll_SouthEast_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) ((63 - scrollOffset) << (plane->special - 219) & 63) / 64;
            flat.uoffs = (float) ((63 - scrollOffset) << (plane->special - 219) & 63) / 64;
            break;
          case 222:
          case 223:
          case 224:          // Scroll_SouthWest_xxx
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.voffs = (float) ((63 - scrollOffset) << (plane->special - 222) & 63) / 64;
            flat.uoffs = (float) (scrollOffset << (plane->special - 222) & 63) / 64;
            break;
          default:
            break;
        }
      }
      else if (heretic)
      {
        switch (plane->special)
        {
          case 20:
          case 21:
          case 22:
          case 23:
          case 24:           // Scroll_East
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.uoffs = (float) ((63 - ((leveltime >> 1) & 63)) << (plane->special - 20) & 63) / 64;
            break;
          case 4:            // Scroll_EastLavaDamage
            flat.flags |= GLFLAT_HAVE_TRANSFORM;
            flat.uoffs = (float) (((63 - ((leveltime >> 1) & 63)) << 3) & 63) / 64;
            break;
        }
      }
    }
  }
  else // if it is a ceiling ...
  {
    // get the texture. flattranslation is maintained by doom and
    // contains the number of the current animation frame
    flat.gltexture=gld_RegisterFlat(gl_flat_index, true, true);
    if (!flat.gltexture)
      return;

    // get the lightlevel from ceilinglightlevel
    flat.light=gld_CalcLightLevel(plane->lightlevel+gld_GetGunFlashLight());
    // calculate texture offsets
    if (sector->ceiling_xoffs | sector->ceiling_yoffs)
    {
      flat.flags |= GLFLAT_HAVE_TRANSFORM;
      flat.uoffs=(float)sector->ceiling_xoffs/(float)(FRACUNIT*64);
      flat.voffs=(float)sector->ceiling_yoffs/(float)(FRACUNIT*64);
    }
    else
    {
      flat.uoffs=0.0f;
      flat.voffs=0.0f;
    }
  }

  // get height from plane
  flat.z=(float)plane->height/MAP_SCALE;

  if (plane->rotation)
  {
    flat.flags |= GLFLAT_HAVE_TRANSFORM;
    flat.rotation = ((float) plane->rotation / ANG45) * 45;
  }
  else
  {
    flat.rotation = 0;
  }

  if (plane->xscale != FRACUNIT || plane->yscale != FRACUNIT)
  {
    flat.flags |= GLFLAT_HAVE_TRANSFORM;
    flat.xscale = (float) plane->xscale / FRACUNIT;
    flat.yscale = (float) plane->yscale / FRACUNIT;
  }
  else
  {
    flat.xscale = 1.f;
    flat.yscale = 1.f;
  }

  if (swirling_flat)
  {
    flat.flags |= GLFLAT_SWIRL;
  }

  flat.alpha = 1.0;

  gld_AddDrawItem(((flat.flags & GLFLAT_CEILING) ? GLDIT_CEILING : GLDIT_FLOOR), &flat);
}

void gld_AddPlane(int subsectornum, visplane_t *floor, visplane_t *ceiling)
{
  subsector_t *subsector;

  subsector = &subsectors[subsectornum];
  if (!subsector)
    return;

  // render the floor
  if (floor && floor->height < viewz)
    gld_AddFlat(subsector->sector->iSectorID, false, floor);
  // render the ceiling
  if (ceiling && ceiling->height > viewz)
    gld_AddFlat(subsector->sector->iSectorID, true, ceiling);
}

/*****************
 *               *
 * Sprites       *
 *               *
 *****************/

static void gld_DrawSprite(GLSprite *sprite)
{
  GLint blend_src, blend_dst;
  int restore = 0;

  dsda_RecordVisSprite();

  // ID24 per-sector colormaps
  gld_SetTintColormap(sprite->tint);

  gld_BindPatch(sprite->gltexture,sprite->cm);

  if (!(sprite->flags & MF_NO_DEPTH_TEST))
  {
    if(sprite->flags & g_mf_shadow_fuzz)
    {
      // Fuzz has less aliasing if ratio is an integer
      float ratio = (float)floor((SCREENWIDTH > SCREENHEIGHT ? SCREENHEIGHT : SCREENWIDTH) / 200.0);
      glGetIntegerv(GL_BLEND_SRC, &blend_src);
      glGetIntegerv(GL_BLEND_DST, &blend_dst);
      restore = 1;
      gld_StartFuzz(sprite->id, ratio);
    }
    else
    {
      if (sprite->alpha != 1.f)
        gld_StaticLightAlpha(sprite->light, sprite->alpha);
      else
        gld_StaticLight(sprite->light);
    }
  }

  if (!(sprite->flags & (MF_SOLID | MF_SPAWNCEILING)))
  {
    float x1, x2, x3, x4, z1, z2, z3, z4;
    float y1, y2, cy, ycenter, y1c, y2c;
    float y1z2_y, y2z2_y;

    ycenter = (float)fabs(sprite->y1 - sprite->y2) * 0.5f;
    y1c = sprite->y1 - ycenter;
    y2c = sprite->y2 - ycenter;
    cy = sprite->y + ycenter;

    y1z2_y = -(y1c * sin_paperitems_pitch);
    y2z2_y = -(y2c * sin_paperitems_pitch);

    x1 = +(sprite->x1 * cos_inv_yaw - y1z2_y * sin_inv_yaw) + sprite->x;
    x2 = +(sprite->x2 * cos_inv_yaw - y1z2_y * sin_inv_yaw) + sprite->x;
    x3 = +(sprite->x1 * cos_inv_yaw - y2z2_y * sin_inv_yaw) + sprite->x;
    x4 = +(sprite->x2 * cos_inv_yaw - y2z2_y * sin_inv_yaw) + sprite->x;

    y1 = +(y1c * cos_paperitems_pitch) + cy;
    y2 = +(y2c * cos_paperitems_pitch) + cy;

    z1 = -(sprite->x1 * sin_inv_yaw + y1z2_y * cos_inv_yaw) + sprite->z;
    z2 = -(sprite->x2 * sin_inv_yaw + y1z2_y * cos_inv_yaw) + sprite->z;
    z3 = -(sprite->x1 * sin_inv_yaw + y2z2_y * cos_inv_yaw) + sprite->z;
    z4 = -(sprite->x2 * sin_inv_yaw + y2z2_y * cos_inv_yaw) + sprite->z;

    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(sprite->ul, sprite->vt); glVertex3f(x1, y1, z1);
    glTexCoord2f(sprite->ur, sprite->vt); glVertex3f(x2, y1, z2);
    glTexCoord2f(sprite->ul, sprite->vb); glVertex3f(x3, y2, z3);
    glTexCoord2f(sprite->ur, sprite->vb); glVertex3f(x4, y2, z4);
    glEnd();
  }
  else
  {
    float x1, x2, y1, y2, z1, z2;

    x1 = +(sprite->x1 * cos_inv_yaw) + sprite->x;
    x2 = +(sprite->x2 * cos_inv_yaw) + sprite->x;

    y1 = sprite->y + sprite->y1;
    y2 = sprite->y + sprite->y2;

    z2 = -(sprite->x1 * sin_inv_yaw) + sprite->z;
    z1 = -(sprite->x2 * sin_inv_yaw) + sprite->z;

    glBegin(GL_TRIANGLE_STRIP);
    glTexCoord2f(sprite->ul, sprite->vt); glVertex3f(x1, y1, z2);
    glTexCoord2f(sprite->ur, sprite->vt); glVertex3f(x2, y1, z1);
    glTexCoord2f(sprite->ul, sprite->vb); glVertex3f(x1, y2, z2);
    glTexCoord2f(sprite->ur, sprite->vb); glVertex3f(x2, y2, z1);
    glEnd();
  }

  if (restore)
  {
    glBlendFunc(blend_src, blend_dst);
    gld_EndFuzz();
  }
}

static void gld_AddHealthBar(mobj_t* thing, GLSprite *sprite)
{
  if (((thing->flags & (MF_COUNTKILL | MF_CORPSE)) == MF_COUNTKILL) && (thing->health > 0))
  {
    GLHealthBar hbar;
    int health_percent = thing->health * 100 / P_MobjSpawnHealth(thing);

    hbar.color = health_bar_null;
    if (health_percent <= 50)
      hbar.color = health_bar_red;
    else if (health_percent <= 99)
      hbar.color = health_bar_yellow;

    if (hbar.color != health_bar_null)
    {
      float sx2 = (float)thing->radius / 2.0f / MAP_SCALE;
      float sx1 = sx2 - (float)health_percent * (float)thing->radius / 100.0f / MAP_SCALE;
      float sx3 = -sx2;

      hbar.x1 = +(sx1 * cos_inv_yaw) + sprite->x;
      hbar.x2 = +(sx2 * cos_inv_yaw) + sprite->x;
      hbar.x3 = +(sx3 * cos_inv_yaw) + sprite->x;

      hbar.z1 = -(sx1 * sin_inv_yaw) + sprite->z;
      hbar.z2 = -(sx2 * sin_inv_yaw) + sprite->z;
      hbar.z3 = -(sx3 * sin_inv_yaw) + sprite->z;

      hbar.y = sprite->y + sprite->y1 + 2.0f / MAP_COEFF;

      gld_AddDrawItem(GLDIT_HBAR, &hbar);
    }
  }
}

static GLfloat health_bar_rgb[3][3] = {
  [health_bar_null]   = { 0.0f, 0.0f, 0.0f },
  [health_bar_red]    = { 1.0f, 0.0f, 0.0f },
  [health_bar_yellow] = { 1.0f, 1.0f, 0.0f },
};

static void gld_DrawHealthBars(void)
{
  int i, count;
  int color = health_bar_null;

  count = gld_drawinfo.num_items[GLDIT_HBAR];
  if (count > 0)
  {
    gld_EnableTexture2D(GL_TEXTURE0_ARB, false);

    glBegin(GL_LINES);
    for (i = count - 1; i >= 0; i--)
    {
      GLHealthBar *hbar = gld_drawinfo.items[GLDIT_HBAR][i].item.hbar;
      if (hbar->color != color)
      {
        color = hbar->color;
        glColor4f(health_bar_rgb[color][0],
                  health_bar_rgb[color][1],
                  health_bar_rgb[color][2], 1.0f);
      }

      glVertex3f(hbar->x1, hbar->y, hbar->z1);
      glVertex3f(hbar->x2, hbar->y, hbar->z2);
    }
    glEnd();

    glColor4f(0.5f, 0.5f, 0.5f, 1.0f);
    glBegin(GL_LINES);
    for (i = count - 1; i >= 0; i--)
    {
      GLHealthBar *hbar = gld_drawinfo.items[GLDIT_HBAR][i].item.hbar;

      glVertex3f(hbar->x1, hbar->y, hbar->z1);
      glVertex3f(hbar->x3, hbar->y, hbar->z3);
    }
    glEnd();

    gld_EnableTexture2D(GL_TEXTURE0_ARB, true);
  }
}

void gld_ProjectSprite(mobj_t* thing, int lightlevel)
{
  // Stupid C trick to get alignment without C11 alignof
  static const size_t align = offsetof(struct { char a; mobj_t m; }, m);
  dboolean first_person;
  fixed_t   tx;
  spritedef_t   *sprdef;
  spriteframe_t *sprframe;
  int       lump;
  dboolean   flip;
  int heightsec;      // killough 3/27/98

  // transform the origin point
  //e6y
  fixed_t tr_x, tr_y;
  fixed_t fx, fy, fz;
  fixed_t gxt, gyt;
  fixed_t tz;

  GLSprite sprite;
  const rpatch_t* patch;

  int frustum_culling = HaveMouseLook();
  int mlook = HaveMouseLook() || (render_fov > FOV90);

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

  gxt = FixedMul(tr_x, viewcos);
  gyt = -FixedMul(tr_y, viewsin);

  tz = gxt - gyt;

  // thing is behind view plane?
  if (tz < r_near_clip_plane)
    return;

  gxt = -FixedMul(tr_x, viewsin);
  gyt = FixedMul(tr_y, viewcos);
  tx = -(gyt + gxt);

  //e6y
  if (mlook)
  {
    if (tz >= MINZ && (D_abs(tx) >> 5) > tz)
      return;
  }
  else
  {
    // too far off the side?
    if (D_abs(tx) > ((int64_t) tz << 2))
      return;
  }

  // decide which patch to use for sprite relative to player
#ifdef RANGECHECK
  if ((unsigned) thing->sprite >= (unsigned)num_sprites)
    I_Error ("R_ProjectSprite: Invalid sprite number %i", thing->sprite);
#endif

  sprdef = &sprites[thing->sprite];

#ifdef RANGECHECK
  if ((thing->frame&FF_FRAMEMASK) >= sprdef->numframes)
    I_Error ("R_ProjectSprite: Invalid sprite frame %i : %i", thing->sprite, thing->frame);
#endif

  if (!sprdef->spriteframes)
    I_Error("R_ProjectSprite: Missing spriteframes %i : %i", thing->sprite, thing->frame);

  sprframe = &sprdef->spriteframes[thing->frame & FF_FRAMEMASK];

  if (sprframe->rotate)
  {
    // choose a different rotation based on player view
    angle_t rot;
    angle_t ang = R_PointToAngle2(viewx, viewy, fx, fy);
    angle_t frame_ang = dsda_FlipLevels() ? (thing->angle - ang) : (ang - thing->angle);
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
    flip = sprframe->flip[rot];
  }
  else
  {
    // use single rotation for all views
    lump = sprframe->lump[0];
    flip = sprframe->flip[0];
  }
  lump += firstspritelump;

  patch = R_PatchByNum(lump);
  thing->patch_width = patch->width;

  // [crispy] randomly flip corpse, blood and death animation sprites
  if (dsda_AllowMirroredCorpses() &&
      (thing->flags_extra & MFX_MIRROREDCORPSE) &&
      !(thing->flags & (MF_SHOOTABLE | MF_SPECIAL)) &&
      (thing->intflags & MIF_FLIP))
  {
    flip = !flip;
  }

  if (dsda_FlipLevels() && SceneInTexture)
    flip = !flip;

  // killough 4/9/98: clip things which are out of view due to height
  if(!mlook)
  {
    int x1, x2;
    fixed_t xscale = FixedDiv(projection, tz);
    /* calculate edges of the shape
    * cph 2003/08/1 - fraggle points out that this offset must be flipped
    * if the sprite is flipped; e.g. FreeDoom imp is messed up by this. */
    if (flip)
      tx -= (patch->width - patch->leftoffset) << FRACBITS;
    else
      tx -= patch->leftoffset << FRACBITS;

    x1 = (centerxfrac + FixedMul(tx, xscale)) >> FRACBITS;
    tx += patch->width << FRACBITS;
    x2 = ((centerxfrac + FixedMul (tx, xscale) - FRACUNIT/2) >> FRACBITS);

    // off the side?
    if (x1 > viewwidth || x2 < 0)
      return;
  }

  // killough 3/27/98: exclude things totally separated
  // from the viewer, by either water or fake ceilings
  // killough 4/11/98: improve sprite clipping for underwater/fake ceilings

  heightsec = thing->subsector->sector->heightsec;
  if (heightsec != -1)   // only clip things which are in special sectors
  {
    int phs = viewplayer->mo->subsector->sector->heightsec;
    fixed_t gzt = fz + (patch->topoffset << FRACBITS);
    if (phs != -1 && viewz < sectors[phs].floorheight ?
        fz >= sectors[heightsec].floorheight :
        gzt < sectors[heightsec].floorheight)
      return;
    if (phs != -1 && viewz > sectors[phs].ceilingheight ?
        gzt < sectors[heightsec].ceilingheight && viewz >= sectors[heightsec].ceilingheight :
        fz >= sectors[heightsec].ceilingheight)
      return;
  }

  // e6y
  // Don't draw the viewed player in first person
  first_person = !P_WalkCameraDetached() && !R_ChasecamOn();

  if (thing == players[displayplayer].mo && first_person)
    return;

  sprite.x =-(float)fx / MAP_SCALE;
  sprite.y = (float)fz / MAP_SCALE;
  sprite.z = (float)fy / MAP_SCALE;

  if (flip)
  {
    sprite.x1 = -(float)patch->leftoffset / MAP_COEFF;
    sprite.x2 = (float)(patch->width - patch->leftoffset) / MAP_COEFF;
  }
  else
  {
    sprite.x2 = (float)patch->leftoffset / MAP_COEFF;
    sprite.x1 = sprite.x2 - ((float)patch->width / MAP_COEFF);
  }
  sprite.y1 = (float)patch->topoffset / MAP_COEFF;
  sprite.y2 = sprite.y1 - ((float)patch->height / MAP_COEFF);

  // e6y
  // if the sprite is below the floor, and it's not a hanger/floater/missile,
  // and it's not a fully dead corpse, move it up
  if (
    sprite.y2 < 0 &&
    sprite.y2 >= -gl_spriteclip_threshold_f &&
    !(thing->flags & (MF_SPAWNCEILING|MF_FLOAT|MF_MISSILE|MF_NOGRAVITY)) &&
    !(thing->flags & MF_CORPSE && thing->tics == -1)
  )
  {
    sprite.y1 -= sprite.y2;
    sprite.y2 = 0.0f;
  }

  if (frustum_culling)
  {
    if (!gld_SphereInFrustum(
      sprite.x + cos_inv_yaw * (sprite.x1 + sprite.x2) / 2.0f,
      sprite.y + (sprite.y1 + sprite.y2) / 2.0f,
      sprite.z - sin_inv_yaw * (sprite.x1 + sprite.x2) / 2.0f,
      //1.5 == sqrt(2) + small delta for MF_FOREGROUND
      (float)(MAX(patch->width, patch->height)) / MAP_COEFF / 2.0f * 1.5f))
    {
      return;
    }
  }

  sprite.scale = FixedDiv(projectiony, tz);;

  // ID24 per-sector colormaps
  {
    const sector_t *sec = thing->subsector->sector;

    sprite.tint = sec->floorlightsec == -1 ? sec->tint
                                           : sectors[sec->floorlightsec].tint;
  }

  if ((thing->frame & FF_FULLBRIGHT) || dsda_ShowAliveMonsters())
  {
    sprite.light = 1.0f;
  }
  else
  {
    // Enhanced Light Amp - Allow dark areas to be seen
    if(nyan_liteamp && (lightlevel <= 64))
      lightlevel = 64;

    sprite.light = gld_CalcLightLevel(lightlevel+gld_GetGunFlashLight());
  }
  if (thing->color)
    sprite.cm = thing->color;
  else
    sprite.cm = CR_LIMIT + (int)((thing->flags & MF_TRANSLATION) >> (MF_TRANSSHIFT));
  sprite.gltexture = gld_RegisterPatch(lump, sprite.cm, true, true);
  if (!sprite.gltexture)
    return;
  sprite.flags = thing->flags;

  if (thing->flags & MF_FOREGROUND)
    scene_has_overlapped_sprites = true;

  sprite.index = gl_spriteindex++;
  // ID for rendering uniqueness purposes, collisions are OK
  sprite.id = (int) ((uintptr_t) thing / align);
  sprite.xy = thing->x + (thing->y >> 16);
  sprite.fx = thing->x;
  sprite.fy = thing->y;

  sprite.vt = 0.0f;
  sprite.vb = sprite.gltexture->scaleyfac;
  if (flip)
  {
    sprite.ul = 0.0f;
    sprite.ur = sprite.gltexture->scalexfac;
  }
  else
  {
    sprite.ul = sprite.gltexture->scalexfac;
    sprite.ur = 0.0f;
  }

  if (thing->alpha != 1.f)
    sprite.alpha = thing->alpha;
  else if (sprite.flags & g_mf_translucent_reverse)
    sprite.alpha = gld_AltShadow()*0.01f;
  else if (sprite.flags & g_mf_translucent)
    sprite.alpha = gld_Shadow()*0.01f;
  else
    sprite.alpha = 1.f;

  //e6y: support for transparent sprites
  if (sprite.flags & MF_NO_DEPTH_TEST)
  {
    gld_AddDrawItem(GLDIT_ASPRITE, &sprite);
  }
  else if (sprite.alpha != 1.f || sprite.flags & (MF_SHADOW | MF_TRANSLUCENT))
  {
    gld_AddDrawItem(GLDIT_TSPRITE, &sprite);
    gld_ProcessThingShadow(thing);
  }
  else
  {
    gld_AddDrawItem(GLDIT_SPRITE, &sprite);
    gld_ProcessThingShadow(thing);
  }

  if (dsda_ShowHealthBars())
  {
    gld_AddHealthBar(thing, &sprite);
  }
}

/*****************
 *               *
 * Draw          *
 *               *
 *****************/

//e6y
void gld_ProcessWall(GLWall *wall)
{
  seg_t *seg = wall->seg;

  // The following code decides where to insert vertices in the left and right
  // sides of a wall polygon so that it precisely shares vertices with adjacent
  // ceilings/floors/walls.  This prevents gaps between polygons from the
  // T-junction problem.
  //
  // See: https://computergraphics.stackexchange.com/questions/1461/why-do-t-junctions-in-meshes-result-in-cracks
  wall->glseg->fracleft  = 0;
  wall->glseg->fracright = 0;

  gld_RecalcVertexHeights(seg->linedef->v1);
  gld_RecalcVertexHeights(seg->linedef->v2);

  gld_DrawWall(wall);
}

static int C_DECL dicmp_wall(const void *a, const void *b)
{
  GLTexture *tx1 = ((const GLDrawItem *)a)->item.wall->gltexture;
  GLTexture *tx2 = ((const GLDrawItem *)b)->item.wall->gltexture;
  return (int)(tx1 - tx2);
}
static int C_DECL dicmp_flat(const void *a, const void *b)
{
  GLTexture *tx1 = ((const GLDrawItem *)a)->item.flat->gltexture;
  GLTexture *tx2 = ((const GLDrawItem *)b)->item.flat->gltexture;
  return (int)(tx1 - tx2);
}
static int C_DECL dicmp_sprite(const void *a, const void *b)
{
  GLTexture *tx1 = ((const GLDrawItem *)a)->item.sprite->gltexture;
  GLTexture *tx2 = ((const GLDrawItem *)b)->item.sprite->gltexture;
  return (int)(tx1 - tx2);
}

static int C_DECL dicmp_sprite_scale(const void *a, const void *b)
{
  GLSprite *sprite1 = ((const GLDrawItem *)a)->item.sprite;
  GLSprite *sprite2 = ((const GLDrawItem *)b)->item.sprite;

  if (sprite1->scale != sprite2->scale)
  {
    return sprite2->scale - sprite1->scale;
  }
  else
  {
    return (int)(sprite1->gltexture - sprite2->gltexture);
  }
}

static void gld_DrawItemsSortByTexture(GLDrawItemType itemtype)
{
  typedef int(C_DECL *DICMP_ITEM)(const void *a, const void *b);

  static DICMP_ITEM itemfuncs[GLDIT_TYPES] = {
    0,
    dicmp_wall, dicmp_wall, dicmp_wall, dicmp_wall, dicmp_wall,
    dicmp_flat, dicmp_flat,
    dicmp_sprite, dicmp_sprite_scale, dicmp_sprite,
    0,
    0,
  };

  if (itemfuncs[itemtype] && gld_drawinfo.num_items[itemtype] > 1)
  {
    qsort(gld_drawinfo.items[itemtype], gld_drawinfo.num_items[itemtype],
      sizeof(gld_drawinfo.items[itemtype][0]), itemfuncs[itemtype]);
  }
}

static void gld_DrawItemsSortSprites(GLDrawItemType itemtype)
{
  static const float delta = 0.2f / MAP_COEFF;
  int i;

  if (scene_has_overlapped_sprites)
  {
    for (i = 0; i < gld_drawinfo.num_items[itemtype]; i++)
    {
      GLSprite *sprite = gld_drawinfo.items[itemtype][i].item.sprite;
      if (sprite->flags & MF_FOREGROUND)
      {
        sprite->index = gl_spriteindex;
        sprite->x -= delta * sin_inv_yaw;
        sprite->z -= delta * cos_inv_yaw;
      }
    }
  }

  gld_DrawItemsSortByTexture(itemtype);
}

//
// projected walls
//
void gld_DrawProjectedWalls(GLDrawItemType itemtype)
{
  int i;

  if (gl_use_stencil && gld_drawinfo.num_items[itemtype] > 0)
  {
    // Push bleeding floor/ceiling textures back a little in the z-buffer
    // so they don't interfere with overlapping mid textures.
    glPolygonOffset(1.0f, 128.0f);
    glEnable(GL_POLYGON_OFFSET_FILL);

    glEnable(GL_STENCIL_TEST);
    gld_DrawItemsSortByTexture(itemtype);
    for (i = gld_drawinfo.num_items[itemtype] - 1; i >= 0; i--)
    {
      GLWall *wall = gld_drawinfo.items[itemtype][i].item.wall;

      gld_ProcessWall(wall);
    }
    glDisable(GL_STENCIL_TEST);

    glPolygonOffset(0.0f, 0.0f);
    glDisable(GL_POLYGON_OFFSET_FILL);
  }
}

void gld_DrawScene(player_t *player)
{
  int i;

  glEnable(GL_ALPHA_TEST);

  glEnableClientState(GL_TEXTURE_COORD_ARRAY);
  glEnableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);

  if (gl_drawskys == skytype_skydome)
  {
    gld_DrawDomeSkyBox(0);                // Draw Normal Skybox
    if (DoubleSky) gld_DrawDomeSkyBox(1); // Draw Second Layer Skybox
  }

  if (gl_ext_arb_vertex_buffer_object)
  {
    GLEXT_glBindBufferARB(GL_ARRAY_BUFFER, flats_vbo_id);
  }
  glVertexPointer(3, GL_FLOAT, sizeof(flats_vbo[0]), flats_vbo_x);
  glTexCoordPointer(2, GL_FLOAT, sizeof(flats_vbo[0]), flats_vbo_u);

  glsl_PushMainShader();

  //
  // opaque stuff
  //

  glBlendFunc(GL_ONE, GL_ZERO);

  // solid geometry
  glDisable(GL_ALPHA_TEST);

  // enable backside removing
  glEnable(GL_CULL_FACE);

  // floors
  glCullFace(GL_FRONT);
  gld_DrawItemsSortByTexture(GLDIT_FLOOR);
  for (i = gld_drawinfo.num_items[GLDIT_FLOOR] - 1; i >= 0; i--)
  {
    gld_DrawFlat(gld_drawinfo.items[GLDIT_FLOOR][i].item.flat);
  }

  // ceilings
  glCullFace(GL_BACK);
  gld_DrawItemsSortByTexture(GLDIT_CEILING);
  for (i = gld_drawinfo.num_items[GLDIT_CEILING] - 1; i >= 0; i--)
  {
    gld_DrawFlat(gld_drawinfo.items[GLDIT_CEILING][i].item.flat);
  }

  // disable backside removing
  glDisable(GL_CULL_FACE);

  // top, bottom, one-sided walls
  gld_DrawItemsSortByTexture(GLDIT_WALL);
  for (i = gld_drawinfo.num_items[GLDIT_WALL] - 1; i >= 0; i--)
  {
    gld_ProcessWall(gld_drawinfo.items[GLDIT_WALL][i].item.wall);
  }

  // masked geometry
  glEnable(GL_ALPHA_TEST);

  gld_DrawItemsSortByTexture(GLDIT_MWALL);

  if (gl_use_stencil && gld_drawinfo.num_items[GLDIT_MWALL] > 0)
  {
    // opaque mid walls without holes
    for (i = gld_drawinfo.num_items[GLDIT_MWALL] - 1; i >= 0; i--)
    {
      GLWall *wall = gld_drawinfo.items[GLDIT_MWALL][i].item.wall;
      if (!(wall->gltexture->flags & GLTEXTURE_HASHOLES))
      {
        gld_ProcessWall(wall);
      }
    }

    // opaque mid walls with holes

    glEnable(GL_STENCIL_TEST);
    glStencilFunc(GL_ALWAYS, 1, ~0);
    glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

    for (i = gld_drawinfo.num_items[GLDIT_MWALL] - 1; i >= 0; i--)
    {
      GLWall *wall = gld_drawinfo.items[GLDIT_MWALL][i].item.wall;
      if (wall->gltexture->flags & GLTEXTURE_HASHOLES)
      {
        gld_ProcessWall(wall);
      }
    }

    glStencilFunc(GL_EQUAL, 1, ~0);
    glStencilOp(GL_KEEP, GL_KEEP, GL_KEEP);

    glTexEnvf (GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_DECAL);
    glBlendFunc (GL_DST_COLOR, GL_SRC_COLOR);

    //restoring
    SetFrameTextureMode();
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glClear(GL_STENCIL_BUFFER_BIT);
    glDisable(GL_STENCIL_TEST);
  }
  else
  {
    // opaque mid walls
    for (i = gld_drawinfo.num_items[GLDIT_MWALL] - 1; i >= 0; i--)
    {
      gld_ProcessWall(gld_drawinfo.items[GLDIT_MWALL][i].item.wall);
    }
  }

  // projected walls
  gld_DrawProjectedWalls(GLDIT_FWALL);

  glEnable(GL_ALPHA_TEST);

  // normal sky (not a skybox)
  if (gl_drawskys == skytype_none || gl_drawskys == skytype_standard)
  {
    dsda_RecordDrawSegs(gld_drawinfo.num_items[GLDIT_SWALL]);
    // fake strips of sky
    glsl_PushNullShader();
    gld_DrawStripsSky(0);                   // normal opaque sky
    if (DoubleSky) gld_DrawStripsSky(1);    // sky with alpha
    glsl_PopNullShader();
  }

  // opaque sprites
  gld_DrawItemsSortSprites(GLDIT_SPRITE);
  for (i = gld_drawinfo.num_items[GLDIT_SPRITE] - 1; i >= 0; i--)
  {
    gld_DrawSprite(gld_drawinfo.items[GLDIT_SPRITE][i].item.sprite);
  }

  // mode for viewing all the alive monsters
  if (dsda_ShowAliveMonsters())
  {
    const int period = 250;
    float color;
    int step = (SDL_GetTicks() % (period * 2)) + 1;
    if (step > period)
    {
      step = period * 2 - step;
    }
    color = 0.1f + 0.9f * (float)step / (float)period;

    R_AddAllAliveMonstersSprites();
    glDisable(GL_DEPTH_TEST);
    gld_DrawItemsSortByTexture(GLDIT_ASPRITE);
    glColor4f(1.0f, color, color, 1.0f);
    for (i = gld_drawinfo.num_items[GLDIT_ASPRITE] - 1; i >= 0; i--)
    {
      gld_DrawSprite(gld_drawinfo.items[GLDIT_ASPRITE][i].item.sprite);
    }
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST);
  }

  if (dsda_ShowHealthBars())
  {
    glsl_PushNullShader();
    gld_DrawHealthBars();
    glsl_PopNullShader();
  }

  //
  // transparent stuff
  //

  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  if (dsda_SimpleShadows())
  {
    glsl_PushNullShader();
    gld_RenderShadows();
    glsl_PopNullShader();
  }

  /* Transparent sprites and transparent things must be rendered
   * in far-to-near order. The approach used here is to sort in-
   * place by comparing the next farthest items in the queue.
   * There are known limitations to this approach, but it is
   * a trade-off of accuracy for speed.
   * Refer to the discussion below for more detail.
   * https://github.com/coelckers/prboom-plus/pull/262
   */
  if (gld_drawinfo.num_items[GLDIT_TWALL] > 0 || gld_drawinfo.num_items[GLDIT_TSPRITE] > 0)
  {
    int twall_idx   = gld_drawinfo.num_items[GLDIT_TWALL] - 1;
    int tsprite_idx = gld_drawinfo.num_items[GLDIT_TSPRITE] - 1;

    if (tsprite_idx > 0)
      gld_DrawItemsSortSprites(GLDIT_TSPRITE);

    while (twall_idx >= 0 || tsprite_idx >= 0 )
    {
      dboolean draw_tsprite = false;

      /* find out what is next to draw */
      if (twall_idx >= 0 && tsprite_idx >= 0)
      {
        /* both are left to draw, determine
         * which is farther */
        seg_t *twseg = gld_drawinfo.items[GLDIT_TWALL][twall_idx].item.wall->seg;
        int ti;
        for (ti = tsprite_idx; ti >= 0; ti--) {
          /* reconstruct the sprite xy */
          fixed_t tsx = gld_drawinfo.items[GLDIT_TSPRITE][ti].item.sprite->fx;
          fixed_t tsy = gld_drawinfo.items[GLDIT_TSPRITE][ti].item.sprite->fy;

          if (R_PointOnSegSide(tsx, tsy, twseg))
          {
            /* a thing is behind the seg */
            /* do not draw the seg yet */
            draw_tsprite = true;
            break;
          }
        }
      }
      else if (tsprite_idx >= 0)
      {
        /* no transparent walls left, draw a sprite */
        draw_tsprite = true;
      }
      /* fall-through case is draw wall */

      if (draw_tsprite)
      {
        /* transparent sprite is farther, draw it */
        gld_DrawSprite(gld_drawinfo.items[GLDIT_TSPRITE][tsprite_idx].item.sprite);
        tsprite_idx--;
      }
      else
      {
        glDepthMask(GL_FALSE);
        /* transparent wall is farther, draw it */
        gld_ProcessWall(gld_drawinfo.items[GLDIT_TWALL][twall_idx].item.wall);
        glDepthMask(GL_TRUE);
        twall_idx--;
      }
    }
    glEnable(GL_ALPHA_TEST);
  }

  if (gl_ext_arb_vertex_buffer_object)
  {
    // bind with 0, so, switch back to normal pointer operation
    GLEXT_glBindBufferARB(GL_ARRAY_BUFFER, 0);
  }
  glDisableClientState(GL_TEXTURE_COORD_ARRAY);
  glDisableClientState(GL_VERTEX_ARRAY);
  glDisableClientState(GL_COLOR_ARRAY);

  glsl_PopMainShader();
}
