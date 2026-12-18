#ifndef BATTLE_BC_OBJECT12_H
#define BATTLE_BC_OBJECT12_H

#include "common.h"
#include "battle/bc_object12_2.h"
#include "psxsdk/libgte.h"

enum {
    BATTLE_HIT_ANIMATION_DEATH = 3
};

enum {
    BATTLE_COMMAND_TYPE_SHOT_FIRE = 0xED,
    BATTLE_COMMAND_TYPE_SHOT_FINISH = 0xEE
};

enum BattleAnimationScriptFlags {
    BATTLE_SCRIPT_FLAG_INITIALIZE = 0x0001,
    BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_STARTED = 0x0002,
    BATTLE_SCRIPT_FLAG_MODEL_ANIMATION_COMPLETE = 0x0004,
    BATTLE_SCRIPT_FLAG_WAIT_FOR_MODEL_ANIMATION = 0x0008,
    BATTLE_SCRIPT_FLAG_EFFECT_RESOURCES_READY = 0x0010,
    BATTLE_SCRIPT_FLAG_EFFECT_START_SIGNAL = 0x0020,
    BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED = 0x0040,
    BATTLE_SCRIPT_FLAG_ACTION_FINISH_SIGNAL = 0x0080,
    BATTLE_SCRIPT_FLAG_ALLOW_REPLACEMENT = 0x0100,
    BATTLE_SCRIPT_FLAG_EFFECT_FINISHED = 0x0200,
    BATTLE_SCRIPT_REPLACEMENT_ALLOWED_MASK = BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED | BATTLE_SCRIPT_FLAG_ALLOW_REPLACEMENT,
    BATTLE_SCRIPT_REQUEST_FLAG_FORCE = 0x1000
};

enum {
    BATTLE_ENTITY_SLOT_COUNT = 7,
    BATTLE_PARTY_MODEL_ID_LIMIT = 0x10,
    BATTLE_ACTION_MULTI_TARGET_COUNT = 2,
    BATTLE_ANIMATION_SEQUENCE_CAST = 0x0B,
    BATTLE_ANIMATION_SCRIPT_IDLE = 0x01,
    BATTLE_ANIMATION_SCRIPT_BATTLE_ENTRY = 0x08,
    BATTLE_SLOT_FLAG_HIDE_ATTACHMENT = 0x0200,
    BATTLE_SLOT_FLAG_PENDING_REMOVAL = 0x0010,
    BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE = 0x0008,
    BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED = 0x0400,
    BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COLOR = 0x0800,
    BATTLE_SLOT_FLAG_SUPPRESS_FLOAT_HEIGHT = 0x1000,
    BATTLE_SLOT_FLAG_SUPPRESS_STATUS_ROTATION = 0x2000,
    BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COUNTDOWN = 0x4000,
    BATTLE_SLOT_FLAG2_CAMERA_RELATIVE_YAW = 0x0001,
    BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE = 0x0008,
    BATTLE_SLOT_FLAG2_MULTI_TARGET_ACTION = 0x0010,
    BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE = 0x0080,
    BATTLE_MODEL_POINT_MAPPED_ID_START = 0xF0,
    BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0 = BATTLE_MODEL_POINT_MAPPED_ID_START,
    BATTLE_MODEL_POINT_BOTTOM_ANCHOR = 0xF1,
    BATTLE_MODEL_POINT_FACTOR_HALF_BONE = 0x800,
    BATTLE_ANGLE_HALF_TURN = 0x800,
    BATTLE_STATE_FORCE_ROTATING_PARTICLE_EMITTER_FLAG = 0x40000000
};

enum BattleSlotEffectState {
    BATTLE_SLOT_EFFECT_STATE_NONE = 0,
    BATTLE_SLOT_EFFECT_STATE_FADE_IN = 1,
    BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_FADE_IN = 2,
    BATTLE_SLOT_EFFECT_STATE_FADE_OUT = 3,
    BATTLE_SLOT_EFFECT_STATE_RED_FADE_OUT = 4,
    BATTLE_SLOT_EFFECT_STATE_REMOVE_ENTITY = 5,
    BATTLE_SLOT_EFFECT_STATE_FADE_OUT_AND_REMOVE = 6,
    BATTLE_SLOT_EFFECT_STATE_ENEMY_DEATH = 7,
    BATTLE_SLOT_EFFECT_STATE_WHITE_FLASH = 8,
    BATTLE_SLOT_EFFECT_STATE_COVER_STEP_BACK = 9,
    BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_IN = 10,
    BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT = 11,
    BATTLE_SLOT_EFFECT_STATE_REVEAL_AND_LINEAR_FADE_IN = 12,
    BATTLE_SLOT_EFFECT_STATE_LINEAR_FADE_OUT_AND_REMOVE = 13
};

typedef struct BattleEntityEffect {
    u8 slotIndex;
    u8 hitAnimationId;
    u8 effectFlags;
    u8 outcomeFlags;
    union {
        u16 value;
        volatile u16 orderedValue;
    } persistentStatus;
    u16 hpAmount;
    union {
        u32 value;
        volatile u32 orderedValue;
    } battleStatus;
} BattleEntityEffect;

typedef struct BattleTargetEffectResult {
    BattleEntityEffect primary;
    BattleEntityEffect secondary;
} BattleTargetEffectResult;

typedef struct {
    u8 actorSlotIndex;
    u8 commandType;
    u8 animationSequenceId;
    u8 cameraAnimationSelection;
    u16 abilityId;
    u16 effectId;
    BattleTargetEffectResult *targetResults;
    u8 *displayName;
    u8 targetResultCount;
    u8 lastRelativeEntryIndex; /**< Zero-based index within this action's command sequence. */
    u16 unk12;
} BattleActionCommand;

extern BattleActionCommand *g_battleEffectCommand;
extern BattleTargetEffectResult *g_battleEffectTargetResultCursor;
extern struct BattleEffectSlot *g_battleEffectActorSlot;
extern u16 g_battleEffectPrimaryTargetMask;
extern u16 g_battleEffectSecondaryTargetMask;
extern u8 g_battleEffectProtectedSlotIndex;
extern u8 *g_battlePendingActionDisplayName;
extern u8 g_battleLastActionActorSlotIndex;
extern u8 g_battleEffectTargetSlotIndex;

void InitializeBattleActionEffectContext(BattleActionCommand *command);
void StartPhysicalAttackCoverAnimation(BattleEntityEffect *command);
struct BattleTaskPool;
struct BattleTaskPool *InitializeBattleTargetEffectTaskPool(void);

void ApplyBattleTargetEffectResult(BattleTargetEffectResult *targetResult);
void ApplyBattleTargetEffectResults(BattleTargetEffectResult *targetResults, s32 targetResultCount);

MATRIX *BuildBattleCameraReferenceTransform(s16 referenceId, MATRIX *transform);
void InitializeBattleActorTargetTransforms(u8 actorSlotIndex, u16 targetMask);

extern MATRIX g_battleEffectCameraReferenceMatrix;
extern u16 g_battleActionTargetMask;
extern u16 g_battleActionTargetToActorAngle;
extern s32 g_battleActionTargetDistance;
extern s32 g_battleActionSizeAdjustedTargetDistance;
extern u8 g_battleEffectTargetResultCount;
extern u8 g_battleActionTargetCount;
extern u8 g_battleActionTargetSlotIndex;
extern u8 g_battleActionActorSlotIndex;
s32 StartBattleEntityEffect(struct BattleEffectSlot *slot, s32 effectState);

typedef struct {
    u8 actorSlotIndex;
    u8 flags;
    u16 primaryTargetMask;
    BattleActionCommand *command;
    u8 operation;
    u8 result;
    u8 duelFinisherIndex;
    u8 unk0B;
} BattleEffectOverlayContext;

extern u8 g_battleEffectOverlayInitialFlags;
extern BattleEffectOverlayContext g_battleEffectOverlayContext;
void InitializeBattleEffectOverlayContext(void);
void EndBattleActionCameraAndRestoreStatusVisuals(void);

#endif /* BATTLE_BC_OBJECT12_H */
