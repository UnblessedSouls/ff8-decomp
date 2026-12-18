#ifndef BATTLE_BC_OBJECT10_H
#define BATTLE_BC_OBJECT10_H

#include "battle.h"
#include "battle/bc_object9.h"
#include "battle/bc_object12.h"
#include "common.h"

enum {
    BATTLE_QUEUE_PRIORITY_NORMAL = 0x80,
    BATTLE_QUEUE_PRIORITY_HIGH = 0xF0,
    BATTLE_QUEUE_COMMAND_ENABLE_DISPLAY = 0x01,
    BATTLE_QUEUE_COMMAND_FADE_OUT_SCREEN = 0x04,
    BATTLE_QUEUE_COMMAND_DISPLAY_MESSAGE = 0x08,
    BATTLE_QUEUE_COMMAND_LOAD_COMMON_RESOURCES = 0x09,
    BATTLE_QUEUE_COMMAND_EXECUTE_CALLBACK = 0x0A,
    BATTLE_QUEUE_COMMAND_EXPAND_ANIMATION_PACKET_BUFFER = 0x0D,
    BATTLE_QUEUE_COMMAND_LOAD_ENTITY_MODEL = 102,
    BATTLE_QUEUE_COMMAND_INITIALIZE_ENTITY = 103,
    BATTLE_QUEUE_COMMAND_DISPATCH_EFFECT = 104,
    BATTLE_QUEUE_COMMAND_REMOVE_ENTITY = 105,
    BATTLE_QUEUE_COMMAND_PLAY_KO_SCRIPT = 106,
    BATTLE_QUEUE_COMMAND_CANCEL_PENDING_ENTITY_COMMANDS = 107,
    BATTLE_QUEUE_COMMAND_BEGIN_ESCAPE_STANCE = 108,
    BATTLE_QUEUE_COMMAND_END_ESCAPE_STANCE = 109,
    BATTLE_QUEUE_COMMAND_SET_ACTION_READY = 110,
    BATTLE_QUEUE_COMMAND_PLAY_ANIMATION_SCRIPT = 111,
    BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION = 112,
    BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION = 113,
    BATTLE_QUEUE_COMMAND_CLEAR_ACTION_READY = 114,
    BATTLE_QUEUE_COMMAND_VICTORY_SEQUENCE = 115,
    BATTLE_QUEUE_COMMAND_ESCAPE_SEQUENCE = 116,
    BATTLE_QUEUE_COMMAND_REFRESH_STATUS_MODEL_FLAGS = 117,
    BATTLE_QUEUE_COMMAND_UPDATE_PERSISTENT_STATUS = 118,
    BATTLE_QUEUE_COMMAND_UPDATE_BATTLE_STATUS = 119,
    BATTLE_QUEUE_COMMAND_LOAD_STAGE_OVERLAY = 1002,
    BATTLE_QUEUE_COMMAND_INITIALIZE_STAGE_AND_FADE_IN = 1003,
    BATTLE_EFFECT_HANDLER_STATE_INIT = 0,
    BATTLE_EFFECT_HANDLER_STATE_READY = 1,
    BATTLE_ACTION_QUEUE_ENTRY_FINISHED = 0xFF,
    BATTLE_ACTION_QUEUE_STATE_PENDING = 0,
    BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER = 8,
    BATTLE_ACTION_QUEUE_STATE_COMPLETE = 0x0F,
    BATTLE_ACTION_QUEUE_STATE_MASK = 0x0F,
    BATTLE_ACTION_QUEUE_PRIORITY_MASK = 0xF0
};

enum {
    BATTLE_MODEL_FLAG_HP_CRITICAL = 0x00000001,
    BATTLE_MODEL_FLAG_DEATH = 0x00000002,
    BATTLE_MODEL_FLAG_STOP = 0x00000008,
    BATTLE_MODEL_FLAG_PETRIFY = 0x00000010,
    BATTLE_MODEL_FLAG_POISON = 0x00000020,
    BATTLE_MODEL_FLAG_ZOMBIE = 0x00000400,
    BATTLE_MODEL_FLAG_SLEEP = 0x00001000,
    BATTLE_MODEL_FLAG_CURSE = 0x00040000,
    BATTLE_MODEL_FLAG_INVINCIBLE = 0x00100000,
    BATTLE_MODEL_FLAG_EJECT = 0x00400000,
    BATTLE_MODEL_FLAG_ACTION_READY = 0x00800000,
    BATTLE_MODEL_FLAG_FROZEN_MASK = BATTLE_MODEL_FLAG_STOP | BATTLE_MODEL_FLAG_PETRIFY,
    BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK = BATTLE_MODEL_FLAG_DEATH | BATTLE_MODEL_FLAG_FROZEN_MASK
};

enum BattleModelFlags {
    BATTLE_MODEL_FLAG_DEFEND = 0x00200000,

    BATTLE_MODEL_FLAG_HIT_REACTION_BLOCK_MASK =
        BATTLE_MODEL_FLAG_INVINCIBLE |
        BATTLE_MODEL_FLAG_DEFEND
};

enum {
    BATTLE_MODEL_RESOURCE_LOAD_SECONDARY = 0x1000
};

typedef union {
    BattleActionCommand *command;
    BattleEntity *entity;
    u8 *message;
    void (*actionCallback)(void);
    void (*entitySlotCallback)(s16);
    void (*completionCallback)(s32);
    u32 rawData;
} BattleActionQueueCommandData;

enum {
    BATTLE_MODEL_SETUP_START_HIDDEN = 1
};

typedef union BattleActionQueueArguments {
    struct {
        s16 slotIndex;
        s16 scriptId;
    } entity;
    struct {
        s16 slotIndex;
        u8 statusIndex;
        u8 enabled;
    } status;
    struct {
        s16 slotIndex;
        s16 modelId;
    } modelLoad;
    struct {
        s16 slotIndex;
        u8 defaultScriptId;
        u8 flags;
    } modelSetup;
    struct {
        s16 displayDuration;
        u8 displayPriority;
        u8 cornerIcon;
    } message;
    struct {
        u16 value;
        U16Split parameter;
    } raw;
    s16 stageResourceId;
    s32 callbackArgument;
} BattleActionQueueArguments;

typedef struct {
    union {
        u8 sequenceNumber;
        u8 partySlotIndex;
    } identifier;
    u8 priorityAndState;
    s16 commandId;
    BattleActionQueueCommandData commandData;
    BattleActionQueueArguments arguments;
} BattleActionQueueEntry;

typedef struct BattleActionQueueNodePool BattleActionQueueNodePool;

typedef struct BattleActionQueueNode {
    struct BattleActionQueueNode *next;
    union {
        BattleActionQueueEntry *entry;
        s32 inUse;
    } slot;
} BattleActionQueueNode;

struct BattleActionQueueNodePool {
    u32 unk0;
    s32 capacity;
    BattleActionQueueNode nodes[1];
};

typedef struct {
    BattleActionQueueNodePool *nodePool;
    BattleActionQueueNode *head;
    BattleActionQueueEntry *entries;
    s16 capacity;
    u16 unkE;
} BattleActionQueue;

void InitializeBattleActionQueue(BattleActionQueue *queue, BattleActionQueueNodePool *nodePool,
                                 BattleActionQueueEntry *entries, s32 capacity);
BattleActionQueueEntry *AllocateBattleActionQueueEntry(BattleActionQueue *queue, s32 priorityAndState);
s32 GetBattleActionQueueCount(BattleActionQueue *queue);
BattleActionQueueEntry *PeekBattleActionQueueEntry(BattleActionQueue *queue);
void DiscardFirstBattleActionQueueEntry(BattleActionQueue *queue);

typedef struct BattleEffectHandlerState BattleEffectHandlerState;

struct BattleEffectHandlerState {
    BattleTaskHeader header;
    u8 unk0C;
    u8 state;
    u8 resourceTransferComplete;
    u8 unk0F;
    BattleActionQueueEntry *queueEntry;
};

BattleEffectHandlerState *AllocateBattleActionQueueHandlerTask(BattleTaskCallback callback);
s32 UpdateBattleEntityModelLoadCommand(BattleTaskHeader *taskHeader);
s32 InitializeBattleEntityModel(BattleActionQueueEntry *entry);
s32 UpdateBattleEntityRemovalCommand(BattleTaskHeader *taskHeader);
s32 StartBattleActionAnimationWait(BattleActionQueueEntry *queueEntry);
s32 DispatchBattleEffectHandler(BattleActionQueueEntry *queueEntry);
void RequestBattleDisplayDisable(const BattleActionQueueEntry *unusedEntry);
s32 DispatchBattleSystemCommand(BattleActionQueueEntry *entry);
s32 UpdateBattleAttackPartyModelFadeSequence(BattleTaskHeader *taskHeader);
s32 UpdateBattleGFSummonSequence(BattleTaskHeader *taskHeader);
s32 UpdateBattleActionEffectSequence(BattleTaskHeader *taskHeader);
s32 UpdateBattleQueuedMagicEffect(BattleTaskHeader *taskHeader);
s32 UpdateBattleActionWithoutEffectOverlay(BattleTaskHeader *taskHeader);
s32 UpdateBattleEffectOverlayWithoutAbility(BattleTaskHeader *taskHeader);
s32 UpdateBattleActorAnimationWithoutTargets(BattleTaskHeader *taskHeader);
s32 UpdateBattleEffectOverlayWithoutActorAnimation(BattleTaskHeader *taskHeader);

void PrepareAndResolveImmediateBattleAction(s32 actorSlotIndex, s32 commandId, s32 abilityId, u16 targetMask);

BattleActionQueueArguments *QueueBattleActionCommand(s32 commandId, s32 priority, u32 commandDataWord);

BattleActionQueueArguments *EnqueueBattleActionCommand(s16 commandId, u8 priority, u32 commandDataWord);

struct BattleEffectSlot;
void UpdateBattleEntityModelFlag(s32 slotIndex, s32 flagIndex, s32 enabled);
void ApplyBattleEntityModelFlags(struct BattleEffectSlot *slot, s32 modelFlags);

struct BattleTaskPool;
struct BattleTaskPool *EnterBattleStageOverlay(s32 stageCommand);
s32 LoadBattleStageOverlay(BattleTaskHeader *taskHeader);
s32 InitializeBattleStageTasksAndStartFadeIn(BattleTaskHeader *taskHeader);
void ResetBattleStageTasksAndScreenTints(void);
void SetBattleModelHeapCursor(u8 *allocationEnd);
void InitializeBattleModelResourceSystem(void);
void ResetBattleVramTransferQueue(void);
void StartBattleScreenTintFadeOut(s32 frameDuration);

extern SVECTOR g_battleAnimatedCameraPosition;
extern SVECTOR g_battleAnimatedCameraTargetPosition;

void InitializeBattleCameraAnimation(void);
void SaveBattleCameraState(void);
void UpdateBattleCameraAnimation(void);
void ProcessBattleStageTasks(void);
struct BattleTaskPool *InitializeBattleActionQueueTaskPool(void);

extern u8 g_battleScreenFadeBrightness;
void StartBattleScreenFadeIn(s32 frameDuration);
void StartBattleScreenFadeOut(s32 frameDuration);
void FadeInBattleEffectScreenOverlay(s32 frameDuration);
void FadeOutBattleEffectScreenOverlay(s32 frameDuration);

void UpdateBattleCameraMatrix(void);
void LoadBattleCameraMatrixToGTE(void);
s32 BuildBattleDirectionMatrix(VECTOR *direction, MATRIX *matrix);
s32 BuildBattleCameraLookAtMatrix(SVECTOR *cameraPosition, SVECTOR *lookAtPosition, MATRIX *viewMatrix);
void BuildBattleRelativeTransform(MATRIX *referenceMatrix, MATRIX *targetMatrix, MATRIX *relativeMatrix);
s32 CalculateBattleFacingYaw(const SVECTOR *origin, const SVECTOR *target);
void SetBattleCameraScriptPaused(s32 paused);

struct BattleCameraAnimationCollection;
extern u8 g_battlePartyModelBuffers[];
extern u8 g_battlePartyModelBufferSize[];
s32 GetDefaultBattleAnimationScriptId(struct BattleEffectSlot *slot);
void StartBattleCameraAnimation(struct BattleCameraAnimationCollection *collection, s32 animationId);
s32 UpdateBattleModelResourceLoad(void);
void QueueBattleModelResourceLoad(s32 modelId, s32 slotIndex, BattleEntity *entity);
void ReleaseBattleModelResourcesById(s32 modelId);
void UpdateBattleEntityStatusEffects(struct BattleEffectSlot *slot);
void ReleaseBattleModelResources(struct EffectMesh *mesh);
void RefreshBattlePartyModelAnimationScript(struct BattleEffectSlot *slot);
void ApplyBattleStatusModelFlags(struct BattleEffectSlot *slot, s32 persistentStatus, u32 battleStatus);

#endif /* BATTLE_BC_OBJECT10_H */
