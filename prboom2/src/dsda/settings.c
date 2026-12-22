//
// Copyright(C) 2020 by Ryan Krafnick
//
// This program is free software; you can redistribute it and/or
// modify it under the terms of the GNU General Public License
// as published by the Free Software Foundation; either version 2
// of the License, or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// DESCRIPTION:
//	DSDA Settings
//

#include <string.h>
#include <errno.h>
#include <stdlib.h>

#include "doomstat.h"
#include "d_main.h"
#include "m_menu.h"
#include "e6y.h"
#include "r_things.h"
#include "w_wad.h"
#include "g_game.h"
#include "gl_struct.h"
#include "lprintf.h"
#include "i_capture.h"
#include "i_main.h"
#include "i_video.h"

#include "dsda/args.h"
#include "dsda/build.h"
#include "dsda/configuration.h"
#include "dsda/exhud.h"
#include "dsda/features.h"
#include "dsda/key_frame.h"
#include "dsda/map_format.h"
#include "dsda/utility.h"
#include "dsda/skip.h"

#include "settings.h"

int dsda_skip_next_wipe;

void dsda_InitSettings(void) {
  void G_UpdateMouseSensitivity(void);
  void dsda_InitQuickstartCache(void);
  void dsda_InitParallelSFXFilter(void);
  void gld_ResetAutomapTransparency(void);

  dsda_UpdateStrictMode();
  G_UpdateMouseSensitivity();
  dsda_InitQuickstartCache();
  dsda_InitParallelSFXFilter();
  gld_ResetAutomapTransparency();
}

static int dsda_ParseGameversLump(void) {
    int num = W_CheckNumForName("GAMEVERS");

    if (num != LUMP_NOT_FOUND)
    {
      int count;
      char* lump;
      char** lines;
      char comp[9] = { 0 };
      char limit[9] = { 0 };

      lump = W_ReadLumpToString(num);
      lines = dsda_SplitString(lump, "\n\r");

      count = sscanf(lines[0], "%8s %8s", comp, limit);
      if (count > 2)
          I_Error("Too many GAMEVERS arguments!");

      if (!strcasecmp("1.2", comp))
          complvl = 0;
      else if (!strcasecmp("1.666", comp))
          complvl = 1;
      else if (!strcasecmp("1.9", comp))
          complvl = 2;
      else if (!strcasecmp("ultimate", comp))
          complvl = 3;
      else if (!strcasecmp("final", comp))
          complvl = 4;
      
      if (!strcasecmp("nolimits", comp)  || !strcasecmp("limit", comp) ||
          !strcasecmp("nolimits", limit) || !strcasecmp("limit", limit))
          limitremoving_lmp = true;
    }

    if (complvl != -1)
      return true;

    return false;
}

static int dsda_ComplvlStrToNum(const char* data, size_t length) {
  if (length == 7 && !strncasecmp("vanilla", data, 7)) {
    if (gamemode == commercial) {
      if (gamemission == pack_plut || gamemission == pack_tnt)
        return 4;
      else
        return 2;
    }
    else
      return 3;
  }
  else if (length == 4 && !strncasecmp("boom", data, 4))
    return 9;
  else if (length == 3 && !strncasecmp("mbf", data, 3))
    return 11;
  else if (length == 5 && !strncasecmp("mbf21", data, 5))
    return 21;
  return -1;
}

static int dsda_WadCompatibilityLevel(void) {
  static int last_numwadfiles = -1;

  // This might be called before all wads are loaded
  if (numwadfiles != last_numwadfiles) {
      int num, gamever = false;
      const char *lumps, *limit;

      last_numwadfiles = (int)numwadfiles;
      num = W_CheckNumForName("COMPLVL");

      if (num != LUMP_NOT_FOUND) {
          int length;
          const char* data;

          length = W_LumpLength(num);
          data = W_LumpByNum(num);

          complvl = dsda_ComplvlStrToNum(data, length);
          gamever = dsda_ParseGameversLump();

          lumps = (gamever ? "COMPLVL and GAMEVERS" : "COMPLVL");
          limit = (limitremoving_lmp ? " (limit-removing)" : "");

          lprintf(LO_INFO, "Detected %s lump: %i%s\n", lumps, complvl, limit);
      }
  }

  return complvl;
}

int dsda_CompatibilityLevel(void) {
  int level;
  dsda_arg_t* complevel_arg;

  if (raven) return doom_12_compatibility;

  if (doom_v11) return doom_12_compatibility;

  if (map_format.zdoom) return mbf21_compatibility;

  complevel_arg = dsda_Arg(dsda_arg_complevel);

  if (complevel_arg->count) {
    const char* arg_val = complevel_arg->value.v_string;
    const char* value_start = arg_val;
    size_t value_len;
    char* str_end;
    dboolean parsed_number;
    dboolean limit_removing_suffix = false;

    // Allow spaces before cl number/word
    while (isspace((unsigned char)*value_start))
      ++value_start;

    // find where value starts after spaces
    value_len = strlen(value_start);

    // Remove spaces after value
    while (value_len > 0 && isspace((unsigned char)value_start[value_len - 1]))
      --value_len;

    errno = 0;
    level = strtol(value_start, &str_end, 10);
    parsed_number = str_end != value_start;

    // Limit-Removing suffix
    if (*str_end == 'r') {
      limit_removing_suffix = true;
      ++str_end;
    }

    // Allow spaces after cl number/word
    while (isspace((unsigned char)*str_end))
      ++str_end;

    // Parse complevel number
    if (errno == 0 && parsed_number && *str_end == '\0') {
      // Limit-removing
      if (limit_removing_suffix) {
        if (level < 0 || level > 6) {
          I_Error("Complevel '%s' is invalid: only complevels 0-6 may use 'r' (limit-removing).", arg_val);
        }
        limitremoving_arg = true;
      }
      // Number
      if (level >= -1 && level < MAX_COMPATIBILITY_LEVEL) {
        return level;
      }
    }

    // Parse complevel word
    else {
      level = dsda_ComplvlStrToNum(value_start, value_len);
      if (level != -1) {
        return level;
      }
    }
    I_Error("-complevel value of \"%s\" did not match any known complevel.", arg_val);
  }

  if (!demoplayback) {
    level = dsda_WadCompatibilityLevel();

    if (level >= 0)
      return level;
  }

  return UNSPECIFIED_COMPLEVEL;
}

void dsda_SetTas(dboolean t) {
  dsda_UpdateIntConfig(dsda_config_strict_mode, !t, true);
}

int dsda_ViewBob(void) {
  return dsda_IntConfig(dsda_config_viewbob);
}

int dsda_WeaponBob(void) {
  return dsda_IntConfig(dsda_config_weaponbob);
}

dboolean dsda_CameraMode(void) {
  return (players[consoleplayer].cheats & CF_CAMERA);
}

dboolean dsda_FixViewBobFloorJolt(void) {
  return dsda_IntConfig(dsda_config_fix_viewbob_floor_jolt);
}

dboolean dsda_ShowMessages(void) {
  return dsda_IntConfig(dsda_config_show_messages);
}

dboolean dsda_ColorizeMessages(void) {
  return dsda_IntConfig(dsda_config_colorize_messages);
}

dboolean dsda_AutoRun(void) {
  return dsda_IntConfig(dsda_config_autorun);
}

dboolean dsda_VertMouse(void) {
  return dsda_IntConfig(dsda_config_vertmouse);
}

dboolean dsda_StrictMode(void) {
  return dsda_IntConfig(dsda_config_strict_mode) && demorecording;
}

dboolean dsda_MuteSfx(void) {
  return dsda_IntConfig(dsda_config_mute_sfx) ||
         (!I_WindowFocused() && dsda_IntConfig(dsda_config_mute_unfocused_window) && !capturing_video);
}

dboolean dsda_MuteMusic(void) {
  return dsda_IntConfig(dsda_config_mute_music) ||
         (!I_WindowFocused() && dsda_IntConfig(dsda_config_mute_unfocused_window) && !capturing_video);
}

dboolean dsda_ProcessCheatCodes(void) {
  return dsda_IntConfig(dsda_config_cheat_codes);
}

dboolean dsda_CycleGhostColors(void) {
  return dsda_IntConfig(dsda_config_cycle_ghost_colors);
}

dboolean dsda_AlwaysSR50(void) {
  return dsda_IntConfig(dsda_config_movement_strafe50);
}

dboolean dsda_HideHorns(void) {
  return dsda_IntConfig(dsda_config_hide_horns);
}

dboolean dsda_HideWeapon(void) {
  return dsda_IntConfig(dsda_config_hide_weapon);
}

dboolean dsda_SwitchWhenAmmoRunsOut(void) {
  return dsda_IntConfig(dsda_config_switch_when_ammo_runs_out);
}

dboolean dsda_BerserkPreferred(void) {
  return casual_play && dsda_IntConfig(dsda_config_switch_berserk_preferred);
}

dboolean dsda_SkipQuitPrompt(void) {
  return dsda_IntConfig(dsda_config_skip_quit_prompt) || dsda_SkipMode();
}

dboolean dsda_PlayQuicksaveSFX(void) {
  return dsda_IntConfig(dsda_config_quicksave_sfx);
}

dboolean dsda_UIFadeEffects(void) {
  return dsda_IntConfig(nyan_config_ui_fade_effects);
}

dboolean dsda_FadeMessages(void) {
  return dsda_UIFadeEffects() && dsda_IntConfig(dsda_config_fade_messages);
}

dboolean dsda_WeaponCarousel(void) {
  return !demoplayback && dsda_IntConfig(dsda_config_weapon_carousel);
}

dboolean dsda_TrackSplits(void) {
  return demorecording || (demoplayback && dsda_Flag(dsda_arg_track_playback));
}

dboolean dsda_ShowSplitData(void) {
  return dsda_IntConfig(dsda_config_show_split_data);
}

dboolean dsda_CommandDisplay(void) {
  return dsda_IntConfig(dsda_config_command_display) || dsda_BuildMode();
}

dboolean dsda_FreeTextShown(void) {
  return dsda_IntConfig(dsda_config_free_text_active);
}

dboolean dsda_StatusWidget(void) {
  return dsda_IntConfig(nyan_config_ex_status_widget);
}

dboolean dsda_TimerWidget(void) {
  return dsda_IntConfig(nyan_config_ex_timer_widget);
}

dboolean dsda_TargetHealth() {
  return dsda_IntConfig(dsda_config_target_health) && !demorecording;
}

dboolean dsda_CoordinateDisplay(void) {
  return dsda_IntConfig(dsda_config_coordinate_display);
}

dboolean dsda_ShowFPS(void) {
  return dsda_IntConfig(dsda_config_show_fps);
}

dboolean dsda_ShowMinimap(void) {
  return dsda_IntConfig(dsda_config_show_minimap);
}

dboolean dsda_ShowLevelSplits(void) {
  return dsda_IntConfig(dsda_config_show_level_splits);
}

dboolean dsda_ShowDemoAttempts(void) {
  return dsda_IntConfig(dsda_config_show_demo_attempts) && demorecording;
}

dboolean dsda_MapCoordinates(void) {
  return dsda_IntConfig(dsda_config_map_coordinates);
}

dboolean dsda_MapTotals(void) {
  return dsda_IntConfig(dsda_config_map_totals);
}

dboolean dsda_MapTime(void) {
  return dsda_IntConfig(dsda_config_map_time);
}

dboolean dsda_MapTitle(void) {
  return dsda_IntConfig(dsda_config_map_title);
}

int dsda_ChasecamMode(void) {
  if (!casual_play) return false;

  return dsda_IntConfig(nyan_config_chasecam);
}

dboolean dsda_Deathcam(void) {
  return casual_play && dsda_IntConfig(nyan_config_death_camera);
}

dboolean dsda_FreeCamera(void) {
  return (casual_play && casual_freecamera) ||
         (demoplayback && walkcamera.type == walkcamera_free);
}

static dboolean dsda_CameraDisableEffects(void) {
  return (dsda_FreeCamera() || P_WalkCameraDetached());
}

dboolean dsda_PainPalette(void) {
  if (dsda_CameraDisableEffects()) return false;

  return dsda_IntConfig(dsda_config_palette_ondamage);
}

dboolean dsda_PickupPalette(void) {
  if (dsda_CameraDisableEffects()) return false;

  return dsda_IntConfig(dsda_config_palette_onbonus);
}

dboolean dsda_PowerPalette(void) {
  if (dsda_CameraDisableEffects()) return false;

  return dsda_IntConfig(dsda_config_palette_onpowers);
}

dboolean dsda_EffectPalette(void) {
  if (dsda_CameraDisableEffects()) return false;

  if (!casual_play || dsda_StrictMode()) return true;

  return dsda_IntConfig(dsda_config_palette_oneffects);
}

dboolean dsda_PainPaletteReduced(void) {
  if (!casual_play || dsda_StrictMode()) return false;

  return dsda_IntConfig(dsda_config_palette_ondamage) > 1;
}

dboolean dsda_PickupPaletteReduced(void) {
  if (!casual_play || dsda_StrictMode()) return false;

  return dsda_IntConfig(dsda_config_palette_onbonus) > 1;;
}

dboolean dsda_EffectPaletteReduced(void) {
  if (!casual_play || dsda_StrictMode()) return false;

  return dsda_IntConfig(dsda_config_palette_oneffects) > 1;
}

dboolean dsda_ApplyInvulnColormapToSky(void) {
  dboolean options_sky = !comp[comp_skymap];
  int config = dsda_IntConfig(dsda_config_invulnerability_sky);

  if (!casual_play)
    return options_sky;

  if (config == INVULN_SKY_MBF)
    return true;

  else if (config == INVULN_SKY_VANILLA)
    return false;

  return options_sky;
}

dboolean dsda_GrayInvulnColormap(void) {
  if (raven)
    return false;

  return dsda_IntConfig(dsda_config_gray_invulnerability);
}

dboolean dsda_ShowHealthBars(void) {
  return dsda_IntConfig(dsda_config_gl_health_bar);
}

dboolean dsda_WipeAtFullSpeed(void) {
  return dsda_IntConfig(dsda_config_wipe_at_full_speed);
}

dboolean dsda_DrawNearbySprites(void) {
  return casual_play && dsda_IntConfig(dsda_config_draw_nearby_sprites);
}

int dsda_ShowAliveMonsters(void) {
  return dsda_IntConfig(dsda_config_show_alive_monsters);
}

dboolean dsda_ShowAutomapKeys(void) {
  return dsda_IntConfig(dsda_config_map_show_keys) && casual_play && !advancedemo;
}

dboolean dsda_ShowAutomapSprites(void) {
  return dsda_IntConfig(dsda_config_map_key_style) == 0;
}

float dsda_AutomapSpriteScale(void) {
  return dsda_IntConfig(dsda_config_map_sprite_scale) / 100.0f;
}

float dsda_MinimapSpriteScale(void) {
  return dsda_IntConfig(dsda_config_map_minimap_sprite_scale) / 100.0f;
}

dboolean dsda_DisableHorizAutoaim(void) {
  return dsda_IntConfig(dsda_config_disable_horiz_autoaim) && casual_play;
}

dboolean dsda_ClassicChoppers(void) {
  return dsda_IntConfig(nyan_config_classic_idchoppers) || !casual_play || raven;
}

int dsda_EnhancedDoomOverUnder(void) {
  if (map_format.zdoom || !casual_play)
    return false;

  return dsda_IntConfig(dsda_config_enhanced_doom_over_under);
}

int dsda_TranslucencyPercent(void) {
  if (!casual_play) return 66;

  return dsda_IntConfig(dsda_config_tran_filter_pct);
}

int dsda_MenuTranslucency(void) {
  return dsda_IntConfig(dsda_config_menu_tran_filter);
}

int dsda_MenuTranslucencyPercent(void) {
  return dsda_IntConfig(dsda_config_menu_tran_filter_pct);
}

int dsda_ShadowTranslucency(void) {
  return dsda_IntConfig(dsda_config_shadow_tran_filter);
}

int dsda_ShadowTranslucencyPercent(void) {
  return dsda_IntConfig(dsda_config_shadow_tran_filter_pct);
}

int dsda_ExHudTranslucency(void) {
  return dsda_IntConfig(dsda_config_ex_text_tran_filter);
}

int dsda_ExHudTranslucencyPercent(void) {
  return dsda_IntConfig(dsda_config_ex_text_tran_filter_pct);
}

dboolean dsda_ShowDataDisk(void) {
  return dsda_IntConfig(nyan_config_loading_disk);
}

dboolean dsda_AllowMirroredCorpses(void) {
  return dsda_IntConfig(nyan_config_flip_corpses) && !demorecording;
}

dboolean dsda_FlipLevels(void) {
  // Allow for demo playback, cuz it's fun :P
  return !demorecording && dsda_IntConfig(nyan_config_flip_levels);
}

dboolean dsda_PowerupHideTimes(void) {
  return dsda_IntConfig(nyan_config_ex_timer_hide_duration) || demorecording || dsda_StrictMode();
}

dboolean dsda_AllowBlockmapFix(void) {
  return dsda_IntConfig(dsda_config_blockmap_fix) && !dsda_StrictMode() && casual_play;
}

dboolean dsda_PlayQuitSounds(void) {
  return dsda_IntConfig(dsda_config_quit_sounds) && !raven;
}

static int vanilla_texture_emulation = -1;

static dboolean dsda_GetVanillaTextureEmulation(void) {
  int config = dsda_IntConfig(nyan_config_vanilla_texture_emulation);

  // This is the menu complevel, not the gamesim complevel
  dboolean vanilla_complevel = M_GetComplevel() <= finaldoom_compatibility;
  dboolean limit_removing = (limitremoving && !hexen);

  if (config == EMULATE_TEXTURE_OFF)
    return false;

  if (config == EMULATE_TEXTURE_ALL)
    return true;

  else if (config == EMULATE_TEXTURE_LIMIT)
    return vanilla_complevel;

  else if (config == EMULATE_TEXTURE_VANILLA)
    return vanilla_complevel && !limit_removing;

  return false;
}

void dsda_UpdateVanillaTextureEmulation(void)
{
  dboolean new_vanilla_texture_emulation = dsda_GetVanillaTextureEmulation();

  if (new_vanilla_texture_emulation == vanilla_texture_emulation)
    return;

  vanilla_texture_emulation = new_vanilla_texture_emulation;

  // Update textures
  R_FlushAllCompositeTextures();
}

dboolean dsda_VanillaTextureEmulation(void) {
  if (vanilla_texture_emulation == -1)
    dsda_UpdateVanillaTextureEmulation();

  return vanilla_texture_emulation;
}

dboolean dsda_VanillaSpriteLimit(void) {
  return dsda_IntConfig(nyan_config_vanilla_sprite_emulation);
}

void dsda_UpdateLimitRemoving(void)
{
  void dsda_AlterGameFlags(void);

  dsda_AlterGameFlags();
  dsda_UpdateVanillaTextureEmulation();
}

void dsda_UpdateMenuComplevel(void) {
  dsda_UpdateVanillaTextureEmulation();
}

int dsda_reveal_map;

int dsda_RevealAutomap(void) {
  if (dsda_StrictMode()) return 0;

  return dsda_reveal_map;
}

void dsda_ResetRevealMap(void) {
  dsda_reveal_map = 0;
}

int dsda_GameSpeed(void) {
  return dsda_IntConfig(dsda_config_game_speed);
}

void dsda_UpdateGameSpeed(int value) {
  dsda_UpdateIntConfig(dsda_config_game_speed, value, true);
}

void dsda_SkipNextWipe(void) {
  dsda_skip_next_wipe = 1;
}

// In raven, strict mode does not affect this setting
dboolean dsda_RenderWipeScreen(void) {
  return raven ? (dsda_TransientIntConfig(dsda_config_render_wipescreen) > 0) :
                 (dsda_IntConfig(dsda_config_render_wipescreen) > 0);
}

int dsda_WipeScreenSpeed(void) {
  return !casual_play ? 1 : dsda_IntConfig(dsda_config_render_wipescreen);
}

dboolean dsda_PendingSkipWipe(void) {
  return dsda_skip_next_wipe || !dsda_RenderWipeScreen();
}

dboolean dsda_SkipWipe(void) {
  if (dsda_skip_next_wipe) {
    dsda_skip_next_wipe = 0;
    return true;
  }

  // Hexen doesnt have screen wipe
  if (hexen)
    return true;

  // Heretic doesnt have screen wipe
  // ...but allow it during demos (QOL for quickstarting)
  if (heretic)
  {
    // Skip wipe when option is disabled
    if (!dsda_IntConfig(dsda_config_allow_wipescreen_raven_demos))
      return true;

    // Skip wipe in normal play
    if (!demorecording)
      return true;
  }

  return !dsda_RenderWipeScreen();
}

dboolean dsda_MultipleAreaMaps(void) {
  return dsda_IntConfig(dsda_config_multiple_area_maps) && !dsda_StrictMode() && casual_play;
}

dboolean dsda_QuickArtifactUse(void) {
  return dsda_IntConfig(dsda_config_quick_artifact_use) && !dsda_StrictMode() && casual_play;
}

dboolean dsda_SimplerPuzzleUse(void) {
  return dsda_IntConfig(dsda_config_hexen_simpler_puzzle_use) && !dsda_StrictMode() && casual_play;
}

dboolean dsda_FullAutomapHud(void) {
  return dsda_IntConfig(dsda_config_full_automap_exhud) && dsda_FullExHudOn() && automap_on;
}

static dboolean game_controller_used;
static dboolean mouse_used;

dboolean dsda_AllowGameController(void) {
  return !dsda_StrictMode() || !mouse_used;
}

dboolean dsda_AllowMouse(void) {
  return !dsda_StrictMode() || !game_controller_used;
}

void dsda_WatchGameControllerEvent(void) {
  game_controller_used = true;

  if (mouse_used)
    dsda_TrackFeature(uf_mouse_and_controller);
}

void dsda_WatchMouseEvent(void) {
  mouse_used = true;

  if (game_controller_used)
    dsda_TrackFeature(uf_mouse_and_controller);
}

void dsda_LiftInputRestrictions(void) {
  game_controller_used = false;
  mouse_used = false;
}

dboolean dsda_MouseDemoControls(void) {
  return dsda_IntConfig(dsda_config_playback_mouse_controls) && dsda_IntConfig(dsda_config_use_mouse);
}

dboolean dsda_MouseMenuNavigation(void) {
  return dsda_IntConfig(dsda_config_mouse_menu_navigation) && dsda_IntConfig(dsda_config_use_mouse);
}
