#ifndef BATTLE_BC_OBJECT14_H
#define BATTLE_BC_OBJECT14_H

#include "common.h"
#include "battle.h"
#include "effect.h"
#include "battle/bc_object12.h"
#include "psxsdk/libgte.h"
#include "psxsdk/libgpu.h"

enum { BATTLE_BEZIER_CONTROL_POINT_CAPACITY = 12 };
typedef struct {
    VECTOR weightedControlPoints[BATTLE_BEZIER_CONTROL_POINT_CAPACITY];
    VECTOR scaledTerms[BATTLE_BEZIER_CONTROL_POINT_CAPACITY];
    VECTOR result;
} BattleBezierWorkspace;

void PrepareBattleBezierControlPoints(s32 pointCount, SVECTOR *controlPoints, BattleBezierWorkspace *workspace);
void EvaluateBattleBezierCurve(s32 pointCount, BattleBezierWorkspace *workspace, SVECTOR *position, s32 progress);

enum {
    BATTLE_EYE_TEXTURE_GROUP = 0,
    BATTLE_EYE_TEXTURE_FRAME_OPEN = 0,
    BATTLE_EYE_TEXTURE_FRAME_CLOSED = 1
};

enum {
    BATTLE_MODEL_RESOURCE_COUNT = 11,
    BATTLE_MODEL_ENEMY_SECTION_COUNT = 2,
    BATTLE_MODEL_RESOURCE_FREE = 0,
    BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED = 3
};

enum {
    BATTLE_MODEL_OVERRIDE_STREAM_SIZE = 0x2000,
    BATTLE_ATTACHMENT_OVERRIDE_STREAM_SIZE = 0x1000
};

enum {
    BATTLE_COVER_STEP_DISTANCE = 800,
    BATTLE_ACTION_FLAG_DRAW_STOCK = 0x20000000,
    BATTLE_CAMERA_ANIMATION_ACTION_FLAG = 0x8000
};

enum {
    BATTLE_FRAME_BUFFER_COUNT = 2,
    BATTLE_FRAME_BUFFER_SWAP_MASK = 1
};

enum {
    BATTLE_RENDER_FLAG_DISPLAY_ENABLED = 0x04,
    BATTLE_RENDER_FLAG_VRAM_TRANSFER_PASS = 0x08,
    BATTLE_RENDER_FLAG_EXPANDED_PACKET_BUFFER = 0x80
};

struct BattleEffectSlot;
s32 IsBattleEntityAnimationPending(struct BattleEffectSlot *slot, u32 excludedModelFlags, u32 excludedScriptFlags);

struct BattleCameraAnimationCollection;

typedef union {
    u16 entryOffsets[0];
    u8 bytes[0];
} BattleDynamicTextureTable;

typedef struct {
    u16 unk00;
    u16 soundEffectOffsets[1];
} BattleSoundEffectTable;

typedef struct {
    EffectMesh modelMesh;
    EffectMesh attachmentMesh;
    u8 modelStream[BATTLE_MODEL_OVERRIDE_STREAM_SIZE];
    u8 attachmentStream[BATTLE_ATTACHMENT_OVERRIDE_STREAM_SIZE];
} BattleModelAnimationOverrideBuffer;

extern BattleModelAnimationOverrideBuffer g_battleModelAnimationOverrideStorage[];
extern BattleModelAnimationOverrideBuffer *g_battleModelAnimationOverrideBuffers;

struct BattleModelResource {
    u8 modelId;
    u8 state;
    u16 textureSlotMask;
    u32 skeletonSize;
    union {
        u32 meshAndAuxDataSize;
        u8 *secondaryModelBuffer;
    } storage;
    EffectMesh mesh;
    union {
        struct {
            BattleEntityData *entityData;
            BattleEnemyAiSection *enemyAiSection;
        } fields;
        u8 *sections[BATTLE_MODEL_ENEMY_SECTION_COUNT];
    } enemy;
    u8 sampleBankSlot;
    u8 unk25[3];
    BattleSoundEffectTable *soundEffectTable;
    struct BattleCameraAnimationCollection *cameraAnimationCollection;
    BattleDynamicTextureTable *dynamicTextureTable;
};

extern struct BattleModelResource g_battleModelResources[BATTLE_MODEL_RESOURCE_COUNT];
extern u8 *g_battleModelHeapCursor;
extern u16 g_battleProjectedVertexCapacity;
extern BattleProjectedMeshVertex *g_battleProjectedVertexBuffer;

void StepBattleModelDynamicTexture(struct BattleEffectSlot *slot, s32 entryIndex);
void CopyBattleModelDynamicTextureSprite(struct BattleEffectSlot *slot, s32 entryIndex, s32 spriteIndex);

extern u8 g_battleFrameBufferIndex;
extern DRAWENV g_battleDrawEnvironments[BATTLE_FRAME_BUFFER_COUNT];

s32 CalculateBattleRotationAxisAndAngle(VECTOR *fromDirection, VECTOR *toDirection, VECTOR *rotationAxis);
void BuildBattleAxisAngleRotationMatrix(s32 angle, MATRIX *rotation, const VECTOR *axis);
void GetBattleEntityAnchorMidpoint(struct BattleEffectSlot *slot, SVECTOR *midpoint);
s32 UpdateBattleEntityEffect(struct BattleEffectSlot *slot);
extern s32 g_battleResourceLoadResult;
extern u8 g_battleTargetEffectTaskCount;
s32 IsAnyBattleEntityAnimationPending(u32 excludedModelFlags, u32 excludedScriptFlags);
void InitializeBattleFrameBuffers(void);
void RenderBattleFrame(void);
void StartBattleScreenFlash(s32 fadeInFrames, s32 holdFrames, s32 fadeOutFrames, s32 peakIntensity);

s32 ShouldRequestBattleActionCamera(BattleActionCommand *command, s32 targetMask);
void StartBattleActionCamera(BattleActionCommand *command, u8 cameraRequested);
void StartBattleVictoryCamera(u8 *cameraData);
void RequestUncompressedBattleResourceLoad(s32 resourceIndex, u8 *destination);
void RequestCompressedBattleResourceLoad(s32 resourceIndex, u8 *destination);
s32 WaitForBattleResourceLoad(void);
s32 PollBattleResourceLoad(void);

struct BattleEffectMesh;
struct BattleEffectMesh *GetBattleEffectMeshData(s32 meshIndex);

void InitializeAndEnableBattleDisplay(void);

s32 GetRemainingBattlePacketBufferBytes(void);

#endif /* BATTLE_BC_OBJECT14_H */
