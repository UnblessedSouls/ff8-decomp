#ifndef BATTLE_BC_OBJECT16_H
#define BATTLE_BC_OBJECT16_H

#include "common.h"
#include "battle/bc_object9.h"
#include "battle.h"

enum {
    BATTLE_UI_DRAW_AREA_WIDTH = 320,
    BATTLE_UI_DRAW_AREA_HEIGHT = 216,
};

enum {
    BATTLE_MESH_BLEND = 0x03,
    BATTLE_MESH_DOUBLE_SIDED = 0x30,
    BATTLE_MESH_DEPTH_CUE = 0xC0,
    BATTLE_MESH_OVERRIDE_CLUT = 0x200,
    BATTLE_MESH_PRESERVE_UV_OFFSET = 0x1000,
    BATTLE_MESH_EXTERNAL_VERTICES = 0x2000,
    BATTLE_MESH_OT_DEPTH_SHIFT = 2
};

enum {
    BATTLE_UI_RANDOM_MODULUS = 32768,
    BATTLE_UI_RANDOM_MASK = BATTLE_UI_RANDOM_MODULUS - 1
};

enum {
    BATTLE_HUD_ROW_BASE_Y = 171,
    BATTLE_HUD_ROW_HEIGHT = 15,
    BATTLE_HUD_HP_RIGHT_X = 256,
    BATTLE_HUD_HP_AND_GAUGE_LEFT = 218,
    BATTLE_HUD_CACHE_SOURCE_Y = 216,
    BATTLE_HUD_CACHE_STRIP_STRIDE = 96,
    BATTLE_HUD_CACHE_SLOT_STRIDE = 2 * BATTLE_HUD_CACHE_STRIP_STRIDE,
    BATTLE_HUD_CACHE_TOP_HEIGHT = 8,
    BATTLE_HUD_CACHE_BOTTOM_HEIGHT = 7
};

enum {
    GPU_MOVE_PACKET_WORDS = 5,
    GPU_COMMAND_CLEAR_TEXTURE_CACHE = 0x01000000,
    GPU_COMMAND_VRAM_TO_VRAM = 0x80000000
};

enum {
    BATTLE_PAUSE_REVERB_ALL_CHANNELS = 7
};

/**
 * @file
 * @brief Battle particle system: the 0x58-byte primitive packets.
 */

u8 *EmitBattleEffectPrimitiveStream(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor);

/** @brief Per-frame step installed on the particle tasks. */
extern s32 UpdateBattleFlaredCylinderBurstEmitter(BattleTaskHeader *taskHeader);

u8 *RestoreBattlePartyHudRowStrips(P_TAG *orderingTable, u8 *packetCursor, s32 stripOffsetX, s32 copyWidth);
s32 NextBattleUiRandom(void);
s32 NextBattleEffectRandom(void);
u8 *DrawBattleGlyphText(P_TAG *orderingTable, u8 *packetCursor, s32 glyphX, s32 glyphY, const u8 *encodedText, s32 paletteIndex);
u8 *AppendAnimatedBattleUiWindow(P_TAG *orderingTable, u8 *packetCursor, s32 transitionProgress, s32 windowIconId);
u8 *AppendBattleUiWindow(P_TAG *orderingTable, u8 *packetCursor, RECT *rect, s32 backgroundOffset);
union BattleUiDrawArea;
u8 *AppendBattleUiDrawAreaRect(P_TAG *orderingTable, u8 *packetCursor, union BattleUiDrawArea *drawArea);
u8 *AddBattleDrawAreaPacket(P_TAG *orderingTable, u8 *packetCursor);

extern DRAWENV *g_battleUiDrawEnv;
extern u32 g_battleLastDisplayVSync;

u32 GetBattleLastDisplayVSync(void);
void SetBattlePendingDisplayEnv(DISPENV *displayEnv);
DISPENV *GetBattlePendingDisplayEnv(void);
void SetBattleUiDrawEnv(DRAWENV *drawEnv);
void SeedBattleUiRandom(s32 seed);
void SetBattleUiSpriteColorCode(u32 colorValue);

s32 GetBattleTargetSelectionNumber(void);
void SetBattleAtbWaitRequest(s32 requested);

s32 GetBattleEscapeInputCounter(void);

s32 IsBattleEscapeInputActive(void);

void UpdateBattleEscapeInput(void);

void ClearBattleEscapeInput(void);
void RenderBattleUiFrame(void);
void UpdateBattleUiAndAtbLogic(void);
void ClearBattleCursorOverlapFlags(void);
void ClearBattleUiPacketReadyFlag(void);

extern u8 g_battleVibrationSuppressed;
void SetBattleVibrationSuppressed(s32 suppressed);
void EnableBattlePauseReverb(s32 reverbChannelMask);
void RestoreBattleAudioAfterPause(s32 unusedReverbChannelMask);
s32 IsBattleUiPaused(void);
s32 IsBattlePauseHelpSuppressed(void);
void ToggleBattleUiPause(void);
u8 *RenderBattleUiIcon(P_TAG *orderingTable, u8 *packetCursor, s32 x, s32 y);

#endif /* BATTLE_BC_OBJECT16_H */
