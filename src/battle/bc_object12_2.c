#include "common.h"
#include "battle/bc_object14.h"
#include "battle/bc_object9.h"
#include "battle/bc_object10.h"
#include "battle/bc_object2.h"
#include "battle.h"
#include "battle/bc_object12.h"
#include "effect.h"
#include "battle/bc_object3.h"
#include "status.h"
#include "psxsdk/libgte.h"
#include "battle/bc_object8.h"
#include "battle/bc_object15.h"
#include "battle/bc_object11.h"
#include "battle/bc_object13.h"
#include "battle/bc_object17.h"
#include "ui/icon.h"
#include "item.h"
#include "character.h"
#include "battle/bc_object6.h"
#include "battle/bc_object21.h"

/**
 * @file bc_object12_2.c
 * @brief Battle entity animation script selection, execution, initialization.
 */

enum {
    BATTLE_ANIM_SPRITE_HAS_ROTATION = 1,
    BATTLE_ANIM_SPRITE_HAS_SCALE = 2,
    BATTLE_ANIM_SPRITE_HAS_CLUT = 4,
    BATTLE_ANIM_SPRITE_AT_BONE = 8,
    BATTLE_ANIM_SPRITE_AT_RANDOM_BONE = 0x10,
    BATTLE_ANIM_SPRITE_GROUND = 0x20,
    BATTLE_ANIM_SPRITE_AT_LOCAL_OFFSET = 0x40,
    BATTLE_ANIM_SPRITE_MIRROR_X = 0x80,
    BATTLE_ANIM_SPRITE_DEFAULT_PARAMETERS = 0x100000,
    BATTLE_ANGLE_QUARTER_TURN = 0x400
};

enum {
    BATTLE_ANIMATION_SCRIPT_ID_INDEX_MASK = 0xFF,
    BATTLE_ANIMATION_SCRIPT_OFFSET_ABSENT = 0,
    BATTLE_ANIMATION_SCRIPT_PENDING_NONE = 0
};

enum BattleAnimationScriptVariable {
    BATTLE_SCRIPT_VAR_FLAGS = 0x08,
    BATTLE_SCRIPT_VAR_CURRENT_FRAME = 0x09,
    BATTLE_SCRIPT_VAR_FRAME_COUNT = 0x0A,
    BATTLE_SCRIPT_VAR_DEFAULT_SCRIPT_ID = 0x0B,
    BATTLE_SCRIPT_VAR_RANDOM = 0x0C,
    BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_X = 0x0D,
    BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Y = 0x0E,
    BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Z = 0x0F,
    BATTLE_SCRIPT_VAR_TARGET_DISTANCE = 0x10,
    BATTLE_SCRIPT_VAR_SIZE_ADJUSTED_TARGET_DISTANCE = 0x11,
    BATTLE_SCRIPT_VAR_STORED_SINE = 0x12,
    BATTLE_SCRIPT_VAR_STORED_COSINE = 0x13,
    BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_X = 0x14,
    BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Y = 0x15,
    BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Z = 0x16,
    BATTLE_SCRIPT_VAR_FACING = 0x17,
    BATTLE_SCRIPT_VAR_TARGET_SLOT_INDEX = 0x18,
    BATTLE_SCRIPT_VAR_TARGET_CRITICAL_HIT_FLAG = 0x19,
    BATTLE_SCRIPT_VAR_TARGET_TO_ACTOR_ANGLE = 0x1A,
    BATTLE_SCRIPT_VAR_ENTITY_SLOT_INDEX = 0x1B,
    BATTLE_SCRIPT_VAR_FACING_SIDE_ANGLE = 0x1C,
    BATTLE_SCRIPT_VAR_EFFECT_ANCHOR_MODEL_POINT = 0x1D,
    BATTLE_SCRIPT_VAR_BOTTOM_ANCHOR_MODEL_POINT = 0x1E,
    BATTLE_SCRIPT_VAR_MODEL_FLAGS = 0x1F,
    BATTLE_SCRIPT_VAR_MODEL_PART_VISIBILITY = 0x20,
    BATTLE_SCRIPT_VAR_TARGET_ROTATION_X_ALT = 0x21,
    BATTLE_SCRIPT_VAR_OPENING_FORMATION = 0x22,
    BATTLE_SCRIPT_VAR_CAMERA_FLAGS = 0x23,
    BATTLE_SCRIPT_VAR_MODEL_SCALE = 0x24,
    BATTLE_SCRIPT_VAR_MODEL_SCALE_X = 0x25,
    BATTLE_SCRIPT_VAR_MODEL_SCALE_Y = 0x26,
    BATTLE_SCRIPT_VAR_MODEL_SCALE_Z = 0x27,
    BATTLE_SCRIPT_VAR_ACTION_EFFECT_TASK_POOL_ACTIVE = 0x28,
    BATTLE_SCRIPT_VAR_TARGET_RESULT_COUNT = 0x29,
    BATTLE_SCRIPT_VAR_EFFECT_SIZE_FACTOR = 0x2A,
    BATTLE_SCRIPT_VAR_CAMERA_SCRIPT_VALUE = 0x2B,
    BATTLE_SCRIPT_VAR_BASE_POSITION_Z = 0x2C,
    BATTLE_SCRIPT_VAR_TARGET_MODEL_SCALE_Y = 0x2D,
    BATTLE_SCRIPT_VAR_OTHER_ENTITY_ANIMATION_PENDING = 0x2E,
    BATTLE_SCRIPT_VAR_STAGE_SCRIPT_VALUE = 0x2F,
    BATTLE_SCRIPT_VAR_TARGET_ROTATION_X = 0x30,
    BATTLE_SCRIPT_VAR_TARGET_FACING = 0x31,
    BATTLE_SCRIPT_VAR_TARGET_ROTATION_Z = 0x32,
    BATTLE_SCRIPT_VAR_BATTLE_SCENE_ID = 0x33,
    BATTLE_SCRIPT_VAR_TARGET_POSITION_Y = 0x34,
    BATTLE_SCRIPT_VAR_TARGET_BOTTOM_ANCHOR_OFFSET_Y = 0x35,
    BATTLE_SCRIPT_VAR_TARGET_ANCHOR_F0_OFFSET_Y = 0x36,
    BATTLE_SCRIPT_VAR_ENTITY_HIDDEN = 0x37
};

enum {
    BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST = 0x08,
    BATTLE_ANGLE_MASK = 0xFFF,
    BATTLE_ANGLE_FULL_TURN_SHIFT = 12
};

enum BattleAnimationScriptOpcode {
    BATTLE_ANIM_OPCODE_STEP_DYNAMIC_TEXTURE = 0x80,
    BATTLE_ANIM_OPCODE_FADE_OUT_MODEL_PART = 0x81,
    BATTLE_ANIM_OPCODE_ENABLE_EXTENDED_LINKED_STATUS_SYNC = 0x82,
    BATTLE_ANIM_OPCODE_DISPATCH_STAGE_COMMAND = 0x83,
    BATTLE_ANIM_OPCODE_FADE_OUT_BATTLE_SCREEN_TINT = 0x84,
    BATTLE_ANIM_OPCODE_CLEAR_PENDING_REMOVAL = 0x85,
    BATTLE_ANIM_OPCODE_SET_PENDING_REMOVAL = 0x86,
    BATTLE_ANIM_OPCODE_LINK_ENTITY = 0x90,
    BATTLE_ANIM_OPCODE_SHOW_ENEMY_AI_SCRIPT_MESSAGE = 0x91,
    BATTLE_ANIM_OPCODE_SET_TARGET = 0x92,
    BATTLE_ANIM_OPCODE_START_OTHER_ENTITY_SEQUENCE = 0x93,
    BATTLE_ANIM_OPCODE_TOGGLE_SHADOW_VISIBILITY = 0x94,
    BATTLE_ANIM_OPCODE_RESET_POSITION_XZ = 0x95,
    BATTLE_ANIM_OPCODE_VERTICAL_CAMERA_SHAKE = 0x96,
    BATTLE_ANIM_OPCODE_PLAY_CONDITIONAL_ENTITY_SOUND = 0x97,
    BATTLE_ANIM_OPCODE_PLAY_CONDITIONAL_SHARED_SOUND = 0x98,
    BATTLE_ANIM_OPCODE_START_FOOTSTEP_SCRIPT = 0x99,
    BATTLE_ANIM_OPCODE_SET_SECONDARY_SCRIPT = 0x9A,
    BATTLE_ANIM_OPCODE_COPY_DYNAMIC_TEXTURE_INDEXED = 0x9B,
    BATTLE_ANIM_OPCODE_ENABLE_CAMERA_RELATIVE_YAW = 0x9C,
    BATTLE_ANIM_OPCODE_REMOVE_ENTITY = 0x9D,
    BATTLE_ANIM_OPCODE_APPROACH_ENTITY_XZ = 0x9E,
    BATTLE_ANIM_OPCODE_START_BLINK_SEQUENCE = 0x9F,
    BATTLE_ANIM_OPCODE_PLAY_ANIMATION = 0xA0,
    BATTLE_ANIM_OPCODE_YIELD = 0xA1,
    BATTLE_ANIM_OPCODE_END_SEQUENCE = 0xA2,
    BATTLE_ANIM_OPCODE_SET_DEFAULT_SEQUENCE = 0xA3,
    BATTLE_ANIM_OPCODE_MARK_ANIMATION_FINISHED = 0xA4,
    BATTLE_ANIM_OPCODE_START_PARTICLE_EMITTER = 0xA5,
    BATTLE_ANIM_OPCODE_DETACH_MODEL_PART = 0xA6,
    BATTLE_ANIM_OPCODE_CHANGE_SEQUENCE = 0xA7,
    BATTLE_ANIM_OPCODE_SET_SLOT_EFFECT_STATE = 0xA8,
    BATTLE_ANIM_OPCODE_UPDATE_BONE_MATRICES_AND_YIELD = 0xA9,
    BATTLE_ANIM_OPCODE_APPLY_ACTION_RESULTS = 0xAA,
    BATTLE_ANIM_OPCODE_INIT_RENZOKUKEN = 0xAB,
    BATTLE_ANIM_OPCODE_RESTORE_BASE_ANIMATION_DATA = 0xAC,
    BATTLE_ANIM_OPCODE_ALIGN_TARGET_TO_MODEL_POINT = 0xAD,
    BATTLE_ANIM_OPCODE_ALIGN_TARGET_TO_MODEL_POINT_MIDPOINT = 0xAE,
    BATTLE_ANIM_OPCODE_START_TARGET_SEQUENCE = 0xAF,
    BATTLE_ANIM_OPCODE_SPAWN_ACTOR_SPRITE = 0xB0,
    BATTLE_ANIM_OPCODE_START_FOOTSTEP_SCRIPT_ALT_SOUND = 0xB1,
    BATTLE_ANIM_OPCODE_APPLY_CURRENT_RESULT_AND_ADVANCE = 0xB2,
    BATTLE_ANIM_OPCODE_SPAWN_TARGET_SPRITE = 0xB4,
    BATTLE_ANIM_OPCODE_PLAY_ENTITY_SOUND = 0xB5,
    BATTLE_ANIM_OPCODE_PLAY_ENTITY_SOUND_ALT = 0xB6,
    BATTLE_ANIM_OPCODE_APPLY_RESULT_CURRENT_TARGET = 0xB7,
    BATTLE_ANIM_OPCODE_PLAY_SHARED_SOUND = 0xB8,
    BATTLE_ANIM_OPCODE_WAIT_FRAMES = 0xB9,
    BATTLE_ANIM_OPCODE_ADVANCE_ANIMATION_FRAME = 0xBA,
    BATTLE_ANIM_OPCODE_SHOW_PENDING_ACTION_NAME = 0xBB,
    BATTLE_ANIM_OPCODE_SKIP_PARAMETER = 0xBC,
    BATTLE_ANIM_OPCODE_COPY_DYNAMIC_TEXTURE = 0xBD,
    BATTLE_ANIM_OPCODE_SET_EYE_BLINK = 0xBE,
    BATTLE_ANIM_OPCODE_PLAY_TARGET_HIT_REACTION = 0xBF
};

enum {
    BATTLE_ANIM_OPCODE_BASE = 0x80,
    BATTLE_ANIMATION_ENTITY_SELECTOR_ID_BASE = 0x10,
    BATTLE_PARTICLE_EMITTER_ROTATING = 1,
    BATTLE_RENZOKUKEN_INITIAL_INTERVAL_FRAMES = 1
};

enum {
    BATTLE_MESSAGE_WINDOW_ICON_NONE = 0
};

enum BattleAnimationSoundMode {
    BATTLE_ANIM_SOUND_ENTITY = 0,
    BATTLE_ANIM_SOUND_SHARED = 1,
    BATTLE_ANIM_SOUND_MODE_MASK = 0x7F,
    BATTLE_ANIM_SOUND_MISS_FALLBACK_FLAG = 0x80
};

enum BattleAnimationSoundFlags {
    BATTLE_ANIM_SOUND_FLAG_TARGET_PAN = 0x01,
    BATTLE_ANIM_SOUND_FLAG_KEY_ON_MASK_PRESENT = 0x02,
    BATTLE_ANIM_SOUND_FLAG_CENTER_PAN = 0x04
};

enum {
    BATTLE_ANIM_SOUND_KEY_ON_MASK_SHIFT = 8,
    BATTLE_SFX_MISS = 0x1F
};

enum {
    BATTLE_EYE_BLINK_SCRIPT_END = 0xFF
};

extern s16 *g_battleAnimationScriptVariableBank;
extern u8 g_battleLastSpriteJoint;
extern BattleScriptState *g_battleAnimationScriptState;
extern BattleEffectSlot *g_battleAnimationScriptSlot;
extern s16 g_battleAnimationScriptSine;
extern s16 g_battleAnimationScriptCosine;
extern s32 g_battleStageScriptValue;

extern union BattleAnimationDecodeState *g_battleAnimationScriptDecodeState;
extern BattleEffectSlot *g_battleRenzokukenSoundSlot;
extern BattleRenzokukenSequence g_battleRenzokukenSequence;
/* The original addresses the interval array both by its own symbol and through the sequence. */
extern u8 g_battleRenzokukenIntervalFrames[BATTLE_RENZOKUKEN_INTERVAL_CAPACITY];

typedef struct {
    SVECTOR localOffset;
    BattleSpritePackedParameters parameters;
} BattleScriptSpriteScratch;

union BattleScriptOperand {
    s32 number;
    BattleEffectSlot *slot;
};


typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *slot;
    u8 *script;
    u8 nextEyeTextureFrame;
    u8 expectedScriptId;
    u16 elapsedFrames;
} BattleEyeBlinkScriptTask;

s32 UpdateBattleEyeBlinkScript(BattleTaskHeader *taskHeader) {
    BattleEyeBlinkScriptTask *blinkTask = (BattleEyeBlinkScriptTask *)taskHeader;
    BattleScriptState *scriptState;

    if (*blinkTask->script != BATTLE_EYE_BLINK_SCRIPT_END) {
        blinkTask->elapsedFrames++;

        if (blinkTask->elapsedFrames >= *blinkTask->script) {
            CopyBattleModelDynamicTextureSprite(
                blinkTask->slot,
                BATTLE_EYE_TEXTURE_GROUP,
                blinkTask->nextEyeTextureFrame
            );

            blinkTask->script++;
            blinkTask->nextEyeTextureFrame =
                blinkTask->nextEyeTextureFrame != BATTLE_EYE_TEXTURE_FRAME_CLOSED;
        }
    }

    if (!(blinkTask->slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE)) {
        goto finish;
    }

    scriptState = blinkTask->slot->scriptState;

    if (scriptState->flags & BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) {
        goto finish;
    }

    if (scriptState->scriptId == blinkTask->expectedScriptId) {
        goto running;
    }

finish:
    CopyBattleModelDynamicTextureSprite(
        blinkTask->slot,
        BATTLE_EYE_TEXTURE_GROUP,
        BATTLE_EYE_TEXTURE_FRAME_OPEN
    );

    blinkTask->slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED;

    return BATTLE_TASK_FINISHED;

running:
    return BATTLE_TASK_RUNNING;
}

s32 HasBattleAnimationScript(BattleEffectSlot *slot, s32 scriptId) {
    union BattleAnimationScriptBank *scriptBank = slot->modelAnimation.object.mesh->animationScriptBank;

    if (scriptBank->maxScriptId < scriptId ||
        scriptBank->signedScriptOffsets[scriptId] == BATTLE_ANIMATION_SCRIPT_OFFSET_ABSENT) {
        return 0;
    }

    return 1;
}

u8 *SelectBattleAnimationScript(s32 scriptId) {
    union BattleAnimationScriptBank *scriptBank;

    g_battleAnimationScriptState->scriptId = scriptId;
    scriptBank = g_battleAnimationScriptSlot->modelAnimation.object.mesh->animationScriptBank;
    scriptId &= BATTLE_ANIMATION_SCRIPT_ID_INDEX_MASK;
    return &scriptBank->data[scriptBank->scriptOffsets[scriptId]];
}

/* AC supplies the slot in a0, while A2 passes nothing. The original helper reads the global slot. */
s32 ConsumePendingOrDefaultBattleAnimationScriptId() {
    BattleScriptState *scriptState = g_battleAnimationScriptState;
    if (scriptState->pendingScriptId != BATTLE_ANIMATION_SCRIPT_PENDING_NONE) {
        if (HasBattleAnimationScript(g_battleAnimationScriptSlot, scriptState->pendingScriptId) != 0) {
            BattleScriptState *updatedState = g_battleAnimationScriptState;
            s32 pendingScriptId = updatedState->pendingScriptId;
            updatedState->pendingScriptId = BATTLE_ANIMATION_SCRIPT_PENDING_NONE;
            return pendingScriptId;
        }
    }
    return (u8)GetDefaultBattleAnimationScriptId(g_battleAnimationScriptSlot);
}

u8 *ProcessBattleAnimationScriptSprite(BattleEffectSlot *slot, u8 *script, s32 missed) {
    BattleScriptSpriteScratch *scratch;
    s32 flags;
    s32 cameraAngle;
    u16 boneFactor;

    scratch = AllocateBattleScratchpad(sizeof(BattleScriptSpriteScratch));
    scratch->parameters.packedValue = BATTLE_ANIM_SPRITE_DEFAULT_PARAMETERS;
    scratch->parameters.fields.spriteEffectId = *script++;
    flags = *script++;
    cameraAngle = (CalculateBattleFacingYaw(&g_battleCameraPosition, &g_battleCameraTargetPosition) +
                   BATTLE_ANGLE_QUARTER_TURN) & BATTLE_ANGLE_MASK;

    if (flags & BATTLE_ANIM_SPRITE_HAS_ROTATION) {
        scratch->parameters.fields.rotation = *script++;
    }
    if (flags & BATTLE_ANIM_SPRITE_HAS_SCALE) {
        scratch->parameters.fields.scaleAndMirror = *script++;
    }
    if (flags & BATTLE_ANIM_SPRITE_HAS_CLUT) {
        scratch->parameters.fields.clutOverride = *script++;
    }
    if (cameraAngle >= BATTLE_ANGLE_HALF_TURN) {
        scratch->parameters.fields.scaleAndMirror |= BATTLE_ANIM_SPRITE_MIRROR_X;
    }

    if (flags & BATTLE_ANIM_SPRITE_AT_BONE) {
        boneFactor = -((flags & BATTLE_ANIM_SPRITE_GROUND) != 0) & BATTLE_SPRITE_ANCHOR_GROUND_LEVEL;
        if (!missed) {
            SpawnBattleSpriteAnimAtBone(slot, *script++, boneFactor, &scratch->parameters);
        }
    } else if (flags & BATTLE_ANIM_SPRITE_AT_RANDOM_BONE) {
        u8 jointCount = slot->modelAnimation.object.mesh->skeleton->control.fields.jointCount;

        g_battleLastSpriteJoint =
            (g_battleLastSpriteJoint + ((u32)NextSharedRandom15Bit() % (jointCount - 1)) + 1) % jointCount;
        boneFactor = BATTLE_MODEL_POINT_FACTOR_HALF_BONE;
        if (flags & BATTLE_ANIM_SPRITE_GROUND) {
            boneFactor |= BATTLE_SPRITE_ANCHOR_GROUND_LEVEL;
        }
        if (!missed) {
            SpawnBattleSpriteAnimAtBone(slot, g_battleLastSpriteJoint, boneFactor, &scratch->parameters);
        }
    } else if (flags & BATTLE_ANIM_SPRITE_AT_LOCAL_OFFSET) {
        scratch->localOffset.vx = ReadBattleScriptSignedHalfword(script);
        scratch->localOffset.vy = ReadBattleScriptSignedHalfword(&script[sizeof(s16)]);
        scratch->localOffset.vz = ReadBattleScriptSignedHalfword(&script[2 * sizeof(s16)]);
        script += 3 * sizeof(s16);
        if (!missed) {
            SpawnBattleSpriteAnimAtLocalOffset(slot, &scratch->localOffset, &scratch->parameters);
        }
    } else if (!missed) {
        SpawnBattleSpriteAnimAtEntityMidpoint(slot, &scratch->parameters);
    }

    ReleaseBattleScratchpad(sizeof(BattleScriptSpriteScratch));
    return script;
}

u8 *ProcessBattleAnimationScriptSound(u8 *script, s32 soundMode) {
    s32 dispatchMode;
    SVECTOR *scratch;
    s32 pan;
    s32 keyOnMask;
    s32 flags;
    s32 soundEffectId;

    pan = sizeof(SVECTOR);
    dispatchMode = soundMode;
    scratch = AllocateBattleScratchpad(pan);

    soundEffectId = *script++;
    flags = *script++;

    if (flags & BATTLE_ANIM_SOUND_FLAG_CENTER_PAN) {
        pan = BATTLE_SFX_CENTER_PAN;
    } else {
        BattleEffectSlot *slot;

        if (flags & BATTLE_ANIM_SOUND_FLAG_TARGET_PAN) {
            slot = &g_battleEntitySlots[g_battleActionTargetSlotIndex];
        } else {
            slot = g_battleAnimationScriptSlot;
        }

        CalculateBattleModelPointWorldPosition(
            slot,
            BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
            0,
            scratch
        );

        pan = CalculateBattlePositionalSoundPan(scratch);
    }

    if (flags & BATTLE_ANIM_SOUND_FLAG_KEY_ON_MASK_PRESENT) {
        keyOnMask = *script++ << BATTLE_ANIM_SOUND_KEY_ON_MASK_SHIFT;
    } else {
        keyOnMask = 0;
    }

    if (dispatchMode & BATTLE_ANIM_SOUND_MISS_FALLBACK_FLAG) {
        if (DidBattleActionMissCurrentTarget() != 0) {
            QueueBattleSharedSoundEffect(BATTLE_SFX_MISS, keyOnMask, pan);
            goto done;
        }
    }

    switch (dispatchMode & BATTLE_ANIM_SOUND_MODE_MASK) {
    case BATTLE_ANIM_SOUND_ENTITY:
        QueueBattleEntitySoundEffect(
            g_battleAnimationScriptSlot,
            soundEffectId,
            keyOnMask,
            pan
        );
        break;

    case BATTLE_ANIM_SOUND_SHARED:
        QueueBattleSharedSoundEffect(soundEffectId, keyOnMask, pan);
        break;
    }

done:
    ReleaseBattleScratchpad(sizeof(SVECTOR));

    return script;
}

s32 ReadBattleAnimationScriptVariable(s16 variableId) {
    s16 signedVariableId;
    SVECTOR anchorPosition;

    signedVariableId = variableId;

    if (signedVariableId >= BATTLE_SCRIPT_BANK_VARIABLE_FIRST) {
        return g_battleAnimationScriptVariableBank[BATTLE_SCRIPT_BANK_VARIABLE_LAST - signedVariableId];
    }

    if ((u16)variableId < BATTLE_SCRIPT_VARIABLE_BANK_SIZE) {
        return g_battleAnimationScriptState->localVariables[signedVariableId];
    }

    switch ((s16)(variableId - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST)) {
    case BATTLE_SCRIPT_VAR_FLAGS - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptState->flags;

    case BATTLE_SCRIPT_VAR_CURRENT_FRAME - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptDecodeState->fields.currentFrame;

    case BATTLE_SCRIPT_VAR_FRAME_COUNT - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptDecodeState->fields.frameCount;

    case BATTLE_SCRIPT_VAR_DEFAULT_SCRIPT_ID - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptState->defaultScriptId;

    case BATTLE_SCRIPT_VAR_RANDOM - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return NextSharedRandom15Bit();

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptState->localPosition.fields.offsetX;

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptState->localPosition.fields.offsetY;

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptState->localPosition.fields.offsetZ;

    case BATTLE_SCRIPT_VAR_TARGET_DISTANCE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleActionTargetDistance;

    case BATTLE_SCRIPT_VAR_SIZE_ADJUSTED_TARGET_DISTANCE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleActionSizeAdjustedTargetDistance;

    case BATTLE_SCRIPT_VAR_STORED_SINE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSine;

    case BATTLE_SCRIPT_VAR_STORED_COSINE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptCosine;

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment == 0) {
            return 0;
        }

        return attachment->translation.vx;
    }

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment == 0) {
            return 0;
        }

        return attachment->translation.vy;
    }

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment == 0) {
            return 0;
        }

        return attachment->translation.vz;
    }

    case BATTLE_SCRIPT_VAR_FACING - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->rotation.vy & BATTLE_ANGLE_MASK;

    case BATTLE_SCRIPT_VAR_FACING_SIDE_ANGLE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        BattleEffectSlot *slot;

        slot = g_battleAnimationScriptSlot;

        if (slot < &g_battleEntitySlots[BATTLE_PARTY_SLOT_COUNT]) {
            return ((slot->rotation.vy & BATTLE_ANGLE_MASK) >
                    BATTLE_ANGLE_HALF_TURN) <<
                   BATTLE_ANGLE_FULL_TURN_SHIFT;
        }

        return BATTLE_ANGLE_HALF_TURN;
    }

    case BATTLE_SCRIPT_VAR_TARGET_SLOT_INDEX - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleActionTargetSlotIndex;

    case BATTLE_SCRIPT_VAR_TARGET_CRITICAL_HIT_FLAG - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return GetCurrentBattleTargetCriticalHitFlag();

    case BATTLE_SCRIPT_VAR_TARGET_TO_ACTOR_ANGLE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleActionTargetToActorAngle & BATTLE_ANGLE_MASK;

    case BATTLE_SCRIPT_VAR_ENTITY_SLOT_INDEX - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot - g_battleEntitySlots;

    case BATTLE_SCRIPT_VAR_MODEL_FLAGS - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->modelFlags;

    case BATTLE_SCRIPT_VAR_OPENING_FORMATION - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleSystem.openingFormation;

    case BATTLE_SCRIPT_VAR_CAMERA_FLAGS - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleCameraAnimationFlags.value;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->modelScale;

    case BATTLE_SCRIPT_VAR_ACTION_EFFECT_TASK_POOL_ACTIVE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleActionEffectTaskPoolPtr != 0;

    case BATTLE_SCRIPT_VAR_TARGET_RESULT_COUNT - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleEffectTargetResultCount;

    case BATTLE_SCRIPT_VAR_EFFECT_SIZE_FACTOR - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->effectSizeFactor;

    case BATTLE_SCRIPT_VAR_BASE_POSITION_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->basePosition.vz;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->modelScaleX;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->modelScaleY;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->modelScaleZ;

    case BATTLE_SCRIPT_VAR_OTHER_ENTITY_ANIMATION_PENDING - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        BattleEffectSlot *slot;
        s32 slotIndex;

        for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
            slot = &g_battleEntitySlots[slotIndex];

            if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) == 0) {
                continue;
            }

            if (slot == g_battleAnimationScriptSlot) {
                continue;
            }

            if (IsBattleEntityAnimationPending(
                    slot,
                    BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK,
                    BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED
                ) != 0) {
                return 1;
            }
        }

        return 0;
    }

    case BATTLE_SCRIPT_VAR_BATTLE_SCENE_ID - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleConfig.battleSceneId;

    case BATTLE_SCRIPT_VAR_TARGET_BOTTOM_ANCHOR_OFFSET_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        CalculateBattleModelPointWorldPosition(
            &g_battleEntitySlots[g_battleActionTargetSlotIndex],
            BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
            BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
            &anchorPosition
        );

        return anchorPosition.vy -
            g_battleEntitySlots[g_battleActionTargetSlotIndex].pos.vy;

    case BATTLE_SCRIPT_VAR_TARGET_ANCHOR_F0_OFFSET_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        CalculateBattleModelPointWorldPosition(
            &g_battleEntitySlots[g_battleActionTargetSlotIndex],
            BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0,
            BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
            &anchorPosition
        );

        return anchorPosition.vy -
            g_battleEntitySlots[g_battleActionTargetSlotIndex].pos.vy;

    case BATTLE_SCRIPT_VAR_ENTITY_HIDDEN - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        return g_battleAnimationScriptSlot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDDEN;

    default:
        return 0;
    }
}

void WriteBattleAnimationScriptVariable(s16 variableId, s32 value) {
    s16 signedVariableId;

    signedVariableId = variableId;

    if (signedVariableId >= BATTLE_SCRIPT_BANK_VARIABLE_FIRST) {
        g_battleAnimationScriptVariableBank[BATTLE_SCRIPT_BANK_VARIABLE_LAST - signedVariableId] = value;
    }

    if ((u16)variableId < BATTLE_SCRIPT_VARIABLE_BANK_SIZE) {
        g_battleAnimationScriptState->localVariables[signedVariableId] = value;
        return;
    }

    switch ((s16)(variableId - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST)) {
    case BATTLE_SCRIPT_VAR_FLAGS - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptState->flags = value;
        break;

    case BATTLE_SCRIPT_VAR_DEFAULT_SCRIPT_ID - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptState->defaultScriptId = value;
        break;

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptState->localPosition.fields.offsetX = value;
        break;

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptState->localPosition.fields.offsetY = value;
        break;

    case BATTLE_SCRIPT_VAR_LOCAL_POSITION_OFFSET_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptState->localPosition.fields.offsetZ = value;
        break;

    case BATTLE_SCRIPT_VAR_STORED_SINE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSine = rsin(value);
        break;

    case BATTLE_SCRIPT_VAR_STORED_COSINE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptCosine = rcos(value);
        break;

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment != 0) {
            attachment->translation.vx = value;
        }

        break;
    }

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment != 0) {
            attachment->translation.vy = value;
        }

        break;
    }

    case BATTLE_SCRIPT_VAR_ATTACHMENT_TRANSLATION_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        struct EffectAttachment *attachment;

        attachment = g_battleAnimationScriptSlot->attachment;

        if (attachment != 0) {
            attachment->translation.vz = value;
        }

        break;
    }

    case BATTLE_SCRIPT_VAR_FACING - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->rotation.vy = value;
        break;

    case BATTLE_SCRIPT_VAR_EFFECT_ANCHOR_MODEL_POINT - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelAnimation.object.mesh->skeleton->modelPointBoneSelectors[
            BATTLE_MODEL_POINT_SELECTOR_EFFECT_ANCHOR] = value;
        break;

    case BATTLE_SCRIPT_VAR_BOTTOM_ANCHOR_MODEL_POINT - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelAnimation.object.mesh->skeleton->modelPointBoneSelectors[
            BATTLE_MODEL_POINT_SELECTOR_BOTTOM_ANCHOR] = value;
        break;

    case BATTLE_SCRIPT_VAR_MODEL_PART_VISIBILITY - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:

        if (value < 0) {
            g_battleAnimationScriptSlot->visibleModelPartsMask &= ~(1U << ~value);
        } else {
            g_battleAnimationScriptSlot->visibleModelPartsMask |= 1U << (value - 1);
        }
        break;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelScale = value;
        break;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelScaleX = value;
        break;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelScaleY = value;
        break;

    case BATTLE_SCRIPT_VAR_MODEL_SCALE_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->modelScaleZ = value;
        break;

    case BATTLE_SCRIPT_VAR_EFFECT_SIZE_FACTOR - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->effectSizeFactor = value;
        break;

    case BATTLE_SCRIPT_VAR_CAMERA_SCRIPT_VALUE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleAnimationScriptSlot->cameraScriptValue = value;
        break;

    case BATTLE_SCRIPT_VAR_BASE_POSITION_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    {
        BattleEffectSlot *slot;

        slot = g_battleAnimationScriptSlot;
        slot->pos.vz = value;
        slot->basePosition.vz = value;
        break;
    }

    case BATTLE_SCRIPT_VAR_TARGET_MODEL_SCALE_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleEntitySlots[g_battleActionTargetSlotIndex].modelScaleY = value;
        break;

    case BATTLE_SCRIPT_VAR_STAGE_SCRIPT_VALUE - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleStageScriptValue = value;
        break;

    case BATTLE_SCRIPT_VAR_TARGET_ROTATION_X_ALT - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
    case BATTLE_SCRIPT_VAR_TARGET_ROTATION_X - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleEntitySlots[g_battleActionTargetSlotIndex].rotation.vx = value;
        break;

    case BATTLE_SCRIPT_VAR_TARGET_FACING - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleEntitySlots[g_battleActionTargetSlotIndex].rotation.vy = value;
        break;

    case BATTLE_SCRIPT_VAR_TARGET_ROTATION_Z - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleEntitySlots[g_battleActionTargetSlotIndex].rotation.vz = value;
        break;

    case BATTLE_SCRIPT_VAR_TARGET_POSITION_Y - BATTLE_SCRIPT_SPECIAL_VARIABLE_FIRST:
        g_battleEntitySlots[g_battleActionTargetSlotIndex].pos.vy = value;
        break;

    default:
        break;
    }
}

s32 ProcessBattleAnimationScriptOpcode(s32 opcode, u8 **scriptCursor) {
    union BattleScriptOperand operand;
    s32 slotIndex;
    u16 rawOpcode = opcode;
    s16 commandOpcode = (u8)rawOpcode;

    if (commandOpcode < (u32)BATTLE_ANIM_OPCODE_BASE) {
        StartBattleEntityModelAnimation(g_battleAnimationScriptSlot, (u8)rawOpcode);

        g_battleAnimationScriptState->flags |=
            BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_STARTED |
            BATTLE_SCRIPT_FLAG_WAIT_FOR_MODEL_ANIMATION;

        return -1;
    }

    switch (commandOpcode) {
    case BATTLE_ANIM_OPCODE_PLAY_ANIMATION:
        operand.number = **scriptCursor;

        if (g_battleAnimationScriptDecodeState->fields.animationId != operand.number ||
            (g_battleAnimationScriptState->flags &
             BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_COMPLETE) != 0) {

            StartBattleEntityModelAnimation(g_battleAnimationScriptSlot, operand.number);

            g_battleAnimationScriptState->flags |=
                BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_STARTED;
        }

        (*scriptCursor)++;
        return 0;

    case BATTLE_ANIM_OPCODE_WAIT_FRAMES:
        g_battleAnimationScriptState->delayFrames = **scriptCursor - 1;
        (*scriptCursor)++;
        return -1;

    case BATTLE_ANIM_OPCODE_END_SEQUENCE:
        ResetBattleEntityDefaultRotation(g_battleAnimationScriptSlot);
        *scriptCursor = SelectBattleAnimationScript((u8)ConsumePendingOrDefaultBattleAnimationScriptId());
        return 0;

    case BATTLE_ANIM_OPCODE_SET_DEFAULT_SEQUENCE:
        g_battleAnimationScriptState->defaultScriptId = g_battleAnimationScriptState->scriptId;

        if (g_battleAnimationScriptState->pendingScriptId != BATTLE_ANIMATION_SCRIPT_PENDING_NONE) {
            if (HasBattleAnimationScript(
                    g_battleAnimationScriptSlot,
                    g_battleAnimationScriptState->pendingScriptId
                ) != 0) {

                *scriptCursor = SelectBattleAnimationScript(
                    g_battleAnimationScriptState->pendingScriptId
                );

                goto clearPendingScript;
            }
        }

        g_battleAnimationScriptState->flags |=
            BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED;

clearPendingScript:
        g_battleAnimationScriptState->pendingScriptId = BATTLE_ANIMATION_SCRIPT_PENDING_NONE;
        return 0;

    case BATTLE_ANIM_OPCODE_MARK_ANIMATION_FINISHED:
        g_battleAnimationScriptState->flags |=
            BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_COMPLETE;
        return 0;

    case BATTLE_ANIM_OPCODE_START_PARTICLE_EMITTER:
        if ((g_battleStateFlags &
             BATTLE_STATE_FORCE_ROTATING_PARTICLE_EMITTER_FLAG) != 0) {

            StartBattleModelParticleEmitter(g_battleAnimationScriptSlot, BATTLE_PARTICLE_EMITTER_ROTATING);

            g_battleStateFlags &=
                ~BATTLE_STATE_FORCE_ROTATING_PARTICLE_EMITTER_FLAG;
        } else {
            StartBattleModelParticleEmitter(g_battleAnimationScriptSlot, **scriptCursor);
        }

        (*scriptCursor)++;
        return 0;

    case BATTLE_ANIM_OPCODE_DETACH_MODEL_PART:
    {
        SVECTOR initialVelocity;
        s32 rotationStepX;

        initialVelocity.vx = ReadBattleScriptSignedHalfword(&(*scriptCursor)[1]);
        initialVelocity.vy = ReadBattleScriptSignedHalfword(&(*scriptCursor)[3]);
        initialVelocity.vz = ReadBattleScriptSignedHalfword(&(*scriptCursor)[5]);
        rotationStepX = ReadBattleScriptSignedHalfword(&(*scriptCursor)[7]);

        StartBattleModelPartDetachment(
            g_battleAnimationScriptSlot,
            **scriptCursor,
            &initialVelocity,
            rotationStepX
        );

        *scriptCursor = &(*scriptCursor)[9];
        return 0;
    }

    case BATTLE_ANIM_OPCODE_CHANGE_SEQUENCE:
        *scriptCursor = SelectBattleAnimationScript(**scriptCursor);
        return 0;

    case BATTLE_ANIM_OPCODE_SET_SLOT_EFFECT_STATE:
        StartBattleEntityEffect(g_battleAnimationScriptSlot, **scriptCursor);
        (*scriptCursor)++;
        return 0;

    case BATTLE_ANIM_OPCODE_UPDATE_BONE_MATRICES_AND_YIELD:
        UpdateBattleEntityBoneMatrices(g_battleAnimationScriptSlot);
        return -1;

    case BATTLE_ANIM_OPCODE_YIELD:
        return -1;

    case BATTLE_ANIM_OPCODE_APPLY_CURRENT_RESULT_AND_ADVANCE:
        ApplyCurrentBattleTargetEffectResultAndAdvance();
        break;

    case BATTLE_ANIM_OPCODE_APPLY_ACTION_RESULTS:
        ApplyBattleEffectCommandResults();
        break;

    case BATTLE_ANIM_OPCODE_APPLY_RESULT_CURRENT_TARGET:
        ApplyCurrentBattleTargetEffectResult();
        break;

    case BATTLE_ANIM_OPCODE_INIT_RENZOKUKEN:
    {
        u8 *intervalCursor;
        u8 animationCommand;
        s32 gaugeRequested;

        g_battleRenzokukenSoundPending = 0;
        g_battleRenzokukenSoundSlot = g_battleAnimationScriptSlot;

        gaugeRequested = **scriptCursor;
        (*scriptCursor)++;

        g_battleRenzokukenIntervalFrames[0] =
            BATTLE_RENZOKUKEN_INITIAL_INTERVAL_FRAMES;

        animationCommand = **scriptCursor;
        (*scriptCursor)++;

        intervalCursor = g_battleRenzokukenIntervalFrames;

        while (animationCommand != BATTLE_ANIM_OPCODE_YIELD) {
            if (animationCommand < BATTLE_ANIM_OPCODE_BASE) {
                *intervalCursor += GetBattleModelAnimationBaseFrameCount(
                    g_battleAnimationScriptSlot,
                    animationCommand
                );
            } else if (animationCommand ==
                       BATTLE_ANIM_OPCODE_PLAY_ANIMATION) {

                intervalCursor++;
                *intervalCursor = 0;
            }

            animationCommand = **scriptCursor;
            (*scriptCursor)++;
        }

        g_battleRenzokukenSequence.triggerCount =
            intervalCursor - g_battleRenzokukenSequence.intervalFrames;

        InitializeRenzokukenTriggerSequence(&g_battleRenzokukenSequence);
        InitializeRenzokukenTriggerGauge(gaugeRequested);
        break;
    }

    case BATTLE_ANIM_OPCODE_RESTORE_BASE_ANIMATION_DATA:
    {
        struct EffectAttachment *attachment;

        operand.number = **scriptCursor;

        if (operand.number == 0) {
            operand.number = (u8)ConsumePendingOrDefaultBattleAnimationScriptId(g_battleAnimationScriptSlot);
        }

        ResetBattleEntityDefaultRotation(g_battleAnimationScriptSlot);

        {
            BattleEffectSlot *slot;

            slot = g_battleAnimationScriptSlot;

            slot->modelAnimation.object.mesh =
                slot->modelAnimation.alternateMesh;

            attachment = slot->attachment;

            if (attachment != 0) {
                attachment->animation.object.mesh =
                    attachment->animation.alternateMesh;
            }
        }

        {
            BattleEffectSlot *slot;

            slot = g_battleAnimationScriptSlot;

            slot->stateFlags.fields.secondaryFlags &=
                ~BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE;

            StartBattleAnimationScript(
                slot,
                operand.number | BATTLE_SCRIPT_REQUEST_FLAG_FORCE
            );
        }

        *scriptCursor = 0;
        return -1;
    }

    case BATTLE_ANIM_OPCODE_ALIGN_TARGET_TO_MODEL_POINT:
    {
        s32 modelPointFactor;

        modelPointFactor = ReadBattleScriptSignedHalfword(&(*scriptCursor)[1]);

        StartBattleTargetAlignmentToModelPoint(
            g_battleAnimationScriptSlot,
            &g_battleEntitySlots[g_battleActionTargetSlotIndex],
            (*scriptCursor)[0],
            modelPointFactor,
            (*scriptCursor)[3]
        );

        *scriptCursor = &(*scriptCursor)[4];
        return 0;
    }

    case BATTLE_ANIM_OPCODE_ALIGN_TARGET_TO_MODEL_POINT_MIDPOINT:
    {
        s32 modelPointFactor;

        modelPointFactor = ReadBattleScriptSignedHalfword(&(*scriptCursor)[2]);

        StartBattleTargetAlignmentToModelPointMidpoint(
            g_battleAnimationScriptSlot,
            &g_battleEntitySlots[g_battleActionTargetSlotIndex],
            (*scriptCursor)[0],
            (*scriptCursor)[1],
            modelPointFactor,
            (*scriptCursor)[4]
        );

        *scriptCursor = &(*scriptCursor)[5];
        return 0;
    }

    case BATTLE_ANIM_OPCODE_START_TARGET_SEQUENCE:
        StartBattleAnimationScript(
            &g_battleEntitySlots[g_battleActionTargetSlotIndex],
            **scriptCursor
        );

        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_PLAY_TARGET_HIT_REACTION:
        if (GetCurrentBattleTargetHitAnimationId() != 0 &&
            HandleBattleCoverOrAllowHitReaction() != 0) {

            if (g_battleActionTargetSlotIndex >= BATTLE_PARTY_SLOT_COUNT ||
                (g_battleEntitySlots[g_battleActionTargetSlotIndex].modelFlags &
                 BATTLE_MODEL_FLAG_HIT_REACTION_BLOCK_MASK) == 0) {

                TryStartBattleAnimationScript(
                    &g_battleEntitySlots[g_battleActionTargetSlotIndex],
                    **scriptCursor
                );
            }
        }

        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_START_FOOTSTEP_SCRIPT_ALT_SOUND:
        *scriptCursor = StartBattleFootstepEffectScript(
            g_battleAnimationScriptSlot,
            1,
            **scriptCursor,
            &(*scriptCursor)[1]
        );
        break;

    case BATTLE_ANIM_OPCODE_START_FOOTSTEP_SCRIPT:
        *scriptCursor = StartBattleFootstepEffectScript(
            g_battleAnimationScriptSlot,
            0,
            **scriptCursor,
            &(*scriptCursor)[1]
        );
        break;

    case BATTLE_ANIM_OPCODE_SPAWN_ACTOR_SPRITE:
        *scriptCursor = ProcessBattleAnimationScriptSprite(
            g_battleAnimationScriptSlot,
            *scriptCursor,
            0
        );
        break;

    case BATTLE_ANIM_OPCODE_SPAWN_TARGET_SPRITE:
    {
        s32 targetMissed;

        HandleBattleCoverOrAllowHitReaction();
        targetMissed = DidBattleActionMissCurrentTarget();

        *scriptCursor = ProcessBattleAnimationScriptSprite(
            &g_battleEntitySlots[g_battleEffectTargetSlotIndex],
            *scriptCursor,
            targetMissed
        );
        break;
    }

    case BATTLE_ANIM_OPCODE_PLAY_ENTITY_SOUND:
    case BATTLE_ANIM_OPCODE_PLAY_ENTITY_SOUND_ALT:
        *scriptCursor = ProcessBattleAnimationScriptSound(
            *scriptCursor,
            BATTLE_ANIM_SOUND_ENTITY
        );
        break;

    case BATTLE_ANIM_OPCODE_PLAY_SHARED_SOUND:
        *scriptCursor = ProcessBattleAnimationScriptSound(
            *scriptCursor,
            BATTLE_ANIM_SOUND_SHARED
        );
        break;

    case BATTLE_ANIM_OPCODE_PLAY_CONDITIONAL_ENTITY_SOUND:
        *scriptCursor = ProcessBattleAnimationScriptSound(
            *scriptCursor,
            BATTLE_ANIM_SOUND_MISS_FALLBACK_FLAG | BATTLE_ANIM_SOUND_ENTITY
        );
        break;

    case BATTLE_ANIM_OPCODE_PLAY_CONDITIONAL_SHARED_SOUND:
        *scriptCursor = ProcessBattleAnimationScriptSound(
            *scriptCursor,
            BATTLE_ANIM_SOUND_MISS_FALLBACK_FLAG | BATTLE_ANIM_SOUND_SHARED
        );
        break;

    case BATTLE_ANIM_OPCODE_ADVANCE_ANIMATION_FRAME:
        AdvanceBattleEntityModelAnimation(g_battleAnimationScriptSlot);
        break;

    case BATTLE_ANIM_OPCODE_SHOW_PENDING_ACTION_NAME:
        QueuePendingBattleActionNameMessage();
        break;

    case BATTLE_ANIM_OPCODE_COPY_DYNAMIC_TEXTURE:
        CopyBattleModelDynamicTextureSprite(
            g_battleAnimationScriptSlot,
            (*scriptCursor)[0],
            (*scriptCursor)[1]
        );

        *scriptCursor = &(*scriptCursor)[2];
        break;

    case BATTLE_ANIM_OPCODE_COPY_DYNAMIC_TEXTURE_INDEXED:
    {
        s32 spriteIndex;

        spriteIndex = ReadBattleAnimationScriptVariable((*scriptCursor)[1]);

        CopyBattleModelDynamicTextureSprite(
            g_battleAnimationScriptSlot,
            (*scriptCursor)[0],
            spriteIndex
        );

        *scriptCursor = &(*scriptCursor)[2];
        break;
    }

    case BATTLE_ANIM_OPCODE_SET_EYE_BLINK:
        CopyBattleModelDynamicTextureSprite(g_battleAnimationScriptSlot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_OPEN);

        if (**scriptCursor != 0) {
            g_battleAnimationScriptSlot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED;
        } else {
            g_battleAnimationScriptSlot->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED;
        }

        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_LINK_ENTITY:
    {
        BattleEffectSlot *firstLinkedSlot;
        BattleEffectSlot *slot;
        BattleEffectSlot *nextLinkedSlot;
        s32 entitySelector;

        entitySelector = **scriptCursor;

        if (entitySelector < BATTLE_ANIMATION_ENTITY_SELECTOR_ID_BASE) {
            if (entitySelector < BATTLE_PARTY_SLOT_COUNT) {
                slot = g_battleAnimationScriptSlot;
                firstLinkedSlot = slot;

                do {
                    nextLinkedSlot = slot->linkedSlot;
                    slot->linkedSlot = 0;
                    slot = nextLinkedSlot;
                } while (slot != firstLinkedSlot);
            } else {
                g_battleAnimationScriptSlot->linkedSlot =
                    &g_battleEntitySlots[entitySelector];
            }
        } else {
            for (slotIndex = 0; slotIndex < BATTLE_ENEMY_SLOT_COUNT; slotIndex++) {
                if (g_battleEntitySlots[slotIndex + BATTLE_PARTY_SLOT_COUNT].entityId ==
                    entitySelector) {

                    g_battleAnimationScriptSlot->linkedSlot =
                        &g_battleEntitySlots[slotIndex + BATTLE_PARTY_SLOT_COUNT];

                    break;
                }
            }
        }

        (*scriptCursor)++;
        break;
    }

    case BATTLE_ANIM_OPCODE_SHOW_ENEMY_AI_SCRIPT_MESSAGE:
    {
        u8 *message;

        message = CopyBattleEnemyAiMessageToRingBuffer(
            g_battleAnimationScriptSlot - g_battleEntitySlots,
            (*scriptCursor)[0]
        );

        CreateAndQueueBattleMessageTask(
            message,
            (*scriptCursor)[1],
            BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
            BATTLE_MESSAGE_WINDOW_ICON_NONE
        );

        *scriptCursor = &(*scriptCursor)[2];
        break;
    }

    case BATTLE_ANIM_OPCODE_SET_TARGET:
        operand.number = **scriptCursor;
        (*scriptCursor)++;

        if (operand.number < BATTLE_ENTITY_SLOT_COUNT) {
            InitializeBattleActorTargetTransforms(
                g_battleActionActorSlotIndex,
                (1 << operand.number) & 0xFFFF
            );
            break;
        }

        InitializeBattleActorTargetTransforms(
            (u8)(g_battleAnimationScriptSlot - g_battleEntitySlots),
            g_battleActionTargetMask
        );
        break;

    case BATTLE_ANIM_OPCODE_START_OTHER_ENTITY_SEQUENCE:
        slotIndex = 0;

        if ((*scriptCursor)[0] <
            BATTLE_ANIMATION_ENTITY_SELECTOR_ID_BASE) {

            StartBattleAnimationScript(
                &g_battleEntitySlots[(*scriptCursor)[0]],
                (*scriptCursor)[1]
            );
        } else {
            operand.slot = g_battleEntitySlots;

checkEntitySlot:
            if ((operand.slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) == 0) {
                goto nextEntitySlot;
            }

            if (operand.slot->entityId != (*scriptCursor)[0]) {
                goto nextEntitySlot;
            }

            if (operand.slot == g_battleAnimationScriptSlot) {
                goto nextEntitySlot;
            }

            StartBattleAnimationScript(
                operand.slot,
                (*scriptCursor)[1]
            );

nextEntitySlot:
            slotIndex++;
            operand.slot++;

            if (slotIndex < BATTLE_ENTITY_SLOT_COUNT) {
                goto checkEntitySlot;
            }
        }

        *scriptCursor = &(*scriptCursor)[2];
        break;

    case BATTLE_ANIM_OPCODE_TOGGLE_SHADOW_VISIBILITY:
        g_battleAnimationScriptSlot->stateFlags.fields.flags ^= BATTLE_SLOT_FLAG_HIDE_SHADOW;
        break;

    case BATTLE_ANIM_OPCODE_RESET_POSITION_XZ:
    {
        BattleEffectSlot *slot;

        slot = g_battleAnimationScriptSlot;
        slot->pos.vx = slot->basePosition.vx;
        slot->pos.vz = slot->basePosition.vz;
        break;
    }

    case BATTLE_ANIM_OPCODE_VERTICAL_CAMERA_SHAKE:
        StartBattleVerticalCameraShake(
            (*scriptCursor)[0],
            (*scriptCursor)[1],
            (*scriptCursor)[2]
        );

        *scriptCursor = &(*scriptCursor)[3];
        break;

    case BATTLE_ANIM_OPCODE_SET_SECONDARY_SCRIPT:
        g_battleAnimationScriptState->localPosition.fields.secondaryScriptId = **scriptCursor;
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_ENABLE_CAMERA_RELATIVE_YAW:
        g_battleAnimationScriptSlot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_CAMERA_RELATIVE_YAW;
        break;

    case BATTLE_ANIM_OPCODE_REMOVE_ENTITY:
        MarkBattleEntityUntargetableAndKo(
            g_battleAnimationScriptSlot - g_battleEntitySlots
        );
        break;

    case BATTLE_ANIM_OPCODE_APPROACH_ENTITY_XZ:
        StartBattleEntityApproachXZ(
            g_battleAnimationScriptSlot,
            &g_battleEntitySlots[(*scriptCursor)[0]],
            (*scriptCursor)[1]
        );

        *scriptCursor = &(*scriptCursor)[2];
        break;

    case BATTLE_ANIM_OPCODE_START_BLINK_SEQUENCE:
    {
        BattleEyeBlinkScriptTask *task;
        BattleEffectSlot *slot;
        u8 *script;
        s32 blinkScriptByte;

        task = AllocateBattleSharedTask(UpdateBattleEyeBlinkScript);

        task->slot = g_battleAnimationScriptSlot;
        script = *scriptCursor;
        task->nextEyeTextureFrame = BATTLE_EYE_TEXTURE_FRAME_CLOSED;
        task->elapsedFrames = 0;
        task->script = script;
        task->expectedScriptId = g_battleAnimationScriptState->scriptId;

        slot = g_battleAnimationScriptSlot;
        slot->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED;

        CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_OPEN);

        blinkScriptByte = **scriptCursor;
        (*scriptCursor)++;

        if (blinkScriptByte != BATTLE_EYE_BLINK_SCRIPT_END) {
            do {
                blinkScriptByte = **scriptCursor;
                (*scriptCursor)++;
            } while (blinkScriptByte !=
                     BATTLE_EYE_BLINK_SCRIPT_END);
        }

        break;
    }

    case BATTLE_ANIM_OPCODE_STEP_DYNAMIC_TEXTURE:
        StepBattleModelDynamicTexture(g_battleAnimationScriptSlot, **scriptCursor);
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_FADE_OUT_MODEL_PART:
        StartBattleModelPartFadeOut(g_battleAnimationScriptSlot, **scriptCursor);
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_ENABLE_EXTENDED_LINKED_STATUS_SYNC:
        g_battleAnimationScriptSlot->stateFlags.fields.secondaryFlags |=
            BATTLE_SLOT_FLAG2_EXTENDED_LINKED_STATUS_SYNC;
        break;

    case BATTLE_ANIM_OPCODE_DISPATCH_STAGE_COMMAND:
        EnterBattleStageOverlay(**scriptCursor);
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_FADE_OUT_BATTLE_SCREEN_TINT:
        StartBattleScreenTintFadeOut(**scriptCursor);
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_SKIP_PARAMETER:
        (*scriptCursor)++;
        break;

    case BATTLE_ANIM_OPCODE_CLEAR_PENDING_REMOVAL:
        g_battleAnimationScriptSlot->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_PENDING_REMOVAL;
        break;

    case BATTLE_ANIM_OPCODE_SET_PENDING_REMOVAL:
        g_battleAnimationScriptSlot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_PENDING_REMOVAL;
        break;

    default:
        break;
    }

    return 0;
}

void UpdateBattleEntityAnimationScripts(BattleEffectSlot *slot) {
    BattleScriptState *scriptState;
    union BattleAnimationScriptBank *scriptBank;
    u8 *scriptCursor;
    u8 *mainScriptBase;
    s32 secondaryScriptOffset;
    u16 scriptStartOffset;
    u8 scriptDelay;
    SVECTOR bottomAnchorPosition;

    g_battleAnimationScriptSlot = slot;
    g_battleAnimationScriptDecodeState = &slot->modelAnimation.decode;
    scriptState = slot->scriptState;
    g_battleAnimationScriptState = scriptState;

    scriptBank = slot->modelAnimation.object.mesh->animationScriptBank;

    if (scriptState->localPosition.fields.secondaryScriptId != 0 &&
        !(slot->stateFlags.fields.secondaryFlags &
          BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE)) {

        secondaryScriptOffset =
            scriptBank->scriptOffsets[
                scriptState->localPosition.fields.secondaryScriptId
            ];

        g_battleAnimationScriptVariableBank = scriptState->secondaryScriptVariables;

        RunBattleScript(
            &scriptBank->data[secondaryScriptOffset],
            ProcessBattleAnimationScriptOpcode,
            ReadBattleAnimationScriptVariable,
            WriteBattleAnimationScriptVariable
        );
    }

    g_battleAnimationScriptVariableBank = g_battleAnimationScriptState->mainScriptVariables;

    do {
        scriptState = g_battleAnimationScriptState;
        scriptBank = slot->modelAnimation.object.mesh->animationScriptBank;

        mainScriptBase =
            &scriptBank->data[
                scriptBank->scriptOffsets[scriptState->scriptId]
            ];

        scriptCursor = &mainScriptBase[scriptState->scriptOffset];

        if (scriptState->flags & BATTLE_SCRIPT_FLAG_INITIALIZE) {
            scriptState->flags &= ~BATTLE_SCRIPT_FLAG_INITIALIZE;

            scriptCursor = RunBattleScript(
                scriptCursor,
                ProcessBattleAnimationScriptOpcode,
                ReadBattleAnimationScriptVariable,
                WriteBattleAnimationScriptVariable
            );

            if (!(g_battleAnimationScriptState->flags & BATTLE_SCRIPT_FLAG_INITIALIZE)) {
                if (!(g_battleAnimationScriptState->flags &
                      BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_STARTED)) {
                    if (AdvanceBattleEntityModelAnimation(g_battleAnimationScriptSlot)) {
                        StartBattleEntityModelAnimation(
                            g_battleAnimationScriptSlot,
                            g_battleAnimationScriptDecodeState->fields.animationId
                        );

                        g_battleAnimationScriptState->flags |=
                            BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_STARTED;
                    }
                }
            }
        } else {
            if (AdvanceBattleEntityModelAnimation(g_battleAnimationScriptSlot)) {
                UpdateBattleEntityBoneMatrices(g_battleAnimationScriptSlot);

                g_battleAnimationScriptState->flags =
                    (g_battleAnimationScriptState->flags |
                     BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_COMPLETE) &
                    ~BATTLE_SCRIPT_FLAG_WAIT_FOR_MODEL_ANIMATION;
            } else {
                g_battleAnimationScriptState->flags &=
                    ~BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_COMPLETE;
            }

            if (!(g_battleAnimationScriptState->flags &
                  BATTLE_SCRIPT_FLAG_WAIT_FOR_MODEL_ANIMATION)) {
                scriptDelay = g_battleAnimationScriptState->delayFrames;

                if (scriptDelay == 0) {
                    scriptCursor = RunBattleScript(
                        scriptCursor,
                        ProcessBattleAnimationScriptOpcode,
                        ReadBattleAnimationScriptVariable,
                        WriteBattleAnimationScriptVariable
                    );
                } else {
                    g_battleAnimationScriptState->delayFrames = scriptDelay - 1;
                }
            }
        }
    } while (scriptCursor == NULL);

    scriptStartOffset =
        scriptBank->scriptOffsets[g_battleAnimationScriptState->scriptId];

    mainScriptBase = &scriptBank->data[scriptStartOffset];

    g_battleAnimationScriptState->scriptOffset = scriptCursor - mainScriptBase;

    if (g_battleAnimationScriptState->pendingScriptId != BATTLE_ANIMATION_SCRIPT_PENDING_NONE &&
        (g_battleAnimationScriptState->flags &
         BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED)) {
        StartBattleAnimationScript(
            g_battleAnimationScriptSlot,
            g_battleAnimationScriptState->pendingScriptId
        );
    }

    if (g_battleRenzokukenSoundPending != 0) {
        CalculateBattleModelPointWorldPosition(
            g_battleRenzokukenSoundSlot,
            BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
            0,
            &bottomAnchorPosition
        );

        QueueBattleEntitySoundEffectAtPosition(
            g_battleRenzokukenSoundSlot,
            g_battleRenzokukenSoundSlot->entityId == CHAR_SQUALL,
            0,
            &bottomAnchorPosition
        );

        g_battleRenzokukenSoundPending = 0;
    }

    g_battleAnimationScriptState->localPosition.fields.frameCount++;
}

void InitializeBattleAnimationScript(BattleEffectSlot *slot, s32 scriptId) {
    BattleScriptState *scriptState;

    if (slot->entityId == BATTLE_ENTITY_ID_C0M127) {
        return;
    }

    scriptState = slot->scriptState;

    if (HasBattleAnimationScript(slot, scriptId) == 0) {
        scriptState->flags |= BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED;
    } else {
        scriptState->scriptId = scriptId;
        scriptState->pendingScriptId = BATTLE_ANIMATION_SCRIPT_PENDING_NONE;
        scriptState->scriptOffset = 0;
        scriptState->flags = BATTLE_SCRIPT_FLAG_INITIALIZE;
        scriptState->localPosition.fields.frameCount = 0;
    }
}

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *firstSlot;
    u8 reserved10[5];
    u8 scriptId;
} BattleLinkedAnimationScriptTask;

static s32 InitializeLinkedBattleAnimationScriptsTask(BattleTaskHeader *taskHeader) {
    BattleLinkedAnimationScriptTask *task = (BattleLinkedAnimationScriptTask *)taskHeader;
    BattleEffectSlot *slot;
    BattleEffectSlot *firstSlot;

    slot = task->firstSlot;
    firstSlot = slot;

    do {
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            InitializeBattleAnimationScript(slot, task->scriptId);
        }

        slot = slot->linkedSlot;
    } while (slot != firstSlot && slot != NULL);

    return BATTLE_TASK_FINISHED;
}

void StartBattleAnimationScript(BattleEffectSlot *slot, s32 scriptId) {
    BattleEffectSlot *firstSlot;
    BattleLinkedAnimationScriptTask *task;

    if (scriptId == 0) {
        return;
    }

    if ((slot->modelFlags & BATTLE_MODEL_FLAG_FROZEN_MASK) != 0) {
        if (!(scriptId & BATTLE_SCRIPT_REQUEST_FLAG_FORCE)) {
            return;
        }
    }

    scriptId &= ~BATTLE_SCRIPT_REQUEST_FLAG_FORCE;

    if (slot->linkedSlot != 0) {
        task = AllocateBattleSharedTask(InitializeLinkedBattleAnimationScriptsTask);

        if (task == 0) {
            return;
        }

        task->firstSlot = slot;
        task->scriptId = scriptId;

        firstSlot = slot;

loop:
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            slot->scriptState->flags &=
                ~BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED;
        }

        slot = slot->linkedSlot;

        if (slot == firstSlot) {
            return;
        }

        if (slot == 0) {
            return;
        }

        goto loop;
    } else {
        InitializeBattleAnimationScript(slot, scriptId);
    }
}
