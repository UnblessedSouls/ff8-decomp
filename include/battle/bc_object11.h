#ifndef BATTLE_BC_OBJECT11_H
#define BATTLE_BC_OBJECT11_H

#include "psxsdk/libgte.h"
#include "common.h"
#include "psxsdk/libgpu.h"

enum {
    BATTLE_MODEL_COLOR_SEMITRANSPARENT = 0x02,
    BATTLE_MODEL_DEPTH_SHIFT = 4,
    BATTLE_MODEL_CLIP_WIDTH = 320,
    BATTLE_MODEL_CLIP_HEIGHT = 216,
    BATTLE_ALL_MODEL_PARTS_VISIBLE = -1
};

enum { BATTLE_SHADOW_DEPTH_SHIFT = 16 };

struct BattleAnimationObjectRef;

void TransformBattleModelBoneMatrices(struct BattleAnimationObjectRef *object, MATRIX *transform);

/**
 * @file
 * @brief Battle model animation: TIM uploads, posing and OT output.
 */

extern s32 g_battleVramTransferCount;

s32 DidBattleActionMissCurrentTarget(void);
void ProcessBattleVramTransferQueue(void);
void QueueBattleVramImageUpload(RECT *destinationRect, u32 *imageData);
void QueueBattleVramImageReadback(RECT *sourceRect, u32 *destination);
void QueueBattleVramImageCopy(RECT *sourceRect, s16 destinationX, s32 destinationY);

/** @brief Queue @p tim and return the next TIM cursor when the transfer is accepted. */
u8 *QueueBattleVramTimUpload(u8 *tim);

struct EffectMesh;

typedef struct {
    s16 jointGroupCount;
    u16 jointGroups[0];
} BattleModelMeshPart;

typedef struct {
    s16 jointIndex;
    u16 vertexData[0];
} BattleModelJointGroup;

typedef struct {
    s16 vertexCount;
    s16 coordinates[0];
} BattleJointVertexStream;

typedef struct {
    DVECTOR screenPosition;
    u16 depth;
    u16 gteFlagsHigh;
} BattleProjectedMeshVertex;

typedef struct {
    u8 *polygonStream;
    BattleProjectedMeshVertex *vertexBuffer;
    u16 texturedTriangleCount;
    u16 texturedQuadCount;
    u16 coloredTexturedTriangleCount;
    u16 coloredTexturedQuadCount;
    u8 *packetLimit;
    RECT clipRect;
    union {
        u32 packed;
        CVECTOR channels;
    } modelColorCode;
    u32 visibleModelPartsMask;
    s16 colorDepthCue;
    u16 padding;
    union {
        u32 packed;
        CVECTOR channels;
    } fadeOverlayColor;
} BattleModelRenderState;

u8 *RenderBattleModelMeshParts(struct EffectMesh *mesh, BattleModelRenderState *renderState,
                               u32 *orderingTable, s32 depthShift, u8 *packetCursor);

struct BattleEffectSlot;
void UpdateBattleEntityModelBounds(struct BattleEffectSlot *slot);
u8 *RenderBattleEntityShadow(struct BattleEffectSlot *slot, u32 *orderingTable, s32 depthShift, u8 *packetCursor);

void UpdateBattleModelBoneMatrices(struct BattleAnimationObjectRef *object);

union BattleAnimationDecodeState;

s32 DecodeAndAdvanceBattleModelAnimation(struct BattleAnimationObjectRef *modelAnimationObject, union BattleAnimationDecodeState *animationDecodeState);
s32 InitializeBattleModelAnimation(struct BattleAnimationObjectRef *modelAnimationObject, union BattleAnimationDecodeState *animationDecodeState, s16 animationId);

s32 StartBattleEntityModelAnimation(struct BattleEffectSlot *entitySlot, s32 animationId);

s32 GetBattleModelAnimationBaseFrameCount(struct BattleEffectSlot *slot, s32 animationId);
s32 AdvanceBattleEntityModelAnimation(struct BattleEffectSlot *slot);
void ApplyBattleEffectCommandResults(void);
void ApplyCurrentBattleTargetEffectResultAndAdvance(void);
void ApplyCurrentBattleTargetEffectResult(void);
s32 GetBattleEffectLastCommandIndex(void);
s32 GetCurrentBattleTargetCriticalHitFlag(void);
s32 GetCurrentBattleTargetHitAnimationId(void);
s32 HandleBattleCoverOrAllowHitReaction(void);
s32 IsBattleEffectActorAnimationPending(void);
s32 IsAnyBattleEffectTargetAnimationPending(void);
s32 IsBattleEffectActorOrTargetAnimationPending(void);
s32 IsBattleActionEffectPlaybackPending(void);
void BeginBattleCameraSequenceControl(void);
void QueuePendingBattleActionNameMessage(void);
void UpdateBattleEntityBoneMatrices(struct BattleEffectSlot *slot);

#endif /* BATTLE_BC_OBJECT11_H */
