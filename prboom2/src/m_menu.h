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
 *   Menu widget stuff, episode selection and such.
 *
 *-----------------------------------------------------------------------------*/

#ifndef __M_MENU__
#define __M_MENU__

#include "d_event.h"

#include "dsda/configuration.h"

//
// MENUS
//
// Called by main loop,
// saves config file and calls I_Quit when user exits.
// Even when the menu is not displayed,
// this can resize the view and change game parameters.
// Does all the real work of the menu interaction.

dboolean M_Responder (event_t *ev);

// Menu background / shade

typedef enum
{
  MENU_BACKGROUND_OFF,
  MENU_BACKGROUND_DARK,
  MENU_BACKGROUND_DITHER,
  MENU_BACKGROUND_TEXTURE
} menu_background_t;

extern int dsda_menu_background;

dboolean M_MenuIsShaded(void);
#define FULLSHADE 20
extern int screenshade;

// Called by main loop,
// only used for menu (skull cursor) animation.

void M_Ticker (void);

// Called by main loop,
// draws the menus directly into the screen buffer.

void M_Drawer (void);
void M_ApplyPendingVideoMode(void);

// Called by D_DoomMain,
// loads the config file.

void M_Init (void);

// Called by intro code to force menu up upon a keypress,
// does nothing if menu is already up.

void M_StartControlPanel (void);

void M_ForcedLoadGame(const char *msg); // killough 5/15/98: forced loadgames
void M_ShowLegacySaveMessage(void);

void M_ResetMenu(void);      // killough 11/98: reset main menu ordering

void M_DrawCredits(void);
void M_DrawCreditsDynamic(void);    // killough 11/98

void M_DrawTabs(const char **pages, int m, int y);

// Big Thermo (for Raven)
void M_DrawThermoBig(int x, int y, int thermWidth, int thermRange, int thermDot, int menu_item);

// Save / Load Highlights
dboolean M_FileBoxSelected(int menu, int item);
int M_FileTextColor(int menu, int item);

typedef enum {
  MN_LOAD,
  MN_SAVE,
} save_or_load_menu;

// Menu Highlights
dboolean M_MouseHovered(int index);
int M_HighlightColor(dboolean highlight, int color);
int M_AddColorFlag(int color);

// mouse or optional keyboard highlight
dboolean M_MenuItemHighlighted(int item);

// Reset mouse in the menu
void M_MouseResetButtons(void);

// Hide options based on game type
typedef enum {
  g_null        = 0,
  g_doom        = (1<<0),
  g_heretic     = (1<<1),
  g_hexen       = (1<<2),

  g_raven       = g_heretic | g_hexen,
  g_not_hexen   = g_doom | g_heretic,
  g_all         = g_doom | g_heretic | g_hexen,
} setup_game;

/****************************
 *
 * The setup_group enum is used to show which 'groups' keys fall into so
 * that you can bind a key differently in each 'group'.
 * It also applies behaviour to other types of settings.
 */

typedef enum {
  m_null,       // Has no meaning; not applicable
  m_scrn,       // A key can not be assigned to more than one action
  m_map,        // in the same group. A key can be assigned to one
  m_menu,       // action in one group, and another action in another.
  m_build,

  m_conf,       // migrate to new config process
} setup_group;

/****************************
 *
 * phares 4/17/98:
 * State definition for each item.
 * This is the definition of the structure for each setup item. Not all
 * fields are used by all items.
 *
 * A setup screen is defined by an array of these items specific to
 * that screen.
 *
 * killough 11/98:
 *
 * Restructured to allow simpler table entries,
 * and to Xref with defaults[] array in m_misc.c.
 * Moved from m_menu.c to m_menu.h so that m_misc.c can use it.
 */

typedef struct setup_menu_dependent_s {
  dsda_config_identifier_t config_id;   /* what config this depends on */
  int value;                            /* what config value */
  int exclude;                          /* whether value is included or excluded */
} setup_menu_dependent_t;

typedef uint64_t menu_flags_t;

typedef struct setup_menu_s
{
  const char   *m_text;  /* text to display */
  menu_flags_t m_flags;  /* phares 4/17/98: flag bits S_* (defined above) */
  setup_group  m_group;  /* Group */
  setup_game   m_game;   /* Game */
  short        m_x;      /* screen x position (left is 0) */
  dsda_config_identifier_t config_id;
  int input; // composite input identifier
  const char **selectstrings; /* list of strings for choice value */
  const setup_menu_dependent_t *dependents; /* what dependents this setting depends on */
  int dependent_num; /* how many dependent configs */
  struct setup_menu_s *menu;  /* next or prev menu */
  void (*action)(void); // killough 10/98: function to call after changing
  int thermo_step; /* thermo step size */
} setup_menu_t;

//
// MENU TYPEDEFS
//

typedef enum
{
  M_ITEM_SKIP = -1,
  M_ITEM_INACTIVE,
  M_ITEM_ACTION,
  M_ITEM_THERMO,
} menuitem_type_t;

typedef struct
{
  menuitem_type_t status;
  char  name[10];

  // choice = menu item #.
  // if status = M_ITEM_THERMO,
  //   choice=0:leftarrow,1:rightarrow
  void  (*routine)(int choice);
  char  alphaKey; // hotkey in menu
  const char *alttext;
  int color;
  byte flags;
} menuitem_t;

#define MENUF_TEXTINPUT 0x01
#define MENUF_OPTLUMP   0x02    // make graphic lump optional

typedef struct menu_s
{
  short           numitems;     // # of menu items
  struct menu_s*  prevMenu;     // previous menu
  menuitem_t*     menuitems;    // menu items
  void            (*routine)(); // draw routine
  short           x;
  short           y;            // x,y of menu
  short           lastOn;       // last item user was on in menu
  byte            flags;
} menu_t;

#define SAVESTRINGSIZE 24

#define MENU_NULL      -1
#define MENU_LEFT      -2
#define MENU_RIGHT     -3
#define MENU_UP        -4
#define MENU_DOWN      -5
#define MENU_BACKSPACE -6
#define MENU_ENTER     -7
#define MENU_ESCAPE    -8
#define MENU_CLEAR     -9
#define MENU_RESET     -10

void M_SetupNextMenu(menu_t *menudef);
void M_DrawDelVerify(void);
void M_ChangeMessages(void);
void M_LeaveSetupMenu(void);
void M_ClearMenus(void);

void M_RefreshGameSpecificMenuOptions();
void M_LoadTextColors(void);
int M_GetComplevel(void);

extern setup_menu_t auto_colors_settings[];
extern setup_menu_t auto_heretic_colors_settings[];
extern setup_menu_t auto_hexen_colors_settings[];

extern dboolean delete_verify;

dboolean M_ConsoleOpen(void);

#endif
