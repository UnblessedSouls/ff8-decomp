#include "common.h"
#include "kernel.h"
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
 * @file bc_object12.c
 * @brief Battle target reactions and action result displays, effect dispatch, camera reference transforms.
 */

enum {
    BATTLE_EFFECT_SEGMENT_REFERENCE_LENGTH = 5000,
    BATTLE_EFFECT_SEGMENT_SCALE_SHIFT = 12,
    BATTLE_EFFECT_SEGMENT_UNIT_SCALE = 0x1000
};

enum {
    BATTLE_ACTION_SINGLE_TARGET_COUNT = 1,
    BATTLE_ENTITY_ID_BOTTOM_ANCHOR_POSITION_60 = 0x60,
    BATTLE_ENTITY_ID_BOTTOM_ANCHOR_POSITION_61 = 0x61,
    BATTLE_ACTION_DISTANCE_SCALE = 625,
    BATTLE_ACTION_DISTANCE_SHIFT = 9,
    BATTLE_ACTION_SIZE_DISTANCE_SCALE = 125,
    BATTLE_ACTION_SIZE_DISTANCE_SHIFT = 8,
    BATTLE_ACTION_SELF_TARGET_DISTANCE = 1000,
    BATTLE_ACTION_ANCHOR_EFFECT_TO_EFFECT = 0,
    BATTLE_ACTION_ANCHOR_EFFECT_TO_BOTTOM = 1,
    BATTLE_ACTION_ANCHOR_BOTTOM_TO_EFFECT = 2,
    BATTLE_ACTION_ANCHOR_BOTTOM_TO_BOTTOM = 3,
    BATTLE_ACTION_SEGMENT_GROUND_TO_GROUND = 0,
    BATTLE_ACTION_SEGMENT_EFFECT_TO_EFFECT = 1,
    BATTLE_ACTION_SEGMENT_EFFECT_TO_BOTTOM = 2,
    BATTLE_ACTION_SEGMENT_BOTTOM_TO_EFFECT = 3,
    BATTLE_ACTION_SEGMENT_BOTTOM_TO_BOTTOM = 4,
    BATTLE_ACTION_SEGMENT_MATRIX_COUNT = 5,
    BATTLE_ACTION_TARGET_REFERENCE = BATTLE_ACTION_SEGMENT_MATRIX_COUNT,
    BATTLE_ACTION_GEOMETRY_MATRIX_COUNT
};

enum {
    BATTLE_REFERENCE_SLOT_SHIFT = 4,
    BATTLE_REFERENCE_ACTOR = 9,
    BATTLE_REFERENCE_TARGET = 10,
    BATTLE_REFERENCE_POINT_MASK = 0xF,
    BATTLE_REFERENCE_NO_TRANSFORM = 0xF1,
    BATTLE_REFERENCE_ACTOR_TARGET = 0xF2,
    BATTLE_REFERENCE_CAMERA_POSITION = 0xF3,
    BATTLE_REFERENCE_CAMERA_TARGET = 0xF4,
    BATTLE_REFERENCE_EFFECT_TO_EFFECT = 0xF5,
    BATTLE_REFERENCE_EFFECT_TO_BOTTOM = 0xF6,
    BATTLE_REFERENCE_BOTTOM_TO_EFFECT = 0xF7,
    BATTLE_REFERENCE_BOTTOM_TO_BOTTOM = 0xF8,
    BATTLE_REFERENCE_MATRIX_F9 = 0xF9,
    BATTLE_REFERENCE_SEGMENT_BASE = BATTLE_REFERENCE_EFFECT_TO_EFFECT - BATTLE_ACTION_SEGMENT_EFFECT_TO_EFFECT
};

enum {
    BATTLE_DUEL_OVERLAY_FIRST_MOVE = 2,
    BATTLE_DUEL_OVERLAY_END_COMBO = 8,
    BATTLE_DUEL_NO_FINISHER = 0,
    BATTLE_DUEL_FINISHER_INDEX_BIAS = 0x100 + 1 - BATTLE_DUEL_FIRST_FINISHER,
    BATTLE_DUEL_OVERLAY_PENDING = 0,
    BATTLE_DUEL_OVERLAY_MOVE_COMPLETE = 1
};

enum {
    BATTLE_SHOT_OVERLAY_FINISH = 1,
    BATTLE_SHOT_OVERLAY_FIRE = 2,
    BATTLE_SHOT_OVERLAY_FIRE_COMPLETE = 1
};

enum {
    BATTLE_EFFECT_CONTEXT_HAS_REFLECT_FLAG = 0x02
};

enum {
    BATTLE_ABILITY_ID_MOOMBA = 0x0F,
    BATTLE_ABILITY_ID_CARBUNCLE = 0x46,
    BATTLE_ABILITY_ID_NONE = 0xFFFF,
    BATTLE_ANIMATION_SEQUENCE_NONE = 0
};

enum {
    BATTLE_STATE_SUPPRESS_NEXT_CRITICAL_HIT_FLASH_FLAG = 0x10000000
};

enum {
    BATTLE_RESULT_DISPLAY_DAMAGE = 0,
    BATTLE_RESULT_DISPLAY_HEAL = 1,
    BATTLE_RESULT_DISPLAY_ANIMATIONS = 2,
    BATTLE_RESULT_DISPLAY_FRAMES = 10,
    BATTLE_RESULT_DISPLAY_ICON_CAPACITY = 8,
    BATTLE_RESULT_DISPLAY_MIN_X = 32,
    BATTLE_RESULT_DISPLAY_MAX_X = 288,
    BATTLE_RESULT_DISPLAY_MIN_Y = 32,
    BATTLE_RESULT_DISPLAY_MAX_Y = 152,
    BATTLE_RESULT_DISPLAY_BANNER_SPACING = 12,
    BATTLE_RESULT_DISPLAY_FADE_MASK = 0x0F,
    BATTLE_RESULT_DISPLAY_FADE_SHIFT = 8,
    BATTLE_RESULT_DISPLAY_SEMITRANSPARENT = 4,
    BATTLE_RESULT_DISPLAY_MISS_HALF_WIDTH = 8,
    BATTLE_RESULT_DISPLAY_DIGIT_HALF_WIDTH = 4,
    BATTLE_RESULT_DISPLAY_HIGHEST_PLACE = 10000,
    BATTLE_RESULT_DISPLAY_DAMAGE_COLOR = 0x808080,
    BATTLE_RESULT_DISPLAY_HEAL_COLOR = 0x408040
};

enum {
    BATTLE_ANIMATION_SEQUENCE_PHYSICAL_COVER = 0x16
};

enum {
    BATTLE_PRIMARY_TARGET_LIVE_STATUS_MASK = BATTLE_STATUS_DEFEND | BATTLE_STATUS_BACK_ATTACKED
};

enum {
    BATTLE_SLOT_EFFECT_APPLICATION_MASK = BATTLE_SLOT_FLAG_ACTIVE | BATTLE_SLOT_FLAG_PENDING_REMOVAL,

    BATTLE_EFFECT_ANIM_PROTECT = 0x27,
    BATTLE_EFFECT_ANIM_SHELL = 0x28,
    BATTLE_EFFECT_ANIM_REFLECT = 0x26,

    BATTLE_CRITICAL_HIT_FLASH_FADE_FRAMES = 0,
    BATTLE_CRITICAL_HIT_FLASH_HOLD_FRAMES = 1,
    BATTLE_CRITICAL_HIT_FLASH_INTENSITY = 0xFF,

    BATTLE_EFFECT_NO_SECONDARY_SLOT = 0xFF,
    BATTLE_ENTITY_ID_C0M124 = 0x8C,
    BATTLE_STAGE_OVERLAY_C0M124_TARGET_RESULT = 3,
    BATTLE_SFX_ENEMY_DEATH_FIRST = 0xD,
    BATTLE_SFX_ENEMY_DEATH_SECOND = 0xE,
    BATTLE_SFX_ENEMY_DEATH_FIRST_KEY_ON_MASK = 8,
    BATTLE_SFX_ENEMY_DEATH_SECOND_KEY_ON_MASK = 0x10,
    BATTLE_TARGET_EFFECT_TASK_CAPACITY = 20
};

typedef struct {
    s8 verticalOffset;
    u8 fade;
} BattleResultDisplayFrame;

typedef struct {
    u8 animationIndex;
    u8 frameIndex;
    u16 halfWidth;
    u8 icons[BATTLE_RESULT_DISPLAY_ICON_CAPACITY];
    union {
        s16 targetSlotIndex;
        s32 packed;
        DVECTOR screen;
    } anchor;
    union BattleModelColorCode color;
} BattleResultDisplay;

typedef struct {
    union {
        u32 packed;
        DVECTOR screen;
    } position;
    union BattleModelColorCode color;
    SVECTOR worldPosition;
    s32 depthCue;
    s32 projectionFlags;
} BattleResultDisplayScratch;

typedef struct BattleTargetEffectTask BattleTargetEffectTask;

struct BattleTargetEffectTask {
    BattleTaskHeader header;
    union {
        struct {
            u8 targetSlotIndex;
        } petrify;
        BattleResultDisplay display;
    } effectState;
};

extern BattleResultDisplayFrame
    g_battleResultDisplayFrames[BATTLE_RESULT_DISPLAY_ANIMATIONS][BATTLE_RESULT_DISPLAY_FRAMES];
extern struct BattleTaskPool g_battleTargetEffectTaskPool;
extern BattleTargetEffectTask g_battleTargetEffectTasks[BATTLE_TARGET_EFFECT_TASK_CAPACITY];
/* This file calls the loaded overlay entry; other files use its address as data. */
extern struct BattleTaskPool *func_801A0000(BattleEffectOverlayContext *context);
extern BattleSpritePackedParameters g_battleEnemyDeathEffectParams;

typedef struct {
    u32 unk00[4];
    SVECTOR rotation;
    SVECTOR actorGroundPosition;
    SVECTOR targetGroundPosition;
    SVECTOR actorEffectAnchor;
    SVECTOR targetEffectAnchor;
    SVECTOR actorBottomAnchor;
    SVECTOR targetBottomAnchor;
    u32 unk48[12];
} BattleActionGeometryWork;

extern s16 g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_MATRIX_COUNT];

extern MATRIX g_battleActionGeometryMatrices[BATTLE_ACTION_GEOMETRY_MATRIX_COUNT];

typedef struct {
    VECTOR delta;
    u32 unk10[4];
    MATRIX matrix;
    u32 unk40[4];
} BattleEffectMatrixScratch;

static s32 BuildBattleEffectSegmentMatrix(SVECTOR *start, SVECTOR *end, MATRIX *matrix, SVECTOR *rotation);
static s32 ResolveBattleCameraReferenceMatrix(s16 referenceId, MATRIX *transform);

static s32 ApplyBattleActionResultsWhenTargetsReady(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    u8 effectState = task->state;
    BattleActionQueueEntry *queueEntry = task->queueEntry;

    switch (effectState) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        if (IsAnyBattleEffectTargetAnimationPending() != 0) {
            return BATTLE_TASK_RUNNING;
        }
        task->state = task->state + 1;
    case BATTLE_EFFECT_HANDLER_STATE_READY:
        ApplyBattleEffectCommandResults();
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }
}

s32 UpdateBattleDuelEffect(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;
    s32 moveId = g_battleEffectCommand->abilityId;
    u8 state = task->state;

    switch (state) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        QueuePendingBattleActionNameMessage();
        InitializeBattleEffectOverlayContext();
        if ((u32)moveId < BATTLE_DUEL_FIRST_FINISHER) {
            g_battleEffectOverlayContext.operation = moveId + BATTLE_DUEL_OVERLAY_FIRST_MOVE;
        } else if (moveId == BATTLE_DUEL_END_SEQUENCE || moveId == BATTLE_DUEL_PREPARE_FINISHER) {
            g_battleEffectOverlayContext.operation = BATTLE_DUEL_OVERLAY_END_COMBO;
            if (moveId == BATTLE_DUEL_END_SEQUENCE) {
                g_battleEffectOverlayContext.duelFinisherIndex = BATTLE_DUEL_NO_FINISHER;
            } else {
                g_battleEffectOverlayContext.duelFinisherIndex =
                    (u8)g_battleEffectCommand->effectId + BATTLE_DUEL_FINISHER_INDEX_BIAS;
            }
        }
        g_battleEffectOverlayContext.result = BATTLE_DUEL_OVERLAY_PENDING;
        func_801A0000(&g_battleEffectOverlayContext);
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        ((BattleEffectHandlerState *)taskHeader)->state++;
        break;

    case BATTLE_EFFECT_HANDLER_STATE_READY: {
        u16 actionId = moveId;

        if (actionId != BATTLE_DUEL_END_SEQUENCE && actionId != BATTLE_DUEL_PREPARE_FINISHER) {
            if (g_battleEffectOverlayContext.result != BATTLE_DUEL_OVERLAY_MOVE_COMPLETE) {
                return BATTLE_TASK_RUNNING;
            }
            if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
                break;
            }
            goto complete;
        }
        if (IsBattleActionEffectPlaybackPending() != 0) {
            return BATTLE_TASK_RUNNING;
        }
        EndBattleActionCameraAndRestoreStatusVisuals();
        if (moveId == BATTLE_DUEL_END_SEQUENCE) {
            g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        }

complete:
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }
    }
    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleShotEffect(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;
    s32 state = task->state;
    BattleActionCommand *command = g_battleEffectCommand;
    s32 effectFlags;

    switch (state) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        InitializeBattleEffectOverlayContext();
        if (g_battleEffectCommand->commandType == BATTLE_COMMAND_TYPE_SHOT_FIRE) {
            g_battleEffectOverlayContext.operation = BATTLE_SHOT_OVERLAY_FIRE;
        } else {
            g_battleEffectOverlayContext.operation = BATTLE_SHOT_OVERLAY_FINISH;
        }
        func_801A0000(&g_battleEffectOverlayContext);
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        ((BattleEffectHandlerState *)taskHeader)->state++;
        break;

    case BATTLE_EFFECT_HANDLER_STATE_READY:
        if (command->commandType == BATTLE_COMMAND_TYPE_SHOT_FIRE) {
            if (g_battleEffectOverlayContext.result != BATTLE_SHOT_OVERLAY_FIRE_COMPLETE) {
                return BATTLE_TASK_RUNNING;
            }
            if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
                break;
            }
            queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            goto complete;
        }
        effectFlags = IsBattleActionEffectPlaybackPending();
        if (effectFlags != 0) {
            break;
        }
        EndBattleActionCameraAndRestoreStatusVisuals();
        effectFlags = ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        g_battleStateFlags &= effectFlags;
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;

complete:
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

void InitializeBattleActionEffectContext(BattleActionCommand *command) {
    s32 commandIndex;
    s32 resultIndex;
    u8 lastRelativeEntryIndex;
    u8 flags;
    u8 secondarySlotIndex;

    g_battleEffectCommand = command;
    g_battleEffectTargetResultCursor = command->targetResults;
    g_battleEffectActorSlot = &g_battleEntitySlots[command->actorSlotIndex];
    g_battleEffectPrimaryTargetMask = 0;
    g_battleEffectSecondaryTargetMask = 0;
    g_battleEffectOverlayInitialFlags = 0;
    g_battlePendingActionDisplayName = command->displayName;

    lastRelativeEntryIndex = command->lastRelativeEntryIndex;
    commandIndex = 0;

    if (commandIndex < lastRelativeEntryIndex + 1) {
        do {
            resultIndex = 0;

            if (command->targetResultCount != 0) {
                do {
                    g_battleEffectPrimaryTargetMask |=
                        1 << command->targetResults[resultIndex].primary.slotIndex;

                    flags =
                        command->targetResults[resultIndex].primary.outcomeFlags;

                    if (flags & BATTLE_RESULT_OUTCOME_COVER) {
                        secondarySlotIndex =
                            flags >> BATTLE_RESULT_COVER_TARGET_SHIFT;

                        g_battleEffectSecondaryTargetMask |= 1 << secondarySlotIndex;
                        g_battleEffectProtectedSlotIndex = secondarySlotIndex;
                    }

                    if ((command->targetResults[resultIndex].primary.effectFlags &
                         BATTLE_RESULT_EFFECT_DEFENSE_MASK) ==
                        BATTLE_RESULT_EFFECT_REFLECT) {
                        g_battleEffectOverlayInitialFlags |= BATTLE_EFFECT_CONTEXT_HAS_REFLECT_FLAG;
                    }

                    resultIndex++;
                } while (resultIndex < command->targetResultCount);
            }

            commandIndex++;
            command++;
        } while (commandIndex < lastRelativeEntryIndex + 1);
    }

    g_battleEffectTargetResultCount = g_battleEffectCommand->targetResultCount;
    resultIndex = g_battleEffectTargetResultCount != 0;

    if (resultIndex) {
        g_battleEffectTargetSlotIndex = g_battleEffectCommand->targetResults[0].primary.slotIndex;
    }

    g_battleLastActionActorSlotIndex = g_battleEffectCommand->actorSlotIndex;
}

s32 DispatchBattleEffectHandler(BattleActionQueueEntry *queueEntry) {
    BattleTaskCallback handler;
    BattleEffectHandlerState *task;

    InitializeBattleActionEffectContext(queueEntry->commandData.command);

    switch (g_battleEffectCommand->commandType) {
    case BATTLE_COMMAND_NONE:
        if (g_battleEffectCommand->targetResultCount != 0) {
            handler = ApplyBattleActionResultsWhenTargetsReady;
        } else {
            handler = UpdateBattleActorAnimationWithoutTargets;
        }
        break;

    case BATTLE_COMMAND_MINIMOG:
    case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
    case BATTLE_COMMAND_TYPE_GF_SUMMON:
        if ((g_battleEffectCommand->abilityId == BATTLE_ABILITY_ID_CARBUNCLE) ||
            (g_battleEffectCommand->abilityId == BATTLE_ABILITY_ID_MOOMBA)) {
            handler = UpdateBattleActionEffectSequence;

            g_battleEffectCommand->animationSequenceId =
                BATTLE_ANIMATION_SEQUENCE_CAST;

            g_battleStateFlags |=
                BATTLE_STATE_FORCE_ROTATING_PARTICLE_EMITTER_FLAG;
        } else {
            handler = UpdateBattleGFSummonSequence;
        }
        break;

    case BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK:
    case BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK:
        handler = UpdateBattleAttackPartyModelFadeSequence;
        break;

    case BATTLE_COMMAND_TYPE_REFLECTED_MAGIC:
        handler = UpdateBattleQueuedMagicEffect;
        break;

    case BATTLE_COMMAND_TYPE_DUEL_SEQUENCE:
        handler = UpdateBattleDuelEffect;
        break;

    case BATTLE_COMMAND_TYPE_SHOT_FIRE:
    case BATTLE_COMMAND_TYPE_SHOT_FINISH:
        handler = UpdateBattleShotEffect;
        break;

    case BATTLE_COMMAND_TYPE_ANIMATION_ONLY:
        handler = UpdateBattleEffectOverlayWithoutActorAnimation;
        break;

    case BATTLE_COMMAND_DARKSIDE:
        g_battleStateFlags |=
            BATTLE_STATE_SUPPRESS_NEXT_CRITICAL_HIT_FLASH_FLAG;

    default:
        if (g_battleEffectCommand->abilityId != BATTLE_ABILITY_ID_NONE) {
            if (g_battleEffectCommand->effectId == BATTLE_EFFECT_ID_NONE) {
                handler = UpdateBattleActionWithoutEffectOverlay;
            } else if (g_battleEffectCommand->animationSequenceId ==
                       BATTLE_ANIMATION_SEQUENCE_NONE) {
                handler = UpdateBattleEffectOverlayWithoutActorAnimation;
            } else {
                handler = UpdateBattleActionEffectSequence;
            }
        } else {
            handler = UpdateBattleEffectOverlayWithoutAbility;
        }
        break;
    }

    task = AllocateBattleActionQueueHandlerTask(handler);
    task->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
    task->queueEntry = queueEntry;

    return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;
}

s32 UpdateDeferredBattlePetrifyTask(BattleTaskHeader *taskHeader) {
    BattleTargetEffectTask *task = (BattleTargetEffectTask *)taskHeader;
    BattleEffectSlot *slots = g_battleEntitySlots;
    BattleEffectSlot *targetSlot = &slots[task->effectState.petrify.targetSlotIndex];

    if (!(targetSlot->modelFlags & BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK) &&
        !(targetSlot->scriptState->flags & BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK)) {
        return BATTLE_TASK_RUNNING;
    }
    ApplyBattleEntityModelFlags(&g_battleEntitySlots[task->effectState.petrify.targetSlotIndex], BATTLE_MODEL_FLAG_PETRIFY);
    return BATTLE_TASK_FINISHED;
}

void StartPhysicalAttackCoverAnimation(BattleEntityEffect *command) {
    BattleEffectSlot *coveringSlot;
    BattleEffectSlot *protectedSlot;
    BattleEffectSlot *slotBase;
    u8 flags;

    if ((g_battleStateFlags & BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE) == 0) {
        flags = command->outcomeFlags;

        if (flags & BATTLE_RESULT_OUTCOME_COVER) {
            slotBase = g_battleEntitySlots;

            coveringSlot = &slotBase[command->slotIndex];
            protectedSlot = &slotBase[flags >> BATTLE_RESULT_COVER_TARGET_SHIFT];

            coveringSlot->pos.vx = protectedSlot->basePosition.vx;
            coveringSlot->pos.vz = protectedSlot->basePosition.vz;

            StartBattleAnimationScript(coveringSlot, BATTLE_ANIMATION_SEQUENCE_PHYSICAL_COVER);
            StartBattleEntityEffect(protectedSlot, BATTLE_SLOT_EFFECT_STATE_COVER_STEP_BACK);
        }
    }
}

void RequestBattleHitAnimation(BattleEffectSlot *targetSlot, s32 hitAnimationId) {
    if (targetSlot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        if ((targetSlot->modelFlags & BATTLE_MODEL_FLAG_HIT_REACTION_BLOCK_MASK) &&
            hitAnimationId != BATTLE_HIT_ANIMATION_DEATH) {
            return;
        }

        if (targetSlot->scriptState->flags & BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK) {
            if (hitAnimationId != 0) {
                targetSlot->scriptState->defaultScriptId = BATTLE_ANIMATION_SCRIPT_IDLE;
                StartBattleAnimationScript(targetSlot, hitAnimationId);
            }
        } else {
            targetSlot->scriptState->defaultScriptId = BATTLE_ANIMATION_SCRIPT_IDLE;
        }
    } else if (hitAnimationId != 0 &&
               (targetSlot->scriptState->flags & BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK)) {
        StartBattleAnimationScript(targetSlot, hitAnimationId);
    } else {
        RequestBattleAnimationScript(targetSlot, hitAnimationId);
    }
}

static inline BattleTargetEffectTask *GetBattleTargetEffectTask(BattleTaskHeader *taskHeader) {
    return (BattleTargetEffectTask *)taskHeader;
}

s32 UpdateAndRenderBattleActionResultDisplay(BattleTaskHeader *taskHeader) {
    BattleResultDisplayScratch *scratch;
    BattleResultDisplayFrame *frame;
    SVECTOR *worldPosition;
    u8 firstIcon;

    scratch = AllocateBattleScratchpad(sizeof(BattleResultDisplayScratch));
    if (GetBattleTargetEffectTask(taskHeader)->effectState.display.frameIndex == 0) {
        worldPosition = &scratch->worldPosition;
        CalculateBattleModelPointWorldPosition(
            &g_battleEntitySlots[GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.targetSlotIndex],
            BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0, ONE, worldPosition);
        LoadBattleCameraMatrixToGTE();
        RotTransPers(worldPosition, &GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.packed,
            &scratch->depthCue, &scratch->projectionFlags);

        if (GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vx < BATTLE_RESULT_DISPLAY_MIN_X) {
            GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vx = BATTLE_RESULT_DISPLAY_MIN_X;
        } else if (GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vx > BATTLE_RESULT_DISPLAY_MAX_X) {
            GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vx = BATTLE_RESULT_DISPLAY_MAX_X;
        }
        if (GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vy < BATTLE_RESULT_DISPLAY_MIN_Y) {
            GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vy = BATTLE_RESULT_DISPLAY_MIN_Y;
        } else if (GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vy > BATTLE_RESULT_DISPLAY_MAX_Y) {
            GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vy = BATTLE_RESULT_DISPLAY_MAX_Y;
        }
    }

    frame = &g_battleResultDisplayFrames[GetBattleTargetEffectTask(taskHeader)->effectState.display.animationIndex][GetBattleTargetEffectTask(taskHeader)->effectState.display.frameIndex];
    scratch->position.screen.vx = (u16)GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vx - GetBattleTargetEffectTask(taskHeader)->effectState.display.halfWidth;
    scratch->position.screen.vy = (u16)GetBattleTargetEffectTask(taskHeader)->effectState.display.anchor.screen.vy + frame->verticalOffset;
    if (frame->fade == 0) {
        scratch->color.packed = GetBattleTargetEffectTask(taskHeader)->effectState.display.color.packed;
    } else {
        SetFarColor(0, 0, 0);
        DpqColor(&GetBattleTargetEffectTask(taskHeader)->effectState.display.color.channels,
            (frame->fade & BATTLE_RESULT_DISPLAY_FADE_MASK) << BATTLE_RESULT_DISPLAY_FADE_SHIFT,
            &scratch->color.channels);
        scratch->color.channels.cd = BATTLE_RESULT_DISPLAY_SEMITRANSPARENT;
    }

    firstIcon = GetBattleTargetEffectTask(taskHeader)->effectState.display.icons[0];
    if (firstIcon != ICON_DOUBLE_BANNER) {
        DrawBattleIconString(GetBattleGraphics()->leadingOT, scratch->position.packed,
            GetBattleTargetEffectTask(taskHeader)->effectState.display.icons, scratch->color.packed);
    } else {
        GetBattleTargetEffectTask(taskHeader)->effectState.display.icons[0] = ICON_TRIPLE_BANNER;
        DrawBattleIconString(GetBattleGraphics()->leadingOT, scratch->position.packed,
            GetBattleTargetEffectTask(taskHeader)->effectState.display.icons, scratch->color.packed);
        GetBattleTargetEffectTask(taskHeader)->effectState.display.icons[0] = firstIcon;
        scratch->position.screen.vy -= BATTLE_RESULT_DISPLAY_BANNER_SPACING;
        DrawBattleIconString(GetBattleGraphics()->leadingOT, scratch->position.packed,
            GetBattleTargetEffectTask(taskHeader)->effectState.display.icons, scratch->color.packed);
    }

    ReleaseBattleScratchpad(sizeof(BattleResultDisplayScratch));
    GetBattleTargetEffectTask(taskHeader)->effectState.display.frameIndex++;
    return (u8)GetBattleTargetEffectTask(taskHeader)->effectState.display.frameIndex >= BATTLE_RESULT_DISPLAY_FRAMES ?
        BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

void QueueBattleActionResultDisplay(BattleEntityEffect *effect) {
    BattleTargetEffectTask *task;
    u8 *nextIcon;
    s32 hpAmount;
    s32 divisor;
    s32 halfWidth;

    if (effect->effectFlags & BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY) {
        if (!(effect->outcomeFlags & BATTLE_RESULT_OUTCOME_DOUBLE_TRIPLE)) {
            return;
        }
    }

    task = (BattleTargetEffectTask *)AllocateAndPrependBattleTask(
        &g_battleTargetEffectTaskPool, UpdateAndRenderBattleActionResultDisplay);
    if (task == NULL) {
        return;
    }

    task->effectState.display.animationIndex = BATTLE_RESULT_DISPLAY_DAMAGE;
    task->effectState.display.frameIndex = 0;
    task->effectState.display.anchor.targetSlotIndex = effect->slotIndex;
    if (effect->outcomeFlags & BATTLE_RESULT_OUTCOME_MISS) {
        halfWidth = BATTLE_RESULT_DISPLAY_MISS_HALF_WIDTH;
        task->effectState.display.icons[0] = ICON_MISS;
        task->effectState.display.icons[1] = 0;
    } else if (effect->outcomeFlags & BATTLE_RESULT_OUTCOME_DOUBLE_TRIPLE) {
        halfWidth = 0;
        task->effectState.display.icons[0] = ICON_DOUBLE_BANNER;
        task->effectState.display.icons[1] = 0;
    } else {
        hpAmount = effect->hpAmount;
        divisor = BATTLE_RESULT_DISPLAY_HIGHEST_PLACE;
        while (hpAmount < divisor && divisor >= 2) {
            divisor /= 10;
        }
        nextIcon = task->effectState.display.icons;
        halfWidth = 0;
        do {
            *nextIcon = hpAmount / divisor + ICON_BIG_DIGIT_0;
            hpAmount %= divisor;
            divisor /= 10;
            halfWidth += BATTLE_RESULT_DISPLAY_DIGIT_HALF_WIDTH;
            nextIcon++;
        } while (hpAmount >= 0 && divisor > 0);
        *nextIcon = 0;
    }

    task->effectState.display.halfWidth = halfWidth;
    if (effect->outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL) {
        task->effectState.display.animationIndex = BATTLE_RESULT_DISPLAY_HEAL;
        task->effectState.display.color.packed = BATTLE_RESULT_DISPLAY_HEAL_COLOR;
    } else {
        task->effectState.display.animationIndex = BATTLE_RESULT_DISPLAY_DAMAGE;
        task->effectState.display.color.packed = BATTLE_RESULT_DISPLAY_DAMAGE_COLOR;
    }
}

void ApplyPrimaryBattleTargetStatusModelFlags(BattleEffectSlot *targetSlot, u16 persistentStatus, u32 battleStatus) {
    s32 targetSlotIndex = targetSlot - g_battleEntitySlots;

    ApplyBattleStatusModelFlags(targetSlot, persistentStatus,
                                (battleStatus & ~BATTLE_PRIMARY_TARGET_LIVE_STATUS_MASK) |
                                (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_PRIMARY_TARGET_LIVE_STATUS_MASK));
}


void ApplyBattleTargetEffectResult(BattleTargetEffectResult *targetResult) {
    BattleEffectSlot *targetSlot;
    BattleEffectSlot *effectSlots;
    BattleTargetEffectTask *petrifyTask;
    s32 defenseAnimationType;
    u16 secondarySlotOrPersistentStatus;

    targetSlot = &g_battleEntitySlots[targetResult->primary.slotIndex];
    effectSlots = g_battleEntitySlots;

    CommitBattleActionTargetResults(targetResult);

    if (targetSlot->entityId == BATTLE_ENTITY_ID_C0M124) {
        EnterBattleStageOverlay(BATTLE_STAGE_OVERLAY_C0M124_TARGET_RESULT);
    }

    if ((targetSlot->stateFlags.packed & BATTLE_SLOT_EFFECT_APPLICATION_MASK) !=
        BATTLE_SLOT_FLAG_ACTIVE) {
        return;
    }

    if (((targetResult->primary.persistentStatus.orderedValue &
          STATUS_PETRIFY) &&
         ((targetSlot->modelFlags &
           BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK) == 0)) &&
        ((targetSlot->scriptState->flags &
          BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK) == 0)) {

        ApplyPrimaryBattleTargetStatusModelFlags(
            targetSlot,
            targetResult->primary.persistentStatus.orderedValue &
                ~STATUS_PETRIFY,
            targetResult->primary.battleStatus.orderedValue
        );

        petrifyTask = AllocateAndAppendBattleTask(
            &g_battleTargetEffectTaskPool,
            UpdateDeferredBattlePetrifyTask
        );

        petrifyTask->effectState.petrify.targetSlotIndex = targetSlot - effectSlots;
    } else {
        ApplyPrimaryBattleTargetStatusModelFlags(
            targetSlot,
            targetResult->primary.persistentStatus.orderedValue,
            targetResult->primary.battleStatus.orderedValue
        );
    }

    if (targetResult->primary.effectFlags &
        BATTLE_RESULT_EFFECT_ENEMY_DEATH) {

        SpawnBattleSpriteAnimAtEntityMidpoint(targetSlot, &g_battleEnemyDeathEffectParams);
        StartBattleEntityEffect(targetSlot, BATTLE_SLOT_EFFECT_STATE_ENEMY_DEATH);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_SFX_ENEMY_DEATH_FIRST, BATTLE_SFX_ENEMY_DEATH_FIRST_KEY_ON_MASK, &targetSlot->pos);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_SFX_ENEMY_DEATH_SECOND, BATTLE_SFX_ENEMY_DEATH_SECOND_KEY_ON_MASK, &targetSlot->pos);
    } else {
        if ((targetResult->primary.battleStatus.orderedValue &
             BATTLE_STATUS_EJECT) == 0) {

            RequestBattleHitAnimation(
                targetSlot,
                targetResult->primary.hitAnimationId
            );
        }

        RefreshBattlePartyModelAnimationScript(targetSlot);
    }

    if ((g_battleStateFlags &
         BATTLE_STATE_SUPPRESS_NEXT_CRITICAL_HIT_FLASH_FLAG) == 0) {

        if (targetResult->primary.outcomeFlags &
            BATTLE_RESULT_OUTCOME_CRITICAL_HIT) {

            StartBattleScreenFlash(
                BATTLE_CRITICAL_HIT_FLASH_FADE_FRAMES,
                BATTLE_CRITICAL_HIT_FLASH_HOLD_FRAMES,
                BATTLE_CRITICAL_HIT_FLASH_FADE_FRAMES,
                BATTLE_CRITICAL_HIT_FLASH_INTENSITY
            );
        }
    } else {
        g_battleStateFlags &= ~BATTLE_STATE_SUPPRESS_NEXT_CRITICAL_HIT_FLASH_FLAG;
    }

    defenseAnimationType =
        targetResult->primary.effectFlags &
        BATTLE_RESULT_EFFECT_DEFENSE_MASK;

    switch (defenseAnimationType) {
    case BATTLE_RESULT_EFFECT_REFLECT:
        SpawnDefaultBattleSpriteAnimAtEntityMidpoint(targetSlot, BATTLE_EFFECT_ANIM_REFLECT);
        break;
    case BATTLE_RESULT_EFFECT_PROTECT:
        SpawnDefaultBattleSpriteAnimAtEntityMidpoint(targetSlot, BATTLE_EFFECT_ANIM_PROTECT);
        break;
    case BATTLE_RESULT_EFFECT_SHELL:
        SpawnDefaultBattleSpriteAnimAtEntityMidpoint(targetSlot, BATTLE_EFFECT_ANIM_SHELL);
        break;
    }

    StartPhysicalAttackCoverAnimation(&targetResult->primary);
    QueueBattleActionResultDisplay(&targetResult->primary);

    secondarySlotOrPersistentStatus = targetResult->secondary.slotIndex;

    if (secondarySlotOrPersistentStatus != BATTLE_EFFECT_NO_SECONDARY_SLOT) {
        targetSlot = &g_battleEntitySlots[targetResult->secondary.slotIndex];
        secondarySlotOrPersistentStatus = targetResult->secondary.persistentStatus.orderedValue;

        ApplyBattleStatusModelFlags(
            targetSlot,
            secondarySlotOrPersistentStatus,
            targetResult->secondary.battleStatus.orderedValue
        );

        RequestBattleHitAnimation(
            targetSlot,
            targetResult->secondary.hitAnimationId
        );

        RefreshBattlePartyModelAnimationScript(targetSlot);
        QueueBattleActionResultDisplay(&targetResult->secondary);
    }
}

void ApplyBattleTargetEffectResults(BattleTargetEffectResult *targetResults, s32 targetResultCount) {
    s32 targetResultIndex;

    for (targetResultIndex = 0; targetResultIndex < targetResultCount; targetResultIndex++) {
        ApplyBattleTargetEffectResult(targetResults++);
    }
}

struct BattleTaskPool *InitializeBattleTargetEffectTaskPool(void) {
    struct BattleTaskPool *targetEffectTaskPool = &g_battleTargetEffectTaskPool;
    InitializeBattleTaskPool(targetEffectTaskPool, g_battleTargetEffectTasks,
                             sizeof(BattleTargetEffectTask), BATTLE_TARGET_EFFECT_TASK_CAPACITY);
    return targetEffectTaskPool;
}

static s32 BuildBattleEffectSegmentMatrix(SVECTOR *start, SVECTOR *end, MATRIX *matrix, SVECTOR *rotation) {
    BattleEffectMatrixScratch *scratch;
    s32 length;
    s32 lengthScale;

    scratch = AllocateBattleScratchpad(sizeof(BattleEffectMatrixScratch));
    scratch->delta.vx = end->vx - start->vx;
    scratch->delta.vy = end->vy - start->vy;
    scratch->delta.vz = end->vz - start->vz;

    if (scratch->delta.vx | scratch->delta.vy | scratch->delta.vz) {
        length = BuildBattleDirectionMatrix(&scratch->delta, &scratch->matrix);
        TransposeMatrix(&scratch->matrix, matrix);
        lengthScale = (length << BATTLE_EFFECT_SEGMENT_SCALE_SHIFT) / BATTLE_EFFECT_SEGMENT_REFERENCE_LENGTH;
    } else {
        RotMatrixYXZ(rotation, matrix);
        lengthScale = BATTLE_EFFECT_SEGMENT_UNIT_SCALE;
    }

    matrix->t[0] = (start->vx + end->vx) / 2;
    matrix->t[1] = (start->vy + end->vy) / 2;
    matrix->t[2] = (start->vz + end->vz) / 2;

    ReleaseBattleScratchpad(sizeof(BattleEffectMatrixScratch));
    return (s16)lengthScale;
}

void InitializeBattleActorTargetTransforms(
    u8 actorSlotIndex,
    u16 targetMask
) {
    BattleEffectSlot *slotBase;
    BattleEffectSlot *actorSlot;
    BattleEffectSlot *targetSlot;
    BattleActionGeometryWork *work;
    s32 segmentLengthScale;
    s32 slotIndex;

    g_battleActionActorSlotIndex = actorSlotIndex;
    g_battleActionTargetCount = 0;

    for (slotIndex = 0;
         slotIndex < BATTLE_ENTITY_SLOT_COUNT;
         slotIndex++) {

        if ((targetMask >> slotIndex) & 1) {
            g_battleActionTargetSlotIndex = slotIndex;
            g_battleActionTargetCount++;
        }
    }

    g_battleActionTargetMask = targetMask;

    work = AllocateBattleScratchpad(
        sizeof(BattleActionGeometryWork)
    );

    actorSlot = &g_battleEntitySlots[g_battleActionActorSlotIndex];
    slotBase = g_battleEntitySlots;

    work->actorGroundPosition.vx = actorSlot->pos.vx;
    work->actorGroundPosition.vy = actorSlot->shadowPlaneY;
    work->actorGroundPosition.vz = actorSlot->pos.vz;

    CalculateBattleModelPointWorldPosition(
        actorSlot,
        BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0,
        BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
        &work->actorEffectAnchor
    );

    CalculateBattleModelPointWorldPosition(
        actorSlot,
        BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
        BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
        &work->actorBottomAnchor
    );

    if (g_battleActionTargetCount == BATTLE_ACTION_SINGLE_TARGET_COUNT) {
        targetSlot = &slotBase[g_battleActionTargetSlotIndex];

        CalculateBattleModelPointWorldPosition(
            targetSlot,
            BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0,
            BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
            &work->targetEffectAnchor
        );

        CalculateBattleModelPointWorldPosition(
            targetSlot,
            BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
            BATTLE_MODEL_POINT_FACTOR_HALF_BONE,
            &work->targetBottomAnchor
        );

        if (targetSlot->entityId ==
                BATTLE_ENTITY_ID_BOTTOM_ANCHOR_POSITION_60 ||
            targetSlot->entityId ==
                BATTLE_ENTITY_ID_BOTTOM_ANCHOR_POSITION_61) {

            work->targetGroundPosition.vx =
                work->targetBottomAnchor.vx;

            work->targetGroundPosition.vz =
                work->targetBottomAnchor.vz;
        } else {
            work->targetGroundPosition.vx =
                targetSlot->pos.vx;

            work->targetGroundPosition.vz =
                targetSlot->pos.vz;
        }

        work->targetGroundPosition.vy =
            targetSlot->shadowPlaneY;

        if (g_battleActionActorSlotIndex != g_battleActionTargetSlotIndex) {
            actorSlot->rotation.vy = CalculateBattleFacingYaw(
                &work->actorGroundPosition,
                &work->targetGroundPosition
            );

            g_battleActionTargetToActorAngle = CalculateBattleFacingYaw(
                &work->targetGroundPosition,
                &work->actorGroundPosition
            );
        } else {
            ResetBattleEntityDefaultRotation(actorSlot);
        }
    } else {
        s16 targetX;
        s16 actorEffectAnchorY;
        s16 actorBottomAnchorY;
        s16 targetZ;

        CalculateBattleTargetBoundsCenterXZ(
            g_battleActionTargetMask,
            &work->targetGroundPosition
        );

        targetX = work->targetGroundPosition.vx;
        actorEffectAnchorY = work->actorEffectAnchor.vy;
        actorBottomAnchorY = work->actorBottomAnchor.vy;
        targetZ = work->targetGroundPosition.vz;

        work->targetBottomAnchor.vx = targetX;
        work->targetEffectAnchor.vx = targetX;
        work->targetEffectAnchor.vy = actorEffectAnchorY;
        work->targetBottomAnchor.vy = actorBottomAnchorY;
        work->targetBottomAnchor.vz = targetZ;
        work->targetEffectAnchor.vz = targetZ;

        ResetBattleEntityDefaultRotation(actorSlot);
    }

    work->rotation.vz = 0;
    work->rotation.vx = 0;

    if (g_battleActionTargetMask & BATTLE_PARTY_TARGET_MASK) {
        work->rotation.vy = 0;
    } else {
        work->rotation.vy = BATTLE_ANGLE_HALF_TURN;
    }

    RotMatrixYXZ(
        &work->rotation,
        &g_battleActionGeometryMatrices[BATTLE_ACTION_TARGET_REFERENCE]
    );

    g_battleActionGeometryMatrices[BATTLE_ACTION_TARGET_REFERENCE].t[0] =
        work->targetGroundPosition.vx;

    g_battleActionGeometryMatrices[BATTLE_ACTION_TARGET_REFERENCE].t[1] =
        work->targetGroundPosition.vy;

    g_battleActionGeometryMatrices[BATTLE_ACTION_TARGET_REFERENCE].t[2] =
        work->targetGroundPosition.vz;

    work->rotation.vx = actorSlot->rotation.vx;

    work->rotation.vy =
        actorSlot->rotation.vy + BATTLE_ANGLE_HALF_TURN;

    work->rotation.vz = actorSlot->rotation.vz;

    segmentLengthScale = BuildBattleEffectSegmentMatrix(
        &work->actorGroundPosition,
        &work->targetGroundPosition,
        &g_battleActionGeometryMatrices[BATTLE_ACTION_SEGMENT_GROUND_TO_GROUND],
        &work->rotation
    );

    g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_GROUND_TO_GROUND] =
        segmentLengthScale;

    if (targetMask != (1 << actorSlotIndex)) {
        g_battleActionTargetDistance =
            ((s16)segmentLengthScale *
             BATTLE_ACTION_DISTANCE_SCALE) >>
            BATTLE_ACTION_DISTANCE_SHIFT;

        if (g_battleActionTargetCount == BATTLE_ACTION_SINGLE_TARGET_COUNT) {
            g_battleActionSizeAdjustedTargetDistance =
                g_battleActionTargetDistance -
                (((actorSlot->effectSizeFactor +
                   targetSlot->effectSizeFactor) *
                  BATTLE_ACTION_SIZE_DISTANCE_SCALE) >>
                 BATTLE_ACTION_SIZE_DISTANCE_SHIFT);
        }
    } else {
        g_battleActionTargetDistance = BATTLE_ACTION_SELF_TARGET_DISTANCE;
        g_battleActionSizeAdjustedTargetDistance = BATTLE_ACTION_SELF_TARGET_DISTANCE;
    }

    {
        SVECTOR *actorEffectAnchor;
        SVECTOR *targetEffectAnchor;
        SVECTOR *rotation;
        MATRIX *anchorMatrices;

        actorEffectAnchor = &work->actorEffectAnchor;
        targetEffectAnchor = &work->targetEffectAnchor;
        anchorMatrices = &g_battleActionGeometryMatrices[BATTLE_ACTION_SEGMENT_EFFECT_TO_EFFECT];
        rotation = &work->rotation;

        g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_EFFECT_TO_EFFECT] =
            BuildBattleEffectSegmentMatrix(
                actorEffectAnchor,
                targetEffectAnchor,
                &anchorMatrices[BATTLE_ACTION_ANCHOR_EFFECT_TO_EFFECT],
                rotation
            );

        g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_EFFECT_TO_BOTTOM] =
            BuildBattleEffectSegmentMatrix(
                actorEffectAnchor,
                &work->targetBottomAnchor,
                &anchorMatrices[BATTLE_ACTION_ANCHOR_EFFECT_TO_BOTTOM],
                rotation
            );

        g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_BOTTOM_TO_EFFECT] =
            BuildBattleEffectSegmentMatrix(
                &work->actorBottomAnchor,
                targetEffectAnchor,
                &anchorMatrices[BATTLE_ACTION_ANCHOR_BOTTOM_TO_EFFECT],
                rotation
            );

        g_battleActionSegmentLengthScales[BATTLE_ACTION_SEGMENT_BOTTOM_TO_BOTTOM] =
            BuildBattleEffectSegmentMatrix(
                &work->actorBottomAnchor,
                &work->targetBottomAnchor,
                &anchorMatrices[BATTLE_ACTION_ANCHOR_BOTTOM_TO_BOTTOM],
                rotation
            );
    }

    if (g_battleActionTargetCount < BATTLE_ACTION_MULTI_TARGET_COUNT) {
        for (slotIndex = 0;
             slotIndex < BATTLE_ENTITY_SLOT_COUNT;
             slotIndex++) {

            if ((targetMask >> slotIndex) & 1) {
                g_battleEntitySlots[slotIndex].stateFlags.fields.secondaryFlags &=
                    ~BATTLE_SLOT_FLAG2_MULTI_TARGET_ACTION;
            }
        }
    } else {
        for (slotIndex = 0;
             slotIndex < BATTLE_ENTITY_SLOT_COUNT;
             slotIndex++) {

            if ((targetMask >> slotIndex) & 1) {
                g_battleEntitySlots[slotIndex].stateFlags.fields.secondaryFlags |=
                    BATTLE_SLOT_FLAG2_MULTI_TARGET_ACTION;
            }
        }
    }

    ReleaseBattleScratchpad(
        sizeof(BattleActionGeometryWork)
    );
}

void ClearBattleTransformRotation(MATRIX *transform) {
    s32 rowIndex;
    s32 columnIndex;

    for (rowIndex = 0; rowIndex < 3; rowIndex++) {
        for (columnIndex = 2; columnIndex >= 0; columnIndex--) {
            transform->m[rowIndex][columnIndex] = 0;
        }
    }
}


static s32 ResolveBattleCameraReferenceMatrix(s16 referenceId, MATRIX *transform) {
    SVECTOR modelPoint;
    BattleEffectSlot *slot;
    u8 slotIndex;
    u8 pointId = referenceId;

    if (referenceId >= BATTLE_REFERENCE_NO_TRANSFORM && referenceId <= BATTLE_REFERENCE_MATRIX_F9) {
        switch (referenceId) {
        case BATTLE_REFERENCE_NO_TRANSFORM:
            return 0;
        case BATTLE_REFERENCE_ACTOR_TARGET:
            *transform = g_battleActionGeometryMatrices[BATTLE_ACTION_SEGMENT_GROUND_TO_GROUND];
            return ONE;
        case BATTLE_REFERENCE_CAMERA_POSITION:
            ClearBattleTransformRotation(transform);
            transform->t[0] = g_battleAnimatedCameraPosition.vx;
            transform->t[1] = g_battleAnimatedCameraPosition.vy;
            transform->t[2] = g_battleAnimatedCameraPosition.vz;
            return ONE;
        case BATTLE_REFERENCE_CAMERA_TARGET:
            ClearBattleTransformRotation(transform);
            transform->t[0] = g_battleAnimatedCameraTargetPosition.vx;
            transform->t[1] = g_battleAnimatedCameraTargetPosition.vy;
            transform->t[2] = g_battleAnimatedCameraTargetPosition.vz;
            return ONE;
        case BATTLE_REFERENCE_EFFECT_TO_EFFECT:
        case BATTLE_REFERENCE_EFFECT_TO_BOTTOM:
        case BATTLE_REFERENCE_BOTTOM_TO_EFFECT:
        case BATTLE_REFERENCE_BOTTOM_TO_BOTTOM:
            *transform = g_battleActionGeometryMatrices[referenceId - BATTLE_REFERENCE_SEGMENT_BASE];
            return g_battleActionSegmentLengthScales[referenceId - BATTLE_REFERENCE_SEGMENT_BASE];
        case BATTLE_REFERENCE_MATRIX_F9:
            *transform = g_battleEffectCameraReferenceMatrix;
            return ONE;
        }
    } else {
        slotIndex = pointId >> BATTLE_REFERENCE_SLOT_SHIFT;
        if (slotIndex <= BATTLE_REFERENCE_TARGET) {
            if (slotIndex == BATTLE_REFERENCE_ACTOR) {
                slotIndex = g_battleActionActorSlotIndex;
            } else if (slotIndex == BATTLE_REFERENCE_TARGET) {
                slotIndex = g_battleActionTargetSlotIndex;
            }

            slot = &g_battleEntitySlots[slotIndex];
            *transform = slot->mtx;
            pointId &= BATTLE_REFERENCE_POINT_MASK;
            if (pointId != BATTLE_REFERENCE_POINT_MASK) {
                CalculateBattleModelPointWorldPosition(
                    slot, pointId | BATTLE_MODEL_POINT_MAPPED_ID_START,
                    BATTLE_MODEL_POINT_FACTOR_HALF_BONE, &modelPoint);
                transform->t[0] = modelPoint.vx;
                transform->t[1] = modelPoint.vy;
                transform->t[2] = modelPoint.vz;
            }
            return (slot->effectSizeFactor * (s32)((u32)slot->modelScale << 1)) >> BATTLE_EFFECT_SEGMENT_SCALE_SHIFT;
        }
        *transform = g_battleActionGeometryMatrices[BATTLE_ACTION_TARGET_REFERENCE];
        return ONE;
    }
}

MATRIX *BuildBattleCameraReferenceTransform(s16 referenceId, MATRIX *transform) {
    VECTOR scale;
    s32 uniformScale = ResolveBattleCameraReferenceMatrix(referenceId, transform);

    if (uniformScale != 0) {
        scale.vz = uniformScale;
        scale.vy = uniformScale;
        scale.vx = uniformScale;
        ScaleMatrix(transform, &scale);
        return transform;
    }
    return NULL;
}

MATRIX *BuildBattleCameraTransposedReferenceTransform(s16 referenceId, MATRIX *transform) {
    VECTOR scale;
    s32 uniformScale = ResolveBattleCameraReferenceMatrix(referenceId, transform);

    if (uniformScale != 0) {
        s32 inverseScale;

        TransposeMatrix(transform, transform);
        inverseScale = (ONE * ONE) / uniformScale;
        scale.vz = inverseScale;
        scale.vy = inverseScale;
        scale.vx = inverseScale;
        ScaleMatrix(transform, &scale);
        return transform;
    }
    return NULL;
}
