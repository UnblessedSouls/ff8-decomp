#include "common.h"
#include "battle/bc_object9.h"
#include "psxsdk/libgte.h"
#include "psxsdk/libgpu.h"
#include "psxsdk/libc.h"
#include "psxsdk/inline_c.h"
#include "battle.h"
#include "battle/bc_object14.h"
#include "battle/bc_object8.h"
#include "battle/bc_object11.h"
#include "battle/bc_object13.h"
#include "battle/bc_object15.h"
#include "battle/bc_object16.h"
#include "battle/bc_object12.h"

/**
 * @file bc_object15.c
 * @brief Battle attachment flight, model effects, sprite animation rendering.
 */

enum {
    BATTLE_SPRITE_ANIMATION_MODE_ENTITY_MIDPOINT = 1,
    BATTLE_SPRITE_ANIMATION_MODE_WORLD_POSITION = 2,
    BATTLE_SPRITE_ANIMATION_MODE_BONE_POSITION = 3,
    BATTLE_SPRITE_ANIMATION_MODE_LOCAL_OFFSET = 4,
    BATTLE_SPRITE_EFFECT_COUNT = 42,
    BATTLE_SPRITE_EFFECT_CALLBACK_COUNT = 5,
    BATTLE_SPRITE_EFFECT_STANDARD_CALLBACK_INDEX = 0,
    BATTLE_SPRITE_EFFECT_DEFAULT_ID = 0,
    BATTLE_SPRITE_FIXED_SHIFT = 12
};

enum {
    BATTLE_STATUS_SPRITE_TOP_ANCHOR = 0xF0,
    BATTLE_STATUS_SPRITE_POSITION_ARG = 0x1000,
    BATTLE_STATUS_SPRITE_EXTENT_MULTIPLIER = 125,
    BATTLE_STATUS_SPRITE_EXTENT_SHIFT = 8
};

enum {
    BATTLE_STATUS_SPRITE_NONE,
    BATTLE_STATUS_SPRITE_POISON,
    BATTLE_STATUS_SPRITE_DARKNESS,
    BATTLE_STATUS_SPRITE_SILENCE,
    BATTLE_STATUS_SPRITE_BERSERK,
    BATTLE_STATUS_SPRITE_SLEEP,
    BATTLE_STATUS_SPRITE_COUNT
};

enum {
    BATTLE_STATUS_SPRITE_RENDERER_COUNT = 2
};

enum {
    BATTLE_SPRITE_SCALE_MASK = 0x7F,
    BATTLE_SPRITE_MIRROR_X = 0x80,
    BATTLE_SPRITE_CLUT_OVERRIDE_ENABLED = 0x80,
    BATTLE_SPRITE_CLUT_ROW_MASK = 0x7F,
    BATTLE_SPRITE_SCALE_SHIFT = 8,
    BATTLE_SPRITE_ROTATION_SHIFT = 4,
    BATTLE_SPRITE_DEFAULT_VIEW_OFFSET_SHIFT = 4,
    BATTLE_SPRITE_NEXT_OFFSET_SHIFT = 16,
    BATTLE_SPRITE_END_FLAG_SHIFT = 31
};

enum { BATTLE_MODEL_PARTICLE_EMITTER_COUNT = 6 };

enum {
    BATTLE_PARTICLE_PATH_SPRITE_FRAME_DIVISOR = 5,
    BATTLE_PARTICLE_PATH_SPRITE_FIRST_FRAME = 7,
    BATTLE_PARTICLE_PATH_SPRITE_FADE_START = 8,
    BATTLE_PARTICLE_PATH_SPRITE_FADE_BASE = 0x80,
    BATTLE_PARTICLE_PATH_SPRITE_FADE_SHIFT = 4,
    BATTLE_PARTICLE_PATH_SPRITE_VELOCITY_DECAY_SHIFT = 3,
    BATTLE_PARTICLE_PATH_SPRITE_SCALE_DECAY = 0x40,
    BATTLE_PARTICLE_PATH_SPRITE_LAST_AGE = 14
};

enum {
    BATTLE_ATTACHMENT_ATTACK_MODEL_POINT = 21,
    BATTLE_ATTACHMENT_LAUNCH_HEIGHT = 50,
    BATTLE_ATTACHMENT_PATH_STEP = 3,
    BATTLE_ATTACHMENT_PARTICLE_COUNT = 8,
    BATTLE_ATTACHMENT_PARTICLE_SPEED_MIN = 35,
    BATTLE_ATTACHMENT_PARTICLE_SPEED_RANGE = 40,
    BATTLE_ATTACHMENT_PARTICLE_SCALE_MIN = 0x800,
    BATTLE_ATTACHMENT_PARTICLE_SCALE_RANGE = 0x400,
    BATTLE_ATTACHMENT_IMPACT_FRAME = 11,
    BATTLE_ATTACHMENT_ATTACK_LAST_FRAME = 34,
    BATTLE_ATTACHMENT_IMPACT_SPRITE = 20,
    BATTLE_ATTACHMENT_CRITICAL_SPRITE = 21,
    BATTLE_ATTACHMENT_IMPACT_SOUND = 1,
    BATTLE_ATTACHMENT_CRITICAL_SOUND = 2
};

enum {
    BATTLE_MESH_SPRITE_FULL_TURN = 0x1000,
    BATTLE_MESH_SPRITE_SCALE_MASK = 0x7FFF,
    BATTLE_FADE_MESH_VARIANT_BYTE = 0,
    BATTLE_FADE_MESH_SOUND_EFFECT = 0x72,
    BATTLE_FADE_MESH_KEY_ON_MASK = 0x8000,
    BATTLE_FADE_MESH_SCALE_NUMERATOR = 5,
    BATTLE_FADE_MESH_SCALE_DENOMINATOR = 4,
    BATTLE_FADE_MESH_FIRST_INDEX = 8,
    BATTLE_FADE_MESH_FADE_IN_FRAMES = 2,
    BATTLE_FADE_MESH_FADE_OUT_START = 4,
    BATTLE_FADE_MESH_FADE_OUT_FRAMES = 4,
    BATTLE_FADE_MESH_LAST_FRAME = BATTLE_FADE_MESH_FADE_OUT_START + BATTLE_FADE_MESH_FADE_OUT_FRAMES - 1
};

enum {
    BATTLE_GROUND_EFFECT_XY_SCALE_MIN = 0x500,
    BATTLE_GROUND_EFFECT_XY_SCALE_RANGE = 0x300,
    BATTLE_GROUND_EFFECT_Z_SCALE_MIN = 0x600,
    BATTLE_GROUND_EFFECT_Z_SCALE_RANGE = 0x380,
    BATTLE_GROUND_EFFECT_MESH_INDEX = 5,
    BATTLE_GROUND_EFFECT_SPRITE_INDEX = 31,
    BATTLE_GROUND_EFFECT_DEPTH_CUE_STEP = 0x555,
    BATTLE_GROUND_EFFECT_POSITION_SCALE = 200,
    BATTLE_GROUND_EFFECT_ROTATION_X = 0x400,
    BATTLE_GROUND_EFFECT_LAST_FRAME = 3
};

enum {
    BATTLE_PALETTE_VARIANT_ANIMATION = 5,
    BATTLE_PALETTE_VARIANT_CLUT_ROW = 17
};

enum {
    BATTLE_SPRITE_BONE_FACTOR_MASK = 0x7FFF
};

enum {
    BATTLE_SPRITE_HALF_PIXEL_UNITS = 8,
    BATTLE_SPRITE_PIXEL_UNITS = 16,
    BATTLE_SPRITE_SHADE_SHIFT = 7,
    BATTLE_SPRITE_TEXTURED_QUAD_WORDS = 9,
    BATTLE_SPRITE_DRAW_MODE_WORDS = 1
};

enum {
    BATTLE_ATTACHMENT_PATH_INITIAL_ROTATION_END = 4,
    BATTLE_ATTACHMENT_PATH_TARGET_REANCHOR_AGE = 15,
    BATTLE_ATTACHMENT_PATH_INITIAL_ANGLE_SHIFT = 7,
    BATTLE_ATTACHMENT_PATH_ROTATION_ANGLE = 0x200,
    BATTLE_ATTACHMENT_PATH_ROTATION_STEP = 0x55,
    BATTLE_ATTACHMENT_PATH_TARGET_Y_OFFSET = 0x50,
    BATTLE_ATTACHMENT_PATH_LAST_SAMPLE = BATTLE_ATTACHMENT_PATH_POINT_COUNT - 1,
    BATTLE_ATTACHMENT_PATH_TRAIL_LENGTH = 5,
    BATTLE_ATTACHMENT_PATH_TRAIL_HALF_WIDTH = 0x64,
    BATTLE_ATTACHMENT_PATH_QUAD_TAG = 0x08000000,
    BATTLE_ATTACHMENT_PATH_OT_SHIFT = 2,
    BATTLE_ATTACHMENT_PATH_LAST_AGE = 30,
    BATTLE_ATTACHMENT_PATH_EDGE_COLOR_STEP = 0xFFF8EBEC,
    BATTLE_ATTACHMENT_PATH_CENTER_COLOR_STEP = 0xFFF9EFF0,
    BATTLE_ATTACHMENT_PATH_EDGE_COLOR = 0x3A309090,
    BATTLE_ATTACHMENT_PATH_CENTER_COLOR = 0x3A286060
};

typedef struct {
    s16 xOffset;
    s16 yOffset;
    s16 unk4;
    s16 scale;
} BattleStatusSpritePlacement;

typedef s32 (*BattleStatusSpriteRenderer)(BattleEffectSlot *slot, s32 statusAnimationSlot,
                                           s32 currentFrame, BattleSpriteAnim *animation);


typedef struct BattleSpriteAnimationTask {
    BattleTaskHeader header;
    u16 frame;
    s16 mode;
    BattleEffectSlot *source;
    u32 reserved14;
    s16 boneSelector;
    u16 bonePositionFactorAndFlags;
    BattleSpritePackedParameters parameters;
    BattleSpriteEffectHeader *effect;
} BattleSpriteAnimationTask;

typedef struct {
    BattleTaskHeader header;
    u16 frame;
    s16 mode;
    SVECTOR position;
    BattleEffectSlot *source;
    BattleSpritePackedParameters parameters;
    BattleSpriteEffectHeader *effect;
} BattleSpritePositionTask;

extern BattleSpriteAnim *g_battleStatusSpriteAnimations[BATTLE_STATUS_SPRITE_COUNT];
extern BattleStatusSpritePlacement g_battleStatusSpritePlacements[BATTLE_STATUS_SPRITE_COUNT];
extern BattleStatusSpriteRenderer g_battleStatusSpriteRenderers[BATTLE_STATUS_SPRITE_RENDERER_COUNT];
extern BattleTaskCallback g_battleSpriteEffectStartCallbacks[BATTLE_SPRITE_EFFECT_CALLBACK_COUNT];
extern BattleSpriteEffectHeader *g_battleSpriteEffects[BATTLE_SPRITE_EFFECT_COUNT];
extern MATRIX g_battleEffectSpriteTransformMatrix;
extern BattleTaskCallback g_battleModelParticleEmitterCallbacks[BATTLE_MODEL_PARTICLE_EMITTER_COUNT];
extern BattleTaskCallback g_battlePositionedSpriteCallbacks[BATTLE_SPRITE_EFFECT_CALLBACK_COUNT];

static inline BattleSpritePositionTask *GetBattleSpritePositionTask(BattleTaskHeader *taskHeader) {
    return (BattleSpritePositionTask *)taskHeader;
}


typedef struct {
    BattleTaskHeader header;
    u16 frameIndex;
    s16 mode;
    SVECTOR position;
    BattleEffectSlot *source;
    BattleSpritePackedParameters parameters;
    BattleSpriteAnim *animation;
} BattleSpriteRenderTask;

static inline BattleSpriteRenderTask *GetBattleSpriteRenderTask(BattleTaskHeader *taskHeader) {
    return (BattleSpriteRenderTask *)taskHeader;
}


/* GTE FLAG bits 17 and 18: divide overflow, SZ3/OTZ saturated -- out of range. */
#define BATTLE_SPRITE_GTE_OUT_OF_RANGE ((1 << 18) | (1 << 17))
/* GP0(E1h) draw mode: dither on, texture page blend mode 1 (additive). */
#define BATTLE_SPRITE_ADDITIVE_MODE (0xE1000000 | (1 << 9) | getTPage(0, 1, 0, 0))
/* Texture coordinates stop at the page edge. */
#define BATTLE_SPRITE_UV_MAX 0xFF

static void SetBattleAttachmentJointMatrices(const BattleAnimationObjectRef *attachment, const MATRIX *transform) {
    MATRIX scaledTransform;
    VECTOR scale;
    EffectSkeleton *skeleton;
    EffectJoint *joint;
    s32 jointIndex;

    skeleton = attachment->mesh->skeleton;
    scaledTransform = *transform;
    joint = skeleton->joints;
    scale.vx = scale.vy = scale.vz = skeleton->skeletonScale;
    ScaleMatrix(&scaledTransform, &scale);

    for (jointIndex = 0; jointIndex < skeleton->control.fields.jointCount; jointIndex++) {
        joint->mtx = scaledTransform;
        joint++;
    }
}

void StartBattleModelParticleEmitter(BattleEffectSlot *slot, s32 emitterIndex) {
    BattleParticleEmitterTask *task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleModelParticleEmitterCallbacks[emitterIndex]
    );

    task->frameIndex = 0;
    task->state = 0;
    task->source = slot;
}

struct BattleTaskPool *InitializeBattleModelEffectTaskPool(void) {
    struct BattleTaskPool *taskPool = &g_battleModelEffectTaskPool;
    InitializeBattleTaskPool(taskPool, g_battleModelEffectTaskStorage.slots, sizeof(g_battleModelEffectTaskStorage.slots[0]),
                             BATTLE_MODEL_EFFECT_TASK_CAPACITY);
    return taskPool;
}

typedef struct {
    BattleTaskHeader header;
    s16 age;
    s16 delayFrames;
    SVECTOR position;
    SVECTOR velocity;
    s16 scale;
    u16 reserved22;
} BattleSpriteParticleTask;

s32 RenderAndUpdateBattleParticlePathSprite(BattleTaskHeader *taskHeader) {
    BattleSpriteParticleTask *task;
    BattleSpriteParticleTask *renderTask;
    BattleSpritePrim *spritePrimitive;
    s32 currentAge;
    s32 fadeIntensity;
    s32 completionStatus;
    s16 nextAge;

    renderTask = (BattleSpriteParticleTask *)taskHeader;
    if (renderTask->delayFrames > 0) {
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            renderTask->delayFrames--;
        }
        return BATTLE_TASK_RUNNING;
    }

    SetupBattleEffectSpriteTransform(
        &renderTask->position,
        renderTask->scale,
        -(renderTask->scale >> BATTLE_SPRITE_DEFAULT_VIEW_OFFSET_SHIFT)
    );

    spritePrimitive = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    spritePrimitive->anim = GetBattleSpriteAnimationOrDefault(BATTLE_PARTICLE_PATH_SPRITE_ANIM_INDEX);
    spritePrimitive->frame = renderTask->age / BATTLE_PARTICLE_PATH_SPRITE_FRAME_DIVISOR +
                             BATTLE_PARTICLE_PATH_SPRITE_FIRST_FRAME;
    spritePrimitive->clutRow[0] = BATTLE_PARTICLE_PATH_SPRITE_CLUT_ROW;
    spritePrimitive->flags = BATTLE_SPRITE_FLAG_KEEP_CLUT0;

    currentAge = renderTask->age;
    if (currentAge >= BATTLE_PARTICLE_PATH_SPRITE_FADE_START) {
        fadeIntensity = -BATTLE_PARTICLE_PATH_SPRITE_FADE_BASE -
                        ((currentAge - BATTLE_PARTICLE_PATH_SPRITE_FADE_START) << BATTLE_PARTICLE_PATH_SPRITE_FADE_SHIFT);
        spritePrimitive->colour.channels.r = spritePrimitive->colour.channels.g =
            spritePrimitive->colour.channels.b = fadeIntensity;
        spritePrimitive->flags |= BATTLE_SPRITE_FLAG_COLOUR;
    }

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        spritePrimitive,
        GetBattleGraphics()->ot,
        BATTLE_SPRITE_OT_DEPTH_SHIFT,
        g_battlePacketCursor
    );

    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    task = (BattleSpriteParticleTask *)taskHeader;
    nextAge = task->age + 1;
    completionStatus = nextAge > BATTLE_PARTICLE_PATH_SPRITE_LAST_AGE;

    task->position.vx += task->velocity.vx;
    task->velocity.vx -= task->velocity.vx >> BATTLE_PARTICLE_PATH_SPRITE_VELOCITY_DECAY_SHIFT;

    completionStatus *= BATTLE_TASK_FINISHED;
    task->age = nextAge;

    task->position.vy += task->velocity.vy;
    task->velocity.vy -= task->velocity.vy >> BATTLE_PARTICLE_PATH_SPRITE_VELOCITY_DECAY_SHIFT;

    task->position.vz += task->velocity.vz;
    task->velocity.vz -= task->velocity.vz >> BATTLE_PARTICLE_PATH_SPRITE_VELOCITY_DECAY_SHIFT;

    task->scale -= BATTLE_PARTICLE_PATH_SPRITE_SCALE_DECAY;

    return completionStatus;
}

static void RenderBattleEntityAttachment(const BattleEffectSlot *slot, const MATRIX *transform) {
    BattleModelRenderState *renderState;
    const BattleAnimationObjectRef *attachment;

    renderState = AllocateBattleScratchpad(sizeof(BattleModelRenderState));
    attachment = &slot->attachment->animation.object;
    renderState->clipRect.x = 0;
    renderState->clipRect.y = 0;
    renderState->clipRect.w = BATTLE_MODEL_CLIP_WIDTH;
    renderState->clipRect.h = BATTLE_MODEL_CLIP_HEIGHT;
    renderState->visibleModelPartsMask = BATTLE_ALL_MODEL_PARTS_VISIBLE;
    renderState->colorDepthCue = 0;
    renderState->vertexBuffer = g_battleProjectedVertexBuffer;
    renderState->modelColorCode.packed = slot->modelColorCode.packed;

    SetBattleAttachmentJointMatrices(attachment, transform);
    g_battlePacketCursor = RenderBattleModelMeshParts(
        attachment->mesh, renderState, GetBattleGraphics()->ot, BATTLE_MODEL_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleModelRenderState));
}

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    u16 savedHideAttachmentFlag;
    u8 reserved10[8];
    s16 pathPointIndex;
    s16 pathPointStep;
} BattleAttachmentFlightTask;

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
} BattleAttachmentAttackTask;

typedef struct {
    u32 tag;
    u32 rgb0;
    s32 xy0;
    u32 rgb1;
    s32 xy1;
    u32 rgb2;
    s32 xy2;
    u32 rgb3;
    s32 xy3;
} BattleGouraudQuad;

typedef struct {
    s32 rotationAngle;
    s32 nextSampleIndex;
    s32 ribbonHalfWidth;
    u32 reserved0C[3];
    s32 otz;
    u32 reserved1C;
    u32 previousEdgeColor;
    u32 previousCenterColor;
    u32 edgeColor;
    u32 centerColor;
    s32 previousSxy[3];
    s32 currentSxy[3];
    SVECTOR previousVertices[3];
    SVECTOR vertices[3];
    VECTOR baseAxis;
    VECTOR tangent;
    VECTOR axis;
    VECTOR axisSeed;
    MATRIX localTransform;
    MATRIX viewTransform;
} BattleAttachmentFlightWork;

static inline BattleAttachmentFlightTask *GetBattleAttachmentFlightTask(BattleTaskHeader *taskHeader) {
    return (BattleAttachmentFlightTask *)taskHeader;
}

static s32 RenderAndUpdateBattleAttachmentFlight(BattleTaskHeader *taskHeader) {
    BattleAttachmentFlightWork *work;
    BattleAttachmentFlight *path;
    BattleBezierWorkspace *curveWork;
    BattleGouraudQuad *quad;
    s32 flightAngle;
    s32 trailIndex;
    s32 pathPointIndex;
    s32 nextPointIndex;
    BattleGouraudQuad *secondQuad;
    s32 rotationParameter;
    s32 completionStatus;
    s16 nextAge;

    work = AllocateBattleScratchpad(sizeof(BattleAttachmentFlightWork));
    path = &g_battleModelEffectTaskStorage.attachment.flight;

    if (GetBattleAttachmentFlightTask(taskHeader)->frameIndex < BATTLE_ATTACHMENT_PATH_INITIAL_ROTATION_END) {
        flightAngle = -(GetBattleAttachmentFlightTask(taskHeader)->frameIndex << BATTLE_ATTACHMENT_PATH_INITIAL_ANGLE_SHIFT);
        goto early_axis;
    }

    if (GetBattleAttachmentFlightTask(taskHeader)->frameIndex < BATTLE_ATTACHMENT_PATH_TARGET_REANCHOR_AGE) {
        flightAngle = -BATTLE_ATTACHMENT_PATH_ROTATION_ANGLE;
        goto early_axis;
    }

    if (GetBattleAttachmentFlightTask(taskHeader)->frameIndex == BATTLE_ATTACHMENT_PATH_TARGET_REANCHOR_AGE) {
        CalculateBattleModelPointWorldPosition(
            &g_battleEntitySlots[path->actorSlotIndex],
            BATTLE_ATTACHMENT_ATTACK_MODEL_POINT,
            0,
            &path->actorAnchor
        );
        path->actorAnchor.vy -= BATTLE_ATTACHMENT_PATH_TARGET_Y_OFFSET;
    }

    rotationParameter = GetBattleAttachmentFlightTask(taskHeader)->frameIndex;
    flightAngle = (rotationParameter - BATTLE_ATTACHMENT_PATH_TARGET_REANCHOR_AGE) *
                  BATTLE_ATTACHMENT_PATH_ROTATION_STEP - BATTLE_ATTACHMENT_PATH_ROTATION_ANGLE;
    rotationParameter = -ONE;
    if (flightAngle > 0) {
        flightAngle = 0;
    }
    goto setup_axis;

early_axis:
    rotationParameter = -ONE;

setup_axis:
    work->baseAxis.vx = 0;
    work->baseAxis.vy = 0;
    work->baseAxis.vz = rotationParameter;

    work->tangent.vx = path->targetMidpoint.vx - path->actorAnchor.vx;
    work->tangent.vy = path->targetMidpoint.vy - path->actorAnchor.vy;
    work->tangent.vz = path->targetMidpoint.vz - path->actorAnchor.vz;

    pathPointIndex = SquareRoot0(VectorNormal(&work->tangent, &work->tangent));

    BuildBattleAxisAngleRotationMatrix(
        CalculateBattleRotationAxisAndAngle(
            &work->baseAxis,
            &work->tangent,
            &work->axis
        ),
        &work->localTransform,
        &work->axis
    );

    work->localTransform.t[0] = path->actorAnchor.vx;
    work->localTransform.t[1] = path->actorAnchor.vy;
    work->localTransform.t[2] = path->actorAnchor.vz;

    BuildBattleAxisAngleRotationMatrix(flightAngle, &work->viewTransform, &work->tangent);
    MulMatrix2(&work->viewTransform, &work->localTransform);
    CompMatrix(&g_battleCameraMatrix, &work->localTransform, &work->viewTransform);

    if (GetBattleAttachmentFlightTask(taskHeader)->frameIndex == 0) {
        nextPointIndex = pathPointIndex / 3;

        path->controlPoints[4].vx =
        path->controlPoints[4].vy =
        path->controlPoints[4].vz = 0;

        path->controlPoints[3].vz = path->controlPoints[1].vz = -pathPointIndex;

        path->controlPoints[0].vx =
        path->controlPoints[0].vy =
        path->controlPoints[0].vz = 0;

        path->controlPoints[1].vy = 0;
        path->controlPoints[2].vx = 0;
        path->controlPoints[2].vy = 0;
        path->controlPoints[3].vy = 0;

        path->controlPoints[1].vx = -nextPointIndex;
        path->controlPoints[2].vz = -(pathPointIndex + nextPointIndex);
        path->controlPoints[3].vx = nextPointIndex;

        curveWork = AllocateBattleScratchpad(sizeof(BattleBezierWorkspace));

        PrepareBattleBezierControlPoints(
            BATTLE_ATTACHMENT_CONTROL_POINT_COUNT,
            path->controlPoints,
            curveWork
        );

        pathPointIndex = 0;

        do {
            EvaluateBattleBezierCurve(
                BATTLE_ATTACHMENT_CONTROL_POINT_COUNT,
                curveWork,
                &path->pathPoints[pathPointIndex],
                (pathPointIndex << BATTLE_SPRITE_FIXED_SHIFT) / BATTLE_ATTACHMENT_PATH_LAST_SAMPLE
            );
            pathPointIndex++;
        } while (pathPointIndex < BATTLE_ATTACHMENT_PATH_POINT_COUNT);

        ReleaseBattleScratchpad(sizeof(BattleBezierWorkspace));
    }

    pathPointIndex = GetBattleAttachmentFlightTask(taskHeader)->pathPointIndex;
    nextPointIndex = pathPointIndex + GetBattleAttachmentFlightTask(taskHeader)->pathPointStep;

    if (nextPointIndex < BATTLE_ATTACHMENT_PATH_POINT_COUNT) {
        goto path_valid;
    }

    nextPointIndex = pathPointIndex + 1;

    if (nextPointIndex >= BATTLE_ATTACHMENT_PATH_POINT_COUNT) {
        goto path_finished;
    }

path_valid:
    g_battleEntitySlots[path->actorSlotIndex].stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDE_ATTACHMENT;

    work->baseAxis.vx = 0;
    work->baseAxis.vy = 0;
    work->baseAxis.vz = -ONE;

    work->tangent.vx =
        path->pathPoints[nextPointIndex].vx - path->pathPoints[pathPointIndex].vx;
    work->tangent.vy = 0;
    work->tangent.vz =
        path->pathPoints[nextPointIndex].vz - path->pathPoints[pathPointIndex].vz;

    VectorNormal(&work->tangent, &work->tangent);

    BuildBattleAxisAngleRotationMatrix(
        CalculateBattleRotationAxisAndAngle(
            &work->baseAxis,
            &work->tangent,
            &work->axis
        ),
        &work->localTransform,
        &work->axis
    );

    work->localTransform.t[0] = path->pathPoints[pathPointIndex].vx;
    work->localTransform.t[1] = 0;
    work->localTransform.t[2] = path->pathPoints[pathPointIndex].vz;

    CompMatrix(
        &work->viewTransform,
        &work->localTransform,
        &work->localTransform
    );

    RenderBattleEntityAttachment(
        &g_battleEntitySlots[path->actorSlotIndex],
        &work->localTransform
    );

    goto path_done;

path_finished:
    g_battleEntitySlots[path->actorSlotIndex].stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_HIDE_ATTACHMENT;
    g_battleEntitySlots[path->actorSlotIndex].stateFlags.fields.flags |=
        GetBattleAttachmentFlightTask(taskHeader)->savedHideAttachmentFlag;

path_done:
    quad = (BattleGouraudQuad *)g_battleFramePackets.cursor;

    work->rotationAngle = pathPointIndex;
    work->nextSampleIndex = nextPointIndex;

    work->baseAxis.vz = -ONE;
    work->axisSeed.vx = -ONE;

    work->edgeColor = BATTLE_ATTACHMENT_PATH_EDGE_COLOR;
    work->centerColor = BATTLE_ATTACHMENT_PATH_CENTER_COLOR;

    nextPointIndex = pathPointIndex - BATTLE_ATTACHMENT_PATH_TRAIL_LENGTH;

    work->baseAxis.vx = 0;
    work->baseAxis.vy = 0;
    work->axisSeed.vy = 0;
    work->axisSeed.vz = 0;

    work->ribbonHalfWidth = BATTLE_ATTACHMENT_PATH_TRAIL_HALF_WIDTH;

    secondQuad = quad + 1;

    if (nextPointIndex < 0) {
        nextPointIndex = 0;
    }

    trailIndex = pathPointIndex;

    if (trailIndex >= nextPointIndex) {
        do {
            work->previousVertices[0] = work->vertices[0];
            work->previousSxy[0] = work->currentSxy[0];

            work->previousVertices[1] = work->vertices[1];
            work->previousSxy[1] = work->currentSxy[1];

            work->previousVertices[2] = work->vertices[2];
            work->previousSxy[2] = work->currentSxy[2];

            work->previousEdgeColor = work->edgeColor;
            work->previousCenterColor = work->centerColor;

            work->edgeColor += BATTLE_ATTACHMENT_PATH_EDGE_COLOR_STEP;
            work->centerColor += BATTLE_ATTACHMENT_PATH_CENTER_COLOR_STEP;

            if (trailIndex < BATTLE_ATTACHMENT_PATH_POINT_COUNT) {
                work->tangent.vy = 0;

                if (trailIndex - 1 >= 0) {
                    work->tangent.vx =
                        path->pathPoints[trailIndex].vx -
                        path->pathPoints[trailIndex - 1].vx;

                    work->tangent.vz =
                        path->pathPoints[trailIndex].vz -
                        path->pathPoints[trailIndex - 1].vz;
                } else {
                    work->tangent.vx =
                        path->pathPoints[trailIndex + 1].vx -
                        path->pathPoints[trailIndex].vx;

                    work->tangent.vz =
                        path->pathPoints[trailIndex + 1].vz -
                        path->pathPoints[trailIndex].vz;
                }

                VectorNormal(&work->tangent, &work->tangent);

                work->rotationAngle = CalculateBattleRotationAxisAndAngle(
                    &work->baseAxis,
                    &work->tangent,
                    &work->axis
                );

                BuildBattleAxisAngleRotationMatrix(
                    work->rotationAngle,
                    &work->localTransform,
                    &work->axis
                );

                ApplyMatrixLV(
                    &work->localTransform,
                    &work->axisSeed,
                    &work->axis
                );

                work->vertices[0] = path->pathPoints[trailIndex];

                work->vertices[1].vx =
                    work->vertices[0].vx +
                    ((work->ribbonHalfWidth * work->axis.vx) >> BATTLE_SPRITE_FIXED_SHIFT);
                work->vertices[1].vy = 0;
                work->vertices[1].vz =
                    work->vertices[0].vz +
                    ((work->ribbonHalfWidth * work->axis.vz) >> BATTLE_SPRITE_FIXED_SHIFT);

                work->vertices[2].vx =
                    work->vertices[0].vx +
                    ((-work->ribbonHalfWidth * work->axis.vx) >> BATTLE_SPRITE_FIXED_SHIFT);
                work->vertices[2].vy = 0;
                work->vertices[2].vz =
                    work->vertices[0].vz +
                    ((-work->ribbonHalfWidth * work->axis.vz) >> BATTLE_SPRITE_FIXED_SHIFT);

                SetRotMatrix(&work->viewTransform);
                SetTransMatrix(&work->viewTransform);

                gte_ldv3(
                    &work->vertices[0],
                    &work->vertices[1],
                    &work->vertices[2]
                );

                gte_rtpt();

                gte_stsxy3(
                    &work->currentSxy[0],
                    &work->currentSxy[1],
                    &work->currentSxy[2]
                );

                gte_avsz3();
                gte_stotz(&work->otz);

                if (trailIndex != pathPointIndex && trailIndex != BATTLE_ATTACHMENT_PATH_LAST_SAMPLE) {
                    secondQuad->tag = quad->tag = BATTLE_ATTACHMENT_PATH_QUAD_TAG;

                    quad->rgb0 =
                        secondQuad->rgb1 = work->centerColor;

                    quad->rgb1 =
                        secondQuad->rgb0 = work->edgeColor;

                    quad->rgb2 =
                        secondQuad->rgb3 = work->previousCenterColor;

                    quad->rgb3 =
                        secondQuad->rgb2 = work->previousEdgeColor;

                    quad->xy0 =
                        secondQuad->xy1 = work->currentSxy[0];

                    quad->xy2 =
                        secondQuad->xy3 = work->previousSxy[0];

                    quad->xy1 = work->currentSxy[1];
                    quad->xy3 = work->previousSxy[1];

                    secondQuad->xy0 = work->currentSxy[2];
                    secondQuad->xy2 = work->previousSxy[2];

                    {
                        s32 depth = work->otz;
                        BattleGfx *gfx =
                            g_battleFramePackets.graphics;

                        setaddr(
                            quad,
                            getaddr(&gfx->ot[depth >> BATTLE_ATTACHMENT_PATH_OT_SHIFT])
                        );

                        setaddr(
                            &gfx->ot[work->otz >> BATTLE_ATTACHMENT_PATH_OT_SHIFT],
                            quad
                        );

                        addPrim(
                            &gfx->ot[work->otz >> BATTLE_ATTACHMENT_PATH_OT_SHIFT],
                            secondQuad
                        );
                    }

                    quad += 2;
                    secondQuad += 2;
                }
            }

            trailIndex--;
        } while (trailIndex >= nextPointIndex);
    }

    g_battleFramePackets.cursor = (u8 *)secondQuad;

    ReleaseBattleScratchpad(sizeof(BattleAttachmentFlightWork));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    nextAge = GetBattleAttachmentFlightTask(taskHeader)->frameIndex + 1;
    completionStatus = nextAge > BATTLE_ATTACHMENT_PATH_LAST_AGE;
    completionStatus *= BATTLE_TASK_FINISHED;

    GetBattleAttachmentFlightTask(taskHeader)->pathPointIndex = work->nextSampleIndex;
    GetBattleAttachmentFlightTask(taskHeader)->frameIndex = nextAge;

    return completionStatus;
}

s32 UpdateBattleAttachmentAttack(BattleTaskHeader *taskHeader) {
    BattleAttachmentAttackTask *task = (BattleAttachmentAttackTask *)taskHeader;
    BattleAttachmentFlight *flight;
    BattleAttachmentFlightTask *flightTask;
    BattleSpriteParticleTask *particle;
    VECTOR toActorDirection;
    s32 particleIndex;
    s32 speed;

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    if (task->frameIndex == 0) {
        flight = &g_battleModelEffectTaskStorage.attachment.flight;
        flight->targetSlotIndex = g_battleActionTargetSlotIndex;
        flight->actorSlotIndex = g_battleActionActorSlotIndex;
        GetBattleEntityAnchorMidpoint(&g_battleEntitySlots[flight->targetSlotIndex], &flight->targetMidpoint);
        CalculateBattleModelPointWorldPosition(&g_battleEntitySlots[flight->actorSlotIndex],
                                               BATTLE_ATTACHMENT_ATTACK_MODEL_POINT, 0, &flight->actorAnchor);
        flight->actorAnchor.vy -= BATTLE_ATTACHMENT_LAUNCH_HEIGHT;

        flightTask = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleAttachmentFlight);
        flightTask->frameIndex = 0;
        flightTask->savedHideAttachmentFlag =
            g_battleEntitySlots[flight->actorSlotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDE_ATTACHMENT;
        flightTask->pathPointIndex = 0;
        flightTask->pathPointStep = BATTLE_ATTACHMENT_PATH_STEP;

        toActorDirection.vx = flight->actorAnchor.vx - flight->targetMidpoint.vx;
        toActorDirection.vy = flight->actorAnchor.vy - flight->targetMidpoint.vy;
        toActorDirection.vz = flight->actorAnchor.vz - flight->targetMidpoint.vz;
        VectorNormal(&toActorDirection, &toActorDirection);

        for (particleIndex = 0; particleIndex < BATTLE_ATTACHMENT_PARTICLE_COUNT; particleIndex++) {
            particle = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleParticlePathSprite);
            particle->age = 0;
            particle->position = flight->actorAnchor;
            speed = rand() % BATTLE_ATTACHMENT_PARTICLE_SPEED_RANGE + BATTLE_ATTACHMENT_PARTICLE_SPEED_MIN;
            particle->velocity.vx = ((speed * toActorDirection.vx) >> BATTLE_SPRITE_FIXED_SHIFT) +
                                    rand() % BATTLE_ATTACHMENT_PARTICLE_SPEED_RANGE;
            particle->velocity.vy = ((speed * toActorDirection.vy) >> BATTLE_SPRITE_FIXED_SHIFT) +
                                    rand() % BATTLE_ATTACHMENT_PARTICLE_SPEED_RANGE;
            particle->velocity.vz = ((speed * toActorDirection.vz) >> BATTLE_SPRITE_FIXED_SHIFT) +
                                    rand() % BATTLE_ATTACHMENT_PARTICLE_SPEED_RANGE;
            particle->scale = rand() % BATTLE_ATTACHMENT_PARTICLE_SCALE_RANGE + BATTLE_ATTACHMENT_PARTICLE_SCALE_MIN;
        }
    }

    if (task->frameIndex == BATTLE_ATTACHMENT_IMPACT_FRAME) {
        flight = &g_battleModelEffectTaskStorage.attachment.flight;
        SpawnDefaultBattleSpriteAnimAtEntityMidpoint(&g_battleEntitySlots[flight->targetSlotIndex], BATTLE_ATTACHMENT_IMPACT_SPRITE);
        QueueBattleEntitySoundEffectAtPosition(&g_battleEntitySlots[flight->actorSlotIndex],
                                               BATTLE_ATTACHMENT_IMPACT_SOUND, BATTLE_SFX_NO_KEY_ON_MASK, &flight->targetMidpoint);
        if (GetCurrentBattleTargetCriticalHitFlag()) {
            SpawnDefaultBattleSpriteAnimAtEntityMidpoint(&g_battleEntitySlots[flight->targetSlotIndex], BATTLE_ATTACHMENT_CRITICAL_SPRITE);
            QueueBattleEntitySoundEffectAtPosition(&g_battleEntitySlots[flight->actorSlotIndex],
                                                   BATTLE_ATTACHMENT_CRITICAL_SOUND, BATTLE_SFX_NO_KEY_ON_MASK, &flight->targetMidpoint);
        }
        ApplyCurrentBattleTargetEffectResultAndAdvance();
    }

    return ++task->frameIndex > BATTLE_ATTACHMENT_ATTACK_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    s16 meshVariant;
    SVECTOR position;
    s16 rotationY;
    s16 rotationZ;
    s16 scale;
    u8 pad1E[6];
} BattleFadingMeshTask;

s32 RenderAndUpdateBattleFadingMesh(BattleTaskHeader *taskHeader) {
    BattleFadingMeshTask *task;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;
    BattleEffectPrim *primitive;
    s32 frameIndex;

    task = (BattleFadingMeshTask *)taskHeader;
    rotation.vx = 0;
    rotation.vy = task->rotationY;
    rotation.vz = task->rotationZ;
    RotMatrix(&rotation, &transform);

    transform.t[0] = task->position.vx;
    transform.t[1] = task->position.vy;
    transform.t[2] = task->position.vz;
    scale.vx = scale.vy = scale.vz = task->scale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(task->meshVariant + BATTLE_FADE_MESH_FIRST_INDEX);
    primitive->farColor.packed = 0;
    primitive->flags = BATTLE_MESH_BLEND | BATTLE_MESH_DOUBLE_SIDED;

    frameIndex = task->frameIndex;
    if (frameIndex < BATTLE_FADE_MESH_FADE_IN_FRAMES) {
        primitive->depthCue = ONE - frameIndex * (ONE / BATTLE_FADE_MESH_FADE_IN_FRAMES);
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    } else if (frameIndex >= BATTLE_FADE_MESH_FADE_OUT_START) {
        primitive->depthCue = (frameIndex - BATTLE_FADE_MESH_FADE_OUT_START) * (ONE / BATTLE_FADE_MESH_FADE_OUT_FRAMES);
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(
        primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    return ++task->frameIndex > BATTLE_FADE_MESH_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

static inline s32 GetBattleMeshSpriteScale(const BattleSpriteEffectParams *parameters) {
    return (parameters->scaleAndMirror << BATTLE_SPRITE_SCALE_SHIFT) & BATTLE_MESH_SPRITE_SCALE_MASK;
}

/* Like the sprite start callbacks, both mesh spawners require one free task slot while their request is live. */
s32 SpawnBattleFadingMesh(BattleTaskHeader *taskHeader) {
    BattleSpritePositionTask *request = GetBattleSpritePositionTask(taskHeader);
    BattleFadingMeshTask *task;
    SVECTOR *soundPosition;
    BattleSpritePackedParameters parameters;
    BattleEffectSlot *source;
    BattleSpriteEffectHeader *effect;
    u32 fixedScale;

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    source = request->source;
    if (source != NULL) {
        parameters.packedValue = request->parameters.packedValue;
        effect = request->effect;
        task = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleFadingMesh);
        task->frameIndex = 0;
        task->meshVariant = effect->data[BATTLE_FADE_MESH_VARIANT_BYTE];
        task->position = request->position;
        task->rotationY = source->rotation.vy;
        task->rotationZ = rand() % BATTLE_MESH_SPRITE_FULL_TURN;
        fixedScale = GetBattleMeshSpriteScale(&parameters.fields);
        task->scale = fixedScale * BATTLE_FADE_MESH_SCALE_NUMERATOR / BATTLE_FADE_MESH_SCALE_DENOMINATOR;
        soundPosition = &GetBattleSpritePositionTask(taskHeader)->position;
        QueueBattleSharedSoundEffectAtPosition(BATTLE_FADE_MESH_SOUND_EFFECT, BATTLE_FADE_MESH_KEY_ON_MASK, soundPosition);
    }

    return BATTLE_TASK_FINISHED;
}

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    u16 reserved0E;
    SVECTOR position;
    s16 rotationY;
    s16 rotationZ;
    s16 scaleXY;
    u16 reserved1E;
    s16 scaleZ;
    u16 reserved22;
} BattleMeshAndGroundSpriteTask;

static inline BattleMeshAndGroundSpriteTask *GetBattleMeshAndGroundSpriteTask(BattleTaskHeader *taskHeader) {
    return (BattleMeshAndGroundSpriteTask *)taskHeader;
}

s32 RenderAndUpdateBattleMeshAndGroundSprite(BattleTaskHeader *taskHeader) {
    BattleMeshAndGroundSpriteTask *task;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scaleAndOffset;
    BattleEffectPrim *mesh;
    BattleSpritePrim *sprite;
    s32 result;
    s16 nextFrame;
    u32 *farColor;

    task = GetBattleMeshAndGroundSpriteTask(taskHeader);
    scaleAndOffset.vx = scaleAndOffset.vy = task->scaleXY;
    scaleAndOffset.vz = task->scaleZ;

    if (task->frameIndex <= 0) {
        rotation.vx = 0;
        rotation.vy = task->rotationY;
        rotation.vz = task->rotationZ;
        RotMatrix(&rotation, &transform);

        transform.t[0] = task->position.vx;
        transform.t[1] = task->position.vy;
        transform.t[2] = task->position.vz;
        ScaleMatrix(&transform, &scaleAndOffset);

        scaleAndOffset.vx = 0;
        scaleAndOffset.vy = 0;
        scaleAndOffset.vz = -ONE;
        ApplyMatrixLV(&transform, &scaleAndOffset, &scaleAndOffset);
        CompMatrix(&g_battleCameraMatrix, &transform, &transform);
        SetRotMatrix(&transform);
        SetTransMatrix(&transform);

        mesh = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
        mesh->mesh = GetBattleEffectMeshData(BATTLE_GROUND_EFFECT_MESH_INDEX);
        farColor = &mesh->farColor.packed;
        *farColor = 0;
        mesh->depthCue = task->frameIndex * BATTLE_GROUND_EFFECT_DEPTH_CUE_STEP;
        mesh->flags = BATTLE_MESH_BLEND | BATTLE_MESH_DOUBLE_SIDED | BATTLE_MESH_DEPTH_CUE;

        g_battlePacketCursor = EmitBattleEffectPrimitiveStream(
            mesh, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor
        );
        ReleaseBattleScratchpad(sizeof(BattleEffectPrim));
    }

    rotation.vx = BATTLE_GROUND_EFFECT_ROTATION_X;
    rotation.vy = 0;
    rotation.vz = task->rotationZ;
    RotMatrix(&rotation, &transform);

    transform.t[0] = task->position.vx +
                     ((scaleAndOffset.vx * BATTLE_GROUND_EFFECT_POSITION_SCALE) >> BATTLE_SPRITE_FIXED_SHIFT);
    transform.t[1] = 0;
    transform.t[2] = task->position.vz +
                     ((scaleAndOffset.vz * BATTLE_GROUND_EFFECT_POSITION_SCALE) >> BATTLE_SPRITE_FIXED_SHIFT);
    scaleAndOffset.vx = scaleAndOffset.vy = scaleAndOffset.vz = task->scaleXY + (task->scaleXY >> 1);

    ScaleMatrix(&transform, &scaleAndOffset);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    sprite = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    sprite->anim = GetBattleSpriteAnimationOrDefault(BATTLE_GROUND_EFFECT_SPRITE_INDEX);
    sprite->frame = task->frameIndex;
    sprite->flags = BATTLE_SPRITE_FLAG_UV_INSET;

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        sprite, GetBattleGraphics()->ot, BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    nextFrame = GetBattleMeshAndGroundSpriteTask(taskHeader)->frameIndex + 1;
    result = (nextFrame > BATTLE_GROUND_EFFECT_LAST_FRAME) * BATTLE_TASK_FINISHED;
    GetBattleMeshAndGroundSpriteTask(taskHeader)->frameIndex = nextFrame;
    return result;
}

s32 SpawnBattleMeshAndGroundSprite(BattleTaskHeader *taskHeader) {
    BattleSpritePositionTask *request = GetBattleSpritePositionTask(taskHeader);
    BattleMeshAndGroundSpriteTask *task;
    BattleSpritePackedParameters parameters;
    BattleEffectSlot *source;
    s32 fixedScale;

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    source = request->source;
    if (source != NULL) {
        parameters.packedValue = request->parameters.packedValue;
        task = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleMeshAndGroundSprite);
        task->frameIndex = 0;
        task->position = request->position;
        task->rotationY = source->rotation.vy;
        task->rotationZ = rand() % BATTLE_MESH_SPRITE_FULL_TURN;
        fixedScale = GetBattleMeshSpriteScale(&parameters.fields);
        task->scaleXY = (fixedScale * (BATTLE_GROUND_EFFECT_XY_SCALE_MIN + rand() % BATTLE_GROUND_EFFECT_XY_SCALE_RANGE)) >>
                        BATTLE_SPRITE_FIXED_SHIFT;
        task->scaleZ = BATTLE_GROUND_EFFECT_Z_SCALE_MIN + rand() % BATTLE_GROUND_EFFECT_Z_SCALE_RANGE;
    }

    return BATTLE_TASK_FINISHED;
}

static inline s32 GetBattleSpriteScaleValue(const BattleSpriteEffectParams *parameters) {
    return parameters->scaleAndMirror & BATTLE_SPRITE_SCALE_MASK;
}

s32 RenderAndUpdateBattlePaletteVariantSprite(BattleTaskHeader *taskHeader) {
    BattleSpriteRenderTask *task;
    BattleSpritePrim *spritePrim;
    BattleSpritePackedParameters parameters;
    s32 scaleValue;
    s32 viewOffset;
    s32 fixedScale;
    s32 horizontalScale;
    s32 nextOffset;
    s32 completionResult;

    task = GetBattleSpriteRenderTask(taskHeader);
    parameters.packedValue = task->parameters.packedValue;

    scaleValue = GetBattleSpriteScaleValue(&parameters.fields);

    viewOffset = task->position.pad;
    fixedScale = scaleValue << BATTLE_SPRITE_SCALE_SHIFT;

    if (viewOffset == 0) {
        viewOffset = fixedScale >> BATTLE_SPRITE_DEFAULT_VIEW_OFFSET_SHIFT;
    }

    SetupBattleEffectSpriteTransform(&task->position, (s16)fixedScale, -viewOffset);

    spritePrim = AllocateBattleScratchpad(sizeof(BattleSpritePrim));

    spritePrim->anim = GetBattleSpriteAnimationOrDefault(BATTLE_PALETTE_VARIANT_ANIMATION);
    spritePrim->frame = task->frameIndex;
    spritePrim->angle = parameters.fields.rotation << BATTLE_SPRITE_ROTATION_SHIFT;

    if (parameters.fields.scaleAndMirror & BATTLE_SPRITE_MIRROR_X) {
        horizontalScale = -ONE;
    } else {
        horizontalScale = ONE;
    }

    spritePrim->scale.vy = ONE;
    spritePrim->scale.vx = horizontalScale;
    spritePrim->flags = BATTLE_SPRITE_FLAG_ROTATE | BATTLE_SPRITE_FLAG_SCALE;

    spritePrim->clutRow[0] = BATTLE_PALETTE_VARIANT_CLUT_ROW;
    spritePrim->flags |= BATTLE_SPRITE_FLAG_KEEP_CLUT0;

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        spritePrim,
        GetBattleGraphics()->ot,
        BATTLE_SPRITE_OT_DEPTH_SHIFT,
        g_battlePacketCursor
    );

    nextOffset =
        (s32)((u32)spritePrim->nextOffset << BATTLE_SPRITE_NEXT_OFFSET_SHIFT);

    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    completionResult = nextOffset >> BATTLE_SPRITE_END_FLAG_SHIFT;
    completionResult &= BATTLE_TASK_FINISHED;

    GetBattleSpriteRenderTask(taskHeader)->frameIndex++;

    return completionResult;
}

s32 RenderAndUpdateBattleSpriteAnimation(BattleTaskHeader *taskHeader) {
    BattleSpriteRenderTask *task;
    BattleSpritePrim *spritePrim;
    u8 *packetCursor;
    BattleSpritePackedParameters parameters;
    s32 scaleValue;
    s32 viewOffset;
    s32 fixedScale;
    s32 horizontalScale;
    s32 clutOverride;
    s32 nextOffset;
    s32 completionResult;

    task = GetBattleSpriteRenderTask(taskHeader);
    parameters.packedValue = task->parameters.packedValue;

    scaleValue = GetBattleSpriteScaleValue(&parameters.fields);

    viewOffset = task->position.pad;
    fixedScale = scaleValue << BATTLE_SPRITE_SCALE_SHIFT;

    if (viewOffset == 0) {
        viewOffset =
            fixedScale >> BATTLE_SPRITE_DEFAULT_VIEW_OFFSET_SHIFT;
    }

    SetupBattleEffectSpriteTransform(
        &task->position,
        (s16)fixedScale,
        -viewOffset
    );

    spritePrim = AllocateBattleScratchpad(sizeof(BattleSpritePrim));

    spritePrim->anim = task->animation;
    spritePrim->frame = task->frameIndex;
    spritePrim->angle =
        parameters.fields.rotation << BATTLE_SPRITE_ROTATION_SHIFT;

    if (parameters.fields.scaleAndMirror & BATTLE_SPRITE_MIRROR_X) {
        horizontalScale = -ONE;
    } else {
        horizontalScale = ONE;
    }

    spritePrim->scale.vy = ONE;
    spritePrim->scale.vx = horizontalScale;
    spritePrim->flags =
        BATTLE_SPRITE_FLAG_ROTATE | BATTLE_SPRITE_FLAG_SCALE;

    clutOverride = parameters.fields.clutOverride;

    if (clutOverride & BATTLE_SPRITE_CLUT_OVERRIDE_ENABLED) {
        spritePrim->clutRow[0] =
            clutOverride & BATTLE_SPRITE_CLUT_ROW_MASK;

        spritePrim->flags |= BATTLE_SPRITE_FLAG_KEEP_CLUT0;
    }

    packetCursor = RenderBattleSpriteAnimationFrame(
        spritePrim,
        GetBattleGraphics()->ot,
        BATTLE_SPRITE_OT_DEPTH_SHIFT,
        g_battlePacketCursor
    );
    g_battlePacketCursor = packetCursor;

    nextOffset =
        (s32)((u32)spritePrim->nextOffset << BATTLE_SPRITE_NEXT_OFFSET_SHIFT);

    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    completionResult = nextOffset >> BATTLE_SPRITE_END_FLAG_SHIFT;
    completionResult &= BATTLE_TASK_FINISHED;

    GetBattleSpriteRenderTask(taskHeader)->frameIndex++;

    return completionResult;
}


/* The seven producers supply one of the four position modes and require another model-effect task slot. */
s32 PositionAndSpawnBattleSpriteAnimation(BattleTaskHeader *taskHeader) {
    BattleSpritePositionTask *request = GetBattleSpritePositionTask(taskHeader);
    BattleSpritePositionTask *positionRequest;
    BattleSpriteAnimationTask *entityRequest;
    BattleSpritePositionTask *positionedTask;
    BattleEffectSlot *source;
    SVECTOR worldPosition;
    s32 callbackIndex;

    switch (request->mode) {
    case BATTLE_SPRITE_ANIMATION_MODE_ENTITY_MIDPOINT:
        entityRequest = (BattleSpriteAnimationTask *)taskHeader;
        source = entityRequest->source;
        GetBattleEntityAnchorMidpoint(source, &worldPosition);
        worldPosition.pad = (source->effectSizeFactor * BATTLE_STATUS_SPRITE_EXTENT_MULTIPLIER) >>
                            BATTLE_STATUS_SPRITE_EXTENT_SHIFT;
        break;

    case BATTLE_SPRITE_ANIMATION_MODE_WORLD_POSITION:
        source = NULL;
        worldPosition = request->position;
        worldPosition.pad = 0;
        break;

    case BATTLE_SPRITE_ANIMATION_MODE_BONE_POSITION:
        entityRequest = (BattleSpriteAnimationTask *)taskHeader;
        source = entityRequest->source;
        CalculateBattleModelPointWorldPosition(
            source, entityRequest->boneSelector,
            entityRequest->bonePositionFactorAndFlags & BATTLE_SPRITE_BONE_FACTOR_MASK, &worldPosition
        );
        if ((s16)entityRequest->bonePositionFactorAndFlags < 0) {
            worldPosition.vy = 0;
        }
        worldPosition.pad = 0;
        break;

    case BATTLE_SPRITE_ANIMATION_MODE_LOCAL_OFFSET:
        source = request->source;
        ApplyMatrixSV(&source->mtx, &request->position, &worldPosition);
        worldPosition.vx += (s16)source->mtx.t[0];
        worldPosition.vy += (s16)source->mtx.t[1];
        worldPosition.vz += (s16)source->mtx.t[2];
        worldPosition.pad = 0;
        break;
    }

    positionRequest = GetBattleSpritePositionTask(taskHeader);
    callbackIndex = positionRequest->effect->callbackIndex;
    positionedTask = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battlePositionedSpriteCallbacks[callbackIndex]
    );
    positionedTask->frame = 0;
    positionedTask->position = worldPosition;
    positionedTask->source = source;
    positionedTask->parameters.packedValue = positionRequest->parameters.packedValue;
    positionedTask->effect = positionRequest->effect;
    return BATTLE_TASK_FINISHED;
}

void SpawnBattleSpriteAnimAtLocalOffset(
    BattleEffectSlot *source,
    const SVECTOR *localOffset,
    const BattleSpritePackedParameters *parameters
) {
    BattleSpriteEffectHeader *effect;
    BattleSpritePositionTask *task;
    u32 packedValue;
    s32 callbackIndex;

    effect = g_battleSpriteEffects[parameters->fields.spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_LOCAL_OFFSET;
    task->position = *localOffset;
    task->source = source;
    packedValue = parameters->packedValue;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

void SpawnBattleSpriteAnimAtBone(
    BattleEffectSlot *source,
    s16 boneSelector,
    s16 bonePositionFactorAndFlags,
    const BattleSpritePackedParameters *parameters
) {
    BattleSpriteEffectHeader *effect;
    BattleSpriteAnimationTask *task;
    u32 packedValue;
    s32 callbackIndex;

    effect = g_battleSpriteEffects[parameters->fields.spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_BONE_POSITION;
    task->source = source;
    task->boneSelector = boneSelector;
    task->bonePositionFactorAndFlags = bonePositionFactorAndFlags;
    packedValue = parameters->packedValue;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

void SpawnBattleSpriteAnimAtPosition(
    const SVECTOR *worldPosition,
    const BattleSpritePackedParameters *parameters
) {
    BattleSpriteEffectHeader *effect;
    BattleSpritePositionTask *task;
    u32 packedValue;
    s32 callbackIndex;

    effect = g_battleSpriteEffects[parameters->fields.spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_WORLD_POSITION;
    task->position = *worldPosition;
    packedValue = parameters->packedValue;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

void SpawnBattleSpriteAnimAtEntityMidpoint(
    BattleEffectSlot *source,
    const BattleSpritePackedParameters *parameters
) {
    BattleSpriteEffectHeader *effect;
    BattleSpriteAnimationTask *task;
    u32 packedValue;
    s32 callbackIndex;

    effect = g_battleSpriteEffects[parameters->fields.spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_ENTITY_MIDPOINT;
    task->source = source;
    packedValue = parameters->packedValue;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

static inline void SetBattleSpriteEffectId(BattleSpriteEffectParams *parameters, s32 spriteEffectId) {
    parameters->spriteEffectId = spriteEffectId;
}

void SpawnScaledBattleSpriteAnimAtBone(
    BattleEffectSlot *source,
    s16 boneSelector,
    s16 bonePositionFactorAndFlags,
    u32 fixedScale,
    s32 spriteEffectId
) {
    BattleSpriteEffectHeader *effect;
    BattleSpriteAnimationTask *task;
    BattleSpritePackedParameters parameters;
    s32 callbackIndex;
    u32 packedValue;

    SetBattleSpriteEffectId(&parameters.fields, spriteEffectId);
    parameters.fields.rotation = 0;
    parameters.fields.scaleAndMirror = fixedScale >> BATTLE_SPRITE_SCALE_SHIFT;
    parameters.fields.clutOverride = 0;
    effect = g_battleSpriteEffects[spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->source = source;
    packedValue = parameters.packedValue;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_BONE_POSITION;
    task->boneSelector = boneSelector;
    task->bonePositionFactorAndFlags = bonePositionFactorAndFlags;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

void SpawnScaledBattleSpriteAnimAtPosition(
    const SVECTOR *worldPosition,
    u32 fixedScale,
    s32 spriteEffectId
) {
    BattleSpriteEffectHeader *effect;
    BattleSpritePositionTask *task;
    BattleSpritePackedParameters parameters;
    s32 callbackIndex;
    u32 packedValue;

    SetBattleSpriteEffectId(&parameters.fields, spriteEffectId);
    parameters.fields.rotation = 0;
    parameters.fields.scaleAndMirror = fixedScale >> BATTLE_SPRITE_SCALE_SHIFT;
    parameters.fields.clutOverride = 0;
    effect = g_battleSpriteEffects[spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_WORLD_POSITION;
    packedValue = parameters.packedValue;
    task->position = *worldPosition;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

void SpawnDefaultBattleSpriteAnimAtEntityMidpoint(BattleEffectSlot *source, s32 spriteEffectId) {
    BattleSpriteEffectHeader *effect;
    BattleSpriteAnimationTask *task;
    BattleSpritePackedParameters parameters;
    s32 callbackIndex;
    u32 packedValue;

    SetBattleSpriteEffectId(&parameters.fields, spriteEffectId);
    parameters.fields.rotation = 0;
    parameters.fields.scaleAndMirror = ONE >> BATTLE_SPRITE_SCALE_SHIFT;
    parameters.fields.clutOverride = 0;
    effect = g_battleSpriteEffects[spriteEffectId];
    callbackIndex = effect->callbackIndex;
    task = AllocateAndAppendBattleTask(
        &g_battleModelEffectTaskPool, g_battleSpriteEffectStartCallbacks[callbackIndex]
    );

    task->frame = 0;
    task->source = source;
    packedValue = parameters.packedValue;
    task->mode = BATTLE_SPRITE_ANIMATION_MODE_ENTITY_MIDPOINT;
    task->effect = effect;
    task->parameters.packedValue = packedValue;
}

BattleSpriteAnim *GetBattleSpriteAnimationOrDefault(s32 spriteEffectId) {
    BattleSpriteEffectHeader *effect = g_battleSpriteEffects[spriteEffectId];

    if (effect->callbackIndex == BATTLE_SPRITE_EFFECT_STANDARD_CALLBACK_INDEX) {
        return (BattleSpriteAnim *)effect;
    }

    return (BattleSpriteAnim *)g_battleSpriteEffects[BATTLE_SPRITE_EFFECT_DEFAULT_ID];
}

s32 RenderAndUpdateBattleStatusSpriteAnimation(BattleEffectSlot *battleEntity, s32 statusAnimationSlot, s32 currentFrame, BattleSpriteAnim *spriteAnimation) {
    SVECTOR spritePosition;
    BattleStatusSpritePlacement *spritePlacement;
    MATRIX *transformMatrix;
    BattleSpritePrim *spritePrimitive;
    s32 modelExtentOffset;

    CalculateBattleModelPointWorldPosition(
        battleEntity,
        BATTLE_STATUS_SPRITE_TOP_ANCHOR,
        BATTLE_STATUS_SPRITE_POSITION_ARG,
        &spritePosition
    );

    modelExtentOffset =
        (battleEntity->effectSizeFactor * BATTLE_STATUS_SPRITE_EXTENT_MULTIPLIER) >>
        BATTLE_STATUS_SPRITE_EXTENT_SHIFT;

    spritePosition.pad = modelExtentOffset;

    spritePlacement = &g_battleStatusSpritePlacements[statusAnimationSlot];

    transformMatrix = SetupBattleEffectSpriteTransform(
        &spritePosition,
        spritePlacement->scale,
        -(s16)modelExtentOffset
    );

    transformMatrix->t[0] += spritePlacement->xOffset;
    transformMatrix->t[1] += spritePlacement->yOffset;

    SetTransMatrix(transformMatrix);

    spritePrimitive = AllocateBattleScratchpad(sizeof(BattleSpritePrim));

    spritePrimitive->anim = spriteAnimation;
    spritePrimitive->frame = currentFrame;
    spritePrimitive->flags = BATTLE_SPRITE_FLAG_UV_INSET;

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        spritePrimitive,
        GetBattleGraphics()->ot,
        BATTLE_SPRITE_OT_DEPTH_SHIFT,
        g_battlePacketCursor
    );

    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return currentFrame;
    }

    if ((s16)spritePrimitive->nextOffset < 0) {
        return 0;
    }

    return currentFrame + 1;
}

s32 UpdateBattleModelStatusSprite(BattleEffectSlot *slot, s32 modelFlagIndex, s32 currentFrame) {
    BattleSpriteAnim *animation;
    s32 statusAnimationSlot;
    s32 rendererIndex;
    s32 nextFrame;

    switch (modelFlagIndex) {
    case BATTLE_MODEL_STATUS_INDEX_POISON:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_POISON;
        break;
    case BATTLE_MODEL_STATUS_INDEX_DARKNESS:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_DARKNESS;
        break;
    case BATTLE_MODEL_STATUS_INDEX_SILENCE:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_SILENCE;
        break;
    case BATTLE_MODEL_STATUS_INDEX_BERSERK:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_BERSERK;
        break;
    case BATTLE_MODEL_STATUS_INDEX_SLEEP:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_SLEEP;
        break;
    default:
        statusAnimationSlot = BATTLE_STATUS_SPRITE_NONE;
        break;
    }

    animation = g_battleStatusSpriteAnimations[statusAnimationSlot];
    rendererIndex = animation->header.callbackIndex;
    nextFrame = rendererIndex;
    if (rendererIndex >= 0) {
        nextFrame = g_battleStatusSpriteRenderers[rendererIndex](slot, statusAnimationSlot, currentFrame, animation);
    }
    return nextFrame;
}

MATRIX *SetupBattleEffectSpriteTransform(SVECTOR *spritePosition, s32 spriteScale, s32 viewOffset) {
    VECTOR viewDirection;
    s32 gteFlags;

    g_battleEffectSpriteTransformMatrix.m[2][2] = spriteScale;
    g_battleEffectSpriteTransformMatrix.m[1][1] = spriteScale;
    g_battleEffectSpriteTransformMatrix.m[0][0] = spriteScale;

    SetRotMatrix(&g_battleCameraMatrix);
    SetTransMatrix(&g_battleCameraMatrix);

    RotTrans(spritePosition, (VECTOR *)g_battleEffectSpriteTransformMatrix.t, &gteFlags);
    VectorNormal((VECTOR *)g_battleEffectSpriteTransformMatrix.t, &viewDirection);

    g_battleEffectSpriteTransformMatrix.t[0] += (viewDirection.vx * viewOffset) >> BATTLE_SPRITE_FIXED_SHIFT;
    g_battleEffectSpriteTransformMatrix.t[1] += (viewDirection.vy * viewOffset) >> BATTLE_SPRITE_FIXED_SHIFT;
    g_battleEffectSpriteTransformMatrix.t[2] += (viewDirection.vz * viewOffset) >> BATTLE_SPRITE_FIXED_SHIFT;

    SetRotMatrix(&g_battleEffectSpriteTransformMatrix);
    SetTransMatrix(&g_battleEffectSpriteTransformMatrix);

    return &g_battleEffectSpriteTransformMatrix;
}

/* The first projected sprite sets the ordering-table index for the entire frame. */
static u8 *EmitBattleSpriteFrameQuads(BattleSpritePrim *primitive, u32 *orderingTable, s32 depthShiftOrIndex, u8 *packetCursor) {
    POLY_FT4 *packet = (POLY_FT4 *)packetCursor;
    POLY_FT4 *nextPacket;
    BattleSprite *sprite = primitive->frameCursor.sprites;
    s32 spriteCount = primitive->spriteCount;
    s32 spriteIndex;
    s32 spriteFlags;
    s32 rotationOrScale;
    s32 width;
    s32 height;
    s32 rightU;
    s32 bottomV;
    u32 scaledChannel;
    DR_MODE *drawMode;

    for (spriteIndex = 0; spriteIndex < spriteCount; spriteIndex++, sprite++) {
        primitive->m.m[2][1] = 0;
        primitive->m.m[2][0] = 0;
        primitive->m.m[1][2] = 0;
        primitive->m.m[1][0] = 0;
        primitive->m.m[0][2] = 0;
        primitive->m.m[0][1] = 0;
        primitive->m.m[2][2] = ONE;
        spriteFlags = sprite->flags;
        if (spriteFlags & BATTLE_SPRITE_TRANSFORMED) {
            rotationOrScale = sprite->angle;
            if (rotationOrScale == 0) {
                primitive->cos = ONE;
                primitive->sin = 0;
                primitive->lastAngle = 0;
            } else if (rotationOrScale != primitive->lastAngle) {
                primitive->cos = rcos(rotationOrScale);
                primitive->sin = rsin(rotationOrScale);
                primitive->lastAngle = rotationOrScale;
            }
            rotationOrScale = sprite->scaleX;
            primitive->m.m[0][0] = primitive->cos * rotationOrScale >> BATTLE_SPRITE_FIXED_SHIFT;
            primitive->m.m[1][0] = primitive->sin * rotationOrScale >> BATTLE_SPRITE_FIXED_SHIFT;
            rotationOrScale = sprite->scaleY;
            primitive->m.m[0][1] = -primitive->sin * rotationOrScale >> BATTLE_SPRITE_FIXED_SHIFT;
            primitive->m.m[1][1] = primitive->cos * rotationOrScale >> BATTLE_SPRITE_FIXED_SHIFT;
        } else {
            primitive->m.m[1][1] = ONE;
            primitive->m.m[0][0] = ONE;
        }
        width = sprite->sizeShadeAndCode.fields.width;
        height = sprite->sizeShadeAndCode.fields.height;
        primitive->corners[2].vx = -(width * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->corners[0].vx = -(width * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->corners[3].vx = width * BATTLE_SPRITE_HALF_PIXEL_UNITS;
        primitive->corners[1].vx = width * BATTLE_SPRITE_HALF_PIXEL_UNITS;
        primitive->corners[1].vy = -(height * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->corners[0].vy = -(height * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->corners[3].vy = height * BATTLE_SPRITE_HALF_PIXEL_UNITS;
        primitive->corners[2].vy = height * BATTLE_SPRITE_HALF_PIXEL_UNITS;
        primitive->m.t[0] = (sprite->x * BATTLE_SPRITE_PIXEL_UNITS) + (width * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->m.t[1] = (sprite->y * BATTLE_SPRITE_PIXEL_UNITS) + (height * BATTLE_SPRITE_HALF_PIXEL_UNITS);
        primitive->m.t[2] = 0;
        gte_SetRotMatrix(&primitive->mtx);
        gte_ldclmv(&primitive->m.m[0][0]);
        gte_rtir();
        setlen(packet, BATTLE_SPRITE_TEXTURED_QUAD_WORDS);
        ((BattleSpriteQuadPacket *)packet)->words.colorCode = sprite->sizeShadeAndCode.packed;
        ((BattleSpriteQuadPacket *)packet)->words.uvClut = sprite->texture.packed;
        gte_stclmv(&primitive->m.m[0][0]);
        gte_ldclmv(&primitive->m.m[0][1]);
        gte_rtir();
        packet->r0 = packet->b0 = packet->g0;
        scaledChannel = packet->r0 * primitive->colour.channels.r;
        packet->r0 = scaledChannel >> BATTLE_SPRITE_SHADE_SHIFT;
        gte_stclmv(&primitive->m.m[0][1]);
        gte_ldclmv(&primitive->m.m[0][2]);
        gte_rtir();
        packet->u2 = sprite->texture.fields.u;
        scaledChannel = packet->g0 * primitive->colour.channels.g;
        packet->g0 = scaledChannel >> BATTLE_SPRITE_SHADE_SHIFT;
        gte_stclmv(&primitive->m.m[0][2]);
        gte_SetTransMatrix(&primitive->mtx);
        gte_ldlv0(primitive->m.t);
        gte_rt();
        packet->v1 = sprite->texture.fields.v;
        scaledChannel = packet->b0 * primitive->colour.channels.b;
        packet->b0 = scaledChannel >> BATTLE_SPRITE_SHADE_SHIFT;
        gte_stlvnl(primitive->m.t);
        gte_SetRotMatrix(&primitive->m);
        gte_SetTransMatrix(&primitive->m);
        gte_ldv3(&primitive->corners[0], &primitive->corners[1], &primitive->corners[2]);
        gte_rtpt();
        rightU = sprite->texture.fields.u + width - primitive->uvInset;
        if (rightU > BATTLE_SPRITE_UV_MAX) {
            rightU = BATTLE_SPRITE_UV_MAX;
        }
        packet->u3 = rightU;
        packet->u1 = rightU;
        packet->clut += getClut(0, primitive->clutRow[(u16)spriteFlags >> BATTLE_SPRITE_CLUT_ROW_SHIFT]);
        gte_stflg(&primitive->gteFlag);
        if (!(primitive->gteFlag & BATTLE_SPRITE_GTE_OUT_OF_RANGE)) {
            packet->tpage = spriteFlags & BATTLE_SPRITE_TPAGE_MASK;
            gte_stsxy3(&packet->x0, &packet->x1, &packet->x2);
            gte_ldv0(&primitive->corners[3]);
            gte_rtps();
            bottomV = sprite->texture.fields.v + height - primitive->uvInset;
            if (bottomV > BATTLE_SPRITE_UV_MAX) {
                bottomV = BATTLE_SPRITE_UV_MAX;
            }
            packet->v3 = bottomV;
            packet->v2 = bottomV;
            gte_stsxy(&packet->x3);
            if (primitive->otz >= 0) {
                addPrim(&orderingTable[depthShiftOrIndex], packet);
                packet++;
            } else {
                gte_avsz4();
                gte_stotz(&primitive->otz);
                depthShiftOrIndex = primitive->otz >> depthShiftOrIndex;
                if (primitive->flags & BATTLE_SPRITE_FLAG_ADDITIVE) {
                    nextPacket = packet + 1;
                    setlen(nextPacket, BATTLE_SPRITE_DRAW_MODE_WORDS);
                    drawMode = (DR_MODE *)nextPacket;
                    nextPacket = (POLY_FT4 *)(drawMode + 1);
                    drawMode->code[0] = BATTLE_SPRITE_ADDITIVE_MODE;
                    addPrim(&orderingTable[depthShiftOrIndex], drawMode);
                    addPrim(&orderingTable[depthShiftOrIndex], packet);
                    packet = nextPacket;
                } else {
                    addPrim(&orderingTable[depthShiftOrIndex], packet);
                    packet++;
                }
            }
        }
    }
    return (u8 *)packet;
}

u8 *RenderBattleSpriteAnimationFrame(BattleSpritePrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleSpriteAnim *animation = primitive->anim;
    u16 *frameOffsets = animation->offsets;
    BattleSpriteFrame *frame;

    primitive->frameCount = animation->frameCount;
    frame = GetBattleSpriteAnimationFrame(animation, frameOffsets[primitive->frame]);
    primitive->frameCursor.frame = frame;
    primitive->spriteCount = frame->spriteCount;
    primitive->frameCursor.sprites = primitive->frameCursor.frame->sprites;
    primitive->nextOffset = frameOffsets[primitive->frame + 1];
    if (primitive->spriteCount < 0) {
        primitive->spriteCount &= ~BATTLE_SPRITE_COUNT_FLAG;
        primitive->flags |= BATTLE_SPRITE_FLAG_ADDITIVE;
    }
    primitive->corners[3].vz = 0;
    primitive->corners[2].vz = 0;
    primitive->corners[1].vz = 0;
    primitive->corners[0].vz = 0;
    gte_ReadRotMatrix(&primitive->mtx);
    if (primitive->flags & BATTLE_SPRITE_FLAG_ROTATE) {
        RotMatrixZ(primitive->angle - g_battleCameraRoll, &primitive->mtx);
    } else if (!(primitive->flags & BATTLE_SPRITE_FLAG_NO_ROLL)) {
        RotMatrixZ(-g_battleCameraRoll, &primitive->mtx);
    }
    if (primitive->flags & BATTLE_SPRITE_FLAG_SCALE) {
        primitive->scale.vz = ONE;
        ScaleMatrixL(&primitive->mtx, &primitive->scale);
    }
    if (!(primitive->flags & BATTLE_SPRITE_FLAG_COLOUR)) {
        primitive->colour.packed = BATTLE_SPRITE_COLOUR_DEFAULT;
    }
    if (!(primitive->flags & BATTLE_SPRITE_FLAG_KEEP_CLUT0)) {
        primitive->clutRow[0] = animation->clutRow[0];
    }
    if (!(primitive->flags & BATTLE_SPRITE_FLAG_KEEP_CLUT1)) {
        primitive->clutRow[1] = animation->clutRow[1];
    }
    if (!(primitive->flags & BATTLE_SPRITE_FLAG_KEEP_CLUT2)) {
        primitive->clutRow[2] = animation->clutRow[2];
    }
    if (!(primitive->flags & BATTLE_SPRITE_FLAG_KEEP_CLUT3)) {
        primitive->clutRow[3] = animation->clutRow[3];
    }
    if (primitive->flags & BATTLE_SPRITE_FLAG_UV_INSET) {
        primitive->uvInset = 1;
    } else {
        primitive->uvInset = 0;
    }
    primitive->cos = ONE;
    primitive->lastAngle = 0;
    primitive->sin = 0;
    primitive->otz = -1;
    return EmitBattleSpriteFrameQuads(primitive, orderingTable, depthShift, packetCursor);
}
