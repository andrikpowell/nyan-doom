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

#ifndef __DSDA_SETTINGS__
#define __DSDA_SETTINGS__

#include "doomtype.h"

#define UNSPECIFIED_COMPLEVEL -2

void dsda_InitSettings(void);
int dsda_CompatibilityLevel(void);
void dsda_SetTas(dboolean t);
int dsda_ViewBob(void);
int dsda_WeaponBob(void);
dboolean dsda_CameraMode(void);
dboolean dsda_FixViewBobFloorJolt(void);
dboolean dsda_ShowMessages(void);
dboolean dsda_ColorizeMessages(void);
dboolean dsda_AutoRun(void);
dboolean dsda_VertMouse(void);
dboolean dsda_StrictMode(void);
dboolean dsda_MuteSfx(void);
dboolean dsda_MuteMusic(void);
dboolean dsda_ProcessCheatCodes(void);
dboolean dsda_CycleGhostColors(void);
dboolean dsda_AlwaysSR50(void);
dboolean dsda_HideHorns(void);
dboolean dsda_HideWeapon(void);
dboolean dsda_SwitchWhenAmmoRunsOut(void);
dboolean dsda_BerserkPreferred(void);
dboolean dsda_SkipQuitPrompt(void);
dboolean dsda_PlayQuicksaveSFX(void);
dboolean dsda_UIFadeEffects(void);
dboolean dsda_FadeMessages(void);
dboolean dsda_WeaponCarousel(void);
dboolean dsda_TrackSplits(void);
dboolean dsda_ShowSplitData(void);
dboolean dsda_CommandDisplay(void);
dboolean dsda_FreeTextShown(void);
dboolean dsda_StatusWidget(void);
dboolean dsda_TimerWidget(void);
dboolean dsda_TargetHealth(void);
dboolean dsda_CoordinateDisplay(void);
dboolean dsda_ShowFPS(void);
dboolean dsda_ShowMinimap(void);
dboolean dsda_ShowLevelSplits(void);
dboolean dsda_ShowDemoAttempts(void);
dboolean dsda_ShowHealthBars(void);
dboolean dsda_MapCoordinates(void);
dboolean dsda_MapTotals(void);
dboolean dsda_MapTime(void);
dboolean dsda_MapTitle(void);
dboolean dsda_PainPalette(void);
dboolean dsda_PickupPalette(void);
dboolean dsda_PowerPalette(void);
dboolean dsda_EffectPalette(void);
dboolean dsda_PainPaletteReduced(void);
dboolean dsda_PickupPaletteReduced(void);
dboolean dsda_EffectPaletteReduced(void);
dboolean dsda_ApplyInvulnColormapToSky(void);
dboolean dsda_GrayInvulnColormap(void);
dboolean dsda_RenderWipeScreen(void);
dboolean dsda_WipeAtFullSpeed(void);
int dsda_WipeScreenSpeed(void);
dboolean dsda_ShowAutomapKeys(void);
dboolean dsda_ShowAutomapSprites(void);
float dsda_AutomapSpriteScale(void);
float dsda_MinimapSpriteScale(void);
dboolean dsda_DisableHorizAutoaim(void);
dboolean dsda_ClassicChoppers(void);
int dsda_EnhancedDoomOverUnder(void);
dboolean dsda_DrawNearbySprites(void);
int dsda_ShowAliveMonsters(void);
dboolean dsda_ShowDataDisk(void);
dboolean dsda_AllowMirroredCorpses(void);
dboolean dsda_FlipLevels(void);
dboolean dsda_PowerupHideTimes(void);
dboolean dsda_AllowBlockmapFix(void);
dboolean dsda_PlayQuitSounds(void);
dboolean dsda_VanillaTextureEmulation();
dboolean dsda_VanillaSpriteLimit(void);
void dsda_UpdateVanillaTextureEmulation(void);
void dsda_UpdateLimitRemoving(void);
void dsda_UpdateMenuComplevel(void);
int dsda_TranslucencyPercent(void);
int dsda_MenuTranslucency(void);
int dsda_MenuTranslucencyPercent(void);
int dsda_ExHudTranslucency(void);
int dsda_ExHudTranslucencyPercent(void);
int dsda_ShadowTranslucency(void);
int dsda_ShadowTranslucencyPercent(void);
int dsda_CycleShowAliveMonsters(void);
int dsda_RevealAutomap(void);
void dsda_ResetRevealMap(void);
int dsda_GameSpeed(void);
void dsda_UpdateGameSpeed(int value);
int dsda_AutoKeyFrameInterval(void);
int dsda_AutoKeyFrameDepth(void);
void dsda_SkipNextWipe(void);
dboolean dsda_PendingSkipWipe(void);
dboolean dsda_SkipWipe(void);
dboolean dsda_MultipleAreaMaps(void);
dboolean dsda_QuickArtifactUse(void);
dboolean dsda_SimplerPuzzleUse(void);
dboolean dsda_FullAutomapHud(void);

dboolean dsda_AllowGameController(void);
dboolean dsda_AllowMouse(void);
void dsda_WatchGameControllerEvent(void);
void dsda_WatchMouseEvent(void);
void dsda_LiftInputRestrictions(void);

dboolean dsda_FreeCamera(void);
dboolean dsda_Deathcam(void);
int dsda_ChasecamMode(void);

dboolean dsda_MouseDemoControls(void);
dboolean dsda_MouseMenuNavigation(void);

#endif
