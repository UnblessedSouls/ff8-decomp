#include "common.h"
#include "kernel.h"
#include "character.h"
#include "battle/bc_object9.h"
#include "battle.h"
#include "battle/bc_object10.h"
#include "battle/bc_object14.h"
#include "battle/bc_object12.h"
#include "battle/bc_object13.h"
#include "battle/bc_object21.h"
#include "snd_init.h"
#include "item.h"
#include "effect.h"
#include "psxsdk/libgte.h"
#include "gamestate.h"
#include "battle/bc_object11.h"
#include "cpu.h"
#include "tim.h"
#include "battle/bc_object22.h"

/**
 * @file bc_object11.c
 * @brief Battle model rendering and animation, VRAM transfers, action-effect playback.
 */

enum BattleShadowVertex {
    BATTLE_SHADOW_VERTEX_CENTER = 0,
    BATTLE_SHADOW_VERTEX_NEG_Z = 1,
    BATTLE_SHADOW_VERTEX_NEG_X_NEG_Z = 2,
    BATTLE_SHADOW_VERTEX_NEG_X = 3,
    BATTLE_SHADOW_VERTEX_NEG_X_POS_Z = 4,
    BATTLE_SHADOW_VERTEX_POS_Z = 5,
    BATTLE_SHADOW_VERTEX_POS_X_POS_Z = 6,
    BATTLE_SHADOW_VERTEX_POS_X = 7,
    BATTLE_SHADOW_VERTEX_POS_X_NEG_Z = 8,
    BATTLE_SHADOW_VERTEX_CLOSE_NEG_Z = 9,
    BATTLE_SHADOW_VERTEX_COUNT = 10
};

enum {
    BATTLE_SHADOW_TRIANGLE_COUNT = BATTLE_SHADOW_VERTEX_COUNT - 2,
    BATTLE_SHADOW_DIAGONAL_ANGLE = 0x200,
    BATTLE_SHADOW_FIXED_POINT_SHIFT = 12,
    BATTLE_SHADOW_DEPTH_SHIFT_BIAS = 2,
    BATTLE_SHADOW_GTE_DIVIDE_OVERFLOW = 0x20000,
    BATTLE_SHADOW_GTE_DEPTH_SATURATED = 0x40000,
    BATTLE_SHADOW_GTE_CLIP_MASK = BATTLE_SHADOW_GTE_DIVIDE_OVERFLOW | BATTLE_SHADOW_GTE_DEPTH_SATURATED,
    BATTLE_SHADOW_TRIANGLE_TAG = 0x06000000,
    BATTLE_SHADOW_RESTORE_ADDITIVE_MODE = 0x20,
    BATTLE_SHADOW_SUBTRACTIVE_DRAW_MODE = 0x40
};

enum {
    BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY = 32,
    BATTLE_VRAM_DESTINATION_X_MASK = 0xFFFF,
    BATTLE_VRAM_DESTINATION_Y_SHIFT = 16
};

enum BattleVramTransferType {
    BATTLE_VRAM_TRANSFER_TYPE_IMAGE_UPLOAD = 0,
    BATTLE_VRAM_TRANSFER_TYPE_TIM_UPLOAD = 1,
    BATTLE_VRAM_TRANSFER_TYPE_IMAGE_READBACK = 2,
    BATTLE_VRAM_TRANSFER_TYPE_IMAGE_COPY = 3
};

enum {
    BATTLE_BITSTREAM_BYTE_SHIFT = 3,
    BATTLE_BITSTREAM_BIT_OFFSET_MASK = 7,
    BATTLE_BITSTREAM_BITS_PER_BYTE = 8,
    BATTLE_BITSTREAM_SIGNED_VALUE_BITS = 16,
    BATTLE_ANIMATION_BONE_SCALE_BITS = 16,
    BATTLE_ANIMATION_BONE_SCALE_DEFAULT = 1024
};

enum {
    BATTLE_ANIMATION_DELTA_SELECTOR_BITS = 2,
    BATTLE_ANIMATION_DELTA_SELECTOR_MASK = 3,
    BATTLE_ANIMATION_DELTA_SELECTOR_COUNT = 4
};

enum BattleGFSummonState {
    BATTLE_GF_SUMMON_STATE_WAIT_READY = 0,
    BATTLE_GF_SUMMON_STATE_START = 1,
    BATTLE_GF_SUMMON_STATE_WAIT_DATA = 2,
    BATTLE_GF_SUMMON_STATE_START_CINEMATIC = 3,
    BATTLE_GF_SUMMON_STATE_WAIT_CINEMATIC = 4,
    BATTLE_GF_SUMMON_STATE_WAIT_SUMMONER_MODEL = 5,
    BATTLE_GF_SUMMON_STATE_WAIT_SUMMONER_SECONDARY_MODEL = 6,
    BATTLE_GF_SUMMON_STATE_RESTORE_PARTY = 7,
    BATTLE_GF_SUMMON_STATE_WAIT_CAMERA = 8,
    BATTLE_GF_SUMMON_STATE_FINISH = 9
};

enum {
    BATTLE_MODEL_FLAG_USE_ACTION_READY_SCRIPT = 0x00800000
};

enum BattleAnimationScript {
    BATTLE_ANIMATION_SCRIPT_GF_SUMMON_RETURN = 0x14
};

enum BattleSoundEffectId {
    BATTLE_SFX_ID_GF_SUMMON_FINISH_87 = 0x87,
    BATTLE_SFX_ID_GF_SUMMON_FINISH_88 = 0x88
};

enum {
    BATTLE_PARTY_LAST_SLOT_INDEX = BATTLE_PARTY_SLOT_COUNT - 1,
    BATTLE_PARTY_LAST_SLOT_MASK = 1 << BATTLE_PARTY_LAST_SLOT_INDEX,

    BATTLE_GF_SUMMON_OVERLAY_SIZE = 0x60000,

    BATTLE_GF_SUMMON_CAMERA_VARIANT_COUNT = 3,
    BATTLE_GF_SUMMON_CAMERA_START_BASE = 0x10,
    BATTLE_GF_SUMMON_CAMERA_RETURN_OFFSET = BATTLE_GF_SUMMON_CAMERA_VARIANT_COUNT,

    BATTLE_GF_SUMMON_AUDIO_SLOT_COUNT = 2,
    BATTLE_GF_SUMMON_LAST_AUDIO_SLOT = BATTLE_GF_SUMMON_AUDIO_SLOT_COUNT - 1,

    BATTLE_GF_SUMMON_RESULT_RETURN_TO_IDLE = 2,
    BATTLE_GF_SUMMON_RESULT_APPLY_ACTION_RECORDS = 3
};

enum {
    BATTLE_MODEL_BOUNDS_HORIZONTAL_PADDING = 0x1F4,
    BATTLE_MODEL_FIRST_NON_ROOT_BONE = 1
};

enum {
    BATTLE_AXIS_X,
    BATTLE_AXIS_Y,
    BATTLE_AXIS_Z,
    BATTLE_AXIS_COUNT,
    BATTLE_MATRIX_SCALE_FRACTION_BITS = 12
};

enum {
    BATTLE_BONE_CONTROL_SCALE_FLAG_SHIFT = 8,
    BATTLE_BONE_CONTROL_HAS_SCALE = 1 << BATTLE_BONE_CONTROL_SCALE_FLAG_SHIFT,
    BATTLE_BONE_CONTROL_SCALE_CLEAR_MASK = 0xFFFF ^ BATTLE_BONE_CONTROL_HAS_SCALE,
    BATTLE_BONE_ROOT_PARENT_INDEX = -1,
    BATTLE_BONE_STACK_CAPACITY = 80,
    BATTLE_ROOT_TRANSLATION_SHIFT = 8,
    BATTLE_BONE_SCALE_FRACTION_BITS = 10,
    BATTLE_BONE_SCALE_TO_MATRIX_FACTOR = ONE / BATTLE_ANIMATION_BONE_SCALE_DEFAULT
};

enum {
    BATTLE_MODEL_ANIMATION_DOUBLE_SPEED_SHIFT = 9,
    BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_SHIFT = 10,
    BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_VALUE_MASK = 3,
    BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_MASK =
        BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_VALUE_MASK << BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_SHIFT,
    BATTLE_MODEL_ANIMATION_STREAM_COMMIT_MASK =
        BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED | BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_MASK,
    BATTLE_MODEL_ANIMATION_PHASE_CLEAR_MASK = 0xFFFF ^ BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_MASK
};

enum {
    BATTLE_MODEL_FLAG_HASTE = 0x4000,
    BATTLE_MODEL_FLAG_SLOW = 0x8000,
    BATTLE_MODEL_FLAG_SPEED_MASK = BATTLE_MODEL_FLAG_HASTE | BATTLE_MODEL_FLAG_SLOW
};

enum {
    BATTLE_EFFECT_OVERLAY_FILE_ID_BASE = 0x2FE
};

enum {
    BATTLE_ACTION_MESSAGE_DURATION_STEP = 8
};

enum {
    BATTLE_ACTION_EFFECT_STATE_INIT = 0,
    BATTLE_ACTION_EFFECT_STATE_WAIT_READY = 1,
    BATTLE_ACTION_EFFECT_STATE_START = 2,
    BATTLE_ACTION_EFFECT_STATE_WAIT_LOAD = 3,
    BATTLE_ACTION_EFFECT_STATE_WAIT_SCRIPT = 4,
    BATTLE_ACTION_EFFECT_STATE_EXECUTE = 5,
    BATTLE_ACTION_EFFECT_STATE_WAIT_COMPLETION = 6,
    BATTLE_ACTION_EFFECT_STATE_FINISH = 7
};

enum {
    BATTLE_STATE_FLAG_ENEMY_MAGIC_OR_DRAW = 0x20,
    BATTLE_EFFECT_CONTEXT_KEEP_ACTION_ACTIVE = 0x02,
    BATTLE_ANIMATION_SEQUENCE_EFFECT_COVER = 0x1B,
    BATTLE_EFFECT_SOUND_TIMEOUT_FRAMES = 900,
    BATTLE_ACTION_OVERLAY_START = 0,
    BATTLE_ACTION_OVERLAY_READY = 1
};

enum {
    BATTLE_QUEUED_MAGIC_WAIT_FOR_ANIMATIONS,
    BATTLE_QUEUED_MAGIC_START_OVERLAY,
    BATTLE_QUEUED_MAGIC_WAIT_FOR_COMPLETION
};

enum {
    BATTLE_EFFECT_CONTEXT_QUEUED_MAGIC = 0x01
};

enum {
    BATTLE_EFFECT_OVERLAY_WAIT_FOR_ENTITIES = 0,
    BATTLE_EFFECT_OVERLAY_REQUEST_LOAD = 1,
    BATTLE_EFFECT_OVERLAY_WAIT_FOR_LOAD = 2,
    BATTLE_EFFECT_OVERLAY_START = 3,
    BATTLE_EFFECT_OVERLAY_WAIT_FOR_COMPLETION = 4
};

enum {
    BATTLE_PARTY_FADE_ATTACK_WAIT_READY,
    BATTLE_PARTY_FADE_ATTACK_REQUEST_OVERLAY,
    BATTLE_PARTY_FADE_ATTACK_WAIT_FOR_LOAD_AND_FADE,
    BATTLE_PARTY_FADE_ATTACK_WAIT_FOR_PLAYBACK,
    BATTLE_PARTY_FADE_ATTACK_RELOAD_LAST_MODEL,
    BATTLE_PARTY_FADE_ATTACK_RELOAD_LAST_SECONDARY,
    BATTLE_PARTY_FADE_ATTACK_RELOAD_MIDDLE_SECONDARY,
    BATTLE_PARTY_FADE_ATTACK_RESTORE_PARTY
};

enum {
    BATTLE_PARTY_FADE_ATTACK_NO_ACTOR = 0xFF,
    BATTLE_PARTY_FADE_ATTACK_HIDDEN_NAME_FIRST = 7,
    BATTLE_PARTY_FADE_ATTACK_HIDDEN_NAME_COUNT = 4,
    BATTLE_PARTY_FADE_ATTACK_SFX_FIRST = 0x18,
    BATTLE_PARTY_FADE_ATTACK_SFX_SECOND = 0x19,
    BATTLE_PARTY_FADE_ATTACK_OVERLAY_SIZE = 0x58000,
    BATTLE_PARTY_FADE_ATTACK_SAMPLE_BANK = 1,
    BATTLE_PARTY_MIDDLE_SLOT_INDEX = 1,
    BATTLE_PARTY_MIDDLE_SLOT_MASK = 1 << BATTLE_PARTY_MIDDLE_SLOT_INDEX
};

enum {
    BATTLE_ACTION_NO_OVERLAY_SELECT_CAMERA,
    BATTLE_ACTION_NO_OVERLAY_WAIT_FOR_ANIMATIONS,
    BATTLE_ACTION_NO_OVERLAY_START,
    BATTLE_ACTION_NO_OVERLAY_WAIT_FOR_COMPLETION
};

enum {
    BATTLE_NO_ABILITY_EFFECT_REQUEST_LOAD,
    BATTLE_NO_ABILITY_EFFECT_WAIT_FOR_LOAD,
    BATTLE_NO_ABILITY_EFFECT_START,
    BATTLE_NO_ABILITY_EFFECT_WAIT_FOR_COMPLETION
};

enum {
    BATTLE_ACTOR_ANIMATION_WAIT_FOR_ACTOR,
    BATTLE_ACTOR_ANIMATION_START_SCRIPT,
    BATTLE_ACTOR_ANIMATION_WAIT_FOR_COMPLETION
};

enum {
    BATTLE_ACTOR_ANIMATION_BLOCKING_SCRIPT = 0x0A
};

/* This file calls the loaded overlay entry; other files use its address as data. */
extern struct BattleTaskPool *func_801A0000(BattleEffectOverlayContext *context);
extern u8 g_battleActionCameraRequested;
extern u16 g_battleActionPostOverlayFrames;
extern u16 g_battleQueuedMagicPostOverlayFrames;
extern u8 g_battleAttackFadedPartyMask;

typedef struct {
    s32 screenXY;
    u16 depth;
    u16 pad;
} BattleProjectedPoint;

typedef struct {
    MATRIX matrix;
    union {
        BattleProjectedPoint projected[BATTLE_SHADOW_VERTEX_COUNT];
        struct {
            BattleProjectedPoint center;
            BattleProjectedPoint vertices[BATTLE_SHADOW_VERTEX_COUNT - 1];
        } leading;
        struct {
            BattleProjectedPoint center;
            BattleProjectedPoint firstVertex;
            BattleProjectedPoint vertices[BATTLE_SHADOW_TRIANGLE_COUNT];
        } trailing;
    } fan;
    s32 projectionFlags;
    s32 depthCue;
} BattleShadowScratch;

typedef struct {
    u32 tag;
    u32 colorCode0;
    u32 xy0;
    u32 color1;
    u32 xy1;
    u32 color2;
    u32 xy2;
} BattlePolyG3;

extern MATRIX g_battleShadowCenterMatrix;
extern VECTOR g_battleShadowScale;
extern SVECTOR g_battleShadowVertices[BATTLE_SHADOW_VERTEX_COUNT];

typedef struct {
    u8 transferType;
    u8 unk1;
    u16 unk2;
    RECT rect;
    union {
        u32 *imageData;
        Tim *texture;
        u32 packedDestination;
    } transferData;
} BattleVramTransferEntry;

typedef struct {
    union {
        u8 *bytePtr;
        u16 lowAddress;
    } cursor;
    s32 bitOffset;
} BattleBitStream;

static s32 ReadSignedAnimationBits(BattleBitStream *stream, s16 bitCount);

extern const u8 g_battleAnimationTranslationBitCounts[BATTLE_ANIMATION_DELTA_SELECTOR_COUNT];
extern const u8 g_battleAnimationRotationBitCounts[BATTLE_ANIMATION_DELTA_SELECTOR_COUNT];

extern BattleVramTransferEntry g_battleVramTransferQueue[BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY];

extern u8 g_battleGfRestoreSlotIndex;
extern u8 g_battleGfFadedPartyMask;
extern u8 g_battleGfCameraAnimationId;
extern u16 D_800F167E;
/* The overlay entry addresses also serve as byte buffers while the code is being loaded. */
extern struct BattleTaskPool *EnterRelocatedBattleEffectOverlay(BattleEffectOverlayContext *context);
extern struct BattleTaskPool *EnterBattleNoAbilityEffectOverlay(BattleEffectOverlayContext *context);

void ProjectBattleMeshJointVertices(u16 **vertexStream, BattleProjectedMeshVertex **vertexCursor);
u8 *DrawBattleMeshPolygons(BattleModelRenderState *renderState, u32 *orderingTable, s32 depthShift, u8 *packetCursor);

void ProcessBattleVramTransferQueue(void) {
    s32 transferIndex;
    BattleVramTransferEntry *entry = g_battleVramTransferQueue;

    for (transferIndex = 0; transferIndex < g_battleVramTransferCount; entry++, transferIndex++) {
        switch (entry->transferType) {
        case BATTLE_VRAM_TRANSFER_TYPE_IMAGE_UPLOAD:
            LoadImage(&entry->rect, entry->transferData.imageData);
            break;
        case BATTLE_VRAM_TRANSFER_TYPE_TIM_UPLOAD: {
            Tim *texture = entry->transferData.texture;
            TimSection *clut = &texture->clut;
            TimSection *image;

            LoadImage(&clut->rect, clut->data);
            image = (TimSection *)&((u8 *)&entry->transferData.texture->clut)[clut->len];
            LoadImage(&image->rect, image->data);
            break;
        }
        case BATTLE_VRAM_TRANSFER_TYPE_IMAGE_READBACK:
            StoreImage(&entry->rect, entry->transferData.imageData);
            break;
        case BATTLE_VRAM_TRANSFER_TYPE_IMAGE_COPY:
            MoveImage(&entry->rect,
                entry->transferData.packedDestination & BATTLE_VRAM_DESTINATION_X_MASK,
                entry->transferData.packedDestination >> BATTLE_VRAM_DESTINATION_Y_SHIFT);
            break;
        }
    }

    g_battleVramTransferCount = 0;
}

void QueueBattleVramImageUpload(RECT *destinationRect, u32 *imageData) {
    s32 transferCount;
    BattleVramTransferEntry *entry;

    transferCount = g_battleVramTransferCount;
    entry = &g_battleVramTransferQueue[transferCount];
    transferCount++;
    g_battleVramTransferCount = transferCount;

    if (transferCount < BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY) {
        entry->transferType = BATTLE_VRAM_TRANSFER_TYPE_IMAGE_UPLOAD;
        __builtin_memcpy(&entry->rect, destinationRect, sizeof(RECT));
        entry->transferData.imageData = imageData;
    }
}

/* The caller must reserve queue space before using the returned TIM cursor. */
u8 *QueueBattleVramTimUpload(u8 *tim) {
    BattleVramTransferEntry *entry;
    Tim *texture;
    TimSection *section;

    entry = &g_battleVramTransferQueue[g_battleVramTransferCount++];

    if (g_battleVramTransferCount < BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY) {
        entry->transferType = BATTLE_VRAM_TRANSFER_TYPE_TIM_UPLOAD;
        texture = (Tim *)tim;
        entry->transferData.texture = texture;
        section = &texture->clut;
        section = GetNextTimSection(section);
        return (u8 *)GetNextTimSection(section);
    }
}

void QueueBattleVramImageReadback(RECT *sourceRect, u32 *destination) {
    BattleVramTransferEntry *entry;

    entry = &g_battleVramTransferQueue[g_battleVramTransferCount++];

    if (g_battleVramTransferCount < BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY) {
        entry->transferType = BATTLE_VRAM_TRANSFER_TYPE_IMAGE_READBACK;
        entry->rect = *sourceRect;
        entry->transferData.imageData = destination;
    }
}

void QueueBattleVramImageCopy(RECT *sourceRect, s16 destinationX, s32 destinationY) {
    BattleVramTransferEntry *entry;

    entry = &g_battleVramTransferQueue[g_battleVramTransferCount++];

    if (g_battleVramTransferCount < BATTLE_VRAM_TRANSFER_QUEUE_CAPACITY) {
        entry->transferType = BATTLE_VRAM_TRANSFER_TYPE_IMAGE_COPY;
        entry->rect = *sourceRect;
        entry->transferData.packedDestination = ((u32)destinationY << 16) | destinationX;
    }
}

typedef struct {
    u16 texturedTriangleCount;
    u16 texturedQuadCount;
    u16 coloredTexturedTriangleCount;
    u16 coloredTexturedQuadCount;
    u16 reserved[2];
    u8 polygons[1];
} BattleModelPolygonData;


u8 *RenderBattleModelMeshParts(EffectMesh *mesh, BattleModelRenderState *renderState,
                               u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    u32 *partOffsets;
    EffectJoint *joints;
    BattleModelMeshPart *meshPart;
    BattleModelJointGroup *jointGroup;
    BattleModelPolygonData *polygons;
    s16 *jointGroupCountField;
    u16 *meshStream;
    BattleProjectedMeshVertex *vertexCursor;
    s32 partCount;
    s32 partIndex;
    s32 jointGroupIndex;
    s32 jointGroupCount;
    s32 jointIndex;

    partOffsets = mesh->parts;
    partCount = *partOffsets++;
    joints = mesh->skeleton->joints;

    SetFarColor(renderState->modelColorCode.channels.r, renderState->modelColorCode.channels.g,
                renderState->modelColorCode.channels.b);

    for (partIndex = 0; partIndex < partCount; partIndex++) {
        u8 *meshData = (u8 *)mesh->parts;

        meshStream = (u16 *)&meshData[*partOffsets++];

        if (renderState->visibleModelPartsMask & (1U << partIndex)) {
            vertexCursor = renderState->vertexBuffer;
            meshPart = (BattleModelMeshPart *)meshStream;
            jointGroupCountField = &meshPart->jointGroupCount;
            jointGroupCount = *jointGroupCountField;
            meshStream = meshPart->jointGroups;

            for (jointGroupIndex = 0; jointGroupIndex < jointGroupCount; jointGroupIndex++) {
                jointGroup = (BattleModelJointGroup *)meshStream;
                jointIndex = jointGroup->jointIndex;
                meshStream = jointGroup->vertexData;

                LoadBattleTransformMatrixToGTE(&joints[jointIndex].mtx);
                ProjectBattleMeshJointVertices(&meshStream, &vertexCursor);
            }

            meshStream = (u16 *)(((u32)meshStream + BATTLE_MODEL_POLYGON_ALIGNMENT - 1) &
                                ~(BATTLE_MODEL_POLYGON_ALIGNMENT - 1));

            polygons = (BattleModelPolygonData *)meshStream;
            renderState->texturedTriangleCount = polygons->texturedTriangleCount;
            meshStream = &polygons->texturedQuadCount;
            renderState->texturedQuadCount = polygons->texturedQuadCount;
            meshStream = &polygons->coloredTexturedTriangleCount;
            renderState->coloredTexturedTriangleCount = polygons->coloredTexturedTriangleCount;
            meshStream = &polygons->coloredTexturedQuadCount;
            renderState->coloredTexturedQuadCount = *meshStream;
            meshStream = polygons->reserved;
            renderState->polygonStream = polygons->polygons;

            packetCursor = DrawBattleMeshPolygons(renderState, orderingTable, depthShift, packetCursor);
        }
    }

    return packetCursor;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object11", ProjectBattleMeshJointVertices);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object11", DrawBattleMeshPolygons);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object11", CullBattleMeshTriangle);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object11", CullBattleMeshQuad);

typedef struct {
    SVECTOR input;
    VECTOR output;
    s32 flag;
} BattleModelBoundsScratch;

void UpdateBattleEntityModelBounds(BattleEffectSlot *slot) {
    BattleModelBoundsScratch *scratch;
    EffectSkeleton *skeleton;
    EffectJoint *rootBone;
    EffectJoint *bone;
    BattleScriptState *scriptState;
    u16 centerX;
    u32 centerZ;
    u16 minX;
    u16 maxX;
    u16 minY;
    u16 minZ;
    u16 maxZ;
    u16 maxY;
    s32 boneIndex;

    scratch = AllocateBattleScratchpad(sizeof(BattleModelBoundsScratch));

    skeleton = slot->modelAnimation.object.mesh->skeleton;
    rootBone = &skeleton->joints[0];

    boneIndex = BATTLE_MODEL_FIRST_NON_ROOT_BONE;

    minY = rootBone->mtx.t[1];

    centerX = rootBone->mtx.t[0];

    minX = centerX - BATTLE_MODEL_BOUNDS_HORIZONTAL_PADDING;
    maxX = centerX + BATTLE_MODEL_BOUNDS_HORIZONTAL_PADDING;

    centerZ = (u16)rootBone->mtx.t[2];

    minZ = centerZ - BATTLE_MODEL_BOUNDS_HORIZONTAL_PADDING;

    maxY = minY;

    scratch->input.vy = 0;
    scratch->input.vx = 0;

    maxZ = centerZ + BATTLE_MODEL_BOUNDS_HORIZONTAL_PADDING;

    if (boneIndex < skeleton->control.fields.jointCount) {
        bone = &skeleton->joints[BATTLE_MODEL_FIRST_NON_ROOT_BONE];

        do {
            LoadBattleTransformMatrixToGTE(&bone->mtx);

            scratch->input.vz = bone->boneLength;

            RotTrans(
                &scratch->input,
                &scratch->output,
                &scratch->flag
            );

            if (scratch->output.vx < (s16)minX) {
                minX = scratch->output.vx;
            } else if ((s16)maxX < scratch->output.vx) {
                maxX = scratch->output.vx;
            }

            if (scratch->output.vy < (s16)minY) {
                minY = scratch->output.vy;
            } else if ((s16)maxY < scratch->output.vy) {
                maxY = scratch->output.vy;
            }

            if (scratch->output.vz < (s16)minZ) {
                minZ = scratch->output.vz;
            } else if ((s16)maxZ < scratch->output.vz) {
                maxZ = scratch->output.vz;
            }

            bone++;
        } while (++boneIndex < skeleton->control.fields.jointCount);
    }

    slot->bounds.minX = minX;
    slot->bounds.maxX = maxX;
    slot->bounds.minY = minY;
    slot->bounds.maxY = maxY;
    slot->bounds.minZ = minZ;
    slot->bounds.maxZ = maxZ;

    if (!(slot->stateFlags.fields.secondaryFlags &
          BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE)) {

        scriptState = slot->scriptState;

        if (scriptState->scriptId == scriptState->defaultScriptId) {
            if ((s16)minY < slot->defaultScriptMinY) {
                slot->defaultScriptMinY = minY;
            }
        }
    }

    ReleaseBattleScratchpad(sizeof(BattleModelBoundsScratch));
}

u8 *RenderBattleEntityShadow(BattleEffectSlot *slot, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleShadowScratch *scratch;
    BattlePolyG3 *nextTriangle;
    BattlePolyG3 *currentTriangle;
    DR_TPAGE *drawModePacket;
    s16 centerX;
    s16 centerZ;
    s32 diagonalOffset;
    s32 projectedDepth;
    s32 combinedProjectionFlags;
    s32 fanIndex;
    s16 radiusX;
    s16 radiusZ;

    scratch = AllocateBattleScratchpad(sizeof(BattleShadowScratch));

    centerX = (slot->bounds.minX + slot->bounds.maxX) / 2;
    g_battleShadowCenterMatrix.t[0] = centerX;

    centerZ = (slot->bounds.minZ + slot->bounds.maxZ) / 2;
    radiusX = slot->bounds.maxX;
    g_battleShadowCenterMatrix.t[2] = centerZ;
    radiusZ = slot->bounds.maxZ;

    scratch->matrix = slot->mtx;

    radiusX -= centerX;
    radiusZ -= centerZ;

    scratch->matrix.t[1] = slot->shadowPlaneY;

    CompMatrix(&scratch->matrix, &g_battleShadowCenterMatrix, &scratch->matrix);
    ScaleMatrixL(&scratch->matrix, &g_battleShadowScale);
    CompMatrix(&g_battleCameraMatrix, &scratch->matrix, &scratch->matrix);
    LoadBattleTransformMatrixToGTE(&scratch->matrix);

    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_X].vx = -radiusX;

    diagonalOffset = (rsin(BATTLE_SHADOW_DIAGONAL_ANGLE) * radiusX) >> BATTLE_SHADOW_FIXED_POINT_SHIFT;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_X_POS_Z].vx = -diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_X_NEG_Z].vx = -diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_X].vx = radiusX;

    diagonalOffset = (rsin(BATTLE_SHADOW_DIAGONAL_ANGLE) * radiusX) >> BATTLE_SHADOW_FIXED_POINT_SHIFT;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_X_NEG_Z].vx = diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_X_POS_Z].vx = diagonalOffset;

    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_CLOSE_NEG_Z].vz = -radiusZ;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_Z].vz = -radiusZ;

    diagonalOffset = (rsin(BATTLE_SHADOW_DIAGONAL_ANGLE) * radiusZ) >> BATTLE_SHADOW_FIXED_POINT_SHIFT;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_X_NEG_Z].vz = -diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_X_NEG_Z].vz = -diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_Z].vz = radiusZ;

    diagonalOffset = (rsin(BATTLE_SHADOW_DIAGONAL_ANGLE) * radiusZ) >> BATTLE_SHADOW_FIXED_POINT_SHIFT;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_POS_X_POS_Z].vz = diagonalOffset;
    g_battleShadowVertices[BATTLE_SHADOW_VERTEX_NEG_X_POS_Z].vz = diagonalOffset;

    combinedProjectionFlags = 0;

    for (fanIndex = 0; fanIndex < BATTLE_SHADOW_VERTEX_COUNT; fanIndex++) {
        projectedDepth = RotTransPers(
            &g_battleShadowVertices[fanIndex],
            &scratch->fan.projected[fanIndex].screenXY,
            &scratch->depthCue,
            &scratch->projectionFlags
        );

        scratch->fan.projected[fanIndex].depth = projectedDepth;

        combinedProjectionFlags |= scratch->projectionFlags;
    }

    if (combinedProjectionFlags & BATTLE_SHADOW_GTE_CLIP_MASK) {
        ReleaseBattleScratchpad(sizeof(BattleShadowScratch));
        return packetCursor;
    }

    if (NormalClip(
            scratch->fan.projected[BATTLE_SHADOW_VERTEX_CENTER].screenXY,
            scratch->fan.projected[BATTLE_SHADOW_VERTEX_NEG_Z].screenXY,
            scratch->fan.projected[BATTLE_SHADOW_VERTEX_NEG_X_NEG_Z].screenXY) < 0) {
        ReleaseBattleScratchpad(sizeof(BattleShadowScratch));
        return packetCursor;
    }

    drawModePacket = (DR_TPAGE *)packetCursor;

    orderingTable = &orderingTable[
        scratch->fan.projected[BATTLE_SHADOW_VERTEX_CENTER].depth >>
        (depthShift - BATTLE_SHADOW_DEPTH_SHIFT_BIAS)];

    SetDrawTPage(drawModePacket, 1, 1, BATTLE_SHADOW_RESTORE_ADDITIVE_MODE);
    AddPrim(orderingTable, drawModePacket);

    nextTriangle = (BattlePolyG3 *)(drawModePacket + 1);

    currentTriangle = nextTriangle;

    for (fanIndex = 0; fanIndex < BATTLE_SHADOW_TRIANGLE_COUNT; fanIndex++) {
        (nextTriangle++)->tag = BATTLE_SHADOW_TRIANGLE_TAG;

        currentTriangle->colorCode0 = slot->shadowColorCode.packed;
        currentTriangle->color1 = 0;
        currentTriangle->color2 = 0;

        currentTriangle->xy0 = scratch->fan.projected[BATTLE_SHADOW_VERTEX_CENTER].screenXY;
        currentTriangle->xy1 = scratch->fan.leading.vertices[fanIndex].screenXY;
        currentTriangle->xy2 = scratch->fan.trailing.vertices[fanIndex].screenXY;
        AddPrim(orderingTable, currentTriangle++);
    }

    drawModePacket = (DR_TPAGE *)nextTriangle;

    SetDrawTPage(drawModePacket, 1, 1, BATTLE_SHADOW_SUBTRACTIVE_DRAW_MODE);
    AddPrim(orderingTable, drawModePacket);

    ReleaseBattleScratchpad(sizeof(BattleShadowScratch));

    return (u8 *)(drawModePacket + 1);
}

MATRIX *ScaleBattleMatrixColumns(MATRIX *rotation, const s32 *axisScales, MATRIX *result) {
    s32 columnIndex;
    s32 rowIndex;

    for (columnIndex = 0; columnIndex < BATTLE_AXIS_COUNT; columnIndex++) {
        u32 columnScale = *axisScales++;

        for (rowIndex = 0; rowIndex < BATTLE_AXIS_COUNT; rowIndex++) {
            result->m[rowIndex][columnIndex] =
                (s32)(rotation->m[rowIndex][columnIndex] * columnScale) >> BATTLE_MATRIX_SCALE_FRACTION_BITS;
        }
    }
    return result;
}

typedef struct {
    s32 axis[BATTLE_AXIS_COUNT];
    s32 pad;
} BattleBoneScale;

typedef struct {
    MATRIX localMatrix;
    u8 reserved[0x20];
    union {
        VECTOR vector;
        s32 axisScales[BATTLE_AXIS_COUNT];
    } transformWork;
    SVECTOR parentBoneOffset;
} BattleBoneMatrixScratch;

void UpdateBattleModelBoneMatrices(BattleAnimationObjectRef *object) {
    MATRIX baseBoneMatrices[BATTLE_BONE_STACK_CAPACITY];
    BattleBoneScale boneScales[BATTLE_BONE_STACK_CAPACITY];
    BattleBoneMatrixScratch *scratch;
    EffectSkeleton *skeleton;
    EffectJoint *bones;
    EffectJoint *parentBone;
    s32 boneIndex;

    scratch = AllocateBattleScratchpad(sizeof(BattleBoneMatrixScratch));
    skeleton = object->mesh->skeleton;
    bones = skeleton->joints;

    if (!(skeleton->control.packed & BATTLE_BONE_CONTROL_HAS_SCALE)) {
        for (boneIndex = 0; boneIndex < skeleton->control.fields.jointCount; boneIndex++) {
            EffectJoint *bone = &bones[boneIndex];

            RotMatrixYXZ(&bone->pose.rotation, &scratch->localMatrix);

            if (bone->parentJointIndex == BATTLE_BONE_ROOT_PARENT_INDEX) {
                scratch->transformWork.vector.vx = scratch->transformWork.vector.vy =
                    scratch->transformWork.vector.vz = skeleton->skeletonScale;
                ScaleMatrix(&scratch->localMatrix, &scratch->transformWork.vector);
                bone->mtx = scratch->localMatrix;

                bone->mtx.t[0] = (skeleton->rootTranslationX * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
                bone->mtx.t[1] = (skeleton->rootTranslationY * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
                bone->mtx.t[2] = (skeleton->rootTranslationZ * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
            } else {
                parentBone = &bones[bone->parentJointIndex];
                scratch->localMatrix.t[0] = 0;
                scratch->localMatrix.t[1] = 0;
                scratch->localMatrix.t[2] = parentBone->boneLength;
                CompMatrix(&parentBone->mtx, &scratch->localMatrix, &bone->mtx);
            }
        }
    } else {
        for (boneIndex = 0; boneIndex < skeleton->control.fields.jointCount; boneIndex++) {
            EffectJoint *bone = &bones[boneIndex];
            s32 parentBoneIndex;

            RotMatrixYXZ(&bone->pose.rotation, &scratch->localMatrix);
            parentBoneIndex = bone->parentJointIndex;

            if (parentBoneIndex == BATTLE_BONE_ROOT_PARENT_INDEX) {
                scratch->transformWork.axisScales[BATTLE_AXIS_X] = scratch->transformWork.axisScales[BATTLE_AXIS_Y] =
                    scratch->transformWork.axisScales[BATTLE_AXIS_Z] = skeleton->skeletonScale;

                ScaleBattleMatrixColumns(&scratch->localMatrix, scratch->transformWork.axisScales,
                                         &baseBoneMatrices[boneIndex]);

                boneScales[boneIndex].axis[BATTLE_AXIS_X] = bone->pose.fields.scaleX * BATTLE_BONE_SCALE_TO_MATRIX_FACTOR;
                boneScales[boneIndex].axis[BATTLE_AXIS_Y] = bone->pose.fields.scaleY * BATTLE_BONE_SCALE_TO_MATRIX_FACTOR;
                boneScales[boneIndex].axis[BATTLE_AXIS_Z] = bone->pose.fields.scaleZ * BATTLE_BONE_SCALE_TO_MATRIX_FACTOR;

                ScaleBattleMatrixColumns(&baseBoneMatrices[boneIndex], boneScales[boneIndex].axis, &bone->mtx);

                bone->mtx.t[0] = (skeleton->rootTranslationX * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
                bone->mtx.t[1] = (skeleton->rootTranslationY * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
                bone->mtx.t[2] = (skeleton->rootTranslationZ * skeleton->skeletonScale) >> BATTLE_ROOT_TRANSLATION_SHIFT;
            } else {
                parentBone = &bones[parentBoneIndex];

                scratch->parentBoneOffset.vx = 0;
                scratch->parentBoneOffset.vy = 0;
                scratch->parentBoneOffset.vz = parentBone->boneLength;
                ApplyMatrix(&parentBone->mtx, &scratch->parentBoneOffset, &scratch->transformWork.vector);

                bone->mtx.t[0] = scratch->transformWork.vector.vx + parentBone->mtx.t[0];
                bone->mtx.t[1] = scratch->transformWork.vector.vy + parentBone->mtx.t[1];
                bone->mtx.t[2] = scratch->transformWork.vector.vz + parentBone->mtx.t[2];

                MulMatrix0(&baseBoneMatrices[parentBoneIndex], &scratch->localMatrix, &baseBoneMatrices[boneIndex]);

                boneScales[boneIndex].axis[BATTLE_AXIS_X] =
                    (s32)((u32)boneScales[parentBoneIndex].axis[BATTLE_AXIS_X] * bone->pose.fields.scaleX) >>
                    BATTLE_BONE_SCALE_FRACTION_BITS;
                boneScales[boneIndex].axis[BATTLE_AXIS_Y] =
                    (s32)((u32)boneScales[parentBoneIndex].axis[BATTLE_AXIS_Y] * bone->pose.fields.scaleY) >>
                    BATTLE_BONE_SCALE_FRACTION_BITS;
                boneScales[boneIndex].axis[BATTLE_AXIS_Z] =
                    (s32)((u32)boneScales[parentBoneIndex].axis[BATTLE_AXIS_Z] * bone->pose.fields.scaleZ) >>
                    BATTLE_BONE_SCALE_FRACTION_BITS;

                ScaleBattleMatrixColumns(&baseBoneMatrices[boneIndex], boneScales[boneIndex].axis, &bone->mtx);
            }
        }
    }

    ReleaseBattleScratchpad(sizeof(BattleBoneMatrixScratch));
}

void UpdateBattleEntityBoneMatrices(BattleEffectSlot *slot) {
    UpdateBattleModelBoneMatrices(&slot->modelAnimation.object);
    if (slot->attachment != NULL) {
        UpdateBattleModelBoneMatrices(&slot->attachment->animation.object);
    }
}

static s32 ReadSignedAnimationBits(BattleBitStream *stream, s16 bitCount) {
    u8 *bytePtr;
    s32 bitOffset;
    s32 nextBitOffset;
    s32 value;
    s32 signExtendShift;

    bitOffset = stream->bitOffset;
    bytePtr = stream->cursor.bytePtr;
    nextBitOffset = bitOffset + bitCount;

    value =
        bytePtr[0] |
        (bytePtr[1] << BATTLE_BITSTREAM_BITS_PER_BYTE) |
        (bytePtr[2] << BATTLE_BITSTREAM_SIGNED_VALUE_BITS);

    stream->cursor.bytePtr =
        bytePtr + (nextBitOffset >> BATTLE_BITSTREAM_BYTE_SHIFT);

    value >>= bitOffset;
    value &= ~(~0U << bitCount);

    stream->bitOffset =
        nextBitOffset & BATTLE_BITSTREAM_BIT_OFFSET_MASK;

    signExtendShift =
        BATTLE_BITSTREAM_SIGNED_VALUE_BITS - bitCount;

    return ((s16)((u32)value << signExtendShift)) >> signExtendShift;
}

static s16 ReadAnimationTranslationDelta(BattleBitStream *stream) {
    u8 *bytePtr;
    s32 bitOffset;
    s32 packedBits;
    s32 bitCountSelector;
    s32 nextBitOffset;

    bytePtr = stream->cursor.bytePtr;
    bitOffset = stream->bitOffset;

    packedBits =
        bytePtr[0] |
        (bytePtr[1] << BATTLE_BITSTREAM_BITS_PER_BYTE);

    packedBits >>= bitOffset;

    bitCountSelector =
        packedBits & BATTLE_ANIMATION_DELTA_SELECTOR_MASK;

    if (bitOffset < BATTLE_BITSTREAM_BITS_PER_BYTE -
                    BATTLE_ANIMATION_DELTA_SELECTOR_BITS) {
        nextBitOffset =
            bitOffset + BATTLE_ANIMATION_DELTA_SELECTOR_BITS;
    } else {
        stream->cursor.bytePtr = bytePtr + 1;

        nextBitOffset =
            (stream->bitOffset +
             BATTLE_ANIMATION_DELTA_SELECTOR_BITS) &
            BATTLE_BITSTREAM_BIT_OFFSET_MASK;
    }

    stream->bitOffset = nextBitOffset;

    return ReadSignedAnimationBits(
        stream,
        g_battleAnimationTranslationBitCounts[bitCountSelector]
    );
}

static s16 ReadAnimationRotationDelta(BattleBitStream *stream) {
    u8 *bytePtr;
    s32 bitOffset;
    s32 packedBits;
    s32 selector;
    s32 nextBitOffset;

    bytePtr = stream->cursor.bytePtr;
    bitOffset = stream->bitOffset;

    selector = bytePtr[0] & (1 << bitOffset);

    if (bitOffset < BATTLE_BITSTREAM_BIT_OFFSET_MASK) {
        stream->bitOffset = bitOffset + 1;
    } else {
        stream->cursor.bytePtr = bytePtr + 1;
        stream->bitOffset = 0;
    }

    if (selector == 0) {
        return 0;
    }

    bytePtr = stream->cursor.bytePtr;
    bitOffset = stream->bitOffset;

    packedBits =
        bytePtr[0] |
        (bytePtr[1] << BATTLE_BITSTREAM_BITS_PER_BYTE);

    packedBits >>= bitOffset;

    selector =
        packedBits & BATTLE_ANIMATION_DELTA_SELECTOR_MASK;

    if (bitOffset < BATTLE_BITSTREAM_BITS_PER_BYTE -
                    BATTLE_ANIMATION_DELTA_SELECTOR_BITS) {
        nextBitOffset =
            bitOffset + BATTLE_ANIMATION_DELTA_SELECTOR_BITS;
    } else {
        stream->cursor.bytePtr = bytePtr + 1;

        nextBitOffset =
            (stream->bitOffset +
             BATTLE_ANIMATION_DELTA_SELECTOR_BITS) &
            BATTLE_BITSTREAM_BIT_OFFSET_MASK;
    }

    stream->bitOffset = nextBitOffset;

    return ReadSignedAnimationBits(
        stream,
        g_battleAnimationRotationBitCounts[selector]
    );
}

static s16 ReadAnimationBoneScale(BattleBitStream *stream) {
    u8 *bytePtr;
    s32 bitOffset;
    s32 hasScaleOffset;
    s32 scale;

    bytePtr = stream->cursor.bytePtr;
    bitOffset = stream->bitOffset;

    hasScaleOffset = bytePtr[0] & (1 << bitOffset);

    if (bitOffset < BATTLE_BITSTREAM_BIT_OFFSET_MASK) {
        stream->bitOffset = bitOffset + 1;
    } else {
        stream->cursor.bytePtr = bytePtr + 1;
        stream->bitOffset = 0;
    }

    if (hasScaleOffset != 0) {
        scale = (s16)(
            ReadSignedAnimationBits(stream, BATTLE_ANIMATION_BONE_SCALE_BITS) +
            BATTLE_ANIMATION_BONE_SCALE_DEFAULT
        );
    } else {
        scale = BATTLE_ANIMATION_BONE_SCALE_DEFAULT;
    }

    return scale;
}

s32 DecodeAndAdvanceBattleModelAnimation(
    BattleAnimationObjectRef *modelAnimationObject,
    union BattleAnimationDecodeState *animationDecodeState
) {
    BattleBitStream *animationBitStream;
    EffectMesh *modelMesh;
    EffectSkeleton *modelSkeleton;
    EffectJoint *skeletonJoints;
    union BattleModelAnimationBank *modelAnimationBank;
    u8 *animationStreamStart;
    s32 animationStreamOffset;
    s32 nextInterpolationPhaseBits;
    s32 frameDecodePassIndex;
    s32 skeletonJointIndex;
    u16 hasJointScaleData;
    s32 packedSkeletonScaleFlag;
    u16 packedAnimationControl;

    if (animationDecodeState->fields.currentFrame >= animationDecodeState->fields.frameCount) {
        return 1;
    }

    animationBitStream = AllocateBattleScratchpad(sizeof(BattleBitStream));
    frameDecodePassIndex = 0;

    modelMesh = modelAnimationObject->mesh;
    modelSkeleton = modelMesh->skeleton;
    modelAnimationBank = modelMesh->modelAnimationBank;

    animationStreamOffset =
        modelAnimationBank->table.streamOffsets[animationDecodeState->fields.animationId];

    animationStreamStart = &modelAnimationBank->data[animationStreamOffset];

    animationBitStream->cursor.bytePtr =
        &animationStreamStart[animationDecodeState->fields.streamByteOffset];

    animationBitStream->bitOffset = animationDecodeState->fields.streamBitOffset;

    skeletonJoints = modelSkeleton->joints;

    for (
        frameDecodePassIndex = 0;
        frameDecodePassIndex <
            (((animationDecodeState->packedControl >>
               BATTLE_MODEL_ANIMATION_DOUBLE_SPEED_SHIFT) & 1) + 1);
        frameDecodePassIndex++
    ) {
        if (!(animationDecodeState->packedControl &
              BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED) ||
            animationDecodeState->fields.currentFrame == 0) {

            modelSkeleton->rootTranslationX += ReadAnimationTranslationDelta(animationBitStream);
            modelSkeleton->rootTranslationY += ReadAnimationTranslationDelta(animationBitStream);
            modelSkeleton->rootTranslationZ += ReadAnimationTranslationDelta(animationBitStream);

            hasJointScaleData = ReadSignedAnimationBits(animationBitStream, 1);

            packedSkeletonScaleFlag =
                ((u16)hasJointScaleData & 1) <<
                BATTLE_BONE_CONTROL_SCALE_FLAG_SHIFT;

            modelSkeleton->control.packed =
                (modelSkeleton->control.packed &
                 BATTLE_BONE_CONTROL_SCALE_CLEAR_MASK) |
                packedSkeletonScaleFlag;

            if (!((u8)hasJointScaleData & 1)) {
                for (skeletonJointIndex = 0; skeletonJointIndex < modelSkeleton->control.fields.jointCount; skeletonJointIndex++) {
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationX += ReadAnimationRotationDelta(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationY += ReadAnimationRotationDelta(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationZ += ReadAnimationRotationDelta(animationBitStream);
                }
            } else {
                for (skeletonJointIndex = 0; skeletonJointIndex < modelSkeleton->control.fields.jointCount; skeletonJointIndex++) {
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationX += ReadAnimationRotationDelta(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationY += ReadAnimationRotationDelta(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationZ += ReadAnimationRotationDelta(animationBitStream);

                    skeletonJoints[skeletonJointIndex].pose.fields.scaleX = ReadAnimationBoneScale(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.scaleY = ReadAnimationBoneScale(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.scaleZ = ReadAnimationBoneScale(animationBitStream);
                }
            }
        } else {
            modelSkeleton->rootTranslationX +=
                (s16)ReadAnimationTranslationDelta(animationBitStream) / 2;

            modelSkeleton->rootTranslationY +=
                (s16)ReadAnimationTranslationDelta(animationBitStream) / 2;

            modelSkeleton->rootTranslationZ +=
                (s16)ReadAnimationTranslationDelta(animationBitStream) / 2;

            hasJointScaleData = ReadSignedAnimationBits(animationBitStream, 1);

            packedSkeletonScaleFlag =
                ((u16)hasJointScaleData & 1) <<
                BATTLE_BONE_CONTROL_SCALE_FLAG_SHIFT;

            modelSkeleton->control.packed =
                (modelSkeleton->control.packed &
                 BATTLE_BONE_CONTROL_SCALE_CLEAR_MASK) |
                packedSkeletonScaleFlag;

            if (!((u8)hasJointScaleData & 1)) {
                for (skeletonJointIndex = 0; skeletonJointIndex < modelSkeleton->control.fields.jointCount; skeletonJointIndex++) {
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationX +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;

                    skeletonJoints[skeletonJointIndex].pose.fields.rotationY +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;

                    skeletonJoints[skeletonJointIndex].pose.fields.rotationZ +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;
                }
            } else {
                for (skeletonJointIndex = 0; skeletonJointIndex < modelSkeleton->control.fields.jointCount; skeletonJointIndex++) {
                    skeletonJoints[skeletonJointIndex].pose.fields.rotationX +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;

                    skeletonJoints[skeletonJointIndex].pose.fields.rotationY +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;

                    skeletonJoints[skeletonJointIndex].pose.fields.rotationZ +=
                        (s16)ReadAnimationRotationDelta(animationBitStream) / 2;

                    skeletonJoints[skeletonJointIndex].pose.fields.scaleX = ReadAnimationBoneScale(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.scaleY = ReadAnimationBoneScale(animationBitStream);
                    skeletonJoints[skeletonJointIndex].pose.fields.scaleZ = ReadAnimationBoneScale(animationBitStream);
                }
            }
        }

        animationDecodeState->fields.currentFrame++;

        if (animationDecodeState->fields.currentFrame >= animationDecodeState->fields.frameCount) {
            break;
        }
    }

    packedAnimationControl = animationDecodeState->packedControl;

    if (!(packedAnimationControl & BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED) ||
        ((packedAnimationControl & BATTLE_MODEL_ANIMATION_STREAM_COMMIT_MASK) ==
         BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED)) {

        animationDecodeState->fields.streamByteOffset =
            animationBitStream->cursor.lowAddress - (s32)animationStreamStart;

        animationDecodeState->fields.streamBitOffset = animationBitStream->bitOffset;
    }

    packedAnimationControl = animationDecodeState->packedControl;

    nextInterpolationPhaseBits =
        (((((packedAnimationControl >>
             BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_SHIFT) & BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_VALUE_MASK)
           + 1) & 1) <<
         BATTLE_MODEL_ANIMATION_INTERPOLATION_PHASE_SHIFT);

    animationDecodeState->packedControl =
        (packedAnimationControl & BATTLE_MODEL_ANIMATION_PHASE_CLEAR_MASK) |
        nextInterpolationPhaseBits;

    UpdateBattleModelBoneMatrices(modelAnimationObject);
    ReleaseBattleScratchpad(sizeof(BattleBitStream));

    return 0;
}

typedef struct {
    u8 frameCount;
    u8 frameData[1];
} BattleModelAnimationStream;

s32 InitializeBattleModelAnimation(
    BattleAnimationObjectRef *modelAnimationObject,
    union BattleAnimationDecodeState *animationDecodeState,
    s16 animationId
) {
    EffectSkeleton *modelSkeleton;
    union BattleModelAnimationBank *modelAnimationBank;
    s32 animationStreamOffset;
    const BattleModelAnimationStream *stream;
    s32 skeletonJointIndex;
    EffectJoint *skeletonJoint;
    u16 packedAnimationControl;

    modelAnimationBank = modelAnimationObject->mesh->modelAnimationBank;
    animationStreamOffset = modelAnimationBank->table.streamOffsets[animationId];
    stream = (const BattleModelAnimationStream *)&modelAnimationBank->data[animationStreamOffset];

    animationDecodeState->fields.animationId = animationId;
    animationDecodeState->fields.currentFrame = 0;
    animationDecodeState->fields.frameCount = stream->frameCount;
    animationDecodeState->fields.streamByteOffset = sizeof(stream->frameCount);
    animationDecodeState->fields.streamBitOffset = 0;

    packedAnimationControl = animationDecodeState->packedControl;

    animationDecodeState->packedControl =
        packedAnimationControl & BATTLE_MODEL_ANIMATION_PHASE_CLEAR_MASK;

    if (packedAnimationControl & BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED) {
        volatile u8 *storedFrameCount = &animationDecodeState->fields.frameCount;

        animationDecodeState->fields.frameCount = ((*storedFrameCount - 1) << 1) + 1;
    }

    modelSkeleton = modelAnimationObject->mesh->skeleton;

    modelSkeleton->rootTranslationX = 0;
    modelSkeleton->rootTranslationY = 0;
    modelSkeleton->rootTranslationZ = 0;

    skeletonJoint = modelSkeleton->joints;

    for (skeletonJointIndex = 0; skeletonJointIndex < modelSkeleton->control.fields.jointCount; skeletonJointIndex++) {
        skeletonJoint->pose.fields.rotationZ = 0;
        skeletonJoint->pose.fields.rotationY = 0;
        skeletonJoint->pose.fields.rotationX = 0;
        skeletonJoint++;
    }

    return DecodeAndAdvanceBattleModelAnimation(modelAnimationObject, animationDecodeState);
}

s32 GetBattleModelAnimationBaseFrameCount(BattleEffectSlot *slot, s32 animationId) {
    union BattleModelAnimationBank *animationBank = slot->modelAnimation.object.mesh->modelAnimationBank;

    const BattleModelAnimationStream *stream =
        (const BattleModelAnimationStream *)&animationBank->data[animationBank->table.streamOffsets[animationId]];

    return stream->frameCount;
}

s32 AdvanceBattleEntityModelAnimation(BattleEffectSlot *slot) {
    struct EffectAttachment *attachment = slot->attachment;

    if (attachment != NULL) {
        DecodeAndAdvanceBattleModelAnimation(&attachment->animation.object, &attachment->animation.decode);
    }
    return DecodeAndAdvanceBattleModelAnimation(&slot->modelAnimation.object, &slot->modelAnimation.decode);
}

s32 StartBattleEntityModelAnimation(BattleEffectSlot *entitySlot, s32 animationId) {
    BattleScriptState *entityScriptState;
    struct EffectAttachment *modelAttachment;
    s32 speedFlagClearMask;
    s32 packedAnimationState;
    s32 packedStateWithoutSpeedFlags;
    s32 entityModelFlags;
    s32 requestedAnimationId;

    speedFlagClearMask = ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED;
    requestedAnimationId = animationId;
    packedAnimationState = entitySlot->modelAnimation.decode.controlAndStreamByteOffset;
    entityModelFlags = entitySlot->modelFlags;
    packedAnimationState &= speedFlagClearMask;

    speedFlagClearMask = ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED;
    packedStateWithoutSpeedFlags = packedAnimationState & speedFlagClearMask;

    entitySlot->modelAnimation.decode.controlAndStreamByteOffset = packedStateWithoutSpeedFlags;

    if (entityModelFlags & BATTLE_MODEL_FLAG_SPEED_MASK) {
        entityScriptState = entitySlot->scriptState;

        if (entityScriptState->scriptId == entityScriptState->defaultScriptId) {
            if (!(entitySlot->stateFlags.fields.secondaryFlags &
                  BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE)) {
                if (entityModelFlags & BATTLE_MODEL_FLAG_SLOW) {
                    entitySlot->modelAnimation.decode.controlAndStreamByteOffset =
                        packedStateWithoutSpeedFlags | BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED;
                } else if (entityModelFlags & BATTLE_MODEL_FLAG_HASTE) {
                    entitySlot->modelAnimation.decode.controlAndStreamByteOffset =
                        packedStateWithoutSpeedFlags | BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED;
                }
            }
        }
    }

    modelAttachment = entitySlot->attachment;

    if (modelAttachment != 0) {
        modelAttachment->animation.decode.controlAndStreamByteOffset =
            (modelAttachment->animation.decode.controlAndStreamByteOffset &
             ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED) |
            (entitySlot->modelAnimation.decode.controlAndStreamByteOffset &
             BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED);

        modelAttachment->animation.decode.controlAndStreamByteOffset =
            (modelAttachment->animation.decode.controlAndStreamByteOffset &
             ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED) |
            (entitySlot->modelAnimation.decode.controlAndStreamByteOffset &
             BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED);

        InitializeBattleModelAnimation(
            &modelAttachment->animation.object,
            &modelAttachment->animation.decode,
            (s16)requestedAnimationId
        );
    }

    return InitializeBattleModelAnimation(
        &entitySlot->modelAnimation.object,
        &entitySlot->modelAnimation.decode,
        (s16)requestedAnimationId
    );
}

void TransformBattleModelBoneMatrices(BattleAnimationObjectRef *object, MATRIX *transform) {
    EffectSkeleton *skeleton;
    EffectJoint *joint;
    MATRIX *transformMatrix;
    s32 boneIndex;

    transformMatrix = transform;
    skeleton = object->mesh->skeleton;

    boneIndex = 0;
    joint = skeleton->joints;

    while (boneIndex < skeleton->control.fields.jointCount) {
        CompMatrix(transformMatrix, &joint->mtx, &joint->mtx);
        joint++;

        if (!(skeleton->control.fields.jointCount > ++boneIndex)) {
            break;
        }
    }
}

void ApplyBattleEffectCommandResults(void) {
    BattleActionCommand *effectCommand = g_battleEffectCommand;

    ApplyBattleTargetEffectResults(effectCommand->targetResults, effectCommand->targetResultCount);
}

void ApplyCurrentBattleTargetEffectResultAndAdvance(void) {
    ApplyBattleTargetEffectResult(g_battleEffectTargetResultCursor++);
    g_battleEffectTargetSlotIndex = g_battleEffectTargetResultCursor->primary.slotIndex;
}

void ApplyCurrentBattleTargetEffectResult(void) {
    ApplyBattleTargetEffectResult(g_battleEffectTargetResultCursor);
}

s32 GetBattleEffectLastCommandIndex(void) {
    return g_battleEffectCommand->lastRelativeEntryIndex;
}

s32 GetCurrentBattleTargetCriticalHitFlag(void) {
    return g_battleEffectTargetResultCursor->primary.outcomeFlags & BATTLE_RESULT_OUTCOME_CRITICAL_HIT;
}

s32 DidBattleActionMissCurrentTarget(void) {
    return g_battleEffectTargetResultCursor->primary.outcomeFlags & BATTLE_RESULT_OUTCOME_MISS;
}

s32 GetCurrentBattleTargetHitAnimationId(void) {
    return g_battleEffectTargetResultCursor->primary.hitAnimationId;
}

s32 HandleBattleCoverOrAllowHitReaction(void) {
    BattleEntityEffect *primaryEffect = &g_battleEffectTargetResultCursor->primary;

    if (primaryEffect->outcomeFlags & BATTLE_RESULT_OUTCOME_COVER) {
        StartPhysicalAttackCoverAnimation(primaryEffect);
        return 0;
    }
    return 1;
}

s32 IsBattleEffectActorAnimationPending(void) {
    return IsBattleEntityAnimationPending(g_battleEffectActorSlot, BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK,
                                          BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED);
}

s32 IsAnyBattleEffectTargetAnimationPending(void) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        if (((g_battleEffectPrimaryTargetMask | g_battleEffectSecondaryTargetMask) >> slotIndex) & 1) {
            if (IsBattleEntityAnimationPending(&g_battleEntitySlots[slotIndex], BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK,
                                               BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK)) {
                return 1;
            }
        }
    }
    return 0;
}

s32 IsBattleEffectActorOrTargetAnimationPending(void) {
    if (IsBattleEffectActorAnimationPending()) {
        return 1;
    }
    return IsAnyBattleEffectTargetAnimationPending();
}

s32 IsBattleActionEffectPlaybackPending(void) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        BattleEffectSlot *slot = &g_battleEntitySlots[slotIndex];

        if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
            slot->modelAnimation.object.mesh != slot->modelAnimation.alternateMesh) {
            return 1;
        }
    }
    return g_battleActionEffectTaskPoolPtr != NULL ||
           g_battleCameraAnimationFlags.bytes.activeMask != 0 ||
           GetBattleSoundActiveMaskAndFlags() != 0;
}

void EndBattleActionCameraAndRestoreStatusVisuals(void) {
    s32 slotIndex;

    if (g_battleActionCameraMode != BATTLE_CAMERA_MODE_PRESERVE_ANIMATION &&
        (g_battleCameraAnimationFlags.value != 0 ||
         (g_battleTargetProjectionAndCameraFlags & BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG))) {
        g_battleCameraAnimationFlags.value = 0;
        g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
    }

    g_battleTargetProjectionAndCameraFlags &= ~BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        g_battleEntitySlots[slotIndex].stateFlags.fields.flags &=
            ~(BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COLOR | BATTLE_SLOT_FLAG_SUPPRESS_FLOAT_HEIGHT |
              BATTLE_SLOT_FLAG_SUPPRESS_STATUS_ROTATION | BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COUNTDOWN);
    }
}

void BeginBattleCameraSequenceControl(void) {
    g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
    g_battleCameraAnimationFlags.value = 0;
}

void RequestBattleEffectOverlayLoad(s32 effectId, u8 *destination) {
    ClearBattleOverlayLoadRegion(destination);
    RequestCompressedBattleResourceLoad(effectId + BATTLE_EFFECT_OVERLAY_FILE_ID_BASE, destination);
    FlushInstructionCache();
}

void QueuePendingBattleActionNameMessage(void) {
    s32 messageDuration;
    u8 *displayName;

    if (g_battlePendingActionDisplayName == 0) {
        return;
    }

    messageDuration = g_gameState.config.battleMsgSpeed;
    displayName = g_battleEffectCommand->displayName;
    messageDuration = messageDuration * BATTLE_ACTION_MESSAGE_DURATION_STEP +
                      BATTLE_ACTION_MESSAGE_DURATION_STEP;
    CreateAndQueueBattleMessageTask(displayName, messageDuration, BATTLE_MESSAGE_PRIORITY_ACTION, 0);
    g_battlePendingActionDisplayName = 0;
}

/* Angelo commands assume at least one active party slot. */
void InitializeBattleEffectOverlayContext(void) {
    s32 slotIndex;
    u8 actorSlotIndex;
    BattleEffectOverlayContext *context;

    if (g_battleEffectCommand->commandType == BATTLE_COMMAND_TYPE_ANGELO) {
        for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
            if (g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                actorSlotIndex = slotIndex;
                if (g_battleEntitySlots[slotIndex].entityId == CHAR_RINOA) {
                    break;
                }
            }
        }
    } else {
        actorSlotIndex = g_battleEffectCommand->actorSlotIndex;
    }

    InitializeBattleActorTargetTransforms(actorSlotIndex,
        g_battleEffectSecondaryTargetMask ? g_battleEffectSecondaryTargetMask : g_battleEffectPrimaryTargetMask);

    if (g_battleEffectSecondaryTargetMask != 0) {
        for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
            if ((g_battleEffectPrimaryTargetMask >> slotIndex) & 1) {
                g_battleActionTargetSlotIndex = slotIndex;
            }
        }
    }

    context = &g_battleEffectOverlayContext;
    context->actorSlotIndex = g_battleEffectCommand->actorSlotIndex;
    context->flags = g_battleEffectOverlayInitialFlags;
    context->primaryTargetMask = g_battleEffectPrimaryTargetMask;
    context->command = g_battleEffectCommand;
    context->result = 0;
    context->unk0B = 0;
}

void ClearBattleModelPetrifyAndZombieFlags(BattleEffectSlot *slot) {
    s32 previousModelFlags = slot->modelFlags;
    slot->modelFlags = previousModelFlags & ~(BATTLE_MODEL_FLAG_PETRIFY | BATTLE_MODEL_FLAG_ZOMBIE);
    ApplyBattleEntityModelFlags(slot, previousModelFlags);
}

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *firstSlot;
    u16 scriptFlagsToSet;
} BattleLinkedScriptFlagsTask;

s32 ApplyBattleLinkedSlotScriptFlagsTask(BattleTaskHeader *taskHeader) {
    BattleLinkedScriptFlagsTask *task = (BattleLinkedScriptFlagsTask *)taskHeader;
    BattleEffectSlot *firstSlot;
    BattleEffectSlot *slot;

    firstSlot = task->firstSlot;
    slot = firstSlot;
    do {
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            BattleScriptState *scriptState = slot->scriptState;
            scriptState->flags |= task->scriptFlagsToSet;
        }
        slot = slot->linkedSlot;
        if (slot == firstSlot) {
            break;
        }
    } while (slot != NULL);
    return BATTLE_TASK_FINISHED;
}

/* A linked actor requires one free shared task at each script signal. */
s32 UpdateBattleActionEffectSequence(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry;
    BattleEffectSlot *protectedSlot;
    BattleEffectSlot *coveringSlot;
    BattleLinkedScriptFlagsTask *linkedTask;
    BattleScriptState *scriptState;
    u16 scriptFlags;
    s32 animationPending;
    s16 coveringBaseX;
    s16 coveringBaseZ;
    BattleEffectSlot *slotBase;

    queueEntry = handler->queueEntry;

    switch (handler->state) {
    case BATTLE_ACTION_EFFECT_STATE_INIT:
        g_battleActionCameraRequested = ShouldRequestBattleActionCamera(
            g_battleEffectCommand,
            g_battleEffectPrimaryTargetMask
        );

        handler->state++;

    case BATTLE_ACTION_EFFECT_STATE_WAIT_READY:
        if (g_battleActionCameraRequested != 0) {
            animationPending = IsAnyBattleEntityAnimationPending(BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED);
        } else {
            animationPending = IsBattleEffectActorOrTargetAnimationPending();
        }

        if (animationPending != 0) {
            break;
        }

        handler->state++;

    case BATTLE_ACTION_EFFECT_STATE_START:
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        InitializeBattleEffectOverlayContext();

        {
            BattleActionCommand *command;

            command = g_battleEffectCommand;

            if (command->commandType == BATTLE_COMMAND_DUEL) {
                if (command->abilityId == BATTLE_DUEL_START_SEQUENCE) {
                    g_battleEffectOverlayContext.operation = BATTLE_ACTION_OVERLAY_START;
                }
            } else if (command->commandType == BATTLE_COMMAND_SHOT) {
                g_battleEffectOverlayContext.operation = BATTLE_ACTION_OVERLAY_START;
            }
        }

        g_battleEffectActorSlot->modelFlags &= ~BATTLE_MODEL_FLAG_ACTION_READY;

        StartBattleAnimationScript(
            g_battleEffectActorSlot,
            g_battleEffectCommand->animationSequenceId
        );

        StartBattleActionCamera(
            g_battleEffectCommand,
            g_battleActionCameraRequested
        );

        RequestBattleEffectOverlayLoad(
            g_battleEffectCommand->effectId,
            (u8 *)func_801A0000
        );

        goto advance;

    case BATTLE_ACTION_EFFECT_STATE_WAIT_LOAD:
        if (g_battleModelEffectTaskCount != 0) {
            if ((g_battleStateFlags & BATTLE_ACTION_FLAG_DRAW_STOCK) == 0) {
                break;
            }
        }

        if (g_battleResourceLoadResult < 0) {
            break;
        }

        if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            break;
        }

        if (g_battleEffectActorSlot->linkedSlot == NULL) {
            scriptState = g_battleEffectActorSlot->scriptState;
            scriptFlags = scriptState->flags;
            scriptFlags |= BATTLE_SCRIPT_FLAG_EFFECT_RESOURCES_READY;
            goto storeScriptFlags;
        }

        linkedTask = AllocateBattleSharedTask(ApplyBattleLinkedSlotScriptFlagsTask);
        linkedTask->scriptFlagsToSet = BATTLE_SCRIPT_FLAG_EFFECT_RESOURCES_READY;
        linkedTask->firstSlot = g_battleEffectActorSlot;
        goto advance;

    case BATTLE_ACTION_EFFECT_STATE_WAIT_SCRIPT:
        if (g_battleModelEffectTaskCount != 0 &&
            !(g_battleStateFlags & BATTLE_ACTION_FLAG_DRAW_STOCK)) {
            break;
        }

        if (!(g_battleEffectActorSlot->scriptState->flags & BATTLE_SCRIPT_FLAG_EFFECT_START_SIGNAL)) {
            break;
        }

        handler->state++;

        if (g_battleEffectSecondaryTargetMask != 0) {
            BattleEffectSlot *activeCoverSlot;
            BattleEffectSlot *coveredTargetSlot;
            BattleEffectSlot *coverSlots;

            coverSlots = g_battleEntitySlots;
            activeCoverSlot = &coverSlots[g_battleActionTargetSlotIndex];
            coveredTargetSlot = &coverSlots[g_battleEffectProtectedSlotIndex];

            activeCoverSlot->pos.vx = coveredTargetSlot->basePosition.vx;
            activeCoverSlot->pos.vz = coveredTargetSlot->basePosition.vz;
            coveredTargetSlot->pos.vz = coveredTargetSlot->basePosition.vz + BATTLE_COVER_STEP_DISTANCE;

            StartBattleAnimationScript(activeCoverSlot, BATTLE_ANIMATION_SEQUENCE_EFFECT_COVER);
            break;
        }

    case BATTLE_ACTION_EFFECT_STATE_EXECUTE:
        g_battleEffectActorSlot->scriptState->flags &= ~BATTLE_SCRIPT_FLAG_EFFECT_START_SIGNAL;

        if (g_battleStateFlags & BATTLE_ACTION_FLAG_DRAW_STOCK) {
            g_battleStateFlags &= ~BATTLE_ACTION_FLAG_DRAW_STOCK;

            if (g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] >= 0) {
                g_battleCameraAnimationFlags.value |= BATTLE_CAMERA_ANIMATION_ACTION_FLAG;
            }
        }

        {
            BattleActionCommand *command;

            command = g_battleEffectCommand;

            if (command->commandType == BATTLE_COMMAND_MAGIC ||
                command->commandType == BATTLE_COMMAND_DRAW) {
                if (g_battleEffectActorSlot->entityId >= BATTLE_PARTY_MODEL_ID_LIMIT) {
                    g_battleStateFlags |= BATTLE_STATE_FLAG_ENEMY_MAGIC_OR_DRAW;
                }
            }
        }

        g_battleActionEffectTaskPoolPtr = func_801A0000(&g_battleEffectOverlayContext);

        {
            BattleActionCommand *command;

            command = g_battleEffectCommand;

            if (command->commandType == BATTLE_COMMAND_TYPE_GF_SUMMON) {
                StartBattleGfBoost(
                    g_battleSystem.gfBoostEnabled,
                    command->abilityId
                );
            }
        }

        g_battleActionPostOverlayFrames = 0;
        goto advance;

    case BATTLE_ACTION_EFFECT_STATE_WAIT_COMPLETION:
    {
        BattleActionCommand *command;

        command = g_battleEffectCommand;

        if (command->abilityId == BATTLE_RENZOKUKEN_WITH_FINISHER) {
            if (g_battleActionEffectTaskPoolPtr != NULL) {
                break;
            }

            handler->state++;
            break;
        }

        if (command->commandType == BATTLE_COMMAND_DUEL ||
            command->commandType == BATTLE_COMMAND_SHOT) {
            if (g_battleEffectOverlayContext.result != BATTLE_ACTION_OVERLAY_READY) {
                break;
            }

            goto advance;
        }
    }

        if (IsBattleActionEffectPlaybackPending() != 0) {
            if (g_battleActionEffectTaskPoolPtr != NULL) {
                break;
            }

            g_battleActionPostOverlayFrames++;

            if ((s16)g_battleActionPostOverlayFrames < BATTLE_EFFECT_SOUND_TIMEOUT_FRAMES) {
                break;
            }

            sndCmdF1();
            break;
        }

        EndBattleActionCameraAndRestoreStatusVisuals();

        if (!(g_battleEffectOverlayContext.flags & BATTLE_EFFECT_CONTEXT_KEEP_ACTION_ACTIVE)) {
            g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        }

        if (g_battleEffectSecondaryTargetMask == 0) {
            goto advance;
        }

        slotBase = g_battleEntitySlots;
        coveringSlot = &slotBase[g_battleActionTargetSlotIndex];

        coveringBaseX = coveringSlot->basePosition.vx;
        coveringBaseZ = coveringSlot->basePosition.vz;

        protectedSlot = &slotBase[g_battleEffectProtectedSlotIndex];

        coveringSlot->pos.vx = coveringBaseX;
        coveringSlot->pos.vz = coveringBaseZ;
        protectedSlot->pos.vz = protectedSlot->basePosition.vz;

        scriptState = coveringSlot->scriptState;
        scriptFlags = scriptState->flags;
        scriptFlags |= BATTLE_SCRIPT_FLAG_EFFECT_FINISHED;

storeScriptFlags:
        scriptState->flags = scriptFlags;

advance:
        handler->state++;
        break;

    case BATTLE_ACTION_EFFECT_STATE_FINISH:
        g_battleStateFlags &= ~BATTLE_STATE_FLAG_ENEMY_MAGIC_OR_DRAW;

        if (g_battleEffectActorSlot->linkedSlot == NULL) {
            g_battleEffectActorSlot->scriptState->flags |= BATTLE_SCRIPT_FLAG_EFFECT_FINISHED;
        } else {
            linkedTask = AllocateBattleSharedTask(ApplyBattleLinkedSlotScriptFlagsTask);
            linkedTask->scriptFlagsToSet = BATTLE_SCRIPT_FLAG_EFFECT_FINISHED;
            linkedTask->firstSlot = g_battleEffectActorSlot;
        }

        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleQueuedMagicEffect(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;
    BattleEffectOverlayContext *context;
    BattleEffectSlot *actorSlot;
    u16 postOverlayFrames;

    switch (task->state) {
    case BATTLE_QUEUED_MAGIC_WAIT_FOR_ANIMATIONS:
        if (IsBattleEffectActorOrTargetAnimationPending() != 0) {
            break;
        }
        task->state++;

    case BATTLE_QUEUED_MAGIC_START_OVERLAY:
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        InitializeBattleEffectOverlayContext();

        context = &g_battleEffectOverlayContext;
        context->flags |= BATTLE_EFFECT_CONTEXT_QUEUED_MAGIC;
        actorSlot = g_battleEffectActorSlot;
        ResetBattleEntityDefaultRotation(actorSlot);

        g_battleActionEffectTaskPoolPtr = func_801A0000(context);
        g_battleQueuedMagicPostOverlayFrames = 0;
        task->state++;
        break;

    case BATTLE_QUEUED_MAGIC_WAIT_FOR_COMPLETION:
        if (IsBattleActionEffectPlaybackPending() == 0) {
            EndBattleActionCameraAndRestoreStatusVisuals();
            g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
            queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            return BATTLE_TASK_FINISHED;
        }

        if (g_battleActionEffectTaskPoolPtr != NULL) {
            break;
        }
        postOverlayFrames = g_battleQueuedMagicPostOverlayFrames;
        postOverlayFrames++;
        g_battleQueuedMagicPostOverlayFrames = postOverlayFrames;
        if ((s16)postOverlayFrames < BATTLE_EFFECT_SOUND_TIMEOUT_FRAMES) {
            break;
        }
        sndCmdF1();
        break;
    }
    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleEffectOverlayWithoutActorAnimation(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry;
    BattleEffectSlot *actorSlot;

    queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_EFFECT_OVERLAY_WAIT_FOR_ENTITIES:
        if (IsAnyBattleEntityAnimationPending(
                BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK,
                BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) != 0) {
            break;
        }

        task->state++;

    case BATTLE_EFFECT_OVERLAY_REQUEST_LOAD:
        RequestBattleEffectOverlayLoad(
            g_battleEffectCommand->effectId,
            (u8 *)func_801A0000
        );

        task->state++;
        break;

    case BATTLE_EFFECT_OVERLAY_WAIT_FOR_LOAD:
        if (g_battleResourceLoadResult < 0) {
            break;
        }

        if (g_battleModelEffectTaskCount != 0) {
            break;
        }

        task->state++;
        break;

    case BATTLE_EFFECT_OVERLAY_START:
        QueuePendingBattleActionNameMessage();
        InitializeBattleEffectOverlayContext();

        actorSlot = g_battleEffectActorSlot;
        ResetBattleEntityDefaultRotation(actorSlot);

        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = BATTLE_CAMERA_SELECTION_NONE;
        g_battleActionEffectTaskPoolPtr = func_801A0000(&g_battleEffectOverlayContext);
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;

        task->state++;
        break;

    case BATTLE_EFFECT_OVERLAY_WAIT_FOR_COMPLETION:
        if (IsBattleActionEffectPlaybackPending() != 0) {
            break;
        }

        EndBattleActionCameraAndRestoreStatusVisuals();

        g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;

        queueEntry->priorityAndState =
            BATTLE_ACTION_QUEUE_ENTRY_FINISHED;

        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleGFSummonSequence(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry;

    queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_GF_SUMMON_STATE_WAIT_READY:
        if (IsAnyBattleEntityAnimationPending(
                BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK,
                BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) != 0) {
            break;
        }

        if (GetBattleSoundActiveMaskAndFlags() != 0) {
            break;
        }

        task->state++;

    case BATTLE_GF_SUMMON_STATE_START: {
        s32 slotIndex;
        u8 cameraAnimationId;

        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;

        InitializeBattleEffectOverlayContext();

        g_battleEffectActorSlot->modelFlags &= ~BATTLE_MODEL_FLAG_USE_ACTION_READY_SCRIPT;

        slotIndex = 0;

        StartBattleAnimationScript(g_battleEffectActorSlot, g_battleEffectCommand->animationSequenceId);

        cameraAnimationId = ((u32)NextSharedRandom15Bit() % BATTLE_GF_SUMMON_CAMERA_VARIANT_COUNT) |
            BATTLE_GF_SUMMON_CAMERA_START_BASE;

        StartBattleCameraAnimation(g_battleEffectActorSlot->modelResource->cameraAnimationCollection,
            g_battleGfCameraAnimationId = cameraAnimationId);

        g_battleGfFadedPartyMask = 0;

        for (; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
            if (&g_battleEntitySlots[slotIndex] != g_battleEffectActorSlot) {
                if (g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                    StartBattleEntityEffect(&g_battleEntitySlots[slotIndex], BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT);

                    g_battleGfFadedPartyMask |= 1 << slotIndex;
                }
            }
        }

        RequestBattleEffectOverlayLoad(g_battleEffectCommand->effectId, (u8 *)func_801A0000);

        task->state++;
        D_800F167E = 0;

        return BATTLE_TASK_RUNNING;
    }

    case BATTLE_GF_SUMMON_STATE_WAIT_DATA: {
        BattleEffectSlot *summoner;
        s32 slotIndex;

        if (g_battleResourceLoadResult < 0) {
            break;
        }

        if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            break;
        }

        summoner = g_battleEffectActorSlot;
        slotIndex = summoner - g_battleEntitySlots;

        summoner->scriptState->flags |= BATTLE_SCRIPT_FLAG_EFFECT_RESOURCES_READY;

        g_battleSampleBankSlot = slotIndex;

        if (g_battleSampleBankSlot >= BATTLE_GF_SUMMON_AUDIO_SLOT_COUNT) {
            g_battleSampleBankSlot = BATTLE_GF_SUMMON_LAST_AUDIO_SLOT;
        }

        task->state++;
        break;
    }

    case BATTLE_GF_SUMMON_STATE_START_CINEMATIC:
        if (g_battleModelEffectTaskCount != 0) {
            break;
        }

        if (!(g_battleEffectActorSlot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDDEN)) {
            break;
        }

        sndCmdF1();

        {
            BattleEffectSlot *summoner;

            summoner = g_battleEffectActorSlot;
            summoner->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE;
            summoner->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_ACTIVE;
            summoner->scriptState->flags &= ~BATTLE_SCRIPT_FLAG_EFFECT_START_SIGNAL;
            summoner->modelAnimation.object.state = BATTLE_MODEL_ANIMATION_STATE_UNLOADED;
        }

        if (g_battleActionActorSlotIndex != BATTLE_PARTY_LAST_SLOT_INDEX &&
            (g_battleGfFadedPartyMask & BATTLE_PARTY_LAST_SLOT_MASK)) {
            s32 modelBufferSize = (s32)g_battlePartyModelBufferSize;

            MoveBattleBuffer(&g_battlePartyModelBuffers[g_battleActionActorSlotIndex * modelBufferSize],
                &g_battlePartyModelBuffers[BATTLE_PARTY_LAST_SLOT_INDEX * modelBufferSize],
                modelBufferSize);

            g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_ACTIVE;
        }

        MoveBattleBuffer((u8 *)EnterRelocatedBattleEffectOverlay, (u8 *)func_801A0000, BATTLE_GF_SUMMON_OVERLAY_SIZE);

        g_battleActionEffectTaskPoolPtr = EnterRelocatedBattleEffectOverlay(&g_battleEffectOverlayContext);

        if (g_battleEffectCommand->commandType == BATTLE_COMMAND_TYPE_GF_SUMMON) {
            StartBattleGfBoost(g_battleSystem.gfBoostEnabled, g_battleEffectCommand->abilityId);
        }

        task->state++;

    case BATTLE_GF_SUMMON_STATE_WAIT_CINEMATIC:
        if (IsBattleActionEffectPlaybackPending() != 0) {
            break;
        }

        if (g_battleActionActorSlotIndex != BATTLE_PARTY_LAST_SLOT_INDEX &&
            (g_battleGfFadedPartyMask & BATTLE_PARTY_LAST_SLOT_MASK)) {
            s32 modelBufferSize = (s32)g_battlePartyModelBufferSize;

            MoveBattleBuffer(&g_battlePartyModelBuffers[BATTLE_PARTY_LAST_SLOT_INDEX * modelBufferSize],
                &g_battlePartyModelBuffers[g_battleActionActorSlotIndex * modelBufferSize],
                modelBufferSize);

            g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].stateFlags.fields.flags |= BATTLE_SLOT_FLAG_ACTIVE;
        }

        {
            BattleEffectSlot *summoner;
            s32 slotIndex;

            summoner = g_battleEffectActorSlot;
            slotIndex = summoner - g_battleEntitySlots;

            QueueBattleModelResourceLoad(summoner->entityId, slotIndex, NULL);
        }

        task->state++;

    case BATTLE_GF_SUMMON_STATE_WAIT_SUMMONER_MODEL:
        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }

        {
            BattleEffectSlot *summoner;
            s32 slotIndex;

            summoner = g_battleEffectActorSlot;
            slotIndex = summoner - g_battleEntitySlots;

            QueueBattleModelResourceLoad(summoner->entityId | BATTLE_MODEL_RESOURCE_LOAD_SECONDARY, slotIndex, NULL);
        }

        task->state++;

    case BATTLE_GF_SUMMON_STATE_WAIT_SUMMONER_SECONDARY_MODEL: {
        u8 *restoreSlotIndex;
        s32 slotIndex;

        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }

        ClearBattleModelPetrifyAndZombieFlags(g_battleEffectActorSlot);

        slotIndex = g_battleEffectActorSlot - g_battleEntitySlots;

        restoreSlotIndex = &g_battleGfRestoreSlotIndex;
        g_battleGfRestoreSlotIndex = slotIndex;

        slotIndex = ((u8)slotIndex < BATTLE_PARTY_LAST_SLOT_INDEX) ? slotIndex + 1 : slotIndex - 1;

        *restoreSlotIndex = slotIndex;

        if (g_battleEntitySlots[g_battleGfRestoreSlotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            QueueBattleModelResourceLoad(g_battleEntitySlots[g_battleGfRestoreSlotIndex].entityId | BATTLE_MODEL_RESOURCE_LOAD_SECONDARY,
                g_battleGfRestoreSlotIndex, NULL);
        }

        task->state++;
    }

    case BATTLE_GF_SUMMON_STATE_RESTORE_PARTY: {
        BattleEffectSlot *slots;
        BattleEffectSlot *restoreSlot;
        s32 slotIndex;
        s32 defaultScriptId;

        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }

        slots = g_battleEntitySlots;
        restoreSlot = &slots[g_battleGfRestoreSlotIndex];

        if (restoreSlot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            restoreSlot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE;

            defaultScriptId = GetDefaultBattleAnimationScriptId(restoreSlot);
            StartBattleAnimationScript(&slots[g_battleGfRestoreSlotIndex],
                defaultScriptId | BATTLE_SCRIPT_REQUEST_FLAG_FORCE);
        }

        for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
            if (&slots[slotIndex] != g_battleEffectActorSlot) {
                if (slots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                    slots[slotIndex].stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_HIDDEN;

                    if (g_battleEffectOverlayContext.result != BATTLE_GF_SUMMON_RESULT_RETURN_TO_IDLE) {
                        StartBattleEntityEffect(&slots[slotIndex], BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_LINEAR_FADE_IN);
                    } else {
                        slots[slotIndex].shadowColorCode.channels = g_battleDefaultShadowColorCode;
                    }
                }
            }
        }

        {
            BattleEffectSlot *summoner;

            summoner = g_battleEffectActorSlot;
            summoner->stateFlags.fields.flags &=
                ~(BATTLE_SLOT_FLAG_HIDDEN | BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE);
            summoner->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_ACTIVE;
            summoner->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE;
        }

        if (g_battleEffectOverlayContext.result != BATTLE_GF_SUMMON_RESULT_RETURN_TO_IDLE) {
            StartBattleAnimationScript(g_battleEffectActorSlot, BATTLE_ANIMATION_SCRIPT_GF_SUMMON_RETURN);

            StartBattleCameraAnimation(g_battleEffectActorSlot->modelResource->cameraAnimationCollection,
                g_battleGfCameraAnimationId + BATTLE_GF_SUMMON_CAMERA_RETURN_OFFSET);
        } else {
            g_battleEffectActorSlot->scriptState->localPosition.fields.offsetZ = 0;

            StartBattleAnimationScript(g_battleEffectActorSlot, BATTLE_ANIMATION_SCRIPT_IDLE);

            RefreshBattlePartyModelAnimationScript(g_battleEffectActorSlot);
        }

        task->state++;
        break;
    }

    case BATTLE_GF_SUMMON_STATE_WAIT_CAMERA:
        if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            break;
        }

        EndBattleActionCameraAndRestoreStatusVisuals();

        task->state++;
        break;

    case BATTLE_GF_SUMMON_STATE_FINISH:
        if (g_battleEffectOverlayContext.result == BATTLE_GF_SUMMON_RESULT_APPLY_ACTION_RECORDS) {
            QueueBattleSharedSoundEffect(BATTLE_SFX_ID_GF_SUMMON_FINISH_87, BATTLE_SFX_NO_KEY_ON_MASK,
                BATTLE_SFX_CENTER_PAN);

            QueueBattleSharedSoundEffect(BATTLE_SFX_ID_GF_SUMMON_FINISH_88, BATTLE_SFX_NO_KEY_ON_MASK,
                BATTLE_SFX_CENTER_PAN);

            ApplyBattleEffectCommandResults();
        }

        g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;

        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;

        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

static inline BattleEffectHandlerState *GetBattleEffectHandler(BattleTaskHeader *taskHeader) {
    return (BattleEffectHandlerState *)taskHeader;
}

s32 UpdateBattleAttackPartyModelFadeSequence(BattleTaskHeader *taskHeader) {
    BattleActionQueueEntry *queueEntry = GetBattleEffectHandler(taskHeader)->queueEntry;
    s32 slotIndex;

    g_battleLastActionActorSlotIndex = BATTLE_PARTY_FADE_ATTACK_NO_ACTOR;

    switch (GetBattleEffectHandler(taskHeader)->state) {
    case BATTLE_PARTY_FADE_ATTACK_WAIT_READY:
        if (IsAnyBattleEntityAnimationPending(
                BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED) != 0) {
            break;
        }
        if (GetBattleSoundActiveMaskAndFlags() != 0) {
            break;
        }
        GetBattleEffectHandler(taskHeader)->state++;

    case BATTLE_PARTY_FADE_ATTACK_REQUEST_OVERLAY: {
        BattleActionCommand *command = g_battleEffectCommand;

        if ((u32)(command->abilityId - BATTLE_PARTY_FADE_ATTACK_HIDDEN_NAME_FIRST) >=
            BATTLE_PARTY_FADE_ATTACK_HIDDEN_NAME_COUNT) {
            QueuePendingBattleActionNameMessage();
        }

        slotIndex = 0;
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        g_battleStateFlags |= BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        InitializeBattleEffectOverlayContext();

        g_battleAttackFadedPartyMask = 0;
        do {
            if (g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                StartBattleEntityEffect(&g_battleEntitySlots[slotIndex], BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT);
                g_battleAttackFadedPartyMask |= 1 << slotIndex;
            }
            slotIndex++;
        } while (slotIndex < BATTLE_PARTY_SLOT_COUNT);

        QueueBattleSharedSoundEffect(BATTLE_PARTY_FADE_ATTACK_SFX_FIRST,
            BATTLE_SFX_NO_KEY_ON_MASK, BATTLE_SFX_CENTER_PAN);
        QueueBattleSharedSoundEffect(BATTLE_PARTY_FADE_ATTACK_SFX_SECOND,
            BATTLE_SFX_NO_KEY_ON_MASK, BATTLE_SFX_CENTER_PAN);
        RequestBattleEffectOverlayLoad(g_battleEffectCommand->effectId, (u8 *)func_801A0000);

        GetBattleEffectHandler(taskHeader)->state++;
        break;
    }

    case BATTLE_PARTY_FADE_ATTACK_WAIT_FOR_LOAD_AND_FADE: {
        u8 fadedPartyMask;

        if (g_battleResourceLoadResult < 0) {
            break;
        }

        slotIndex = 0;
        fadedPartyMask = g_battleAttackFadedPartyMask;
        do {
            if ((fadedPartyMask >> slotIndex) & 1) {
                if (!(g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDDEN)) {
                    return BATTLE_TASK_RUNNING;
                }
            }
            slotIndex++;
        } while (slotIndex < BATTLE_PARTY_SLOT_COUNT);

        sndCmdF1();
        if (g_battleAttackFadedPartyMask & BATTLE_PARTY_LAST_SLOT_MASK) {
            g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].modelAnimation.object.state =
                BATTLE_MODEL_ANIMATION_STATE_UNLOADED;
            g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_ACTIVE;
        }

        MoveBattleBuffer((u8 *)EnterRelocatedBattleEffectOverlay, (u8 *)func_801A0000, BATTLE_PARTY_FADE_ATTACK_OVERLAY_SIZE);
        g_battleSampleBankSlot = BATTLE_PARTY_FADE_ATTACK_SAMPLE_BANK;
        g_battleActionEffectTaskPoolPtr = EnterRelocatedBattleEffectOverlay(&g_battleEffectOverlayContext);
        GetBattleEffectHandler(taskHeader)->state++;
        break;
    }

    case BATTLE_PARTY_FADE_ATTACK_WAIT_FOR_PLAYBACK:
        if (IsBattleActionEffectPlaybackPending() != 0) {
            break;
        }
        GetBattleEffectHandler(taskHeader)->state++;

    case BATTLE_PARTY_FADE_ATTACK_RELOAD_LAST_MODEL:
        if (g_battleAttackFadedPartyMask & BATTLE_PARTY_LAST_SLOT_MASK) {
            QueueBattleModelResourceLoad(g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].entityId,
                BATTLE_PARTY_LAST_SLOT_INDEX, NULL);
        }
        GetBattleEffectHandler(taskHeader)->state++;

    case BATTLE_PARTY_FADE_ATTACK_RELOAD_LAST_SECONDARY:
        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }
        if (g_battleAttackFadedPartyMask & BATTLE_PARTY_LAST_SLOT_MASK) {
            ClearBattleModelPetrifyAndZombieFlags(&g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX]);
            QueueBattleModelResourceLoad(
                g_battleEntitySlots[BATTLE_PARTY_LAST_SLOT_INDEX].entityId | BATTLE_MODEL_RESOURCE_LOAD_SECONDARY,
                BATTLE_PARTY_LAST_SLOT_INDEX, NULL);
        }
        GetBattleEffectHandler(taskHeader)->state++;

    case BATTLE_PARTY_FADE_ATTACK_RELOAD_MIDDLE_SECONDARY:
        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }
        if (g_battleAttackFadedPartyMask & BATTLE_PARTY_MIDDLE_SLOT_MASK) {
            QueueBattleModelResourceLoad(
                g_battleEntitySlots[BATTLE_PARTY_MIDDLE_SLOT_INDEX].entityId | BATTLE_MODEL_RESOURCE_LOAD_SECONDARY,
                BATTLE_PARTY_MIDDLE_SLOT_INDEX, NULL);
        }
        GetBattleEffectHandler(taskHeader)->state++;

    case BATTLE_PARTY_FADE_ATTACK_RESTORE_PARTY: {
        s32 defaultScriptId;

        if (UpdateBattleModelResourceLoad() != 0) {
            break;
        }

        slotIndex = 0;
        do {
            if ((g_battleAttackFadedPartyMask >> slotIndex) & 1) {
                g_battleEntitySlots[slotIndex].stateFlags.fields.flags |= BATTLE_SLOT_FLAG_ACTIVE;
                defaultScriptId = GetDefaultBattleAnimationScriptId(&g_battleEntitySlots[slotIndex]);
                StartBattleAnimationScript(&g_battleEntitySlots[slotIndex], defaultScriptId | BATTLE_SCRIPT_REQUEST_FLAG_FORCE);
                StartBattleEntityEffect(&g_battleEntitySlots[slotIndex], BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_LINEAR_FADE_IN);
            }
            slotIndex++;
        } while (slotIndex < BATTLE_PARTY_SLOT_COUNT);

        EndBattleActionCameraAndRestoreStatusVisuals();
        g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }
    }
    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleActionWithoutEffectOverlay(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_ACTION_NO_OVERLAY_SELECT_CAMERA:
        g_battleActionCameraRequested =
            ShouldRequestBattleActionCamera(g_battleEffectCommand, g_battleEffectPrimaryTargetMask);
        task->state++;

    case BATTLE_ACTION_NO_OVERLAY_WAIT_FOR_ANIMATIONS: {
        s32 animationPending;

        if (g_battleActionCameraRequested != 0) {
            animationPending = IsAnyBattleEntityAnimationPending(
                BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED);
        } else {
            animationPending = IsBattleEffectActorOrTargetAnimationPending();
        }
        if (animationPending != 0) {
            break;
        }
        task->state++;
    }

    case BATTLE_ACTION_NO_OVERLAY_START: {
        BattleEffectSlot *actorSlot;
        BattleActionCommand *command;

        InitializeBattleEffectOverlayContext();
        actorSlot = g_battleEffectActorSlot;
        command = g_battleEffectCommand;
        actorSlot->modelFlags &= ~BATTLE_MODEL_FLAG_USE_ACTION_READY_SCRIPT;

        if (command->animationSequenceId != 0) {
            StartBattleAnimationScript(actorSlot, command->animationSequenceId);
        } else {
            ApplyBattleEffectCommandResults();
        }
        StartBattleActionCamera(g_battleEffectCommand, g_battleActionCameraRequested);
        task->state++;
    }

    case BATTLE_ACTION_NO_OVERLAY_WAIT_FOR_COMPLETION: {
        BattleEffectSlot *actorSlot = g_battleEffectActorSlot;
        BattleScriptState *scriptState = actorSlot->scriptState;
        u16 scriptFlags = scriptState->flags;

        if (!(scriptFlags & (BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED | BATTLE_SCRIPT_FLAG_ACTION_FINISH_SIGNAL))) {
            if (actorSlot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                break;
            }
        }
        if (g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            break;
        }
        scriptState->flags = scriptFlags & ~BATTLE_SCRIPT_FLAG_ACTION_FINISH_SIGNAL;
        EndBattleActionCameraAndRestoreStatusVisuals();
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }
    }
    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleEffectOverlayWithoutAbility(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_NO_ABILITY_EFFECT_REQUEST_LOAD:
        QueuePendingBattleActionNameMessage();
        RequestBattleEffectOverlayLoad(g_battleEffectCommand->effectId, (u8 *)EnterBattleNoAbilityEffectOverlay);
        task->state++;
        break;

    case BATTLE_NO_ABILITY_EFFECT_WAIT_FOR_LOAD:
        if (g_battleResourceLoadResult >= 0) {
            task->state = BATTLE_NO_ABILITY_EFFECT_START;
        }
        break;

    case BATTLE_NO_ABILITY_EFFECT_START:
        if (g_battleModelEffectTaskCount != 0 || g_battleCameraAnimationFlags.bytes.activeMask != 0) {
            break;
        }

        InitializeBattleEffectOverlayContext();
        g_battleCameraScriptLocalVariables[BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX] = BATTLE_CAMERA_SELECTION_NONE;
        g_battleActionEffectTaskPoolPtr = EnterBattleNoAbilityEffectOverlay(&g_battleEffectOverlayContext);
        task->state++;
        break;

    case BATTLE_NO_ABILITY_EFFECT_WAIT_FOR_COMPLETION:
        if (IsBattleActionEffectPlaybackPending() != 0) {
            break;
        }

        EndBattleActionCameraAndRestoreStatusVisuals();
        g_battleStateFlags &= ~BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE;
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

/* Dispatch initializes state 0. Only script 0x0A reaches state 2, the final wait. */
s32 UpdateBattleActorAnimationWithoutTargets(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_ACTOR_ANIMATION_WAIT_FOR_ACTOR:
        if (IsBattleEffectActorAnimationPending() != 0) {
            return BATTLE_TASK_RUNNING;
        }
        task->state++;

    case BATTLE_ACTOR_ANIMATION_START_SCRIPT:
        g_battleEffectActorSlot->modelFlags &= ~BATTLE_MODEL_FLAG_USE_ACTION_READY_SCRIPT;
        StartBattleAnimationScript(g_battleEffectActorSlot, g_battleEffectCommand->animationSequenceId);
        if (g_battleEffectCommand->animationSequenceId != BATTLE_ACTOR_ANIMATION_BLOCKING_SCRIPT) {
            queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            return BATTLE_TASK_FINISHED;
        }

        task->state++;
        return BATTLE_TASK_RUNNING;

    case BATTLE_ACTOR_ANIMATION_WAIT_FOR_COMPLETION:
        if (IsBattleEffectActorAnimationPending() != 0) {
            return BATTLE_TASK_RUNNING;
        }

        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }
}
