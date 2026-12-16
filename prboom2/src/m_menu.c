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
 *  DOOM selection menu, options, episode etc. (aka Big Font menus)
 *  Sliders and icons. Kinda widget stuff.
 *  Setup Menus.
 *  Extended HELP screens.
 *
 *-----------------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include "config.h"
#endif

#ifdef _MSC_VER
#include <io.h>
#else
#include <unistd.h>
#endif

#include <stdio.h>
#include <time.h>

#include <SDL3/SDL.h>

#include "doomdef.h"
#include "doomstat.h"
#include "dstrings.h"
#include "d_main.h"
#include "v_video.h"
#include "w_wad.h"
#include "r_main.h"
#include "hu_stuff.h"
#include "st_stuff.h"
#include "g_game.h"
#include "s_sound.h"
#include "sounds.h"
#include "m_menu.h"
#include "deh/strings.h"
#include "m_file.h"
#include "m_misc.h"
#include "lprintf.h"
#include "am_map.h"
#include "i_glob.h"
#include "i_main.h"
#include "i_system.h"
#include "i_video.h"
#include "i_sound.h"
#include "smooth.h"
#include "p_setup.h"
#include "r_fps.h"
#include "r_main.h"
#include "r_patch.h"
#include "r_segs.h"
#include "f_finale.h"
#include "e6y.h"//e6y

#include "dsda/args.h"
#include "dsda/episode.h"
#include "dsda/exhud.h"
#include "dsda/features.h"
#include "dsda/font.h"
#include "dsda/game_controller.h"
#include "dsda/global.h"
#include "dsda/mapinfo.h"
#include "dsda/map_format.h"
#include "dsda/messenger.h"
#include "dsda/settings.h"
#include "dsda/key_frame.h"
#include "dsda/input.h"
#include "dsda/palette.h"
#include "dsda/save.h"
#include "dsda/skill_info.h"
#include "dsda/skip.h"
#include "dsda/time.h"
#include "dsda/tranmap.h"
#include "dsda/console.h"
#include "dsda/stretch.h"
#include "dsda/text_color.h"
#include "dsda/utility.h"
#include "dsda/wad_stats.h"
#include "dsda/animinfo.h"
#include "dsda/library.h"

#include "heretic/mn_menu.h"
#include "heretic/sb_bar.h"
#include "heretic/hhe/strings.h"

/****************************
 *
 *  The following #defines are for the m_flags field of each item on every
 *  Setup Screen. They can be OR'ed together where appropriate
 */

#define S_HILITE   0x00000001ULL // Cursor is sitting on this item
#define S_SELECT   0x00000002ULL // We're changing this item
#define S_TITLE    0x00000004ULL // Title item
#define S_YESNO    0x00000008ULL // Yes or No item
#define S_CRITEM   0x00000010ULL // Message color
#define S_COLOR    0x00000020ULL // Automap color
#define S_LABEL    0x00000040ULL
#define S_TC_SEL   0x00000080ULL
#define S_PREV     0x00000100ULL // Previous menu exists
#define S_NEXT     0x00000200ULL // Next menu exists
#define S_INPUT    0x00000400ULL // Composite input binding
#define S_WEAP     0x00000800ULL // Weapon #
#define S_NUM      0x00001000ULL // Numerical item
#define S_SKIP     0x00002000ULL // Cursor can't land here
#define S_KEEP     0x00004000ULL // Don't swap key out
#define S_END      0x00008000ULL // Last item in list (dummy)
#define S_LEVWARN  0x00010000ULL // killough 8/30/98: Always warn about pending change
#define S_NOSELECT 0x00020000ULL
#define S_CENTER   0x00040000ULL
#define S_FILE     0x00080000ULL // killough 10/98: Filenames
#define S_LEFTJUST 0x00100000ULL // killough 10/98: items which are left-justified
#define S_CREDIT   0x00200000ULL // killough 10/98: credit
#define S_THERMO   0x00400000ULL // Slider for choosing a value
#define S_CHOICE   0x00800000ULL // this item has several values
#define S_NAME     0x01000000ULL
#define S_RESET_Y  0x02000000ULL
#define S_STR      0x04000000ULL // need to refactor things...
#define S_NOCLEAR  0x08000000ULL
#define S_PERC     0x10000000ULL // percent
#define S_CRCHOICE 0x20000000ULL // color choice
#define S_CRBLOOD  0x40000000ULL // bloodcolor choice
#define S_FUNC     0x80000000ULL // function

// NYAN
#define S_NYAN          0x000000100000000ULL // mark nyan options
#define S_NYAN_HILITE   0x000000200000000ULL // highlight nyan options
#define S_DISABLED      0x000000400000000ULL // disabled / darken options
#define S_HIDDEN        0x000000800000000ULL // hide game-specific options
#define S_NORESET       0x000001000000000ULL // exclude from reset
#define S_TWO_LINE      0x000002000000000ULL // draw two-line option
#define S_PERC_RANGE    0x000004000000000ULL // convert config range to 0-100%
#define S_MULTIPLIER    0x000008000000000ULL // display config as a multiplier
#define S_UNBOUND       0x000010000000000ULL // allow values outside display thermo
#define S_THERMO_SML    0x000040000000000ULL // small thermo size
#define S_THERMO_MED    0x000080000000000ULL // medium thermo size

/* S_SHOWDESC  = the set of items whose description should be displayed
 * S_SHOWSET   = the set of items whose setting should be displayed
 * S_STRING    = the set of items whose settings are strings -- killough 10/98:
 * S_HASDEFPTR = the set of items whose var field points to default array
 */

#define S_SHOWDESC (S_LABEL|S_TITLE|S_YESNO|S_CRITEM|S_CRBLOOD|S_CRCHOICE|S_COLOR|S_PREV|S_NEXT|S_INPUT|S_WEAP|S_NUM|S_PERC|S_PERC_RANGE|S_FILE|S_CREDIT|S_CHOICE|S_FUNC|S_THERMO|S_NAME)

#define S_SHOWSET  (S_YESNO|S_CRITEM|S_CRBLOOD|S_CRCHOICE|S_COLOR|S_INPUT|S_WEAP|S_NUM|S_PERC|S_PERC_RANGE|S_FILE|S_CHOICE|S_FUNC|S_THERMO|S_NAME)

#define S_STRING (S_FILE|S_NAME)

#define S_HASDEFPTR (S_STRING|S_YESNO|S_NUM|S_PERC|S_PERC_RANGE|S_WEAP|S_COLOR|S_CRITEM|S_CRBLOOD|S_CRCHOICE|S_CHOICE)

/////////////////////////////
//
// booleans for setup screens
// these tell you what state the setup screens are in, and whether any of
// the overlay screens (automap colors, reset button message) should be
// displayed

static dboolean setup_active      = false; // in one of the setup screens
static dboolean setup_active_secondary = false;
static dboolean set_general_active = false;
static dboolean set_keybnd_active = false; // in key binding setup screens
static dboolean set_display_active = false;
static dboolean set_demos_active = false; // in demos setup screen
static dboolean set_compatibility_active = false;
static dboolean set_skill_builder_active = false;
static dboolean set_weapon_active = false; // in weapons setup screen
static dboolean set_auto_active   = false; // in automap setup screen
static dboolean level_table_active = false;
static dboolean setup_select      = false; // changing an item
static dboolean setup_gather      = false; // gathering keys for value
static dboolean colorbox_active   = false; // color palette being shown
static dboolean setup_reset_verify = false;
static setup_menu_t *setup_reset_item = NULL;

// submenus
static dboolean sub_advanced_audio_active = false;
static dboolean sub_mouse_active = false;
static dboolean sub_gamepad_active = false;
static dboolean sub_chasecam_active = false;
static dboolean sub_palette_active = false;
static dboolean sub_colored_blood_active = false;
static dboolean sub_trans_active = false;
static dboolean sub_statbar_color_active = false;
static dboolean sub_obituary_active = false;
static dboolean sub_announce_active = false;
static dboolean sub_exhud_active = false;
static dboolean sub_status_widgets_active = false;
static dboolean sub_crosshair_active = false;
static dboolean sub_overflows_active = false;
static dboolean sub_automap_marker_active = false;
static dboolean sub_automap_opengl_active = false;
static dboolean sub_color_active = false;

extern const char* g_menu_flat;
extern int g_menu_save_page_size;

#define QUICKSAVESLOT 0

static int messageToPrint;  // 1 = message to be printed

// CPhipps - static const
static const char* messageString; // ...and here is the message string!

static int messageLastMenuActive;

static dboolean messageNeedsInput; // timed message = no input from user

static void (*messageRoutine)(int response);

int dsda_menu_background;

static void M_DrawBackground(const char *flat)
{
  if (dsda_menu_background == MENU_BACKGROUND_TEXTURE)
    V_DrawBackgroundName(flat);
}

static const char* color_list[] = {
  "None",
  "Brick",
  "Tan",
  "Gray",
  "Green",
  "Brown",
  "Gold",
  "Red",
  "Blue",
  "Orange",
  "YELLOW",
  "LIGHT BLUE",
  "BLACK",
  "PURPLE",
  "WHITE", 
  NULL
};

static const char* bloodcolor_list[] = {
  "Default",
  "Gray",
  "Green",
  "Blue",
  "Yellow",
  "Black",
  "Purple",
  "White",
  "Orange",
  NULL
};

// we are going to be entering a savegame string

int saveStringEnter;
int saveSlot;        // which slot to save in
int saveCharIndex;   // which char we're editing
// old save description before edit
static char saveOldString[SAVESTRINGSIZE];

dboolean inhelpscreens; // indicates we are in or just left a help screen

menuactive_t menuactive;    // The menus are up

#define SKULLXOFF  -32
#define LINEHEIGHT  16

char savegamestrings[10][SAVESTRINGSIZE];

short itemOn;           // menu item skull is on (for Big Font menus)
short skullAnimCounter; // skull animation counter
short whichSkull;       // which skull to draw (he blinks)
int AnimateTime;

// graphic name of skulls

const char skullName[2][/*8*/9] = {mskull1,mskull2};

menu_t* currentMenu; // current menudef

extern menu_t InfoDef1;
extern menu_t InfoDef4;
extern menuitem_t InfoMenu4[];

static int current_page;
static int previous_page;

//
// PROTOTYPES
//
void M_NewGame(int choice);
void M_Episode(int choice);
void M_ChooseSkill(int choice);
void M_LoadGame(int choice);
void M_SaveGame(int choice);
void M_Options(int choice);
void M_EndGame(int choice);
void M_ReadThis(int choice);
void M_ReadThis2(int choice);
void M_QuitDOOM(int choice);

static void M_SfxVol(int choice);
static void M_MusicVol(int choice);
static void M_SizeDisplay(int choice);
static void M_Sound(int choice);

static void M_FinishReadThis(int choice);
static void M_FinishHelp(int choice);            // killough 10/98
static void M_LoadSelect(int choice);
static void M_SaveSelect(int choice);
static void M_ReadSaveStrings(void);
static void M_QuickSave(void);
static void M_QuickLoad(void);

static void M_DrawMainMenu(void);
static void M_DrawReadThis1(void);
static void M_DrawReadThis2(void);
static void M_DrawSkillMenu(void);
static void M_DrawEpisode(void);
static void M_DrawOptions(void);
static void M_DrawSound(void);
static void M_DrawLoad(void);
static void M_DrawSave(void);
static void M_DrawHelp (void);                                     // phares 5/04/98
static void M_DrawAd(void);

static void M_DrawSaveLoadBorder(int x,int y,dboolean selected);
static void M_DrawThermo(int x,int y,int thermWidth,int thermRange,int thermDot,int color);
static void M_DrawThermoSmall(int x, int y, int thermWidth, int thermRange, int thermDot, const setup_menu_t *setup_item);
static void M_DrawEmptyCell(menu_t *menu,int item);
static void M_DrawSelCell(menu_t *menu,int item);
static void M_WriteText(int x, int y, const char *string, int cm);
static int  M_StringWidth(const char *string);
static int  M_StringHeight(const char *string);
static void M_DrawTitle(int y, const char *text, int cm);
static void M_DrawTitleImage(int x, int y, const char *patch, const char *text, int cm);
static void M_DrawSetupResetVerify(void);
static void M_StartMessage(const char *string,void *routine,dboolean input);
static void M_StopMessage(void);

void M_ChangeMenu(menu_t *menu, menuactive_t mnact);
void M_ClearMenus (void);

static dboolean M_MenuHasMissingRequiredLumps(const menu_t *menu);
static dboolean M_MouseTabHovered(int page);

// phares 3/30/98
// prototypes added to support Setup Menus and Extended HELP screens

static void M_General(int);      // killough 10/98
static void M_KeyBindings(int choice);
static void M_Display(int);
static void M_Demos(int);
static void M_Compatibility(int);
static void M_Weapons(int);
static void M_Automap(int);
static void M_LevelTable(int);
static void M_DrawGeneral(void); // killough 10/98
static void M_DrawKeybnd(void);
static void M_DrawDisplay(void);
static void M_DrawDemos(void);
static void M_DrawCompatibility(void);
static void M_DrawSkillBuilder(void);
static void M_DrawWeapons(void);
static void M_DrawAutoMap(void);
static void M_DrawLevelTable(void);
static void M_DrawExtHelp(void);

static void CSNewGame(void);
static void CSPistolStart(void);
static void CSCurrentLoadout(void);

static int M_GetPixelWidth(const char*);
static int M_GetPixelWidthCount(const char* ch, int start_i, int n);
static void M_DrawString(int cx, int cy, int color, const char* ch);
static void M_DrawMenuString(int,int,int);
static void M_DrawStringCentered(int,int,int,const char*);

static void M_InitExtendedHelp(void);
static void M_ExtHelpNextScreen(int);
static void M_ExtHelp(int);
static int  M_GetKeyString(int,int);
static void M_InitCompStr(void);

void M_ChangeDemoSmoothTurns(void);
void M_ChangeFullScreen(void);
void M_ChangeVideoMode(void);
void M_ChangeUseGLSurface(void);

// submenus
static void M_Sub_AdvAudio(void);
static void M_Sub_Mouse(void);
static void M_Sub_Gamepad(void);
static void M_Sub_ColoredBlood(void);
static void M_Sub_Trans(void);
static void M_Sub_StatbarColor(void);
static void M_Sub_Obituary(void);
static void M_Sub_Announce(void);
static void M_Sub_ExHud(void);
static void M_Sub_StatusWidgets(void);
static void M_Sub_Crosshair(void);
static void M_Sub_Overflows(void);
static void M_Sub_AutoMapMarker(void);
static void M_Sub_AutoMapOpenGL(void);
static void M_Sub_Chasecam(void);
static void M_Sub_Palette(void);
static void M_Sub_ColorAutomap(void);
static void M_Sub_ColorMessages(void);
static void M_Sub_ColorStatusBar(void);
static void M_Sub_ColorIntermission(void);
static void M_Sub_ColorExHud(void);
static void M_Sub_ColorPowerups(void);
static void M_Sub_ColorSmallArmor(void);
static void M_Sub_ColorSmallHealth(void);
static void M_Sub_ColorSmallAmmo(void);
static void M_Sub_ColorSmallWeapon(void);
static void M_Sub_ColorSpeed(void);
static void M_Sub_ColorCommand(void);
static void M_Sub_ColorCoordinates(void);
static void M_Sub_ColorRenderStats(void);
static void M_Sub_ColorTracker(void);
static void M_Sub_ColorMenu(void);

static void M_Sub_DrawAdvAudio(void);
static void M_Sub_DrawMouse(void);
static void M_Sub_DrawGamepad(void);
static void M_Sub_DrawColoredBlood(void);
static void M_Sub_DrawTrans(void);
static void M_Sub_DrawStatbarColor(void);
static void M_Sub_DrawObituary(void);
static void M_Sub_DrawAnnounce(void);
static void M_Sub_DrawExHud(void);
static void M_Sub_DrawStatusWidgets(void);
static void M_Sub_DrawCrosshair(void);
static void M_Sub_DrawOverflows(void);
static void M_Sub_DrawAutoMapMarker(void);
static void M_Sub_DrawAutoMapOpenGL(void);
static void M_Sub_DrawChasecam(void);
static void M_Sub_DrawPalette(void);
static void M_Sub_DrawColor(void);

menu_t SkillDef;                                              // phares 5/04/98

// end of prototypes added to support Setup Menus and Extended HELP screens

static const char shiftxform[] =
{
  0,
  1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
  11, 12, 13, 14, 15, 16, 17, 18, 19, 20,
  21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
  31,
  ' ', '!', '"', '#', '$', '%', '&',
  '"', // shift-'
  '(', ')', '*', '+',
  '<', // shift-,
  '_', // shift--
  '>', // shift-.
  '?', // shift-/
  ')', // shift-0
  '!', // shift-1
  '@', // shift-2
  '#', // shift-3
  '$', // shift-4
  '%', // shift-5
  '^', // shift-6
  '&', // shift-7
  '*', // shift-8
  '(', // shift-9
  ';',
  ':', // shift-;
  '<',
  '+', // shift-=
  '>', '?', '@',
  'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
  'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
  '{', // shift-[
  '|', // shift-backslash
  '}', // shift-]
  '"', '_',
  '~', // shift-`
  'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J', 'K', 'L', 'M', 'N',
  'O', 'P', 'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X', 'Y', 'Z',
  '{', '|', '}', '~', 127
};

static int cr_logo;
static int cr_title;
static int cr_tab;
static int cr_tab_highlight;
static int cr_label;
static int cr_label_highlight;
static int cr_label_edit;
static int cr_value;
static int cr_value_highlight;
static int cr_value_edit;
static int cr_info_highlight;
static int cr_info_edit;
static int cr_warning;
static int cr_scrollbar;
static int cr_nyan_feature;

void M_LoadTextColors(void)
{
  cr_logo = dsda_TextCR(dsda_tc_menu_logo);
  cr_title = dsda_TextCR(dsda_tc_menu_title);
  cr_tab = dsda_TextCR(dsda_tc_menu_tab);
  cr_tab_highlight = dsda_TextCR(dsda_tc_menu_tab_highlight);
  cr_label = dsda_TextCR(dsda_tc_menu_label);
  cr_label_highlight = dsda_TextCR(dsda_tc_menu_label_highlight);
  cr_label_edit = dsda_TextCR(dsda_tc_menu_label_edit);
  cr_value = dsda_TextCR(dsda_tc_menu_value);
  cr_value_highlight = dsda_TextCR(dsda_tc_menu_value_highlight);
  cr_value_edit = dsda_TextCR(dsda_tc_menu_value_edit);
  cr_info_highlight = dsda_TextCR(dsda_tc_menu_info_highlight);
  cr_info_edit = dsda_TextCR(dsda_tc_menu_info_edit);
  cr_warning = dsda_TextCR(dsda_tc_menu_warning);
  cr_scrollbar = dsda_TextCR(dsda_tc_menu_scrollbar);
  cr_nyan_feature = dsda_TextCR(dsda_tc_menu_nyan_feature);
}

static const dsda_font_t *menu_font;

static void M_LoadMenuFont(void)
{
  menu_font = &hud_font;
}

/////////////////////////////////////////////////////////////////////////////
//
// DOOM MENUS
//

/////////////////////////////
//
// The menu_buffer is used to construct strings for display on the screen.

#define MENU_BUFFER_SIZE 128

static char menu_buffer[MENU_BUFFER_SIZE];

/////////////////////////////
//
// MAIN MENU
//

// main_e provides numerical values for which Big Font screen you're on

enum main_e
{
  newgame = 0,
  loadgame,
  savegame,
  options,
  readthis,
  quitdoom,
  main_end
};

//
// MainMenu is the definition of what the main menu Screen should look
// like. Each entry shows that the cursor can land on each item (1), the
// built-in graphic lump (i.e. "M_NGAME") that should be displayed,
// the program which takes over when an item is selected, and the hotkey
// associated with the item.
//

static menuitem_t MainMenu[]=
{
  { M_ITEM_ACTION, "M_NGAME",  M_NewGame,  'n', "New Game" },
  { M_ITEM_ACTION, "M_OPTION", M_Options,  'o', "Options" },
  { M_ITEM_ACTION, "M_LOADG",  M_LoadGame, 'l', "Load Game" },
  { M_ITEM_ACTION, "M_SAVEG",  M_SaveGame, 's', "Save Game" },
  { M_ITEM_ACTION, "M_RDTHIS", M_ReadThis, 'r', "Read This!" },
  { M_ITEM_ACTION, "M_QUITG",  M_QuitDOOM, 'q', "Quit Game" }
};

menu_t MainDef =
{
  main_end,       // number of menu items
  NULL,           // previous menu screen
  MainMenu,       // table that defines menu items
  M_DrawMainMenu, // drawing routine
  97,64,          // initial cursor position
  0               // last menu item the user was on
};

//
// M_DrawMainMenu
//

static void M_DrawMainMenu(void)
{
  if (raven) RETURN(MN_DrawMainMenu());
  // CPhipps - patch drawing updated
  V_DrawMenuNamePatchAnimate(94, 2, mdoom, CR_DEFAULT, VPT_STRETCH);
}

/////////////////////////////
//
// Read This! MENU 1 & 2
//

// There are no menu items on the Read This! screens, so read_e just
// provides a placeholder to maintain structure.

enum read_e
{
  rdthsempty1,
  read1_end
};

enum read_e2
{
  rdthsempty2,
  read2_end
};

enum help_e        // killough 10/98
{
  helpempty,
  help_end
};


// The definitions of the Read This! screens

static menuitem_t ReadMenu1[] =
{
  {M_ITEM_ACTION,"",M_ReadThis2,0}
};

static menuitem_t ReadMenu2[]=
{
  {M_ITEM_ACTION,"",M_FinishReadThis,0}
};

static menuitem_t HelpMenu[]=    // killough 10/98
{
  {M_ITEM_ACTION,"",M_FinishHelp,0}
};

static menu_t ReadDef1 =
{
  read1_end,
  &MainDef,
  ReadMenu1,
  M_DrawReadThis1,
  330,175,
  //280,185,              // killough 2/21/98: fix help screens
  0
};

static menu_t ReadDef2 =
{
  read2_end,
  &ReadDef1,
  ReadMenu2,
  M_DrawReadThis2,
  330,175,
  0
};

static menu_t HelpDef =           // killough 10/98
{
  help_end,
  &HelpDef,
  HelpMenu,
  M_DrawHelp,
  330,175,
  0
};

//
// M_ReadThis
//

void M_ReadThis(int choice)
{
  M_SetupNextMenu(&ReadDef1);
}

void M_ReadThis2(int choice)
{
  M_SetupNextMenu(&ReadDef2);
}

static void M_FinishReadThis(int choice)
{
  M_SetupNextMenu(&MainDef);
}

static void M_FinishHelp(int choice)        // killough 10/98
{
  M_SetupNextMenu(&MainDef);
}

//
// Read This Menus
// Had a "quick hack to fix romero bug"
//
// killough 10/98: updated with new screens

static void M_DrawReadThis1(void)
{
  inhelpscreens = true;
  // Allows use of HELP2 screen for PWADs under DOOM 1
  if (pwad_help2_check || doom_v11 || gamemode == shareware)
    M_DrawAd();
  else
    M_DrawCredits();
}

//
// Read This Menus - optional second page.
//
// killough 10/98: updated with new screens

static void M_DrawReadThis2(void)
{
  const char* helplump = (gamemode == commercial) ? help0 : help1;
  int pwadmaps = W_PWADMapsExist(); // show help screen for IWAD

  inhelpscreens = true;

  if (W_PWADLumpNameExists(helplump) || !pwadmaps)
    M_DrawHelp();
  else if (W_PWADLumpNameExists(credit))
    M_DrawCredits();
  else
    M_DrawCreditsDynamic();
}

/////////////////////////////
//
// EPISODE SELECT
//

// The definitions of the Episodes menu

menu_t EpiDef =
{
  .prevMenu = &MainDef,
  .routine = M_DrawEpisode,
  .x = 48,
  .y = 63,
};

//
//    M_Episode
//

static int chosen_episode;

static void M_DrawEpisode(void)
{
  if (raven) RETURN(MN_DrawEpisode());

  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(54, EpiDef.y - 25, "M_EPISOD", CR_DEFAULT, VPT_STRETCH);
}

void M_Episode(int choice)
{
  // Shareware now shows the episode select, but 
  // displays message when selecting other episodes.
  const char* shareware_msg = heretic ? s_HERETIC_SWSTRING : s_SWSTRING;

  if (gamemode == shareware && choice && episodes[choice].vanilla) {
    M_StartMessage(shareware_msg, NULL, false); // Ty 03/27/98 - externalized
    M_SetupNextMenu(&ReadDef1);
    return;
  }

  chosen_episode = choice;

  if (hexen) // hack hexen class as "episode menu"
    MN_UpdateClass(chosen_episode);

  M_SetupNextMenu(&SkillDef);
}

/////////////////////////////
//
// SKILL SELECT
//

// The definitions of the Skill Select menu

menu_t SkillDef =
{
  .prevMenu = &EpiDef,
  .routine = M_DrawSkillMenu,
  .x = 48,
  .y = 63,
};

//
// M_NewGame
//

static void M_DrawSkillMenu(void)
{
  if (raven) RETURN(MN_DrawSkillMenu());

  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(96, 14, "M_NEWG", CR_DEFAULT, VPT_STRETCH);
  V_DrawMenuNamePatch(54, 38, "M_SKILL", CR_DEFAULT, VPT_STRETCH);
}

void M_NewGame(int choice)
{
  if (demorecording) {  /* killough 5/26/98: exclude during demo recordings */
    M_StartMessage("you can't start a new game\n"
       "while recording a demo!\n\n"PRESSKEY,
       NULL, false); // killough 5/26/98: not externalized
    return;
  }

  // Chex Quest disabled the episode select screen, as did Doom II.
  if (num_episodes <= 1 && !hexen)
    M_SetupNextMenu(&SkillDef);
  else
    M_SetupNextMenu(&EpiDef);
}

static int chosen_skill;

static void M_FinishGameSelection(void)
{
  int episode, map;

  if (num_episodes)
  {
    episode = episodes[chosen_episode].start_episode;
    map = episodes[chosen_episode].start_map;
  }
  else
  {
    episode = 1;
    map = 1;
  }

  G_DeferedInitNew(chosen_skill, episode, map);

  if (hexen)
    SB_SetClassData();

  M_ClearMenus();
}

// CPhipps - static
static void M_VerifySkill(dboolean affirmative)
{
  if (!affirmative)
    return;

  M_FinishGameSelection();
}

void M_ChooseSkill(int choice)
{
  extern skill_info_t *skill_infos;

  chosen_skill = choice;

  if (choice < num_skills && skill_infos[choice].flags & SI_MUST_CONFIRM)
  {
    const char* message;

    if (skill_infos[choice].must_confirm)
      message = skill_infos[choice].must_confirm;
    else
      message = s_NIGHTMARE; // Ty 03/27/98 - externalized

    M_StartMessage(message, M_VerifySkill, true);
    M_SetupNextMenu(&ReadDef1); // Clear in-menu variables when "no" or "ESC"

    return;
  }

  M_FinishGameSelection();
}

/////////////////////////////
//
// LOAD GAME MENU
//

// numerical values for the Load Game slots

enum load_e
{
  load1,
  load2,
  load3,
  load4,
  load5,
  load6,
  load7,
  load_end
};

static int current_save_page = 1; // 0 is the quicksaves page
static int current_save_item = 0;

const int save_page_limit = 17;
const char *saves_pages[] =
{
  "Q", "1", "2", "3",
  "4", "5", "6", "7",
  "8", "9", "10", "11",
  "12", "13", "14", "15",
  "16", NULL
};

// The definitions of the Load Game screen

menuitem_t LoadMenue[]=
{
  { M_ITEM_ACTION, "", M_LoadSelect, '1' },
  { M_ITEM_ACTION, "", M_LoadSelect, '2' },
  { M_ITEM_ACTION, "", M_LoadSelect, '3' },
  { M_ITEM_ACTION, "", M_LoadSelect, '4' },
  { M_ITEM_ACTION, "", M_LoadSelect, '5' },
  { M_ITEM_ACTION, "", M_LoadSelect, '6' },
  { M_ITEM_ACTION, "", M_LoadSelect, '7' }, //jff 3/15/98 extend number of slots
  { M_ITEM_ACTION, "", M_LoadSelect, '8' },
};

menu_t LoadDef =
{
  load_end,
  &MainDef,
  LoadMenue,
  M_DrawLoad,
  80,34, //jff 3/15/98 move menu up
  0
};

#define LOADGRAPHIC_Y 8

// [FG] delete a savegame

dboolean delete_verify = false;

static void M_DeleteSaveGame(int slot)
{
  char *name;

  if (dsda_LastSaveSlot() == slot)
    dsda_ResetLastSaveSlot();

  name = dsda_SaveGameName(slot, false);
  remove(name);
  Z_Free(name);

  M_ReadSaveStrings();
}

//
// Load/Save Highlight
//

static dboolean M_FileSlotEnabled(int menu, int item)
{
  // Disable unsaved slots
  if (menu == MN_LOAD)
    return LoadMenue[item].status == M_ITEM_ACTION;

  // Disable quicksave page items
  if (menu == MN_SAVE)
    return current_page != 0;

  return false;
}

dboolean M_MenuItemHighlighted(int item)
{
  // Mouse highlight is always enabled
  if (M_MouseHovered(item))
    return true;

  // Keyboard highlight is optional
  if (item == itemOn && dsda_IntConfig(nyan_config_extra_menu_highlights))
    return true;

  return false;
}

dboolean M_FileBoxSelected(int menu, int item)
{
  // Disabled slots never highlight
  if (!M_FileSlotEnabled(menu, item))
    return false;

  // Mouse / keyboard highlight
  return M_MenuItemHighlighted(item);
}

int M_FileTextColor(int menu, int item)
{
  return M_FileSlotEnabled(menu, item) ? CR_DEFAULT : CR_DARKEN;
}

//
// Highlight functions
//

int M_HighlightColor(dboolean highlight, int color)
{
  if (highlight &&
      color >= CR_DEFAULT && color < CR_HUD_LIMIT)
    return CR_LIGHTEN + color;

  return color;
}

int M_AddColorFlag(int color)
{
  return color != CR_DEFAULT ? VPT_COLOR : VPT_NONE;
}

//
// M_LoadGame & Cie.
//

static void M_DrawLoad(void)
{
  int i;
  current_save_page = current_page;
  current_save_item = itemOn;

  if (raven) RETURN(MN_DrawLoad());

  //jff 3/15/98 use symbolic load position
  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(72 ,LOADGRAPHIC_Y, "M_LOADG", CR_DEFAULT, VPT_STRETCH);
  for (i = 0 ; i < load_end ; i++) {
    dboolean selected   = M_FileBoxSelected(MN_LOAD, i);
    int textcolor       = M_HighlightColor(selected, M_FileTextColor(MN_LOAD, i));

    M_DrawSaveLoadBorder(LoadDef.x,LoadDef.y+LINEHEIGHT*i,selected);
    M_WriteText(LoadDef.x,LoadDef.y+LINEHEIGHT*i,savegamestrings[i],textcolor);
  }

  M_DrawTabs(saves_pages, 5, 145);

  if (delete_verify)
    M_DrawDelVerify();
}

//
// Draw border for the savegame description
//

static void M_DrawSaveLoadBorder(int x,int y,dboolean selected)
{
  int i;
  int color = M_HighlightColor(selected, CR_DEFAULT);
  int flags = VPT_STRETCH | M_AddColorFlag(color);

  V_DrawMenuNamePatch(x-8, y+7, "M_LSLEFT", color, flags);

  for (i = 0 ; i < 24 ; i++)
    {
      V_DrawMenuNamePatch(x, y+7, "M_LSCNTR", color, flags);
      x += 8;
    }

  V_DrawMenuNamePatch(x, y+7, "M_LSRGHT", color, flags);
}

//
// User wants to load this game
//

void M_LoadSelect(int choice)
{
  if (!dsda_AllowMenuLoad(choice + current_page * g_menu_save_page_size))
  {
    M_StartMessage(
      "you can't load this game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  // CPhipps - Modified so savegame filename is worked out only internal
  //  to g_game.c, this only passes the slot.

  // killough 3/16/98, 5/15/98: add slot, cmd
  G_LoadGame(choice + current_page * g_menu_save_page_size, false);
  M_ClearMenus();
}

//
// killough 5/15/98: add forced loadgames
//

static char *forced_loadgame_message;

static void M_VerifyForcedLoadGame(dboolean affirmative)
{
  if (affirmative)
    G_ForcedLoadGame();
  Z_Free(forced_loadgame_message);    // free the message Z_Strdup()'ed below
  M_ClearMenus();
}

void M_ForcedLoadGame(const char *msg)
{
  forced_loadgame_message = Z_Strdup(msg); // Z_Free()'d above
  M_StartMessage(forced_loadgame_message, M_VerifyForcedLoadGame, true);
}

void M_ShowLegacySaveMessage(void)
{
  M_StartMessage("This save uses an incompatible save format.\n\n"PRESSKEY, NULL, false);
}

//
// Selected from DOOM menu
//

void M_LoadGame (int choice)
{
  delete_verify = false;

  if (!dsda_AllowAnyMenuLoad())
  {
    M_StartMessage(
      "you can't load a game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  M_SetupNextMenu(&LoadDef);
  current_page = current_save_page;
  itemOn = current_save_item;
  M_ReadSaveStrings();
}

/////////////////////////////
//
// SAVE GAME MENU
//

// The definitions of the Save Game screen

static menuitem_t SaveMenu[]=
{
  { M_ITEM_ACTION, "", M_SaveSelect, '1' },
  { M_ITEM_ACTION, "", M_SaveSelect, '2' },
  { M_ITEM_ACTION, "", M_SaveSelect, '3' },
  { M_ITEM_ACTION, "", M_SaveSelect, '4' },
  { M_ITEM_ACTION, "", M_SaveSelect, '5' },
  { M_ITEM_ACTION, "", M_SaveSelect, '6' },
  { M_ITEM_ACTION, "", M_SaveSelect, '7' }, //jff 3/15/98 extend number of slots
  { M_ITEM_ACTION, "", M_SaveSelect, '8' },
};

menu_t SaveDef =
{
  load_end, // same number of slots as the Load Game screen
  &MainDef,
  SaveMenu,
  M_DrawSave,
  80,34, //jff 3/15/98 move menu up
  0
};

//
// M_ReadSaveStrings
//  read the strings from the savegame files
//
static void M_ReadSaveStrings(void)
{
  int i;

  for (i = 0 ; i < load_end ; i++) {
    char *name;               // killough 3/22/98
    FILE *fp;  // killough 11/98: change to use stdio

    // killough 3/22/98
    name = dsda_SaveGameName(i + current_page * g_menu_save_page_size, false);

    fp = M_OpenFile(name,"rb");
    Z_Free(name);

    if (!fp || !fread(&savegamestrings[i], SAVESTRINGSIZE, 1, fp))
    {
      strcpy(&savegamestrings[i][0],s_EMPTYSTRING); // Ty 03/27/98 - externalized
      LoadMenue[i].status = M_ITEM_INACTIVE;
    }
    else
    {
      LoadMenue[i].status = M_ITEM_ACTION;
    }

    if (fp)
    {
      fclose(fp);
    }
  }
}

#define SLOT_SCAN_MAX 112

static int M_AutoSaveSlot(const char *target_name)
{
  char name_in_file[SAVESTRINGSIZE];
  char slots[SLOT_SCAN_MAX] = { 0 };
  int return_slot = -1;
  glob_t *glob;
  FILE *fp;
  const char *file_name;
  int i;

  // First page is reserved to quicksaves
  for (i = 0; i < g_menu_save_page_size; i++)
    slots[i] = 1;

  glob = I_StartGlob(dsda_SaveDir(), "*savegame*.dsg", 0);
  while (return_slot < 0)
  {
    file_name = I_NextGlob(glob);
    if (!file_name)
      break;

    fp = M_OpenFile(file_name, "rb");
    if (fp)
    {
      int slot;

      if (sscanf(dsda_BaseName(file_name), "%*[^0-9]%d.dsg", &slot))
      {
        if (slot < SLOT_SCAN_MAX)
          slots[slot] = 1;

        if (fread(name_in_file, SAVESTRINGSIZE, 1, fp) && !strcmp(name_in_file, target_name))
        {
          return_slot = slot;
          slots[slot] = 0;
        }
      }

      fclose(fp);
    }
  }

  I_EndGlob(glob);

  if (return_slot < 0)
    return_slot = (int)strnlen(slots, SLOT_SCAN_MAX);

  if (slots[return_slot] == 1)
    return_slot = -1;

  return return_slot;
}

void M_AutoSave(void)
{
  int slot;
  char target_name[SAVESTRINGSIZE];

  snprintf(target_name, SAVESTRINGSIZE, "auto-%s", dsda_MapLumpName(gameepisode, gamemap));

  slot = M_AutoSaveSlot(target_name);
  G_SaveGame(slot, target_name);
  doom_printf("autosave");
}

//
//  M_SaveGame & Cie.
//
static void M_DrawSave(void)
{
  int i;
  current_save_page = current_page;
  current_save_item = itemOn;

  if (raven) RETURN(MN_DrawSave());

  //jff 3/15/98 use symbolic load position
  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(72, LOADGRAPHIC_Y, "M_SAVEG", CR_DEFAULT, VPT_STRETCH);
  for (i = 0 ; i < load_end ; i++)
    {
    dboolean selected   = M_FileBoxSelected(MN_SAVE, i);
    int textcolor       = M_HighlightColor(selected, M_FileTextColor(MN_SAVE, i));

    M_DrawSaveLoadBorder(SaveDef.x,SaveDef.y+LINEHEIGHT*i,selected);
    M_WriteText(SaveDef.x,SaveDef.y+LINEHEIGHT*i,savegamestrings[i],textcolor);
    }

  M_DrawTabs(saves_pages, 5, 145);

  if (saveStringEnter)
    {
    i = M_StringWidth(savegamestrings[saveSlot]);
    M_WriteText(SaveDef.x + i,SaveDef.y+LINEHEIGHT*saveSlot,"_", CR_DEFAULT);
    }

  if (delete_verify)
    M_DrawDelVerify();
}

//
// M_Responder calls this when user is finished
//
static void M_DoSave(int choice)
{
  G_SaveGame(choice + current_page * g_menu_save_page_size, savegamestrings[choice]);
  M_ClearMenus();
}

//
// User wants to save. Start string input for M_Responder
//
static inline dboolean IsMapName(char *str)
{
    if (strlen(str) == 4 &&
        str[0] == 'E' && isdigit(str[1]) &&
        str[2] == 'M' && isdigit(str[3]))
    {
        return true;
    }

    if (strlen(str) == 5 &&
        str[0] == 'M' && str[1] == 'A' && str[2] == 'P' &&
        isdigit(str[3]) && isdigit(str[4]))
    {
        return true;
    }

    return false;
}

static void M_SaveSelect(int choice)
{
  if (current_save_page == 0)
    return;

  // we are going to be intercepting all chars
  saveStringEnter = 1;

  saveSlot = choice;
  strcpy(saveOldString,savegamestrings[choice]);
  if (!strcmp(savegamestrings[choice],s_EMPTYSTRING) || // Ty 03/27/98 - externalized
      IsMapName(savegamestrings[choice]))
  {
    snprintf(savegamestrings[choice], SAVESTRINGSIZE, "%s", dsda_MapLumpName(gameepisode, gamemap));
    savegamestrings[choice][SAVESTRINGSIZE - 1] = 0;
  }
  saveCharIndex = (int)strlen(savegamestrings[choice]);
}

//
// Selected from DOOM menu
//
void M_SaveGame (int choice)
{
  delete_verify = false;

  if (gamestate != GS_LEVEL)
  {
    M_StartMessage(s_SAVEDEAD,NULL,false); // Ty 03/27/98 - externalized
    return;
  }

  if (!dsda_AllowAnyMenuSave())
  {
    M_StartMessage(
      "you can't save the game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  if (dsda_DisableSaveAfterDeath())
  {
    M_StartMessage(
      "you can't save the game\n"
      "when you're dead!\n\n"PRESSKEY,
      NULL, false);
    return;
  }

  M_SetupNextMenu(&SaveDef);
  current_page = current_save_page;
  itemOn = current_save_item;
  M_ReadSaveStrings();
}

/////////////////////////////
//
// OPTIONS MENU
//

// numerical values for the Options menu items

enum options_e
{
  opt_general, // killough 10/98
  opt_bindings,
  opt_display,
  opt_demos,
  opt_compatibility,
  opt_weapons,
  opt_automap,
  // opt_soundvol,
  opt_level_table,
  opt_end
};

// The definitions of the Options menu

static menuitem_t OptionsMenu[]=
{
  { M_ITEM_ACTION, "M_GENERL", M_General, 'g', "General" }, // killough 10/98
  { M_ITEM_ACTION, "M_KEYBND", M_KeyBindings,'k', "Key Bindings" },
  { M_ITEM_ACTION, "M_DSPLAY", M_Display, 'd', "Display" },
  { M_ITEM_ACTION, "M_DEMOS", M_Demos, 'm', "Demos" },
  { M_ITEM_ACTION, "M_COMP", M_Compatibility, 'c', "Compatibility" },
  { M_ITEM_ACTION, "M_WEAP", M_Weapons, 'w', "Weapons" },
  { M_ITEM_ACTION, "M_AUTO", M_Automap, 'a', "Automap" },
  // { M_ITEM_ACTION, "M_SVOL", M_Sound, 's', "Sound Volume" }, only available using the keybind
  { M_ITEM_ACTION, "M_LVLTBL", M_LevelTable, 'l', "Level Table" },
};

menu_t OptionsDef =
{
  opt_end,
  &MainDef,
  OptionsMenu,
  M_DrawOptions,
  60,37,
  0
};

//
// M_Options
//

static void M_DrawOptions(void)
{
  if (raven) RETURN(MN_DrawOptions());

  // CPhipps - patch drawing updated
  // proff/nicolas 09/20/98 -- changed for hi-res
  V_DrawMenuNamePatch(108, 15, "M_OPTTTL", CR_DEFAULT, VPT_STRETCH);
}

void M_Options(int choice)
{
  M_SetupNextMenu(&OptionsDef);
}

/////////////////////////////
//
// M_QuitDOOM
//
int quitsounds[8] =
{
  sfx_pldeth,
  sfx_dmpain,
  sfx_popain,
  sfx_slop,
  sfx_telept,
  sfx_posit1,
  sfx_posit3,
  sfx_sgtatk
};

int quitsounds2[8] =
{
  sfx_vilact,
  sfx_getpow,
  sfx_boscub,
  sfx_slop,
  sfx_skeswg,
  sfx_kntdth,
  sfx_bspact,
  sfx_sgtatk
};

static void M_QuitResponse(dboolean affirmative)
{
  if (!affirmative)
    return;

  if (!netgame // killough 12/98
      && !nosfxparm
      && dsda_PlayQuitSounds())
  {
    int i;

    if (gamemode == commercial)
      S_StartImportantVoidSound(quitsounds2[(gametic>>2)&7]);
    else
      S_StartImportantVoidSound(quitsounds[(gametic>>2)&7]);

    // wait till all sounds stopped or 3 seconds are over
    i = 30;
    while (i > 0) {
      I_uSleep(100000); // CPhipps - don't thrash cpu in this loop
      if (!I_AnySoundStillPlaying())
        break;
      i--;
    }
  }

  //e6y: I_SafeExit instead of exit - prevent recursive exits
  I_SafeExit(0); // killough
}

void M_QuitDOOM(int choice)
{
  static char endstring[160];
  setup_active = false;
  currentMenu = NULL;

  // We pick index 0 which is language sensitive,
  // or one at random, between 1 and maximum number.
  // Ty 03/27/98 - externalized DOSY as a string s_DOSY that's in the sprintf
  if (language != english)
    snprintf(endstring, sizeof(endstring), "%s\n\n%s",s_DOSY, *endmsg[0] );
  else         // killough 1/18/98: fix endgame message calculation:
    snprintf(endstring, sizeof(endstring), "%s\n\n%s", !raven ? *endmsg[gametic%(NUM_QUITMESSAGES-1)+1] : s_HERETIC_RAVENQUITMSG, s_DOSY);

  if (dsda_SkipQuitPrompt())
    M_QuitResponse(true);
  else
    M_StartMessage(endstring,M_QuitResponse,true);
}

/////////////////////////////
//
// SOUND VOLUME MENU
//

// numerical values for the Sound Volume menu items
// The 'empty' slots are where the sliding scales appear.

enum sound_e
{
  sfx_vol,
  sfx_empty1,
  music_vol,
  sfx_empty2,
  sound_end
};

// The definitions of the Sound Volume menu

menuitem_t SoundMenu[]=
{
  {  M_ITEM_THERMO, "M_SFXVOL", M_SfxVol, 's' },
  {  M_ITEM_SKIP, "", 0 },
  {  M_ITEM_THERMO, "M_MUSVOL", M_MusicVol, 'm' },
  {  M_ITEM_SKIP, "", 0 }
};

menu_t SoundDef =
{
  sound_end,
  &MainDef,
  SoundMenu,
  M_DrawSound,
  80,64,
  0
};

//
// Change Sfx & Music volumes
//

static void M_DrawSound(void)
{
  char num[4];

  if (raven) RETURN(MN_DrawSound());

  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(60, 38, "M_SVOL", CR_DEFAULT, VPT_STRETCH);

  M_DrawThermoBig(SoundDef.x,SoundDef.y+LINEHEIGHT*(sfx_vol+1),16,16,snd_SfxVolume,sfx_vol);
  snprintf(num, sizeof(num), "%3d", snd_SfxVolume);
  strcpy(menu_buffer, num);
  M_DrawMenuString(SoundDef.x + 150, SoundDef.y+LINEHEIGHT*(sfx_vol+1) + 3, cr_value_edit);

  M_DrawThermoBig(SoundDef.x,SoundDef.y+LINEHEIGHT*(music_vol+1),16,16,snd_MusicVolume,music_vol);
  snprintf(num, sizeof(num), "%3d", snd_MusicVolume);
  strcpy(menu_buffer, num);
  M_DrawMenuString(SoundDef.x + 150, SoundDef.y+LINEHEIGHT*(music_vol+1) + 3, cr_value_edit);
}

static void M_Sound(int choice)
{
  M_SetupNextMenu(&SoundDef);
}

static void M_SfxVol(int choice)
{
  switch(choice)
  {
    case 0:
      if (dsda_IntConfig(dsda_config_sfx_volume) > 0)
        dsda_DecrementIntConfig(dsda_config_sfx_volume, true);
      break;
    case 1:
      dsda_IncrementIntConfig(dsda_config_sfx_volume, true);
      break;
  }

  // Unmute the sfx if we are adjusting the volume
  if (dsda_IntConfig(dsda_config_mute_sfx))
    dsda_ToggleConfig(dsda_config_mute_sfx, true);
}

static void M_MusicVol(int choice)
{
  switch(choice)
  {
    case 0:
      if (dsda_IntConfig(dsda_config_music_volume) > 0)
        dsda_DecrementIntConfig(dsda_config_music_volume, true);
      break;
    case 1:
      dsda_IncrementIntConfig(dsda_config_music_volume, true);
      break;
  }

  // Unmute the music if we are adjusting the volume
  if (dsda_IntConfig(dsda_config_mute_music))
    dsda_ToggleConfig(dsda_config_mute_music, true);
}

/////////////////////////////
//
//    M_QuickSave
//

static void M_QuickSave(void)
{
  int i;
  char description[SAVESTRINGSIZE];
  time_t now;
  struct tm *timeinfo;

  if (gamestate != GS_LEVEL)
    return;

  if (!dsda_AllowAnyMenuSave())
  {
    M_StartMessage(
      "you can't save the game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  if (dsda_DisableSaveAfterDeath())
  {
    return;
  }

  // Move all quicksaves downwards to make space for a new one
  M_DeleteSaveGame(g_menu_save_page_size - 1);
  for (i = g_menu_save_page_size - 2; i >= 0; i--)
  {
    char *oldname = dsda_SaveGameName(i, false);
    char *newname = dsda_SaveGameName(i + 1, false);

    rename(oldname, newname);

    Z_Free(oldname);
    Z_Free(newname);
  }

  time (&now);
  timeinfo = localtime (&now);

  strftime(description, sizeof(description), "%x %X", timeinfo);

  G_SaveGame(QUICKSAVESLOT, description);
  doom_printf("quicksave.");

  M_ReadSaveStrings();
}

/////////////////////////////
//
// M_QuickLoad
//

static void M_QuickLoad(void)
{
  char *name;

  if (!dsda_AllowAnyMenuLoad())
  {
    M_StartMessage(
      "you can't load a game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  if (!dsda_AllowMenuLoad(QUICKSAVESLOT))
  {
    M_StartMessage(
      "you can't load this game\n"
      "under these conditions!\n\n"PRESSKEY,
      NULL, false); // killough 5/26/98: not externalized
    return;
  }

  name = dsda_SaveGameName(QUICKSAVESLOT, false);

  if (M_FileExists(name))
  {
    G_LoadGame(QUICKSAVESLOT, false);
    doom_printf("quickload.");
  }
  else
  {
    doom_printf("no save file.");
  }

  Z_Free(name);
}

/////////////////////////////
//
// M_EndGame
//

static void M_EndGameResponse(dboolean affirmative)
{
  if (!affirmative)
    return;

  // killough 5/26/98: make endgame quit if recording or playing back demo
  if (demorecording || userplayback)
    G_CheckDemoStatus();

  currentMenu->lastOn = itemOn;
  M_ClearMenus ();
  D_StartTitle ();
}

void M_EndGame(int choice)
{
  if (netgame)
    {
    M_StartMessage(s_NETEND,NULL,false); // Ty 03/27/98 - externalized
    return;
    }
  M_StartMessage(s_ENDGAME,M_EndGameResponse,true); // Ty 03/27/98 - externalized
}

void M_ChangeMessages(void)
{
  if (!dsda_ShowMessages())
    dsda_AddUnblockableMessage(g_msgoff);
  else
    dsda_AddMessage(g_msgon);
}

/////////////////////////////
//
// CHANGE DISPLAY SIZE
//
// jff 2/23/98 restored to pre-HUD state
// hud_active controlled soley by F5=key_detail (key_hud)
// hud_displayed is toggled by + or = in fullscreen
// hud_displayed is cleared by -

static void M_SizeDisplay(int choice)
{
  int screenblocks;

  screenblocks = R_ViewSize();

  switch(choice) {
    case 0:
      if (screenblocks > 3)
        dsda_DecrementIntConfig(dsda_config_screenblocks, true);
      break;
    case 1:
      if (screenblocks < 11)
        dsda_IncrementIntConfig(dsda_config_screenblocks, true);
      else
        dsda_ToggleConfig(dsda_config_hud_displayed, true);
      break;
    case 2:
      if (screenblocks < 11) {
        dsda_UpdateIntConfig(dsda_config_screenblocks, 11, true);
        dsda_UpdateIntConfig(dsda_config_hud_displayed, true, true);
      }
      else {
        dsda_ToggleConfig(dsda_config_hud_displayed, true);
        if (dsda_IntConfig(dsda_config_hud_displayed))
          dsda_DecrementIntConfig(dsda_config_screenblocks, true);
      }
      break;
  }
}

//
// End of Original Menus
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// SETUP MENU (phares)
//
// We've added a set of Setup Screens from which you can configure a number
// of variables w/o having to restart the game. There are 7 screens:
//
//    Key Bindings
//    Weapons
//    Status Bar / HUD
//    Automap
//
// killough 10/98: added Compatibility and General menus
//

/////////////////////////////
//
// set_menu_itemon is an index that starts at zero, and tells you which
// item on the current screen the cursor is sitting on.
//
// current_setup_menu is a pointer to the current setup menu table.

static int set_menu_itemon; // which setup item is selected?   // phares 3/98
static setup_menu_t* current_setup_menu; // points to current setup menu table
static dboolean *current_setup_flag;
static menu_t *current_menu;

typedef struct
{
  const char **labels;
  int visible_tabs;
  setup_menu_t **pages;
} setup_page_context_t;

static setup_page_context_t setup_page_context;
static setup_page_context_t prev_setup_page_context;

static void M_ClearSetupPageContext(void)
{
  setup_page_context.labels = NULL;
  setup_page_context.visible_tabs = 0;
  setup_page_context.pages = NULL;
}

static void M_SetSetupPageContext(const char **labels, int visible_tabs,
                                  setup_menu_t **pages)
{
  setup_page_context.labels = labels;
  setup_page_context.visible_tabs = visible_tabs;
  setup_page_context.pages = pages;
}


// Stuff for sub setup menus
static int prev_menu_itemon;
static setup_menu_t *prev_setup_menu;
static dboolean *prev_setup_flag;
static menu_t *prev_menu;

// Negative keeps the selection-driven scroll used by keyboard navigation.
#define KEYBOARD_NAV -1
static int menu_mouse_setup_scroll = KEYBOARD_NAV;

///////////////////////////
//
// Hide Items from the menu per game
//

static dboolean M_GameDisabled(const setup_menu_t *s)
{
  if (!s->m_game)
    return false;

  return !(s->m_game & (heretic ? g_heretic :
                        hexen   ? g_hexen :
                                  g_doom));
}

static dboolean M_ItemHidden(const setup_menu_t *s)
{
  return !dsda_IntConfig(dsda_config_show_all_game_specific_options) && M_GameDisabled(s);
}

static void M_UpdateHiddenFlags(setup_menu_t *s)
{
  while (!(s->m_flags & S_END))
  {
    if (s->m_flags & S_HIDDEN)
      s->m_flags &= ~(S_HIDDEN | S_SKIP | S_NOSELECT);

    if (!(s->m_flags & (S_SKIP | S_NOSELECT)) && M_ItemHidden(s))
      s->m_flags |= S_HIDDEN | S_SKIP | S_NOSELECT;

    s++;
  }
}

static void M_TrackLastPage(menu_t *menu, dboolean *setup_flag, setup_menu_t *setup_menu)
{
  prev_menu = current_menu;
  prev_setup_flag = current_setup_flag;
  prev_setup_menu = current_setup_menu;

  current_menu = menu;
  current_setup_flag = setup_flag;
  current_setup_menu = setup_menu;
}

// save the setup menu's itemon value in the S_END element's x coordinate

static int M_GetSetupMenuItemOn (void)
{
  const setup_menu_t* menu = current_setup_menu;
  int itemon = 0;

  if (menu)
  {
    while (!(menu->m_flags & S_END))
      menu++;

    itemon = menu->m_x;

    // If saved item is on a now hidden/skipped spot
    // wrap back to the first available item.
    while (!(current_setup_menu[itemon].m_flags & S_END) &&
           (current_setup_menu[itemon].m_flags & S_SKIP))
      itemon++;

    // If saved item was hidden/skipped near the end,
    // wrap back to the first available item.
    if (current_setup_menu[itemon].m_flags & S_END)
    {
      itemon = 0;

      while (!(current_setup_menu[itemon].m_flags & S_END) &&
            (current_setup_menu[itemon].m_flags & S_SKIP))
        itemon++;
    }

    return itemon;
  }

  return 0;
}

static void M_SetSetupMenuItemOn (const int x)
{
  setup_menu_t* menu = current_setup_menu;

  if (menu)
  {
    while (!(menu->m_flags & S_END))
      menu++;

    menu->m_x = x;
  }
}

static dboolean M_ItemSelected(const setup_menu_t *s)
{
    menu_flags_t flags = s->m_flags;

    if (s == current_setup_menu + set_menu_itemon && whichSkull && !(flags & S_NOSELECT))
      return true;

    return false;
}

static void M_CopyText(char *dest, size_t dest_size, const char *src)
{
  if (dest_size)
    snprintf(dest, dest_size, "%s", src ? src : "");
}

static void M_AppendText(char *dest, size_t dest_size, const char *src)
{
  size_t len;

  if (!dest_size || !src)
    return;

  len = strlen(dest);
  if (len < dest_size)
    snprintf(dest + len, dest_size - len, "%s", src);
}

dboolean M_ShowBlinkingArrowRight(const setup_menu_t *s)
{
  return M_ItemSelected(s) && !setup_select;
}

static void M_BlinkingArrowRightAdv(const setup_menu_t *s, char *text, size_t text_size)
{
  if (M_ShowBlinkingArrowRight(s))
    M_AppendText(text, text_size, " <");
}

#define M_BlinkingArrowRight(x) \
  (M_BlinkingArrowRightAdv((x), menu_buffer, sizeof(menu_buffer)))

static void M_UpdateSetupMenu(setup_menu_t *new_setup_menu)
{
  menu_mouse_setup_scroll = KEYBOARD_NAV;
  current_setup_menu = new_setup_menu;
  M_UpdateHiddenFlags(current_setup_menu);
  set_menu_itemon = M_GetSetupMenuItemOn();
  if (current_setup_menu[set_menu_itemon].m_flags & S_NOSELECT)
    return;
  while (current_setup_menu[set_menu_itemon++].m_flags & S_SKIP);
  current_setup_menu[--set_menu_itemon].m_flags |= S_HILITE;
}

void M_RefreshGameSpecificMenuOptions()
{
  if (current_setup_menu)
  {
    M_SetSetupMenuItemOn(set_menu_itemon);
    M_UpdateSetupMenu(current_setup_menu);
  }
}

/////////////////////////////
//
// M_DoNothing does just that: nothing. Just a placeholder.

static void M_DoNothing(int choice)
{
}

/////////////////////////////
//
// Items needed to satisfy the 'Big Font' menu structures:
//
// the generic_setup_e enum mimics the 'Big Font' menu structures, but
// means nothing to the Setup Menus.

enum generic_setup_e
{
  generic_setupempty1,
  generic_setup_end
};

// Generic_Setup is a do-nothing definition that the mainstream Menu code
// can understand, while the Setup Menu code is working. Another placeholder.

static menuitem_t Generic_Setup[] =
{
  {M_ITEM_ACTION,"",M_DoNothing,0}
};

static menu_t GeneralDef =                                           // killough 10/98
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawGeneral,
  34,5,      // skull drawn here
  0
};

static menu_t KeybndDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawKeybnd,
  34,5,      // skull drawn here
  0
};

static menu_t DisplayDef =                                           // killough 10/98
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawDisplay,
  34,5,      // skull drawn here
  0
};

static menu_t SubAdvAudioDef =
{
  generic_setup_end,
  &GeneralDef,
  Generic_Setup,
  M_Sub_DrawAdvAudio,
  34,5,      // skull drawn here
  0
};

static menu_t SubMouseDef =
{
  generic_setup_end,
  &GeneralDef,
  Generic_Setup,
  M_Sub_DrawMouse,
  34,5,      // skull drawn here
  0
};

static menu_t SubGamepadDef =
{
  generic_setup_end,
  &GeneralDef,
  Generic_Setup,
  M_Sub_DrawGamepad,
  34,5,      // skull drawn here
  0
};

static menu_t SubChasecamDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawChasecam,
  34,5,      // skull drawn here
  0
};

static menu_t SubPaletteDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawPalette,
  34,5,      // skull drawn here
  0
};

static menu_t SubColoredBloodDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawColoredBlood,
  34,5,      // skull drawn here
  0
};

static menu_t SubTransDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawTrans,
  34,5,      // skull drawn here
  0
};

static menu_t SubStatbarColorDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawStatbarColor,
  34,5,      // skull drawn here
  0
};

static menu_t SubColorDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawColor,
  34,5,      // skull drawn here
  0
};

static menu_t SubObituaryDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawObituary,
  34,5,      // skull drawn here
  0
};

static menu_t SubAnnounceDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawAnnounce,
  34,5,      // skull drawn here
  0
};

static menu_t SubExHudDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawExHud,
  34,5,      // skull drawn here
  0
};

static menu_t SubStatusWidgetsDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawStatusWidgets,
  34,5,      // skull drawn here
  0
};

static menu_t SubCrosshairDef =
{
  generic_setup_end,
  &DisplayDef,
  Generic_Setup,
  M_Sub_DrawCrosshair,
  34,5,      // skull drawn here
  0
};

static menu_t DemosDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawDemos,
  34,5,      // skull drawn here
  0
};

static menu_t CompatibilityDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawCompatibility,
  34,5,      // skull drawn here
  0
};

static menu_t OverflowsDef =
{
  generic_setup_end,
  &CompatibilityDef,
  Generic_Setup,
  M_Sub_DrawOverflows,
  34,5,      // skull drawn here
  0
};

static menu_t SkillBuilderDef =
{
  generic_setup_end,
  &SkillDef,
  Generic_Setup,
  M_DrawSkillBuilder,
  34,5,      // skull drawn here
  0
};

static menu_t WeaponDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawWeapons,
  34,5,      // skull drawn here
  0
};

static menu_t AutoMapDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawAutoMap,
  34,5,      // skull drawn here
  0
};

static menu_t SubAutoMapMarkerDef =
{
  generic_setup_end,
  &GeneralDef,
  Generic_Setup,
  M_Sub_DrawAutoMapMarker,
  34,5,      // skull drawn here
  0
};

static menu_t SubAutoMapOpenGLDef =
{
  generic_setup_end,
  &GeneralDef,
  Generic_Setup,
  M_Sub_DrawAutoMapOpenGL,
  34,5,      // skull drawn here
  0
};

static menu_t LevelTableDef =
{
  generic_setup_end,
  &OptionsDef,
  Generic_Setup,
  M_DrawLevelTable,
  34,5,      // skull drawn here
  0
};

// Data used by the Automap color selection code

#define CHIP_SIZE 8 // size of color block for colored items

#define COLORPALXORIG ((320 - 16*(CHIP_SIZE))/2)
#define COLORPALYORIG ((200 - 16*(CHIP_SIZE))/2)

#define TABS_Y 20
#define DEFAULT_LIST_Y (TABS_Y + 14)

// Data used by the string editing code

#define ENTRY_STRING_BFR_SIZE 128

// strings must fit in this screen space
// killough 10/98: reduced, for more general uses
#define MAXENTRYWIDTH         320
#define MAXSTRINGWIDTH        300

static int entry_index;
static char entry_string_index[ENTRY_STRING_BFR_SIZE]; // points to new strings while editing
static int choice_value;


/////////////////////////////
//
// M_ItemDisabled
//
// Disable certain menu options based on various conditions:
// StrictMode, Complevel, and more!
//
//

#define SOFTWARE_MODE 0
#define OPENGL_MODE   1
#define MIDI_FLUIDSYNTH 0

static dboolean M_DependantDisabled(const setup_menu_t* s)
{
  if (s->dependents != NULL && s->dependent_num > 0)
  {
    for (int i = 0; i < s->dependent_num; i++)
    {
      const setup_menu_dependent_t *dep = &s->dependents[i];

      // OpenGL vs Software
      if (dep->config_id == dsda_config_videomode)
      {
        // Disable OpenGL Options in Software
        if ((dep->value == OPENGL_MODE) && V_IsSoftwareMode())
          return true;

        // Disable Software Options in OpenGL
        if ((dep->value == SOFTWARE_MODE) && V_IsOpenGLMode())
          return true;
      }
      // Fluidsynth Soundfont
      else if (dep->config_id == dsda_config_snd_midiplayer)
      {
        if ((dep->value == MIDI_FLUIDSYNTH) && stricmp(dsda_StringConfig(dsda_config_snd_midiplayer), "fluidsynth"))
          return true;
      }
      else  // Default behaviour
      {
        if (dep->exclude) // disable if dependant value matches
        {
          if (dsda_IntConfig(dep->config_id) == dep->value)
            return true;
        }
        else // disable if dependant value doesn't match [default]
        {
          if (dsda_IntConfig(dep->config_id) != dep->value)
            return true;
        }
      }
    }
  }

  return false;
}

int M_GetComplevel(void) {
  if (doom_v11 || raven)
    return doom_12_compatibility;

  if (dsda_Arg(dsda_arg_complevel)->found)
  {
    int level = dsda_CompatibilityLevel();
    return level == -1 ? best_compatibility : level;
  }

  if (complvl != -1)
    return complvl;

  return dsda_IntConfig(dsda_config_default_complevel);
}

static dboolean M_ComplevelDisabled(const setup_menu_t* s)
{
  if (s->config_id == dsda_config_default_complevel)
  {
    dboolean set_complevel = false;
    int menu_complevel = M_GetComplevel();

    // Disable for certain games
    if (doom_v11 || raven)
      set_complevel++;

    // Disable when complevel is found via arg or lump
    if (dsda_Arg(dsda_arg_complevel)->found)
      set_complevel++;

    // COMPLVL Lump
    else if (complvl != -1)
      set_complevel++;

    // Update menu complevel
    if (set_complevel)
    {
      dsda_UpdateIntConfig(dsda_config_default_complevel, menu_complevel, false);
      return true;
    }
  }

  return false;
}

static dboolean M_LimitRemovingDisabled(const setup_menu_t* s)
{
  if (s->config_id == dsda_config_limit_removing)
  {
    if (hexen)
    {
      dsda_UpdateIntConfig(dsda_config_limit_removing, true, false);
      return true;
    }

    if (dsda_IntConfig(dsda_config_default_complevel) > tasdoom_compatibility)
    {
      dsda_UpdateIntConfig(dsda_config_limit_removing, false, false);
      return true;
    }

    if (limitremoving_arg || limitremoving_lmp)
    {
      dsda_UpdateIntConfig(dsda_config_limit_removing, true, false);
      return true;
    }
  }

  return false;
}

static dboolean M_DisableConfig(const setup_menu_t* s, const int* list, size_t n)
{
  for (size_t i = 0; i < n; i++)
    if (s->config_id == list[i])
      return true;

  return false;
}

static dboolean M_DisableAndSetConfig(const setup_menu_t* s, const int* list, size_t n, int value)
{
  if (!M_DisableConfig(s, list, n))
    return false;

  dsda_UpdateIntConfig(s->config_id, value, false);
  return true;
}

static dboolean M_DisableTitle(const setup_menu_t* s, const char* const* titles, size_t n)
{
  if (!s->m_text) return false;

  for (size_t i = 0; i < n; i++)
    if (!strcmp(s->m_text, titles[i]))
      return true;

  return false;
}

static dboolean M_RavenDisabled(const setup_menu_t* s)
{
  if (!raven)
    return false;

  // Heretic + Hexen Disable Options
  if (raven)
  {
    // Disable + turn off
    {
      static const int options_disable_false[] =
      { dsda_config_render_wipescreen, dsda_config_skill_easy_brain,
        nyan_config_loading_disk, dsda_config_fuzzmode, dsda_config_fuzzscale, dsda_config_enhanced_liteamp,
        nyan_config_item_bonus_flash, nyan_config_colored_blood, dsda_config_sts_traditional_keys,
        nyan_config_hud_berserk, nyan_config_hud_armoricon, dsda_config_enhanced_doom_over_under,
        dsda_config_quit_sounds, dsda_config_switch_berserk_preferred, nyan_config_skullpop_easter_egg
      };

      if (M_DisableAndSetConfig(s, options_disable_false, arrlen(options_disable_false), false))
        return true;
    }

    // Disable + set translucnecy
    {
      static const int options_disable_trans[] =
      { dsda_config_tran_filter_pct
      };

      if (M_DisableAndSetConfig(s, options_disable_trans, arrlen(options_disable_trans), 33))
        return true;
    }

    // Disable
    {
      static const int options_disable[] =
      { dsda_config_translucent_sprites, dsda_config_translucent_ghosts, dsda_config_translucent_missiles,
        dsda_config_translucent_powerups, dsda_config_translucent_effects
      };

      if (M_DisableConfig(s, options_disable, arrlen(options_disable)))
        return true;
    }

    // Disable titles
    {
      static const char* const titles_disable[] =
      { "Boom Translucency", "Customize" };

      if (M_DisableTitle(s, titles_disable, arrlen(titles_disable)))
        return true;
    }
  }

  // Disable Overflows
  if (heretic)
  {
    static const int heretic_overflows[] = {
      dsda_config_overrun_donut_warn,            dsda_config_overrun_donut_emulate,
    };

    // Disable
    if (M_DisableConfig(s, heretic_overflows, arrlen(heretic_overflows)))
      return true;
  }
  else // Hexen
  {
    static const int hexen_overflows[] = {
      dsda_config_overrun_spechit_warn,          dsda_config_overrun_spechit_emulate,
      dsda_config_overrun_reject_warn,           dsda_config_overrun_reject_emulate,
      dsda_config_overrun_intercept_warn,        dsda_config_overrun_intercept_emulate,
      dsda_config_overrun_donut_warn,            dsda_config_overrun_donut_emulate,
      dsda_config_overrun_playeringame_warn,     dsda_config_overrun_playeringame_emulate,
      dsda_config_overrun_missedbackside_warn,   dsda_config_overrun_missedbackside_emulate,
    };

    // Disable
    if (M_DisableConfig(s, hexen_overflows, arrlen(hexen_overflows)))
      return true;
  }

  // If Hexen
  if (hexen)
  {
    // Disable + set false
    {
      static const int options_disable_false[] =
      { dsda_config_sts_blink_keys,
        dsda_config_pistol_start, dsda_config_always_pistol_start,

      // status widget stuff
      nyan_config_ex_status_armor, nyan_config_ex_status_berserk,
      nyan_config_ex_status_radsuit, nyan_config_ex_status_areamap,
      nyan_config_ex_status_backpack, nyan_config_ex_status_radsuit,
      nyan_config_ex_status_invis, nyan_config_ex_status_tome,

      // timers
      nyan_config_ex_timer_armor, nyan_config_ex_timer_berserk,
      nyan_config_ex_timer_radsuit, nyan_config_ex_timer_areamap,
      nyan_config_ex_timer_backpack, nyan_config_ex_timer_radsuit,
      nyan_config_ex_timer_invis, nyan_config_ex_timer_tome,
      };

      if (M_DisableAndSetConfig(s, options_disable_false, arrlen(options_disable_false), false))
        return true;
    }

    // Disable + set true
    {
      static const int options_disable_true[] =
      { dsda_config_allow_jumping
      };

      if (M_DisableAndSetConfig(s, options_disable_true, arrlen(options_disable_true), true))
        return true;
    }

    // Hexen doesn't allow pistolstart + loadout doesn't work due to key management
    if (s->action == CSPistolStart || s->action == CSCurrentLoadout)
      return true;
  }

  // If Heretic
  if (heretic)
  {
    static const int options_disable_false[] =
    { dsda_config_hexen_skip_ethereal_travel,
      dsda_config_hexen_simpler_puzzle_use,

      // status widget stuff
      nyan_config_ex_status_berserk, nyan_config_ex_status_radsuit,
      nyan_config_ex_status_speed, nyan_config_ex_status_maulotaur,

      // timers
      nyan_config_ex_timer_berserk, nyan_config_ex_timer_radsuit,
      nyan_config_ex_timer_speed, nyan_config_ex_timer_maulotaur,
    };

    // Disable + set false
    if (M_DisableAndSetConfig(s, options_disable_false, arrlen(options_disable_false), false))
      return true;
  }

  return false;
}

static dboolean M_DoomDisabled(const setup_menu_t* s)
{
  // Disable in Doom
  if (!raven)
  {
    static const int options_disable_false[] =
    { dsda_config_hide_horns, dsda_config_skill_auto_use_health,
      dsda_config_artifact_descriptions, dsda_config_hexen_skip_ethereal_travel,
      dsda_config_hexen_simpler_puzzle_use, dsda_config_quick_artifact_use,

      // status widget stuff
      nyan_config_ex_status_tome, nyan_config_ex_status_morph,
      nyan_config_ex_status_speed, nyan_config_ex_status_maulotaur,

      // timers
      nyan_config_ex_timer_tome, nyan_config_ex_timer_morph,
      nyan_config_ex_timer_speed, nyan_config_ex_timer_maulotaur,
    };

    // Disable + set false
    if (M_DisableAndSetConfig(s, options_disable_false, arrlen(options_disable_false), false))
      return true;
  }

  // Disable in ZDoom
  if (map_format.zdoom)
  {
    static const int options_disable_false[] = {
      dsda_config_enhanced_doom_over_under
    };

    // Disable + turn off
    if (M_DisableAndSetConfig(s, options_disable_false, arrlen(options_disable_false), false))
      return true;
  }

  return false;
}

//
// Main Disable Function
//

static dboolean M_ItemDisabled(const setup_menu_t* s)
{
  // Ignore text colours
  if (s->m_flags & S_CRCHOICE)
    return false;

  // Strict Mode
  if (dsda_StrictMode() && dsda_IsStrictConfig(s->config_id))
    return true;

  // MAIN: Dependant Menu Options
  if (M_DependantDisabled(s))
    return true;

  // Complevel Argument
  if (M_ComplevelDisabled(s))
    return true;

  // Limit-Removing
  if (M_LimitRemovingDisabled(s))
    return true;

  // Raven-Specific
  if (M_RavenDisabled(s))
    return true;

  // Doom-Specific
  if (M_DoomDisabled(s))
    return true;

  return false;
}

/////////////////////////////
//
// M_ItemNyan
//
// Highlight Nyan Doom exclusive options
//
//

static dboolean M_ItemNyan(const setup_menu_t* s)
{
  if (s->m_flags & S_NYAN)
    if (dsda_IntConfig(nyan_config_highlight_nyan_features))
        return true;

  return false;
}

/////////////////////////////
//
// Menu Color Item Functions
//
//

static int GetItemColor(menu_flags_t flags)
{
    return (flags & S_TITLE && flags & S_DISABLED) ? cr_title + CR_DARKEN :
           (flags & S_NYAN_HILITE && flags & S_DISABLED) ? cr_nyan_feature + CR_DARKEN :
            flags & S_DISABLED ? cr_label + CR_DARKEN :
            flags & (S_SELECT|S_TC_SEL) ? cr_label_edit :
            flags & S_HILITE ? cr_label_highlight :
            flags & (S_TITLE|S_NEXT|S_PREV) ? cr_title :
            flags & S_NYAN_HILITE ? cr_nyan_feature :
            cr_label; // killough 10/98
}

static int GetOptionColor(menu_flags_t flags)
{
    return flags & S_DISABLED ? cr_value + CR_DARKEN :
           flags & S_SELECT ? cr_value_edit :
           flags & S_HILITE ? cr_value_highlight :
           cr_value;
}

/////////////////////////////
//
// phares 4/18/98:
// Consolidate Item drawing code
//
// M_DrawItem draws the description of the provided item (the left-hand
// part). A different color is used for the text depending on whether the
// item is selected or not, or whether it's about to change.

// CPhipps - static, hanging else removed, const parameter

static dboolean M_PrevChoiceExists(const setup_menu_t *s);
static dboolean M_NextChoiceExists(const setup_menu_t *s);
static void M_ChoiceBlinkingArrowRight(const setup_menu_t *s, int x, int y, int color);

#define S_HIDDEN_FLAGS (S_HIDDEN | S_SKIP | S_NOSELECT)

static void M_DrawItem(const setup_menu_t* s, int y)
{
  int x = s->m_x;
  menu_flags_t flags = s->m_flags;
  char text[MENU_BUFFER_SIZE];
  char *p, *t;
  int color;

  if (M_ItemHidden(s))
    flags |= S_HIDDEN_FLAGS;

  if (M_ItemDisabled(s))
    flags |= S_DISABLED;

  if (M_ItemNyan(s))
    flags |= S_NYAN_HILITE;
 
  color = GetItemColor(flags);

  // Add ". . ." to function
  snprintf(text, sizeof(text), "%s%s", s->m_text, (flags & S_FUNC) ? ". . ." : "");

  /* killough 10/98:
   * Enhance to support multiline text separated by newlines.
   * This supports multiline items on horizontally-crowded menus.
   */

  for (p = t = Z_Strdup(text); (p = strtok(p,"\n")); y += 8, p = NULL)
  { /* killough 10/98: support left-justification: */
    int w = M_GetPixelWidth(p);
    int offset = 0;

    if (flags & S_CENTER)
      offset = x - (BASE_WIDTH - w) / 2;
    else if (!(flags & S_LEFTJUST))
      offset = w + 4;

    M_DrawString(x - offset, y, color, p);

    // print a blinking left "arrow" before highlighted menu item
    if (M_ItemSelected(s))
    {
      if (setup_select && (flags & (S_CHOICE | S_CRCHOICE | S_THERMO)))
      {
        if (M_PrevChoiceExists(s))
          M_DrawString(x - offset - 8, y, color, "<");

        // if first choice, don't draw arrow
      }
      else // if not in setup, draw arrow
        M_DrawString(x - offset - 8, y, color, ">");
    }

    // print a blinking right "arrow" after highlighted function
    if (flags & S_FUNC)
      if (M_ItemSelected(s) && !setup_select)
          M_DrawString(x - offset + w, y, color, " <");
  }
  Z_Free(t);
}

// If a number item is being changed, allow up to N keystrokes to 'gather'
// the value. Gather_count tells you how many you have so far. The legality
// of what is gathered is determined by the low/high settings for the item.

#define MAXGATHER 5
static int  gather_count;
static char gather_buffer[MAXGATHER+1];  // killough 10/98: make input character-based

/////////////////////////////
//
// phares 4/18/98:
// Consolidate Item Setting drawing code
//
// M_DrawSetting draws the setting of the provided item (the right-hand
// part. It determines the text color based on whether the item is
// selected or being changed. Then, depending on the type of item, it
// displays the appropriate setting value: yes/no, a key binding, a number,
// a paint chip, etc.

static int entry_scroll_offset = 0;
static dboolean string_edit = false;

static void M_GetFittingString(char* dest, const char* src, int max_width)
{
  int len = 0;
  int width = 0;

  while (src[len] && width < max_width) {
    int next_width = M_GetPixelWidthCount(src, 0, len + 1);
    if (next_width >= max_width)
      break;
    width = next_width;
    len++;
  }

  strncpy(dest, src, len);
  dest[len] = '\0';
}

static void M_GetStringWithEllipsis(char* dest, const char* src, int max_width)
{
  const char *ellipsis = "...";
  int ellipsis_width = M_GetPixelWidth(ellipsis);
  char temp[ENTRY_STRING_BFR_SIZE];

  // Try to fit substring (leaving space for ellipsis)
  M_GetFittingString(temp, src, max_width - ellipsis_width);

  // Combine fitted substring + "..."
  snprintf(dest, ENTRY_STRING_BFR_SIZE, "%s%s", temp, ellipsis);
}

static void M_TrimEllipsisFragment(char *text)
{
  int len = (int)strlen(text);
  dboolean trimmed_dot = false;

  while (len > 0 && text[len - 1] == '.')
  {
    text[--len] = '\0';
    trimmed_dot = true;
  }

  if (trimmed_dot)
  {
    char *space = strrchr(text, ' ');

    if (space && space[1])
      *space = '\0';
  }
}

static void M_GetTrimmedStringWithEllipsis(char* dest, const char* src, int max_width)
{
  const char *ellipsis = "...";
  int ellipsis_width = M_GetPixelWidth(ellipsis);
  char temp[ENTRY_STRING_BFR_SIZE];

  M_GetFittingString(temp, src, max_width - ellipsis_width);
  M_TrimEllipsisFragment(temp);

  snprintf(dest, ENTRY_STRING_BFR_SIZE, "%s%s", temp, ellipsis);
}

//
// Thermo stuff
//

static int M_ThermoDisplayUpperLimit(const setup_menu_t *s)
{
  int upper_limit = dsda_UpperLimitConfig(s->config_id);

  if (upper_limit == INT_MAX)
    return 50; // thermo limit from Woof

  return upper_limit;
}

static int M_ThermoStep(const setup_menu_t *s)
{
  return MAX(1, s->thermo_step);
}

// How many patches used to build thermo
static int M_ThermoPatchNum(const setup_menu_t *s)
{
  // Small
  if (s->m_flags & S_THERMO_SML)
    return !raven ? 3 : 5; // Raven requires at least 5

  // Medium
  else if (s->m_flags & S_THERMO_MED)
    return 6;

  // Default
  return 8;
}

// How wide is the thermo itself
static int M_ThermoFullWidth(const setup_menu_t *s)
{
  return (M_ThermoPatchNum(s) + 2) * 8;
}

static int M_ThermoDisplayValue(const setup_menu_t *s)
{
  int lower_limit = dsda_LowerLimitConfig(s->config_id);
  int upper_limit = dsda_UpperLimitConfig(s->config_id);
  int display_limit = M_ThermoDisplayUpperLimit(s);
  int value = dsda_IntConfig(s->config_id);

  if (upper_limit == INT_MAX)
    return (CLAMP(value, lower_limit, display_limit) - lower_limit) / M_ThermoStep(s);

  return (CLAMP(value, lower_limit, upper_limit) - lower_limit) / M_ThermoStep(s);
}

static int M_ThermoDisplayRange(const setup_menu_t *s)
{
  return (M_ThermoDisplayUpperLimit(s) - dsda_LowerLimitConfig(s->config_id)) / M_ThermoStep(s) + 1;
}

static int M_ThermoEditUpperLimit(const setup_menu_t *s)
{
  // allow higher values than thermo limit
  if (s->m_flags & S_UNBOUND)
    return dsda_UpperLimitConfig(s->config_id);

  return M_ThermoDisplayUpperLimit(s);
}

static dboolean M_NextThermoValueExists(const setup_menu_t *s)
{
  return dsda_IntConfig(s->config_id) < M_ThermoEditUpperLimit(s);
}

static int M_PrevThermoValue(const setup_menu_t *s)
{
  int value = dsda_IntConfig(s->config_id);
  int lower_limit = dsda_LowerLimitConfig(s->config_id);
  int step = M_ThermoStep(s);
  int offset = MAX(0, value - lower_limit);

  if (value <= lower_limit)
    return lower_limit;

  return lower_limit + ((offset - 1) / step) * step;
}

static int M_NextThermoValue(const setup_menu_t *s)
{
  int value = dsda_IntConfig(s->config_id);
  int lower_limit = dsda_LowerLimitConfig(s->config_id);
  int upper_limit = M_ThermoEditUpperLimit(s);
  int step = M_ThermoStep(s);
  int offset = MAX(0, value - lower_limit);

  if (value >= upper_limit)
    return upper_limit;

  return MIN(upper_limit, lower_limit + (offset / step + 1) * step);
}

//
// Two Line Choice
//

static const char *M_TwoLineChoiceArrow(const setup_menu_t *s)
{
  if (!M_ItemSelected(s))
    return NULL;

  if (setup_select)
    return M_NextChoiceExists(s) ? " >" : NULL;

  return " <";
}

static void M_DrawTwoLineChoiceString(const setup_menu_t *s, int x, int y, int color)
{
  char line1[sizeof(menu_buffer)];
  char line2[sizeof(menu_buffer)];
  int max_width = BASE_WIDTH - x - 12;
  const char *arrow;
  dboolean has_arrow;
  int arrow_width;
  int len;
  dboolean fits_on_one_line;

  M_GetFittingString(line1, menu_buffer, max_width);
  len = (int)strlen(line1);
  fits_on_one_line = !menu_buffer[len];

  // If it fits on one line, then just draw normally
  if (fits_on_one_line)
  {
    M_ChoiceBlinkingArrowRight(s, x, y, color);
    M_DrawMenuString(x, y, color);
    return;
  }

  // at this point we hit the 2 line string
  arrow = M_TwoLineChoiceArrow(s);
  has_arrow = arrow != NULL;
  arrow_width = M_GetPixelWidth(" >");

  {
    const char *remaining_text = menu_buffer + len;
    int line2_width = max_width - arrow_width;

    if (line2_width < 1)
      line2_width = max_width;

    // Trim line 2 if needed, leaving room for the arrow.
    if (M_GetPixelWidth(remaining_text) > line2_width)
      M_GetTrimmedStringWithEllipsis(line2, remaining_text, line2_width);
    else
      snprintf(line2, sizeof(line2), "%s", remaining_text);
  }

  M_DrawString(x, y, color, line1);     // line 1
  M_DrawString(x, y + 8, color, line2); // line 2

  if (has_arrow)
    M_DrawString(x + M_GetPixelWidth(line2), y + 8, color, arrow);
}

//
// Check next or prev choices
//

static int M_IndexInChoices(const char *str, const char **choices) {
  int i = 0;

  while (*choices != NULL) {
    if (!strcmp(str, *choices))
      return i;
    i++;
    choices++;
  }
  return 0;
}

static int M_ChoiceCount(const char **choices)
{
  int count = 0;

  while (choices && choices[count])
    ++count;

  return count;
}

// select either color or config list
static const char **M_SetupChoiceList(const setup_menu_t *s)
{
  return (s->m_flags & S_CRCHOICE) ? color_list : s->selectstrings;
}

// Treat empty string choices as their default value (only for S_STR)
static const char *M_ChoiceStringConfig(const setup_menu_t *s)
{
  const char *value = dsda_StringConfig(s->config_id);

  if (!value || !value[0])
    value = dsda_DefaultStringConfig(s->config_id);

  return value;
}

static int M_SetupChoiceValue(const setup_menu_t *s)
{
  menu_flags_t flags = s->m_flags;

  if ((flags & S_THERMO) && !(flags & S_CHOICE))
    return dsda_IntConfig(s->config_id);

  if (flags & S_STR)
  {
    const char *value = (setup_select && (s->m_flags & (S_HILITE | S_SELECT))) ? entry_string_index : M_ChoiceStringConfig(s);

    return M_IndexInChoices(value, M_SetupChoiceList(s));
  }

  if (setup_select && (s->m_flags & (S_HILITE | S_SELECT)))
    return choice_value;

  if (flags & S_CRCHOICE)
    return dsda_TextColorConfig(s->config_id);

  return dsda_IntConfig(s->config_id);
}

static int M_StepThroughChoices(const char **choice_list, int value, int direction)
{
  while (value > 0 && choice_list && choice_list[value] && choice_list[value][0] == '~')
    value += direction;

  return value;
}

static dboolean M_PrevChoiceExists(const setup_menu_t *s)
{
  int value = M_SetupChoiceValue(s);
  menu_flags_t flags = s->m_flags;
  const char **choice_list;

  if ((flags & S_THERMO) && !(flags & S_CHOICE))
    return value > dsda_LowerLimitConfig(s->config_id);

  if (flags & S_STR)
    return value > 0;

  choice_list = M_SetupChoiceList(s);

  value = M_StepThroughChoices(choice_list, value - 1, -1);

  if (choice_list)
    return value >= 0 && choice_list[value][0] != '~';

  return value >= dsda_LowerLimitConfig(s->config_id);
}

static dboolean M_NextChoiceExists(const setup_menu_t *s)
{
  int value = M_SetupChoiceValue(s);
  menu_flags_t flags = s->m_flags;
  const char **choice_list;

  if ((flags & S_THERMO) && !(flags & S_CHOICE))
    return M_NextThermoValueExists(s);

  choice_list = M_SetupChoiceList(s);

  if (flags & S_STR)
    return choice_list && choice_list[value + 1];

  value = M_StepThroughChoices(choice_list, value + 1, 1);

  if (choice_list)
    return choice_list[value] != NULL;

  return value <= dsda_UpperLimitConfig(s->config_id);
}

static void M_ChoiceBlinkingArrowRight(const setup_menu_t *s, int x, int y, int color)
{
  if (M_ItemSelected(s))
  {
    if (setup_select)
    {
      if (M_NextChoiceExists(s))
        M_DrawString(x + M_GetPixelWidth(menu_buffer), y, color, " >");
    }
    else
    {
      M_BlinkingArrowRight(s);
    }
  }
}

static void M_FormatMenuSetting(const setup_menu_t *s, int value,
                                char *text, size_t text_size)
{
  menu_flags_t flags = s->m_flags;

  // If range, convert value to 0-100% range
  if (flags & S_PERC_RANGE)
  {
    int lower_limit = dsda_LowerLimitConfig(s->config_id);
    int upper_limit = dsda_UpperLimitConfig(s->config_id);

    if (upper_limit > lower_limit)
      value = (value - lower_limit) * 100 / (upper_limit - lower_limit);
  }

  // add % to value
  if (flags & (S_PERC | S_PERC_RANGE))
    snprintf(text, text_size, "%d%%", value);
  // decimal form to value
  else if (flags & S_MULTIPLIER)
    snprintf(text, text_size, "%d.%d", value / 10, value % 10);
  // normal value
  else
    snprintf(text, text_size, "%d", value);
}

static void M_SetupInputText(const setup_menu_t *s,
                             char *text, size_t text_size)
{
  int i;
  int offset = 0;
  dboolean any_input = false;
  dsda_input_t *input = dsda_Input(s->input);

  menu_buffer[0] = '\0';

  for (i = 0; i < input->num_keys; ++i)
  {
    if (any_input)
      M_AppendText(menu_buffer, sizeof(menu_buffer), "/");

    offset = (int)strlen(menu_buffer);
    offset = M_GetKeyString(input->key[i], offset);
    any_input = true;
  }

  if (input->mouseb != -1)
  {
    char binding[16];

    snprintf(binding, sizeof(binding), any_input ? "/MB%d" : "MB%d",
             input->mouseb + 1);
    M_AppendText(menu_buffer, sizeof(menu_buffer), binding);
    any_input = true;
  }

  if (input->joyb != -1)
  {
    if (any_input)
      M_AppendText(menu_buffer, sizeof(menu_buffer), "/");
    M_AppendText(menu_buffer, sizeof(menu_buffer),
                 dsda_GameControllerButtonName(input->joyb));
    any_input = true;
  }

  if (!any_input)
    M_GetKeyString(0, 0);

  M_CopyText(text, text_size, menu_buffer);
}

static dboolean M_SetupSettingText(const setup_menu_t *s,
                                   char *text, size_t text_size)
{
  menu_flags_t flags = s->m_flags;

  if (!text_size)
    return false;

  text[0] = '\0';

  if (flags & S_YESNO)
    M_CopyText(text, text_size,
               dsda_IntConfig(s->config_id) ? "Yes" : "No");
  else if ((flags & (S_WEAP | S_NUM | S_PERC | S_PERC_RANGE | S_THERMO)) &&
           !(flags & S_CHOICE))
  {
    if ((flags & (S_HILITE | S_SELECT)) && setup_gather)
    {
      gather_buffer[gather_count] = 0;
      M_CopyText(text, text_size, gather_buffer);
    }
    else
      M_FormatMenuSetting(s, dsda_IntConfig(s->config_id), text, text_size);
  }
  else if (flags & S_INPUT)
  {
    char input_text[MENU_BUFFER_SIZE];

    M_SetupInputText(s, input_text, sizeof(input_text));
    M_CopyText(text, text_size, input_text);
  }
  else if (flags & S_STRING)
  {
    dboolean editing = setup_select && (flags & (S_HILITE | S_SELECT));

    M_CopyText(text, text_size,
               editing ? entry_string_index :
                         dsda_StringConfig(s->config_id));
  }
  else if (flags & (S_CHOICE | S_CRCHOICE))
  {
    if (flags & S_STR)
      M_CopyText(text, text_size,
                 setup_select && (flags & (S_HILITE | S_SELECT)) ? entry_string_index :
                           M_ChoiceStringConfig(s));
    else
    {
      int value = setup_select && (flags & (S_HILITE | S_SELECT)) ?
        choice_value : flags & S_CRCHOICE ? dsda_TextColorConfig(s->config_id) :
                                            dsda_IntConfig(s->config_id);
      const char **choices = M_SetupChoiceList(s);

      if (choices)
        M_CopyText(text, text_size, choices[value]);
      else
        snprintf(text, text_size, "%d", value);
    }
  }
  else
    return false;

  return text[0] != '\0';
}

static void M_TrimSetupString(char *dest, size_t dest_size,
                              const char *src, int max_width,
                              dboolean ellipsis)
{
  if (M_GetPixelWidth(src) <= max_width)
    M_CopyText(dest, dest_size, src);
  else if (ellipsis)
    M_GetStringWithEllipsis(dest, src, max_width);
  else
    M_GetFittingString(dest, src, max_width);
}

// [AR] Adjusted for Nyan's scrollable text editing
static void M_DrawSetupStringCursor(int x, int y, char *text, int visible_index)
{
  int cursor_start, char_width;
  char c[2];

  visible_index = CLAMP(visible_index, 0, (int)strlen(text));
  c[0] = text[visible_index]; // hold temporarily
  c[1] = '\0';
  char_width = M_GetPixelWidth(c);
  if (char_width == 1)
    char_width = 7; // default for end of line
  text[visible_index] = '\0'; // NULL to get cursor position
  cursor_start = M_GetPixelWidth(text);
  text[visible_index] = c[0]; // replace stored char

  // Now draw the cursor
  // proff 12/6/98: Drawing of cursor changed for hi-res
  // e6y: wide-res
  if (x + cursor_start + char_width < BASE_WIDTH)
  {
    int xx = x + cursor_start - 1;
    int yy = y;
    int ww = MAX(char_width, 7);
    int hh = 9;

    if (xx < x)
      xx = x;

    V_GetWideRect(&xx, &yy, &ww, &hh, VPT_STRETCH);
    V_FillRectTransMenu(xx, yy, ww, hh, colrngs[cr_scrollbar][playpal_lightest]);
  }
}

static void M_PrepareSetupString(const setup_menu_t *s, int x, int y,
                                 char *text, size_t text_size)
{
  const char *full_string;
  const int scroll_margin = 4;  // # of char in front of cursor when deleting
  const int cursor_margin = 8;

  // Are we editing this string? If so, display a cursor under
  // the correct character.
  if (setup_select && (s->m_flags & (S_HILITE | S_SELECT)))
  {
    int max_entry_width, visible_index;
    int full_len;

    full_string = entry_string_index;
    max_entry_width = MAXENTRYWIDTH - s->m_x - cursor_margin;

    // If the string is too wide for the screen, scroll the string.
    // This should only occur while you're editing the string.

    // start string editing — set cursor to end
    if (!string_edit)
    {
      entry_index = (int)strlen(entry_string_index);
      entry_scroll_offset = 0;
      string_edit = true;
    }

    // Ensure scroll offset is not beyond cursor index
    if (entry_scroll_offset > entry_index)
      entry_scroll_offset = entry_index;

    // Clamp string length
    full_len = (int)strlen(full_string);

    if (entry_scroll_offset > full_len)
      entry_scroll_offset = full_len;
    if (entry_scroll_offset < 0)
      entry_scroll_offset = 0;

    // Scroll back if cursor is getting close to the left edge
    if (entry_index < entry_scroll_offset + scroll_margin)
    {
      if (entry_index >= scroll_margin)
        entry_scroll_offset = entry_index - scroll_margin;
      else
        entry_scroll_offset = 0;
    }

    // Scroll forward if cursor gets close to right edge
    while (true)
    {
      const char *visible_start = full_string + entry_scroll_offset;
      int cursor_px = M_GetPixelWidthCount(
        visible_start,
        0,
        entry_index - entry_scroll_offset
      );

      if (cursor_px > max_entry_width - cursor_margin)
        entry_scroll_offset++;
      else
        break;
    }

    // Get substring that fits in visible area
    M_TrimSetupString(text, text_size, full_string + entry_scroll_offset, max_entry_width, false);

    // visible index for cursor drawing
    visible_index = entry_index - entry_scroll_offset;

    // Clamp visible_index just in case
    if (visible_index < 0)
      visible_index = 0;
    if (visible_index >= (int)strlen(text))
      visible_index = (int)strlen(text);

    M_DrawSetupStringCursor(x, y, text, visible_index);
  }
  else
  {
    full_string = dsda_StringConfig(s->config_id);

    // When not editing, truncate long strings with "..." if too long
    M_TrimSetupString(text, text_size, full_string, MAXSTRINGWIDTH - s->m_x, true);
  }
}

static const int blood_colors[] =
{
  CR_DEFAULT,
  CR_GRAY,
  CR_GREEN,
  CR_BLUE,
  CR_YELLOW,
  CR_BLACK,
  CR_PURPLE,
  CR_WHITE,
  CR_ORANGE
};

static int M_SetupSettingColor(const setup_menu_t *s, menu_flags_t flags)
{
  int color = GetOptionColor(flags);

  if (flags & (S_CRITEM | S_CRCHOICE | S_CRBLOOD))
  {
    int value = M_SetupChoiceValue(s);

    if (flags & (S_CRITEM | S_CRCHOICE))
      color = value;
    else if (value >= 0 && value < arrlen(blood_colors))
      color = blood_colors[value];
    else
      color = CR_DEFAULT;

    if (flags & S_DISABLED)
      color += CR_DARKEN;
  }

  return color;
}

static void M_DrawSetting(const setup_menu_t* s, int y)
{
  int x = s->m_x, color;
  menu_flags_t flags = s->m_flags;
  char text[MENU_BUFFER_SIZE];

  if (flags & S_PERC_RANGE)
    flags |= S_PERC;

  if (M_ItemHidden(s))
    flags |= S_HIDDEN_FLAGS;

  if (M_ItemDisabled(s))
    flags |= S_DISABLED;

  if (M_ItemNyan(s))
    flags |= S_NYAN_HILITE;

  // Determine color of the text. This may or may not be used later,
  // depending on whether the item is a text string or not.

  color = M_SetupSettingColor(s, flags);

  // Is the item a paint chip?

  if (flags & S_COLOR) // Automap paint chip
  {
    int ch;

    ch = dsda_IntConfig(s->config_id);
    // proff 12/6/98: Drawing of colorchips completly changed for hi-res, it now uses a patch
    // draw the paint chip
    // e6y: wide-res
    {
      int xx = x, yy = y - 1, ww = 8, hh = 8;
      V_GetWideRect(&xx, &yy, &ww, &hh, VPT_STRETCH);
      V_FillRect(xx, yy, ww, hh, playpal_darkest);
      xx = x + 1, yy = y, ww = 6, hh = 6;
      V_GetWideRect(&xx, &yy, &ww, &hh, VPT_STRETCH);
      V_FillRect(xx, yy, ww, hh, (byte)ch);
    }

    if (!ch) // don't show this item in automap mode
      V_DrawMenuNamePatch(x+1,y,"M_PALNO", CR_DEFAULT, VPT_STRETCH);
    if (M_ItemSelected(s) && !setup_select)
      M_DrawString(x + 8, y, color, " <");
    return;
  }

  if (flags & S_THERMO)
  {
    int thermo_patches = M_ThermoPatchNum(s);

    if (flags & S_CHOICE)
    {
      const char **choices = M_SetupChoiceList(s);
      int choice_count = M_ChoiceCount(choices);

      // Choice needs at least 2 options for a thermo
      if (choice_count < 2)
        choice_count = 2;

      M_DrawThermoSmall(x, y, thermo_patches, choice_count, M_SetupChoiceValue(s), s);
    }
    else
    {
      M_DrawThermoSmall(x, y, thermo_patches, M_ThermoDisplayRange(s), M_ThermoDisplayValue(s), s);
    }

    x += M_ThermoFullWidth(s); // default 80
    y += 3;
  }

  if (!M_SetupSettingText(s, text, sizeof(text)))
    return;

  // Two-lined options
  if (flags & S_TWO_LINE)
  {
    M_CopyText(menu_buffer, sizeof(menu_buffer), text);
    M_DrawTwoLineChoiceString(s, x, y, color);
    return;
  }

  // Setup strings with ellipsis and cursor
  if (flags & S_STRING)
    M_PrepareSetupString(s, x, y, text, sizeof(text));

  // bit of a jank (if not disgusting) way to do this, but it's to avoid the long strings caused by most audio outputs >:D
  if ((flags & S_CHOICE) && (flags & S_STR))
  {
    int max_width = BASE_WIDTH - x;

    // Leave room for later right arrow
    if (s == current_setup_menu + set_menu_itemon &&
        !(flags & S_NOSELECT) &&
        (!setup_select || M_NextChoiceExists(s)))
      max_width -= M_GetPixelWidth(" <");

    if (M_GetPixelWidth(text) > max_width)
    {
      char trimmed_text[MENU_BUFFER_SIZE];

      M_TrimSetupString(trimmed_text, sizeof(trimmed_text), text, max_width, true);
      M_CopyText(text, sizeof(text), trimmed_text);
    }
  }

  M_CopyText(menu_buffer, sizeof(menu_buffer), text);

  // Use smart blinking arrow for choices
  if (flags & (S_CHOICE | S_CRCHOICE | S_THERMO))
    M_ChoiceBlinkingArrowRight(s, x, y, color);
  else
    M_BlinkingArrowRight(s);

  M_DrawMenuString(x, y, color);
}

static dboolean M_ItemSkipped(const setup_menu_t *s)
{
  return (s->m_flags & S_SKIP) || M_ItemHidden(s);
}

typedef struct
{
  int line_height;
  int scroll_i;
  int max_i;
  int limit_i;
  int excess_i;
} setup_menu_layout_t;

static void M_GetSetupMenuLayout(const setup_menu_t *base_src, int base_y, setup_menu_layout_t *layout)
{
  int i = 0;
  int end_y;
  int extra_y = 0; // Account for thermo and two-line options for menu items
  int current_i = 0;
  int max_i = 0;
  int excess_i = 0;
  int limit_i = 0;
  int buffer_i = 0;
  const setup_menu_t* src;

  layout->line_height = menu_font->line_height < 9 ? menu_font->line_height : 9;

  for (src = base_src; !(src->m_flags & S_END); src++) {
    if (M_ItemHidden(src))
      continue;

    if (src == &current_setup_menu[set_menu_itemon])
      current_i = i;

    if (src->m_flags & (S_NEXT | S_PREV))
      continue;

    if (src->m_flags & S_RESET_Y) {
      i = 0;
    }
    else {
      if (i > max_i)
        max_i = i;

      if (src->m_flags & S_THERMO)
        extra_y += 6;
      else if (src->m_flags & S_TWO_LINE)
        extra_y += layout->line_height;

      ++i;
    }
  }

  layout->scroll_i = 0;
  layout->max_i = max_i;

  end_y = base_y + (max_i + 1) * layout->line_height + extra_y;
  if (end_y > 190)
    excess_i = (end_y - 190 + layout->line_height - 1) / layout->line_height;

  limit_i = max_i - excess_i;
  buffer_i = (max_i - current_i > 3 ? 3 : max_i - current_i);

  if (excess_i && !inhelpscreens)
  {
    while (current_i - layout->scroll_i > limit_i - buffer_i)
      ++layout->scroll_i;
  }

  layout->limit_i = limit_i;
  layout->excess_i = excess_i;

  if (base_src == current_setup_menu && menu_mouse_setup_scroll != KEYBOARD_NAV)
    layout->scroll_i = MIN(menu_mouse_setup_scroll, layout->excess_i);
}

static dboolean M_GetSetupItemPosition(const setup_menu_t *item, int base_y, const setup_menu_layout_t *layout, int *index, int *carry_y, int *desc_y, int *set_y)
{
  if (M_ItemHidden(item))
    return false;

  if (item->m_flags & (S_NEXT | S_PREV))
  {
    *desc_y = 190 - layout->line_height - 2;
  }
  else if (item->m_flags & S_RESET_Y)
  {
    *index = 0;
    return false;
  }
  else {
    *desc_y = base_y + (*index - layout->scroll_i) * layout->line_height + *carry_y;

    if (*index - layout->scroll_i < 0 || *index - layout->scroll_i > layout->limit_i)
    {
      ++*index;
      return false;
    }

    ++*index;
  }

  *set_y = *desc_y;
  if (item->m_flags & S_THERMO)
  {
    *carry_y += 6;
    *desc_y += 3;
  }
  else if (item->m_flags & S_TWO_LINE)
  {
    *carry_y += layout->line_height;
  }

  return true;
}

static void M_DrawSetupMenuScrollbar(int base_y,
                                     const setup_menu_layout_t *layout)
{
  if (layout->excess_i && !inhelpscreens)
  {
    int xx, yy, ww, hh;
    float scrollbar_scale;

    // Draw scrollbar if needed
    scrollbar_scale = (185 - DEFAULT_LIST_Y) / (float)layout->max_i;

    xx = 310;
    yy = (int)(base_y + layout->scroll_i * scrollbar_scale);
    ww = 2;
    hh = (int)(layout->limit_i * scrollbar_scale);
    V_GetWideRect(&xx, &yy, &ww, &hh, VPT_STRETCH);
    V_FillRectTransMenu(xx, yy, ww, hh, colrngs[cr_scrollbar][playpal_lightest]);
  }
}

/////////////////////////////
//
// M_DrawScreenItems takes the data for each menu item and gives it to
// the drawing routines above.

// CPhipps - static, const parameter, formatting
static void M_DrawScreenItems(const setup_menu_t* base_src, int base_y)
{
  int i = 0;
  // Larger items add an offset that carries over to following settings.
  int carry_y = 0;
  setup_menu_layout_t layout;
  const setup_menu_t* src;

  M_GetSetupMenuLayout(base_src, base_y, &layout);
  M_DrawSetupMenuScrollbar(base_y, &layout);

  i = 0;
  for (src = base_src; !(src->m_flags & S_END); src++) {
    int desc_y;
    int set_y;

    if (!M_GetSetupItemPosition(src, base_y, &layout, &i, &carry_y, &desc_y, &set_y))
      continue;

    // See if we're to draw the item description (left-hand part)
    if (src->m_flags & S_SHOWDESC)
      M_DrawItem(src, desc_y);

    // See if we're to draw the setting (right-hand part)
    if (src->m_flags & S_SHOWSET)
      M_DrawSetting(src, set_y);
  }

  // Reset options
  if (setup_reset_verify)
    M_DrawSetupResetVerify();
}

#define MENU_TAB_GAP 6

typedef struct
{
  int x;
  int start_i;
  int end_i;
  int page_count;
} menu_tab_layout_t;

static int M_TabPageCount(const char **pages)
{
  int count = 0;

  while (pages && pages[count])
    ++count;

  return count;
}

static void M_GetTabLayout(const char **pages, int visible_tabs,
                           menu_tab_layout_t *layout)
{
  int i;
  int s;

  layout->x = 0;
  layout->start_i = 0;
  layout->end_i = -1;
  layout->page_count = M_TabPageCount(pages);

  if (!layout->page_count)
    return;

  if (visible_tabs <= 0 || visible_tabs > layout->page_count)
    visible_tabs = layout->page_count;

  layout->end_i = visible_tabs - 1;
  s = visible_tabs / 2;  // halfway point

  // Figure out what tabs should be drawn if using carousel
  if (current_page > s)
  {
    i = 0;
    while (current_page + i < layout->page_count)
      ++i;

    if (i <= s)
    {
      layout->start_i = current_page + i - visible_tabs;
      layout->end_i = current_page + i;
    }
    else
    {
      layout->start_i = current_page - s;
      layout->end_i = current_page + s;
    }
  }

  if (layout->start_i < 0)
    layout->start_i = 0;
  if (layout->end_i >= layout->page_count)
    layout->end_i = layout->page_count - 1;

  for (i = layout->start_i; i <= layout->end_i; ++i)
    layout->x += M_GetPixelWidth(pages[i]) + MENU_TAB_GAP;

  layout->x = (BASE_WIDTH - layout->x + MENU_TAB_GAP) / 2;
}

// Draws the name of each page. If there are more than m, uses a carousel
void M_DrawTabs(const char **pages, int m, int y)
{
  int x;
  int i;
  menu_tab_layout_t layout;

  M_GetTabLayout(pages, m, &layout);
  if (layout.end_i < layout.start_i)
    return;

  x = layout.x;

  // Draw the arrows on the sides
  if (layout.start_i > 0)
    M_DrawString(x - M_GetPixelWidth("<-") - 2, y , cr_tab, "<-");
  if (layout.end_i + 1 < layout.page_count)
    M_DrawString(BASE_WIDTH - x + 2, y , cr_tab, "->");

  // Draw the page names
  for (i = layout.start_i; i <= layout.end_i; i++)
  {
    int color = (i == current_page || M_MouseTabHovered(i)) ?
      cr_tab_highlight : cr_tab;

    M_DrawString(x, y, color, pages[i]);

    x += M_GetPixelWidth(pages[i]) + MENU_TAB_GAP;
  }
}

static void M_DrawSetupTabs(int y)
{
  M_DrawTabs(setup_page_context.labels, setup_page_context.visible_tabs, y);
}

/////////////////////////////
//
// Data used to draw the "are you sure?" dialogue box when resetting
// to defaults.

#define VERIFYBOXXORG 66
#define VERIFYBOXYORG 88

// And the routine to draw it.

// [FG] delete a savegame

static void M_DrawVerify(const char* message, dboolean blinking)
{
  V_DrawMenuNamePatch(VERIFYBOXXORG,VERIFYBOXYORG,"M_VBOX",CR_DEFAULT,VPT_STRETCH);

  if (whichSkull || !blinking) {
    strcpy(menu_buffer, message);
    M_DrawMenuString(VERIFYBOXXORG + 8, VERIFYBOXYORG + 8, cr_warning);
  }
}

void M_DrawDelVerify(void)
{
  M_DrawVerify("Delete savegame? (Y or N)", true);
}

static void M_DrawSetupResetVerify(void)
{
  M_DrawVerify("Reset to default? (Y or N)", false);
}

//
// Reset logic / defaults
//

static dboolean M_SetupItemCanReset(const setup_menu_t *s)
{
  return s->config_id && !(s->m_flags & (S_INPUT | S_FUNC | S_WEAP | S_STRING | S_NORESET));
}

static dboolean M_ResetSetupItemDefault(setup_menu_t *ptr)
{
  menu_flags_t flags = ptr->m_flags;

  if (!M_SetupItemCanReset(ptr))
    return false;

  if (flags & S_PERC_RANGE)
    flags |= S_PERC;

  switch (flags & (S_STR | S_YESNO | S_NUM | S_PERC | S_COLOR | S_CRCHOICE | S_CHOICE | S_THERMO))
  {
    case S_CHOICE | S_STR:
    case S_CHOICE | S_STR | S_THERMO:
      dsda_UpdateStringConfig(ptr->config_id, dsda_DefaultStringConfig(ptr->config_id), true);
      return true;

    case S_CRCHOICE:
      dsda_UpdateTextColorConfig(ptr->config_id, dsda_DefaultTextColorConfig(ptr->config_id));
      return true;

    case S_YESNO:
    case S_NUM:
    case S_PERC:
    case S_COLOR:
    case S_CHOICE:
    case S_THERMO:
    case S_THERMO | S_PERC:
      dsda_UpdateIntConfig(ptr->config_id, dsda_DefaultIntConfig(ptr->config_id), true);
      return true;

    default:
      return false;
  }

  return false;
}

static void M_StartSetupResetVerify(setup_menu_t *ptr)
{
  setup_reset_item = ptr;
  setup_reset_verify = true;
  S_StartVoidSound(g_sfx_mnusel);
}

typedef enum {
  confirmation_null = -1,
  confirmation_no = 0,
  confirmation_yes = 1,
} confirmation_t;

static confirmation_t M_EventToConfirmation(int ch, int action, event_t* ev)
{
  if (ch == 'y' || action == MENU_ENTER)
    return confirmation_yes;
  else if (ch == ' ' || ch == KEYD_ESCAPE || ch == 'n' || action == MENU_BACKSPACE)
    return confirmation_no;
  else
    return confirmation_null;
}

static dboolean M_SetupResetVerifyResponder(int ch, int action, event_t *ev)
{
  switch (M_EventToConfirmation(ch, action, ev))
  {
    case confirmation_yes:
      if (setup_reset_item && M_ResetSetupItemDefault(setup_reset_item))
        S_StartImportantVoidSound(g_sfx_mnuact);
      else
        S_StartImportantVoidSound(g_sfx_mnuerr);

      setup_reset_item = NULL;
      setup_reset_verify = false;
      break;
    case confirmation_no:
      S_StartVoidSound(g_sfx_mnusel);
      setup_reset_item = NULL;
      setup_reset_verify = false;
      break;
    case confirmation_null:
      break;
  }

  return true;
}

/////////////////////////////
//
// phares 4/18/98:
// M_DrawInstructions writes the instruction text just below the screen title
//
// cph 2006/08/06 - go back to the Boom version, and then clean up by using
// M_DrawStringCentered (much better than all those magic 'x' valies!)

#define INSTRUCTION_Y 190

static void M_DrawInstructionString(int cr, const char *str)
{
  M_DrawStringCentered(160, INSTRUCTION_Y, cr, str);
}

static void M_DrawInstructions(void)
{
  const setup_menu_t *s = current_setup_menu + set_menu_itemon;
  menu_flags_t flags = s->m_flags;

  if (flags & S_PERC_RANGE)
    flags |= S_PERC;

  // There are different instruction messages depending on whether you
  // are changing an item or just sitting on it.

  if (setup_select) {
    switch (flags & (S_INPUT | S_YESNO | S_WEAP | S_NUM | S_PERC | S_COLOR | S_CRITEM | S_CRBLOOD | S_CRCHOICE | S_FILE | S_CHOICE | S_THERMO | S_NAME)) {
      case S_INPUT:
        M_DrawInstructionString(cr_info_edit, "Press key or button for this action");
        break;
      case S_YESNO:
        M_DrawInstructionString(cr_info_edit, "Press ENTER key to toggle");
        break;
      case S_WEAP:
        M_DrawInstructionString(cr_info_edit, "Enter weapon number");
        break;
      case S_PERC:
        M_DrawInstructionString(cr_info_edit, "Enter percent. Press ENTER when finished.");
        break;
      case S_NUM:
        M_DrawInstructionString(cr_info_edit, "Enter value. Press ENTER when finished.");
        break;
      case S_COLOR:
        M_DrawInstructionString(cr_info_edit, "Select color and press enter");
        break;
      case S_CRITEM:
      case S_CRBLOOD:
      case S_CHOICE:
      case S_CRCHOICE:
      case S_THERMO:
      case S_THERMO | S_CHOICE:
        M_DrawInstructionString(cr_info_edit, "Press left or right to choose");
        break;
      case S_FILE:
        M_DrawInstructionString(cr_info_edit, "Type/edit filename and Press ENTER");
        break;
      case S_NAME:
        M_DrawInstructionString(cr_info_edit, "Type / edit author and Press ENTER");
        break;
      default:
        break;
    }
  }
  else {
    if (flags & S_INPUT)
      M_DrawInstructionString(cr_info_highlight, "Press Enter to Change, Del to Clear");
    else if (flags & S_FUNC)
      M_DrawInstructionString(cr_info_highlight, "Press Enter to Select");
    else if (M_SetupItemCanReset(s))
      M_DrawInstructionString(cr_info_highlight, "Press Enter to Change, Reset for default");
    else
      M_DrawInstructionString(cr_info_highlight, "Press Enter to Change");
  }
}

static const char *empty_list[] = { NULL };

#define TITLE(page_name, offset_x) { page_name, S_SKIP | S_TITLE, m_null, g_null, offset_x }
#define TITLE_ADV(page_name, game, offset_x) { page_name, S_SKIP | S_TITLE, m_null, game, offset_x }
#define NEXT_PAGE(page) { "", S_SKIP | S_NEXT, m_null, g_null, 318, 0, 0, 0, .menu = page }
#define PREV_PAGE(page) { "", S_SKIP | S_PREV | S_LEFTJUST, m_null, g_null, 2, 0, 0, 0, .menu = page }
#define FINAL_ENTRY { 0, S_SKIP | S_END, m_null, g_null }
#define EMPTY_LINE { 0, S_SKIP, m_null, g_null }
#define EMPTY_LINE_ADV(game) { 0, S_SKIP, m_null, game }
#define NEW_COLUMN { 0, S_SKIP | S_RESET_Y, m_null, g_null }

#define DEPEND(config, value)     (const setup_menu_dependent_t[]){{ config, value, false }}, 1
#define EXCLUDE(config, value)    (const setup_menu_dependent_t[]){{ config, value, true }}, 1
#define DEPEND_MULTI(listname) listname, listname##_count

#define TITLE_DEPEND(page_name, offset_x, config, value) { page_name, S_SKIP | S_TITLE, m_null, g_null, offset_x, 0, 0, empty_list, DEPEND(config, value)}
#define DEPEND_SW                 0, empty_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE)
#define DEPEND_GL                 0, empty_list, DEPEND(dsda_config_videomode, OPENGL_MODE)

#define FUNC(action_name, flags, offset_x, action_func) { action_name, !(flags) ? (S_FUNC) : (S_FUNC | flags), m_null, g_null, offset_x, .action = action_func }
#define FUNC_DEPEND(action_name, flags, game, offset_x, action_func, config, value) { action_name, !(flags) ? (S_FUNC) : (S_FUNC | flags), m_null, game, offset_x, 0, 0, empty_list, DEPEND(config, value), .action = action_func }
#define FUNC_EXCLUDE(action_name, flags, game, offset_x, action_func, config, value) { action_name, !(flags) ? (S_FUNC) : (S_FUNC | flags), m_null, game, offset_x, 0, 0, empty_list, EXCLUDE(config, value), .action = action_func }
#define FUNC_DEPEND_MULTI(action_name, flags, game, offset_x, action_func, listname) { action_name, !(flags) ? (S_FUNC) : (S_FUNC | flags), m_null, game, offset_x, 0, 0, empty_list, DEPEND_MULTI(listname), .action = action_func }

#define DEPEND_LIST(name, ...) \
  static const setup_menu_dependent_t name[] = { __VA_ARGS__ }; \
  enum { name##_count = sizeof(name) / sizeof(name[0]) }
#define DEP(config, value)   { config, value, false }
#define EXC(config, value)   { config, value, true }

//
// Save / restore what menu tab we are on
//

static setup_menu_t *M_GetFirstSetupPage(setup_menu_t *menu)
{
  setup_menu_t *ptr;
  setup_menu_t *prev;

  if (!menu)
    return NULL;

  for (;;)
  {
    prev = NULL;

    for (ptr = menu; !(ptr->m_flags & S_END); ptr++)
    {
      if (ptr->m_flags & S_PREV)
      {
        prev = ptr->menu;
        break;
      }
    }

    if (prev == NULL)
      break;

    menu = prev;
  }

  return menu;
}

typedef struct
{
  setup_menu_t *menu;
  int page;
} setup_page_data_t;

static setup_page_data_t setup_page_data[64];
static int setup_page_count = 0;

static int *M_SetupPageData(setup_menu_t *menu)
{
  setup_page_data_t *page_data;
  int i;

  menu = M_GetFirstSetupPage(menu);

  if (!menu)
    I_Error("M_SetupPageInfo: No Menu Found");

  for (i = 0; i < setup_page_count; i++)
    if (setup_page_data[i].menu == menu)
      return &setup_page_data[i].page;

  if (setup_page_count >= arrlen(setup_page_data))
    I_Error("M_SetupPageInfo: Page Count Overflow");

  page_data = &setup_page_data[setup_page_count];

  page_data->menu = menu;
  page_data->page = 0;

  setup_page_count++;

  return &page_data->page;
}

static int M_LoadSetupPageData(setup_menu_t *menu)
{
  return *M_SetupPageData(menu);
}

static void M_SaveSetupPage(setup_menu_t *menu, int page)
{
  *M_SetupPageData(menu) = page;
}

static void M_LoadSetupPage(menu_t *menu, dboolean *setup_flag, setup_menu_t *setup_menu)
{
  setup_menu_t *ptr;
  int page;

  // mostly for sub-menus
  M_TrackLastPage(menu, setup_flag, setup_menu);

  page = M_LoadSetupPageData(setup_menu);

  M_UpdateSetupMenu(M_GetFirstSetupPage(setup_menu));
  current_page = 0;

  while (page > 0)
  {
    ptr = current_setup_menu;

    while (!(ptr->m_flags & S_END))
    {
      if (ptr->m_flags & S_NEXT)
      {
        M_UpdateSetupMenu(ptr->menu);
        current_page++;
        page--;
        break;
      }

      ptr++;
    }

    if (ptr->m_flags & S_END)
      break;
  }
}

//
// Menu Stuff
//

static void M_ClearSetupMenuState(void)
{
  // menus
  set_general_active = false;
  set_keybnd_active = false;
  set_demos_active = false;
  set_display_active = false;
  set_compatibility_active = false;
  set_skill_builder_active = false;
  set_weapon_active = false;
  set_auto_active = false;

  // submenus
  sub_advanced_audio_active = false;
  sub_mouse_active = false;
  sub_gamepad_active = false;
  sub_chasecam_active = false;
  sub_palette_active = false;
  sub_colored_blood_active = false;
  sub_trans_active = false;
  sub_statbar_color_active = false;
  sub_obituary_active = false;
  sub_announce_active = false;
  sub_exhud_active = false;
  sub_status_widgets_active = false;
  sub_crosshair_active = false;
  sub_overflows_active = false;
  sub_automap_marker_active = false;
  sub_automap_opengl_active = false;
  sub_color_active = false;

  // special types
  colorbox_active = false;
  level_table_active = false;
  M_ClearSetupPageContext();
}

static void M_EnterSetupMenu(menu_t *menu, dboolean *setup_flag,
                             setup_menu_t *setup_menu,
                             const char **page_labels, int visible_tabs,
                             setup_menu_t **page_menus)
{
  M_SetupNextMenu(menu);

  M_ClearSetupMenuState();
  setup_active = true;
  *setup_flag = true;
  M_SetSetupPageContext(page_labels, visible_tabs, page_menus);
  setup_select = false;
  colorbox_active = false;
  setup_gather = false;

  M_LoadSetupPage(menu, setup_flag, setup_menu);
}

static void M_EnterSetupAdv(menu_t *menu, dboolean *setup_flag,
                            setup_menu_t *setup_menu,
                            const char **page_labels, int visible_tabs,
                            setup_menu_t **page_menus)
{
  // Enter Setup Menu
  M_EnterSetupMenu(menu, setup_flag, setup_menu,
                   page_labels, visible_tabs, page_menus);
  setup_active_secondary = false;
}

static void M_EnterSubSetupAdv(menu_t *menu, dboolean *setup_flag,
                            setup_menu_t *setup_menu,
                            const char **page_labels, int visible_tabs,
                            setup_menu_t **page_menus)

#define M_EnterSetup(menu, setup_flag, page_menus, page_labels) \
  M_EnterSetupAdv((menu), (setup_flag), (page_menus)[0],        \
                  (page_labels), sizeof(page_labels),       \
                  (page_menus))

#define M_EnterSubSetup(menu, setup_flag, page_menus, page_labels) \
  M_EnterSubSetupAdv((menu), (setup_flag), (page_menus)[0],        \
                     (page_labels), sizeof(page_labels),       \
                     (page_menus))

{
  // Set last setup item info
  M_SetSetupMenuItemOn(set_menu_itemon);
  prev_menu_itemon = set_menu_itemon;
  prev_setup_page_context = setup_page_context;

  // Enter SubSetup Menu
  M_EnterSetupMenu(menu, setup_flag, setup_menu,
                   page_labels, visible_tabs, page_menus);
  setup_active_secondary = true;
}

/////////////////////////////
//
// The Key Binding Screen tables.

#define KB_X  170

// Definitions of the (in this case) four key binding screens.

static const char *keys_pages[] =
{
  "Movement",
  "Weapons",
  "Automap",
  "Game",
  "Misc",
  "Toggles",
  "Menus",
  "Inventory",
  "Cheats",
  "Scripts",
  "Build",
  NULL
};

setup_menu_t keys_movement_settings[];
setup_menu_t keys_weapons_settings[];
setup_menu_t keys_automap_settings[];
setup_menu_t keys_game_settings[];
setup_menu_t keys_misc_settings[];
setup_menu_t keys_toggles_settings[];
setup_menu_t keys_menus_settings[];
setup_menu_t keys_inventory_settings[];
setup_menu_t keys_cheats_settings[];
setup_menu_t keys_scripts_settings[];
setup_menu_t keys_build_settings[];

// The table which gets you from one screen table to the next.

setup_menu_t* keys_settings[] =
{
  keys_movement_settings,
  keys_weapons_settings,
  keys_automap_settings,
  keys_game_settings,
  keys_misc_settings,
  keys_toggles_settings,
  keys_menus_settings,
  keys_inventory_settings,
  keys_cheats_settings,
  keys_scripts_settings,
  keys_build_settings,
  NULL
};

// The first Key Binding screen table.
// Note that the Y values are ascending. If you need to add something to
// this table, (well, this one's not a good example, because it's full)
// you need to make sure the Y values still make sense so everything gets
// displayed.
//
// Note also that the first screen of each set has a line for the reset
// button. If there is more than one screen in a set, the others don't get
// the reset button.
//
// Note also that this screen has a "->" line. This acts like an
// item, in that 'activating' it moves you along to the next screen. If
// there's a "<-" item on a screen, it behaves similarly, moving you
// to the previous screen. If you leave these off, you can't move from
// screen to screen.

setup_menu_t keys_movement_settings[] =  // Key Binding screen strings
{
  { "Input Profile", S_NUM | S_NORESET, m_conf, g_all, KB_X, dsda_config_input_profile },
  EMPTY_LINE,
  { "Forward",       S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_forward },
  { "Backward",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_backward },
  { "Strafe Left",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_strafeleft },
  { "Strafe Right",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_straferight },
  { "Use",           S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_use },
  { "Run",           S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_speed },
  { "Strafe",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_strafe },
  { "Turn Left",     S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_turnleft },
  { "Turn Right",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_turnright },
  { "180 Turn",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_reverse },
  { "Jump",          S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_jump },
  EMPTY_LINE,
  TITLE("Toggles", KB_X),
  { "Autorun",       S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_autorun },
  { "Free Look",     S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_mlook },
  { "Vertmouse",     S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_novert },
  { "View Zoom",   S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_zoom },
  EMPTY_LINE_ADV(g_raven),
  TITLE_ADV("Raven", g_raven, KB_X),
  { "Look Up", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_lookup },
  { "Look Down", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_lookdown },
  { "Look Center", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_lookcenter },
  { "Fly Up", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_flyup },
  { "Fly Down", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_flydown },
  { "Fly Drop", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_flycenter },

  NEXT_PAGE(keys_weapons_settings),
  FINAL_ENTRY
};

setup_menu_t keys_weapons_settings[] =  // Key Binding screen strings
{
  { "Fire",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_fire },
  EMPTY_LINE,
  { "Fist",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon1 },
  { "Pistol",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon2 },
  { "Shotgun",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon3 },
  { "Chaingun",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon4 },
  { "Rocket",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon5 },
  { "Plasma",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon6 },
  { "BFG",       S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon7 },
  { "Chainsaw",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon8 },
  { "SSG",       S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_weapon9 },
  EMPTY_LINE,
  { "Next",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_nextweapon },
  { "Previous",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_prevweapon },
  { "Best",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_toggleweapon },

  PREV_PAGE(keys_movement_settings),
  NEXT_PAGE(keys_automap_settings),
  FINAL_ENTRY
};

setup_menu_t keys_automap_settings[] =  // Key Binding screen strings
{
  { "Toggle Automap",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_map },
  EMPTY_LINE,
  { "Follow",           S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_follow },
  { "Zoom In",          S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_zoomin },
  { "Zoom Out",         S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_zoomout },
  { "Shift Up",         S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_up },
  { "Shift Down",       S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_down },
  { "Shift Left",       S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_left },
  { "Shift Right",      S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_right },
  { "Mouse Panning",    S_INPUT|S_NYAN, m_map, g_all, KB_X, 0, dsda_input_map_mouse_pan },
  { "Mark Place",       S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_mark },
  { "Clear Last Mark",  S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_clear },
  { "Full/Zoom",        S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_gobig },
  { "Grid",             S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_grid },
  { "Rotate",           S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_rotate },
  { "Overlay",          S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_overlay },
  { "Textured",         S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_textured },
  { "Highlight By Tag", S_INPUT, m_map, g_all, KB_X, 0, dsda_input_map_highlight_by_tag },

  PREV_PAGE(keys_weapons_settings),
  NEXT_PAGE(keys_game_settings),
  FINAL_ENTRY
};

setup_menu_t keys_game_settings[] =  // Key Binding screen strings
{
  { "Save",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_savegame },
  { "Load",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_loadgame },
  { "Quicksave",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_quicksave },
  { "Quickload",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_quickload },
  { "Level Table", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_level_table },
  { "Console",     S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_console },
  { "End Game",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_endgame },
  { "Quit",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_quit },
  EMPTY_LINE,

  TITLE("Screen", KB_X),
  // phares 4/13/98:
  // key_escape can no longer be rebound. This keeps the
  // player from getting themselves in a bind where they can't remember how
  // to get to the menus
  // { "MENU",        S_SKIP|S_KEEP|S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_escape },
  { "Help",              S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_help },
  { "Pause",             S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_pause },
  { "Volume",            S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_soundvolume },
  { "Hud",               S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_hud },
  { "Cycle Full Hud", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_cycle_hud },
  { "Gamma Fix",         S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_gamma },
  { "Extra Brightness",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_extra_brightness },
  { "Spy",               S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_spy },
  { "Larger View",       S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_zoomin },
  { "Smaller View",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_zoomout },
  { "Screenshot",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_screenshot },
  { "Repeat Message",    S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_repeat_message },

  PREV_PAGE(keys_automap_settings),
  NEXT_PAGE(keys_misc_settings),
  FINAL_ENTRY
};

#define MS_X 200

setup_menu_t keys_misc_settings[] =
{
  { "Restart Map/Demo",         S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_restart },
  { "Next Level",               S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_nextlevel },
  { "Previous Level",           S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_prevlevel },
  { "Rewind",                   S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_rewind },
  { "Store Quick Key Frame",    S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_store_quick_key_frame },
  { "Restore Quick Key Frame",  S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_restore_quick_key_frame },
  { "Fake Archvile Jump",       S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_avj },
  { "Random Music",             S_INPUT|S_NYAN, m_scrn, g_all, MS_X, 0,  dsda_input_idmusrr},
  EMPTY_LINE,
  TITLE("Game Speed", MS_X),
  { "Speed Up",                 S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_speed_up },
  { "Speed Down",               S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_speed_down },
  { "Reset to Default",         S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_speed_default },
  EMPTY_LINE,
  TITLE("Demos", MS_X),
  { "Start/Stop Skipping",      S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_demo_skip },
  { "End Level",                S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_demo_endlevel },
  { "Join",                     S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_join_demo },
  { "Demo Camera Mode",         S_INPUT,        m_scrn, g_all, MS_X, 0,  dsda_input_walkcamera },

  PREV_PAGE(keys_game_settings),
  NEXT_PAGE(keys_toggles_settings),
  FINAL_ENTRY
};

setup_menu_t keys_toggles_settings[] = {
  { "Command Display",      S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_command_display },
  { "Coordinate Display",   S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_coordinate_display },
  { "Strict Mode",          S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_strict_mode },
  { "Extended HUD",         S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_exhud },
  { "Free Text",            S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_free_text },
  { "Status Icons",         S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_status_widget },
  { "Status Timers",        S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_timer_widget },
  { "SFX",                  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_mute_sfx },
  { "Music",                S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_mute_music },
  { "Messages",             S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_messages},
  { "Cheat Code Entry",     S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_cheat_codes },
  { "Render Stats",         S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idrate },
  { "FPS",                  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_fps },
  { "Show Alive Monsters",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_showalive },
  { "Show Target's Health", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_target_health },
  { "Free Camera",          S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0,  nyan_input_freecamera },
  EMPTY_LINE,
  TITLE("Cycle", MS_X),
  { "Cycle Input Profile",  S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_cycle_profile },
  { "Cycle Palette",        S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_cycle_palette },
  { "Cycle ExHud Stats", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_cycle_exhud_stats },
  { "Cycle Map Stats", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_cycle_map_stats },

  PREV_PAGE(keys_misc_settings),
  NEXT_PAGE(keys_menus_settings),
  FINAL_ENTRY
};

setup_menu_t keys_menus_settings[] =
{
  { "Next Item",    S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_down },
  { "Prev Item",    S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_up },
  { "Left",         S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_left },
  { "Right",        S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_right },
  { "Backspace",    S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_backspace },
  { "Select Item",  S_INPUT | S_NOCLEAR,  m_menu, g_all, KB_X, 0,  dsda_input_menu_enter },
  { "Exit",         S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_escape},
  { "Clear",        S_INPUT,              m_menu, g_all, KB_X, 0,  dsda_input_menu_clear},
  { "Reset to Default", S_INPUT | S_NYAN, m_menu, g_all, KB_X, 0,  dsda_input_menu_reset},

  PREV_PAGE(keys_toggles_settings),
  NEXT_PAGE(keys_inventory_settings),
  FINAL_ENTRY
};

setup_menu_t keys_inventory_settings[] = {
  { "Inventory Left", S_INPUT, m_scrn, g_all, MS_X, 0, dsda_input_invleft },
  { "Inventory Right", S_INPUT, m_scrn, g_all, MS_X, 0, dsda_input_invright },
  { "Use Artifact", S_INPUT, m_scrn, g_all, MS_X, 0, dsda_input_use_artifact },
  { "Skip Artifact", S_INPUT, m_scrn, g_all, MS_X, 0, dsda_input_skip_artifact },
  EMPTY_LINE_ADV(g_heretic),
  TITLE_ADV("Heretic Inventory", g_heretic, MS_X),
  { "Use Tome Of Power", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_tome },
  { "Use Quartz Flask", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_quartz },
  { "Use Mystic Urn", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_urn },
  { "Use Timebomb", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_bomb },
  { "Use Ring of Invinciblity", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_ring },
  { "Use Chaos Device", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_chaosdevice },
  { "Use Shadowsphere", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_shadowsphere },
  { "Use Wings of Wrath", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_wings },
  { "Use Torch", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_torch },
  { "Use Morph Ovum", S_INPUT, m_scrn, g_heretic, MS_X, 0, dsda_input_arti_morph },
  EMPTY_LINE_ADV(g_hexen),
  TITLE_ADV("Hexen Inventory", g_hexen, MS_X),
  { "Use Icon of the Defender", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_ring },
  { "Use Quartz Flask", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_quartz },
  { "Use Mystic Urn", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_urn },
  { "Use Mystic Ambit Incant", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_incant },
  { "Use Dark Servant", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_summon },
  { "Use Torch", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_torch },
  { "Use Porkalator", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_morph },
  { "Use Wings of Wrath", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_wings },
  { "Use Disc of Repulsion", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_disk },
  { "Use Flechette", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_flechette },
  { "Use Banishment Device", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_banishment },
  { "Use Boots of Speed", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_boots },
  { "Use Krater of Might", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_krater },
  { "Use Dragonskin Bracers", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_hexen_arti_bracers },
  { "Use Chaos Device", S_INPUT, m_scrn, g_hexen, MS_X, 0, dsda_input_arti_chaosdevice },

  PREV_PAGE(keys_menus_settings),
  NEXT_PAGE(keys_cheats_settings),
  FINAL_ENTRY
};

setup_menu_t keys_cheats_settings[] =
{
  { "God Mode", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_iddqd },
  { "Buddha Mode", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_buddha },
  { "Ammo & Keys", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idkfa },
  { "Ammo", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idfa },
  { "No Clipping", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idclip },
  { "Health", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idbeholdh },
  { "Armor", S_INPUT, m_scrn, g_not_hexen, KB_X, 0, dsda_input_idbeholdm },
  { "Invulnerability", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholdv },
  { "Berserk", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholds },
  { "Partial Invisibility", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholdi },
  { "Radiation Suit", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholdr },
  { "Computer Area Map", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholda },
  { "Light Amplification", S_INPUT, m_scrn, g_doom, KB_X, 0, dsda_input_idbeholdl },
  { "Show Position", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_idmypos },
  { "Reveal Map", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_iddt },
  { "Reset Health", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_ponce },
  { "Tome of Power", S_INPUT, m_scrn, g_heretic, KB_X, 0, dsda_input_shazam },
  { "All Artifacts", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_inventory },
  { "Chicken", S_INPUT, m_scrn, g_raven, KB_X, 0, dsda_input_chicken },
  { "No Target", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_notarget },
  { "Freeze", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_freeze },
  { "Interactive Camera", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_camera },
  { "Basilisk", S_INPUT|S_NYAN, m_scrn, g_all, KB_X, 0, dsda_input_basilisk },

  PREV_PAGE(keys_inventory_settings),
  NEXT_PAGE(keys_scripts_settings),
  FINAL_ENTRY
};

setup_menu_t keys_scripts_settings[] = {
  { "Script 0", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_0 },
  { "Script 1", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_1 },
  { "Script 2", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_2 },
  { "Script 3", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_3 },
  { "Script 4", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_4 },
  { "Script 5", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_5 },
  { "Script 6", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_6 },
  { "Script 7", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_7 },
  { "Script 8", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_8 },
  { "Script 9", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_script_9 },

  PREV_PAGE(keys_cheats_settings),
  NEXT_PAGE(keys_build_settings),
  FINAL_ENTRY
};

setup_menu_t keys_build_settings[] = {
  { "Toggle Build Mode", S_INPUT, m_scrn, g_all, KB_X, 0, dsda_input_build },
  EMPTY_LINE,
  { "Advance Frame", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_advance_frame },
  { "Reverse Frame", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_reverse_frame },
  { "Reset Command", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_reset_command },
  { "Toggle Source", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_source },
  EMPTY_LINE,
  TITLE("Controls", KB_X),
  { "Forward", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_forward },
  { "Backward", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_backward },
  { "Fine Forward", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_fine_forward },
  { "Fine Backward", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_fine_backward },
  { "Turn Left", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_turn_left },
  { "Turn Right", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_turn_right },
  { "Strafe Left", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_strafe_left },
  { "Strafe Right", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_strafe_right },
  { "Fine Strafe Left", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_fine_strafe_left },
  { "Fine Strafe Right", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_fine_strafe_right },
  EMPTY_LINE,
  { "Use", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_use },
  { "Fire", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_fire },
  { "Fist", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon1 },
  { "Pistol", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon2 },
  { "Shotgun", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon3 },
  { "Chaingun", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon4 },
  { "Rocket", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon5 },
  { "Plasma", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon6 },
  { "BFG", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon7 },
  { "Chainsaw", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon8 },
  { "SSG", S_INPUT, m_build, g_all, KB_X, 0, dsda_input_build_weapon9 },

  PREV_PAGE(keys_scripts_settings),
  FINAL_ENTRY
};

// Setting up for the Key Binding screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_KeyBindings(int choice)
{
  M_EnterSetupAdv(&KeybndDef, &set_keybnd_active, keys_settings[0],
                  keys_pages, 5, keys_settings);
}

// The drawing part of the Key Bindings Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawKeybnd(void)
{
  M_ChangeMenu(NULL, mnact_full);

  // Set up the Key Binding screen

  M_DrawBackground(g_menu_flat); // Draw background

  // proff/nicolas 09/20/98 -- changed for hi-res
  M_DrawTitle(2, "Key Bindings", cr_title); // M_KEYBND
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// The Weapon Screen tables.

#define WP_X 223
#define WP1_X 150

static const char *weapon_attack_alignment_strings[] = {
  "Off", "Horizontal", "Centered", "Bobbing", NULL
};

// There's only one weapon settings screen (for now). But since we're
// trying to fit a common description for screens, it gets a setup_menu_t,
// which only has one screen definition in it.
//
// Note that this screen has no PREV or NEXT items, since there are no
// neighboring screens.

static const char *weap_pages[] =
{
  "Prefs",
  "Priority",
  NULL
};

setup_menu_t weap_pref_settings[], weap_priority_settings[];

setup_menu_t* weap_settings[] =
{
  weap_pref_settings,
  weap_priority_settings,
  NULL
};

static const char* weap_switch_speed_list[] =
{
  [WEAPON_SPEED_SLOW] = "Slow",
  [WEAPON_SPEED_DEFAULT] = "Default",
  [WEAPON_SPEED_FAST] = "Fast",
  [WEAPON_SPEED_FASTER] = "Faster",
  [WEAPON_SPEED_INSTANT] = "Instant",
  NULL
};

setup_menu_t weap_pref_settings[] =  // Weapons Settings screen
{
  TITLE("Gameplay", WP_X),
  { "Boom Weapon Auto Switch", S_YESNO, m_conf, g_all, WP_X, dsda_config_switch_when_ammo_runs_out },
  { "Auto Switch on Pickup", S_YESNO, m_conf, g_all, WP_X, dsda_config_switch_weapon_on_pickup },
  { "Weapon Switch Speed", S_CHOICE | S_NYAN, m_conf, g_all, WP_X, dsda_config_switch_speed, 0, weap_switch_speed_list },
  { "Berserk Fist Over Chainsaw", S_YESNO | S_NYAN, m_conf, g_doom, WP_X, dsda_config_switch_berserk_preferred },
  { "Direct Vertical Aiming", S_YESNO | S_NYAN, m_conf, g_all, WP_X, dsda_config_disable_horiz_autoaim },
  EMPTY_LINE,
  TITLE("Cosmetic", WP_X),
  { "View Bob", S_THERMO | S_PERC_RANGE, m_conf, g_all, WP1_X, dsda_config_viewbob },
  { "Weapon Bob", S_THERMO | S_PERC_RANGE, m_conf, g_all, WP1_X, dsda_config_weaponbob },
  EMPTY_LINE,
  { "Weapon Attack Alignment", S_CHOICE, m_conf, g_all, WP_X, dsda_config_weapon_attack_alignment, 0, weapon_attack_alignment_strings },
  { "Weapon Freelook Tilt", S_YESNO | S_NYAN, m_conf, g_all, WP_X, nyan_config_weapon_freelook_tilt },
  { "Hide Weapon", S_YESNO, m_conf, g_all, WP_X, dsda_config_hide_weapon },

  NEXT_PAGE(weap_priority_settings),
  FINAL_ENTRY
};

setup_menu_t weap_priority_settings[] =  // Weapons Settings screen
{
  { "1st Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_1 },
  { "2nd Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_2 },
  { "3rd Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_3 },
  { "4th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_4 },
  { "5th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_5 },
  { "6th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_6 },
  { "7th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_7 },
  { "8th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_8 },
  { "9th Choice Weapon", S_WEAP, m_conf, g_all, WP_X, dsda_config_weapon_choice_9 },

  PREV_PAGE(weap_pref_settings),
  FINAL_ENTRY
};

// Setting up for the Weapons screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Weapons(int choice)
{
  M_EnterSetup(&WeaponDef, &set_weapon_active, weap_settings, weap_pages);
}


// The drawing part of the Weapons Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawWeapons(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat); // Draw background

  // proff/nicolas 09/20/98 -- changed for hi-res
  M_DrawTitle(2, "Weapons", cr_title); // M_WEAP
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// The Automap tables.

#define AU_X 260
#define AA_X 200

static const char *auto_pages[] =
{
  "Options",
  "Appearance",
  "Colors",
  NULL
};

setup_menu_t auto_options_settings[];
setup_menu_t auto_appearance_settings[];
setup_menu_t auto_colors_settings[];

setup_menu_t* auto_settings[] =
{
  auto_options_settings,
  auto_appearance_settings,
  auto_colors_settings,
  NULL
};

setup_menu_t auto_options_settings[] =
{
  { "Locked doors blink", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_blinking_locks },
  { "Show Secrets only after entering", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_secret_after },
  { "Grid cell size 8..256, -1 for auto", S_NUM, m_conf, g_all, AU_X, dsda_config_map_grid_size },
  { "Pan speed (1..32)", S_NUM, m_conf, g_all, AU_X, dsda_config_map_pan_speed },
  { "Zoom speed (1..32)", S_NUM, m_conf, g_all, AU_X, dsda_config_map_scroll_speed },
  { "Use mouse wheel for zooming", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_wheel_zoom },
  { "Use mouse panning", S_YESNO | S_NYAN, m_conf, g_all, AU_X, dsda_config_automap_mouse_pan },
  { "Show Minimap", S_YESNO, m_conf, g_all, AU_X, dsda_config_show_minimap },
  EMPTY_LINE,
  { "Automap Stat Icons", S_YESNO | S_NYAN, m_conf, g_all, AU_X, dsda_config_map_stat_icons },
  { "Cycle Level Title / Author", S_YESNO | S_NYAN, m_conf, g_all, AU_X, dsda_config_map_title_author_cycle },
  { "Use Automap Hud for Fullscreen", S_YESNO | S_NYAN, m_conf, g_all, AU_X, dsda_config_full_automap_exhud },
  EMPTY_LINE,
  TITLE("Components", AU_X),
  { "Stat Totals", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_totals },
  { "Player Coordinates", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_coordinates },
  { "Level / Total Time", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_time },
  { "Level Title", S_YESNO, m_conf, g_all, AU_X, dsda_config_map_title },

  NEXT_PAGE(auto_appearance_settings),
  FINAL_ENTRY
};

#define T_X 180

static const char *map_things_appearance_list[] =
{
  "classic",
  "scaled",
  NULL
};

static const char *map_player_arrow_list[] = { "Default", "Modern", "Doom", "Raven", NULL };
static const char *automap_linesize_list[] = { "Auto", "1x", "2x", "3x", "4x", "5x", "6x", NULL };

setup_menu_t auto_appearance_settings[] =
{
  { "Lines Width", S_CHOICE | S_NYAN, m_conf, g_all, AA_X, dsda_config_automap_linesize, 0, automap_linesize_list },
  { "Things appearance", S_CHOICE, m_conf, g_all, AA_X, dsda_config_map_things_appearance, 0, map_things_appearance_list },
  { "Player Arrow Style", S_CHOICE | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_player_arrow, 0, map_player_arrow_list },
  { "Show Thing Hitboxes", S_YESNO | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_things_hitbox },
  { "Show Line Traces", S_YESNO, m_conf, g_all, AA_X, dsda_config_map_traces },
  FUNC("Marker Options", S_NYAN, AA_X, M_Sub_AutoMapMarker),
  FUNC_DEPEND("OpenGL Options", S_NYAN, g_all, AA_X, M_Sub_AutoMapOpenGL, dsda_config_videomode, OPENGL_MODE),
  EMPTY_LINE,
  TITLE("Background", AA_X),
  { "Automap background", S_YESNO | S_NYAN, m_conf, g_all, AA_X, dsda_config_automap_background },
  { "Background shade", S_PERC | S_NYAN, m_conf, g_all, AA_X, dsda_config_automap_background_shade, 0, empty_list, EXCLUDE(dsda_config_automap_background, false) },
  { "Parallex Effect", S_YESNO | S_NYAN, m_conf, g_all, AA_X, dsda_config_automap_parallax, 0, empty_list, EXCLUDE(dsda_config_automap_background, false) },
  EMPTY_LINE,
  TITLE("Trail", AA_X),
  { "Player Trail", S_YESNO, m_conf, g_all, AA_X, dsda_config_map_trail },
  { "Include Collisions", S_YESNO, m_conf, g_all, AA_X, dsda_config_map_trail_collisions, 0, empty_list, DEPEND(dsda_config_map_trail, true) },
  { "Player Trail Size", S_NUM, m_conf, g_all, AA_X, dsda_config_map_trail_size, 0, empty_list, DEPEND(dsda_config_map_trail, true) },

  PREV_PAGE(auto_options_settings),
  NEXT_PAGE(auto_colors_settings),
  FINAL_ENTRY
};

setup_menu_t auto_colors_settings[] =  // 2st AutoMap Settings screen
{
  { "Background",                           S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_back },
  { "Grid lines",                           S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_grid },
  { "Normal 1s wall",                       S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_wall },
  { "Line at floor height change",          S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_fchg },
  { "Line at ceiling height change",        S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_cchg },
  { "Line at sector with floor = ceiling",  S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_clsd },
  { "Red key",                              S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_rkey },
  { "Blue key",                             S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_bkey },
  { "Yellow key",                           S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_ykey },
  { "Red door",                             S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_rdor },
  { "Blue door",                            S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_bdor },
  { "Yellow door",                          S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_ydor },
  EMPTY_LINE_ADV(g_doom),
  { "Teleporter line",                      S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_tele },
  { "Secret sector boundary",               S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_secr },
  { "Revealed secret sector boundary",      S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_revsecr },
  { "Tag finder line",                      S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_tagfinder },
  //jff 4/23/98 add exit line to automap
  { "Exit line",                            S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_exit },
  { "Alt secret exit line",                 S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_exitsecr },
  { "Computer map unseen line",             S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_unsn },
  { "Line w/no floor/ceiling changes",      S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_flat },
  { "General sprite",                       S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_sprt },
  { "Pickup sprite",                        S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_pickup },
  { "Countable enemy sprite",               S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_enemy },      // cph 2006/06/30
  { "Countable item sprite",                S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_item },       // mead 3/4/2003
  { "Hitboxes",                             S_COLOR|S_NYAN, m_conf, g_doom, AU_X, dsda_config_mapcolor_hitbox },
  { "Crosshair",                            S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_hair },
  { "Line automap markers",                 S_COLOR|S_NYAN, m_conf, g_doom, AU_X, dsda_config_mapcolor_marker },
  { "Single player arrow",                  S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_sngl },
  { "Your colour in multiplayer",           S_COLOR, m_conf, g_doom,  AU_X, dsda_config_mapcolor_me },
  EMPTY_LINE_ADV(g_doom),
  { "Player trail 1",                       S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_trail_1 },
  { "Player trail 2",                       S_COLOR, m_conf, g_doom, AU_X, dsda_config_mapcolor_trail_2 },

  // Heretic Automap Colors
  { "Background",                           S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_back },
  { "Grid lines",                           S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_grid },
  { "Normal 1s wall",                       S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_wall },
  { "Line at floor height change",          S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_fchg },
  { "Line at ceiling height change"      ,  S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_cchg },
  { "Line at sector with floor = ceiling",  S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_clsd },
  { "Green key",                            S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_gkey },
  { "Blue key",                             S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_bkey },
  { "Yellow key",                           S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_ykey },
  { "Green door",                           S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_gdor },
  { "Blue door",                            S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_bdor },
  { "Yellow door",                          S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_ydor },
  EMPTY_LINE_ADV(g_heretic),
  { "Teleporter line",                      S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_tele },
  { "Secret sector boundary",               S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_secr },
  { "Revealed secret sector boundary",      S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_revsecr },
  { "Tag finder line",                      S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_tagfinder },
  { "Exit line",                            S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_exit },
  { "Alt secret exit line",                 S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_exitsecr },
  { "Map unseen line",                      S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_unsn },
  { "Line w/no floor/ceiling changes",      S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_flat },
  { "General sprite",                       S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_sprt },
  { "Pickup sprite",                        S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_pickup },
  { "Countable enemy sprite",               S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_enemy },      // cph 2006/06/30
  { "Countable item sprite",                S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_item },       // mead 3/4/2003
  { "Hitboxes",                             S_COLOR|S_NYAN, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_hitbox },
  { "Crosshair",                            S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_hair },
  { "Line automap markers",                 S_COLOR|S_NYAN, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_marker },
  { "Single player arrow",                  S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_sngl },
  { "Your colour in multiplayer",           S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_me },
  EMPTY_LINE_ADV(g_heretic),
  { "Player trail 1",                       S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_trail_1 },
  { "Player trail 2",                       S_COLOR, m_conf, g_heretic, AU_X, dsda_config_mapcolor_heretic_trail_2 },

  // Hexen Automap Colors
  { "Background",                          S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_back },
  { "Grid lines",                          S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_grid },
  { "Normal 1s wall",                      S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_wall },
  { "Line at floor height change",         S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_fchg },
  { "Line at ceiling height change",       S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_cchg },
  { "Line at sector with floor = ceiling", S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_clsd },
  { "Key",                                 S_COLOR|S_NYAN, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_key },
  { "Locked door",                         S_COLOR|S_NYAN, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_dor },
  { "Puzzle item",                         S_COLOR|S_NYAN, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_puzzle },
  EMPTY_LINE_ADV(g_hexen),
  { "Teleporter line",                     S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_tele },
  { "Tag finder line",                     S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_tagfinder },
  { "Exit line",                           S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_exit },
  { "Map unseen line",                     S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_unsn },
  { "Line w/no floor/ceiling changes",     S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_flat },
  { "General sprite",                      S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_sprt },
  { "Pickup sprite",                       S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_pickup },
  { "Countable enemy sprite",              S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_enemy },      // cph 2006/06/30
  { "Artifact sprite",                     S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_item },       // mead 3/4/2003
  { "Hitboxes",                            S_COLOR|S_NYAN, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_hitbox },
  { "Crosshair",                           S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_hair },
  { "Line automap markers",                S_COLOR|S_NYAN, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_marker },
  { "Single player arrow",                 S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_sngl },
  { "Your colour in multiplayer",          S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_me },
  EMPTY_LINE_ADV(g_hexen),
  { "Player trail 1",                      S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_trail_1 },
  { "Player trail 2",                      S_COLOR, m_conf, g_hexen, AU_X, dsda_config_mapcolor_hexen_trail_2 },

  PREV_PAGE(auto_appearance_settings),
  FINAL_ENTRY
};

// Setting up for the Automap screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Automap(int choice)
{
  M_EnterSetup(&AutoMapDef, &set_auto_active, auto_settings, auto_pages);
}

/////////////////////////////
//
// Sub Menu - Automap Marker Features

static const char *automap_marker_pages[] =
{
  "Marker Options",
  NULL
};

setup_menu_t automap_marker_adv_settings[];

setup_menu_t* automap_marker_settings[] =
{
  automap_marker_adv_settings,
  NULL
};

static const char *map_marker_style_list[] = { "Classic", "Line", NULL };
static const char *map_key_marker_style_list[] = { "Sprite", "Line", NULL };

setup_menu_t automap_marker_adv_settings[] = {
  { "Automap Marker Style", S_CHOICE | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_marker_style, 0, map_marker_style_list },
  { "Always Show Keys", S_YESNO | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_show_keys },
  EMPTY_LINE,
  TITLE_ADV("Advanced", g_all, AA_X),
  { "Automap Key Style", S_CHOICE | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_key_style, 0, map_key_marker_style_list },
  { "Automap Sprite Scale", S_THERMO | S_PERC | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_sprite_scale, .thermo_step = 10 },
  { "Minimap Sprite Scale", S_THERMO | S_PERC | S_NYAN, m_conf, g_all, AA_X, dsda_config_map_minimap_sprite_scale, .thermo_step = 10 },

  FINAL_ENTRY
};

static void M_Sub_AutoMapMarker(void)
{
  M_EnterSubSetup(&SubAutoMapMarkerDef, &sub_automap_marker_active, automap_marker_settings, automap_marker_pages);
}

static void M_Sub_DrawAutoMapMarker(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Automap", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Automap OpenGL Features

static const char *automap_opengl_pages[] =
{
  "OpenGL Options",
  NULL
};

setup_menu_t automap_opengl_adv_settings[];

setup_menu_t* automap_opengl_settings[] =
{
  automap_opengl_adv_settings,
  NULL
};

setup_menu_t automap_opengl_adv_settings[] = {
  { "Textured map", S_YESNO, m_conf, g_all, AA_X, dsda_config_map_textured, DEPEND_GL },
  { "Textured map", S_PERC, m_conf, g_all, AA_X, dsda_config_map_textured_trans, DEPEND_GL },
  { "Textured map on overlay", S_PERC, m_conf, g_all, AA_X, dsda_config_map_textured_overlay_trans, DEPEND_GL },
  { "Lines on overlay", S_PERC, m_conf, g_all, AA_X, dsda_config_map_lines_overlay_trans, DEPEND_GL },
  { "GL Nice Icons", S_YESNO, m_conf, g_all, AA_X, dsda_config_map_things_nice, DEPEND_GL },

  FINAL_ENTRY
};

static void M_Sub_AutoMapOpenGL(void)
{
  M_EnterSubSetup(&SubAutoMapOpenGLDef, &sub_automap_opengl_active, automap_opengl_settings, automap_opengl_pages);
}

static void M_Sub_DrawAutoMapOpenGL(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Automap", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

// Data used by the color palette that is displayed for the player to
// select colors.

int color_palette_x; // X position of the cursor on the color palette
int color_palette_y; // Y position of the cursor on the color palette

// M_DrawColPal() draws the color palette when the user needs to select a
// color.

// phares 4/1/98: now uses a single lump for the palette instead of
// building the image out of individual paint chips.

static void M_DrawColPal(void)
{
  int cpx, cpy;

  // Draw a background, border, and paint chips

  // proff/nicolas 09/20/98 -- changed for hi-res
  // CPhipps - patch drawing updated
  V_DrawMenuNamePatch(COLORPALXORIG-5, COLORPALYORIG-5, "M_COLORS", CR_DEFAULT, VPT_STRETCH);

  // Draw the cursor around the paint chip
  // (cpx,cpy) is the upper left-hand corner of the paint chip

  cpx = COLORPALXORIG+color_palette_x*(CHIP_SIZE)-1;
  cpy = COLORPALYORIG+color_palette_y*(CHIP_SIZE)-1;
  // proff 12/6/98: Drawing of colorchips completly changed for hi-res, it now uses a patch
  V_DrawNamePatch(cpx,cpy,"M_PALSEL",CR_DEFAULT,VPT_STRETCH); // PROFF_GL_FIX
}

// The drawing part of the Automap Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawAutoMap(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat); // Draw background

  // CPhipps - patch drawing updated
  M_DrawTitle(2, "Automap", cr_title); // M_AUTO
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);

  // If a color is being selected, need to show color paint chips

  if (colorbox_active)
    M_DrawColPal();
}

/////////////////////////////
//
// The General table.
// killough 10/10/98

static const char *gen_pages[] =
{
  "Video",
  "Audio",
  "Devices",
  "Gamesim",
  "Misc",
  "Nyan",
  NULL
};

setup_menu_t gen_video_settings[], gen_audio_settings[], gen_device_settings[];
setup_menu_t gen_gamesim_settings[], gen_misc_settings[], gen_nyan_settings[];

setup_menu_t* gen_settings[] =
{
  gen_video_settings,
  gen_audio_settings,
  gen_device_settings,
  gen_gamesim_settings,
  gen_misc_settings,
  gen_nyan_settings,
  NULL
};

#define G_X 210
#define G1_X 160
#define G2_X 220
#define G3_X 200
#define GP_X 180

static const char *videomodes[] = {
  "Software",
  "OpenGL",
  NULL};

static const char *gen_skillstrings[] = {
  // Dummy first option because defaultskill is 1-based
  "", "ITYTD", "HNTR", "HMP", "UV", "NM", NULL
};

static const char *gen_compstrings[] =
{
  "Default",
  "Doom v1.2",
  "Doom v1.666",
  "Doom/2 v1.9",
  "Ultimate Doom",
  "Final Doom",
  "DosDoom",
  "TASDoom",
  "Boom's vanilla",
  "Boom v2.01",
  "Boom",
  "LxDoom",
  "MBF",
  "PrBoom 2.03b",
  "PrBoom 2.1.x",
  "PrBoom 2.2.x",
  "PrBoom 2.3.x",
  "PrBoom 2.4.0",
  "Latest PrBoom+",
  "~",
  "~",
  "~",
  "MBF21",
  NULL
};

static const char *death_use_strings[] = { "Default", "Nothing", "Reload", NULL };

static const char *render_aspects_list[] = { "Auto", "16:9", "16:10", "4:3", "5:4", NULL };

// static const char* render_stretch_list[] = { "Not Adjusted", "Doom Format", "Fit to Width", NULL };

setup_menu_t gen_video_settings[] = {
  { "Video mode", S_CHOICE | S_STR, m_conf, g_all, G1_X, dsda_config_videomode, 0, videomodes },
  { "Screen Resolution", S_CHOICE | S_STR | S_THERMO | S_THERMO_MED, m_conf, g_all, G1_X, dsda_config_screen_resolution, 0, screen_resolutions_list },
  { "Aspect Ratio", S_CHOICE, m_conf, g_all, G1_X, dsda_config_render_aspect, 0, render_aspects_list },
  { "Fullscreen Video mode", S_YESNO, m_conf, g_all, G1_X, dsda_config_use_fullscreen },
  { "Exclusive Fullscreen", S_YESNO, m_conf, g_all, G1_X, dsda_config_exclusive_fullscreen },
  //{ "Field of View", S_THERMO | S_NYAN, m_conf, g_all, G1_X, dsda_config_render_fov },
  { "Zoom FOV", S_THERMO | S_NYAN, m_conf, g_all, G1_X, dsda_config_zoom_fov },
  EMPTY_LINE,
  TITLE("FPS", G1_X),
  { "Vertical Sync", S_YESNO, m_conf, g_all, G1_X, dsda_config_render_vsync },
  { "Uncapped FPS", S_YESNO, m_conf, g_all, G1_X, dsda_config_uncapped_framerate },
  { "FPS Limit", S_NUM, m_conf, g_all, G1_X, dsda_config_fps_limit },
  { "Background FPS Limit", S_NUM, m_conf, g_all, G1_X, dsda_config_background_fps_limit },
  { "Show FPS", S_YESNO,  m_conf, g_all, G1_X, dsda_config_show_fps },
  EMPTY_LINE,
  { "Extra Lighting", S_THERMO | S_NYAN, m_conf, g_all, G1_X, dsda_config_extra_level_brightness },

  NEXT_PAGE(gen_audio_settings),
  FINAL_ENTRY
};

static const char *soundfont_list[] = { "Internal", NULL };

setup_menu_t gen_audio_settings[] = {
  { "SFX Volume", S_THERMO, m_conf, g_all, G3_X, dsda_config_sfx_volume },
  { "Music Volume", S_THERMO, m_conf, g_all, G3_X, dsda_config_music_volume },
  EMPTY_LINE,
  { "Mute When Out of Focus", S_YESNO, m_conf, g_all, G3_X, dsda_config_mute_unfocused_window },
  { "SFX For Movement Toggles", S_YESNO, m_conf, g_all, G3_X, dsda_config_movement_toggle_sfx },
  { "Play SFX For Quicksave", S_YESNO | S_NYAN, m_conf, g_all, G3_X, dsda_config_quicksave_sfx },
  EMPTY_LINE,
  { "Preferred MIDI player", S_CHOICE | S_STR, m_conf, g_all, G3_X, dsda_config_snd_midiplayer, 0, midiplayers },
  { "Soundfont", S_CHOICE | S_STR | S_TWO_LINE | S_NYAN, m_conf, g_all, G3_X, dsda_config_snd_soundfont, 0, soundfont_list, DEPEND(dsda_config_snd_midiplayer, MIDI_FLUIDSYNTH) },
  EMPTY_LINE,
  FUNC("Advanced Sound", 0, G3_X, M_Sub_AdvAudio),

  PREV_PAGE(gen_video_settings),
  NEXT_PAGE(gen_device_settings),
  FINAL_ENTRY
};

DEPEND_LIST(freelook_list,
  DEP(dsda_config_freelook, true)
);

setup_menu_t gen_device_settings[] = {
  { "Enable Mouse", S_YESNO, m_conf, g_all, G2_X, dsda_config_use_mouse },
  { "Vertical Mouse Movement", S_YESNO, m_conf, g_all, G2_X, dsda_config_vertmouse, 0, empty_list, DEPEND(dsda_config_use_mouse, true) },
  { "Invert Look", S_YESNO, m_conf, g_all, G2_X, dsda_config_movement_mouseinvert, 0, empty_list, DEPEND(dsda_config_use_mouse, true) },
  FUNC_DEPEND("Mouse Options", 0, g_all, G2_X, M_Sub_Mouse, dsda_config_use_mouse, true),
  EMPTY_LINE,
  { "Enable Gamepad", S_YESNO, m_conf, g_all, G2_X, dsda_config_use_game_controller },
  { "Swap Analogs", S_YESNO, m_conf, g_all, G2_X, dsda_config_swap_analogs, 0, empty_list, DEPEND(dsda_config_use_game_controller, true) },
  { "Invert Look", S_YESNO, m_conf, g_all, G2_X, dsda_config_invert_analog_look, 0, empty_list, DEPEND(dsda_config_use_game_controller, true) },
  FUNC_DEPEND("Gamepad Options", 0, g_all, G2_X, M_Sub_Gamepad, dsda_config_use_game_controller, true),
  EMPTY_LINE,
  { "Enable Freelook", S_YESNO, m_conf, g_all, G2_X, dsda_config_freelook },
  { "Freelook AutoAim", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_freelook_autoaim, 0, empty_list, DEPEND_MULTI(freelook_list) },

  PREV_PAGE(gen_audio_settings),
  NEXT_PAGE(gen_gamesim_settings),
  FINAL_ENTRY
};

static const char* artifact_desc_list[] = { "Off", "Full", "Names", "Descriptions", NULL };

setup_menu_t gen_gamesim_settings[] = {
  { "Death Use Action", S_CHOICE, m_conf, g_all, G2_X, dsda_config_death_use_action, 0, death_use_strings },
  { "Disable Saving After Death", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_disable_saving_after_death },
  { "Rare Player Gib Death", S_YESNO | S_NYAN, m_conf, g_doom, G2_X, nyan_config_skullpop_easter_egg },
  { "Randomly Mirrored Corpses", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_flip_corpses },
  { "Classic Flight", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_classic_flight },
  { "Weapon Carousel", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_weapon_carousel },
  { "Artifact Descriptions", S_CHOICE | S_NYAN, m_conf, g_raven, G2_X, dsda_config_artifact_descriptions, 0, artifact_desc_list },
  { "Quick Artifact Use", S_YESNO | S_NYAN, m_conf, g_raven, G2_X, dsda_config_quick_artifact_use },
  { "Skip Ethereal Travel", S_YESNO | S_NYAN, m_conf, g_hexen, G2_X, dsda_config_hexen_skip_ethereal_travel },
  { "Simpler Puzzle Piece Use", S_YESNO | S_NYAN, m_conf, g_hexen, G2_X, dsda_config_hexen_simpler_puzzle_use },
  EMPTY_LINE,
  TITLE("Rewind", G2_X),
  { "Enable Rewind", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_auto_key_frame_active },
  { "Rewind Interval (s)", S_NUM, m_conf, g_all, G2_X, dsda_config_auto_key_frame_interval, 0, empty_list, DEPEND(dsda_config_auto_key_frame_active, true) },
  { "Rewind Depth", S_NUM, m_conf, g_all, G2_X, dsda_config_auto_key_frame_depth, 0, empty_list, DEPEND(dsda_config_auto_key_frame_active, true) },
  { "Rewind Timeout (ms)", S_NUM, m_conf, g_all, G2_X, dsda_config_auto_key_frame_timeout, 0, empty_list, DEPEND(dsda_config_auto_key_frame_active, true) },
  { "Block Rewind After Timeout", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_auto_key_frame_timeout_block, 0, empty_list, DEPEND(dsda_config_auto_key_frame_active, true) },

  PREV_PAGE(gen_device_settings),
  NEXT_PAGE(gen_misc_settings),
  FINAL_ENTRY
};

static const char* loading_disk_list[] = { "Off", "Disk", "CD-Rom", NULL };
static const char* endoom_list[] = { "Off", "On", "Smart", NULL };

setup_menu_t gen_misc_settings[] = {
  { "Enable Cheat Code Entry", S_YESNO, m_conf, g_all, G2_X, dsda_config_cheat_codes },
  { "Use Dehacked Cheats", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_deh_change_cheats },
  EMPTY_LINE,
  { "Autosave On Level Start", S_YESNO, m_conf, g_all, G2_X, dsda_config_auto_save },
  { "Organize My Save Files", S_YESNO, m_conf, g_all, G2_X, dsda_config_organized_saves },
  EMPTY_LINE,
#ifdef HAVE_DISCORD_RPC
  { "Discord Rich Presence", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_discord_presence },
#endif
  { "Data Access Icon", S_CHOICE | S_NYAN, m_conf, g_doom, G2_X, nyan_config_loading_disk, 0, loading_disk_list },
  { "Show Startup", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_show_startup },
  { "Show Endoom", S_CHOICE | S_NYAN, m_conf, g_all, G2_X, nyan_config_show_endoom, 0, endoom_list },
  EMPTY_LINE,
  { "Skip Quit Prompt", S_YESNO, m_conf, g_all, G2_X, dsda_config_skip_quit_prompt },
  { "Play Quit Sound", S_YESNO | S_NYAN, m_conf, g_doom, G2_X, dsda_config_quit_sounds },

  PREV_PAGE(gen_gamesim_settings),
  NEXT_PAGE(gen_nyan_settings),
  FINAL_ENTRY
};

setup_menu_t gen_nyan_settings[] = {
  { "Play Demos While In Menus", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_menu_play_demo },
  { "Overlay for All Menus", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_full_menu_fade },
  { "Overlay Gradual Fade", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_gradual_menu_fade },
  { "Extra Menu Highlights", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_extra_menu_highlights },
  EMPTY_LINE,
  { "Skip IWAD Story For PWADs", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_skip_default_text },
  { "Skip IWAD Map Names For PWADs", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_ignore_default_map_names },
  { "Randomize Music", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_play_random_music },
  EMPTY_LINE,
  { "Animate Lumps", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_enable_animate_lumps },
  { "Widescreen Lumps", S_YESNO | S_NYAN, m_conf, g_all, G2_X, nyan_config_enable_widescreen_lumps },
  EMPTY_LINE,
  { "Show All Game Specific Options", S_YESNO | S_NYAN, m_conf, g_all, G2_X, dsda_config_show_all_game_specific_options },
  { "Highlight Nyan Features", S_YESNO | S_NYAN_HILITE, m_conf, g_all, G2_X, nyan_config_highlight_nyan_features },

  PREV_PAGE(gen_misc_settings),
  FINAL_ENTRY
};

/////////////////////////////
//
// Sub Menu - Advanced Audio

static const char *audio_pages[] =
{
  "Advanced Sound",
  NULL
};

setup_menu_t audio_adv_settings[];

setup_menu_t* audio_settings[] =
{
  audio_adv_settings,
  NULL
};

setup_menu_t audio_adv_settings[] = {
  { "Music Auto Gain", S_YESNO, m_conf, g_all, G_X, dsda_config_music_auto_gain },
  EMPTY_LINE,
  { "Number of Sound Channels", S_THERMO, m_conf, g_all, G_X, dsda_config_snd_channels },
  EMPTY_LINE,
  { "Pitch-Shifting", S_YESNO, m_conf, g_all, G_X, dsda_config_pitched_sounds },
  { "Disable Sound Cutoffs", S_YESNO, m_conf, g_all, G_X, dsda_config_full_sounds },
  EMPTY_LINE_ADV(g_doom),
  { "Sound Limiter", S_YESNO, m_conf, g_doom, G_X, dsda_config_snd_limiter },
  { "Channels per sfx", S_NUM, m_conf, g_doom, G_X, dsda_config_snd_channels_per_sfx, 0, empty_list, DEPEND(dsda_config_snd_limiter, true) },
  { "Volume per sfx", S_NUM, m_conf, g_doom, G_X, dsda_config_snd_volume_per_sfx, 0, empty_list, DEPEND(dsda_config_snd_limiter, true) },
  EMPTY_LINE,
  { "Limit Overlapping for Same-Sound", S_YESNO, m_conf, g_all, G_X, dsda_config_parallel_sfx_active },
  { "Number of Overlapping Sounds", S_NUM, m_conf, g_all, G_X, dsda_config_parallel_sfx_limit, 0, empty_list, DEPEND(dsda_config_parallel_sfx_active, true) },
  { "Sound Replay Window (tics)", S_NUM, m_conf, g_all, G_X, dsda_config_parallel_sfx_window, 0, empty_list, DEPEND(dsda_config_parallel_sfx_active, true) },
  EMPTY_LINE,
  { "Audio Output Device", S_CHOICE | S_STR | S_TWO_LINE, m_conf, g_all, G_X, dsda_config_snd_device, 0, audio_devices_list },

  FINAL_ENTRY
};

static void M_Sub_AdvAudio(void)
{
  M_EnterSubSetup(&SubAdvAudioDef, &sub_advanced_audio_active, audio_settings, audio_pages);
}

static void M_Sub_DrawAdvAudio(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "General", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Mouse Options

static const char *mouse_pages[] =
{
  "Mouse Options",
  NULL
};

setup_menu_t mouse_adv_settings[];

setup_menu_t* mouse_settings[] =
{
  mouse_adv_settings,
  NULL
};

setup_menu_t mouse_adv_settings[] = {
  { "Horizontal Sensitivity", S_THERMO | S_UNBOUND, m_conf, g_all, G3_X, dsda_config_mouse_sensitivity_horiz },
  { "Vertical Sensitivity", S_THERMO | S_UNBOUND, m_conf, g_all, G3_X, dsda_config_mouse_sensitivity_vert },
  { "Free Look Sensitivity", S_THERMO | S_UNBOUND, m_conf, g_all, G3_X, dsda_config_mouse_sensitivity_mlook },
  { "Automap Pan Sensitivity", S_THERMO | S_UNBOUND | S_NYAN, m_conf, g_all, G3_X, dsda_config_mouse_sensitivity_automap },
  { "Acceleration", S_THERMO, m_conf, g_all, G3_X, dsda_config_mouse_acceleration },
  EMPTY_LINE,
  { "Invert Look", S_YESNO, m_conf, g_all, G3_X, dsda_config_movement_mouseinvert },
  { "Mouse Strafe Divisor", S_NUM, m_conf, g_all, G3_X, dsda_config_movement_mousestrafedivisor },
  { "Dbl-Click As Use", S_YESNO, m_conf, g_all, G3_X, dsda_config_mouse_doubleclick_as_use },
  { "Vertical Mouse Movement", S_YESNO, m_conf, g_all, G3_X, dsda_config_vertmouse },
  { "Carry Fractional Tics", S_YESNO, m_conf, g_all, G3_X, dsda_config_mouse_carrytics },
  { "Raw Mouse Input", S_YESNO, m_conf, g_all, G3_X, dsda_config_mouse_raw_input },

  FINAL_ENTRY
};

static void M_Sub_Mouse(void)
{
  M_EnterSubSetup(&SubMouseDef, &sub_mouse_active, mouse_settings, mouse_pages);
}

static void M_Sub_DrawMouse(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "General", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Gamepad Options

static const char *gamepad_pages[] =
{
  "Gamepad Options",
  "Deadzones",
  NULL
};

setup_menu_t gamepad_adv_settings[], gamepad_adv_deadzones[];

setup_menu_t* gamepad_settings[] =
{
  gamepad_adv_settings,
  gamepad_adv_deadzones,
  NULL
};

setup_menu_t gamepad_adv_settings[] = {
  { "Forward Sensitivity", S_THERMO | S_MULTIPLIER, m_conf, g_all, GP_X, dsda_config_analog_forward_sensitivity_y },
  { "Strafe Sensitivity", S_THERMO | S_MULTIPLIER, m_conf, g_all, GP_X, dsda_config_analog_strafe_sensitivity_x },
  { "Turn Speed", S_THERMO, m_conf, g_all, GP_X, dsda_config_analog_turn_sensitivity_x },
  { "Look Speed", S_THERMO, m_conf, g_all, GP_X, dsda_config_analog_look_sensitivity_y },
  { "Acceleration", S_THERMO, m_conf, g_all, GP_X, dsda_config_analog_look_acceleration },
  EMPTY_LINE,
  { "Invert Look", S_YESNO, m_conf, g_all, GP_X, dsda_config_invert_analog_look },
  { "Swap Analogs", S_YESNO, m_conf, g_all, GP_X, dsda_config_swap_analogs },

  NEXT_PAGE(gamepad_adv_deadzones),
  FINAL_ENTRY
};

setup_menu_t gamepad_adv_deadzones[] = {
  { "Left Analog Deadzone", S_THERMO | S_PERC, m_conf, g_all, GP_X, dsda_config_left_analog_deadzone },
  { "Right Analog Deadzone", S_THERMO | S_PERC, m_conf, g_all, GP_X, dsda_config_right_analog_deadzone },
  { "Left Trigger Deadzone", S_THERMO | S_PERC, m_conf, g_all, GP_X, dsda_config_left_trigger_deadzone },
  { "Right Trigger Deadzone", S_THERMO | S_PERC, m_conf, g_all, GP_X, dsda_config_right_trigger_deadzone },

  PREV_PAGE(gamepad_adv_settings),
  FINAL_ENTRY
};


static void M_Sub_Gamepad(void)
{
  M_EnterSubSetup(&SubGamepadDef, &sub_gamepad_active, gamepad_settings, gamepad_pages);
}

static void M_Sub_DrawGamepad(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "General", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

// To (un)set fullscreen video after menu changes
enum video_mode_change_e
{
  VIDEO_MODE_CHANGE_NONE,
  VIDEO_MODE_CHANGE_FULLSCREEN,
  VIDEO_MODE_CHANGE_RESOLUTION,
} video_mode_change_t;

static int pending_video_mode_change;

void M_ChangeFullScreen(void)
{
  if (D_WipeActive())
  {
    if (pending_video_mode_change != VIDEO_MODE_CHANGE_RESOLUTION)
      pending_video_mode_change = VIDEO_MODE_CHANGE_FULLSCREEN;
    return;
  }

  I_UpdateVideoMode();

  if (V_IsOpenGLMode())
  {
    gld_PreprocessLevel();
  }
}

void M_ChangeVideoMode(void)
{
  if (D_WipeActive())
  {
    pending_video_mode_change = VIDEO_MODE_CHANGE_RESOLUTION;
    return;
  }

  V_ChangeScreenResolution();
}

void M_ChangeUseGLSurface(void)
{
  M_ChangeVideoMode();
}

// [AR] Wait to change resolution once wipe has finished
void M_ApplyPendingVideoMode(void)
{
  int change = pending_video_mode_change;

  pending_video_mode_change = VIDEO_MODE_CHANGE_NONE;

  if (change == VIDEO_MODE_CHANGE_RESOLUTION)
    V_ChangeScreenResolution();
  else if (change == VIDEO_MODE_CHANGE_FULLSCREEN)
    M_ChangeFullScreen();
}

void M_ChangeDemoSmoothTurns(void)
{
  R_SmoothPlaying_Reset(NULL);
}

// Setting up for the General screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_General(int choice)
{
  M_EnterSetup(&GeneralDef, &set_general_active, gen_settings, gen_pages);
}

// The drawing part of the General Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawGeneral(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat); // Draw background

  // proff/nicolas 09/20/98 -- changed for hi-res
  M_DrawTitle(2, "General", cr_title); // M_GENERL
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

static const char *display_pages[] =
{
  "Options",
  "Nyan",
  "Status Bar",
  "HUD",
  "Colors",
  NULL
};

setup_menu_t display_options_settings[], display_nyan_settings[], display_statbar_settings[];
setup_menu_t display_hud_settings[], display_color_settings[];

setup_menu_t* display_settings[] =
{
  display_options_settings,
  display_nyan_settings,
  display_statbar_settings,
  display_hud_settings,
  display_color_settings,
  NULL
};

#define D_X 226

static const char* fake_contrast_list[] =
{
  [FAKE_CONTRAST_MODE_OFF] = "Off",
  [FAKE_CONTRAST_MODE_ON] = "Normal",
  [FAKE_CONTRAST_MODE_SMOOTH] = "Smooth",
  NULL
};

static const char* menu_background_list[] =
{
  [MENU_BACKGROUND_OFF] = "Off",
  [MENU_BACKGROUND_DARK] = "Dark",
  [MENU_BACKGROUND_DITHER] = "Dithered",
  [MENU_BACKGROUND_TEXTURE] = "Texture",
  NULL
};

static const char *gl_fade_mode_list[] = { "Normal", "Smooth", "TrueColor", NULL };
static const char* wipe_screen_list[] = { "Off", "On", "Fast", NULL };
static const char* swirling_flat_list[] = { "Off", "Smart", "All", NULL };
static const char* sky_projection_list[] = { "Vanilla", "Linear", "Cylindrical", NULL };

setup_menu_t display_options_settings[] = {
  { "Screen Wipe Effect", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, dsda_config_render_wipescreen, 0, wipe_screen_list },
  { "Stretch Short Skies", S_YESNO, m_conf, g_doom, G_X, dsda_config_render_stretchsky, DEPEND_SW },
  { "Sky Projection", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_render_sky_projection, 0, sky_projection_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE) },
  { "Height Change View Fix", S_YESNO, m_conf, g_doom, G_X, dsda_config_fix_viewbob_floor_jolt },
  { "Quake Intensity", S_PERC, m_conf, g_all, G_X, dsda_config_quake_intensity },
  { "Fake Contrast", S_CHOICE, m_conf, g_all, G_X, dsda_config_fake_contrast_mode, 0, fake_contrast_list },
  { "Swirling Flats", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_swirling_flats, 0, swirling_flat_list },
  EMPTY_LINE,
  { "GL Light Fade", S_CHOICE, m_conf, g_all, G_X, dsda_config_gl_fade_mode, 0, gl_fade_mode_list, DEPEND(dsda_config_videomode, OPENGL_MODE) },
  { "GL Health Bars", S_YESNO, m_conf, g_all, G_X, dsda_config_gl_health_bar, DEPEND_GL },
  { "GL Simple Shadows", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_gl_shadows, DEPEND_GL },
  EMPTY_LINE,
  FUNC("Chasecam Options", S_NYAN, G_X, M_Sub_Chasecam),
  FUNC("Palette Options", S_NYAN, G_X, M_Sub_Palette),
  EMPTY_LINE,
  { "Menu Background", S_CHOICE, m_conf, g_all, G_X, dsda_config_menu_background, 0, menu_background_list },

  NEXT_PAGE(display_nyan_settings),
  FINAL_ENTRY
};

static const char* fuzz_mode_list[] = { "Vanilla", "Refraction", "Shadow", NULL };
static const char* fuzz_scale_list[] = { "Vanilla", "3/4", "1/2", NULL };
static const char* colored_blood_list[] = { "Off", "On", "Forced", NULL };
static const char* translucent_list[] = { "Off", "Default", "w/ Vanilla", NULL };

static const char *texture_emulation_list[] =
{
  [EMULATE_TEXTURE_OFF] = "Off",
  [EMULATE_TEXTURE_VANILLA] = "Vanilla",
  [EMULATE_TEXTURE_LIMIT] = "Limit-Removing",
  [EMULATE_TEXTURE_ALL] = "Forced",
  NULL
};

setup_menu_t display_nyan_settings[] = {
  { "UI Fade Effects", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ui_fade_effects },
  { "Colored Borderbox", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_colored_borderbox },
  { "Software Fuzz Mode", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, dsda_config_fuzzmode, 0, fuzz_mode_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE) },
  { "Fuzz Scale at Distance", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, dsda_config_fuzzscale, 0, fuzz_scale_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE) },
  { "Enhanced Lite Amp Effect", S_YESNO | S_NYAN, m_conf, g_doom, G_X, dsda_config_enhanced_liteamp },
  { "Flashing Item Bonuses", S_YESNO | S_NYAN, m_conf, g_doom, G_X, nyan_config_item_bonus_flash },
  { "Flip Levels", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_flip_levels },
  EMPTY_LINE_ADV(g_doom),
  { "Colored Blood", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, nyan_config_colored_blood, 0, colored_blood_list },
  FUNC_EXCLUDE("Customize", S_NYAN, g_doom, G_X, M_Sub_ColoredBlood, nyan_config_colored_blood, false),
  EMPTY_LINE,
  TITLE_DEPEND("Vanilla Emulation", G_X, dsda_config_videomode, SOFTWARE_MODE),
  { "Vanilla Texture Emulation", S_CHOICE | S_NYAN, m_conf, g_all, G_X, nyan_config_vanilla_texture_emulation, 0, texture_emulation_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE) },
  { "Sprite Limit Emulation", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_vanilla_sprite_emulation, 0, empty_list, DEPEND(dsda_config_videomode, SOFTWARE_MODE) },
  EMPTY_LINE,
  TITLE("Translucency", G_X),
  { "Translucent Sprites", S_CHOICE, m_conf, g_doom, G_X, dsda_config_translucent_sprites, 0, translucent_list },
  { "Translucent Ghosts", S_YESNO, m_conf, g_doom, G_X, dsda_config_translucent_ghosts },
  FUNC("Advanced", S_NYAN, G_X, M_Sub_Trans),

  PREV_PAGE(display_options_settings),
  NEXT_PAGE(display_statbar_settings),
  FINAL_ENTRY
};

static const char* berserk_icon_list[] =
{
  [BERSERK_ICON_OFF] = "Off",
  [BERSERK_ICON_ON] = "Cross",
  NULL
};

static const char* armor_icon_list[] = 
{
  [ARMOR_ICON_OFF] = "Off",
  [ARMOR_ICON_1] = "Corner",
  [ARMOR_ICON_2] = "Icon",
  NULL
};

// Gonna keep this here for dev purposes
//
//static const char* render_stretch_list[] = {
//  "Not Adjusted", "Doom Format", "Fit to Width", NULL
//};

setup_menu_t display_statbar_settings[] =  // Demos Settings screen
{
  { "Solid Color Background", S_YESNO, m_conf, g_all, G_X, dsda_config_sts_solid_bg_color },
  { "Hide Status Bar Horns", S_YESNO, m_conf, g_raven, G_X, dsda_config_hide_horns },
  { "Smooth Health/Armor %", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_hud_animated_count },
  { "Single Key Display", S_YESNO, m_conf, g_doom, G_X, dsda_config_sts_traditional_keys },
  { "Blink Missing Keys", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, dsda_config_sts_blink_keys },
  FUNC("Coloring", 0, G_X, M_Sub_StatbarColor),
  EMPTY_LINE,
  { "Berserk Indicator", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, nyan_config_hud_berserk, 0, berserk_icon_list },
  { "Armor Indicator", S_CHOICE | S_NYAN, m_conf, g_doom, G_X, nyan_config_hud_armoricon, 0, armor_icon_list },
  //EMPTY_LINE,
  //{ "Appearance", S_CHOICE, m_conf, G_X, dsda_config_render_stretch_hud, 0, render_stretch_list },

  PREV_PAGE(display_nyan_settings),
  NEXT_PAGE(display_hud_settings),
  FINAL_ENTRY
};

DEPEND_LIST(fade_messages_list,
  DEP(nyan_config_ui_fade_effects, true),
  DEP(dsda_config_show_messages, true)
);

static const char* animated_icon_list[] = { "Off", "Vanilla", "Widescreen", NULL };

setup_menu_t display_hud_settings[] =  // Demos Settings screen
{
  TITLE("Messages", G_X),
  { "Show Messages", S_YESNO, m_conf, g_all, G_X, dsda_config_show_messages },
  { "Colorize Messages", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_colorize_messages, 0, empty_list, DEPEND(dsda_config_show_messages, true) },
  { "Fade Messages", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_fade_messages, 0, empty_list, DEPEND_MULTI(fade_messages_list) },
  FUNC("Announcements", S_NYAN, G_X, M_Sub_Announce),
  FUNC("Obituaries", S_NYAN, G_X, M_Sub_Obituary),
  EMPTY_LINE_ADV(g_raven),
  { "Show Animated Power Icons", S_CHOICE | S_NYAN, m_conf, g_raven, G2_X, dsda_config_raven_animated_icons, 0, animated_icon_list },
  EMPTY_LINE,
  FUNC("Ex-Hud", S_NYAN, G_X, M_Sub_ExHud),
  FUNC("Status Widgets", S_NYAN, G_X, M_Sub_StatusWidgets),
  FUNC("Crosshair", 0, G_X, M_Sub_Crosshair),

  PREV_PAGE(display_statbar_settings),
  NEXT_PAGE(display_color_settings),
  FINAL_ENTRY
};

setup_menu_t display_color_settings[] = {
  FUNC("Menu", 0, G_X, M_Sub_ColorMenu),
  FUNC("Automap", 0, G_X, M_Sub_ColorAutomap),
  FUNC("Messages", 0, G_X, M_Sub_ColorMessages),
  FUNC("Status Bar", 0, G_X, M_Sub_ColorStatusBar),
  FUNC("Intermission", 0, G_X, M_Sub_ColorIntermission),
  EMPTY_LINE,
  TITLE("ExHUD Components", G_X),
  FUNC("ExHUD", 0, G_X, M_Sub_ColorExHud),
  FUNC("Powerups", 0, G_X, M_Sub_ColorPowerups),
  FUNC("Small Armor", 0, G_X, M_Sub_ColorSmallArmor),
  FUNC("Small Health", 0, G_X, M_Sub_ColorSmallHealth),
  FUNC("Small Ammo", 0, G_X, M_Sub_ColorSmallAmmo),
  FUNC("Small Weapon", 0, G_X, M_Sub_ColorSmallWeapon),
  FUNC("Speed", 0, G_X, M_Sub_ColorSpeed),
  FUNC("Command Display", 0, G_X, M_Sub_ColorCommand),
  FUNC("Coordinate Display", 0, G_X, M_Sub_ColorCoordinates),
  FUNC("Render Stats", 0, G_X, M_Sub_ColorRenderStats),
  FUNC("Tracker", 0, G_X, M_Sub_ColorTracker),

  PREV_PAGE(display_hud_settings),
  FINAL_ENTRY
};

static void M_Display(int choice)
{
  M_EnterSetup(&DisplayDef, &set_display_active, display_settings, display_pages);
}

static void M_DrawDisplay(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title); // M_DSPLAY
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Chasecam Options


static const char *chasecam_pages[] =
{
  "Chasecam Options",
  NULL
};

setup_menu_t chasecam_options_settings[];

setup_menu_t* chasecam_settings[] =
{
  chasecam_options_settings,
  NULL
};

static const char *chasecam_mode_list[] = { "Off", "Back", "Front", NULL };

setup_menu_t chasecam_options_settings[] =
{
  { "Chasecam", S_CHOICE | S_NYAN, m_conf, g_all, G_X, nyan_config_chasecam, 0, chasecam_mode_list },
  { "Death Camera", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_death_camera },
  { "Chasecam Distance", S_THERMO | S_NYAN, m_conf, g_all, G_X, nyan_config_chasecam_distance },
  { "Chasecam Height", S_THERMO | S_NYAN, m_conf, g_all, G_X, nyan_config_chasecam_height },

  FINAL_ENTRY
};

static void M_Sub_Chasecam(void)
{
  M_EnterSubSetup(&SubChasecamDef, &sub_chasecam_active, chasecam_settings, chasecam_pages);
}

static void M_Sub_DrawChasecam(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Palette Options


static const char *palette_pages[] =
{
  "Palette Options",
  NULL
};

setup_menu_t palette_options_settings[];

setup_menu_t* palette_settings[] =
{
  palette_options_settings,
  NULL
};

static const char* palette_list[] = { "Off", "Default", NULL };
static const char* palette_reduced_list[] = { "Off", "Default", "Reduced", NULL };
static const char* invuln_sky_list[] = { "Default", "MBF", "Vanilla", NULL };

setup_menu_t palette_options_settings[] =
{
  { "Palette On Pain", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_palette_ondamage, 0, palette_reduced_list },
  { "Palette On Pickup", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_palette_onbonus, 0, palette_reduced_list },
  { "Palette On Powers", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_palette_onpowers, 0, palette_list },
  { "Palette On Effects", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_palette_oneffects, 0, palette_reduced_list },
  EMPTY_LINE,
  { "Invuln Sky Behavior", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_invulnerability_sky, 0, invuln_sky_list },
  { "Gray Invulnerability", S_YESNO | S_NYAN, m_conf, g_doom, G_X, dsda_config_gray_invulnerability },

  FINAL_ENTRY
};

static void M_Sub_Palette(void)
{
  M_EnterSubSetup(&SubPaletteDef, &sub_palette_active, palette_settings, palette_pages);
}

static void M_Sub_DrawPalette(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Statusbar Coloring

static const char *statbar_color_pages[] =
{
  "Coloring",
  NULL
};

setup_menu_t statbar_color_gen_settings[];

setup_menu_t* statbar_color_settings[] =
{
  statbar_color_gen_settings,
  NULL
};

setup_menu_t statbar_color_gen_settings[] =  // Demos Settings screen
{
  { "Gray %",S_YESNO, m_conf, g_all, G_X, dsda_config_sts_pct_always_gray },
  { "Colored Numbers", S_YESNO, m_conf, g_all, G_X, dsda_config_sts_colored_numbers },
  { "Health Low/Ok", S_PERC, m_conf, g_all, G_X, dsda_config_hud_health_red },
  { "Health Ok/Good", S_PERC, m_conf, g_all, G_X, dsda_config_hud_health_yellow },
  { "Health Good/Extra", S_PERC, m_conf, g_all, G_X, dsda_config_hud_health_green },
  { "Ammo Low/Ok", S_PERC, m_conf, g_all, G_X, dsda_config_hud_ammo_red },
  { "Ammo Ok/Good", S_PERC, m_conf, g_all, G_X, dsda_config_hud_ammo_yellow },
  FINAL_ENTRY
};

static void M_Sub_StatbarColor(void)
{
  M_EnterSubSetup(&SubStatbarColorDef, &sub_statbar_color_active, statbar_color_settings, statbar_color_pages);
}

static void M_Sub_DrawStatbarColor(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Colored Blood

static const char *colored_blood_pages[] =
{
  "Colored Blood",
  NULL
};

setup_menu_t colored_blood_gen_settings[];

setup_menu_t* colored_blood_settings[] =
{
  colored_blood_gen_settings,
  NULL
};

setup_menu_t colored_blood_gen_settings[] = {
  { "Baron of Hell", S_CHOICE | S_CRBLOOD | S_NYAN, m_conf, g_doom, G_X, nyan_config_colored_blood_baron, 0, bloodcolor_list },
  { "Hell Knight", S_CHOICE | S_CRBLOOD | S_NYAN, m_conf, g_doom, G_X, nyan_config_colored_blood_knight, 0, bloodcolor_list },
  { "Cacodemon", S_CHOICE | S_CRBLOOD | S_NYAN, m_conf, g_doom, G_X, nyan_config_colored_blood_caco, 0, bloodcolor_list },
  { "Spectre", S_CHOICE | S_CRBLOOD | S_NYAN, m_conf, g_doom, G_X, nyan_config_colored_blood_spectre, 0, bloodcolor_list },
  FINAL_ENTRY
};

static void M_Sub_ColoredBlood(void)
{
  M_EnterSubSetup(&SubColoredBloodDef, &sub_colored_blood_active, colored_blood_settings, colored_blood_pages);
}

static void M_Sub_DrawColoredBlood(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Translucency

static const char *trans_pages[] =
{
  "Translucency Options",
  NULL
};

setup_menu_t trans_gen_settings[];

setup_menu_t* trans_settings[] =
{
  trans_gen_settings,
  NULL
};

DEPEND_LIST(exhud_percentage_list,
  DEP(dsda_config_exhud, true),
  DEP(dsda_config_ex_text_tran_filter, true)
);

setup_menu_t trans_gen_settings[] = {
  TITLE("UI and Menus", G_X),
  { "Enable Translucency", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_menu_tran_filter },
  { "Percentage", S_PERC | S_NYAN, m_conf, g_all, G_X, dsda_config_menu_tran_filter_pct, 0, empty_list, DEPEND(dsda_config_menu_tran_filter, true) },
  { "Enable Extra/Text Shadows", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_shadow_tran_filter },
  { "Percentage", S_PERC | S_NYAN, m_conf, g_all, G_X, dsda_config_shadow_tran_filter_pct, 0, empty_list, DEPEND(dsda_config_shadow_tran_filter, true) },
  { "Ex Hud Translucency", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_ex_text_tran_filter, 0, empty_list, DEPEND(dsda_config_exhud, true) },
  { "Percentage", S_PERC | S_NYAN, m_conf, g_all, G_X, dsda_config_ex_text_tran_filter_pct, 0, empty_list, DEPEND_MULTI(exhud_percentage_list) },
  EMPTY_LINE,
  TITLE_ADV("Boom Translucency", g_doom, G_X),
  { "Translucent Sprites", S_CHOICE, m_conf, g_doom, G_X, dsda_config_translucent_sprites, 0, translucent_list },
  { "Translucent Ghosts", S_YESNO, m_conf, g_doom, G_X, dsda_config_translucent_ghosts },
  { "Percentage", S_PERC | S_NYAN, m_conf, g_doom, G_X, dsda_config_tran_filter_pct },
  EMPTY_LINE,
  { "Projectiles", S_YESNO | S_NYAN, m_conf, g_doom, G_X, dsda_config_translucent_missiles, 0, empty_list, EXCLUDE(dsda_config_translucent_sprites, 0) },
  { "Powerups", S_YESNO | S_NYAN, m_conf, g_doom, G_X, dsda_config_translucent_powerups, 0, empty_list, EXCLUDE(dsda_config_translucent_sprites, 0) },
  { "Effects", S_YESNO | S_NYAN, m_conf, g_doom, G_X, dsda_config_translucent_effects, 0, empty_list, EXCLUDE(dsda_config_translucent_sprites, 0) },

  FINAL_ENTRY
};

static void M_Sub_Trans(void)
{
  M_EnterSubSetup(&SubTransDef, &sub_trans_active, trans_settings, trans_pages);
}

static void M_Sub_DrawTrans(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Obituaries

static const char *obituary_pages[] =
{
  "Obituaries",
  NULL
};

setup_menu_t obituary_gen_settings[];

setup_menu_t* obituary_settings[] =
{
  obituary_gen_settings,
  NULL
};

static const char* gender_list[] = { "Male", "Female", "Neutral", "Object", NULL };

setup_menu_t obituary_gen_settings[] = {
  { "Show Obituaries", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_obituaries },
  { "Player Name", S_NAME | S_NYAN, m_conf, g_all, G_X, dsda_config_player_name, 0, color_list, DEPEND(dsda_config_obituaries, true) },
  { "Player Gender", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_player_gender, 0, gender_list, DEPEND(dsda_config_obituaries, true) },
  FINAL_ENTRY
};

static void M_Sub_Obituary(void)
{
  M_EnterSubSetup(&SubObituaryDef, &sub_obituary_active, obituary_settings, obituary_pages);
}

static void M_Sub_DrawObituary(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Announcements

static const char *announce_pages[] =
{
  "Announcements",
  NULL
};

setup_menu_t announce_gen_settings[];

setup_menu_t* announce_settings[] =
{
  announce_gen_settings,
  NULL
};

static const char* announce_map_list[] = { "Off", "On", "Subtle", NULL };
static const char* secretarea_list[] = { "Off", "On", "Subtle", NULL };
static const char* secret_format_list[] = { "Default", "Ratio", "Percent", NULL };

static const char* secret_sound_list[] = { "None", "Default", "Subtle", NULL };
static const char* milestone_sound_list[] = { "None", "Secret", "Subtle", NULL };

setup_menu_t announce_gen_settings[] = {
  { "Announce Map On Entry", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_announce_map, 0, announce_map_list },
  EMPTY_LINE,
  TITLE("Secrets", G_X),
  { "Report Revealed Secrets", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_hudadd_secretarea, 0, secretarea_list },
  { "Secret Msg Format", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_secret_format, 0, secret_format_list, EXCLUDE(dsda_config_hudadd_secretarea, false) },
  { "Secret Sound", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_secret_sfx, 0, secret_sound_list, EXCLUDE(dsda_config_hudadd_secretarea, false)  },
  EMPTY_LINE,
  TITLE("Milestones", G_X),
  { "Report All Kills", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_kills_milestone },
  { "Sound", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_kills_milestone_sfx, 0, milestone_sound_list, DEPEND(dsda_config_kills_milestone, true) },
  { "Report All Items", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_items_milestone },
  { "Sound", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_items_milestone_sfx, 0, milestone_sound_list, DEPEND(dsda_config_items_milestone, true)  },
  { "Report All Secrets", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_secrets_milestone },
  { "Sound", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_secrets_milestone_sfx, 0, milestone_sound_list, DEPEND(dsda_config_secrets_milestone, true)  },
  FINAL_ENTRY
};

static void M_Sub_Announce(void)
{
  M_EnterSubSetup(&SubAnnounceDef, &sub_announce_active, announce_settings, announce_pages);
}

static void M_Sub_DrawAnnounce(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Ex-HUD

static const char *exhud_pages[] =
{
  "Ex-Hud",
  NULL
};

setup_menu_t exhud_gen_settings[];

setup_menu_t* exhud_settings[] =
{
  exhud_gen_settings,
  NULL
};

static const char* stat_format_list[] = { "ratio", "percent", "count", "remaining", "boolean", "dsda classic", NULL };
static const char* automap_stat_format_list[] = { "Match ExHud", "ratio", "percent", "count", "remaining", "boolean", "dsda classic", NULL };
static const char* composite_time_format_list[] = { "minutes", "hours & minutes", NULL };

setup_menu_t exhud_gen_settings[] = {
  { "Use Extended Hud", S_YESNO, m_conf, g_all, G_X, dsda_config_exhud },
  { "Ex Hud Scale", S_PERC, m_conf, g_all, G_X, dsda_config_ex_text_scale },
  { "Ex Hud Height Ratio", S_PERC, m_conf, g_all, G_X, dsda_config_ex_text_ratio_height },
  EMPTY_LINE,
  { "Ex Hud Free Text", S_NAME | S_NYAN, m_conf, g_all, G_X, dsda_config_free_text },
  { "Show Free Text", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_free_text_active },
  { "Show Target's Health", S_YESNO | S_NYAN, m_conf, g_all, G_X, dsda_config_target_health },
  EMPTY_LINE,
  { "Composite Time Format", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_composite_time_hours, 0, composite_time_format_list },
  { "Level Stat Format", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_exhud_stats_format, 0, stat_format_list },
  { "Automap Level Stat Format", S_CHOICE | S_NYAN, m_conf, g_all, G_X, dsda_config_automap_stats_format, 0, automap_stat_format_list },
  FINAL_ENTRY
};

static void M_Sub_ExHud(void)
{
  M_EnterSubSetup(&SubExHudDef, &sub_exhud_active, exhud_settings, exhud_pages);
}

static void M_Sub_DrawExHud(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Status Widgets

static const char *status_widgets_pages[] =
{
  "Icons",
  "Timers",
  NULL
};

setup_menu_t status_icons_gen_settings[], status_timers_gen_settings[];

setup_menu_t* status_widgets_settings[] =
{
  status_icons_gen_settings,
  status_timers_gen_settings,
  NULL
};

#define STATUS_WIDGET_ON   0, empty_list, DEPEND(nyan_config_ex_status_widget, true)

setup_menu_t status_icons_gen_settings[] = {
  { "Enable Status Widget", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_widget },
  { "Enable Blinking", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_blinking, STATUS_WIDGET_ON },
  EMPTY_LINE,
  { "All Kills", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_all_kills, STATUS_WIDGET_ON },
  { "All Items", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_all_items, STATUS_WIDGET_ON },
  { "All Secrets", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_all_secrets, STATUS_WIDGET_ON },
  EMPTY_LINE,
  { "Armor", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_status_armor, STATUS_WIDGET_ON },
  { "Berserk", S_YESNO | S_NYAN, m_conf, g_doom, G_X, nyan_config_ex_status_berserk, STATUS_WIDGET_ON },
  { "Area Map", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_status_areamap, STATUS_WIDGET_ON },
  { "Backpack", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_status_backpack, STATUS_WIDGET_ON },
  { "Radiation Suit", S_YESNO | S_NYAN, m_conf, g_doom, G_X, nyan_config_ex_status_radsuit, STATUS_WIDGET_ON },
  { "Invisibility", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_status_invis, STATUS_WIDGET_ON },
  { "Light Amp / Torch", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_liteamp, STATUS_WIDGET_ON },
  { "Invulnerability", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_invuln, STATUS_WIDGET_ON },
  { "Flight", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_status_flight, STATUS_WIDGET_ON },
  { "Tome of Power", S_YESNO | S_NYAN, m_conf, g_heretic, G_X, nyan_config_ex_status_tome, STATUS_WIDGET_ON },
  { "Morph", S_YESNO | S_NYAN, m_conf, g_raven, G_X, nyan_config_ex_status_morph, STATUS_WIDGET_ON },
  { "Boots of Speed", S_YESNO | S_NYAN, m_conf, g_hexen, G_X, nyan_config_ex_status_speed, STATUS_WIDGET_ON },
  { "Maulotaur", S_YESNO | S_NYAN, m_conf, g_hexen, G_X, nyan_config_ex_status_maulotaur, STATUS_WIDGET_ON },

  NEXT_PAGE(status_timers_gen_settings),
  FINAL_ENTRY
};

#undef STATUS_WIDGET_ON

#define POWERUPS_WIDGET_ON   0, empty_list, DEPEND(nyan_config_ex_timer_widget, true)

setup_menu_t status_timers_gen_settings[] = {
  { "Enable Status Timers", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_widget },
  { "Enable Blinking", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_blinking, POWERUPS_WIDGET_ON },
  { "Hide Duration", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_hide_duration, POWERUPS_WIDGET_ON },
  EMPTY_LINE,
  { "All Kills", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_all_kills, POWERUPS_WIDGET_ON },
  { "All Items", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_all_items, POWERUPS_WIDGET_ON },
  { "All Secrets", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_all_secrets, POWERUPS_WIDGET_ON },
  EMPTY_LINE,
  { "Armor", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_timer_armor, POWERUPS_WIDGET_ON },
  { "Berserk", S_YESNO | S_NYAN, m_conf, g_doom, G_X, nyan_config_ex_timer_berserk, POWERUPS_WIDGET_ON },
  { "Area Map", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_timer_areamap, POWERUPS_WIDGET_ON },
  { "Backpack", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_timer_backpack, POWERUPS_WIDGET_ON },
  { "Radiation Suit", S_YESNO | S_NYAN, m_conf, g_doom, G_X, nyan_config_ex_timer_radsuit, POWERUPS_WIDGET_ON },
  { "Invisibility", S_YESNO | S_NYAN, m_conf, g_not_hexen, G_X, nyan_config_ex_timer_invis, POWERUPS_WIDGET_ON },
  { "Light Amp / Torch", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_liteamp, POWERUPS_WIDGET_ON },
  { "Invulnerability", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_invuln, POWERUPS_WIDGET_ON },
  { "Flight", S_YESNO | S_NYAN, m_conf, g_all, G_X, nyan_config_ex_timer_flight, POWERUPS_WIDGET_ON },
  { "Tome of Power", S_YESNO | S_NYAN, m_conf, g_heretic, G_X, nyan_config_ex_timer_tome, POWERUPS_WIDGET_ON },
  { "Morph", S_YESNO | S_NYAN, m_conf, g_raven, G_X, nyan_config_ex_timer_morph, POWERUPS_WIDGET_ON },
  { "Boots of Speed", S_YESNO | S_NYAN, m_conf, g_hexen, G_X, nyan_config_ex_timer_speed, POWERUPS_WIDGET_ON },
  { "Maulator", S_YESNO | S_NYAN, m_conf, g_hexen, G_X, nyan_config_ex_timer_maulotaur, POWERUPS_WIDGET_ON },

  PREV_PAGE(status_icons_gen_settings),
  FINAL_ENTRY
};

#undef POWERUPS_WIDGET_ON

static void M_Sub_StatusWidgets(void)
{
  M_EnterSubSetup(&SubStatusWidgetsDef, &sub_status_widgets_active, status_widgets_settings, status_widgets_pages);
}

static void M_Sub_DrawStatusWidgets(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Crosshair

static const char *crosshair_pages[] =
{
  "Crosshair",
  NULL
};

setup_menu_t display_crosshair_settings[];

setup_menu_t* crosshair_settings[] =
{
  display_crosshair_settings,
  NULL
};

static const char *crosshair_str[] =
  { "none", "cross", "angle", "dot", "small", "slim", "tiny", "big", "fancy 1", "fancy 2", NULL };

#define HUD_X 215

#define CROSSHAIR_ON  0, empty_list, EXCLUDE(dsda_config_hudadd_crosshair, 0)

DEPEND_LIST(crosshair_size_list,
  EXC(dsda_config_hudadd_crosshair, 0),
  DEP(dsda_config_hudadd_crosshair_scale, true)
);

setup_menu_t display_crosshair_settings[] =
{
  { "Enable Crosshair", S_CHOICE, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair, 0, crosshair_str },
  { "Scale Crosshair", S_YESNO, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_scale, CROSSHAIR_ON },
  { "Crosshair Size", S_THERMO | S_THERMO_MED | S_PERC, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_size, 0, empty_list, DEPEND_MULTI(crosshair_size_list), .thermo_step = 10 },
  { "Change Color By Player HP", S_YESNO, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_health, CROSSHAIR_ON },
  { "Change Color On Target", S_YESNO, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_target, CROSSHAIR_ON },
  { "Lock Crosshair On Target", S_YESNO, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_lock_target, CROSSHAIR_ON },
  { "Default Color", S_CHOICE | S_CRITEM, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_color, 0, color_list, EXCLUDE(dsda_config_hudadd_crosshair, 0) },
  { "Target Color", S_CHOICE | S_CRITEM, m_conf, g_all, HUD_X, dsda_config_hudadd_crosshair_target_color, 0, color_list, EXCLUDE(dsda_config_hudadd_crosshair, 0) },
  FINAL_ENTRY
};

#undef CROSSHAIR_ON

static void M_Sub_Crosshair(void)
{
  M_EnterSubSetup(&SubCrosshairDef, &sub_crosshair_active, crosshair_settings, crosshair_pages);
}

static void M_Sub_DrawCrosshair(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "DISPLAY", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Display Colors

#define GC_X 180

setup_menu_t color_menu_settings[] = {
  //{"Logo", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_logo },
  {"Title", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_title },
  {"Tab", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_tab },
  {"Tab Highlight", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_tab_highlight },
  {"Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_label },
  {"Label Highlight", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_label_highlight },
  {"Label Edit", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_label_edit },
  {"Value", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_value },
  {"Value Highlight", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_value_highlight },
  {"Value Edit", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_value_edit },
  {"Info Highlight", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_info_highlight },
  {"Info Edit", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_info_edit },
  {"Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_warning },
  {"Scrollbar", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_scrollbar },
  //{"Nyan Feature", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_menu_nyan_feature },
  FINAL_ENTRY
};

setup_menu_t color_automap_settings[] = {
  {"Map Title", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_title },
  {"Map Author", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_author },
  {"Map Totals Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_totals_label },
  {"Map Totals Value", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_totals_value },
  {"Map Totals Max", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_totals_max },
  {"Map Time Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_time_label },
  {"Map Time Level", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_time_level },
  {"Map Time Total", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_time_total },
  {"Map Coords", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_map_coords },
  {"Kills Icon", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_map_icon_kills },
  {"Items Icon", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_map_icon_items },
  {"Secrets Icon", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_map_icon_secrets },
  {"Kills Icon", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_map_raven_icon_kills },
  {"Items Icon", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_map_raven_icon_items },
  {"Secrets Icon", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_map_raven_icon_secrets },
  FINAL_ENTRY
};

setup_menu_t color_messages_settings[] = {
  {"Message", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_hud_message },
  {"Secret Message", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_hud_secret_message },
  {"Announce Map Title", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_hud_announce_message },
  {"Announce Map Author", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_hud_announce_author },
  {"Obituaries", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_hud_obituary },
  FINAL_ENTRY
};

setup_menu_t color_statusbar_settings[] = {
  {"Health Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_health_bad },
  {"Health Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_health_warning },
  {"Health Ok", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_health_ok },
  {"Health Super", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_health_super },
  {"Armor Zero", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_armor_zero },
  {"Armor One", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_armor_one },
  {"Armor Two", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_armor_two },
  {"Armor Hexen", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_armor_hexen },
  {"Ammo Out", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_ammo_out },
  {"Ammo Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_ammo_bad },
  {"Ammo Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_ammo_warning },
  {"Ammo Ok", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_ammo_ok },
  {"Ammo Full", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_stbar_ammo_full },
  FINAL_ENTRY
};

setup_menu_t color_intermission_settings[] = {
  {"Level Split Normal", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_inter_split_normal },
  {"Level Split Good", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_inter_split_good },
  {"Level Split Best", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_inter_split_best },
  {"Event Split", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_event_split },
  FINAL_ENTRY
};

setup_menu_t color_exhud_settings[] = {
  {"Time Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_time_label },
  {"Level Time", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_level_time },
  {"Total Time", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_total_time },
  {"Demo Length", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_demo_length },
  {"Totals STS Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_totals_sts_label },
  {"Totals Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_totals_label },
  {"Totals Value", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_totals_value },
  {"Totals Max", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_totals_max },
  {"Keys Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_keys_label },
  {"Free Text", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_free_text },
  {"Local Time", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_local_time },
  {"Attempts", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_attempts },
  FINAL_ENTRY
};

setup_menu_t color_powerups_settings[] = {
  {"All Kills", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_exhud_status_all_kills },
  {"All Items", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_exhud_status_all_items },
  {"All Secrets", S_CRCHOICE, m_conf, g_doom, GC_X, dsda_tc_exhud_status_all_secrets },
  {"All Kills", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_exhud_status_raven_all_kills },
  {"All Items", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_exhud_status_raven_all_items },
  {"All Secrets", S_CRCHOICE, m_conf, g_raven, GC_X, dsda_tc_exhud_status_raven_all_secrets },
  {"Armor One", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_armor_one },
  {"Armor Two", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_armor_two },
  {"Berserk", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_berserk },
  {"Area Map", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_allmap },
  {"Backpack", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_backpack },
  {"Radition Suit", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_suit },
  {"Invisibility", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_invis },
  {"Light Amp / Torch", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_light },
  {"Invulerability", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_invul },
  {"Flight", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_flight },
  {"Tome of Power", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_tome },
  {"Morph", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_morph },
  {"Boots of Speed", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_speed },
  {"Maulotaur", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_maulotaur },
  {"Powerup Blink", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_status_blink },
  FINAL_ENTRY
};

setup_menu_t color_small_armor_settings[] = {
  {"Armor Zero", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_armor_zero },
  {"Armor One", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_armor_one },
  {"Armor Two", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_armor_two },
  {"Armor Hexen", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_armor_hexen },
  FINAL_ENTRY
};

setup_menu_t color_small_health_settings[] = {
  {"Health Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_health_bad },
  {"Health Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_health_warning },
  {"Health Ok", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_health_ok },
  {"Health Super", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_health_super },
  {"Health Super Dark", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_health_super_dark },
  FINAL_ENTRY
};

setup_menu_t color_small_ammo_settings[] = {
  {"Ammo Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_label },
  {"Ammo Mana1", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_mana1 },
  {"Ammo Mana2", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_mana2 },
  {"Ammo Value", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_value },
  {"Ammo Out", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_out },
  {"Ammo Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_bad },
  {"Ammo Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_warning },
  {"Ammo Ok", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_ok },
  {"Ammo Full", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_ammo_full },
  FINAL_ENTRY
};

setup_menu_t color_small_weapon_settings[] = {
  {"Weapon Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_label },
  {"Weapon Owned", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_owned },
  {"Weapon Berserk", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_berserk },
  {"Weapon Value", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_value },
  {"Weapon Out", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_out },
  {"Weapon Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_bad },
  {"Weapon Warning", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_warning },
  {"Weapon Ok", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_ok },
  {"Weapon Full", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_weapon_full },
  FINAL_ENTRY
};

setup_menu_t color_speed_settings[] = {
  {"Speed Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_speed_label },
  {"Speed Slow", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_speed_slow },
  {"Speed Normal", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_speed_normal },
  {"Speed Fast", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_speed_fast },
  FINAL_ENTRY
};

setup_menu_t color_command_settings[] = {
  {"Command Entry", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_command_entry },
  {"Command Queue", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_command_queue },
  FINAL_ENTRY
};

setup_menu_t color_coordinates_settings[] = {
  {"Coords Base", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_coords_base },
  {"Coords MF50", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_coords_mf50 },
  {"Coords SR40", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_coords_sr40 },
  {"Coords SR50", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_coords_sr50 },
  {"Coords Fast", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_coords_fast },
  {"Line Activation", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_line_activation },
  FINAL_ENTRY
};

setup_menu_t color_render_stats_settings[] = {
  {"FPS Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_fps_bad },
  {"FPS Fine", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_fps_fine },
  {"Render Label", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_render_label },
  {"Render Good", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_render_good },
  {"Render Bad", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_render_bad },
  FINAL_ENTRY
};

setup_menu_t color_tracker_settings[] = {
  {"Line Special", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_line_special },
  {"Line Normal", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_line_normal },
  {"Line Close", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_line_close },
  {"Line Far", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_line_far },
  {"Sector Active", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_sector_active },
  {"Sector Special", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_sector_special },
  {"Sector Normal", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_sector_normal },
  {"Mobj Alive", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_mobj_alive },
  {"Mobj Dead", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_mobj_dead },
  {"Player Damage", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_player_damage },
  {"Player Neutral", S_CRCHOICE, m_conf, g_all, GC_X, dsda_tc_exhud_player_neutral },
  FINAL_ENTRY
};

static const char *color_pages[] =
{
  NULL,
  NULL
};

static void M_Sub_Color(const char *title, setup_menu_t *settings)
{
  static char color_page_title[64];

  snprintf(color_page_title, sizeof(color_page_title), "%s Colors", title);
  color_pages[0] = color_page_title;
  M_EnterSubSetupAdv(&SubColorDef, &sub_color_active, settings,
                     color_pages, sizeof(color_pages), NULL);
}

static void M_Sub_ColorAutomap(void)     { M_Sub_Color("Automap", color_automap_settings); }
static void M_Sub_ColorMessages(void)    { M_Sub_Color("Messages", color_messages_settings); }
static void M_Sub_ColorStatusBar(void)   { M_Sub_Color("Status Bar", color_statusbar_settings); }
static void M_Sub_ColorIntermission(void){ M_Sub_Color("Intermission", color_intermission_settings); }
static void M_Sub_ColorExHud(void)       { M_Sub_Color("ExHUD", color_exhud_settings); }
static void M_Sub_ColorPowerups(void)    { M_Sub_Color("Powerups", color_powerups_settings); }
static void M_Sub_ColorSmallArmor(void)  { M_Sub_Color("Small Armor", color_small_armor_settings); }
static void M_Sub_ColorSmallHealth(void) { M_Sub_Color("Small Health", color_small_health_settings); }
static void M_Sub_ColorSmallAmmo(void)   { M_Sub_Color("Small Ammo", color_small_ammo_settings); }
static void M_Sub_ColorSmallWeapon(void) { M_Sub_Color("Small Weapon", color_small_weapon_settings); }
static void M_Sub_ColorSpeed(void)       { M_Sub_Color("Speed", color_speed_settings); }
static void M_Sub_ColorCommand(void)     { M_Sub_Color("Command Display", color_command_settings); }
static void M_Sub_ColorCoordinates(void) { M_Sub_Color("Coordinate Display", color_coordinates_settings); }
static void M_Sub_ColorRenderStats(void) { M_Sub_Color("Render Stats", color_render_stats_settings); }
static void M_Sub_ColorTracker(void)     { M_Sub_Color("Tracker", color_tracker_settings); }
static void M_Sub_ColorMenu(void)        { M_Sub_Color("Menu", color_menu_settings); }

static void M_Sub_DrawColor(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Display", cr_title);
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Compatibility.

static const char *comp_pages[] =
{
  "Options",
  "Emulation",
  NULL
};

setup_menu_t comp_options_settings[], comp_emulation_settings[];

setup_menu_t* comp_settings[] =
{
  comp_options_settings,
  comp_emulation_settings,
  NULL
};

setup_menu_t comp_options_settings[] = {
  { "Default skill level", S_CHOICE, m_conf, g_all, G2_X, dsda_config_default_skill, 0, gen_skillstrings },
  { "Default compatibility level", S_CHOICE, m_conf, g_all, G2_X, dsda_config_default_complevel, 0, &gen_compstrings[1] },
  EMPTY_LINE,
  TITLE("Game Modifiers", G2_X),
  { "Pistol Start", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_pistol_start },
  { "Respawn Monsters", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_respawn_monsters },
  { "Fast Monsters", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_fast_monsters },
  { "No Monsters", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_no_monsters },
  { "Coop Spawns", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_coop_spawns },
  EMPTY_LINE,
  { "Always Pistol Start", S_YESNO | S_NORESET, m_conf, g_all, G2_X, dsda_config_always_pistol_start },

  NEXT_PAGE(comp_emulation_settings),
  FINAL_ENTRY
};

#define CP_X 230
static const char *over_under_list[] = { "Off", "Player", "All things", NULL };

setup_menu_t comp_emulation_settings[] = {
  { "Limit-Removing", S_YESNO | S_NORESET | S_NYAN, m_conf, g_all, CP_X, dsda_config_limit_removing },
  FUNC_DEPEND("Overflows", 0, g_all, CP_X, M_Sub_Overflows, dsda_config_limit_removing, false),
  EMPTY_LINE,
  TITLE("Mapping Error Fixes", CP_X),
  { "Lindefs w/o Tags Apply Locally", S_YESNO | S_NYAN, m_conf, g_all, CP_X, dsda_config_comperr_zerotag },
  { "Use Passes Thru All Special Lines", S_YESNO, m_conf, g_all, CP_X, dsda_config_comperr_passuse },
  { "Walk Under Solid Hanging Bodies", S_YESNO, m_conf, g_all, CP_X, dsda_config_comperr_hangsolid },
  { "Fix Clipping in Large Levels", S_YESNO, m_conf, g_all, CP_X, dsda_config_comperr_blockmap },
  { "Allow Multiple Map Pickups", S_YESNO | S_NYAN, m_conf, g_not_hexen, CP_X, dsda_config_multiple_area_maps },
  EMPTY_LINE,
  TITLE("Compat Breaking Features", CP_X),
  { "Allow Movement Over/Under Things", S_CHOICE | S_NYAN, m_conf, g_doom, CP_X, dsda_config_enhanced_doom_over_under, 0, over_under_list },
  { "Improved Hit Detection", S_YESNO | S_NYAN, m_conf, g_all, CP_X, dsda_config_blockmap_fix },
  { "Allow Jumping", S_YESNO, m_conf, g_all, CP_X, dsda_config_allow_jumping },

  PREV_PAGE(comp_options_settings),
  FINAL_ENTRY
};

static void M_Compatibility(int choice)
{
  M_EnterSetup(&CompatibilityDef, &set_compatibility_active, comp_settings, comp_pages);
}

static void M_DrawCompatibility(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Compatibility", cr_title); // M_COMP
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Sub Menu - Overflows

static const char *overflows_pages[] =
{
  "Overflows",
  NULL
};

setup_menu_t overflows_gen_settings[];

setup_menu_t* overflows_settings[] =
{
  overflows_gen_settings,
  NULL
};

setup_menu_t overflows_gen_settings[] = {
  { "Warn on Spechits Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_spechit_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_spechit_emulate },
  { "Warn on Reject Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_reject_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_reject_emulate },
  { "Warn on Intercepts Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_intercept_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_intercept_emulate },
  { "Warn on PlayerInGame Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_playeringame_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_playeringame_emulate },
  { "Warn on Donut Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_donut_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_donut_emulate },
  { "Warn on MissedBackside Overflow", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_missedbackside_warn },
  { "Try to Emulate It", S_YESNO, m_conf, g_all, CP_X, dsda_config_overrun_missedbackside_emulate },

  FINAL_ENTRY
};

static void M_Sub_Overflows(void)
{
  M_EnterSubSetup(&OverflowsDef, &sub_overflows_active, overflows_settings, overflows_pages);
}

static void M_Sub_DrawOverflows(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Compatibility", cr_title); // M_COMP
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// Custom Skill Functions [based off Nugget]

enum
{
  cskill_new_game,
  cskill_pistol_start,
  cskill_loadout_current
} cskill_mode_e;

static void M_StartCustomSkill(const int mode)
{
  // Use custom skill (-1 to match gameskill)
  chosen_skill = num_skills - 1;

  dsda_UpdateCustomSkill(chosen_skill);

  if (mode == cskill_new_game || gamestate == GS_DEMOSCREEN)
    M_FinishGameSelection();
  else if (mode == cskill_pistol_start || !in_game)
    G_DeferedInitNew(chosen_skill, gameepisode, gamemap);
  else if (mode == cskill_loadout_current)
    G_RestartWithLoadout(chosen_skill);

  M_ClearMenus();
}

static void StartCustomSkill(const int mode)
{
    M_StartCustomSkill(mode);

    M_LeaveSetupMenu();
    M_ClearMenus();
}

static void CSNewGame(void)
{
  StartCustomSkill(cskill_new_game);
}

static void CSPistolStart(void)
{
  StartCustomSkill(cskill_pistol_start);
}

static void CSCurrentLoadout(void)
{
  StartCustomSkill(cskill_loadout_current);
}


/////////////////////////////
//
// Custom Skill Builder.

static const char *skill_pages[] =
{
  "Basic",
  "Advanced",
  NULL
};

setup_menu_t skill_options_builder[], skill_options_start[];

setup_menu_t* skill_options[] =
{
  skill_options_builder,
  skill_options_start,
  NULL
};

static const char *skill_spawn_filter[]       = { "Easy", "Medium", "Hard", NULL };
static const char *skill_ammo_multiplier[]    = { "Half", "Default", "1.5x - Raven", "Double - ITYTD/NM", "Quad", NULL };
static const char *skill_damage_multiplier[]  = { "Half - ITYTD", "Default", "1.5x", "Double", "Quad", NULL };
static const char *skill_multiplier[]         = { "Half", "Default", "1.5x", "Double", "Quad", NULL };

#define SK_X 200
#define SK_X2 50

setup_menu_t skill_options_builder[] = {
  { "Thing Spawns", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_spawn_filter, 0, skill_spawn_filter },
  { "Multiplayer Spawns", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_coop_spawns },
  EMPTY_LINE,
  { "Damage to Player", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_damage_factor, 0, skill_damage_multiplier },
  { "Ammo Pickups %", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_ammo_factor, 0, skill_ammo_multiplier },
  { "Auto Use Health", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_auto_use_health },
  EMPTY_LINE,
  { "Respawn Monsters", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_respawn_monsters },
  { "Fast Monsters", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_fast_monsters },
  { "Aggressive Monsters", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_aggressive_monsters},
  { "No Monsters", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_no_monsters },
  EMPTY_LINE,
  { "Pistol Start", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_pistol_start },
  EMPTY_LINE,
  FUNC("Start New Game", S_LEFTJUST, SK_X2, CSNewGame),
  FUNC("Restart Map -- Pistol Start", S_LEFTJUST, SK_X2, CSPistolStart),
  FUNC("Restart Map -- Current Loadout", S_LEFTJUST, SK_X2, CSCurrentLoadout),

  NEXT_PAGE(skill_options_start),
  FINAL_ENTRY
};

setup_menu_t skill_options_start[] = {
  { "Respawn Time", S_NUM | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_respawn_time, 0, empty_list, DEPEND(dsda_config_skill_respawn_monsters, true) },
  { "Slow Spawn-Cube Spitter", S_YESNO | S_NORESET, m_conf, g_doom, SK_X, dsda_config_skill_easy_brain },
  { "Disable Pain States", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_no_pain },
  { "Show Automap Keys", S_YESNO | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_easy_key },
  EMPTY_LINE,
  { "Armor Pickups %", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_armor_factor, 0, skill_multiplier },
  { "Health Pickups %", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_health_factor, 0, skill_multiplier },
  { "Monster Health", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_monster_health_factor, 0, skill_multiplier },
  { "Friend Health", S_CHOICE | S_NORESET, m_conf, g_all, SK_X, dsda_config_skill_friend_health_factor, 0, skill_multiplier },

  PREV_PAGE(skill_options_builder),
  FINAL_ENTRY
};

static void M_SkillBuilder(int choice)
{
  M_EnterSetup(&SkillBuilderDef, &set_skill_builder_active, skill_options, skill_pages);
}

static void M_DrawSkillBuilder(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Custom Skill Builder", cr_title); // M_CSTSKL
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// The Demos tables.

#define DM_X 203

// Screen table definitions

static const char *demos_pages[] =
{
  "Options",
  "TAS",
  NULL
};

setup_menu_t demos_options_settings[];
setup_menu_t demos_tas_settings[];

setup_menu_t* demos_settings[] =
{
  demos_options_settings,
  demos_tas_settings,
  NULL
};

setup_menu_t demos_options_settings[] =  // Demos Settings screen
{
  { "Show Demo Attempts", S_YESNO, m_conf, g_all, DM_X, dsda_config_show_demo_attempts },
  { "Show Split Data", S_YESNO, m_conf, g_all, DM_X, dsda_config_show_split_data },
  { "Precise Intermission Time", S_YESNO,  m_conf, g_all, DM_X, dsda_config_show_level_splits },
  { "Quickstart Cache Tics", S_NUM, m_conf, g_all, DM_X, dsda_config_quickstart_cache_tics },
  { "Text File Author", S_NAME, m_conf, g_all, DM_X, dsda_config_demo_author },
  EMPTY_LINE,
  { "Playback Progress Bar", S_YESNO, m_conf, g_all, DM_X, dsda_config_hudadd_demoprogressbar },
  { "Playback Mouse Controls", S_YESNO, m_conf, g_all, DM_X, dsda_config_playback_mouse_controls },
  { "Smooth Playback", S_YESNO, m_conf, g_all, DM_X, dsda_config_demo_smoothturns },
  { "Smooth Playback Factor", S_NUM, m_conf, g_all, DM_X, dsda_config_demo_smoothturnsfactor },
  { "Cycle Ghost Colors", S_YESNO, m_conf, g_all, DM_X, dsda_config_cycle_ghost_colors },
  { "Organize Failed Demos", S_YESNO,  m_conf, g_all, DM_X, dsda_config_organize_failed_demos },

  NEXT_PAGE(demos_tas_settings),
  FINAL_ENTRY
};

setup_menu_t demos_tas_settings[] =
{
  { "Strict Mode", S_YESNO, m_conf, g_all, DM_X, dsda_config_strict_mode },
  EMPTY_LINE,
  { "Wipe At Full Speed", S_YESNO, m_conf, g_all, DM_X, dsda_config_wipe_at_full_speed },
  { "Allow Wipe For Heretic", S_YESNO | S_NYAN, m_conf, g_all, DM_X, dsda_config_allow_wipescreen_raven_demos },
  { "Show Command Display", S_YESNO, m_conf, g_all, DM_X, dsda_config_command_display },
  { "Command History", S_NUM, m_conf, g_all, DM_X, dsda_config_command_history_size },
  { "Hide Empty Commands", S_YESNO, m_conf, g_all, DM_X, dsda_config_hide_empty_commands },
  { "Show Coordinate Display", S_YESNO, m_conf, g_all, DM_X, dsda_config_coordinate_display },
  EMPTY_LINE,
  { "Permanent Strafe50", S_YESNO, m_conf, g_all, DM_X, dsda_config_movement_strafe50 },
  { "Strafe50 On Turns", S_YESNO, m_conf, g_all, DM_X, dsda_config_movement_strafe50onturns },

  PREV_PAGE(demos_options_settings),
  FINAL_ENTRY
};

// Setting up for the Demos screen. Turn on flags, set pointers,
// locate the first item on the screen where the cursor is allowed to
// land.

static void M_Demos(int choice)
{
  M_EnterSetup(&DemosDef, &set_demos_active, demos_settings, demos_pages);
}

// The drawing part of the Demos Setup initialization. Draw the
// background, title, instruction line, and items.

static void M_DrawDemos(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat); // Draw background

  // proff/nicolas 09/20/98 -- changed for hi-res
  M_DrawTitle(2, "Demos", cr_title); // M_DEMOS
  M_DrawInstructions();
  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// The level table.
//

static const char *level_table_pages[] =
{
  "Stats",
  "Time",
  "Summary",
  NULL
};

#define LEVEL_TABLE_PAGES 3

static setup_menu_t *level_table_page[LEVEL_TABLE_PAGES];
static setup_menu_t next_page_template = NEXT_PAGE(NULL);
static setup_menu_t prev_page_template = PREV_PAGE(NULL);
static setup_menu_t final_entry_template = FINAL_ENTRY;
static setup_menu_t new_column_template = NEW_COLUMN;
static setup_menu_t empty_line_template = EMPTY_LINE;

#define LOOP_LEVEL_TABLE_COLUMN { \
  for (i = 0; i < wad_stats.map_count; ++i) { \
    map = &wad_stats.maps[i]; \
    if (map->episode == -1) \
      continue; \
    entry = &level_table_page[page][base_i + i]; \

#define END_LOOP_LEVEL_TABLE_COLUMN } \
  base_i += i; \
}

#define INSERT_LEVEL_TABLE_COLUMN(heading, x) { \
  level_table_page[page][base_i] = new_column_template; \
  ++base_i; \
  level_table_page[page][base_i] = empty_line_template; \
  level_table_page[page][base_i].m_flags |= S_TITLE; \
  level_table_page[page][base_i].m_text = Z_Strdup(heading); \
  level_table_page[page][base_i].m_x = x; \
  ++base_i; \
}

#define INSERT_FINAL_LEVEL_TABLE_ENTRY { \
  level_table_page[page][base_i] = final_entry_template; \
  level_table_page[page][base_i].m_x = level_table_cursor_position[page]; \
}

#define INSERT_LEVEL_TABLE_EMPTY_LINE { \
  level_table_page[page][base_i] = empty_line_template; \
  ++base_i; \
}

#define INSERT_LEVEL_TABLE_NEXT_PAGE { \
  level_table_page[page][base_i] = next_page_template; \
  level_table_page[page][base_i].menu = level_table_page[page + 1]; \
  ++base_i; \
}

#define INSERT_LEVEL_TABLE_PREV_PAGE { \
  level_table_page[page][base_i] = prev_page_template; \
  level_table_page[page][base_i].menu = level_table_page[page - 1]; \
  ++base_i; \
}

#define START_LEVEL_TABLE_PAGE(page_number) { \
  page = page_number; \
  base_i = 0; \
  column_x = 16; \
  INSERT_LEVEL_TABLE_EMPTY_LINE \
}

static void M_FreeMText(const char *m_text)
{
  union { const char *c; char *s; } str;

  str.c = m_text;
  Z_Free(str.s);
}

typedef struct {
  int completed_count;
  int timed_count;
  int max_timed_count;
  int nm_timed_count;
  int best_skill;
  int best_kills;
  int best_items;
  int best_secrets;
  int max_kills;
  int max_items;
  int max_secrets;
  int best_time;
  int best_max_time;
  int best_nm_time;
} wad_stats_summary_t;

static wad_stats_summary_t wad_stats_summary;

static void M_CalculateWadStatsSummary(void)
{
  int i;
  map_stats_t *map;

  memset(&wad_stats_summary, 0, sizeof(wad_stats_summary));

  wad_stats_summary.best_skill = 6;

  for (i = 0; i < wad_stats.map_count; ++i)
  {
    map = &wad_stats.maps[i];
    if (map->episode == -1 || !map->best_skill)
      continue;

    if (map->best_skill < wad_stats_summary.best_skill)
      wad_stats_summary.best_skill = map->best_skill;

    ++wad_stats_summary.completed_count;
    wad_stats_summary.best_kills += map->best_kills;
    wad_stats_summary.best_items += map->best_items;
    wad_stats_summary.best_secrets += map->best_secrets;
    wad_stats_summary.max_kills += map->max_kills;
    wad_stats_summary.max_items += map->max_items;
    wad_stats_summary.max_secrets += map->max_secrets;

    if (map->best_time >= 0)
    {
      ++wad_stats_summary.timed_count;
      wad_stats_summary.best_time += map->best_time;
    }

    if (map->best_max_time >= 0)
    {
      ++wad_stats_summary.max_timed_count;
      wad_stats_summary.best_max_time += map->best_max_time;
    }

    if (map->best_nm_time >= 0)
    {
      ++wad_stats_summary.nm_timed_count;
      wad_stats_summary.best_nm_time += map->best_nm_time;
    }
  }
}

static int level_table_cursor_position[LEVEL_TABLE_PAGES];

static void M_ResetLevelTable(void)
{
  int i, page;
  const int page_count[LEVEL_TABLE_PAGES] = {
    wad_stats.map_count * 5 + 16,
    wad_stats.map_count * 4 + 16,
    38,
  };

  for (page = 0; page < LEVEL_TABLE_PAGES; ++page)
  {
    if (!level_table_page[page])
      level_table_page[page] = Z_Calloc(page_count[page], sizeof(*level_table_page[page]));
    else
    {
      for (i = 0; !(level_table_page[page][i].m_flags & S_END); ++i)
      {
        if (level_table_page[page][i].m_text &&
            !(level_table_page[page][i].m_flags & (S_NEXT | S_PREV)))
          M_FreeMText(level_table_page[page][i].m_text);
      }

      level_table_cursor_position[page] = level_table_page[page][i].m_x;

      memset(level_table_page[page], 0, page_count[page] * sizeof(*level_table_page[page]));
    }
  }
}

static void M_PrintTime(dsda_string_t* m_text, int tics)
{
  dsda_StringPrintF(m_text, "%d:%05.2f",
                    tics / 35 / 60,
                    (float) (tics % (60 * 35)) / 35);
}

static int wad_stats_summary_page;

static void M_BuildLevelTable(void)
{
  int i;
  int page;
  int base_i;
  int column_x;
  setup_menu_t *entry;
  map_stats_t *map;
  dsda_string_t m_text;

  M_ResetLevelTable();

  START_LEVEL_TABLE_PAGE(0)

  LOOP_LEVEL_TABLE_COLUMN
    dsda_StringPrintF(&m_text, "%s", map->lump);
    entry->m_text = m_text.string;
    entry->m_flags = S_TITLE | S_LEFTJUST;
    entry->m_x = column_x;
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 112;
  INSERT_LEVEL_TABLE_COLUMN("Skill", column_x)

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_skill) {
      dsda_StringPrintF(&m_text, "%d", map->best_skill);
      entry->m_text = m_text.string;
      if (map->best_skill == num_og_skills - uvplus)
        entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("-");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 64;
  INSERT_LEVEL_TABLE_COLUMN("K", column_x);

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_skill) {
      dsda_StringPrintF(&m_text, "%d/%d", map->best_kills, map->max_kills);
      entry->m_text = m_text.string;
      if (map->best_kills >= map->max_kills)
        entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("-");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 48;
  INSERT_LEVEL_TABLE_COLUMN("I", column_x);

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_skill) {
      dsda_StringPrintF(&m_text, "%d/%d", map->best_items, map->max_items);
      entry->m_text = m_text.string;
      if (map->best_items >= map->max_items)
        entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("-");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 48;
  INSERT_LEVEL_TABLE_COLUMN("S", column_x);

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_skill) {
      dsda_StringPrintF(&m_text, "%d/%d", map->best_secrets, map->max_secrets);
      entry->m_text = m_text.string;
      if (map->best_secrets >= map->max_secrets)
        entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("-");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  INSERT_LEVEL_TABLE_NEXT_PAGE
  INSERT_FINAL_LEVEL_TABLE_ENTRY

  // -------- //

  START_LEVEL_TABLE_PAGE(1)

  LOOP_LEVEL_TABLE_COLUMN
    dsda_StringPrintF(&m_text, "%s", map->lump);
    entry->m_text = m_text.string;
    entry->m_flags = S_TITLE | S_LEFTJUST;
    entry->m_x = column_x;
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 120;
  INSERT_LEVEL_TABLE_COLUMN("Time", column_x)

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_time >= 0) {
      M_PrintTime(&m_text, map->best_time);
      entry->m_text = m_text.string;
      entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("- : --");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 80;
  INSERT_LEVEL_TABLE_COLUMN("Max Time", column_x)

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_max_time >= 0) {
      M_PrintTime(&m_text, map->best_max_time);
      entry->m_text = m_text.string;
      entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("- : --");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  column_x += 80;
  INSERT_LEVEL_TABLE_COLUMN("NM Time", column_x)

  LOOP_LEVEL_TABLE_COLUMN
    entry->m_flags = S_LABEL | S_SKIP;
    entry->m_x = column_x;

    if (map->best_nm_time >= 0) {
      M_PrintTime(&m_text, map->best_nm_time);
      entry->m_text = m_text.string;
      entry->m_flags |= S_TC_SEL;
    }
    else {
      entry->m_text = Z_Strdup("- : --");
    }
  END_LOOP_LEVEL_TABLE_COLUMN

  INSERT_LEVEL_TABLE_PREV_PAGE
  INSERT_LEVEL_TABLE_NEXT_PAGE
  INSERT_FINAL_LEVEL_TABLE_ENTRY

  // -------- //

  M_CalculateWadStatsSummary();

  ++page;
  base_i = 2;
  wad_stats_summary_page = page;

  dsda_StringPrintF(&m_text, "Maps");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  dsda_StringPrintF(&m_text, "Skill");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "Kill Completion");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "Item Completion");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "Secret Completion");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "Time");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "Max Time");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "NM Time");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_TITLE | S_SKIP;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  level_table_page[page][base_i] = new_column_template;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE
  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "%d / %d",
                    wad_stats_summary.completed_count, wad_stats.map_count);
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  if (wad_stats_summary.completed_count)
    dsda_StringPrintF(&m_text, "%d", wad_stats_summary.best_skill);
  else
    dsda_StringPrintF(&m_text, "-");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_kills);
  if (wad_stats_summary.completed_count)
    dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_kills);
  else
    dsda_StringCat(&m_text, "-");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_items);
  if (wad_stats_summary.completed_count)
    dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_items);
  else
    dsda_StringCat(&m_text, "-");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  dsda_StringPrintF(&m_text, "%d / ", wad_stats_summary.best_secrets);
  if (wad_stats_summary.completed_count)
    dsda_StringCatF(&m_text, "%d", wad_stats_summary.max_secrets);
  else
    dsda_StringCat(&m_text, "-");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  if (wad_stats_summary.timed_count)
    M_PrintTime(&m_text, wad_stats_summary.best_time);
  else
    dsda_StringPrintF(&m_text, "- : --");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  if (wad_stats_summary.max_timed_count)
    M_PrintTime(&m_text, wad_stats_summary.best_max_time);
  else
    dsda_StringPrintF(&m_text, "- : --");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  INSERT_LEVEL_TABLE_EMPTY_LINE

  if (wad_stats_summary.nm_timed_count)
    M_PrintTime(&m_text, wad_stats_summary.best_nm_time);
  else
    dsda_StringPrintF(&m_text, "- : --");
  level_table_page[page][base_i].m_text = m_text.string;
  level_table_page[page][base_i].m_flags = S_LABEL | S_SKIP | S_LEFTJUST;
  level_table_page[page][base_i].m_x = 162;
  ++base_i;

  level_table_page[page][base_i] = new_column_template;
  ++base_i;

  INSERT_LEVEL_TABLE_PREV_PAGE
  INSERT_FINAL_LEVEL_TABLE_ENTRY
}

static void M_LevelTable(int choice)
{
  M_BuildLevelTable();
  M_EnterSetup(&LevelTableDef, &level_table_active, level_table_page, level_table_pages);
}

static void M_DrawLevelTable(void)
{
  M_ChangeMenu(NULL, mnact_full);

  M_DrawBackground(g_menu_flat);

  M_DrawTitle(2, "Level Table", cr_title); // M_LVLTBL
  if (current_setup_menu != level_table_page[wad_stats_summary_page])
    M_DrawInstructionString(cr_info_edit, "Press ENTER key to warp");

  M_DrawSetupTabs(TABS_Y);
  M_DrawScreenItems(current_setup_menu, DEFAULT_LIST_Y);
}

/////////////////////////////
//
// General routines used by the Setup screens.
//

static dboolean shiftdown = false; // phares 4/10/98: SHIFT key down or not

// phares 4/17/98:
// M_SelectDone() gets called when you have finished entering your
// Setup Menu item change.

static void M_SelectDone(setup_menu_t* ptr)
{
  ptr->m_flags &= ~S_SELECT;
  ptr->m_flags |= S_HILITE;
  S_StartVoidSound(g_sfx_mnusel);
  setup_select = false;
  colorbox_active = false;
  string_edit = false;
}

//
// End of Setup Screens.
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// Start of Extended HELP screens               // phares 3/30/98
//
// The wad designer can define a set of extended HELP screens for their own
// information display. These screens should be 320x200 graphic lumps
// defined in a separate wad. They should be named "HELP01" through "HELP99".
// "HELP01" is shown after the regular HELP screen, and ENTER
// and BACKSPACE keys move the player through the HELP set.
//
// Rather than define a set of menu definitions for each of the possible
// HELP screens, one definition is used, and is altered on the fly
// depending on what HELPnn lumps the game finds.

// phares 3/30/98:
// Extended Help Screen variables

int extended_help_count;   // number of user-defined help screens found
int extended_help_index;   // index of current extended help screen

menuitem_t ExtHelpMenu[] =
{
  {M_ITEM_ACTION,"",M_ExtHelpNextScreen,0}
};

menu_t ExtHelpDef =
{
  1,             // # of menu items
  &ReadDef1,     // previous menu
  ExtHelpMenu,   // menuitem_t ->
  M_DrawExtHelp, // drawing routine ->
  330,181,       // x,y
  0              // lastOn
};

// M_ExtHelpNextScreen establishes the number of the next HELP screen in
// the series.

static void M_ExtHelpNextScreen(int choice)
{
  choice = 0;
  if (++extended_help_index > extended_help_count)
    {

      // when finished with extended help screens, return to Main Menu

      extended_help_index = 1;
      M_SetupNextMenu(&MainDef);
    }
}

// phares 3/30/98:
// Routine to look for HELPnn screens and create a menu
// definition structure that defines extended help screens.

static void M_InitExtendedHelp(void)

{
  int index;
  char namebfr[] = { "HELPnn" };

  extended_help_count = 0;
  for (index = 1 ; index < 100 ; index++) {
      namebfr[4] = index/10 + '0';
      namebfr[5] = index%10 + '0';
    if ((!W_LumpNameExists(namebfr))) {
        if (extended_help_count) {
            /* The Extended Help menu is accessed using the
             * Help hotkey (F1) or the "Read This!" menu item.
             *
             * If Extended Help screens are present, use the
             * Extended Help routine when either the F1 Help Menu
             * or the "Read This!" menu items are accessed.
             *
             * See also: https://www.doomworld.com/forum/topic/111465-boom-extended-help-screens-an-undocumented-feature/
             */
              HelpMenu[0].routine = M_ExtHelp;
            if (raven) {
              ExtHelpDef.prevMenu  = &InfoDef4; /* previous menu */
              InfoMenu4[0].routine = M_ExtHelp;
            } else if (pwad_help2_check || doom_v11 || gamemode == shareware) {
              ExtHelpDef.prevMenu  = &ReadDef2; /* previous menu */
              ReadMenu2[0].routine = M_ExtHelp;
            } else {
              ExtHelpDef.prevMenu  = &ReadDef1; /* previous menu */
              ReadMenu1[0].routine = M_ExtHelp;
            }
        }
        return;
    }
    extended_help_count++;
  }
}

// Initialization for the extended HELP screens.

static void M_ExtHelp(int choice)
{
  choice = 0;
  extended_help_index = 1; // Start with first extended help screen
  M_SetupNextMenu(&ExtHelpDef);
}

// Initialize the drawing part of the extended HELP screens.

static void M_DrawExtHelp(void)
{
  char namebfr[10] = { "HELPnn" }; // CPhipps - make it local & writable
  namebfr[4] = extended_help_index / 10 + '0';
  namebfr[5] = extended_help_index % 10 + '0';

  inhelpscreens = true;              // killough 5/1/98
  // CPhipps - patch drawing updated
  V_ClearBorder(namebfr); // Adds background for widescreen on sides.
  V_DrawNamePatchAnimateFS(0, 0, namebfr, CR_DEFAULT, VPT_STRETCH);
}

//
// End of Extended HELP screens               // phares 3/30/98
//
////////////////////////////////////////////////////////////////////////////

static int M_GetKeyString(int c,int offset)
{
  const char* s;

  if (c >= 33 && c <= 126) {

    // The '=', ',', and '.' keys originally meant the shifted
    // versions of those keys, but w/o having to shift them in
    // the game. Any actions that are mapped to these keys will
    // still mean their shifted versions. Could be changed later
    // if someone can come up with a better way to deal with them.

    if (c == '=')      // probably means the '+' key?
      c = '+';
    else if (c == ',') // probably means the '<' key?
      c = '<';
    else if (c == '.') // probably means the '>' key?
      c = '>';
    menu_buffer[offset++] = c; // Just insert the ascii key
    menu_buffer[offset] = 0;

  } else {

    // Retrieve 4-letter (max) string representing the key

    // cph - Keypad keys, general code reorganisation to
    //  make this smaller and neater.
    if ((0x100 <= c) && (c < 0x200)) {
      if (c == KEYD_KEYPADENTER) {
  s = "PADE";
  strcpy(&menu_buffer[offset], s);
  offset+=4;
      }
      else {
  strcpy(&menu_buffer[offset], "PAD");
  offset+=4;
  menu_buffer[offset-1] = c & 0xff;
  menu_buffer[offset] = 0;
      }
    } else if ((KEYD_F1 <= c) && (c < KEYD_F10)) {
      menu_buffer[offset++] = 'F';
      menu_buffer[offset++] = '1' + c - KEYD_F1;
      menu_buffer[offset]   = 0;
    } else {
      switch(c) {
      case KEYD_TAB:      s = "TAB";  break;
      case KEYD_ENTER:      s = "ENTR"; break;
      case KEYD_ESCAPE:     s = "ESC";  break;
      case KEYD_SPACEBAR:   s = "SPAC"; break;
      case KEYD_BACKSPACE:  s = "BACK"; break;
      case KEYD_RCTRL:      s = "CTRL"; break;
      case KEYD_LEFTARROW:  s = "LARR"; break;
      case KEYD_UPARROW:    s = "UARR"; break;
      case KEYD_RIGHTARROW: s = "RARR"; break;
      case KEYD_DOWNARROW:  s = "DARR"; break;
      case KEYD_RSHIFT:     s = "SHFT"; break;
      case KEYD_RALT:       s = "ALT";  break;
      case KEYD_CAPSLOCK:   s = "CAPS"; break;
      case KEYD_SCROLLLOCK: s = "SCRL"; break;
      case KEYD_HOME:       s = "HOME"; break;
      case KEYD_PAGEUP:     s = "PGUP"; break;
      case KEYD_END:        s = "END";  break;
      case KEYD_PAGEDOWN:   s = "PGDN"; break;
      case KEYD_INSERT:     s = "INST"; break;
      case KEYD_DEL:        s = "DEL"; break;
      case KEYD_F10:        s = "F10";  break;
      case KEYD_F11:        s = "F11";  break;
      case KEYD_F12:        s = "F12";  break;
      case KEYD_PAUSE:      s = "PAUS"; break;
      case KEYD_MWHEELDOWN: s = "MWDN"; break;
      case KEYD_MWHEELUP:   s = "MWUP"; break;
      case KEYD_MWHEELLEFT: s = "MWLT"; break;
      case KEYD_MWHEELRIGHT: s = "MWRT"; break;
      case KEYD_PRINTSC:    s = "PRSC"; break;
      case 0:               s = "NONE"; break;
      default:              s = "JUNK"; break;
      }

      if (s) { // cph - Slight code change
  strcpy(&menu_buffer[offset],s); // string to display
  offset += (int)strlen(s);
      }
    }
  }
  return offset;
}

/* cph 2006/08/06
 * M_DrawString() is the old M_DrawMenuString, except that it is not tied to
 * menu_buffer - no reason to force all the callers to write into one array! */

static void M_DrawString(int cx, int cy, int color, const char* ch)
{
  int   w;
  int   c;

  while (*ch) {
    c = *ch++;         // get next char
    c = toupper(c) - HU_FONTSTART;
    if (c < 0 || c> HU_FONTSIZE)
      {
      cx += menu_font->space_width;
      continue;
      }
    w = menu_font->font[c].width;
    if (cx + w > 320)
      break;

    // V_DrawpatchTranslated() will draw the string in the
    // desired color, colrngs[color]

    // CPhipps - patch drawing updated
    V_DrawMenuNumPatch(cx, cy, menu_font->font[c].lumpnum, color, VPT_STRETCH | VPT_COLOR);
    // The screen is cramped, so trim one unit from each
    // character so they butt up against each other.
    cx += w + menu_font->menu_spacing;
  }
}

// M_DrawMenuString() draws the string in menu_buffer[]

static void M_DrawMenuString(int cx, int cy, int color)
{
    M_DrawString(cx, cy, color, menu_buffer);
}

// M_GetPixelWidth() returns the number of pixels in the width of
// the string, NOT the number of chars in the string.

static int M_GetPixelWidth(const char* ch)
{
  int len = 0;
  int c;

  while (*ch) {
    c = *ch++;    // pick up next char
    c = toupper(c) - HU_FONTSTART;
    if (c < 0 || c > HU_FONTSIZE)
      {
      len += menu_font->space_width;
      continue;
      }
    len += menu_font->font[c].width;
    len += menu_font->menu_spacing;
  }
  len -= menu_font->menu_spacing; // replace what you took away on the last char only
  return len;
}

// M_GetPixelWidthCount() returns the number of pixels in the width of
// the string, with the number of characters taken into account.

int M_GetPixelWidthCount(const char* str, int start_index, int count)
{
  int width = 0;
  int c;

  str += start_index;
  for (int i = 0; i < count && str[i]; i++) {
    c = toupper(str[i]) - HU_FONTSTART;
    if (c < 0 || c > HU_FONTSIZE)
      width += menu_font->space_width;
    else
      width += menu_font->font[c].width;

    if (i + 1 < count && str[i + 1])
      width += menu_font->menu_spacing;
  }

  return width;
}

static void M_DrawStringCentered(int cx, int cy, int color, const char* ch)
{
    M_DrawString(cx - M_GetPixelWidth(ch)/2, cy, color, ch);
}

//
// M_DrawHelp
//
// This displays the help screen

static void M_DrawHelp (void)
{
  const char* helplump = (gamemode == commercial) ? help0 : help1;

  M_ChangeMenu(NULL, mnact_full);

  V_ClearBorder(helplump);
  V_DrawNamePatchAnimateFS(0, 0, helplump, CR_DEFAULT, VPT_STRETCH);
}

//
// M_DrawAd
//
// This displays the help2 screen

static void M_DrawAd (void)
{
  M_ChangeMenu(NULL, mnact_full);

  if (pwad_help2_check || doom_v11 || gamemode == shareware)
  {
    V_ClearBorder(help2);
    V_DrawNamePatchAnimateFS(0, 0, help2, CR_DEFAULT, VPT_STRETCH);
  }
  else
    M_DrawCredits();
}

#define CR_X 20
#define CR_X2 50

setup_menu_t cred_settings[]={
  { "Programmers", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X },
  { "Ryan 'kraflab' Krafnick", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Florian 'Proff' Schulze", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Colin Phipps", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Neil Stevens", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Andrey Budko", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  EMPTY_LINE,
  { "Additional Credit To", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X },
  { "id Software for DOOM", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "TeamTNT for BOOM", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Lee Killough for MBF", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "The DOSDoom-Team for DOSDOOM", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Marisa Heit for ZDOOM", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Michael 'Kodak' Ryssen for DOOMGL", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "Jess Haas for lSDLDoom", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },
  { "(see AUTHORS file for more)", S_SKIP|S_CREDIT|S_LEFTJUST, m_null, g_null, CR_X2 },

  FINAL_ENTRY
};

void M_DrawCredits(void)     // killough 10/98: credit screen
{
  inhelpscreens = true;

  V_ClearBorder(credit);
  V_DrawNamePatchAnimateFS(0, 0, credit, CR_DEFAULT, VPT_STRETCH);
}

void M_DrawCreditsDynamic(void)     // Dynamic Credits
{
  const char* title;

  inhelpscreens = true;

  // force drawing an animated background
  V_DrawBackgroundAnimate(aniflat, true);
  M_DrawTitleImage(91, 6, "NYANLOGO", PROJECT_STRING, cr_logo);

  title = "by Andrik 'Arsinikk' Powell";
  M_WriteText(160 - M_StringWidth(title)/2, 27, title, cr_logo);
  M_DrawScreenItems(cred_settings, 48);
}

// [FG] support more joystick and mouse buttons

static inline int GetButtons(const unsigned int max, int data)
{
  int i;

  for (i = 0; i < (int)max; ++i)
  {
    if (data & (1 << i))
    {
      return i;
    }
  }

  return -1;
}

typedef struct {
  int input;
  dsda_config_identifier_t config_id;
  int allowed_in_strict_mode;
  dboolean persist;
  const char* message;
  dboolean invert_message;
  dboolean play_sound;
} toggle_input_t;

static toggle_input_t toggle_inputs[] = {
  { dsda_input_strict_mode, dsda_config_strict_mode, true, false, "Strict Mode" },
  { dsda_input_novert, dsda_config_vertmouse, true, false, "Vertical Mouse Movement", .play_sound = true },
  { dsda_input_mlook, dsda_config_freelook, true, true, "Free Look", .play_sound = true },
  { dsda_input_autorun, dsda_config_autorun, true, true, "Auto Run", .play_sound = true },
  { dsda_input_messages, dsda_config_show_messages, true, true, "Messages" },
  { dsda_input_command_display, dsda_config_command_display, false, true, "Command Display" },
  { dsda_input_coordinate_display, dsda_config_coordinate_display, false, true, "Coordinate Display" },
  { dsda_input_fps, dsda_config_show_fps, true, true, "FPS" },
  { dsda_input_exhud, dsda_config_exhud, true, true, "Extended HUD" },
  { dsda_input_free_text, dsda_config_free_text_active, true, true, "Free Text" },
  { dsda_input_status_widget, nyan_config_ex_status_widget, true, true, "Status Icons" },
  { dsda_input_timer_widget, nyan_config_ex_timer_widget, true, true, "Status Timers" },
  { dsda_input_target_health, dsda_config_target_health, false, true, "Target's Health" },
  { dsda_input_mute_sfx, dsda_config_mute_sfx, true, true, "SFX", true },
  { dsda_input_mute_music, dsda_config_mute_music, true, true, "Music", true },
  { dsda_input_cheat_codes, dsda_config_cheat_codes, false, true, "Cheat Codes" },
  { -1 }
};

static void M_HandleToggles(void)
{
  toggle_input_t* toggle;

  for (toggle = toggle_inputs; toggle->input != -1; toggle++) {
    if (
      dsda_InputActivated(toggle->input) &&
      (toggle->allowed_in_strict_mode || !dsda_StrictMode())
    )
    {
      int value;

      value = dsda_ToggleConfig(toggle->config_id, toggle->persist);
      doom_printf("%s %s", toggle->message, value ? toggle->invert_message ? "off" : "on"
                                                  : toggle->invert_message ? "on"  : "off");

      if (toggle->play_sound && dsda_IntConfig(dsda_config_movement_toggle_sfx))
      {
        if (toggle->invert_message ? !value : value)
        {
          S_StartImportantVoidSound(g_sfx_console);
        }
        else
        {
          S_StartImportantVoidSound(g_sfx_mnuerr);
        }
      }
    }
  }
}

dboolean M_ConsoleOpen(void)
{
  return menuactive && currentMenu == &dsda_ConsoleDef;
}

static dboolean MenuBack(void)
{
    M_LeaveSetupMenu();

    if (!currentMenu->prevMenu)
    {
        return false;
    }

    M_ChangeMenu(currentMenu->prevMenu, mnact_nochange);
    itemOn = currentMenu->lastOn;
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
}

void M_Back(void)
{
    MenuBack();
}

void M_BackSecondary(void)
{
    if (MenuBack())
    {
        M_EnterSetupAdv(prev_menu, prev_setup_flag, prev_setup_menu,
                        prev_setup_page_context.labels,
                        prev_setup_page_context.visible_tabs,
                        prev_setup_page_context.pages);
        M_SetSetupMenuItemOn(prev_menu_itemon);
    }
}

void M_LeaveSetupMenu(void)
{
  M_SetSetupMenuItemOn(set_menu_itemon);
  M_SetSetupMenuItemOn(set_menu_itemon);
  M_SaveSetupPage(current_setup_menu, current_page);

  menu_mouse_setup_scroll = KEYBOARD_NAV;
  setup_active = false;
  M_ClearSetupMenuState();
}

/////////////////////////////////////////////////////////////////////////////
//
// M_Responder
//
// Examines incoming keystrokes and button pushes and determines some
// action based on the state of the system.
//

static dboolean M_KeyBndResponder(int ch, int action, event_t* ev)
{
  // changing an entry
  if (setup_select)
  {
    int i;
    setup_menu_t *ptr1 = current_setup_menu + set_menu_itemon;
    setup_menu_t *ptr2 = NULL;

    int s_input = (ptr1->m_flags & S_INPUT) ? ptr1->input : 0;

    if (ev->type == ev_joystick)
    {
      setup_group group;
      dboolean search = true;

      if (!s_input)
        return true; // not a legal action here (yet)

      // see if the button is already bound elsewhere. if so, you
      // have to swap bindings so the action where it's currently
      // bound doesn't go dead. Since there is more than one
      // keybinding screen, you have to search all of them for
      // any duplicates. You're only interested in the items
      // that belong to the same group as the one you're changing.

      group  = ptr1->m_group;
      if ((ch = GetButtons(MAX_JOY_BUTTONS, ev->data1.i)) == -1)
        return true;

      for (i = 0; keys_settings[i] && search; i++)
        for (ptr2 = keys_settings[i]; !(ptr2->m_flags & S_END); ptr2++)
          if (ptr2->m_group == group && ptr1 != ptr2)
          {
            if (ptr2->m_flags & S_INPUT)
              if (dsda_InputMatchJoyB(ptr2->input, ch))
              {
                dsda_InputRemoveJoyB(ptr2->input, ch);
                search = false;
                break;
              }
          }

      dsda_InputAddJoyB(s_input, ch);
    }
    else if (ev->type == ev_mouse)
    {
      int i;
      setup_group group;
      dboolean search = true;

      if (!s_input)
        return true; // not a legal action here (yet)

      // see if the button is already bound elsewhere. if so, you
      // have to swap bindings so the action where it's currently
      // bound doesn't go dead. Since there is more than one
      // keybinding screen, you have to search all of them for
      // any duplicates. You're only interested in the items
      // that belong to the same group as the one you're changing.

      group  = ptr1->m_group;
      if ((ch = GetButtons(MAX_MOUSE_BUTTONS, ev->data1.i)) == -1)
        return true;

      for (i = 0 ; keys_settings[i] && search ; i++)
        for (ptr2 = keys_settings[i]; !(ptr2->m_flags & S_END); ptr2++)
          if (ptr2->m_group == group && ptr1 != ptr2)
          {
            if (ptr2->m_flags & S_INPUT)
              if (dsda_InputMatchMouseB(ptr2->input, ch))
              {
                dsda_InputRemoveMouseB(ptr2->input, ch);
                search = false;
                break;
              }
          }

      dsda_InputAddMouseB(s_input, ch);
    }
    else  // keyboard key
    {
      int i;
      setup_group group;
      dboolean search = true;

      // see if 'ch' is already bound elsewhere. if so, you have
      // to swap bindings so the action where it's currently
      // bound doesn't go dead. Since there is more than one
      // keybinding screen, you have to search all of them for
      // any duplicates. You're only interested in the items
      // that belong to the same group as the one you're changing.

      // if you find that you're trying to swap with an action
      // that has S_KEEP set, you can't bind ch; it's already
      // bound to that S_KEEP action, and that action has to
      // keep that key.

      group  = ptr1->m_group;
      for (i = 0; keys_settings[i] && search; i++)
        for (ptr2 = keys_settings[i]; !(ptr2->m_flags & S_END); ptr2++)
          if (ptr2->m_group == group && ptr1 != ptr2)
          {
            if (ptr2->m_flags & (S_INPUT | S_KEEP))
              if (dsda_InputMatchKey(ptr2->input, ch))
              {
                if (ptr2->m_flags & S_KEEP)
                  return true; // can't have it!

                dsda_InputRemoveKey(ptr2->input, ch);
                search = false;
                break;
              }
          }

      dsda_InputAddKey(s_input, ch);
    }

    M_SelectDone(ptr1);       // phares 4/17/98
    return true;
  }

  return false;
}

static dboolean M_WeaponResponder(int ch, int action, event_t* ev)
{
  // changing an entry
  if (setup_select)
  {
    setup_menu_t *ptr1 = current_setup_menu + set_menu_itemon;
    setup_menu_t *ptr2 = NULL;

    if (action != MENU_ENTER)
    {
      int old_value;

      ch -= '0'; // out of ascii
      if (ch < 1 || ch > 9)
        return true; // ignore

      // see if 'ch' is already assigned elsewhere. if so,
      // you have to swap assignments.
      ptr2 = weap_priority_settings;
      old_value = dsda_IntConfig(ptr1->config_id);
      for (; !(ptr2->m_flags & S_END); ptr2++)
        if (ptr2->m_flags & S_WEAP && ptr1 != ptr2 &&
            dsda_IntConfig(ptr2->config_id) == ch)
        {
          dsda_UpdateIntConfig(ptr2->config_id, old_value, true);
          break;
        }

      dsda_UpdateIntConfig(ptr1->config_id, ch, true);
    }

    M_SelectDone(ptr1);       // phares 4/17/98
    return true;
  }

  return false;
}

static dboolean M_AutoResponder(int ch, int action, event_t* ev)
{
  // changing an entry
  if (setup_select)
  {
    if (action == MENU_DOWN)
    {
      if (++color_palette_y == 16)
        color_palette_y = 0;
      S_StartVoidSound(g_sfx_mnusel);
      return true;
    }

    if (action == MENU_UP)
    {
      if (--color_palette_y < 0)
        color_palette_y = 15;
      S_StartVoidSound(g_sfx_mnusel);
      return true;
    }

    if (action == MENU_LEFT)
    {
      if (--color_palette_x < 0)
        color_palette_x = 15;
      S_StartVoidSound(g_sfx_mnusel);
      return true;
    }

    if (action == MENU_RIGHT)
    {
      if (++color_palette_x == 16)
        color_palette_x = 0;
      S_StartVoidSound(g_sfx_mnusel);
      return true;
    }

    if (action == MENU_ENTER)
    {
      setup_menu_t *ptr1 = current_setup_menu + set_menu_itemon;

      dsda_UpdateIntConfig(ptr1->config_id, color_palette_x + 16 * color_palette_y, true);
      M_SelectDone(ptr1);                         // phares 4/17/98
      colorbox_active = false;
      return true;
    }
  }

  return false;
}

static dboolean M_StringResponder(int ch, int action, event_t* ev)
{
  // changing an entry
  if (setup_select)
  {
    setup_menu_t *ptr1 = current_setup_menu + set_menu_itemon;

    if (ptr1->m_flags & S_STRING) // creating/editing a string?
    {
      if (action == MENU_BACKSPACE) // backspace
      {
        if (entry_index > 0)
        {
          int i;

          entry_index--; // Move cursor back

          // Shift string left from new cursor position
          for (i = entry_index; entry_string_index[i + 1]; ++i)
            entry_string_index[i] = entry_string_index[i + 1];

          entry_string_index[i] = '\0';
        }
        // Basically copy the delete key
        else
        {
          int i;
          for (i = entry_index; entry_string_index[i + 1]; ++i)
            entry_string_index[i] = entry_string_index[i + 1];
          entry_string_index[i] = '\0';
        }
      }
      else if (action == MENU_CLEAR)
      {
        int i;
        if (entry_string_index[entry_index])
        {
          for (i = entry_index; entry_string_index[i]; ++i)
            entry_string_index[i] = entry_string_index[i + 1];
          // cursor does NOT move
        }
      }
      else if (action == MENU_LEFT) // move cursor left
      {
        if (entry_index > 0)
          entry_index--;
      }
      else if (action == MENU_RIGHT) // move cursor right
      {
        if (entry_string_index[entry_index] != 0)
          entry_index++;
      }
      else if ((action == MENU_ENTER) || (action == MENU_ESCAPE))
      {
        dsda_UpdateStringConfig(ptr1->config_id, entry_string_index, true);
        M_SelectDone(ptr1);   // phares 4/17/98
      }

      // Adding a char to the text. Has to be a printable
      // char, and you can't overrun the buffer. If the
      // string gets larger than what the screen can hold,
      // it is dealt with when the string is drawn (above).

      else if ((ch >= 32) && (ch <= 126))
      {
        int len = (int)strlen(entry_string_index);

        // check room for new char
        if (len + 1 < ENTRY_STRING_BFR_SIZE)
        {
          if (shiftdown)
            ch = shiftxform[ch];

          // Move existing chars to the right
          for (int i = len; i >= entry_index; i--)
            entry_string_index[i + 1] = entry_string_index[i];

          // Insert char
          entry_string_index[entry_index++] = ch;
        }
      }

      return true;
    }

    M_SelectDone(ptr1);       // phares 4/17/98
    return true;
  }

  return false;
}

static dboolean M_LevelTableResponder(int ch, int action, event_t* ev)
{
  if (action == MENU_ENTER)
  {
    int skill;
    int map_index;
    map_stats_t *map;
    int table_epsd;
    int table_map;

    if (current_setup_menu == level_table_page[wad_stats_summary_page])
      return true;

    map_index = set_menu_itemon - 1;
    map = &wad_stats.maps[map_index];

    table_epsd = map->episode;
    table_map = map->map;

    dsda_MapToWarp(&table_epsd, &table_map);

    skill = in_game ? gameskill : startskill;

    G_DeferedInitNew(skill, table_epsd, table_map);

    M_LeaveSetupMenu();
    M_ClearMenus();
    S_StartVoidSound(g_sfx_mnucls);

    return true;
  }

  return false;
}

static dboolean M_SetupCommonSelectResponder(int ch, int action, event_t* ev)
{
  setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;
  menu_flags_t flags = ptr1->m_flags;

  if (flags & S_PERC_RANGE)
    flags |= S_PERC;

  // Execute functions
  if (flags & S_FUNC)
  {
    if (action == MENU_ENTER) {
      if (M_ItemDisabled(ptr1))
      {
        S_StartImportantVoidSound(g_sfx_mnuerr);
        return true;
      }
      else if (ptr1->action)
        ptr1->action();

      S_StartImportantVoidSound(g_sfx_mnuact);
      return true;
    }
  }

  // changing an entry
  if (setup_select)
  {
    setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;

    if (action == MENU_ESCAPE) // Exit key = no change
    {
      M_SelectDone(ptr1);                           // phares 4/17/98
      setup_gather = false;   // finished gathering keys, if any
      return true;
    }

    if (flags & S_YESNO) // yes or no setting?
    {
      if (action == MENU_ENTER) {
        dsda_ToggleConfig(ptr1->config_id, true);
      }
      M_SelectDone(ptr1);                           // phares 4/17/98
      return true;
    }

    if (flags & (S_NUM | S_PERC) &&  // number?
       !(flags & S_THERMO)) // skip thermo
    {
      if (setup_gather) { // gathering keys for a value?
        /* killough 10/98: Allow negatives, and use a more
          * friendly input method (e.g. don't clear value early,
          * allow backspace, and return to original value if bad
          * value is entered).
          */
        if (action == MENU_ENTER) {
          if (gather_count) {     // Any input?
            int value;

            gather_buffer[gather_count] = 0;
            value = atoi(gather_buffer);  // Integer value

            dsda_UpdateIntConfig(ptr1->config_id, value, true);
          }
          M_SelectDone(ptr1);     // phares 4/17/98
          setup_gather = false; // finished gathering keys
          return true;
        }

        if (action == MENU_BACKSPACE && gather_count) {
          gather_count--;
          return true;
        }

        if (gather_count >= MAXGATHER)
          return true;

        if (!isdigit((unsigned char) ch) && ch != '-')
          return true; // ignore

        /* killough 10/98: character-based numerical input */
        gather_buffer[gather_count++] = ch;
      }
      return true;
    }

    if (flags & S_CHOICE || flags & S_CRCHOICE) // selection of choices?
    {
      const char** choice_list = M_SetupChoiceList(ptr1);
      if (action == MENU_LEFT) {
        if (M_PrevChoiceExists(ptr1))
        {
          S_StartImportantVoidSound(g_sfx_mnumov);

          if (flags & S_STR)
          {
            int value = M_SetupChoiceValue(ptr1) - 1;

            strncpy(entry_string_index, choice_list[value], ENTRY_STRING_BFR_SIZE - 1);
          }
          else
          {
            choice_value = M_StepThroughChoices(choice_list, choice_value - 1, -1);
          }
        }
      }
      else if (action == MENU_RIGHT) {
        if (M_NextChoiceExists(ptr1))
        {
          S_StartImportantVoidSound(g_sfx_mnumov);

          if (ptr1->m_flags & S_STR)
          {
            int value = M_SetupChoiceValue(ptr1) + 1;

            strncpy(entry_string_index, choice_list[value], ENTRY_STRING_BFR_SIZE - 1);
          }
          else
          {
            choice_value = M_StepThroughChoices(choice_list, choice_value + 1, 1);
          }
        }
      }
      else if (action == MENU_ENTER) {
        if (ptr1->m_flags & S_STR)
        {
          dsda_UpdateStringConfig(ptr1->config_id, entry_string_index, true);
        }
        else if (ptr1->m_flags & S_CRCHOICE)
        {
          dsda_UpdateTextColorConfig(ptr1->config_id, choice_value);
        }
        else
        {
          dsda_UpdateIntConfig(ptr1->config_id, choice_value, true);
        }
        M_SelectDone(ptr1);                           // phares 4/17/98
      }
      return true;
    }

    if (ptr1->m_flags & S_THERMO)
    {
      if (action == MENU_LEFT) {
        if (M_PrevChoiceExists(ptr1)) {
          dsda_UpdateIntConfig(ptr1->config_id, M_PrevThermoValue(ptr1), true);
          S_StartImportantVoidSound(g_sfx_mnusli);
        }
      }
      else if (action == MENU_RIGHT) {
        if (M_NextChoiceExists(ptr1)) {
          dsda_UpdateIntConfig(ptr1->config_id, M_NextThermoValue(ptr1), true);
          S_StartImportantVoidSound(g_sfx_mnusli);
        }
      }
      else if (action == MENU_ENTER) {
        M_SelectDone(ptr1);
      }
      return true;
    }
  }

  if (setup_reset_verify)
    return M_SetupResetVerifyResponder(ch, action, ev);

  return false;
}

static dboolean M_SetupNavigationResponder(int ch, int action, event_t* ev)
{
  setup_menu_t* ptr1 = current_setup_menu + set_menu_itemon;
  setup_menu_t* ptr2 = NULL;
  menu_flags_t flags = ptr1->m_flags;

  if (flags & S_PERC_RANGE)
    flags |= S_PERC;

  if (action == MENU_DOWN)
  {
    if (ptr1->m_flags & S_NOSELECT)
      return true;

    ptr1->m_flags &= ~S_HILITE;     // phares 4/17/98
    do
      if (ptr1->m_flags & S_END)
      {
        set_menu_itemon = 0;
        ptr1 = current_setup_menu;
      }
      else
      {
        set_menu_itemon++;
        ptr1++;
      }
    while (ptr1->m_flags & S_SKIP);
    M_SelectDone(ptr1);         // phares 4/17/98
    return true;
  }

  if (action == MENU_UP)
  {
    if (ptr1->m_flags & S_NOSELECT)
      return true;

    ptr1->m_flags &= ~S_HILITE;     // phares 4/17/98
    do
    {
      if (set_menu_itemon == 0)
        do
          set_menu_itemon++;
        while(!((current_setup_menu + set_menu_itemon)->m_flags & S_END));
      set_menu_itemon--;
    }
    while((current_setup_menu + set_menu_itemon)->m_flags & S_SKIP);
    M_SelectDone(current_setup_menu + set_menu_itemon);         // phares 4/17/98
    return true;
  }

  if (action == MENU_CLEAR)
  {
    if (flags & S_INPUT)
    {
      if (flags & S_NOCLEAR)
      {
        S_StartImportantVoidSound(g_sfx_mnuerr);
      }
      else
      {
        dsda_InputReset(ptr1->input);
        S_StartVoidSound(g_sfx_mnusel);
      }
    }

    return true;
  }

  if (action == MENU_RESET)
  {
    if (M_ItemDisabled(ptr1))
    {
      S_StartImportantVoidSound(g_sfx_mnuerr);
      return true;
    }

    if (M_SetupItemCanReset(ptr1))
      M_StartSetupResetVerify(ptr1);
    else
      S_StartImportantVoidSound(g_sfx_mnuerr);

    return true;
  }

  if (action == MENU_ENTER)
  {
    if (M_ItemDisabled(ptr1))
    {
      S_StartImportantVoidSound(g_sfx_mnuerr);
      return true;
    }

    // You've selected an item to change. Highlight it, post a new
    // message about what to do, and get ready to process the
    // change.
    //
    // killough 10/98: use friendlier char-based input buffer

    if (flags & (S_NUM | S_PERC) &&  // number?
       !(flags & S_THERMO)) // skip thermo
    {
      setup_gather = true;
      gather_count = 0;
    }
    else if (flags & S_COLOR)
    {
      int color = dsda_IntConfig(ptr1->config_id);

      if (color < 0 || color > 255) // range check the value
        color = 0;        // 'no show' if invalid

      color_palette_x = color & 15;
      color_palette_y = color >> 4;
      colorbox_active = true;
    }
    else if (flags & S_STRING)
    {
      strncpy(entry_string_index, dsda_StringConfig(ptr1->config_id),
              ENTRY_STRING_BFR_SIZE - 1);

      entry_index = 0; // current cursor position in entry_string_index
    }
    else if (flags & S_CHOICE || flags & S_CRCHOICE)
    {
      if (flags & S_STR)
      {
        strncpy(entry_string_index, M_ChoiceStringConfig(ptr1),
                ENTRY_STRING_BFR_SIZE - 1);
      }
      else if (flags & S_CRCHOICE)
      {
        choice_value = dsda_TextColorConfig(ptr1->config_id);
      }
      else
      {
        choice_value = dsda_IntConfig(ptr1->config_id);
      }
    }

    ptr1->m_flags |= S_SELECT;
    setup_select = true;
    S_StartVoidSound(g_sfx_mnusel);
    return true;
  }

  if ((action == MENU_ESCAPE) || (action == MENU_BACKSPACE))
  {
    if (action == MENU_ESCAPE) // Clear all menus
    {
      M_LeaveSetupMenu();
      M_ClearMenus();
    }
    else // MENU_BACKSPACE = return to Setup Menu
    {
      if (currentMenu->prevMenu)
      {
        if (setup_active_secondary)
          M_BackSecondary();
        else
          M_Back();
      }
    }
    ptr1->m_flags &= ~(S_HILITE|S_SELECT);// phares 4/19/98
    S_StartImportantVoidSound(g_sfx_mnucls);
    return true;
  }

  // Some setup screens may have multiple screens.
  // When there are multiple screens, m_prev and m_next items need to
  // be placed on the appropriate screen tables so the user can
  // move among the screens using the left and right arrow keys.
  // The m_var1 field contains a pointer to the appropriate screen
  // to move to.

  if (action == MENU_LEFT)
  {
    ptr2 = ptr1;
    do
    {
      ptr2++;
      if (ptr2->m_flags & S_PREV)
      {
        ptr1->m_flags &= ~S_HILITE;
        M_SetSetupMenuItemOn(set_menu_itemon);
        M_UpdateSetupMenu(ptr2->menu);
        previous_page = current_page;
        current_page--;
        M_SaveSetupPage(current_setup_menu, current_page);
        S_StartImportantVoidSound(g_sfx_mnumov);  // killough 10/98
        return true;
      }
    }
    while (!(ptr2->m_flags & S_END));
  }

  if (action == MENU_RIGHT)
  {
    ptr2 = ptr1;
    do
    {
      ptr2++;
      if (ptr2->m_flags & S_NEXT)
      {
        ptr1->m_flags &= ~S_HILITE;
        M_SetSetupMenuItemOn(set_menu_itemon);
        M_UpdateSetupMenu(ptr2->menu);
        previous_page = current_page;
        current_page++;
        M_SaveSetupPage(current_setup_menu, current_page);
        S_StartImportantVoidSound(g_sfx_mnumov);  // killough 10/98
        return true;
      }
    }
    while (!(ptr2->m_flags & S_END));
  }

  return false;
}

static dboolean M_SetupResponder(int ch, int action, event_t* ev)
{
  if (set_keybnd_active && setup_select && ev->type == ev_mouse)
    if (M_KeyBndResponder(ch, action, ev))
      return true;

  if (M_SetupCommonSelectResponder(ch, action, ev))
    return true;

  if (set_keybnd_active) // on a key binding setup screen
    if (M_KeyBndResponder(ch, action, ev))
      return true;

  if (set_weapon_active) // on the weapons setup screen
    if (M_WeaponResponder(ch, action, ev))
      return true;

  if (set_auto_active) // on the automap setup screen
    if (M_AutoResponder(ch, action, ev))
      return true;

  if (level_table_active)
    if (M_LevelTableResponder(ch, action, ev))
      return true;

  // killough 10/98: consolidate handling into one place:
  if (M_StringResponder(ch, action, ev))
    return true;

  // Not changing any items on the Setup screens. See if we're
  // navigating the Setup menus or selecting an item to change.
  if (M_SetupNavigationResponder(ch, action, ev))
    return true;

  return false;
}

static dboolean M_InactiveMenuResponder(int ch, int action, event_t* ev)
{
  if (dsda_InputActivated(dsda_input_help))                                         // phares
  {
    menu_t* F1_menu = raven ? &InfoDef1 : &ReadDef1;
    M_StartControlPanel ();
    M_ChangeMenu(F1_menu, mnact_nochange);

    itemOn = 0;
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  if (dsda_InputActivated(dsda_input_savegame))
  {
    M_StartControlPanel();
    S_StartImportantVoidSound(g_sfx_mnuopn);
    M_SaveGame(0);
    return true;
  }

  if (dsda_InputActivated(dsda_input_loadgame))
  {
    M_StartControlPanel();
    S_StartImportantVoidSound(g_sfx_mnuopn);
    M_LoadGame(0);
    return true;
  }

  if (dsda_InputActivated(dsda_input_level_table))
  {
    M_StartControlPanel();
    S_StartImportantVoidSound(g_sfx_mnuopn);
    M_LevelTable(0);
    return true;
  }

  if (dsda_InputActivated(dsda_input_soundvolume))
  {
    M_StartControlPanel ();
    M_ChangeMenu(&SoundDef, mnact_nochange);
    itemOn = sfx_vol;
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  if (dsda_InputActivated(dsda_input_quicksave))
  {
    if (dsda_PlayQuicksaveSFX())
      S_StartImportantVoidSound(g_sfx_mnuopn);
    M_QuickSave();
    return true;
  }

  if (dsda_InputActivated(dsda_input_endgame))
  {
    S_StartImportantVoidSound(g_sfx_mnuopn);
    M_EndGame(0);
    return true;
  }

  if (dsda_InputActivated(dsda_input_quickload))
  {
    if (dsda_PlayQuicksaveSFX())
      S_StartImportantVoidSound(g_sfx_mnuopn);
    M_QuickLoad();
    return true;
  }

  if (dsda_InputActivated(dsda_input_quit))
  {
    if (!dsda_SkipQuitPrompt())
      S_StartImportantVoidSound(g_sfx_mnuopn);
    M_QuitDOOM(0);
    return true;
  }

  // Toggle gamma
  if (dsda_InputActivated(dsda_input_gamma))
  {
    //e6y
    dsda_CycleConfig(dsda_config_usegamma, true);
    dsda_AddMessage(usegamma == 0 ? s_GAMMALVL0 :
                    usegamma == 1 ? s_GAMMALVL1 :
                    usegamma == 2 ? s_GAMMALVL2 :
                    usegamma == 3 ? s_GAMMALVL3 :
                    s_GAMMALVL4);
    return true;
  }

  // Toggle extra brightness
  if (dsda_InputActivated(dsda_input_extra_brightness) && !dsda_StrictMode())
  {
    int extra_brightness = dsda_CycleConfig(dsda_config_extra_level_brightness, true);
    dsda_AddMessage(extra_brightness == 0 ? "Extra Brightness Off" :
                    extra_brightness == 1 ? "Extra Brightness Level 1" :
                    extra_brightness == 2 ? "Extra Brightness Level 2" :
                    extra_brightness == 3 ? "Extra Brightness Level 3" :
                    "Extra Brightness Level 4");
    return true;
  }

  if (dsda_InputActivated(dsda_input_cycle_profile))
  {
    int value = dsda_CycleConfig(dsda_config_input_profile, true);
    doom_printf("Input Profile %d", value);
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  if (dsda_InputActivated(dsda_input_cycle_palette))
  {
    dsda_CyclePlayPal();
    doom_printf("Palette %s", dsda_PlayPalData(playpal_index)->lump_name);
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  if (dsda_InputActivated(dsda_input_cycle_exhud_stats))
  {
    dsda_CycleConfig(dsda_config_exhud_stats_format, true);
    doom_printf("ExHud Stats Format: %s", stat_format_list[dsda_IntConfig(dsda_config_exhud_stats_format)]);
    return true;
  }

  if (dsda_InputActivated(dsda_input_cycle_map_stats))
  {
    dsda_CycleConfig(dsda_config_automap_stats_format, true);
    doom_printf("Map Stats Format: %s", automap_stat_format_list[dsda_IntConfig(dsda_config_automap_stats_format)]);
    return true;
  }

  //e6y
  if (dsda_InputActivated(dsda_input_speed_default) && !dsda_StrictMode())
  {
    int value = StepwiseSum(dsda_GameSpeed(), 0, 3, 10000, 100);
    dsda_UpdateGameSpeed(value);
    doom_printf("Game Speed %d", value);
    // Don't eat the keypress in this case.
    // return true;
  }

  if (dsda_InputActivated(dsda_input_speed_up) && !dsda_StrictMode())
  {
    int value = StepwiseSum(dsda_GameSpeed(), 1, 3, 10000, 100);
    dsda_UpdateGameSpeed(value);
    doom_printf("Game Speed %d", value);
    // Don't eat the keypress in this case.
    // return true;
  }

  if (dsda_InputActivated(dsda_input_speed_down) && !dsda_StrictMode())
  {
    int value = StepwiseSum(dsda_GameSpeed(), -1, 3, 10000, 100);
    dsda_UpdateGameSpeed(value);
    doom_printf("Game Speed %d", value);
    // Don't eat the keypress in this case.
    // return true;
  }

  // Walkcamera mode on the main menu demo?
  if (!in_game && walkcamera.type != walkcamera_off &&
      dsda_InputActivated(dsda_input_fire))
  {
    return false;
  }

  // Pop-up Main menu?
  if (ch == KEYD_ESCAPE || action == MENU_ESCAPE ||
      (!in_game && (ch == KEYD_ENTER || ch == KEYD_SPACEBAR || ch == KEYD_KEYPADENTER ||
       (ev->type != ev_mouse &&                          // Ignore mouse inputs
        (dsda_InputActivated(dsda_input_fire) ||
         dsda_InputActivated(dsda_input_use) ||
         dsda_InputActivated(dsda_input_menu_enter)))))) // phares
  {
    M_StartControlPanel();
    S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  if (dsda_InputActivated(dsda_input_console))
  {
    if (dsda_OpenConsole())
      S_StartImportantVoidSound(g_sfx_mnuopn);
    return true;
  }

  {
    int i;

    for (i = 0; i < CONSOLE_SCRIPT_COUNT; ++i)
      if (dsda_InputActivated(dsda_input_script_0 + i)) {
        dsda_ExecuteConsoleScript(i);

        return true;
      }
  }

  if (dsda_InputActivated(dsda_input_zoomout))
  {
    if (automap_full)
      return false;
    M_SizeDisplay(0);
    S_StartImportantVoidSound(g_sfx_mnusli);
    return true;
  }

  if (dsda_InputActivated(dsda_input_zoomin))
  {                                   // jff 2/23/98
    if (automap_full)                 // allow
      return false;                   // key_hud==key_zoomin
    M_SizeDisplay(1);                                             //  ^
    S_StartImportantVoidSound(g_sfx_mnusli);         //  |
    return true;                                                  // phares
  }

  if (dsda_InputActivated(dsda_input_cycle_hud))
  {
    if (R_FullView())
      dsda_CycleFullHud();
    return true;
  }

  if (dsda_InputActivated(dsda_input_nextlevel))
  {
    if (userplayback && !dsda_SkipMode())
    {
      dsda_SkipToNextMap();
      return true;
    }
    else
    {
      if (G_GotoNextLevel())
        return true;
    }
  }

  if (dsda_InputActivated(dsda_input_prevlevel))
  {
    if (G_GotoPrevLevel())
        return true;
  }

  if (dsda_InputActivated(dsda_input_restart))
  {
    if (G_ReloadLevel())
      return true;
  }

  if (dsda_InputActivated(dsda_input_demo_endlevel))
  {
    if (userplayback && !dsda_SkipMode())
    {
      dsda_SkipToEndOfMap();
      return true;
    }
  }

  if (dsda_InputActivated(dsda_input_demo_skip))
  {
    if (userplayback)
    {
      dsda_ToggleSkipMode();
      return true;
    }
  }

  if (dsda_InputActivated(dsda_input_store_quick_key_frame))
  {
    if (
      gamestate == GS_LEVEL &&
      gameaction == ga_nothing &&
      !dsda_StrictMode()
    ) dsda_StoreQuickKeyFrame();
    return true;
  }

  if (dsda_InputActivated(dsda_input_restore_quick_key_frame))
  {
    if (!dsda_StrictMode()) dsda_RestoreQuickKeyFrame();
    return true;
  }

  if (dsda_InputActivated(dsda_input_rewind))
  {
    if (!dsda_StrictMode()) dsda_RewindAutoKeyFrame();
    return true;
  }

  if (dsda_InputActivated(dsda_input_walkcamera))
  {
    if (demoplayback && gamestate == GS_LEVEL)
    {
      walkcamera.type = (walkcamera.type + 1) % walkcamera_mode_count;

      if (walkcamera.type == walkcamera_player)
        P_SyncWalkcam(true, true);
      else if (walkcamera.type == walkcamera_walk)
        P_SyncWalkcam(true, false);
      // walkcamera_free inherits position from walkcamera_walk

      R_ResetViewInterpolation ();
      M_ChangeApplyPalette();
      if (walkcamera.type == walkcamera_off)
        R_SmoothPlaying_Reset(NULL);
      // Don't eat the keypress in this case.
      // return true;
    }
  }

  if (dsda_InputActivated(nyan_input_freecamera))
  {
    if (casual_play && gamestate == GS_LEVEL)
    {
      P_ToggleFreecam();
      doom_printf("Free Camera %s", casual_freecamera ? "On" : "Off");
      return true;
    }
  }

  if (dsda_InputActivated(dsda_input_showalive) && !dsda_StrictMode())
  {
    if (V_IsOpenGLMode())
    {
      const char* const show_alive_message[3] = { "off", "(mode 1) on", "(mode 2) on" };
      int show_alive = dsda_CycleConfig(dsda_config_show_alive_monsters, false);

      if (show_alive >= 0 && show_alive < 3)
        doom_printf("Show Alive Monsters %s", show_alive_message[show_alive]);
    }
    else
    {
      dsda_UpdateIntConfig(dsda_config_show_alive_monsters,0,false);
      doom_printf("Action Only Supported in OpenGL");
    }
  }

  M_HandleToggles();

  if (dsda_InputActivated(dsda_input_hud))   // heads-up mode
  {
    if (automap_full)                // jff 2/22/98
      return false;                  // HUD mode control
    M_SizeDisplay(2);
    return true;
  }

  return false;
}

static dboolean M_MainNavigationResponder(int ch, int action, event_t* ev)
{
  if (action == MENU_DOWN)                             // phares 3/7/98
  {
    do
    {
      if (itemOn + 1 > currentMenu->numitems - 1)
        itemOn = 0;
      else
        itemOn++;
      S_StartImportantVoidSound(g_sfx_mnumov);
    }
    while(currentMenu->menuitems[itemOn].status == M_ITEM_SKIP);
    return true;
  }

  if (action == MENU_UP)                               // phares 3/7/98
  {
    do
    {
      if (!itemOn)
        itemOn = currentMenu->numitems - 1;
      else
        itemOn--;
      S_StartImportantVoidSound(g_sfx_mnumov);
    }
    while(currentMenu->menuitems[itemOn].status == M_ITEM_SKIP);
    return true;
  }

  if (action == MENU_LEFT)                             // phares 3/7/98
  {
    if (currentMenu->menuitems[itemOn].routine &&
        currentMenu->menuitems[itemOn].status == M_ITEM_THERMO)
    {
      S_StartVoidSound(g_sfx_mnusli);
      currentMenu->menuitems[itemOn].routine(0);
    }
    return true;
  }

  if (action == MENU_RIGHT)                            // phares 3/7/98
  {
    if (currentMenu->menuitems[itemOn].routine &&
        currentMenu->menuitems[itemOn].status == M_ITEM_THERMO)
    {
      S_StartVoidSound(g_sfx_mnusli);
      currentMenu->menuitems[itemOn].routine(1);
    }
    return true;
  }

  if (action == MENU_ENTER)                            // phares 3/7/98
  {
    if (currentMenu->menuitems[itemOn].routine &&
        currentMenu->menuitems[itemOn].status)
    {
      currentMenu->lastOn = itemOn;
      if (currentMenu->menuitems[itemOn].status == M_ITEM_THERMO)
      {
        currentMenu->menuitems[itemOn].routine(1);   // right arrow
        S_StartVoidSound(g_sfx_mnusli);
      }
      else
      {
        currentMenu->menuitems[itemOn].routine(itemOn);

        // For the quicksave disabled slots, play oof sound
        if (currentMenu == &SaveDef && current_page == 0)
          S_StartImportantVoidSound(g_sfx_mnuerr);
        else
          S_StartImportantVoidSound(g_sfx_mnuact);
      }
    }
    //jff 3/24/98 remember last skill selected
    // killough 10/98 moved to skill-specific functions
    return true;
  }

  if (action == MENU_ESCAPE)                           // phares 3/7/98
  {
    currentMenu->lastOn = itemOn;
    M_ClearMenus ();
    S_StartImportantVoidSound(g_sfx_mnubak);
    return true;
  }

  if (action == MENU_BACKSPACE)                        // phares 3/7/98
  {
    currentMenu->lastOn = itemOn;

    // phares 3/30/98:
    // add checks to see if you're in the extended help screens
    // if so, stay with the same menu definition, but bump the
    // index back one. if the index bumps back far enough ( == 0)
    // then you can return to the Read_Thisn menu definitions

    if (currentMenu->prevMenu)
    {
      if (currentMenu == &ExtHelpDef)
      {
        if (--extended_help_index == 0)
        {
          M_ChangeMenu(currentMenu->prevMenu, mnact_nochange);
          extended_help_index = 1; // reset
        }
      }
      else
        M_ChangeMenu(currentMenu->prevMenu, mnact_nochange);
      itemOn = currentMenu->lastOn;
      S_StartImportantVoidSound(g_sfx_mnubak);
    }
    else
    {
      M_ClearMenus();
      S_StartImportantVoidSound(g_sfx_mnubak);
    }
    return true;
  }
  else
  {
    int i;

    for (i = itemOn + 1; i < currentMenu->numitems; i++)
      if (ch && currentMenu->menuitems[i].alphaKey == ch)
      {
        itemOn = i;
        S_StartImportantVoidSound(g_sfx_mnumov);
        return true;
      }

    for (i = 0; i <= itemOn; i++)
      if (ch && currentMenu->menuitems[i].alphaKey == ch)
      {
        itemOn = i;
        S_StartImportantVoidSound(g_sfx_mnumov);
        return true;
      }
  }

  return false;
}

static dboolean M_ConsoleResponder(int ch, int action, event_t* ev)
{
  if (ev->type == ev_text)
  {
    dsda_UpdateConsoleText(ev->text);
    return true;
  }
  else if (action != MENU_NULL)
  {
    dsda_UpdateConsole(action);
    return true;
  }
  else if (ch != MENU_NULL)
    return true;

  return false;
}

static dboolean M_SaveResponder(int ch, int action, event_t* ev)
{
  if (delete_verify) // [FG] delete a savegame
  {
    switch (M_EventToConfirmation(ch, action, ev))
    {
      case confirmation_yes:
        M_DeleteSaveGame(itemOn + current_page * g_menu_save_page_size);
        S_StartVoidSound(g_sfx_mnusel);
        delete_verify = false;
        break;
      case confirmation_no:
        S_StartVoidSound(g_sfx_mnusel);
        delete_verify = false;
        break;
      case confirmation_null:
        break;
    }

    return true;
  }

  if (saveStringEnter && (ch != MENU_NULL || action != MENU_NULL))
  {
    if (ch == KEYD_BACKSPACE || action == MENU_BACKSPACE)
    {
      if (saveCharIndex > 0)
      {
        if (!strcmp(savegamestrings[saveSlot], dsda_MapLumpName(gameepisode, gamemap)))
        {
          saveCharIndex = 0;
        }
        else
        {
          saveCharIndex--;
        }
        savegamestrings[saveSlot][saveCharIndex] = 0;
      }
    }
    else if (action == MENU_ESCAPE)                    // phares 3/7/98
    {
      saveStringEnter = 0;
      strcpy(&savegamestrings[saveSlot][0],saveOldString);
    }
    else if (action == MENU_ENTER)                     // phares 3/7/98
    {
      if (ev && ev->type == ev_mouse &&
          currentMenu == &SaveDef &&
          itemOn != saveSlot)
        return true;

      saveStringEnter = 0;
      if (savegamestrings[saveSlot][0])
        M_DoSave(saveSlot);
    }
    else if (ch > 0)
    {
      if (ch >= 32 && ch <= 127 &&
          saveCharIndex < SAVESTRINGSIZE-1 &&
          M_StringWidth(savegamestrings[saveSlot]) < (SAVESTRINGSIZE-2)*8)
      {
        if (!raven && shiftdown)
          ch = shiftxform[ch];
        else
          ch = toupper(ch);

        savegamestrings[saveSlot][saveCharIndex++] = ch;
        savegamestrings[saveSlot][saveCharIndex] = 0;
      }
    }

    return true;
  }
  else if (!saveStringEnter)
  {
    int diff = 0;

    if (action == MENU_ENTER)
    {
      if (currentMenu->menuitems[itemOn].routine &&
          currentMenu->menuitems[itemOn].status)
      {
        currentMenu->lastOn = itemOn;
        currentMenu->menuitems[itemOn].routine(itemOn);

        if (currentMenu == &SaveDef && current_page == 0)
          S_StartImportantVoidSound(g_sfx_mnuerr);
        else
          S_StartImportantVoidSound(g_sfx_mnuact);
      }
      else
      {
        S_StartImportantVoidSound(g_sfx_mnuerr);
      }

      return true;
    }

    if (action == MENU_LEFT)
      diff = -1;
    else if (action == MENU_RIGHT)
      diff = 1;

    if (diff)
    {
      S_StartImportantVoidSound(g_sfx_mnumov);

      current_page += diff;
      if (current_page < 0)
        current_page = save_page_limit - 1;
      else if (current_page >= save_page_limit)
        current_page = 0;

      M_ReadSaveStrings();
    }
  }

  if (action == MENU_CLEAR) // [FG] delete a savegame
  {
    if (LoadMenue[itemOn].status)
    {
      S_StartVoidSound(g_sfx_mnusel);
      currentMenu->lastOn = itemOn;
      delete_verify = true;
      return true;
    }
    else
    {
      S_StartImportantVoidSound(g_sfx_mnuerr);
    }
  }

  return false;
}

static dboolean M_MessageResponder(int ch, int action, event_t* ev)
{
  dboolean confirmation = false;

  if (messageNeedsInput)
  { // phares
    confirmation = M_EventToConfirmation(ch, action, ev);
    if (confirmation == confirmation_null)
      return true;
  }

  M_ChangeMenu(NULL, messageLastMenuActive);
  messageToPrint = 0;
  if (messageRoutine)
    messageRoutine(confirmation);

  M_ChangeMenu(NULL, mnact_inactive);
  S_StartImportantVoidSound(g_sfx_mnucls);
  return true;
}

static int M_EventToCharacter(event_t* ev)
{
  if (ev->type == ev_joystick)
  {
    if (ev->data1.i)
    {
      static int wait;

      if (wait < dsda_GetTick())
      {
        wait = dsda_GetTick() + 5;

        return 0; // lets the input reach the binding responder
      }
    }
  }
  else if (ev->type == ev_mouse)
  {
    if (ev->data1.i)
    {
      static int wait;

      if (wait < dsda_GetTick())
      {
        wait = dsda_GetTick() + 5;

        return 0; // lets the input reach the binding responder
      }
    }
  }
  else if (ev->type == ev_keydown)
  {
    if (ev->data1.i == KEYD_RSHIFT) // phares 4/11/98
      shiftdown = true;

    return ev->data1.i;
  }
  else if (ev->type == ev_keyup)
  {
    if (ev->data1.i == KEYD_RSHIFT) // phares 4/11/98
      shiftdown = false;
  }

  return MENU_NULL;
}

#define MENU_ANALOG_THRESHOLD 0.7f

static int M_AnalogMenuAction(event_t* ev)
{
  static int wait;
  int action;
  float x, y;

  if (ev->type != ev_menu_analog)
    return MENU_NULL;

  x = ev->data1.f;
  y = ev->data2.f;

  x = CLAMP(x, -1.0f, 1.0f);
  y = CLAMP(y, -1.0f, 1.0f);

  if (x * x > y * y)
  {
    if (x < -MENU_ANALOG_THRESHOLD)
      action = MENU_LEFT;
    else if (x > MENU_ANALOG_THRESHOLD)
      action = MENU_RIGHT;
    else
      return MENU_NULL;
  }
  else
  {
    if (y > MENU_ANALOG_THRESHOLD)
      action = MENU_UP;
    else if (y < -MENU_ANALOG_THRESHOLD)
      action = MENU_DOWN;
    else
      return MENU_NULL;
  }

  if (wait >= dsda_GetTick())
    return MENU_NULL;

  wait = dsda_GetTick() + 5;

  return action;
}

static int M_CurrentAction(event_t* ev)
{
  int analog_action = M_AnalogMenuAction(ev);

  if (dsda_InputActivated(dsda_input_menu_left) || analog_action == MENU_LEFT)
  {
    return MENU_LEFT;
  }
  else if (dsda_InputActivated(dsda_input_menu_right) || analog_action == MENU_RIGHT)
  {
    return MENU_RIGHT;
  }
  else if (dsda_InputActivated(dsda_input_menu_up) || analog_action == MENU_UP)
  {
    return MENU_UP;
  }
  else if (dsda_InputActivated(dsda_input_menu_down) || analog_action == MENU_DOWN)
  {
    return MENU_DOWN;
  }
  else if (dsda_InputActivated(dsda_input_menu_backspace))
  {
    return MENU_BACKSPACE;
  }
  else if (dsda_InputActivated(dsda_input_menu_enter))
  {
    return MENU_ENTER;
  }
  else if (dsda_InputActivated(dsda_input_menu_escape))
  {
    return MENU_ESCAPE;
  }
  else if (dsda_InputActivated(dsda_input_menu_clear))
  {
    return MENU_CLEAR;
  }
  else if (dsda_InputActivated(dsda_input_menu_reset))
  {
    return MENU_RESET;
  }

  return MENU_NULL;
}

#include "m_mouse.inl"

dboolean M_Responder(event_t* ev) {
  int ch, action;

  ch = M_EventToCharacter(ev);
  action = M_CurrentAction(ev);

  if (M_ConsoleOpen() && action != MENU_ESCAPE)
    if (M_ConsoleResponder(ch, action, ev))
      return true;

  if (M_MouseResponder(ev))
    return true;

  if (ch != MENU_NULL || action != MENU_NULL)
  {
    if (setup_active)
      menu_mouse_setup_scroll = KEYBOARD_NAV;

    M_MouseMotionReset();
    M_MouseClearMainHover();
    M_MouseClearTabHover();
  }

  if (currentMenu == &LoadDef || currentMenu == &SaveDef)
    if (M_SaveResponder(ch, action, ev))
      return true;

  if (messageToPrint && ch != MENU_NULL)
    if (M_MessageResponder(ch, action, ev))
      return true;

  // killough 2/22/98: add support for screenshot key:
  // Don't eat the keypress in this case. See sf bug #1843280.
  if (dsda_InputActivated(dsda_input_screenshot))
    I_QueueScreenshot();

  if (!menuactive)
  {
    if (M_InactiveMenuResponder(ch, action, ev))
      return true;

    return false;
  }

  if (ch == MENU_NULL && action == MENU_NULL)
    return false; // we can't use the event here

  if (setup_active)
    if (M_SetupResponder(ch, action, ev))
      return true;

  // From here on, these navigation keys are used on the BIG FONT menus
  // like the Main Menu.
  if (M_MainNavigationResponder(ch, action, ev))
    return true;

  return false;
}

//
// End of M_Responder
//
/////////////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////////////
//
// General Routines
//
// This displays the Main menu and gets the menu screens rolling.
// Plus a variety of routines that control the Big Font menu display.
// Plus some initialization for game-dependant situations.

static menuitem_t CustomSkillMenu[] = {
  { M_ITEM_ACTION, "M_CSTSKL", M_SkillBuilder, 'c', "Custom Skill...", 0, MENUF_OPTLUMP },
};

static void M_InitializeSkillMenu(void)
{
  extern skill_info_t *skill_infos;
  int i;

  // if skill has more than 7 items, remove custom skill space
  int cskill_space      = num_og_skills < 7 && !raven; // looks bad in raven
  int cskill_space_num  = customskill ? cskill_space ? 2 : 1 : 0;
  int skill_list        = num_og_skills + cskill_space_num;

  SkillDef.lastOn = dsda_IntConfig(dsda_config_default_skill) - 1;

  SkillDef.numitems = skill_list;
  SkillDef.menuitems = Z_Calloc(skill_list, sizeof(*SkillDef.menuitems));

  for (i = 0; i < num_og_skills; ++i)
  {
    SkillDef.menuitems[i].status = M_ITEM_ACTION;

    if (skill_infos[i].pic_name)
      strncpy(SkillDef.menuitems[i].name, skill_infos[i].pic_name, 8);

    SkillDef.menuitems[i].alttext = skill_infos[i].name;
    SkillDef.menuitems[i].color = skill_infos[i].text_color;

    SkillDef.menuitems[i].routine = M_ChooseSkill;
    SkillDef.menuitems[i].alphaKey = skill_infos[i].key;

    if (skill_infos[i].flags & SI_DEFAULT_SKILL)
      SkillDef.lastOn = i;
  }

  // Add Custom Skill
  if (customskill)
  {
    // Find where Custom Skill is in menu
    int num_cskill = num_og_skills + cskill_space;

    // Add Custom Skill Spacing (if less than 7 items)
    if (cskill_space)
      SkillDef.menuitems[num_skills - 1].status = M_ITEM_SKIP; // Disable selection for space

    // Fill in Custom Skill Info
    SkillDef.menuitems[num_cskill].status = CustomSkillMenu[0].status;

    strcpy(SkillDef.menuitems[num_cskill].name, CustomSkillMenu[0].name);

    SkillDef.menuitems[num_cskill].alttext  = CustomSkillMenu[0].alttext;
    SkillDef.menuitems[num_cskill].routine  = CustomSkillMenu[0].routine;
    SkillDef.menuitems[num_cskill].alphaKey = CustomSkillMenu[0].alphaKey;
    SkillDef.menuitems[num_cskill].flags    = CustomSkillMenu[0].flags;
  }

  if (SkillDef.lastOn >= num_skills)
    SkillDef.lastOn = num_skills - 1;
}

static void M_InitializeEpisodeMenu(void)
{
  int i;

  EpiDef.numitems = (short)num_episodes;
  EpiDef.menuitems = Z_Calloc(num_episodes, sizeof(*EpiDef.menuitems));

  for (i = 0; i < num_episodes; ++i)
  {
    EpiDef.menuitems[i].status = M_ITEM_ACTION;

    if (episodes[i].pic_name)
      strncpy(EpiDef.menuitems[i].name, episodes[i].pic_name, 8);

    EpiDef.menuitems[i].alttext = episodes[i].name;

    EpiDef.menuitems[i].routine = M_Episode;
    EpiDef.menuitems[i].alphaKey = episodes[i].key;
  }

  if (!raven)
  {
    if (EpiDef.numitems <= 4)
    {
      EpiDef.y = 63;
    }
    else
    {
      EpiDef.y = 63 - (EpiDef.numitems - 4) * (LINEHEIGHT / 2);
    }
  }

  if (num_episodes > 1)
    SkillDef.prevMenu = &EpiDef;
  else
    SkillDef.prevMenu = &MainDef;
}

void M_StartControlPanel (void)
{
  // intro might call this repeatedly

  if (menuactive)
    return;

  M_MouseResetButtons();

  DO_ONCE
    M_InitializeSkillMenu();
    M_InitializeEpisodeMenu();
  END_ONCE

  M_ChangeMenu(&MainDef, mnact_float);
  itemOn = currentMenu->lastOn;   // JDC
}

/////////////////////////////////////////////////////////////////////////////
//
// Menu Shaded Overlay Stuff
//
// This displays a dark overlay under certain screens of the menus

static dboolean M_MenuShadeActive(void)
{
  return dsda_menu_background == MENU_BACKGROUND_DARK ||
         dsda_menu_background == MENU_BACKGROUND_DITHER;
}

dboolean M_MenuIsShaded(void)
{
  int full_menu_fade = dsda_IntConfig(nyan_config_full_menu_fade);
  int messages  = (menuactive == mnact_float);
  int skillmenu = (currentMenu == &SkillDef);
  int console   = (currentMenu == &dsda_ConsoleDef);
  int Options   = (setup_active || currentMenu == &OptionsDef);
  int shade_all = full_menu_fade && (Options || messages || skillmenu) && !(console && automap_full);
  return M_MenuShadeActive() && (Options || shade_all);
}

int screenshade = 20;

static void M_GradualShade(void)
{
  const int step = 2;
  static int oldtic = -1;

  // [FG] start a new sequence
  if (gametic - oldtic > FULLSHADE / step)
  {
    screenshade = 0;
  }

  if (screenshade < FULLSHADE && gametic != oldtic)
  {  
    const int sign = ((screenshade - FULLSHADE) < 0) ? 1 : -1;

    screenshade += step*sign;
  
    if ((screenshade*sign > FULLSHADE*sign))
      screenshade = FULLSHADE;
  }

  oldtic = gametic;
}

static void M_ShadeMenuScreen(void)
{
  if (dsda_menu_background == MENU_BACKGROUND_DITHER)
  {
    // Quake style dither overlay
    V_DrawDithered(0, 0, SCREENWIDTH, SCREENHEIGHT);
  }
  else // Dark overlay
  {
    int gradualShade = dsda_IntConfig(nyan_config_gradual_menu_fade);
    int automapShade = automap_overlay == 2 && automap_full;

    // Disables shade when automap overlay or gradual shade is turned off
    if (!gradualShade || automapShade)
      screenshade = FULLSHADE;
    
    // Always run gradual shade for smooth setting change transition
    M_GradualShade();

    V_DrawShaded(0, 0, SCREENWIDTH, SCREENHEIGHT, screenshade);
  }
}

static dboolean M_OptionalLumpMissing(const menuitem_t *item)
{
  // if not optional, return
  if (!(item->flags & MENUF_OPTLUMP))
    return false;

  return item->name[0] && !W_LumpNameExists(item->name);
}

static dboolean M_MenuHasMissingRequiredLumps(const menu_t *menu)
{
  int i;

  if (!menu)
    return false;

  for (i = 0; i < menu->numitems; i++)
  {
    const menuitem_t *item = &menu->menuitems[i];

    if (item->status != M_ITEM_SKIP &&
        !(item->flags & MENUF_OPTLUMP) &&
        (!item->name[0] || !W_LumpNameExists(item->name)))
      return true;
  }

  return false;
}

//
// M_Drawer
// Called after the view has been rendered,
// but before it has been blitted.
//
// killough 9/29/98: Significantly reformatted source
//

void M_Drawer (void)
{
  V_BeginUIDraw();

  inhelpscreens = false;

  V_BeginMenuDraw();
  if (M_MenuIsShaded())
    M_ShadeMenuScreen();
  V_EndMenuDraw();

  // Horiz. & Vertically center string and print it.
  // killough 9/29/98: simplified code, removed 40-character width limit
  if (messageToPrint)
  {
    char* ms;
    char* p;
    int y;

    if (raven)
    {
      MN_DrawMessage(messageString);
      V_EndUIDraw();
      return;
    }

    /* cph - Z_Strdup string to writable memory */
    ms = Z_Strdup(messageString);
    p = ms;

    y = 100 - M_StringHeight(messageString)/2;
    while (*p)
    {
      char *string = p, c;
      while ((c = *p) && *p != '\n')
        p++;
      *p = 0;
      M_WriteText(160 - M_StringWidth(string)/2, y, string, CR_DEFAULT);
      y += menu_font->line_height;
      if ((*p = c))
        p++;
    }
    Z_Free(ms);
  }
  else if (menuactive)
  {
    int x, y, max, i;
    dboolean lumps_missing;

    M_ChangeMenu(NULL, mnact_float);

    if (currentMenu->routine)
      currentMenu->routine();     // call Draw routine

    if (raven)
    {
      MN_Drawer();
      V_EndUIDraw();
      return;
    }

    // DRAW MENU

    x = currentMenu->x;
    y = currentMenu->y;
    max = currentMenu->numitems;
    lumps_missing = M_MenuHasMissingRequiredLumps(currentMenu);

    for (i = 0; i < max; i++)
    {
      const menuitem_t *item = &currentMenu->menuitems[i];
      int color = M_HighlightColor(M_MenuItemHighlighted(i), item->color);
      int flags = VPT_STRETCH | M_AddColorFlag(color);

      if (!lumps_missing && item->name[0] && !M_OptionalLumpMissing(item))
        V_DrawMenuNamePatch(x, y, item->name, color, flags);

      else if (item->alttext)
        M_WriteText(x, y + 8 - (M_StringHeight(item->alttext) / 2),
                    item->alttext, color);

      y += LINEHEIGHT;
    }

    // DRAW SKULL
    if (max > 0)
    {
        int skullani = N_CheckAnimate(mskull1) && animateLumps;
        int ix = x + SKULLXOFF;
        int iy = currentMenu->y - 5 + itemOn * LINEHEIGHT;

        // CPhipps - patch drawing updated
        if (skullani)
            V_DrawMenuNamePatchAnimate(ix, iy, mskull1, CR_DEFAULT, VPT_STRETCH);
        else
            V_DrawMenuNamePatch(ix, iy, skullName[whichSkull], CR_DEFAULT, VPT_STRETCH);
    }
  }

  V_EndUIDraw();
}

void M_ChangeMenu(menu_t *menudef, menuactive_t mnact)
{
  if (menudef && menudef != currentMenu)
  {
    M_MouseClearMainHover();
    M_MouseClearTabHover();
  }

  if (menudef)
    currentMenu = menudef;

  if (mnact != mnact_nochange)
    menuactive = mnact;

  if (mnact == mnact_inactive)
  {
    M_MouseClearMainHover();
    M_MouseClearTabHover();
    M_MouseResetButtons();
  }

  if (mnact > mnact_inactive && gamestate == GS_LEVEL)
    dsda_TrackFeature(uf_menu);

  if (SDL_TextInputActive(sdl_window)) {
    if (!(currentMenu && currentMenu->flags & MENUF_TEXTINPUT))
      SDL_StopTextInput(sdl_window);
  }
  else if (currentMenu && currentMenu->flags & MENUF_TEXTINPUT)
    SDL_StartTextInput(sdl_window);
}

//
// M_ClearMenus
//
// Called when leaving the menu screens for the real world

void M_ClearMenus (void)
{
  M_ChangeMenu(&MainDef, mnact_inactive);
  ST_Refresh();
}

//
// M_SetupNextMenu
//
void M_SetupNextMenu(menu_t *menudef)
{
  M_ChangeMenu(menudef, mnact_nochange);
  itemOn = currentMenu->lastOn;
  ST_Refresh();

  current_page = 0;
  previous_page = 0;
  M_MouseClearTabHover();
}

/////////////////////////////
//
// M_Ticker
//
void M_Ticker (void)
{
  // The skull counter is also used for non-skull pointers
  if (--skullAnimCounter <= 0)
  {
    whichSkull ^= 1;
    skullAnimCounter = 8;
  }

  // Nyan Animate Lump counter
  AnimateTicker();

  if (raven) RETURN(MN_Ticker());
}

/////////////////////////////
//
// Message Routines
//

static void M_StartMessage (const char* string,void* routine,dboolean input)
{
  messageLastMenuActive = menuactive;
  messageToPrint = 1;
  messageString = string;
  messageRoutine = routine;
  messageNeedsInput = input;
  M_ChangeMenu(NULL, mnact_float);
  return;
}

static void M_StopMessage(void)
{
  M_ChangeMenu(NULL, messageLastMenuActive);
  messageToPrint = 0;
}

/////////////////////////////
//
// Thermometer Routines
//

//
// M_DrawThermo draws the thermometer graphic for Mouse Sensitivity,
// Sound Volume, etc.
//
// proff/nicolas 09/20/98 -- changed for hi-res
// CPhipps - patch drawing updated
//
static void M_DrawThermo(int x, int y, int thermWidth, int thermRange, int thermDot, int color)
{
  int xx;
  int i;
  int dot_offset;
  int flags;

  if (raven) RETURN(MN_DrawSlider(x, y, thermWidth, thermRange, thermDot, color));

  // [AR] We check both if the item is selected and highlight
  // to include the label on the sound screen
  flags = VPT_STRETCH | M_AddColorFlag(color);

  xx = x;
  V_DrawMenuNamePatch(xx, y, "M_THERML", color, flags);
  xx += 8;
  for (i=0;i<thermWidth;i++)
  {
    V_DrawMenuNamePatch(xx, y, "M_THERMM", color, flags);
    xx += 8;
  }
  V_DrawMenuNamePatch(xx, y, "M_THERMR", color, flags);

  if (thermDot >= thermRange)
  {
    thermDot = thermRange - 1;
  }

  dot_offset = thermDot * (thermWidth * 8 - 8) / (thermRange - 1);
  V_DrawNamePatch(x + 8 + dot_offset, y, "M_THERMO", color, flags);
}

static void M_DrawThermoSmall(int x, int y, int thermWidth, int thermRange, int thermDot, const setup_menu_t *setup_item)
{
  dboolean selected = setup_item->m_flags & S_HILITE;
  int color = M_ItemDisabled(setup_item) ? CR_DARKEN : M_HighlightColor(selected, CR_DEFAULT);

  M_DrawThermo(x, y, thermWidth, thermRange, thermDot, color );
}

void M_DrawThermoBig(int x, int y, int thermWidth, int thermRange, int thermDot, int menu_item)
{
  dboolean highlight = (itemOn == menu_item) && M_MenuItemHighlighted(menu_item);
  int color = M_HighlightColor(highlight, CR_DEFAULT);

  M_DrawThermo(x, y, thermWidth, thermRange, thermDot, color );
}

//
// Draw an empty cell in the thermometer
//

static void M_DrawEmptyCell (menu_t* menu,int item)
{
  // CPhipps - patch drawing updated
  V_DrawNamePatch(menu->x - 10, menu->y+item*LINEHEIGHT - 1,
      "M_CELL1", CR_DEFAULT, VPT_STRETCH);
}

//
// Draw a full cell in the thermometer
//

static void M_DrawSelCell (menu_t* menu,int item)
{
  // CPhipps - patch drawing updated
  V_DrawNamePatch(menu->x - 10, menu->y+item*LINEHEIGHT - 1,
      "M_CELL2", CR_DEFAULT, VPT_STRETCH);
}

/////////////////////////////
//
// String-drawing Routines
//

//
// Find string width from menu_font chars
//

static int M_StringWidth(const char* string)
{
  int i, c, w = 0;
  for (i = 0;(size_t)i < strlen(string);i++)
    w += (c = toupper(string[i]) - HU_FONTSTART) < 0 || c >= HU_FONTSIZE ?
      menu_font->space_width : menu_font->font[c].width;
  return w;
}

//
//    Find string height from menu_font chars
//

static int M_StringHeight(const char* string)
{
  int i, h = menu_font->height;
  for (i = 0;string[i];i++)            // killough 1/31/98
    if (string[i] == '\n')
      h += menu_font->line_height;
  return h;
}

//
//    Write a string using the menu_font
//
static void M_WriteText (int x,int y, const char* string, int cm)
{
  int   w;
  const char* ch;
  int   c;
  int   cx;
  int   cy;
  int   flags;

  ch = string;
  cx = x;
  cy = y;

  flags = VPT_STRETCH | M_AddColorFlag(cm);

  while(1) {
    c = *ch++;
    if (!c)
      break;
    if (c == '\n') {
      cx = x;
      cy += 12;
      continue;
    }

    c = toupper(c) - HU_FONTSTART;
    if (c < 0 || c>= HU_FONTSIZE) {
      cx += 4;
      continue;
    }

    w = menu_font->font[c].width;
    if (cx+w > BASE_WIDTH)
      break;
    // proff/nicolas 09/20/98 -- changed for hi-res
    // CPhipps - patch drawing updated
    V_DrawMenuNumPatch(cx, cy, menu_font->font[c].lumpnum, cm, flags);
    cx+=w;
  }
}

static void M_DrawTitle(int y, const char *text, int cm)
{
  if (raven) RETURN(MN_DrawTitle(y, text, cm));

  M_WriteText(160 - (M_StringWidth(text) / 2),
              y + 8 - (M_StringHeight(text) / 2), // assumes patch height 16
              text, cm);
}

static void M_DrawTitleImage(int x, int y, const char *patch, const char *text, int cm)
{
  int lumpnum = W_CheckNumForName(patch);

  if (lumpnum != LUMP_NOT_FOUND)
  {
    int flags = VPT_STRETCH | M_AddColorFlag(cm);
    V_DrawMenuNumPatch(x, y, lumpnum, cm, flags);
  }
  else
    // patch doesn't exist, draw some text in place of it
    M_DrawTitle(y, text, cm);
}

/////////////////////////////
//
// Initialization Routines to take care of one-time setup
//

// This is where we will make changes
// to the HELP and Read Me routines.
//
// Note that these change based on certain factors:
// - Which doom version
// - Whether extended help screens are detected
// - Whether running Doom 1 under complevel 2 with HELP2
//

static void M_InitHelp(void)
{
  // Raven code moved to MN_Init() for
  // Heretic / Hexen 3-4 screen support.
  if(raven) return;

  // Doom II menu setup
  if (gamemode == commercial)
  {
    // This is used because DOOM 2 had only one HELP
    // page. I use CREDIT as second page now, but
    // kept this hack for educational purposes.

    // "Help" and "ReadMe!" now use the same
    // routine to match Vanilla routines.
    MainDef.y = 72;
    ReadDef1.routine = M_DrawReadThis2;
    ReadDef1.x = 330;
    ReadDef1.y = 165;

    // Allowed "Read Me!" in commerical gamemodes
    // by default if Extended Help screens are found.
    //
    // Otherwise remove "Read Me!" menu option
    if(!extended_help_count)
    {
      MainMenu[readthis] = MainMenu[quitdoom];
      MainDef.numitems = quitdoom;
      ReadMenu1[0].routine = M_FinishReadThis;
    }
  }
  else // Doom I menu setup
  {
    // killough 2/21/98: Fix registered Doom help screen
    // killough 10/98: moved to second screen, moved up to the top

    // If shareware or PWAD HELP2, use ad screen (w/ offset)
    // with HELP1 screen, else cut to only HELP1 screen
    if (pwad_help2_check || doom_v11 || gamemode == shareware)
      ReadDef1.y = 15;
    else
    {
      ReadDef1.routine = M_DrawReadThis2;
      if (!extended_help_count)
        ReadMenu1[0].routine = M_FinishReadThis;
    }
  }
}

static void M_InitCompStr(void)
{
  if (doom_v11)
    gen_compstrings[1] = "Doom v1.0/1.1";

  if (raven)
  {
    comp_lev_str[0] = "Raven (Doom v1.2)";
    gen_compstrings[1] = "Raven";
  }
}

static void M_InitSoundfontMenu(void)
{
  setup_menu_t** page;
  setup_menu_t* s;

  for (page = gen_settings; *page; page++)
    for (s = *page; !(s->m_flags & S_END); s++)
      if (s->config_id == dsda_config_snd_soundfont)
      {
        s->selectstrings = I_GetSoundfontList();
        return;
      }
}

//
// M_Init
//
void M_Init(void)
{
  M_InitCompStr();
  dsda_UpdateTranMap();

  if (raven) MN_Init();

  M_LoadTextColors();
  M_LoadMenuFont();

  M_ChangeMenu(&MainDef, mnact_inactive);
  itemOn = currentMenu->lastOn;
  whichSkull = 0;
  skullAnimCounter = 10;
  messageToPrint = 0;
  messageString = NULL;
  messageLastMenuActive = menuactive;

  M_InitExtendedHelp(); // init extended help screens // phares 3/30/98
  M_InitHelp();         // Here we could catch other version dependencies,
                        // like HELP1/2, and four episodes.

  //e6y
  M_ChangeSpeed();
  M_ChangeSkyMode();
  gld_ChangeFOV();

  M_ChangeDemoSmoothTurns();

  M_ChangeMapTextured();
  M_ChangeMapMultisamling();

  M_ChangeStretch();
  M_InitSoundfontMenu();

  M_ChangeMIDIPlayer();
}

//
// End of General Routines
//
/////////////////////////////////////////////////////////////////////////////
