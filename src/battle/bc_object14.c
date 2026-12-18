#include "common.h"
#include "kernel.h"
#include "item.h"
#include "battle/bc_object14.h"
#include "battle/bc_object10.h"
#include "battle/bc_object12.h"
#include "battle.h"
#include "battle/bc_object1.h"
#include "psxsdk/libgte.h"
#include "psxsdk/libetc.h"
#include "battle/bc_object8.h"
#include "battle/bc_object6.h"
#include "battle/bc_object11.h"
#include "battle/bc_object15.h"
#include "battle/bc_object16.h"
#include "battle/bc_object17.h"
#include "battle/bc_object13.h"
#include "battle/bc_object9.h"
#include "psxsdk/libapi.h"
#include "snd_init.h"

/**
 * @file bc_object14.c
 * @brief Battle action camera selection, resource loading, texture updates, frame rendering.
 */

enum {
    BATTLE_CD_READ_SOUND_PAUSE_MASK =
        (1 << BATTLE_SOUND_GROUP_SFX) | (1 << BATTLE_SOUND_GROUP_STREAM)
};

enum {
    BATTLE_DISPLAY_CENTER_X = 160,
    BATTLE_DISPLAY_CENTER_Y = 108,
    BATTLE_DISPLAY_PROJECTION_DISTANCE = 512,
    BATTLE_DISPLAY_ENABLE_REQUEST_DELAYED = 0x11,
    BATTLE_DISPLAY_DISABLE_REQUEST = 2
};

#define BATTLE_STANDARD_PACKET_BUFFER_SECOND_BANK_START 0x80122000U
#define BATTLE_EXPANDED_PACKET_BUFFER_SECOND_BANK_START 0x801C4000U

enum {
    BATTLE_SCENE_RESERVED_03EB = 0x03EB,
    BATTLE_SCENE_NORG = 0x003F
};

enum {
    BATTLE_STAGE_BALAMB_GARDEN_OUTER_CORRIDOR = 0x0B,
    BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_FIRST = 0x98,
    BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_COUNT = 5,
    BATTLE_CAMERA_FREQUENCY_LEVEL_COUNT = 5,
    BATTLE_CAMERA_TRIGGER_THRESHOLD = 0x100,
    BATTLE_CAMERA_REQUEST_NONE = 0,
    BATTLE_CAMERA_REQUEST_REQUIRED = 1
};

enum {
    BATTLE_CAMERA_SELECTION_DISABLED = 0xFF,
    BATTLE_CAMERA_SELECTION_FORCE_FLAG = 0x80,
    BATTLE_CAMERA_ENEMY_ATTACK_RANDOM_RANGE = 193
};

enum {
    BATTLE_CAMERA_SELECTION_ID_MASK = 0x7F,
    BATTLE_ACTION_CAMERA_STEP_RANDOM_MASK = 3,
    BATTLE_ACTION_CAMERA_MIN_STEP = 2,
    BATTLE_ACTION_CAMERA_PAIR_BIT = 1,
    BATTLE_ACTION_CAMERA_SPECIAL_PAIR_BASE = 6,
    BATTLE_CAMERA_SCRIPT_ALTERNATE_SELECTION = 8,
    BATTLE_ACTION_CAMERA_EVEN_VARIANT_MASK = BATTLE_MODEL_FLAG_HP_CRITICAL |
        BATTLE_MODEL_FLAG_POISON | BATTLE_MODEL_FLAG_SLEEP | BATTLE_MODEL_FLAG_CURSE
};

enum {
    BATTLE_VICTORY_ACTOR_CAMERA_THRESHOLD = 0x2000,
    BATTLE_VICTORY_ACTOR_CAMERA_BASE = 0x16,
    BATTLE_VICTORY_ACTOR_CAMERA_VARIANT_MASK = 1
};

enum { BATTLE_RESOURCE_LOAD_PENDING = -1 };

enum {
    BATTLE_DYNAMIC_TEXTURE_SLOT_COUNT = 12,
    BATTLE_DYNAMIC_TEXTURE_ENTRY_ABSENT = 0,
    BATTLE_DYNAMIC_TEXTURE_VRAM_ROWS_PER_COLUMN = 2,
    BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_MASK = BATTLE_DYNAMIC_TEXTURE_VRAM_ROWS_PER_COLUMN - 1,
    BATTLE_DYNAMIC_TEXTURE_VRAM_BASE_X = 0x280,
    BATTLE_DYNAMIC_TEXTURE_VRAM_COLUMN_WIDTH = 0x40,
    BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_SHIFT = 7,
    BATTLE_DYNAMIC_TEXTURE_FRAME_SHIFT = 3,
    BATTLE_DYNAMIC_TEXTURE_FRAME_UNIT = 1 << BATTLE_DYNAMIC_TEXTURE_FRAME_SHIFT
};

enum {
    BATTLE_STAGE_TEXTURE_ANIMATION_ABSENT = 0,
    BATTLE_STAGE_TEXTURE_VRAM_BASE_Y = 0x100,
    BATTLE_STAGE_TEXTURE_FRAME_SHIFT = 3
};

enum {
    BATTLE_EFFECT_FIXED_SHIFT = 12,
    BATTLE_ENTITY_FADE_ONE = 1 << BATTLE_EFFECT_FIXED_SHIFT,
    BATTLE_ENTITY_FADE_FRAMES = 15,
    BATTLE_ENTITY_FADE_SCRATCH_BYTES = 8,
    BATTLE_ENTITY_FADE_MAX_INTENSITY = 255,
    BATTLE_ENTITY_FADE_SHADOW_CODE = 0x32,
    BATTLE_ENTITY_FADE_QUARTER_TURN_DIVISOR = 4
};

enum {
    BATTLE_ENTITY_REMOVAL_INITIAL_FRAME = 0
};

enum {
    BATTLE_MODEL_FLASH_WHITE = 0xFF,
    BATTLE_MODEL_FLASH_BLEND_SHIFT = BATTLE_EFFECT_FIXED_SHIFT - 1,
    BATTLE_MODEL_FLASH_BLEND_FRAMES = 2,
    BATTLE_MODEL_FLASH_INTERVAL_RANGE = 15,
    BATTLE_MODEL_FLASH_MIN_INTERVAL = 1,
    BATTLE_COVER_HOLD_FRAMES = 15,
    BATTLE_COVER_RETURN_FRAMES = 2,
    BATTLE_COVER_RETURN_HEIGHT = 100
};

enum {
    BATTLE_HUD_ORDERING_TABLE_INDEX = 2,
    BATTLE_ORDERING_TABLE_ENTRY_COUNT = 0x1122,
    BATTLE_DISPLAY_MASK_DELAY_THRESHOLD = 0x11,
    BATTLE_DISPLAY_MASK_DELAY_STEP = 0x10,
    BATTLE_DISPLAY_MASK_VISIBLE_BIT = 1,
    BATTLE_VSYNC_TIMING_QUERY = 1,
    BATTLE_DRAW_SYNC_WAIT = 0,
    BATTLE_GPU_MASK_BIT_ENABLE = 1
};

enum {
    BATTLE_FRAME_BUFFER_WIDTH = BATTLE_DISPLAY_CENTER_X * 2,
    BATTLE_FRAME_BUFFER_HEIGHT = BATTLE_DISPLAY_CENTER_Y * 2,
    BATTLE_DISPLAY_SCREEN_Y = 12,
    BATTLE_DISPLAY_SCREEN_WIDTH = 256
};

enum {
    BATTLE_FLASH_SEMITRANSPARENT_TILE_CODE = 0x62000000,
    BATTLE_FLASH_TILE_WIDTH = 160,
    BATTLE_FLASH_TILE_HEIGHT = 8,
    BATTLE_FLASH_TILE_ROWS = 27,
    BATTLE_FLASH_TILE_WORD_COUNT = 3,
    BATTLE_FLASH_TILE_HEIGHT_MASK = 0xFFFF0000,
    BATTLE_FLASH_TILE_SIZE = (BATTLE_FLASH_TILE_HEIGHT << 16) | BATTLE_FLASH_TILE_WIDTH,
    BATTLE_FLASH_DURATION_MASK = 0xF,
    BATTLE_FLASH_HOLD_SHIFT = 4,
    BATTLE_FLASH_FADE_OUT_SHIFT = 8,
    BATTLE_FLASH_COMPLETE = -1
};

enum { BATTLE_EFFECT_MESH_COUNT = 11 };

static void UpdateBattleEntitySineFadeIn(BattleEffectSlot *slot);
static void UpdateBattleEntityLinearFadeIn(BattleEffectSlot *slot);
static void SetBattleCdReadPause(s32 enabled);
static void SetBattleScreenTint(s32 tintLevel, u32 packedColor);

typedef struct {
    u16 baseIncrement;
    u16 randomRange;
} BattleCameraTriggerFrequency;


union BattleOrderingTable {
    BattleGfx graphics;
    u32 entries[BATTLE_ORDERING_TABLE_ENTRY_COUNT];
};

extern BattleEffectMesh *g_battleEffectMeshData[BATTLE_EFFECT_MESH_COUNT];
extern u8 g_battleDisplayMaskRequest;
extern DVECTOR g_battleGeomOffsetDelta;
extern BattleCameraTriggerFrequency g_battleCameraTriggerFrequencies[BATTLE_CAMERA_FREQUENCY_LEVEL_COUNT];
extern u16 g_battleEnemyAttackCameraChanceBase[BATTLE_CAMERA_FREQUENCY_LEVEL_COUNT];
extern CVECTOR g_battleEntityRedFadeColor;
extern u32 g_battleFrameVSyncInterval;
extern s32 g_battleLastRenderVSync;
extern DISPENV g_battleDisplayEnvironments[BATTLE_FRAME_BUFFER_COUNT];
extern DR_STP g_battleVramMaskBitPacket;
extern union BattleOrderingTable g_battleFrameOrderingTables[BATTLE_FRAME_BUFFER_COUNT];
extern u8 g_battleStandardPacketBuffer[];
/* This file uses the loaded overlay address as a raw packet buffer. */
extern u8 func_801A0000[];

u8 ShouldTriggerBattleActionCamera(
    BattleEffectSlot *actorSlot,
    s32 targetMask
) {
    BattleCameraTriggerFrequency *frequencyTable;
    s32 triggerAccumulator;

    if (g_battleConfig.battleSceneId == BATTLE_SCENE_RESERVED_03EB ||
        g_battleConfig.battleSceneId == BATTLE_SCENE_NORG) {
        if ((targetMask & ~BATTLE_PARTY_TARGET_MASK) != 0) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }
    }

    if (g_battleStageModelTints[0].control.fields.stageOverlayId == BATTLE_STAGE_BALAMB_GARDEN_OUTER_CORRIDOR ||
        (u8)(g_battleStageModelTints[0].control.fields.stageOverlayId -
             BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_FIRST) <
            BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_COUNT) {
        return BATTLE_CAMERA_REQUEST_NONE;
    }

    if (g_battleActionCameraMode == BATTLE_CAMERA_MODE_ALWAYS) {
        return BATTLE_CAMERA_REQUEST_REQUIRED;
    }

    frequencyTable = g_battleCameraTriggerFrequencies;

    triggerAccumulator =
        actorSlot->cameraAnimationTriggerAccumulator +
        frequencyTable[g_battleCameraFrequencyIndex].baseIncrement;

    if (frequencyTable[g_battleCameraFrequencyIndex].randomRange != 0) {
        triggerAccumulator +=
            (u32)NextSharedRandom15Bit() %
            frequencyTable[g_battleCameraFrequencyIndex].randomRange;
    }

    actorSlot->cameraAnimationTriggerAccumulator = triggerAccumulator;

    return triggerAccumulator >= BATTLE_CAMERA_TRIGGER_THRESHOLD;
}


s32 ShouldRequestBattleActionCamera(BattleActionCommand *command, s32 targetMask) {
    BattleEffectSlot *slot;
    struct BattleModelResource *modelResource;

    slot = &g_battleEntitySlots[command->actorSlotIndex];
    modelResource = slot->modelResource;

    switch (command->commandType) {
    case BATTLE_COMMAND_DRAW:
        if (command->effectId == BATTLE_DRAW_STOCK_EFFECT_ID) {
            g_battleStateFlags |= BATTLE_ACTION_FLAG_DRAW_STOCK;
        }

    case BATTLE_COMMAND_MAGIC:
    case BATTLE_COMMAND_MAD_RUSH:
    case BATTLE_COMMAND_TREATMENT:
    case BATTLE_COMMAND_RECOVER:
    case BATTLE_COMMAND_REVIVE:
    case BATTLE_COMMAND_CARD:
    case BATTLE_COMMAND_DOOM:
    case BATTLE_COMMAND_KAMIKAZE:
    case BATTLE_COMMAND_ABSORB:
    case BATTLE_COMMAND_LV_DOWN:
    case BATTLE_COMMAND_LV_UP:
        if (g_battleActionCameraMode == BATTLE_CAMERA_MODE_DISABLED) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }

        if (modelResource->cameraAnimationCollection == 0) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }

        return ShouldTriggerBattleActionCamera(slot, targetMask);

    case BATTLE_COMMAND_ENEMY_ATTACK:
        if (command->cameraAnimationSelection ==
            BATTLE_CAMERA_SELECTION_DISABLED) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }

        if (g_battleActionCameraMode == BATTLE_CAMERA_MODE_DISABLED) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }

        if (modelResource->cameraAnimationCollection == 0) {
            return BATTLE_CAMERA_REQUEST_NONE;
        }

        if (command->cameraAnimationSelection &
            BATTLE_CAMERA_SELECTION_FORCE_FLAG) {
            return BATTLE_CAMERA_REQUEST_REQUIRED;
        }

        return g_battleEnemyAttackCameraChanceBase[g_battleCameraFrequencyIndex] +
            ((u32)NextSharedRandom15Bit() %
             BATTLE_CAMERA_ENEMY_ATTACK_RANDOM_RANGE) >=
            BATTLE_CAMERA_TRIGGER_THRESHOLD;

    case BATTLE_COMMAND_RENZOKUKEN:
    case BATTLE_COMMAND_DUEL:
    case BATTLE_COMMAND_SHOT:
    case BATTLE_COMMAND_BLUE_MAGIC:
    case BATTLE_COMMAND_SLOT:
    case BATTLE_COMMAND_FIRE_CROSS:
    case BATTLE_COMMAND_SORCERY:
    case BATTLE_COMMAND_COMBINE:
    case BATTLE_COMMAND_DESPERADO:
    case BATTLE_COMMAND_BLOOD_PAIN:
    case BATTLE_COMMAND_MASSIVE_ANCHOR:
    case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
    case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
    case BATTLE_COMMAND_TYPE_GF_SUMMON:
        return BATTLE_CAMERA_REQUEST_REQUIRED;

    default:
        return BATTLE_CAMERA_REQUEST_NONE;
    }
}

void StartBattleActionCamera(BattleActionCommand *command, u8 cameraRequested) {
    s32 specialCameraVariant;
    s32 slotCameraVariant;
    BattleEffectSlot *actorSlot;
    BattleEffectSlot *targetSlot;
    struct BattleModelResource *actorModel;
    s32 animationIndex;
    u8 monsterAnimationId;

    g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = BATTLE_CAMERA_SELECTION_NONE;
    if (!cameraRequested) {
        return;
    }

    actorSlot = &g_battleEntitySlots[command->actorSlotIndex];
    g_battleCameraAnimationFlags.value |= BATTLE_CAMERA_ANIMATION_ACTION_FLAG;
    actorModel = actorSlot->modelResource;
    targetSlot = &g_battleEntitySlots[g_battleActionTargetSlotIndex];

    switch (command->commandType) {
    case BATTLE_COMMAND_MAGIC:
    case BATTLE_COMMAND_DRAW:
    case BATTLE_COMMAND_MAD_RUSH:
    case BATTLE_COMMAND_TREATMENT:
    case BATTLE_COMMAND_RECOVER:
    case BATTLE_COMMAND_REVIVE:
    case BATTLE_COMMAND_CARD:
    case BATTLE_COMMAND_DOOM:
    case BATTLE_COMMAND_ABSORB:
    case BATTLE_COMMAND_LV_DOWN:
    case BATTLE_COMMAND_LV_UP:
        if (GetBattleTargetSelectionNumber() == BATTLE_CAMERA_RESET_TARGET_SELECTION) {
            g_battleCameraAnimationFlags.value &= ~BATTLE_CAMERA_ANIMATION_ACTION_FLAG;
            break;
        }
        if (actorSlot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
            animationIndex = (actorSlot->actionCameraVariant +
                ((u32)NextSharedRandom15Bit() & BATTLE_ACTION_CAMERA_STEP_RANDOM_MASK) +
                BATTLE_ACTION_CAMERA_MIN_STEP) % BATTLE_ACTION_CAMERA_VARIANT_COUNT;
            if (g_battleActionTargetCount >= BATTLE_ACTION_MULTI_TARGET_COUNT ||
                (targetSlot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT &&
                 (targetSlot->modelFlags & BATTLE_ACTION_CAMERA_EVEN_VARIANT_MASK))) {
                animationIndex &= ~BATTLE_ACTION_CAMERA_PAIR_BIT;
            }
            g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] =
                actorSlot->actionCameraVariant = animationIndex;
        } else {
            animationIndex = 1;
            if (actorSlot->scriptState->defaultScriptId == BATTLE_ANIMATION_SCRIPT_IDLE) {
                animationIndex = command->animationSequenceId != BATTLE_ANIMATION_SEQUENCE_CAST;
            }
            g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] =
                BATTLE_CAMERA_SCRIPT_ALTERNATE_SELECTION;
        }
        if (command->commandType == BATTLE_COMMAND_DRAW && command->effectId == BATTLE_DRAW_STOCK_EFFECT_ID) {
            g_battleCameraAnimationFlags.value &= ~BATTLE_CAMERA_ANIMATION_ACTION_FLAG;
            break;
        }
        StartBattleCameraAnimation(actorModel->cameraAnimationCollection, animationIndex);
        break;

    case BATTLE_COMMAND_RENZOKUKEN:
    case BATTLE_COMMAND_DUEL:
    case BATTLE_COMMAND_SHOT:
    case BATTLE_COMMAND_BLUE_MAGIC:
    case BATTLE_COMMAND_FIRE_CROSS:
    case BATTLE_COMMAND_SORCERY:
    case BATTLE_COMMAND_COMBINE:
    case BATTLE_COMMAND_DESPERADO:
    case BATTLE_COMMAND_BLOOD_PAIN:
    case BATTLE_COMMAND_MASSIVE_ANCHOR:
    case BATTLE_COMMAND_KAMIKAZE:
    case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
        specialCameraVariant = NextSharedRandom15Bit() & BATTLE_ACTION_CAMERA_PAIR_BIT;
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = specialCameraVariant;
        StartBattleCameraAnimation(actorModel->cameraAnimationCollection,
            specialCameraVariant | BATTLE_ACTION_CAMERA_SPECIAL_PAIR_BASE);
        if (command->abilityId == BATTLE_RENZOKUKEN_WITH_FINISHER) {
            g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_FINISHER_PENDING] = 1;
        } else {
            g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_FINISHER_PENDING] = 0;
        }
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        break;

    case BATTLE_COMMAND_SLOT:
        slotCameraVariant = NextSharedRandom15Bit() & BATTLE_ACTION_CAMERA_PAIR_BIT;
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = slotCameraVariant;
        StartBattleCameraAnimation(actorModel->cameraAnimationCollection,
            slotCameraVariant | BATTLE_ACTION_CAMERA_SPECIAL_PAIR_BASE);
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] =
            BATTLE_CAMERA_SCRIPT_ALTERNATE_SELECTION;
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        break;

    case BATTLE_COMMAND_ENEMY_ATTACK:
        if (command->cameraAnimationSelection & BATTLE_CAMERA_SELECTION_FORCE_FLAG) {
            g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        } else if (GetBattleTargetSelectionNumber() == BATTLE_CAMERA_RESET_TARGET_SELECTION) {
            g_battleCameraAnimationFlags.value &= ~BATTLE_CAMERA_ANIMATION_ACTION_FLAG;
            break;
        }
        monsterAnimationId = command->cameraAnimationSelection & BATTLE_CAMERA_SELECTION_ID_MASK;
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = monsterAnimationId;
        StartBattleCameraAnimation(actorModel->cameraAnimationCollection,
            g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX]);
        break;

    case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
    case BATTLE_COMMAND_TYPE_GF_SUMMON:
        animationIndex = (actorSlot->actionCameraVariant +
            ((u32)NextSharedRandom15Bit() & BATTLE_ACTION_CAMERA_STEP_RANDOM_MASK) +
            BATTLE_ACTION_CAMERA_MIN_STEP) % BATTLE_ACTION_CAMERA_VARIANT_COUNT;
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] =
            actorSlot->actionCameraVariant = animationIndex;
        StartBattleCameraAnimation(actorModel->cameraAnimationCollection, animationIndex);
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        break;
    }
}

void StartBattleVictoryCamera(u8 *cameraData) {
    if (g_battleActionCameraMode == BATTLE_CAMERA_MODE_DISABLED ||
        g_battleActionCameraMode == BATTLE_CAMERA_MODE_PRESERVE_ANIMATION) {
        return;
    }

    if (g_battleStageModelTints[0].control.fields.stageOverlayId == BATTLE_STAGE_BALAMB_GARDEN_OUTER_CORRIDOR ||
        (u8)(g_battleStageModelTints[0].control.fields.stageOverlayId -
             BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_FIRST) <
            BATTLE_STAGE_BALAMB_GARDEN_EXTERNAL_CORRIDOR_COUNT) {
        return;
    }

    if (g_battleLastActionActorSlotIndex < BATTLE_PARTY_SLOT_COUNT &&
        (g_battleEntitySlots[g_battleLastActionActorSlotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
        !(g_battleEntitySlots[g_battleLastActionActorSlotIndex].modelFlags & BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK) &&
        (u32)NextSharedRandom15Bit() < BATTLE_VICTORY_ACTOR_CAMERA_THRESHOLD) {
        InitializeBattleActorTargetTransforms(
            g_battleLastActionActorSlotIndex, 1 << g_battleLastActionActorSlotIndex
        );
        StartBattleCameraAnimation(
            g_battleEntitySlots[g_battleLastActionActorSlotIndex].modelResource->cameraAnimationCollection,
            (NextSharedRandom15Bit() & BATTLE_VICTORY_ACTOR_CAMERA_VARIANT_MASK) | BATTLE_VICTORY_ACTOR_CAMERA_BASE
        );
    } else {
        BindBattleCameraScriptData(cameraData);
    }
}

static void RecordBattleResourceFileSize(s32 fileSize) {
    g_battleResourceLoadResult = fileSize;
}

void RequestUncompressedBattleResourceLoad(s32 resourceIndex, u8 *destination) {
    g_battleResourceLoadResult = BATTLE_RESOURCE_LOAD_PENDING;
    StartBattleResourceRead(resourceIndex, destination, BATTLE_CD_READ_UNCOMPRESSED, RecordBattleResourceFileSize);
}

void RequestCompressedBattleResourceLoad(s32 resourceIndex, u8 *destination) {
    g_battleResourceLoadResult = BATTLE_RESOURCE_LOAD_PENDING;
    StartBattleResourceRead(resourceIndex, destination, BATTLE_CD_READ_COMPRESSED, RecordBattleResourceFileSize);
}

static void SetBattleCdReadPause(s32 enabled) {
    if (enabled) {
        EnterCriticalSection();

        g_battlePausedSoundGroupMask |= BATTLE_CD_READ_SOUND_PAUSE_MASK;

        sndEnableReverb(BATTLE_SOUND_GROUP_SFX);
        sndEnableReverb(BATTLE_SOUND_GROUP_STREAM);

        ExitCriticalSection();
        SetBattleCameraScriptPaused(1);

        g_battleStateFlags |= BATTLE_STATE_PAUSED_FOR_CD_READ;
    } else {
        EnterCriticalSection();

        sndDisableReverb(BATTLE_SOUND_GROUP_SFX);
        sndDisableReverb(BATTLE_SOUND_GROUP_STREAM);

        g_battlePausedSoundGroupMask &= ~BATTLE_CD_READ_SOUND_PAUSE_MASK;

        ExitCriticalSection();
        SetBattleCameraScriptPaused(0);

        g_battleStateFlags &= ~BATTLE_STATE_PAUSED_FOR_CD_READ;
    }
}

s32 WaitForBattleResourceLoad(void) {
    if (g_battleResourceLoadResult < 0) {
        EnterCriticalSection();
        sndEnableReverb(BATTLE_SOUND_GROUP_SFX);
        sndEnableReverb(BATTLE_SOUND_GROUP_STREAM);
        ExitCriticalSection();

        while (g_battleResourceLoadResult < 0) {
            UpdateBattleCdRead();
        }

        EnterCriticalSection();
        sndDisableReverb(BATTLE_SOUND_GROUP_SFX);
        sndDisableReverb(BATTLE_SOUND_GROUP_STREAM);
        ExitCriticalSection();
    }

    return g_battleResourceLoadResult;
}

s32 PollBattleResourceLoad(void) {
    const volatile s32 *loadResult = &g_battleResourceLoadResult;
    s32 currentResult = *loadResult;

    if (currentResult < 0) {
        if (g_battleStateFlags & BATTLE_STATE_PAUSED_FOR_CD_READ) {
            return BATTLE_RESOURCE_LOAD_PENDING;
        }
        SetBattleCdReadPause(1);
        return BATTLE_RESOURCE_LOAD_PENDING;
    }

    if (g_battleStateFlags & BATTLE_STATE_PAUSED_FOR_CD_READ) {
        SetBattleCdReadPause(0);
    }
    return *loadResult;
}

typedef struct {
    u8 u;
    u8 v;
} BattleTextureCoord;

typedef struct {
    u8 textureSlotIndex;
    u8 destinationU;
    u8 destinationV;
    u8 width;
    u8 height;
    u8 extraSpriteCount;
    u8 animationSpeed;
    u8 frameCounter;
    BattleTextureCoord spriteCoords[0];
} BattleDynamicTextureEntry;

void CopyBattleModelDynamicTextureSprite(BattleEffectSlot *slot, s32 entryIndex, s32 spriteIndex) {
    struct BattleModelResource *modelResource;
    BattleDynamicTextureTable *textureTable;
    BattleDynamicTextureEntry *textureEntry;
    BattleTextureCoord *spriteCoord;
    RECT sourceRect;
    s32 textureSlot;
    s32 slotIndex;
    s32 textureBaseX;
    s32 textureBaseY;
    u16 textureSlotMask;

    if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) == 0) {
        return;
    }

    modelResource = slot->modelResource;
    textureTable = modelResource->dynamicTextureTable;

    if (textureTable == NULL || textureTable->entryOffsets[entryIndex] == BATTLE_DYNAMIC_TEXTURE_ENTRY_ABSENT) {
        return;
    }

    textureEntry = (BattleDynamicTextureEntry *)&textureTable->bytes[textureTable->entryOffsets[entryIndex]];

    spriteCoord = &textureEntry->spriteCoords[spriteIndex];

    textureSlotMask = modelResource->textureSlotMask;
    textureSlot = textureEntry->textureSlotIndex;

    for (slotIndex = 0;
         slotIndex < BATTLE_DYNAMIC_TEXTURE_SLOT_COUNT;
         slotIndex++) {
        if ((textureSlotMask >> slotIndex) & 1) {
            textureSlot--;

            if (textureSlot == -1) {
                textureSlot = slotIndex;
                break;
            }
        }
    }

    textureBaseX =
        (textureSlot / BATTLE_DYNAMIC_TEXTURE_VRAM_ROWS_PER_COLUMN) * BATTLE_DYNAMIC_TEXTURE_VRAM_COLUMN_WIDTH +
        BATTLE_DYNAMIC_TEXTURE_VRAM_BASE_X;

    textureBaseY =
        (textureSlot & BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_MASK) << BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_SHIFT;

    sourceRect.x = spriteCoord->u + textureBaseX;
    sourceRect.y = spriteCoord->v + textureBaseY;
    sourceRect.w = textureEntry->width;
    sourceRect.h = textureEntry->height;

    QueueBattleVramImageCopy(
        &sourceRect,
        textureEntry->destinationU + textureBaseX,
        textureEntry->destinationV + textureBaseY
    );
}

void ScrollBattleModelDynamicTextureUp(BattleEffectSlot *slot, s32 entryIndex, s32 rowCount) {
    struct BattleModelResource *modelResource = slot->modelResource;
    BattleDynamicTextureTable *textureTable = modelResource->dynamicTextureTable;
    BattleDynamicTextureEntry *textureEntry;
    RECT sourceRect;
    s32 textureSlot;
    s32 slotIndex;
    s32 textureBaseX;
    s32 textureBaseY;
    u16 textureSlotMask;
    s16 destinationY;

    if (textureTable == NULL || textureTable->entryOffsets[entryIndex] == BATTLE_DYNAMIC_TEXTURE_ENTRY_ABSENT) {
        return;
    }

    textureEntry = (BattleDynamicTextureEntry *)&textureTable->bytes[textureTable->entryOffsets[entryIndex]];
    textureSlotMask = modelResource->textureSlotMask;
    textureSlot = textureEntry->textureSlotIndex;
    for (slotIndex = 0; slotIndex < BATTLE_DYNAMIC_TEXTURE_SLOT_COUNT; slotIndex++) {
        if ((textureSlotMask >> slotIndex) & 1) {
            if (--textureSlot == -1) {
                textureSlot = slotIndex;
                break;
            }
        }
    }

    textureBaseX = (textureSlot / BATTLE_DYNAMIC_TEXTURE_VRAM_ROWS_PER_COLUMN) * BATTLE_DYNAMIC_TEXTURE_VRAM_COLUMN_WIDTH + BATTLE_DYNAMIC_TEXTURE_VRAM_BASE_X;
    textureBaseY = (textureSlot & BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_MASK) << BATTLE_DYNAMIC_TEXTURE_VRAM_ROW_SHIFT;
    sourceRect.x = textureEntry->destinationU + textureBaseX;
    sourceRect.y = textureEntry->destinationV + textureBaseY;
    sourceRect.w = textureEntry->width;
    sourceRect.h = textureEntry->height;
    destinationY = sourceRect.y - rowCount;
    QueueBattleVramImageCopy(&sourceRect, sourceRect.x, destinationY);

    sourceRect.y -= rowCount;
    sourceRect.h = rowCount;
    destinationY = textureEntry->destinationV + textureBaseY + textureEntry->height - rowCount;
    QueueBattleVramImageCopy(&sourceRect, sourceRect.x, destinationY);
}

void StepBattleModelDynamicTexture(BattleEffectSlot *slot, s32 entryIndex) {
    BattleDynamicTextureTable *textureTable = slot->modelResource->dynamicTextureTable;
    BattleDynamicTextureEntry *textureEntry;
    s32 previousSpriteIndex;
    s32 spriteIndex;

    if (textureTable == NULL || textureTable->entryOffsets[entryIndex] == BATTLE_DYNAMIC_TEXTURE_ENTRY_ABSENT) {
        return;
    }

    textureEntry = (BattleDynamicTextureEntry *)&textureTable->bytes[textureTable->entryOffsets[entryIndex]];
    if (textureEntry->extraSpriteCount != 0) {
        if (textureEntry->animationSpeed != BATTLE_DYNAMIC_TEXTURE_FRAME_UNIT) {
            previousSpriteIndex = textureEntry->frameCounter >> BATTLE_DYNAMIC_TEXTURE_FRAME_SHIFT;
            textureEntry->frameCounter = (textureEntry->frameCounter + textureEntry->animationSpeed) %
                ((textureEntry->extraSpriteCount + 1) << BATTLE_DYNAMIC_TEXTURE_FRAME_SHIFT);
            spriteIndex = textureEntry->frameCounter >> BATTLE_DYNAMIC_TEXTURE_FRAME_SHIFT;
        } else {
            previousSpriteIndex = textureEntry->frameCounter;
            textureEntry->frameCounter = (textureEntry->frameCounter + 1) % (textureEntry->extraSpriteCount + 1);
            spriteIndex = textureEntry->frameCounter;
        }
        if (spriteIndex != previousSpriteIndex) {
            CopyBattleModelDynamicTextureSprite(slot, entryIndex, spriteIndex);
        }
    } else {
        ScrollBattleModelDynamicTextureUp(slot, entryIndex, textureEntry->animationSpeed);
    }
}

typedef struct {
    RECT destination;
    u8 extraFrameCount;
    u8 animationStep;
    u16 framePositionFixed;
    DVECTOR frameSources[0];
} BattleStageTextureAnimation;

/* Offsets are measured in halfwords from the start of the stage texture table. */
typedef union {
    u16 halfwords[1];
    u16 animationOffsetsInHalfwords[1];
} BattleStageTextureAnimationTable;

static void CopyBattleStageTextureFrame(BattleStageTextureAnimationTable *textureTable, s32 textureIndex, s32 frameIndex) {
    BattleStageTextureAnimation *animation;
    DVECTOR *frameSource;
    RECT sourceRect;
    s16 destinationY;

    if (textureTable->animationOffsetsInHalfwords[textureIndex] != BATTLE_STAGE_TEXTURE_ANIMATION_ABSENT) {
        animation = (BattleStageTextureAnimation *)&textureTable->halfwords[textureTable->animationOffsetsInHalfwords[textureIndex]];
        frameSource = &animation->frameSources[frameIndex];
        sourceRect.x = frameSource->vx;
        sourceRect.y = frameSource->vy + BATTLE_STAGE_TEXTURE_VRAM_BASE_Y;
        sourceRect.w = animation->destination.w;
        sourceRect.h = animation->destination.h;
        destinationY = animation->destination.y + BATTLE_STAGE_TEXTURE_VRAM_BASE_Y;
        QueueBattleVramImageCopy(&sourceRect, animation->destination.x, destinationY);
    }
}

static void ScrollBattleStageTextureUp(BattleStageTextureAnimationTable *textureTable, s32 textureIndex, s32 rowCount) {
    BattleStageTextureAnimation *animation;
    RECT sourceRect;
    s16 destinationY;

    if (textureTable->animationOffsetsInHalfwords[textureIndex] != BATTLE_STAGE_TEXTURE_ANIMATION_ABSENT) {
        animation = (BattleStageTextureAnimation *)&textureTable->halfwords[textureTable->animationOffsetsInHalfwords[textureIndex]];
        sourceRect.x = animation->destination.x;
        sourceRect.y = animation->destination.y + BATTLE_STAGE_TEXTURE_VRAM_BASE_Y;
        sourceRect.w = animation->destination.w;
        sourceRect.h = animation->destination.h;
        destinationY = sourceRect.y - rowCount;
        QueueBattleVramImageCopy(&sourceRect, animation->destination.x, destinationY);
        sourceRect.y -= rowCount;
        sourceRect.h = rowCount;
        destinationY = animation->destination.y + BATTLE_STAGE_TEXTURE_VRAM_BASE_Y +
                       animation->destination.h - rowCount;
        QueueBattleVramImageCopy(&sourceRect, animation->destination.x, destinationY);
    }
}

void UpdateBattleStageTextureAnimation(BattleStageTextureAnimationTable *textureTable, s32 textureIndex) {
    BattleStageTextureAnimation *animation;
    s32 previousFrame;
    s32 nextFrame;

    if (textureTable->animationOffsetsInHalfwords[textureIndex] != BATTLE_STAGE_TEXTURE_ANIMATION_ABSENT) {
        animation = (BattleStageTextureAnimation *)&textureTable->halfwords[textureTable->animationOffsetsInHalfwords[textureIndex]];
        if (animation->extraFrameCount != 0) {
            previousFrame = animation->framePositionFixed >> BATTLE_STAGE_TEXTURE_FRAME_SHIFT;
            animation->framePositionFixed =
                (animation->framePositionFixed + animation->animationStep) %
                ((animation->extraFrameCount + 1) << BATTLE_STAGE_TEXTURE_FRAME_SHIFT);
            nextFrame = animation->framePositionFixed >> BATTLE_STAGE_TEXTURE_FRAME_SHIFT;
            if (nextFrame != previousFrame) {
                CopyBattleStageTextureFrame(textureTable, textureIndex, nextFrame);
            }
        } else {
            ScrollBattleStageTextureUp(textureTable, textureIndex, animation->animationStep);
        }
    }
}

s32 IsBattleEntityAnimationPending(BattleEffectSlot *slot, u32 excludedModelFlags, u32 excludedScriptFlags) {
    if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE) {
        goto failure;
    }

    if (slot->modelFlags & excludedModelFlags) {
        goto failure;
    }

    if (slot->effectState != BATTLE_SLOT_EFFECT_STATE_NONE) {
        goto success;
    }

    if (slot->scriptState->flags & excludedScriptFlags) {
        goto failure;
    }

success:
    return 1;

failure:
    return 0;
}

s32 IsAnyBattleEntityAnimationPending(u32 excludedModelFlags, u32 excludedScriptFlags) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        BattleEffectSlot *slot = &g_battleEntitySlots[slotIndex];

        if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
            IsBattleEntityAnimationPending(slot, excludedModelFlags, excludedScriptFlags)) {
            return 1;
        }
    }

    return 0;
}

static s32 UpdateBattleActionAnimationWait(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;

    if (g_battleTargetEffectTaskCount != 0 ||
        IsAnyBattleEntityAnimationPending(BATTLE_MODEL_FLAG_FROZEN_MASK,
                                          BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) ||
        g_battleCameraAnimationFlags.bytes.activeMask != 0) {
        return BATTLE_TASK_RUNNING;
    }

    handler->queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
    return BATTLE_TASK_FINISHED;
}

s32 StartBattleActionAnimationWait(BattleActionQueueEntry *queueEntry) {
    BattleEffectHandlerState *handler = AllocateBattleActionQueueHandlerTask(UpdateBattleActionAnimationWait);
    handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
    handler->queueEntry = queueEntry;
    return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;
}


static void UpdateBattleEntitySineFadeIn(BattleEffectSlot *slot) {
    union BattleModelColorCode *black = AllocateBattleScratchpad(BATTLE_ENTITY_FADE_SCRATCH_BYTES);
    s32 frame = ++slot->effectFrame;
    s32 progress;

    if (frame < BATTLE_ENTITY_FADE_FRAMES) {
        progress = (frame << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_ENTITY_FADE_FRAMES;
        black->packed = 0;
        SetFarColor(slot->modelColorCode.channels.r, slot->modelColorCode.channels.g, slot->modelColorCode.channels.b);
        DpqColor(&black->channels, rsin(progress / BATTLE_ENTITY_FADE_QUARTER_TURN_DIVISOR),
                 &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        SetFarColor(g_battleDefaultShadowColorCode.r, g_battleDefaultShadowColorCode.g, g_battleDefaultShadowColorCode.b);
        DpqColor(&black->channels, progress, &slot->shadowColorCode.channels);
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = (BATTLE_ENTITY_FADE_MAX_INTENSITY * progress) >> BATTLE_EFFECT_FIXED_SHIFT;
    } else {
        slot->shadowColorCode.channels = g_battleDefaultShadowColorCode;
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        slot->effectFrame++;
    }
    ReleaseBattleScratchpad(BATTLE_ENTITY_FADE_SCRATCH_BYTES);
}

static void UpdateBattleEntityLinearFadeIn(BattleEffectSlot *slot) {
    union BattleModelColorCode *black = AllocateBattleScratchpad(BATTLE_ENTITY_FADE_SCRATCH_BYTES);
    s32 frame = ++slot->effectFrame;
    s32 progress;

    if (frame < BATTLE_ENTITY_FADE_FRAMES) {
        progress = (frame << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_ENTITY_FADE_FRAMES;
        black->packed = 0;
        SetFarColor(slot->modelColorCode.channels.r, slot->modelColorCode.channels.g, slot->modelColorCode.channels.b);
        DpqColor(&black->channels, progress, &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        SetFarColor(g_battleDefaultShadowColorCode.r, g_battleDefaultShadowColorCode.g, g_battleDefaultShadowColorCode.b);
        DpqColor(&black->channels, progress, &slot->shadowColorCode.channels);
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = 0;
    } else {
        slot->shadowColorCode.channels = g_battleDefaultShadowColorCode;
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        slot->effectFrame++;
    }
    ReleaseBattleScratchpad(BATTLE_ENTITY_FADE_SCRATCH_BYTES);
}

void UpdateBattleEntityCosineFadeOut(BattleEffectSlot *slot) {
    s32 frame = slot->effectFrame;
    s32 progress;

    if (frame < BATTLE_ENTITY_FADE_FRAMES) {
        progress = (frame << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_ENTITY_FADE_FRAMES;
        SetFarColor(0, 0, 0);
        DpqColor(&g_battleDefaultModelColorCode,
                 BATTLE_ENTITY_FADE_ONE - rcos(progress / BATTLE_ENTITY_FADE_QUARTER_TURN_DIVISOR),
                 &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        SetFarColor(0, 0, 0);
        DpqColor(&g_battleDefaultShadowColorCode, progress, &slot->shadowColorCode.channels);
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = ((-BATTLE_ENTITY_FADE_MAX_INTENSITY * progress) >> BATTLE_EFFECT_FIXED_SHIFT) - 1;
    } else {
        slot->modelColorCode.packed = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDDEN;
        slot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        slot->effectFrame++;
    }
}

void UpdateBattleEntityLinearFadeOut(BattleEffectSlot *slot) {
    s32 frame = slot->effectFrame;
    s32 progress;

    if (frame < BATTLE_ENTITY_FADE_FRAMES) {
        progress = (frame << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_ENTITY_FADE_FRAMES;
        SetFarColor(0, 0, 0);
        DpqColor(&g_battleDefaultModelColorCode, progress, &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        SetFarColor(0, 0, 0);
        DpqColor(&g_battleDefaultShadowColorCode, progress, &slot->shadowColorCode.channels);
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
        slot->fadeOverlayIntensity = 0;
    } else {
        slot->modelColorCode.packed = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDDEN;
        slot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        slot->effectFrame++;
    }
}

void UpdateBattleEntityRedFadeOut(BattleEffectSlot *slot) {
    s32 progress;

    if (slot->effectFrame < BATTLE_ENTITY_FADE_FRAMES) {
        progress = (slot->effectFrame << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_ENTITY_FADE_FRAMES;
        SetFarColor(0, 0, 0);
        DpqColor(&g_battleEntityRedFadeColor, progress, &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        DpqColor(&g_battleDefaultShadowColorCode, progress, &slot->shadowColorCode.channels);
        slot->shadowColorCode.channels.cd = BATTLE_ENTITY_FADE_SHADOW_CODE;
    } else {
        slot->modelColorCode.packed = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDDEN;
        slot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        slot->effectFrame++;
    }
}

void UpdateBattleEntityRemovalState(BattleEffectSlot *slot) {
    if (slot->effectFrame == BATTLE_ENTITY_REMOVAL_INITIAL_FRAME) {
        DeactivateBattleEntity(slot - g_battleEntitySlots);

        if (slot->entityId == BATTLE_ENTITY_ID_C0M127) {
            slot->stateFlags.fields.flags = 0;
            slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
        }

        slot->effectFrame++;
    } else {
        if (GetBattleSoundActiveMaskAndFlags() != 0) {
            return;
        }

        if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            return;
        }

        ReleaseBattleModelResources(slot->modelAnimation.object.mesh);

        slot->stateFlags.fields.flags = 0;
        slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
    }
}

void UpdateBattleEntityWhiteFlash(BattleEffectSlot *slot) {
    if (slot->effectFrame < BATTLE_MODEL_FLASH_BLEND_FRAMES) {
        SetFarColor(BATTLE_MODEL_FLASH_WHITE, BATTLE_MODEL_FLASH_WHITE, BATTLE_MODEL_FLASH_WHITE);
        DpqColor(&slot->modelColorCode.channels, (slot->effectFrame + 1) << BATTLE_MODEL_FLASH_BLEND_SHIFT,
                 &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = 0;
    }
    if (slot->effectFrame != 0) {
        slot->effectFrame--;
    } else {
        slot->effectFrame = (u32)NextSharedRandom15Bit() % BATTLE_MODEL_FLASH_INTERVAL_RANGE + BATTLE_MODEL_FLASH_MIN_INTERVAL;
    }
}

void UpdateBattleCoverStepBack(BattleEffectSlot *slot) {
    s32 frame = slot->effectFrame;
    s32 progress;
    s32 stepDistance;

    if (frame < BATTLE_COVER_HOLD_FRAMES) {
        if (frame == 0) {
            slot->pos.vz = slot->basePosition.vz + BATTLE_COVER_STEP_DISTANCE;
        }
    } else {
        frame -= BATTLE_COVER_HOLD_FRAMES;
        if (frame < BATTLE_COVER_RETURN_FRAMES) {
            progress = ((frame + 1) << BATTLE_EFFECT_FIXED_SHIFT) / BATTLE_COVER_RETURN_FRAMES;
            stepDistance = ((-BATTLE_COVER_STEP_DISTANCE * progress) >> BATTLE_EFFECT_FIXED_SHIFT) + BATTLE_COVER_STEP_DISTANCE;
            slot->pos.vz = slot->basePosition.vz + stepDistance;
            slot->pos.vy = (-BATTLE_COVER_RETURN_HEIGHT * rsin(progress / 2)) >> BATTLE_EFFECT_FIXED_SHIFT;
        } else {
            slot->pos.vz = slot->basePosition.vz;
            slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
        }
    }
    slot->effectFrame++;
}

s32 StartBattleEntityEffect(BattleEffectSlot *slot, s32 effectState) {
    slot->effectState = effectState;
    slot->effectFrame = 0;
    switch (effectState) {
    case BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_FADE_IN:
    case BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_LINEAR_FADE_IN:
        slot->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_HIDDEN;
        slot->stateFlags.fields.secondaryFlags &= ~BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE;
        break;
    case BATTLE_SLOT_EFFECT_STATE_FADE_OUT_AND_REMOVE:
        if (slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_MULTI_TARGET_ACTION) {
            slot->effectState = BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT_AND_REMOVE;
        }
        break;
    case BATTLE_SLOT_EFFECT_STATE_FADE_OUT:
        if (slot->modelFlags & BATTLE_MODEL_FLAG_INVINCIBLE) {
            slot->effectState = BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT;
        }
        break;
    case BATTLE_SLOT_EFFECT_STATE_FADE_IN:
        if (slot->modelFlags & BATTLE_MODEL_FLAG_INVINCIBLE) {
            slot->effectState = BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_IN;
        }
        break;
    }
    return 0;
}

s32 UpdateBattleEntityEffect(BattleEffectSlot *slot) {
    switch (slot->effectState) {
    case BATTLE_SLOT_EFFECT_STATE_FADE_IN:
    case BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_FADE_IN:
        UpdateBattleEntitySineFadeIn(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_FADE_OUT:
        UpdateBattleEntityCosineFadeOut(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_RED_FADE_OUT:
        UpdateBattleEntityRedFadeOut(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_REMOVE_ENTITY:
        UpdateBattleEntityRemovalState(slot);
        if (slot->effectState == BATTLE_SLOT_EFFECT_STATE_NONE) {
            return BATTLE_TASK_FINISHED;
        }
        /* fall through */
    case BATTLE_SLOT_EFFECT_STATE_FADE_OUT_AND_REMOVE:
        UpdateBattleEntityCosineFadeOut(slot);
        goto checkRemoval;
    case BATTLE_SLOT_EFFECT_STATE_ENEMY_DEATH:
        UpdateBattleEntityRedFadeOut(slot);
        goto checkRemoval;
    case BATTLE_SLOT_EFFECT_STATE_WHITE_FLASH:
        UpdateBattleEntityWhiteFlash(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_COVER_STEP_BACK:
        UpdateBattleCoverStepBack(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_IN:
    case BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_LINEAR_FADE_IN:
        UpdateBattleEntityLinearFadeIn(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT:
        UpdateBattleEntityLinearFadeOut(slot);
        break;
    case BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT_AND_REMOVE:
        UpdateBattleEntityLinearFadeOut(slot);
    checkRemoval:
        if (slot->effectState == BATTLE_SLOT_EFFECT_STATE_NONE) {
            StartBattleEntityEffect(slot, BATTLE_SLOT_EFFECT_STATE_REMOVE_ENTITY);
        }
        break;
    }
    return BATTLE_TASK_RUNNING;
}


void InitializeBattleFrameBuffers(void) {
    u8 unusedStackSpace[8];

    SetDefDrawEnv(&g_battleDrawEnvironments[0], 0, 0, BATTLE_FRAME_BUFFER_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);
    SetDefDispEnv(&g_battleDisplayEnvironments[0], BATTLE_FRAME_BUFFER_WIDTH, 0,
                  BATTLE_FRAME_BUFFER_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);
    setRECT(&g_battleDisplayEnvironments[0].screen, 0, BATTLE_DISPLAY_SCREEN_Y,
            BATTLE_DISPLAY_SCREEN_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);

    SetDefDrawEnv(&g_battleDrawEnvironments[1], BATTLE_FRAME_BUFFER_WIDTH, 0,
                  BATTLE_FRAME_BUFFER_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);
    SetDefDispEnv(&g_battleDisplayEnvironments[1], 0, 0, BATTLE_FRAME_BUFFER_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);
    setRECT(&g_battleDisplayEnvironments[1].screen, 0, BATTLE_DISPLAY_SCREEN_Y,
            BATTLE_DISPLAY_SCREEN_WIDTH, BATTLE_FRAME_BUFFER_HEIGHT);

    ClearOTagR(g_battleFrameOrderingTables[0].entries, BATTLE_ORDERING_TABLE_ENTRY_COUNT);
    g_battlePacketCursor = g_battleStandardPacketBuffer;
    g_battleDisplayMaskRequest = 0;
    g_battleFramePackets.graphics = &g_battleFrameOrderingTables[g_battleFrameBufferIndex].graphics;
    ResetBattleVramTransferQueue();
}

void InitializeAndEnableBattleDisplay(void) {
    s32 renderFlags;

    InitGeom();

    g_battleGeomOffsetDelta.vy = 0;
    g_battleGeomOffsetDelta.vx = 0;

    SetGeomOffset(
        BATTLE_DISPLAY_CENTER_X,
        BATTLE_DISPLAY_CENTER_Y
    );

    g_battleProjectionDistance = BATTLE_DISPLAY_PROJECTION_DISTANCE;
    SetGeomScreen(BATTLE_DISPLAY_PROJECTION_DISTANCE);

    renderFlags = g_battleStateFlags;
    g_battleDisplayMaskRequest = BATTLE_DISPLAY_ENABLE_REQUEST_DELAYED;
    g_battleStateFlags = renderFlags | BATTLE_RENDER_FLAG_DISPLAY_ENABLED;
}

void RequestBattleDisplayDisable(const BattleActionQueueEntry *unusedEntry) {
    g_battleDisplayMaskRequest = BATTLE_DISPLAY_DISABLE_REQUEST;
}

void RenderBattleFrame(void) {
    s32 displayMaskRequest;

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_DISPLAY_ENABLED) {
        RenderBattleHudAndUpdateTargetProjections(
            &GetBattleGraphics()->leadingOT[BATTLE_HUD_ORDERING_TABLE_INDEX],
            &g_battleDrawEnvironments[g_battleFrameBufferIndex ^ BATTLE_FRAME_BUFFER_SWAP_MASK],
            g_battleFrameVSyncInterval
        );
    }

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_VRAM_TRANSFER_PASS) {
        VSync(BATTLE_VSYNC_TIMING_QUERY);
        DrawSync(BATTLE_DRAW_SYNC_WAIT);
        VSync(BATTLE_VSYNC_TIMING_QUERY);
    }

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_DISPLAY_ENABLED) {
        PresentBattleFrameAndUpdateVibration(
            g_battleFrameVSyncInterval,
            &g_battleDisplayEnvironments[g_battleFrameBufferIndex ^ BATTLE_FRAME_BUFFER_SWAP_MASK],
            &g_battleDrawEnvironments[g_battleFrameBufferIndex ^ BATTLE_FRAME_BUFFER_SWAP_MASK],
            &g_battleDrawEnvironments[g_battleFrameBufferIndex]
        );

        g_battleLastRenderVSync = VSync(BATTLE_VSYNC_TIMING_QUERY);

        displayMaskRequest = g_battleDisplayMaskRequest;

        if ((u8)displayMaskRequest != 0) {
            if ((u8)displayMaskRequest >= BATTLE_DISPLAY_MASK_DELAY_THRESHOLD) {
                g_battleDisplayMaskRequest =
                    displayMaskRequest -
                    BATTLE_DISPLAY_MASK_DELAY_STEP;
            } else {
                SetDispMask(
                    displayMaskRequest & BATTLE_DISPLAY_MASK_VISIBLE_BIT
                );
                g_battleDisplayMaskRequest = 0;
            }
        }

        ClearImage(
            &g_battleDrawEnvironments[g_battleFrameBufferIndex ^ BATTLE_FRAME_BUFFER_SWAP_MASK].clip,
            0,
            0,
            0
        );
    }

    ProcessBattleMusicCommand();
    ProcessBattleSoundCommandQueue();

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_VRAM_TRANSFER_PASS) {
        ProcessBattleVramTransferQueue();
        SetDrawStp(&g_battleVramMaskBitPacket, BATTLE_GPU_MASK_BIT_ENABLE);
        DrawPrim(&g_battleVramMaskBitPacket);
        DrawSync(BATTLE_DRAW_SYNC_WAIT);
    }

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_DISPLAY_ENABLED) {
        DrawOTag(
            &g_battleFrameOrderingTables[g_battleFrameBufferIndex].entries[BATTLE_ORDERING_TABLE_ENTRY_COUNT - 1]
        );

        SetGeomScreen(g_battleProjectionDistance);

        SetGeomOffset(
            g_battleGeomOffsetDelta.vx + BATTLE_DISPLAY_CENTER_X,
            g_battleGeomOffsetDelta.vy + BATTLE_DISPLAY_CENTER_Y
        );

        g_battleGeomOffsetDelta.vy = 0;
        g_battleGeomOffsetDelta.vx = 0;
    }

    g_battleFrameBufferIndex ^= BATTLE_FRAME_BUFFER_SWAP_MASK;

    ClearOTagR(
        g_battleFrameOrderingTables[g_battleFrameBufferIndex].entries,
        BATTLE_ORDERING_TABLE_ENTRY_COUNT
    );

    if (g_battleStateFlags & BATTLE_RENDER_FLAG_EXPANDED_PACKET_BUFFER) {
        const s32 packetBufferBytes = (s32)g_battleModelAnimationOverrideStorage -
            (s32)BATTLE_EXPANDED_PACKET_BUFFER_SECOND_BANK_START;

        g_battlePacketCursor = func_801A0000 + g_battleFrameBufferIndex * packetBufferBytes;
        g_battlePacketBufferEnd = g_battlePacketCursor + packetBufferBytes;
    } else {
        const s32 packetBufferBytes = (s32)EnterBattleStageOverlay -
            (s32)BATTLE_STANDARD_PACKET_BUFFER_SECOND_BANK_START;

        g_battlePacketCursor = g_battleStandardPacketBuffer + g_battleFrameBufferIndex * packetBufferBytes;
        g_battlePacketBufferEnd = g_battlePacketCursor + packetBufferBytes;
    }

    g_battleFramePackets.graphics = &g_battleFrameOrderingTables[g_battleFrameBufferIndex].graphics;
}

s32 GetRemainingBattlePacketBufferBytes(void) {
    return g_battlePacketBufferEnd - g_battlePacketCursor;
}

typedef struct {
    DR_AREA drawArea;
    DR_OFFSET drawOffset;
} BattleDrawAreaPackets;

u8 *EmitBattleDrawAreaAndOffset(u32 *orderingTableEntry, RECT *drawArea, u8 *packetCursor) {
    BattleDrawAreaPackets *packets = (BattleDrawAreaPackets *)packetCursor;

    SetDrawArea(&packets->drawArea, drawArea);
    AddPrim(orderingTableEntry, &packets->drawArea);
    SetDrawOffset(&packets->drawOffset, (u16 *)&drawArea->x);
    AddPrim(orderingTableEntry, &packets->drawOffset);

    return (u8 *)&packets[1];
}

BattleEffectMesh *GetBattleEffectMeshData(s32 meshIndex) {
    return g_battleEffectMeshData[meshIndex];
}

typedef struct {
    u32 tag;
    u32 colorAndCode;
    u32 packedPosition;
    u32 dimensions;
} BattleFlashTile;

typedef struct {
    BattleTaskHeader header;
    s16 frame;
    s16 packedDurations;
    u8 reserved10[12];
    s16 peakIntensity;
    u8 reserved1E[6];
} BattleScreenFlashTask;

void RenderBattleScreenFlash(u8 red, u8 green, u8 blue) {
    u32 colorAndCode = red | (green << 8) | (blue << 16) | BATTLE_FLASH_SEMITRANSPARENT_TILE_CODE;
    s32 rowIndex;
    u32 packedRowPosition = 0;
    u32 tileSize = BATTLE_FLASH_TILE_SIZE;
    BattleFlashTile *tile = (BattleFlashTile *)g_battlePacketCursor;

    for (rowIndex = 0; rowIndex < BATTLE_FLASH_TILE_ROWS; rowIndex++) {
        setlen(tile, BATTLE_FLASH_TILE_WORD_COUNT);
        tile->colorAndCode = colorAndCode;
        tile->packedPosition = packedRowPosition;
        tile->dimensions = tileSize;
        addPrim(&GetBattleGraphics()->ot[0], tile);
        tile++;

        setlen(tile, BATTLE_FLASH_TILE_WORD_COUNT);
        tile->colorAndCode = colorAndCode;
        tile->packedPosition = packedRowPosition | BATTLE_FLASH_TILE_WIDTH;
        tile->dimensions = tileSize;
        addPrim(&GetBattleGraphics()->ot[0], tile);
        tile++;
        packedRowPosition += tileSize & BATTLE_FLASH_TILE_HEIGHT_MASK;
    }

    g_battlePacketCursor = (u8 *)tile;
}

static s32 UpdateBattleScreenFlash(BattleTaskHeader *taskHeader) {
    BattleScreenFlashTask *task = (BattleScreenFlashTask *)taskHeader;
    s16 durations = task->packedDurations;
    s32 frame = task->frame;
    s32 peakIntensity = task->peakIntensity;
    s32 phaseFrames = durations & BATTLE_FLASH_DURATION_MASK;
    s32 intensity;

    if (frame < phaseFrames) {
        intensity = (peakIntensity / phaseFrames) * frame;
    } else {
        frame -= phaseFrames;
        phaseFrames = (durations >> BATTLE_FLASH_HOLD_SHIFT) & BATTLE_FLASH_DURATION_MASK;
        if (frame < phaseFrames) {
            intensity = peakIntensity;
        } else {
            frame -= phaseFrames;
            phaseFrames = (durations >> BATTLE_FLASH_FADE_OUT_SHIFT) & BATTLE_FLASH_DURATION_MASK;
            if (frame < phaseFrames) {
                intensity = peakIntensity - (peakIntensity / phaseFrames) * frame;
            } else {
                intensity = BATTLE_FLASH_COMPLETE;
            }
        }
    }

    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        task->frame++;
        if (intensity < 0) {
            return BATTLE_TASK_FINISHED;
        }

        RenderBattleScreenFlash(intensity, intensity, intensity);
    }

    return BATTLE_TASK_RUNNING;
}

void StartBattleScreenFlash(s32 fadeInFrames, s32 holdFrames, s32 fadeOutFrames, s32 peakIntensity) {
    BattleScreenFlashTask *task = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, UpdateBattleScreenFlash);

    task->frame = 0;
    task->packedDurations = fadeInFrames | ((u32)holdFrames << BATTLE_FLASH_HOLD_SHIFT) |
                            ((u32)fadeOutFrames << BATTLE_FLASH_FADE_OUT_SHIFT);
    task->peakIntensity = peakIntensity;
}

static void SetBattleScreenTint(s32 tintLevel, u32 packedColor) {
    s32 tintIndex = 0;
    BattleTint *tint = g_battleStageModelTints;
    union BattleTintColor *color = &g_battleStageModelTints[0].color;

    do {
        tint->control.fields.level = tintLevel;
        color->packed = packedColor;
        tintIndex++;
    } while (tintIndex < BATTLE_SCREEN_TINT_COUNT &&
             (tint = &g_battleStageModelTints[tintIndex],
              color = &g_battleStageModelTints[tintIndex].color, 1));
}

void GetBattleEntityAnchorMidpoint(BattleEffectSlot *slot, SVECTOR *midpoint) {
    SVECTOR topAnchor;

    CalculateBattleModelPointWorldPosition(slot, BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0, 0, &topAnchor);
    CalculateBattleModelPointWorldPosition(slot, BATTLE_MODEL_POINT_BOTTOM_ANCHOR, 0, midpoint);

    midpoint->vx = (midpoint->vx + topAnchor.vx) / 2;
    midpoint->vy = (midpoint->vy + topAnchor.vy) / 2;
    midpoint->vz = (midpoint->vz + topAnchor.vz) / 2;
    midpoint->pad = slot->shadowPlaneY;
}

/* GCC 2.7.2 needs the unused VECTOR to reproduce the original 0x30-byte stack frame. */
s32 CalculateBattleRotationAxisAndAngle(VECTOR *fromDirection, VECTOR *toDirection, VECTOR *rotationAxis) {
    VECTOR unused;
    s32 dotProduct;
    s32 crossProductLength;
    s32 rotationAngle;

    dotProduct = (fromDirection->vx * toDirection->vx +
                  fromDirection->vy * toDirection->vy +
                  fromDirection->vz * toDirection->vz) >> BATTLE_EFFECT_FIXED_SHIFT;
    OuterProduct12(fromDirection, toDirection, rotationAxis);
    crossProductLength = SquareRoot12((rotationAxis->vx * rotationAxis->vx +
                                       rotationAxis->vy * rotationAxis->vy +
                                       rotationAxis->vz * rotationAxis->vz) >> BATTLE_EFFECT_FIXED_SHIFT);
    rotationAngle = ratan2(crossProductLength, dotProduct);
    VectorNormal(rotationAxis, rotationAxis);
    return rotationAngle;
}

static inline s32 MultiplyBattleFixed12(s32 left, u32 right) {
    return (s32)(left * right) >> BATTLE_EFFECT_FIXED_SHIFT;
}

void BuildBattleAxisAngleRotationMatrix(s32 angle, MATRIX *rotation, const VECTOR *axis) {
    s32 sine = rsin(angle);
    s32 cosine = rcos(angle);
    s32 axisX = axis->vx;
    s32 oneMinusCosine = ONE - cosine;
    s32 axisY = axis->vy;
    s32 axisZ = axis->vz;
    s32 xSquare = MultiplyBattleFixed12(axisX, axisX);
    s32 ySquare = MultiplyBattleFixed12(axisY, axisY);
    s32 zSquare = MultiplyBattleFixed12(axisZ, axisZ);

    rotation->m[0][0] = xSquare + MultiplyBattleFixed12(ONE - xSquare, cosine);
    rotation->m[0][1] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisX, axisY), oneMinusCosine) -
                         MultiplyBattleFixed12(axisZ, sine);
    rotation->m[0][2] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisX, axisZ), oneMinusCosine) +
                         MultiplyBattleFixed12(axisY, sine);
    rotation->m[1][0] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisX, axisY), oneMinusCosine) +
                         MultiplyBattleFixed12(axisZ, sine);
    rotation->m[1][1] = ySquare + MultiplyBattleFixed12(ONE - ySquare, cosine);
    rotation->m[1][2] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisY, axisZ), oneMinusCosine) -
                         MultiplyBattleFixed12(axisX, sine);
    rotation->m[2][0] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisX, axisZ), oneMinusCosine) -
                         MultiplyBattleFixed12(axisY, sine);
    rotation->m[2][1] = MultiplyBattleFixed12(MultiplyBattleFixed12(axisY, axisZ), oneMinusCosine) +
                         MultiplyBattleFixed12(axisX, sine);
    rotation->m[2][2] = zSquare + MultiplyBattleFixed12(ONE - zSquare, cosine);
}

void PrepareBattleBezierControlPoints(s32 pointCount, SVECTOR *controlPoints, BattleBezierWorkspace *workspace) {
    s32 degree = pointCount - 1;
    s32 pointIndex;
    s32 coefficient;

    for (pointIndex = 0; pointIndex <= degree; pointIndex++) {
        if (pointIndex == 0) {
            coefficient = 1;
        } else if (pointIndex == 1) {
            coefficient = degree;
        } else {
            coefficient = coefficient * (degree - pointIndex + 1) / pointIndex;
        }

        workspace->weightedControlPoints[pointIndex].vx = controlPoints[pointIndex].vx * coefficient;
        workspace->weightedControlPoints[pointIndex].vy = controlPoints[pointIndex].vy * coefficient;
        workspace->weightedControlPoints[pointIndex].vz = controlPoints[pointIndex].vz * coefficient;
    }
}

void EvaluateBattleBezierCurve(s32 pointCount, BattleBezierWorkspace *workspace, SVECTOR *position, s32 progress) {
    s32 degree = pointCount - 1;
    s32 pointIndex;
    s32 power = progress;
    s32 complement;

    workspace->scaledTerms[0].vx = workspace->weightedControlPoints[0].vx;
    workspace->scaledTerms[0].vy = workspace->weightedControlPoints[0].vy;
    workspace->scaledTerms[0].vz = workspace->weightedControlPoints[0].vz;

    for (pointIndex = 1; pointIndex <= degree; pointIndex++) {
        workspace->scaledTerms[pointIndex].vx = MultiplyBattleFixed12(workspace->weightedControlPoints[pointIndex].vx, power);
        workspace->scaledTerms[pointIndex].vy = MultiplyBattleFixed12(workspace->weightedControlPoints[pointIndex].vy, power);
        workspace->scaledTerms[pointIndex].vz = MultiplyBattleFixed12(workspace->weightedControlPoints[pointIndex].vz, power);
        power = MultiplyBattleFixed12(power, progress);
    }

    workspace->result.vx = workspace->scaledTerms[degree].vx;
    workspace->result.vy = workspace->scaledTerms[degree].vy;
    workspace->result.vz = workspace->scaledTerms[degree].vz;
    complement = ONE - progress;
    power = complement;

    for (pointIndex = degree - 1; pointIndex >= 0; pointIndex--) {
        workspace->result.vx += MultiplyBattleFixed12(workspace->scaledTerms[pointIndex].vx, power);
        workspace->result.vy += MultiplyBattleFixed12(workspace->scaledTerms[pointIndex].vy, power);
        workspace->result.vz += MultiplyBattleFixed12(workspace->scaledTerms[pointIndex].vz, power);
        power = MultiplyBattleFixed12(power, complement);
    }

    position->vx = workspace->result.vx;
    position->vy = workspace->result.vy;
    position->vz = workspace->result.vz;
}
