#include "common.h"
#include "battle/bc_object9.h"
#include "battle/bc_object14.h"
#include "battle.h"
#include "battle/bc_object10.h"
#include "battle/bc_object8.h"
#include "battle/bc_object11.h"
#include "battle/bc_object13.h"
#include "battle/bc_object12.h"
#include "battle/bc_object15.h"
#include "snd_init.h"
#include "item.h"
#include "effect.h"

/**
 * @file bc_object13.c
 * @brief Battle script execution, model-part and camera tasks, queued audio.
 */

enum BattleScriptOperandType {
    BATTLE_SCRIPT_OPERAND_S16 = 0,
    BATTLE_SCRIPT_OPERAND_S8 = 1,
    BATTLE_SCRIPT_OPERAND_U8 = 2,
    BATTLE_SCRIPT_OPERAND_VARIABLE = 3
};

enum BattleScriptOpcode {
    BATTLE_SCRIPT_OPCODE_LOAD = 0xC0,
    BATTLE_SCRIPT_OPCODE_ADD = 0xC4,
    BATTLE_SCRIPT_OPCODE_SUBTRACT = 0xC8,
    BATTLE_SCRIPT_OPCODE_MULTIPLY = 0xCC,
    BATTLE_SCRIPT_OPCODE_DIVIDE = 0xD0,
    BATTLE_SCRIPT_OPCODE_AND = 0xD4,
    BATTLE_SCRIPT_OPCODE_OR = 0xD8,
    BATTLE_SCRIPT_OPCODE_XOR = 0xDC,
    BATTLE_SCRIPT_OPCODE_MODULO = 0xE0,

    BATTLE_SCRIPT_OPCODE_CLEAR_ACCUMULATOR = 0xE4,
    BATTLE_SCRIPT_OPCODE_STORE = 0xE5,

    BATTLE_SCRIPT_OPCODE_JUMP_S8 = 0xE6,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_POSITIVE_S8 = 0xE7,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONNEGATIVE_S8 = 0xE8,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_ZERO_S8 = 0xE9,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONZERO_S8 = 0xEA,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONPOSITIVE_S8 = 0xEB,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NEGATIVE_S8 = 0xEC,

    BATTLE_SCRIPT_OPCODE_JUMP_S16 = 0xED,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_POSITIVE_S16 = 0xEE,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONNEGATIVE_S16 = 0xEF,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_ZERO_S16 = 0xF0,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONZERO_S16 = 0xF1,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NONPOSITIVE_S16 = 0xF2,
    BATTLE_SCRIPT_OPCODE_JUMP_IF_NEGATIVE_S16 = 0xF3
};

enum {
    BATTLE_SCRIPT_OPERAND_TYPE_MASK = 0x03,
    BATTLE_SCRIPT_OPERATION_MASK = 0xFC,
    BATTLE_SCRIPT_TEMP_VARIABLE_COUNT = 16,
    BATTLE_SCRIPT_TEMP_VARIABLE_DISPATCH_THRESHOLD = 0x80,
    BATTLE_SCRIPT_TEMP_VARIABLE_LAST = 0xFF
};

enum {
    BATTLE_SOUND_PAN_SCREEN_WIDTH = 320,
    BATTLE_SOUND_PAN_SCREEN_CENTER_X = 160,
    BATTLE_SOUND_PAN_SPAN = 96,
    BATTLE_SOUND_PAN_MIN = 0x50,
    BATTLE_SOUND_PAN_MAX = 0xAF
};

enum {
    BATTLE_FOOTSTEP_SPRITE_SCALE_RANDOM_MASK = 0x07,
    BATTLE_FOOTSTEP_SPRITE_SCALE_MIN = 9,
    BATTLE_FOOTSTEP_SCRIPT_FRAME_MASK = 0x3F,
    BATTLE_FOOTSTEP_SCRIPT_SKIP_SPRITE = 0x40,
    BATTLE_FOOTSTEP_SCRIPT_SKIP_SOUND = 0x80,
    BATTLE_FOOTSTEP_SCRIPT_END = 0xFF,
    BATTLE_FOOTSTEP_FLAG_ALTERNATE_SOUND = 0x0001,
    BATTLE_FOOTSTEP_SPRITE_ID = 3,
    BATTLE_FOOTSTEP_SOUND_ID_ALTERNATE = 2,
    BATTLE_FOOTSTEP_SOUND_ID_DEFAULT = 3,
};

enum {
    BATTLE_MODEL_POINT_NONE = 0xFF,
    BATTLE_ALIGNMENT_MODEL_POINT_MASK = 0x7F,
    BATTLE_ALIGNMENT_USE_TARGET_ANCHOR_F2 = 0x80,
    BATTLE_MODEL_POINT_EFFECT_ANCHOR_F2 = 0xF2,
    BATTLE_SLOT_FLAG2_TARGET_MOVEMENT = 0x0020
};

enum {
    BATTLE_MODEL_PART_TASK_INIT = 0,
    BATTLE_MODEL_PART_TASK_ACTIVE = 1,
    BATTLE_MODEL_PART_FADE_FRAMES = 15,
    BATTLE_MODEL_PART_FADE_RED = 0x000000FF
};

enum BattleSoundCommandType {
    BATTLE_SOUND_QUEUE_TYPE_BANK_EFFECT = 0,
    BATTLE_SOUND_QUEUE_TYPE_STREAM = 1,
    BATTLE_SOUND_QUEUE_TYPE_PRELOADED_STREAM = 2,
    BATTLE_SOUND_QUEUE_TYPE_SHARED_EFFECT = 3
};

enum {
    BATTLE_SOUND_QUEUE_CAPACITY = 16,
    BATTLE_SOUND_QUEUE_ENTRY_LIMIT = BATTLE_SOUND_QUEUE_CAPACITY - 1,
    BATTLE_SFX_DEFAULT_VOLUME = 0x7F,
    BATTLE_SAMPLE_BANK_UPLOAD_PENDING = 0,
    BATTLE_SAMPLE_BANK_UPLOAD_COMPLETE = 1,
    BATTLE_SOUND_KEY_ON_MASK = 0x00FFFFFF,
    BATTLE_SOUND_FIRST_BANK_VOICE_MASK = 0x00010000,
    BATTLE_SOUND_LAST_BANK_VOICE_MASK = 0x00800000
};

enum {
    BATTLE_SCRIPT_OPERAND_INDEX = 1,
    BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE = 2,
    BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_HALFWORD = 3
};

enum {
    BATTLE_DETACHED_PART_DRAG_SHIFT = 3,
    BATTLE_DETACHED_PART_GRAVITY = 100
};

enum {
    BATTLE_MODEL_VERTEX_COMPONENTS = 3,
    BATTLE_MODEL_PART_JOINT_SENTINEL = 80
};

enum {
    BATTLE_CAMERA_QUARTER_TURN_SHIFT = 10
};

enum {
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM = 0x11,
    BATTLE_CAMERA_SCRIPT_VAR_LIVING_PARTY_COUNT = 0x13,
    BATTLE_CAMERA_SCRIPT_VAR_TARGET_CAMERA_VALUE = 0x15,
    BATTLE_CAMERA_SCRIPT_VAR_TARGET_MODEL_FLAGS = 0x16,
    BATTLE_CAMERA_SCRIPT_VAR_LAST_ENTRY_INDEX = 0x17,
    BATTLE_CAMERA_SCRIPT_VAR_ACTOR_SLOT = 0x18,
    BATTLE_CAMERA_SCRIPT_VAR_TARGET_SLOT = 0x19,
    BATTLE_CAMERA_SCRIPT_VAR_TARGET_COUNT = 0x1A,
    BATTLE_CAMERA_SCRIPT_VAR_ACTIVE_PARTY_WITHOUT_MODEL_FLAGS_COUNT = 0x1B,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_2 = 0x1C,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_3 = 0x1D,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_4 = 0x1E,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_5 = 0x1F,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_6 = 0x20,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_7 = 0x21,
    BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_8 = 0x22,
    BATTLE_CAMERA_SCRIPT_VAR_STAGE_QUERY = 0x23,
    BATTLE_CAMERA_RANDOM_DIVISOR_BASE = BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_2 - 2,
    BATTLE_CAMERA_CRITICAL_FLAG_MASK = BATTLE_MODEL_FLAG_HP_CRITICAL | BATTLE_MODEL_FLAG_POISON |
                                       BATTLE_MODEL_FLAG_SLEEP | BATTLE_MODEL_FLAG_CURSE
};

enum {
    BATTLE_CAMERA_OPCODE_START_ANIMATION = 0,
    BATTLE_CAMERA_OPCODE_YIELD = 1,
    BATTLE_CAMERA_OPCODE_END = 2,
    BATTLE_CAMERA_OPCODE_SAVE_STATE = 3,
    BATTLE_CAMERA_OPCODE_START_RETURN_BLEND = 4,
    BATTLE_CAMERA_OPCODE_START_ANIMATION_FROM_VARIABLE = 5,
    BATTLE_CAMERA_OPCODE_SET_SEQUENCE_CONTROL = 6,
    BATTLE_CAMERA_OPCODE_CLEAR_SEQUENCE_CONTROL = 7,
    BATTLE_CAMERA_OPCODE_RESET_ANIMATION = 8,
    BATTLE_CAMERA_OPCODE_SKIP_BYTE = 9
};

enum {
    BATTLE_ANIM_INTERPOLATION_SHIFT = 12
};

typedef struct {
    s16 x;
    s16 y;
} BattleScreenPosition;

union BattleProjectedScreenPosition {
    s32 packed;
    BattleScreenPosition coordinates;
};

typedef struct {
    union BattleProjectedScreenPosition screenPosition;
    s32 depthCue;
    s32 projectionFlags;
} BattleSoundPanProjection;

typedef struct {
    SVECTOR position;
    BattleSpritePackedParameters spriteParams;
} BattleFootstepEffectWork;

typedef struct {
    BattleTaskHeader header;
    u32 flags;
    s32 modelPointId;
    s32 currentFrame;
    u8 *script;
    BattleEffectSlot *slot;
    u8 spriteScale;
} BattleFootstepEffectScriptTask;

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *slot;
    u8 modelPartId;
    u8 lowestJointIndex;
    u8 state;
    u8 frameIndex;
    SVECTOR velocity;
    union BattleModelColorCode baseColor;
    s16 rotationStepX;
} BattleModelPartTask;

typedef struct {
    MATRIX viewMatrix;
    BattleModelRenderState renderState;
} BattleModelPartRenderWork;

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *actor;
    BattleEffectSlot *target;
    u8 firstModelPointId;
    u8 secondModelPointId;
    s16 modelPointFactor;
    u32 remainingFrames;
} BattleTargetAlignmentTask;

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *actor;
    BattleEffectSlot *target;
    s16 durationFrames;
    s16 elapsedFrames;
} BattleApproachTask;

typedef struct {
    BattleTaskHeader header;
    u32 unk0C[2];
    u8 *uploadComplete;
} BattleSampleBankUploadCompletionTask;


typedef struct {
    u8 type;
    u8 pan;
    u8 streamReverb;
    union {
        u8 soundEffectId;
        u8 streamVolume;
    } parameter;
    s32 keyOnMask;
    union {
        u8 *soundData;
        s32 address;
    } data;
} BattleSoundQueueEntry;


extern u8 *g_battleCameraScriptCursor;
extern struct BattleCameraAnimationCollection *g_battleCameraScriptAnimationCollection;
extern BattleSoundQueueEntry g_battleSoundCommandQueue[BATTLE_SOUND_QUEUE_CAPACITY];
extern s32 g_battleSoundCommandCount;
extern s32 g_battleSoundNextBankVoiceMask;
extern s32 g_battleSoundQueuedKeyOnMask;
extern s16 g_battleCameraScriptVariableBank[BATTLE_SCRIPT_VARIABLE_BANK_SIZE];
extern MATRIX g_battleDetachedPartMatrix;

/* This entry belongs to the currently loaded battle stage. */
s32 QueryBattleStageForCameraScript(void);
s32 ReadBattleCameraScriptVariable(s16 variableId);
s32 UpdateDetachedBattleModelPartTask(BattleTaskHeader *taskHeader);
s32 UpdateBattleModelPartFadeTask(BattleTaskHeader *taskHeader);

static inline BattleFootstepEffectScriptTask *GetBattleFootstepEffectScriptTask(BattleTaskHeader *taskHeader) {
    return (BattleFootstepEffectScriptTask *)taskHeader;
}



void RequestBattleAnimationScript(BattleEffectSlot *slot, s32 scriptId) {
    BattleScriptState *scriptState = slot->scriptState;

    scriptId &= ~BATTLE_SCRIPT_REQUEST_FLAG_FORCE;

    if (scriptState->flags & BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) {
        StartBattleAnimationScript(slot, scriptId);
    } else {
        scriptState->pendingScriptId = scriptId;
    }
}

s32 TryStartBattleAnimationScript(BattleEffectSlot *slot, s32 scriptId) {
    if (!(slot->scriptState->flags & BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK)) {
        return -1;
    }

    StartBattleAnimationScript(slot, scriptId);
    return 0;
}

s32 ReadBattleScriptSignedByte(u8 *script) {
    return (s8)*script;
}

s32 ReadBattleScriptUnsignedByte(u8 *script) {
    return *script;
}

s32 ReadBattleScriptSignedHalfword(u8 *script) {
    return (s16)((script[1] << 8) | script[0]);
}

u8 *AdvanceBattleScriptBranch8(s32 takeBranch, u8 *script) {
    if (takeBranch != 0) {
        return script + ReadBattleScriptSignedByte(&script[BATTLE_SCRIPT_OPERAND_INDEX]);
    }
    return script + BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE;
}

u8 *AdvanceBattleScriptBranch16(s32 takeBranch, u8 *script) {
    if (takeBranch != 0) {
        return script + ReadBattleScriptSignedHalfword(&script[BATTLE_SCRIPT_OPERAND_INDEX]);
    }
    return script + BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_HALFWORD;
}

/*
 * Bytecode must initialize the accumulator and each temporary before use.
 * Temporary IDs at or above the dispatch threshold must be 0xF0-0xFF.
 * The clear-accumulator opcode does not advance the original script cursor.
 */
u8 *RunBattleScript(
    u8 *scriptCursor,
    BattleScriptOpcodeCallback processOpcode,
    BattleScriptReadCallback readVariable,
    BattleScriptWriteCallback writeVariable
)
{
    s32 temporaryVariables[BATTLE_SCRIPT_TEMP_VARIABLE_COUNT];
    s32 accumulator;
    s32 operand;
    u8 opcode;

    for (;;) {
        opcode = *scriptCursor;

        if (opcode < BATTLE_SCRIPT_OPCODE_LOAD) {
            scriptCursor++;

            if (processOpcode(opcode, &scriptCursor) != 0) {
                break;
            }

            continue;
        }

        if (opcode < BATTLE_SCRIPT_OPCODE_CLEAR_ACCUMULATOR) {
            switch (opcode & BATTLE_SCRIPT_OPERAND_TYPE_MASK) {
            case BATTLE_SCRIPT_OPERAND_S16:
                operand = ReadBattleScriptSignedHalfword(&scriptCursor[BATTLE_SCRIPT_OPERAND_INDEX]);
                scriptCursor += BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_HALFWORD;
                break;

            case BATTLE_SCRIPT_OPERAND_S8:
                operand = ReadBattleScriptSignedByte(&scriptCursor[BATTLE_SCRIPT_OPERAND_INDEX]);
                scriptCursor += BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE;
                break;

            case BATTLE_SCRIPT_OPERAND_U8:
                operand = ReadBattleScriptUnsignedByte(&scriptCursor[BATTLE_SCRIPT_OPERAND_INDEX]);
                scriptCursor += BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE;
                break;

            case BATTLE_SCRIPT_OPERAND_VARIABLE:
                operand = ReadBattleScriptUnsignedByte(&scriptCursor[BATTLE_SCRIPT_OPERAND_INDEX]);

                if (operand >= BATTLE_SCRIPT_TEMP_VARIABLE_DISPATCH_THRESHOLD) {
                    operand =
                        temporaryVariables[
                            BATTLE_SCRIPT_TEMP_VARIABLE_LAST - operand
                        ];
                } else {
                    operand = readVariable((s16)operand);
                }

                scriptCursor += BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE;
                break;
            }

            switch (opcode & BATTLE_SCRIPT_OPERATION_MASK) {
            case BATTLE_SCRIPT_OPCODE_LOAD:
                accumulator = operand;
                break;

            case BATTLE_SCRIPT_OPCODE_ADD:
                accumulator += operand;
                break;

            case BATTLE_SCRIPT_OPCODE_SUBTRACT:
                accumulator -= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_MULTIPLY:
                accumulator *= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_DIVIDE:
                accumulator /= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_AND:
                accumulator &= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_OR:
                accumulator |= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_XOR:
                accumulator ^= operand;
                break;

            case BATTLE_SCRIPT_OPCODE_MODULO:
                accumulator %= operand;
                break;
            }

            continue;
        }

        switch (opcode) {
        case BATTLE_SCRIPT_OPCODE_CLEAR_ACCUMULATOR:
            accumulator = 0;
            break;

        case BATTLE_SCRIPT_OPCODE_STORE:
            operand = ReadBattleScriptUnsignedByte(&scriptCursor[BATTLE_SCRIPT_OPERAND_INDEX]);

            if (operand >= BATTLE_SCRIPT_TEMP_VARIABLE_DISPATCH_THRESHOLD) {
                temporaryVariables[
                    BATTLE_SCRIPT_TEMP_VARIABLE_LAST - operand
                ] = accumulator;
            } else {
                writeVariable((s16)operand, accumulator);
            }

            scriptCursor += BATTLE_SCRIPT_INSTRUCTION_SIZE_WITH_BYTE;
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_S8:
            scriptCursor = AdvanceBattleScriptBranch8(1, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_POSITIVE_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator > 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONNEGATIVE_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator >= 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_ZERO_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator == 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONZERO_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator != 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONPOSITIVE_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator <= 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NEGATIVE_S8:
            scriptCursor = AdvanceBattleScriptBranch8(accumulator < 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_S16:
            scriptCursor = AdvanceBattleScriptBranch16(1, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_POSITIVE_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator > 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONNEGATIVE_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator >= 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_ZERO_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator == 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONZERO_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator != 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NONPOSITIVE_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator <= 0, scriptCursor);
            break;

        case BATTLE_SCRIPT_OPCODE_JUMP_IF_NEGATIVE_S16:
            scriptCursor = AdvanceBattleScriptBranch16(accumulator < 0, scriptCursor);
            break;
        }
    }

    return scriptCursor;
}

void RenderFadingBattleModelPart(BattleModelPartTask *task, MATRIX *viewMatrix,
                                 BattleModelRenderState *renderState, s32 fadeProgress) {
    u32 *packedFadeOverlayColor = &renderState->fadeOverlayColor.packed;
    BattleEffectSlot *slot;

    TransformBattleModelBoneMatrices(&task->slot->modelAnimation.object, viewMatrix);
    SetFarColor(0, 0, 0);
    DpqColor(&task->baseColor.channels, fadeProgress, &renderState->modelColorCode.channels);

    renderState->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
    *packedFadeOverlayColor = 0;
    renderState->clipRect.x = 0;
    renderState->clipRect.y = 0;
    renderState->clipRect.w = BATTLE_MODEL_CLIP_WIDTH;
    renderState->clipRect.h = BATTLE_MODEL_CLIP_HEIGHT;
    renderState->vertexBuffer = g_battleProjectedVertexBuffer;
    renderState->visibleModelPartsMask = 1U << task->modelPartId;
    renderState->packetLimit = g_battlePacketBufferEnd;

    slot = task->slot;
    g_battlePacketCursor = RenderBattleModelMeshParts(
        slot->modelAnimation.object.mesh, renderState, GetBattleGraphics()->ot, BATTLE_MODEL_DEPTH_SHIFT, g_battlePacketCursor
    );
    UpdateBattleModelBoneMatrices(&task->slot->modelAnimation.object);
}


static __inline__ s32 UpdateDetachedBattleModelPart(BattleModelPartTask *task) {
    BattleModelPartRenderWork *work = AllocateBattleScratchpad(sizeof(BattleModelPartRenderWork));
    EffectSkeleton *skeleton = task->slot->modelAnimation.object.mesh->skeleton;
    EffectJoint *joints = skeleton->joints;
    EffectJoint *joint;
    EffectJoint *parentJoint;
    s32 jointIndex;
    s32 velocityX;
    s32 velocityY;
    s32 velocityZ;

    switch (task->state) {
    case BATTLE_MODEL_PART_TASK_INIT:
        task->slot->visibleModelPartsMask &= ~(1U << task->modelPartId);
        task->frameIndex = 0;
        task->state++;
        g_battleDetachedPartMatrix = joints[task->lowestJointIndex].mtx;
    case BATTLE_MODEL_PART_TASK_ACTIVE:
        joints[task->lowestJointIndex].mtx = g_battleDetachedPartMatrix;
        for (jointIndex = task->lowestJointIndex + 1; jointIndex < skeleton->control.fields.jointCount; jointIndex++) {
            joint = &joints[jointIndex];
            RotMatrixYXZ(&joint->pose.rotation, &work->viewMatrix);
            parentJoint = &joints[joint->parentJointIndex];
            work->viewMatrix.t[0] = 0;
            work->viewMatrix.t[1] = 0;
            work->viewMatrix.t[2] = parentJoint->boneLength;
            CompMatrix(&parentJoint->mtx, &work->viewMatrix, &joint->mtx);
        }

        CompMatrix(&g_battleCameraMatrix, &task->slot->mtx, &work->viewMatrix);
        RenderFadingBattleModelPart(task, &work->viewMatrix, &work->renderState,
                                    task->frameIndex * ONE / BATTLE_MODEL_PART_FADE_FRAMES);
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            RotMatrixX(task->rotationStepX, &g_battleDetachedPartMatrix);
            g_battleDetachedPartMatrix.t[0] += task->velocity.vx;
            g_battleDetachedPartMatrix.t[1] += task->velocity.vy;
            g_battleDetachedPartMatrix.t[2] += task->velocity.vz;

            velocityX = task->velocity.vx;
            velocityY = task->velocity.vy;
            velocityZ = task->velocity.vz;
            task->velocity.vx -= ((s16)velocityX >> BATTLE_DETACHED_PART_DRAG_SHIFT);
            task->velocity.vy -= ((s16)velocityY >> BATTLE_DETACHED_PART_DRAG_SHIFT);
            task->velocity.vz -= ((s16)velocityZ >> BATTLE_DETACHED_PART_DRAG_SHIFT);
            task->velocity.vy += BATTLE_DETACHED_PART_GRAVITY;
        }
        break;
    }

    ReleaseBattleScratchpad(sizeof(BattleModelPartRenderWork));
    return ++task->frameIndex >= BATTLE_MODEL_PART_FADE_FRAMES ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

s32 UpdateDetachedBattleModelPartTask(BattleTaskHeader *taskHeader) {
    return UpdateDetachedBattleModelPart((BattleModelPartTask *)taskHeader);
}

s32 UpdateBattleModelPartFadeTask(BattleTaskHeader *taskHeader) {
    BattleModelPartTask *task = (BattleModelPartTask *)taskHeader;
    BattleModelPartRenderWork *work = AllocateBattleScratchpad(sizeof(BattleModelPartRenderWork));

    switch (task->state) {
    case BATTLE_MODEL_PART_TASK_INIT:
        task->slot->visibleModelPartsMask &= ~(1U << task->modelPartId);
        task->frameIndex = 0;
        task->state++;
    case BATTLE_MODEL_PART_TASK_ACTIVE:
        CompMatrix(&g_battleCameraMatrix, &task->slot->mtx, &work->viewMatrix);
        RenderFadingBattleModelPart(task, &work->viewMatrix, &work->renderState,
                                    task->frameIndex * ONE / BATTLE_MODEL_PART_FADE_FRAMES);
        break;
    }

    ReleaseBattleScratchpad(sizeof(BattleModelPartRenderWork));
    return ++task->frameIndex >= BATTLE_MODEL_PART_FADE_FRAMES ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

void StartBattleModelPartFadeOut(BattleEffectSlot *slot, s32 modelPartId) {
    BattleModelPartTask *task = AllocateBattleSharedTask(UpdateBattleModelPartFadeTask);

    task->slot = slot;
    task->modelPartId = modelPartId;
    task->state = BATTLE_MODEL_PART_TASK_INIT;
    task->baseColor.packed = BATTLE_MODEL_PART_FADE_RED;
}

void StartBattleModelPartDetachment(BattleEffectSlot *slot, u8 modelPartId, SVECTOR *initialVelocity,
                                    s32 rotationStepX) {
    BattleModelPartTask *task = AllocateBattleSharedTask(UpdateDetachedBattleModelPartTask);
    u32 *partOffsets;
    u8 *meshData;
    s16 *meshCursor;
    BattleModelMeshPart *meshPart;
    BattleModelJointGroup *jointGroup;
    BattleJointVertexStream *vertexStream;
    s32 jointIndex;
    s32 vertexCount;
    s32 jointGroupCount;
    s32 groupIndex;
    s32 lowestJointIndex;

    if (task != NULL) {
        lowestJointIndex = BATTLE_MODEL_PART_JOINT_SENTINEL;
        task->slot = slot;
        task->modelPartId = modelPartId;
        partOffsets = slot->modelAnimation.object.mesh->parts;
        meshData = (u8 *)partOffsets;
        meshCursor = (s16 *)&meshData[partOffsets[modelPartId + 1]];
        meshPart = (BattleModelMeshPart *)meshCursor;
        jointGroupCount = meshPart->jointGroupCount;
        meshCursor = (s16 *)meshPart->jointGroups;
        for (groupIndex = 0; groupIndex < jointGroupCount; groupIndex++) {
            jointGroup = (BattleModelJointGroup *)meshCursor;
            jointIndex = jointGroup->jointIndex;
            if (jointIndex < lowestJointIndex) {
                lowestJointIndex = jointIndex;
            }
            meshCursor = (s16 *)jointGroup->vertexData;
            vertexStream = (BattleJointVertexStream *)meshCursor;
            vertexCount = vertexStream->vertexCount;
            meshCursor = vertexStream->coordinates;
            meshCursor += vertexCount * BATTLE_MODEL_VERTEX_COMPONENTS;
        }

        task->lowestJointIndex = lowestJointIndex;
        task->state = BATTLE_MODEL_PART_TASK_INIT;
        task->velocity = *initialVelocity;
        task->baseColor.channels = g_battleDefaultModelColorCode;
        task->rotationStepX = rotationStepX;
    }
}

typedef struct {
    BattleTaskHeader header;
    u8 elapsedFrames;
    u8 durationFrames;
    u8 unk0E[0x1E];
} BattleCameraReturnBlendTask;

s32 UpdateBattleCameraReturnBlendTask(BattleTaskHeader *taskHeader) {
    BattleCameraReturnBlendTask *task = (BattleCameraReturnBlendTask *)taskHeader;
    s32 blendAngle;

    task->elapsedFrames++;
    blendAngle = (task->elapsedFrames << BATTLE_CAMERA_QUARTER_TURN_SHIFT) / task->durationFrames;
    g_battleCameraReturnBlend = rsin(blendAngle);
    return task->elapsedFrames >= task->durationFrames ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

void RequestBattleCameraRestore(void) {
    g_battleCameraAnimationFlags.value = 0;
    g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
    g_battleTargetProjectionAndCameraFlags &= ~BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
}

/* Camera scripts must supply a supported selector and a valid target for target queries. */
s32 ReadBattleCameraScriptVariable(s16 variableId) {
    s32 partySlotIndex;
    s32 partyMemberCount;
    s32 modelFlags;

    if (variableId < BATTLE_SCRIPT_VARIABLE_BANK_SIZE) {
        return g_battleCameraScriptLocalVariables[variableId];
    }
    if (variableId >= BATTLE_SCRIPT_BANK_VARIABLE_FIRST) {
        return g_battleCameraScriptVariableBank[BATTLE_SCRIPT_BANK_VARIABLE_LAST - variableId];
    }
    switch (variableId) {
    case BATTLE_CAMERA_SCRIPT_VAR_FLAGS:
        return g_battleCameraAnimationFlags.bytes.activeMask;
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM:
        return NextSharedRandom15Bit();
    case BATTLE_CAMERA_SCRIPT_VAR_LIVING_PARTY_COUNT:
        partyMemberCount = 0;
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
            if ((g_battleEntitySlots[partySlotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
                !(g_battleEntitySlots[partySlotIndex].modelFlags & BATTLE_MODEL_FLAG_DEATH)) {
                partyMemberCount++;
            }
        }
        return partyMemberCount;
    case BATTLE_CAMERA_SCRIPT_VAR_TARGET_CAMERA_VALUE:
        return g_battleEntitySlots[g_battleActionTargetSlotIndex].cameraScriptValue;
    case BATTLE_CAMERA_SCRIPT_VAR_TARGET_MODEL_FLAGS:
        modelFlags = g_battleEntitySlots[g_battleActionTargetSlotIndex].modelFlags;
        if (g_battleEntitySlots[g_battleActionTargetSlotIndex].entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
            if (modelFlags & BATTLE_CAMERA_CRITICAL_FLAG_MASK) {
                modelFlags |= BATTLE_MODEL_FLAG_HP_CRITICAL;
            }
        } else {
            modelFlags &= ~BATTLE_MODEL_FLAG_HP_CRITICAL;
        }
        return modelFlags;
    case BATTLE_CAMERA_SCRIPT_VAR_LAST_ENTRY_INDEX:
        return GetBattleEffectLastCommandIndex();
    case BATTLE_CAMERA_SCRIPT_VAR_ACTOR_SLOT:
        return g_battleActionActorSlotIndex;
    case BATTLE_CAMERA_SCRIPT_VAR_TARGET_SLOT:
        return g_battleActionTargetSlotIndex;
    case BATTLE_CAMERA_SCRIPT_VAR_TARGET_COUNT:
        return g_battleActionTargetCount;
    case BATTLE_CAMERA_SCRIPT_VAR_ACTIVE_PARTY_WITHOUT_MODEL_FLAGS_COUNT:
        partyMemberCount = 0;
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
            if ((g_battleEntitySlots[partySlotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
                !g_battleEntitySlots[partySlotIndex].modelFlags) {
                partyMemberCount++;
            }
        }
        return partyMemberCount;
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_2:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_3:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_4:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_5:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_6:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_7:
    case BATTLE_CAMERA_SCRIPT_VAR_RANDOM_BELOW_8:
        return (u32)NextSharedRandom15Bit() % (variableId - BATTLE_CAMERA_RANDOM_DIVISOR_BASE);
    case BATTLE_CAMERA_SCRIPT_VAR_STAGE_QUERY:
        return QueryBattleStageForCameraScript();
    }
}

void WriteBattleCameraScriptVariable(s16 variableId, s32 value) {
    if (variableId >= BATTLE_SCRIPT_BANK_VARIABLE_FIRST) {
        g_battleCameraScriptVariableBank[BATTLE_SCRIPT_BANK_VARIABLE_LAST - variableId] = value;
    } else if (variableId < BATTLE_SCRIPT_VARIABLE_BANK_SIZE) {
        g_battleCameraScriptLocalVariables[variableId] = value;
    } else if (variableId == BATTLE_CAMERA_SCRIPT_VAR_FLAGS) {
        g_battleCameraAnimationFlags.value = value;
    }
}

/* The return-blend instruction requires a free shared task slot and a nonzero duration. */
s32 ProcessBattleCameraScriptOpcode(s32 opcode, u8 **scriptCursor) {
    BattleCameraReturnBlendTask *returnBlend;

    switch ((u8)opcode) {
    case BATTLE_CAMERA_OPCODE_START_ANIMATION:
        StartBattleCameraAnimation(g_battleCameraScriptAnimationCollection, **scriptCursor);
        (*scriptCursor)++;
        return 0;
    case BATTLE_CAMERA_OPCODE_YIELD:
        return -1;
    case BATTLE_CAMERA_OPCODE_END:
        *scriptCursor = NULL;
        return -1;
    case BATTLE_CAMERA_OPCODE_SAVE_STATE:
        SaveBattleCameraState();
        g_battleTargetProjectionAndCameraFlags &= ~BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        return 0;
    case BATTLE_CAMERA_OPCODE_START_RETURN_BLEND:
        returnBlend = AllocateBattleSharedTask(UpdateBattleCameraReturnBlendTask);
        returnBlend->elapsedFrames = 0;
        returnBlend->durationFrames = **scriptCursor;
        (*scriptCursor)++;
        return 0;
    case BATTLE_CAMERA_OPCODE_START_ANIMATION_FROM_VARIABLE:
        StartBattleCameraAnimation(g_battleCameraScriptAnimationCollection, ReadBattleCameraScriptVariable(**scriptCursor));
        (*scriptCursor)++;
        return 0;
    case BATTLE_CAMERA_OPCODE_SET_SEQUENCE_CONTROL:
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        break;
    case BATTLE_CAMERA_OPCODE_CLEAR_SEQUENCE_CONTROL:
        g_battleTargetProjectionAndCameraFlags &= ~BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        break;
    case BATTLE_CAMERA_OPCODE_RESET_ANIMATION:
        g_battleCameraAnimationFlags.value = 0;
        g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
        break;
    case BATTLE_CAMERA_OPCODE_SKIP_BYTE:
        (*scriptCursor)++;
        break;
    default:
        g_battleCameraAnimationFlags.value = 0;
        g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
        *scriptCursor = NULL;
        return -1;
    }
    return 0;
}

void UpdateBattleCameraScript(void) {
    u8 *scriptCursor = g_battleCameraScriptCursor;

    if (scriptCursor != NULL) {
        g_battleCameraScriptCursor = RunBattleScript(
            scriptCursor, ProcessBattleCameraScriptOpcode, ReadBattleCameraScriptVariable, WriteBattleCameraScriptVariable
        );
    }
}

union BattleCameraScriptResource {
    struct {
        u16 sectionCount;
        u16 scriptOffset;
        u16 animationCollectionOffset;
        u16 endOffset;
    } header;
    u8 data[1];
};

static void SetBattleCameraScriptResource(union BattleCameraScriptResource *resource) {
    g_battleCameraScriptCursor = &resource->data[resource->header.scriptOffset];
    g_battleCameraScriptAnimationCollection =
        (struct BattleCameraAnimationCollection *)&resource->data[resource->header.animationCollectionOffset];
}

void BindBattleCameraScriptData(u8 *scriptData) {
    union BattleCameraScriptResource *resource = (union BattleCameraScriptResource *)scriptData;

    SetBattleCameraScriptResource(resource);
}

void ClearBattleCameraScriptCursor(void) {
    g_battleCameraScriptCursor = NULL;
}

typedef struct {
    SVECTOR alignmentPoint;
    SVECTOR modelPoint;
} BattleTargetAlignmentWork;

s32 UpdateBattleTargetAlignmentTask(BattleTaskHeader *taskHeader) {
    BattleTargetAlignmentTask *task = (BattleTargetAlignmentTask *)taskHeader;
    BattleTargetAlignmentWork *work = AllocateBattleScratchpad(sizeof(BattleTargetAlignmentWork));
    s32 targetPointId;

    if (task->firstModelPointId == BATTLE_MODEL_POINT_NONE) {
        work->alignmentPoint.vx = task->target->pos.vx;
        work->alignmentPoint.vy = task->target->pos.vy;
        work->alignmentPoint.vz = task->target->pos.vz;
    } else {
        CalculateBattleModelPointWorldPosition(task->actor, task->firstModelPointId & BATTLE_ALIGNMENT_MODEL_POINT_MASK,
                      task->modelPointFactor, &work->alignmentPoint);
        if (task->secondModelPointId != BATTLE_MODEL_POINT_NONE) {
            CalculateBattleModelPointWorldPosition(task->actor, task->secondModelPointId, task->modelPointFactor, &work->modelPoint);
            work->alignmentPoint.vx = (work->alignmentPoint.vx + work->modelPoint.vx) / 2;
            work->alignmentPoint.vy = (work->alignmentPoint.vy + work->modelPoint.vy) / 2;
            work->alignmentPoint.vz = (work->alignmentPoint.vz + work->modelPoint.vz) / 2;
        }
    }

    targetPointId = BATTLE_MODEL_POINT_BOTTOM_ANCHOR;
    if (task->firstModelPointId & BATTLE_ALIGNMENT_USE_TARGET_ANCHOR_F2) {
        targetPointId = BATTLE_MODEL_POINT_EFFECT_ANCHOR_F2;
    }
    CalculateBattleModelPointWorldPosition(task->target, targetPointId, BATTLE_MODEL_POINT_FACTOR_HALF_BONE, &work->modelPoint);
    task->target->mtx.t[0] -= (u32)(work->modelPoint.vx - work->alignmentPoint.vx);
    task->target->mtx.t[1] -= (u32)(work->modelPoint.vy - work->alignmentPoint.vy);
    task->target->mtx.t[2] -= (u32)(work->modelPoint.vz - work->alignmentPoint.vz);
    ReleaseBattleScratchpad(sizeof(BattleTargetAlignmentWork));

    if (--task->remainingFrames == 0) {
        task->target->stateFlags.fields.secondaryFlags &= ~BATTLE_SLOT_FLAG2_TARGET_MOVEMENT;
        return BATTLE_TASK_FINISHED;
    }
    return BATTLE_TASK_RUNNING;
}

void StartBattleTargetAlignmentToModelPoint(BattleEffectSlot *actor, BattleEffectSlot *target,
    s32 firstModelPointId, s32 modelPointFactor, s32 durationFrames) {
    BattleTargetAlignmentTask *task = AllocateBattleSharedTask(UpdateBattleTargetAlignmentTask);

    if (task != NULL) {
        task->actor = actor;
        task->target = target;
        task->firstModelPointId = firstModelPointId;
        task->secondModelPointId = BATTLE_MODEL_POINT_NONE;
        task->modelPointFactor = modelPointFactor;
        task->remainingFrames = durationFrames;
        target->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_TARGET_MOVEMENT;
    }
}

void StartBattleTargetAlignmentToModelPointMidpoint(BattleEffectSlot *actor, BattleEffectSlot *target,
    s32 firstModelPointId, s32 secondModelPointId, s32 modelPointFactor, s32 durationFrames) {
    BattleTargetAlignmentTask *task = AllocateBattleSharedTask(UpdateBattleTargetAlignmentTask);

    if (task != NULL) {
        task->actor = actor;
        task->target = target;
        task->firstModelPointId = firstModelPointId;
        task->secondModelPointId = secondModelPointId;
        task->modelPointFactor = modelPointFactor;
        task->remainingFrames = durationFrames;
        target->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_TARGET_MOVEMENT;
    }
}

typedef struct {
    BattleTaskHeader header;
    s16 startAmplitude;
    s16 endAmplitude;
    s16 durationFrames;
    s16 elapsedFrames;
} BattleVerticalCameraShakeTask;

s32 UpdateBattleVerticalCameraShakeTask(BattleTaskHeader *taskHeader) {
    BattleTaskHeader *header = taskHeader;
    BattleVerticalCameraShakeTask *task = (BattleVerticalCameraShakeTask *)header;
    SVECTOR *translationOffset;
    s32 progress;
    s32 amplitudeDelta;
    s32 amplitude;

    progress = (task->elapsedFrames * ONE) / task->durationFrames;
    amplitudeDelta = (task->endAmplitude - task->startAmplitude) * progress;
    translationOffset = &g_battleCameraTranslationOffset;
    amplitude = (u16)task->startAmplitude + (amplitudeDelta >> BATTLE_ANIM_INTERPOLATION_SHIFT);
    translationOffset->vy = amplitude;

    if (task->elapsedFrames & 1) {
        translationOffset->vy = -amplitude;
    }

    return ++task->elapsedFrames >= task->durationFrames ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

void StartBattleVerticalCameraShake(s32 startAmplitude, s32 endAmplitude, s32 durationFrames) {
    BattleVerticalCameraShakeTask *task = AllocateBattleSharedTask(UpdateBattleVerticalCameraShakeTask);

    if (task != NULL) {
        task->startAmplitude = startAmplitude;
        task->endAmplitude = endAmplitude;
        task->durationFrames = durationFrames;
        task->elapsedFrames = 0;
    }
}

s32 UpdateBattleEntityApproachXZTask(BattleTaskHeader *taskHeader) {
    BattleTaskHeader *header = taskHeader;
    BattleApproachTask *task = (BattleApproachTask *)header;
    s32 progress;

    progress = (++task->elapsedFrames * ONE) / task->durationFrames;
    task->actor->pos.vx = task->actor->basePosition.vx +
        (((task->target->pos.vx - task->actor->basePosition.vx) * progress) >> BATTLE_ANIM_INTERPOLATION_SHIFT);
    task->actor->pos.vz = task->actor->basePosition.vz +
        (((task->target->pos.vz - task->actor->basePosition.vz) * progress) >> BATTLE_ANIM_INTERPOLATION_SHIFT);

    if (task->elapsedFrames >= task->durationFrames) {
        task->actor->basePosition.vx = task->actor->pos.vx;
        task->actor->basePosition.vz = task->actor->pos.vz;
        return BATTLE_TASK_FINISHED;
    }
    return BATTLE_TASK_RUNNING;
}

void StartBattleEntityApproachXZ(BattleEffectSlot *actor, BattleEffectSlot *target, s32 durationFrames) {
    BattleApproachTask *task = AllocateBattleSharedTask(UpdateBattleEntityApproachXZTask);

    if (task != NULL) {
        task->actor = actor;
        task->target = target;
        task->durationFrames = durationFrames;
        task->elapsedFrames = 0;
    }
}

static s32 UpdateBattleFootstepEffectScript(BattleTaskHeader *taskHeader) {
    BattleFootstepEffectScriptTask *footstepTask;
    BattleFootstepEffectWork *footstepWork;
    s32 soundPan;
    s32 soundEffectId;
    u8 scriptCommand;

    footstepTask = GetBattleFootstepEffectScriptTask(taskHeader);
    footstepTask->currentFrame++;

    scriptCommand = *footstepTask->script;

    if (footstepTask->currentFrame == (scriptCommand & BATTLE_FOOTSTEP_SCRIPT_FRAME_MASK)) {
        footstepWork = AllocateBattleScratchpad(sizeof(BattleFootstepEffectWork));

        if (!(scriptCommand & BATTLE_FOOTSTEP_SCRIPT_SKIP_SPRITE)) {
            footstepWork->spriteParams.fields.spriteEffectId = BATTLE_FOOTSTEP_SPRITE_ID;
            footstepWork->spriteParams.fields.rotation = 0;
            footstepWork->spriteParams.fields.scaleAndMirror = footstepTask->spriteScale;
            footstepWork->spriteParams.fields.clutOverride = 0;

            SpawnBattleSpriteAnimAtBone(
                footstepTask->slot,
                footstepTask->modelPointId,
                BATTLE_SPRITE_ANCHOR_GROUND_LEVEL,
                &footstepWork->spriteParams
            );
        }

        if (!(scriptCommand & BATTLE_FOOTSTEP_SCRIPT_SKIP_SOUND)) {
            CalculateBattleModelPointWorldPosition(
                footstepTask->slot,
                footstepTask->modelPointId,
                0,
                &footstepWork->position
            );

            footstepWork->position.vy = 0;

            soundPan = CalculateBattlePositionalSoundPan(&footstepWork->position);

            if (footstepTask->flags & BATTLE_FOOTSTEP_FLAG_ALTERNATE_SOUND) {
                soundEffectId = BATTLE_FOOTSTEP_SOUND_ID_ALTERNATE;
            } else {
                soundEffectId = BATTLE_FOOTSTEP_SOUND_ID_DEFAULT;
            }

            QueueBattleSharedSoundEffect(soundEffectId, 0, soundPan);
        }

        ReleaseBattleScratchpad(sizeof(BattleFootstepEffectWork));

        if (*++GetBattleFootstepEffectScriptTask(taskHeader)->script == BATTLE_FOOTSTEP_SCRIPT_END) {
            return BATTLE_TASK_FINISHED;
        }
    }

    return BATTLE_TASK_RUNNING;
}

u8 *StartBattleFootstepEffectScript(
    BattleEffectSlot *slot,
    s32 footstepFlags,
    s32 modelPointId,
    u8 *footstepScript
) {
    BattleFootstepEffectScriptTask *footstepTask;

    footstepTask = AllocateBattleSharedTask(UpdateBattleFootstepEffectScript);

    if (footstepTask != 0) {
        footstepTask->slot = slot;
        footstepTask->flags = footstepFlags;
        footstepTask->modelPointId = modelPointId;
        footstepTask->script = footstepScript;
        footstepTask->currentFrame = 0;
        footstepTask->spriteScale = (NextSharedRandom15Bit() & BATTLE_FOOTSTEP_SPRITE_SCALE_RANDOM_MASK) + BATTLE_FOOTSTEP_SPRITE_SCALE_MIN;
    }

    while (*footstepScript++ != BATTLE_FOOTSTEP_SCRIPT_END) {
    }

    return footstepScript;
}

void InitializeBattleSoundQueue(void) {
    g_battleSoundCommandCount = 0;
    g_battleSoundNextBankVoiceMask = BATTLE_SOUND_FIRST_BANK_VOICE_MASK;
    g_battleSoundActiveMaskAndFlags = 0;
}

s32 GetBattleSoundActiveMaskAndFlags(void) {
    return g_battleSoundActiveMaskAndFlags;
}

static s32 UpdateBattleCommonSampleBankUploadTask(BattleTaskHeader *taskHeader) {
    BattleSampleBankUploadCompletionTask *task = (BattleSampleBankUploadCompletionTask *)taskHeader;
    if (sndGetEngineState() != 0) {
        return BATTLE_TASK_RUNNING;
    }
    *task->uploadComplete = BATTLE_SAMPLE_BANK_UPLOAD_COMPLETE;
    return BATTLE_TASK_FINISHED;
}

void StartBattleCommonSampleBankUpload(SndBankDesc *sampleBank, u8 *uploadComplete) {
    BattleSampleBankUploadCompletionTask *task;

    *uploadComplete = BATTLE_SAMPLE_BANK_UPLOAD_PENDING;
    sndUploadBattleCommonSampleBank(sampleBank, 0);
    task = AllocateBattleSharedTask(UpdateBattleCommonSampleBankUploadTask);
    task->uploadComplete = uploadComplete;
}

s32 CalculateBattlePositionalSoundPan(SVECTOR *worldPosition) {
    BattleSoundPanProjection *projection;
    s32 soundPan;

    projection = AllocateBattleScratchpad(sizeof(BattleSoundPanProjection));

    LoadBattleCameraMatrixToGTE();

    RotTransPers(
        worldPosition,
        &projection->screenPosition.packed,
        &projection->depthCue,
        &projection->projectionFlags
    );

    soundPan =
        ((projection->screenPosition.coordinates.x -
          BATTLE_SOUND_PAN_SCREEN_CENTER_X) *
         BATTLE_SOUND_PAN_SPAN) /
        BATTLE_SOUND_PAN_SCREEN_WIDTH +
        BATTLE_SFX_CENTER_PAN;

    if (soundPan < BATTLE_SOUND_PAN_MIN) {
        soundPan = BATTLE_SOUND_PAN_MIN;
    } else if (soundPan > BATTLE_SOUND_PAN_MAX) {
        soundPan = BATTLE_SOUND_PAN_MAX;
    }

    ReleaseBattleScratchpad(sizeof(BattleSoundPanProjection));

    return soundPan;
}

static void EnqueueBattleBankSoundEffect(u8 *soundData, s32 keyOnMask, s32 pan) {
    BattleSoundQueueEntry *entry;
    s32 entryIndex;
    s32 bankVoiceMask;
    s32 combinedKeyOnMask;

    if ((g_battleSoundQueuedKeyOnMask & keyOnMask) == 0) {
        entryIndex = g_battleSoundCommandCount;

        if (entryIndex < BATTLE_SOUND_QUEUE_ENTRY_LIMIT) {
            g_battleSoundCommandCount = entryIndex + 1;
            entry = &g_battleSoundCommandQueue[entryIndex];

            entry->type = BATTLE_SOUND_QUEUE_TYPE_BANK_EFFECT;

            bankVoiceMask = g_battleSoundNextBankVoiceMask;
            combinedKeyOnMask = keyOnMask | bankVoiceMask;

            entry->keyOnMask = combinedKeyOnMask;
            g_battleSoundActiveMaskAndFlags |= combinedKeyOnMask;
            g_battleSoundQueuedKeyOnMask |= entry->keyOnMask;

            g_battleSoundNextBankVoiceMask =
                bankVoiceMask == BATTLE_SOUND_LAST_BANK_VOICE_MASK ?
                    BATTLE_SOUND_FIRST_BANK_VOICE_MASK :
                    (s32)((u32)bankVoiceMask << 1);

            entry->pan = pan;
            entry->data.soundData = soundData;
        }
    }
}

static void EnqueueBattleSoundStream(s32 streamBankAddress, s32 pan, s32 streamReverb, s32 streamVolume) {
    s32 count = g_battleSoundCommandCount;
    if (count < BATTLE_SOUND_QUEUE_ENTRY_LIMIT) {
        BattleSoundQueueEntry *entry;
        g_battleSoundCommandCount = count + 1;
        entry = &g_battleSoundCommandQueue[count];
        entry->type = BATTLE_SOUND_QUEUE_TYPE_STREAM;
        entry->pan = pan;
        entry->streamReverb = streamReverb;
        entry->parameter.streamVolume = streamVolume;
        entry->data.address = streamBankAddress;
    }
}

static void EnqueueBattlePreloadedSoundStream(s32 pan, s32 streamReverb, s32 streamVolume) {
    s32 count = g_battleSoundCommandCount;
    if (count < BATTLE_SOUND_QUEUE_ENTRY_LIMIT) {
        BattleSoundQueueEntry *entry;
        g_battleSoundCommandCount = count + 1;
        entry = &g_battleSoundCommandQueue[count];
        entry->type = BATTLE_SOUND_QUEUE_TYPE_PRELOADED_STREAM;
        entry->pan = pan;
        entry->streamReverb = streamReverb;
        entry->parameter.streamVolume = streamVolume;
    }
}

static void EnqueueBattleSharedSoundEffect(s32 soundEffectId, s32 keyOnMask, s32 pan) {
    s32 count;
    BattleSoundQueueEntry *entry;

    count = g_battleSoundCommandCount;
    if (count < BATTLE_SOUND_QUEUE_ENTRY_LIMIT) {
        g_battleSoundCommandCount = count + 1;
        entry = &g_battleSoundCommandQueue[count];
        entry->parameter.soundEffectId = soundEffectId;
        entry->type = BATTLE_SOUND_QUEUE_TYPE_SHARED_EFFECT;
        entry->pan = pan;
        entry->keyOnMask = keyOnMask;
        g_battleSoundActiveMaskAndFlags |= keyOnMask;
        g_battleSoundQueuedKeyOnMask |= keyOnMask;
    }
}

void ProcessBattleSoundCommandQueue(void) {
    BattleSoundQueueEntry *entry;
    s32 entryIndex;
    s32 keyOnMask;
    s32 queuedKeyOnMask;

    entry = g_battleSoundCommandQueue;

    for (entryIndex = 0; entryIndex < g_battleSoundCommandCount; entryIndex++) {
        switch (entry->type) {
        case BATTLE_SOUND_QUEUE_TYPE_BANK_EFFECT:
            sndPlayBankSfx(
                entry->data.address,
                entry->keyOnMask,
                entry->pan,
                BATTLE_SFX_DEFAULT_VOLUME
            );
            break;

        case BATTLE_SOUND_QUEUE_TYPE_STREAM:
            sndCmdE4(entry->parameter.streamVolume);
            sndCmdE0(
                entry->data.address,
                entry->pan,
                entry->streamReverb
            );
            break;

        case BATTLE_SOUND_QUEUE_TYPE_PRELOADED_STREAM:
            sndCmdE4(entry->parameter.streamVolume);
            sndCmdED(
                entry->pan,
                entry->streamReverb
            );
            break;

        case BATTLE_SOUND_QUEUE_TYPE_SHARED_EFFECT:
            sndPlaySfx(
                entry->parameter.soundEffectId,
                entry->keyOnMask,
                entry->pan,
                BATTLE_SFX_DEFAULT_VOLUME
            );
            break;
        }

        entry++;
    }

    g_battleSoundCommandCount = 0;
    keyOnMask = sndGatherKeyOnMask();
    queuedKeyOnMask = g_battleSoundQueuedKeyOnMask;
    g_battleSoundQueuedKeyOnMask = 0;

    g_battleSoundActiveMaskAndFlags =
        (g_battleSoundActiveMaskAndFlags & BATTLE_SOUND_REVERB_ACTIVE_FLAG) |
        queuedKeyOnMask |
        (keyOnMask & BATTLE_SOUND_KEY_ON_MASK);
}

void QueueBattleBankSoundEffect(u8 *soundData, s32 keyOnMask, s32 pan) {
    EnqueueBattleBankSoundEffect(soundData, keyOnMask, pan);
}

void QueueBattleBankSoundEffectAtPosition(u8 *soundData, s32 keyOnMask, SVECTOR *worldPosition) {
    s32 pan = CalculateBattlePositionalSoundPan(worldPosition);
    EnqueueBattleBankSoundEffect(soundData, keyOnMask, pan);
}


void QueueBattleSoundStream(s32 streamBankAddress, s32 pan, s32 streamReverb, s32 streamVolume) {
    EnqueueBattleSoundStream(streamBankAddress, pan, streamReverb, streamVolume);
}

void QueueBattleSoundStreamAtPosition(s32 streamBankAddress, SVECTOR *worldPosition, s32 streamReverb, s32 streamVolume) {
    s32 pan = CalculateBattlePositionalSoundPan(worldPosition);
    EnqueueBattleSoundStream(streamBankAddress, pan, streamReverb, streamVolume);
}

u8 *GetBattleEntitySoundEffectData(BattleEffectSlot *slot, s32 soundEffectId) {
    BattleSoundEffectTable *table = slot->modelResource->soundEffectTable;
    return (u8 *)table + table->soundEffectOffsets[soundEffectId];
}

void QueueBattleEntitySoundEffect(BattleEffectSlot *slot, s32 soundEffectId, s32 keyOnMask, s32 pan) {
    u8 *soundData = GetBattleEntitySoundEffectData(slot, soundEffectId);
    EnqueueBattleBankSoundEffect(soundData, keyOnMask, pan);
}

void QueueBattleEntitySoundEffectAtPosition(BattleEffectSlot *slot, s32 soundEffectId, s32 keyOnMask, SVECTOR *worldPosition) {
    s32 pan = CalculateBattlePositionalSoundPan(worldPosition);
    QueueBattleEntitySoundEffect(slot, soundEffectId, keyOnMask, pan);
}

void QueueBattleSharedSoundEffect(s32 soundEffectId, s32 keyOnMask, s32 pan) {
    EnqueueBattleSharedSoundEffect(soundEffectId, keyOnMask, pan);
}

void QueueBattleSharedSoundEffectAtPosition(s32 soundEffectId, s32 keyOnMask, SVECTOR *worldPosition) {
    s32 pan = CalculateBattlePositionalSoundPan(worldPosition);
    EnqueueBattleSharedSoundEffect(soundEffectId, keyOnMask, pan);
}

s32 UpdateBattleSampleBankUploadTask(BattleTaskHeader *taskHeader) {
    BattleSampleBankUploadCompletionTask *task = (BattleSampleBankUploadCompletionTask *)taskHeader;
    if (sndGetEngineState() != 0) {
        return BATTLE_TASK_RUNNING;
    }
    *task->uploadComplete = BATTLE_SAMPLE_BANK_UPLOAD_COMPLETE;
    return BATTLE_TASK_FINISHED;
}

void StartBattleSampleBankUpload(u8 *sampleBank, u8 *uploadComplete) {
    BattleSampleBankUploadCompletionTask *task;

    sndCmdE2();
    sndUploadSampleBank(sampleBank, g_battleSampleBankSlot);
    task = AllocateBattleSharedTask(UpdateBattleSampleBankUploadTask);
    task->uploadComplete = uploadComplete;
    *uploadComplete = BATTLE_SAMPLE_BANK_UPLOAD_PENDING;
}

void QueueBattlePreloadedSoundStream(s32 pan, s32 streamReverb, s32 streamVolume) {
    EnqueueBattlePreloadedSoundStream(pan, streamReverb, streamVolume);
}

void QueueBattlePreloadedSoundStreamAtPosition(SVECTOR *worldPosition, s32 streamReverb, s32 streamVolume) {
    s32 pan = CalculateBattlePositionalSoundPan(worldPosition);
    EnqueueBattlePreloadedSoundStream(pan, streamReverb, streamVolume);
}
