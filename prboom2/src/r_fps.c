/* Emacs style mode select   -*- C -*-
 *-----------------------------------------------------------------------------
 *
 *
 *  PrBoom: a Doom port merged with LxDoom and LSDLDoom
 *  based on BOOM, a modified and improved DOOM engine
 *  Copyright (C) 1999 by
 *  id Software, Chi Hoang, Lee Killough, Jim Flynn, Rand Phares, Ty Halderman
 *  Copyright (C) 1999-2000 by
 *  Jess Haas, Nicolas Kalkhof, Colin Phipps, Florian Schulze, Andrey Budko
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
 *      Uncapped framerate stuff
 *
 *---------------------------------------------------------------------
 */

#include "doomstat.h"
#include "m_random.h"
#include "r_defs.h"
#include "r_state.h"
#include "p_spec.h"
#include "smooth.h"
#include "r_fps.h"
#include "i_system.h"
#include "i_capture.h"
#include "e6y.h"
#include "g_game.h"

#include "dsda/aim.h"
#include "dsda/build.h"
#include "dsda/configuration.h"
#include "dsda/pause.h"
#include "dsda/scroll.h"
#include "dsda/settings.h"
#include "dsda/excmd.h"

#include "hexen/a_action.h"
#include "hexen/po_man.h"

int movement_smooth;
dboolean weapon_smooth;
dboolean isExtraDDisplay = false;

typedef enum
{
  INTERP_SectorFloor,
  INTERP_SectorCeiling,
  INTERP_WallPanning,
  INTERP_FloorPanning,
  INTERP_CeilingPanning,
  INTERP_Polyobj
} interpolation_type_e;

typedef struct
{
  interpolation_type_e type;
  void *address;
} interpolation_t;

static int numinterpolations = 0;

tic_vars_t tic_vars;

static void R_DoAnInterpolation (int i, fixed_t smoothratio);

void D_Display(fixed_t frac);

void M_ChangeUncappedFrameRate(void)
{
  if (capturing_video)
    movement_smooth = true;
  else
    movement_smooth = (singletics ? false : dsda_IntConfig(dsda_config_uncapped_framerate));
}

typedef fixed_t fixed2_t[2];
static fixed2_t *oldipos;
static fixed2_t *bakipos;
static interpolation_t *curipos;

static dboolean NoInterpolateView;
static dboolean didInterp;
dboolean WasRenderedInTryRunTics;

localview_t localview = { true, true, 0, 0, 0 };

void R_ResetLocalView(void)
{
  localview.angle = 0;
  localview.pitch = 0;
  localview.ticangle = 0;
}

dboolean R_ViewInterpolation(void) {
  return !dsda_Paused() && movement_smooth;
}

void R_InterpolateView(player_t *player, fixed_t frac)
{
  static mobj_t *oviewer;
  int quake_intensity;

  dboolean NoInterpolate = dsda_CameraPaused() || dsda_PausedViaMenu();

  quake_intensity = dsda_IntConfig(dsda_config_quake_intensity);

  viewplayer = player;

  if (player->mo != oviewer || NoInterpolate)
  {
    R_ResetViewInterpolation();
    oviewer = player->mo;
  }

  if (NoInterpolate)
    frac = FRACUNIT;
  tic_vars.frac = frac;

  if (movement_smooth)
  {
    if (NoInterpolateView)
    {
      NoInterpolateView = false;

      player->prev_viewz = player->viewz;
      player->prev_viewangle = player->mo->angle;
      player->prev_viewpitch = dsda_PlayerPitch(player);

      P_ResetWalkcam();
    }

    if (!P_WalkCameraDetached())
    {
      viewx = player->mo->PrevX + FixedMul (frac, player->mo->x - player->mo->PrevX);
      viewy = player->mo->PrevY + FixedMul (frac, player->mo->y - player->mo->PrevY);
      viewz = player->prev_viewz + FixedMul (frac, player->viewz - player->prev_viewz);
    }
    else
    {
      viewx = walkcamera.PrevX + FixedMul (frac, walkcamera.x - walkcamera.PrevX);
      viewy = walkcamera.PrevY + FixedMul (frac, walkcamera.y - walkcamera.PrevY);
      viewz = walkcamera.PrevZ + FixedMul (frac, walkcamera.z - walkcamera.PrevZ);
    }

    if (walkcamera.type)
    {
      viewangle = walkcamera.PrevAngle + FixedMul (frac, walkcamera.angle - walkcamera.PrevAngle);
      viewpitch = walkcamera.PrevPitch + FixedMul (frac, walkcamera.pitch - walkcamera.PrevPitch);

      if (dsda_IntConfig(dsda_config_mouse_fast_polling))
      {
        if (localview.useangle)
          viewangle = walkcamera.angle - ((angle_t)(short)localview.angle << FRACBITS);

        if (localview.usepitch && P_WalkCameraFreeAim())
          viewpitch = G_LocalViewPitch(walkcamera.pitch, (short)localview.pitch);
      }
    }
    else
    {
      const dboolean use_localview = (
        // Fast mouse enabled.
        dsda_IntConfig(dsda_config_mouse_fast_polling) &&
        // Don't use localview if the player is spying.
        player == &players[consoleplayer] &&
        // Don't use localview if the player is dead.
        player->playerstate != PST_DEAD &&
        // Don't use localview if the player just teleported.
        !player->mo->reactiontime &&
        // Don't use localview if a demo is playing.
        !demoplayback &&
        // Don't use localview during a netgame (single-player and solo-net only).
        (!netgame || solo_net) &&
        // Don't use localview for walk camera.
        !P_WalkCameraDetached()
      );

      viewangle = player->prev_viewangle + FixedMul (frac, R_SmoothPlaying_Get(player) - player->prev_viewangle);
      viewpitch = player->prev_viewpitch + FixedMul (frac, dsda_PlayerPitch(player) - player->prev_viewpitch);

      // Use localview unless the player or game is in an invalid state or if
      // mouse input was interrupted, in which case fall back to interpolation.
      if (use_localview)
      {
        if (localview.useangle)
        {
          angle_t angle_no_interp = viewangle + FixedMul(FRACUNIT - frac, localview.ticangle);
          viewangle = angle_no_interp - ((angle_t)(short)localview.angle << FRACBITS);
        }

        if (localview.usepitch && dsda_FreeAim())
          viewpitch = G_LocalViewPitch(dsda_PlayerPitch(player), (short)localview.pitch);
      }
    }
  }
  else
  {
    if (!P_WalkCameraDetached())
    {
      viewx = player->mo->x;
      viewy = player->mo->y;
      viewz = player->viewz;
    }
    else
    {
      viewx = walkcamera.x;
      viewy = walkcamera.y;
      viewz = walkcamera.z;
    }
    if (walkcamera.type)
    {
      viewangle = walkcamera.angle;
      viewpitch = walkcamera.pitch;
    }
    else
    {
      viewangle = R_SmoothPlaying_Get(player);
      viewpitch = dsda_PlayerPitch(player);
    }
  }

  if (localQuakeHappening[displayplayer] && !dsda_Paused())
  {
    static int x_displacement;
    static int y_displacement;
    static int last_leveltime = -1;

    if (leveltime != last_leveltime)
    {
      int intensity = localQuakeHappening[displayplayer];

      x_displacement = ((M_Random() % (intensity << 2)) - (intensity << 1)) << FRACBITS;
      y_displacement = ((M_Random() % (intensity << 2)) - (intensity << 1)) << FRACBITS;

      x_displacement = x_displacement * quake_intensity / 100;
      y_displacement = y_displacement * quake_intensity / 100;

      last_leveltime = leveltime;
    }

    viewx += x_displacement;
    viewy += y_displacement;
  }

  if (R_ViewInterpolation())
  {
    int i;

    didInterp = tic_vars.frac != FRACUNIT;
    if (didInterp)
    {
      for (i = numinterpolations - 1; i >= 0; i--)
      {
        R_DoAnInterpolation (i, tic_vars.frac);
      }
    }
  }
}

void R_ResetViewInterpolation ()
{
  NoInterpolateView = true;
}

//
// Polyobject Interpolation
//

static void R_CopyPolyobjectInterpToOld (int i)
{
    int j;
    polyobj_t *po = curipos[i].address;

    for (j = 0; j < po->numsegs; ++j)
    {
      po->INTERP_OldPts[j] = *po->segs[j]->v1;
      po->INTERP_OldAngles[j] = po->segs[j]->pangle;
    }
}

static void R_CopyPolyobjectBakToInterp (int i)
{
    int j;
    polyobj_t *po = curipos[i].address;

    for (j = 0; j < po->numsegs; ++j)
    {
      *po->segs[j]->v1 = po->INTERP_BakPts[j];
      po->segs[j]->pangle = po->INTERP_BakAngles[j];
    }
}

static void R_DoPolyobjectInterpolation(int i, fixed_t smoothratio)
{
    int j;
    polyobj_t *po = curipos[i].address;

    for (j = 0; j < po->numsegs; ++j)
    {
      po->INTERP_BakPts[j] = *po->segs[j]->v1;
      po->INTERP_BakAngles[j] = po->segs[j]->pangle;
    }

    for (j = 0; j < po->numsegs; ++j)
    {
      vertex_t *vertex = po->segs[j]->v1;

      vertex->x = po->INTERP_OldPts[j].x + FixedMul(po->INTERP_BakPts[j].x - po->INTERP_OldPts[j].x, smoothratio);
      vertex->y = po->INTERP_OldPts[j].y + FixedMul(po->INTERP_BakPts[j].y - po->INTERP_OldPts[j].y, smoothratio);
      vertex->px = vertex->x;
      vertex->py = vertex->y;
    }

    for (j = 0; j < po->numsegs; ++j)
    {
      po->segs[j]->pangle = po->INTERP_OldAngles[j] +
        FixedMul(po->INTERP_BakAngles[j] - po->INTERP_OldAngles[j], smoothratio);
    }
}

static polyobj_t *R_PolyobjForTag(int tag)
{
  int i;

  for (i = 0; i < po_NumPolyobjs; ++i)
  {
    if (polyobjs[i].tag == tag)
      return &polyobjs[i];
  }

  return NULL;
}

static void R_CopyInterpToOld (int i)
{
  switch (curipos[i].type)
  {
  case INTERP_SectorFloor:
    oldipos[i][0] = ((sector_t*)curipos[i].address)->floorheight;
    break;
  case INTERP_SectorCeiling:
    oldipos[i][0] = ((sector_t*)curipos[i].address)->ceilingheight;
    break;
  case INTERP_WallPanning:
    oldipos[i][0] = ((side_t*)curipos[i].address)->rowoffset;
    oldipos[i][1] = ((side_t*)curipos[i].address)->textureoffset;
    break;
  case INTERP_FloorPanning:
    oldipos[i][0] = ((sector_t*)curipos[i].address)->floor_xoffs;
    oldipos[i][1] = ((sector_t*)curipos[i].address)->floor_yoffs;
    break;
  case INTERP_CeilingPanning:
    oldipos[i][0] = ((sector_t*)curipos[i].address)->ceiling_xoffs;
    oldipos[i][1] = ((sector_t*)curipos[i].address)->ceiling_yoffs;
    break;
  case INTERP_Polyobj:
    R_CopyPolyobjectInterpToOld(i);
    break;
  }
}

static void R_CopyBakToInterp (int i)
{
  switch (curipos[i].type)
  {
  case INTERP_SectorFloor:
    ((sector_t*)curipos[i].address)->floorheight = bakipos[i][0];
    break;
  case INTERP_SectorCeiling:
    ((sector_t*)curipos[i].address)->ceilingheight = bakipos[i][0];
    break;
  case INTERP_WallPanning:
    ((side_t*)curipos[i].address)->rowoffset = bakipos[i][0];
    ((side_t*)curipos[i].address)->textureoffset = bakipos[i][1];
    break;
  case INTERP_FloorPanning:
    ((sector_t*)curipos[i].address)->floor_xoffs = bakipos[i][0];
    ((sector_t*)curipos[i].address)->floor_yoffs = bakipos[i][1];
    break;
  case INTERP_CeilingPanning:
    ((sector_t*)curipos[i].address)->ceiling_xoffs = bakipos[i][0];
    ((sector_t*)curipos[i].address)->ceiling_yoffs = bakipos[i][1];
    break;
  case INTERP_Polyobj:
    R_CopyPolyobjectBakToInterp(i);
    break;
  }
}

static void R_DoAnInterpolation (int i, fixed_t smoothratio)
{
  fixed_t pos;
  fixed_t *adr1 = NULL;
  fixed_t *adr2 = NULL;

  switch (curipos[i].type)
  {
  case INTERP_SectorFloor:
    adr1 = &((sector_t*)curipos[i].address)->floorheight;
    break;
  case INTERP_SectorCeiling:
    adr1 = &((sector_t*)curipos[i].address)->ceilingheight;
    break;
  case INTERP_WallPanning:
    adr1 = &((side_t*)curipos[i].address)->rowoffset;
    adr2 = &((side_t*)curipos[i].address)->textureoffset;
    break;
  case INTERP_FloorPanning:
    adr1 = &((sector_t*)curipos[i].address)->floor_xoffs;
    adr2 = &((sector_t*)curipos[i].address)->floor_yoffs;
    break;
  case INTERP_CeilingPanning:
    adr1 = &((sector_t*)curipos[i].address)->ceiling_xoffs;
    adr2 = &((sector_t*)curipos[i].address)->ceiling_yoffs;
    break;
  case INTERP_Polyobj:
    R_DoPolyobjectInterpolation(i, smoothratio);
    break;

 default:
    return;
  }

  if (adr1)
  {
    pos = bakipos[i][0] = *adr1;
    *adr1 = oldipos[i][0] + FixedMul (pos - oldipos[i][0], smoothratio);
  }

  if (adr2)
  {
    pos = bakipos[i][1] = *adr2;
    *adr2 = oldipos[i][1] + FixedMul (pos - oldipos[i][1], smoothratio);
  }

  switch (curipos[i].type)
  {
  case INTERP_SectorFloor:
  case INTERP_SectorCeiling:
    gld_UpdateSplitData(((sector_t*)curipos[i].address));
    break;
  default:
    break;
  }
}

void R_UpdateInterpolations()
{
  int i;

  P_UpdateMobjInterpolations();

  if (!movement_smooth)
    return;
  for (i = numinterpolations-1; i >= 0; --i)
    R_CopyInterpToOld (i);
}

int interpolations_max = 0;

static void R_SetInterpolation(interpolation_type_e type, void *posptr)
{
  int *i;
  if (!movement_smooth)
    return;

  if (numinterpolations >= interpolations_max) {
    int prevmax = interpolations_max;

    interpolations_max = interpolations_max ? interpolations_max * 2 : 256;

    if (interpolations_max == prevmax)
    {
      return;
    }

    oldipos = (fixed2_t*)Z_Realloc(oldipos, sizeof(*oldipos) * interpolations_max);
    bakipos = (fixed2_t*)Z_Realloc(bakipos, sizeof(*bakipos) * interpolations_max);
    curipos = (interpolation_t*)Z_Realloc(curipos, sizeof(*curipos) * interpolations_max);
  }

  if (type == INTERP_Polyobj)
  {
    polyobj_t *po = posptr;

    if (!po->INTERP_OldPts)
    {
      po->INTERP_OldPts     = Z_MallocLevel(po->numsegs * sizeof(*po->INTERP_OldPts));
      po->INTERP_OldAngles  = Z_MallocLevel(po->numsegs * sizeof(*po->INTERP_OldAngles));
      po->INTERP_BakPts     = Z_MallocLevel(po->numsegs * sizeof(*po->INTERP_BakPts));
      po->INTERP_BakAngles  = Z_MallocLevel(po->numsegs * sizeof(*po->INTERP_BakAngles));
    }
  }

  i = NULL;
  switch (type)
  {
  case INTERP_SectorFloor:
    i = &(((sector_t*)posptr)->INTERP_SectorFloor);
    break;
  case INTERP_SectorCeiling:
    i = &(((sector_t*)posptr)->INTERP_SectorCeiling);
    break;
  case INTERP_WallPanning:
    i = &(((side_t*)posptr)->INTERP_WallPanning);
    break;
  case INTERP_FloorPanning:
    i = &(((sector_t*)posptr)->INTERP_FloorPanning);
    break;
  case INTERP_CeilingPanning:
    i = &(((sector_t*)posptr)->INTERP_CeilingPanning);
    break;
  case INTERP_Polyobj:
    i = &(((polyobj_t*)posptr)->INTERP_Polyobj);
    break;
  }

  if (i != NULL && (*i) == 0)
  {
    curipos[numinterpolations].address = posptr;
    curipos[numinterpolations].type = type;
    R_CopyInterpToOld (numinterpolations);
    numinterpolations++;
    (*i) = numinterpolations;
  }
}

static void R_StopInterpolation(interpolation_type_e type, void *posptr)
{
  int *i, *j;
  void *posptr_last;

  if (!movement_smooth)
    return;

  i = NULL;
  switch (type)
  {
  case INTERP_SectorFloor:
    i = &(((sector_t*)posptr)->INTERP_SectorFloor);
    break;
  case INTERP_SectorCeiling:
    i = &(((sector_t*)posptr)->INTERP_SectorCeiling);
    break;
  case INTERP_WallPanning:
    i = &(((side_t*)posptr)->INTERP_WallPanning);
    break;
  case INTERP_FloorPanning:
    i = &(((sector_t*)posptr)->INTERP_FloorPanning);
    break;
  case INTERP_CeilingPanning:
    i = &(((sector_t*)posptr)->INTERP_CeilingPanning);
    break;
  case INTERP_Polyobj:
    i = &(((polyobj_t*)posptr)->INTERP_Polyobj);
    break;
  }

  if (i != NULL && (*i) != 0)
  {
    numinterpolations--;

    // we have +1 in index field of interpolation's parent
    oldipos[*i - 1][0] = oldipos[numinterpolations][0];
    oldipos[*i - 1][1] = oldipos[numinterpolations][1];
    bakipos[*i - 1][0] = bakipos[numinterpolations][0];
    bakipos[*i - 1][1] = bakipos[numinterpolations][1];
    curipos[*i - 1] = curipos[numinterpolations];

    // swap indexes
    posptr_last = curipos[numinterpolations].address;
    j = NULL;
    switch (curipos[numinterpolations].type)
    {
    case INTERP_SectorFloor:
      j = &(((sector_t*)posptr_last)->INTERP_SectorFloor);
      break;
    case INTERP_SectorCeiling:
      j = &(((sector_t*)posptr_last)->INTERP_SectorCeiling);
      break;
    case INTERP_WallPanning:
      j = &(((side_t*)posptr_last)->INTERP_WallPanning);
      break;
    case INTERP_FloorPanning:
      j = &(((sector_t*)posptr_last)->INTERP_FloorPanning);
      break;
    case INTERP_CeilingPanning:
      j = &(((sector_t*)posptr_last)->INTERP_CeilingPanning);
      break;
    case INTERP_Polyobj:
      j = &(((polyobj_t*)posptr_last)->INTERP_Polyobj);
      break;
    }

    // swap
    if (j != NULL)
    {
      *j = *i;
    }

    // reset
    *i = 0;
  }
}

void R_StopAllInterpolations(void)
{
  int i;

  if (!movement_smooth)
    return;

  for(i=numinterpolations-1; i>= 0; --i)
  {
    numinterpolations--;
    oldipos[i][0] = oldipos[numinterpolations][0];
    oldipos[i][1] = oldipos[numinterpolations][1];
    bakipos[i][0] = bakipos[numinterpolations][0];
    bakipos[i][1] = bakipos[numinterpolations][1];
    curipos[i] = curipos[numinterpolations];
  }

  for(i = 0; i < numsectors; i++)
  {
    sectors[i].INTERP_CeilingPanning = 0;
    sectors[i].INTERP_FloorPanning = 0;
    sectors[i].INTERP_SectorCeiling = 0;
    sectors[i].INTERP_SectorFloor = 0;
  }

  for(i = 0; i < numsides; i++)
  {
    sides[i].INTERP_WallPanning = 0;
  }

  for(i = 0; i < po_NumPolyobjs; i++)
  {
    polyobjs[i].INTERP_Polyobj = 0;
  }
}

void R_RestoreInterpolations(void)
{
  int i;

  weapon_smooth = true; // Interpolate weapon only when not changing screensize

  if (!movement_smooth)
    return;

  if (didInterp)
  {
    didInterp = false;
    for (i = numinterpolations-1; i >= 0; --i)
    {
      R_CopyBakToInterp (i);
    }
  }
}

void R_ActivateSectorInterpolations()
{
  int i;
  sector_t     *sec;

  if (!movement_smooth)
    return;

  for (i=0, sec = sectors ; i<numsectors ; i++,sec++)
  {
    if (sec->floordata)
      R_SetInterpolation (INTERP_SectorFloor, sec);
    if (sec->ceilingdata)
      R_SetInterpolation (INTERP_SectorCeiling, sec);
  }

  for (i = 0; i < po_NumPolyobjs; ++i)
  {
    if (polyobjs[i].specialdata)
      R_SetInterpolation(INTERP_Polyobj, &polyobjs[i]);
  }
}

static void R_InterpolationGetData(thinker_t *th,
  interpolation_type_e *type1, interpolation_type_e *type2,
  void **posptr1, void **posptr2)
{
  *posptr1 = NULL;
  *posptr2 = NULL;

  if (th->function == T_MoveFloor)
  {
    *type1 = INTERP_SectorFloor;
    *posptr1 = ((floormove_t *)th)->sector;
  }
  else
  if (th->function == T_PlatRaise)
  {
    *type1 = INTERP_SectorFloor;
    *posptr1 = ((plat_t *)th)->sector;
  }
  else
  if (th->function == T_MoveCeiling)
  {
    *type1 = INTERP_SectorCeiling;
    *posptr1 = ((ceiling_t *)th)->sector;
  }
  else
  if (th->function == T_VerticalDoor)
  {
    *type1 = INTERP_SectorCeiling;
    *posptr1 = ((vldoor_t *)th)->sector;
  }
  else
  if (th->function == T_MoveElevator)
  {
    *type1 = INTERP_SectorFloor;
    *posptr1 = ((elevator_t *)th)->sector;
    *type2 = INTERP_SectorCeiling;
    *posptr2 = ((elevator_t *)th)->sector;
  }
  else
  if (th->function == T_BuildPillar)
  {
    *type1 = INTERP_SectorFloor;
    *posptr1 = ((pillar_t *)th)->sector;
    *type2 = INTERP_SectorCeiling;
    *posptr2 = ((pillar_t *)th)->sector;
  }
  else
  if (th->function == T_FloorWaggle)
  {
    *type1 = INTERP_SectorFloor;
    *posptr1 = ((planeWaggle_t *)th)->sector;
  }
  else
  if (th->function == T_CeilingWaggle)
  {
    *type1 = INTERP_SectorCeiling;
    *posptr1 = ((planeWaggle_t *)th)->sector;
  }
  else
  if (th->function == T_PolyDoor)
  {
    *type1 = INTERP_Polyobj;
    *posptr1 = R_PolyobjForTag(((polydoor_t *)th)->polyobj);
  }
  else
  if (th->function == T_RotatePoly || th->function == T_MovePoly)
  {
    *type1 = INTERP_Polyobj;
    *posptr1 = R_PolyobjForTag(((polyevent_t *)th)->polyobj);
  }
  else
  if (th->function == dsda_UpdateSideScroller || th->function == dsda_UpdateControlSideScroller)
  {
    *type1 = INTERP_WallPanning;
    *posptr1 = sides + ((scroll_t *)th)->affectee;
  }
  else
  if (th->function == dsda_UpdateFloorScroller || th->function == dsda_UpdateControlFloorScroller)
  {
    *type1 = INTERP_FloorPanning;
    *posptr1 = sectors + ((scroll_t *)th)->affectee;
  }
  else
  if (th->function == dsda_UpdateCeilingScroller || th->function == dsda_UpdateControlCeilingScroller)
  {
    *type1 = INTERP_CeilingPanning;
    *posptr1 = sectors + ((scroll_t *)th)->affectee;
  }
}

void R_ActivateThinkerInterpolations(thinker_t *th)
{
  void *posptr1;
  void *posptr2;
  interpolation_type_e type1, type2;

  if (!movement_smooth)
    return;

  R_InterpolationGetData(th, &type1, &type2, &posptr1, &posptr2);

  if(posptr1)
  {
    R_SetInterpolation (type1, posptr1);

    if(posptr2)
      R_SetInterpolation (type2, posptr2);
  }
}

void R_StopInterpolationIfNeeded(thinker_t *th)
{
  void *posptr1;
  void *posptr2;
  interpolation_type_e type1, type2;

  if (!movement_smooth)
    return;

  R_InterpolationGetData(th, &type1, &type2, &posptr1, &posptr2);

  if(posptr1)
  {
    R_StopInterpolation (type1, posptr1);
    if(posptr2)
      R_StopInterpolation (type2, posptr2);
  }
}
