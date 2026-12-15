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
 * DESCRIPTION:  Heads-up displays
 *
 *-----------------------------------------------------------------------------
 */

// killough 5/3/98: remove unnecessary headers

#include "doomstat.h"
#include "hu_stuff.h"
#include "hu_lib.h"
#include "st_stuff.h" /* jff 2/16/98 need loc of status bar */
#include "s_sound.h"
#include "dstrings.h"
#include "sounds.h"
#include "deh/strings.h"   /* Ty 03/27/98 - externalization of mapnamesx arrays */
#include "g_game.h"
#include "r_main.h"
#include "r_fps.h"
#include "p_inter.h"
#include "p_tick.h"
#include "p_map.h"
#include "sc_man.h"
#include "m_menu.h"
#include "m_misc.h"
#include "r_main.h"
#include "lprintf.h"
#include "p_setup.h"
#include "w_wad.h"
#include "e6y.h" //e6y
#include "g_overflow.h"

#include "dsda.h"
#include "dsda/exhud.h"
#include "dsda/map_format.h"
#include "dsda/mapinfo.h"
#include "dsda/messenger.h"
#include "dsda/pause.h"
#include "dsda/settings.h"
#include "dsda/stretch.h"

static player_t*  plr;

typedef struct custom_message_s
{
  int ticks;
  int sfx;
  const char *msg;
} custom_message_t;

static custom_message_t custom_message[MAX_MAXPLAYERS];
static custom_message_t *custom_message_p;

static custom_message_t title_message[MAX_MAXPLAYERS];
static custom_message_t *title_message_p;

static custom_message_t author_message[MAX_MAXPLAYERS];
static custom_message_t *author_message_p;

//jff 2/16/98 status color change levels
int hud_ammo_red;      // ammo percent less than which status is red
int hud_ammo_yellow;   // ammo percent less is yellow more green
int hud_health_red;    // health amount less than which status is red
int hud_health_yellow; // health amount less than which status is yellow
int hud_health_green;  // health amount above is blue, below is green

void HU_InitThresholds(void)
{
  hud_health_red = dsda_IntConfig(dsda_config_hud_health_red);
  hud_health_yellow = dsda_IntConfig(dsda_config_hud_health_yellow);
  hud_health_green = dsda_IntConfig(dsda_config_hud_health_green);
  hud_ammo_red = dsda_IntConfig(dsda_config_hud_ammo_red);
  hud_ammo_yellow = dsda_IntConfig(dsda_config_hud_ammo_yellow);
}

dsda_string_t hud_title;
dsda_string_t hud_title_cycle;

static void HU_FetchTitle(void)
{
  if (hud_title.string)
    dsda_FreeString(&hud_title);

  dsda_HUTitle(&hud_title);
}

dsda_string_t hud_author;

static void HU_FetchAuthor(void)
{
  const char* author = dsda_MapAuthor();

  if (hud_author.string)
    dsda_FreeString(&hud_author);

  if (author && author[0])
    dsda_StringPrintF(&hud_author, "%s", author);
}

static void HU_InitMessages(void)
{
  custom_message_p = &custom_message[displayplayer];
  custom_message_p->ticks = 0;

  title_message_p = &title_message[displayplayer];
  title_message_p->ticks = 0;

  author_message_p = &author_message[displayplayer];
  author_message_p->ticks = 0;
}

static void HU_InitPlayer(void)
{
  // killough 3/7/98
  plr = &players[displayplayer];
}

typedef struct crosshair_s
{
  int lump;
  int w, h, flags;
  int target_x, target_y, target_z, target_sprite;
  float target_screen_x, target_screen_y;
} crosshair_t;

static crosshair_t crosshair;

static const char *crosshair_nam[HU_CROSSHAIRS] =
  { NULL, "CROSS1", "CROSS2", "CROSS3", "CROSS4", "CROSS5", "CROSS6", "CROSS7", "CROSS8", "CROSS9" };

static int hudadd_crosshair;
static int hudadd_crosshair_scale;
static float hudadd_crosshair_size;
static int hudadd_crosshair_health;
static int hudadd_crosshair_target;
static int hudadd_crosshair_lock_target;

void HU_InitCrosshair(void)
{
  hudadd_crosshair_scale = dsda_IntConfig(dsda_config_hudadd_crosshair_scale);
  hudadd_crosshair_size = hudadd_crosshair_scale ? (dsda_IntConfig(dsda_config_hudadd_crosshair_size) / 100.0f) : 1.0f;
  hudadd_crosshair_health = dsda_IntConfig(dsda_config_hudadd_crosshair_health);
  hudadd_crosshair_target = dsda_IntConfig(dsda_config_hudadd_crosshair_target);
  hudadd_crosshair_lock_target = dsda_IntConfig(dsda_config_hudadd_crosshair_lock_target);
  hudadd_crosshair = dsda_IntConfig(dsda_config_hudadd_crosshair);

  if (!hudadd_crosshair || !crosshair_nam[hudadd_crosshair])
    return;

  crosshair.lump = W_CheckNumForNameInternal(crosshair_nam[hudadd_crosshair]);
  if (crosshair.lump == LUMP_NOT_FOUND)
    return;

  crosshair.w = R_NumPatchWidth(crosshair.lump);
  crosshair.h = R_NumPatchHeight(crosshair.lump);

  crosshair.flags = VPT_COLOR;
  if (hudadd_crosshair_scale)
    crosshair.flags |= VPT_STRETCH;
}

dboolean HU_CrosshairEnabled(void)
{
  return hudadd_crosshair > 0;
}

void SetCrosshairTarget(void)
{
  crosshair.target_screen_x = 0.0f;
  crosshair.target_screen_y = 0.0f;

  if (hudadd_crosshair_lock_target && crosshair.target_sprite >= 0)
  {
    float x, y, z;
    float winx, winy, winz;

    x = -(float)crosshair.target_x / MAP_SCALE;
    z =  (float)crosshair.target_y / MAP_SCALE;
    y =  (float)crosshair.target_z / MAP_SCALE;

    if (R_Project(x, y, z, &winx, &winy, &winz))
    {
      int top, bottom, h;
      stretch_param_t *params = dsda_StretchParams(crosshair.flags);

      if (dsda_FlipLevels())
      {
        winx = 2 * viewwindowx + viewwidth - winx;
      }

      if (V_IsSoftwareMode())
      {
        winy += (float)(viewheight/2 - centery);
      }

      top = SCREENHEIGHT;
      h = crosshair.h;
      if (hudadd_crosshair_scale)
      {
        h = (int)(h * hudadd_crosshair_size * params->video->height / 200);
      }
      bottom = top - viewheight + h;
      winy = CLAMP(winy, bottom, top);

      if (!hudadd_crosshair_scale)
      {
        crosshair.target_screen_x = winx - (crosshair.w / 2);
        crosshair.target_screen_y = SCREENHEIGHT - winy - (crosshair.h / 2);
      }
      else
      {
        crosshair.target_screen_x = (winx - params->deltax1) * 320.0f / params->video->width - (crosshair.w * hudadd_crosshair_size / 2);
        crosshair.target_screen_y = 200 - (winy - params->deltay1) * 200.0f / params->video->height - (crosshair.h * hudadd_crosshair_size / 2);
      }
    }
  }
}

mobj_t *HU_SafeIntercept(void)
{
  angle_t an = plr->mo->angle;
  mobj_t *target;
  mobj_t *saved_linetarget = linetarget;

  // intercepts overflow guard
  overflows_enabled = false;
  P_AimLineAttack(plr->mo, an, 16*64*FRACUNIT, 0);
  if (!linetarget)
    P_AimLineAttack(plr->mo, an += 1<<26, 16*64*FRACUNIT, 0);
  if (!linetarget)
    P_AimLineAttack(plr->mo, an -= 2<<26, 16*64*FRACUNIT, 0);
  overflows_enabled = true;

  target = linetarget;
  linetarget = saved_linetarget;

  return target;
}

mobj_t *HU_Target(void)
{
  angle_t an = plr->mo->angle;
  mobj_t *target;
  mobj_t *saved_linetarget = linetarget;

  // intercepts overflow guard
  overflows_enabled = false;
  P_AimLineAttack(plr->mo, an, 16*64*FRACUNIT, 0);
  if (!dsda_DisableHorizAutoaim() && (plr->readyweapon == wp_missile || plr->readyweapon == wp_plasma || plr->readyweapon == wp_bfg))
  {
    if (!linetarget)
      P_AimLineAttack(plr->mo, an += 1<<26, 16*64*FRACUNIT, 0);
    if (!linetarget)
      P_AimLineAttack(plr->mo, an -= 2<<26, 16*64*FRACUNIT, 0);
  }
  overflows_enabled = true;

  target = linetarget;
  linetarget = saved_linetarget;

  return target;
}

void HU_DrawCrosshair(void)
{
  int cm;

  if (!hudadd_crosshair)
    return;

  crosshair.target_sprite = -1;

  if (
    !crosshair_nam[hudadd_crosshair] ||
    crosshair.lump == -1 ||
    automap_full ||
    dsda_Paused()
  )
  {
    return;
  }

  if (hudadd_crosshair_health)
    cm = ST_HealthColor(plr->health);
  else
    cm = dsda_IntConfig(dsda_config_hudadd_crosshair_color);

  if (hudadd_crosshair_target || hudadd_crosshair_lock_target)
  {
    mobj_t *target;

    target = HU_Target();

    if (target && !(target->flags & MF_SHADOW))
    {
      if (R_ViewInterpolation())
      {
        crosshair.target_x = target->PrevX + FixedMul(tic_vars.frac, target->x - target->PrevX);
        crosshair.target_y = target->PrevY + FixedMul(tic_vars.frac, target->y - target->PrevY);
        crosshair.target_z = target->PrevZ + FixedMul(tic_vars.frac, target->z - target->PrevZ);
      }
      else
      {
        crosshair.target_x = target->x;
        crosshair.target_y = target->y;
        crosshair.target_z = target->z;
      }
      crosshair.target_z += target->height / 2 + target->height / 8;
      crosshair.target_sprite = target->sprite;

      if (hudadd_crosshair_target)
        cm = dsda_IntConfig(dsda_config_hudadd_crosshair_target_color);
    }
  }

  SetCrosshairTarget();

  if (crosshair.target_screen_x != 0)
  {
    float x = crosshair.target_screen_x;
    float y = crosshair.target_screen_y;

    if (hudadd_crosshair_scale)
      V_DrawScaledNumPatchPrecise(x, y, crosshair.lump, cm, hudadd_crosshair_size, crosshair.flags);
    else
      V_DrawNumPatchPrecise(x, y, crosshair.lump, cm, crosshair.flags);
  }
  else
  {
    float x, y;
    int st_height;

    if (!hudadd_crosshair_scale)
    {
      st_height = (R_PartialView() ? ST_SCALED_HEIGHT : 0);
      x = (float)((SCREENWIDTH - crosshair.w) / 2);
      y = (float)((SCREENHEIGHT - st_height - crosshair.h) / 2);

      V_DrawNumPatchPrecise(x, y, crosshair.lump, cm, crosshair.flags);
    }
    else
    {
      st_height = (R_PartialView() ? ST_HEIGHT : 0);
      x = (320 - crosshair.w * hudadd_crosshair_size) / 2;
      y = (200 - st_height - crosshair.h * hudadd_crosshair_size) / 2;

      V_DrawScaledNumPatchPrecise(x, y, crosshair.lump, cm, hudadd_crosshair_size, crosshair.flags);
    }
  }
}

#define ANNOUNCE_TICS (4*TICRATE)

void HU_AnnounceMap(void)
{
  if (dsda_IntConfig(dsda_config_announce_map)>0)
  {
    static int last_gamemap;
    static int last_gameepisode;

    if (gamemap != last_gamemap || gameepisode != last_gameepisode)
    {
      int announce_config = dsda_IntConfig(dsda_config_announce_map);
      int cur_player = (int)(plr - players);

      last_gamemap = gamemap;
      last_gameepisode = gameepisode;

      if (hud_author.string)
      {
        if (announce_config==2)
        {
          dsda_string_t map_and_author;
          dsda_StringPrintF(&map_and_author, "%s by %s", hud_title.string, hud_author.string);
          dsda_AddAlert(map_and_author.string);
          dsda_FreeString(&map_and_author);
        }
        else
        {
          SetTitleMessage(cur_player, hud_title.string, ANNOUNCE_TICS, 0);
          SetAuthorMessage(cur_player, hud_author.string, ANNOUNCE_TICS, 0);
        }
      }
      else
      {
        if (announce_config==2)
          dsda_AddAlert(hud_title.string);
        else
          SetTitleMessage(cur_player, hud_title.string, ANNOUNCE_TICS, 0);
      }
    }
  }
}

//
// HU_Start(void)
//
// Create and initialize the heads-up display
//
// This routine must be called after any change to the heads up configuration
// in order for the changes to take effect in the actual displays
//
// Passed nothing, returns nothing
//
void HU_Start(void)
{
  HU_InitThresholds();
  HU_InitPlayer();
  HU_InitMessages();
  HU_InitColorStrings();
  HU_FetchTitle();
  HU_FetchAuthor();
  HU_InitCrosshair();

  dsda_InitExHud();
  dsda_InitObituaries();

  HU_AnnounceMap();
}

//
// HU_Drawer()
//
// Draw all the pieces of the heads-up display
//
// Passed nothing, returns nothing
//
void HU_Drawer(void)
{
  V_BeginUIDraw();

  HU_DrawCrosshair();

  dsda_DrawExHud();

  V_EndUIDraw();
}

//
// Secret Message
char* secret_message;

static void HU_UpdateSecretMessage(const char* message)
{
  if (secret_message)
    Z_Free(secret_message);

  secret_message = Z_Strdup(message);
}

char* HU_SecretMessage(void) {
  return custom_message_p->ticks > 0 ? secret_message : NULL;
}

int HU_SecretMessageTics(void) {
  return custom_message_p->ticks > 0 ? custom_message_p->ticks : 0;
}

//
// Announce Map Message
char* announce_message;

static void HU_UpdateAnnounceMessage(const char* message)
{
  if (announce_message)
    Z_Free(announce_message);

  announce_message = Z_Strdup(message);
}

char* HU_AnnounceMessage(void) {
  return title_message_p->ticks > 0 ? announce_message : NULL;
}

int HU_AnnounceMessageTics(void) {
  return title_message_p->ticks > 0 ? title_message_p->ticks : 0;
}

//
// Author Map Message
char* announce_author_message;

static void HU_UpdateAuthorMessage(const char* message)
{
  if (announce_author_message)
    Z_Free(announce_author_message);

  announce_author_message = Z_Strdup(message);
}

char* HU_AuthorMessage(void) {
  return author_message_p->ticks > 0 ? announce_author_message : NULL;
}

int HU_AuthorMessageTics(void) {
  return author_message_p->ticks > 0 ? author_message_p->ticks : 0;
}

//
// HU_Ticker()
//
// Update the hud displays once per frame
//
// Passed nothing, returns nothing
//
void HU_Ticker(void)
{
  int i;

  dsda_UpdateMessenger();

  // centered messages
  for (i = 0; i < g_maxplayers; i++)
  {
    if (custom_message[i].ticks > 0)
      custom_message[i].ticks--;
  }

  if (custom_message_p->msg)
  {
    HU_UpdateSecretMessage(custom_message_p->msg);

    custom_message_p->msg = NULL;

    if (custom_message_p->sfx > 0 && custom_message_p->sfx < num_sfx)
    {
      S_StartVoidSound(custom_message_p->sfx);
    }
  }

  // Title messages
  for (i = 0; i < g_maxplayers; i++)
  {
    if (title_message[i].ticks > 0)
      title_message[i].ticks--;
  }

  if (title_message_p->msg)
  {
    HU_UpdateAnnounceMessage(title_message_p->msg);

    title_message_p->msg = NULL;

    if (title_message_p->sfx > 0 && title_message_p->sfx < num_sfx)
    {
      S_StartVoidSound(title_message_p->sfx);
    }
  }

  // Author messages
  for (i = 0; i < g_maxplayers; i++)
  {
    if (author_message[i].ticks > 0)
      author_message[i].ticks--;
  }

  if (author_message_p->msg)
  {
    HU_UpdateAuthorMessage(author_message_p->msg);

    author_message_p->msg = NULL;

    if (author_message_p->sfx > 0 && author_message_p->sfx < num_sfx)
    {
      S_StartVoidSound(author_message_p->sfx);
    }
  }

  // Reset map/author cycle when leaving automap
  if (hud_title_cycle.string && !automap_full)
    dsda_FreeString(&hud_title_cycle);

  dsda_UpdateExHud();
}

//
// HU_Responder()
//
// Responds to input events that affect the heads up displays
//
// Passed the event to respond to, returns true if the event was handled
//
dboolean HU_Responder(event_t *ev)
{
  if (dsda_InputActivated(dsda_input_repeat_message)) // phares
  {
    dsda_ReplayMessage();

    return true;
  }

  return false;
}

int SetCustomMessage(int plr, const char *msg, int ticks, int sfx)
{
  custom_message_t item;

  if (plr < 0 || plr >= g_maxplayers || !msg || ticks < 0 || sfx < 0 || sfx >= num_sfx)
  {
    return false;
  }

  item.msg = msg;
  item.ticks = ticks;
  item.sfx = sfx;

  custom_message[plr] = item;

  return true;
}

int SetTitleMessage(int plr, const char *msg, int ticks, int sfx)
{
  custom_message_t item;

  if (plr < 0 || plr >= g_maxplayers || !msg || ticks < 0 || sfx < 0 || sfx >= num_sfx)
  {
    return false;
  }

  item.msg = msg;
  item.ticks = ticks;
  item.sfx = sfx;

  title_message[plr] = item;

  return true;
}

int SetAuthorMessage(int plr, const char *msg, int ticks, int sfx)
{
  custom_message_t item;

  if (plr < 0 || plr >= g_maxplayers || !msg || ticks < 0 || sfx < 0 || sfx >= num_sfx)
  {
    return false;
  }

  item.msg = msg;
  item.ticks = ticks;
  item.sfx = sfx;

  author_message[plr] = item;

  return true;
}
