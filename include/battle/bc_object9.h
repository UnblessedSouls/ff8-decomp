#ifndef BC_OBJECT9_H
#define BC_OBJECT9_H

#include "psxsdk/libgte.h"
#include "common.h"

enum {
    BATTLE_MESSAGE_NUMBER_DIGITS = 5,
    BATTLE_MESSAGE_NUMBER_TEXT_SIZE = BATTLE_MESSAGE_NUMBER_DIGITS + 1
};

enum {
    BATTLE_COMMAND_TYPE_GUNBLADE_DARKSIDE = 0xF3,
    BATTLE_COMMAND_TYPE_RENZOKUKEN_HIT = 0xFB,
    BATTLE_COMMAND_TYPE_GUNBLADE_MUG = 0xF8,
    BATTLE_COMMAND_TYPE_GUNBLADE_ATTACK = 0xFD,
    BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON = 0xF4,
    BATTLE_ITEM_ID_PHOENIX_PINION = 31
};

enum {
    BATTLE_INTERNAL_ACTION_POISON_DAMAGE = 2,
    BATTLE_INTERNAL_ACTION_PLAY_ACTIVATION_EFFECT = 3,
    BATTLE_INTERNAL_ACTION_REGEN = 4,
    BATTLE_INTERNAL_ACTION_RETURN_DAMAGE = 5,
    BATTLE_INTERNAL_ACTION_DARKSIDE_COST = 6,
    BATTLE_INTERNAL_ACTION_KAMIKAZE_SELF_EJECT = 7,
    BATTLE_INTERNAL_ACTION_PHOENIX_REVIVE = 8,
    BATTLE_DEVOUR_EFFECT_STATUS_CODE = 10
};

void ProcessPendingBattleDevourEffect(s32 actorSlotIndex);
void TryQueueBattlePhoenixPinionRevival(s32 actorSlotIndex);
s32 QueueBattleTurnEndDamage(s32 actorSlotIndex);

enum {
    BATTLE_PARTY_FLAG_ODIN_ENABLED = 0x02,
    BATTLE_PARTY_FLAG_PHOENIX_ENABLED = 0x04,
    BATTLE_PARTY_FLAG_GILGAMESH_ENABLED = 0x08
};

enum {
    BATTLE_TASK_FLAGS_CLEAR = 0,
    BATTLE_TASK_FLAG_ALLOCATED = 0x0001
};

enum {
    BATTLE_TASK_RUNNING = 0,
    BATTLE_TASK_FINISHED = 0x0002
};

enum {
    BATTLE_AI_ENTITY_SLOT_COUNT = 7,
    BATTLE_AI_SCRIPT_INITIALIZATION = 0,
    BATTLE_AI_SCRIPT_TURN = 1,
    BATTLE_AI_SCRIPT_COUNTER = 2,
    BATTLE_AI_SCRIPT_DEATH = 3,
    BATTLE_AI_SCRIPT_PRE_DEATH = 4,
    BATTLE_AI_EVENT_DOOM_EXPIRED = 5,
    BATTLE_AI_EVENT_REGEN = 6,
    BATTLE_AI_EVENT_NON_JUNCTIONABLE_GF_ATTACK = 7,
    BATTLE_AI_EVENT_ANGELO_ABILITY = 8,
    BATTLE_AI_SCRIPT_COUNT = 5,
    BATTLE_AI_QUEUE_DEFAULT_PATH = 0,
    BATTLE_AI_QUEUE_DEFERRED_PATH = 2,
    BATTLE_AI_ENTITY_ENEMY = 0x10,
    BATTLE_AI_ENTITY_ACTION_DISABLED = 0x80,
    BATTLE_AI_ENTITY_TURN_PENDING = 0x200
};

enum { BATTLE_MESSAGE_WINDOW_ID = 3 };

enum {
    BATTLE_MESSAGE_PRIORITY_NONE = 0,
    BATTLE_MESSAGE_PRIORITY_ACTION = 1,
    BATTLE_MESSAGE_PRIORITY_CANNOT_ESCAPE_NOTICE = 2,
    BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE = 3
};

enum {
    BATTLE_SOUND_GROUP_ALL = 0,
    BATTLE_SOUND_GROUP_MUSIC = 1,
    BATTLE_SOUND_GROUP_SFX = 2,
    BATTLE_SOUND_GROUP_STREAM = 3
};

enum {
    BATTLE_EXTERNAL_ANIMATION_DEFAULT_SCRIPT_ID = 1
};

struct BattleEffectSlot;

typedef struct BattleTaskHeader BattleTaskHeader;
typedef s32 (*BattleTaskCallback)(BattleTaskHeader *taskHeader);

struct BattleTaskHeader {
    u16 flags;
    u16 unk02;
    BattleTaskHeader *next;
    BattleTaskCallback callback;
};

struct BattleTaskPool {
    BattleTaskHeader *firstTask;
    BattleTaskHeader *lastTask;
    u8 *taskStorage;
    s16 taskEntrySize;
    s16 taskCapacity;
};

typedef struct {
    s32 scriptOffsets[BATTLE_AI_SCRIPT_COUNT];
} BattleEnemyAiScriptTable;

enum {
    BATTLE_ANGELO_ABILITY_RUSH = 11,
    BATTLE_ANGELO_ABILITY_RECOVER = 12,
    BATTLE_ANGELO_ABILITY_REVERSE = 13,
    BATTLE_ANGELO_ABILITY_SEARCH = 14,
    BATTLE_NON_JUNCTIONABLE_GF_PHOENIX = 1
};

void ResetBattleAutoSummonTimer(void);
void UpdateBattleAutoSummonTimer(void);
void PrepareBattleAngeloAction(s32 actorSlotIndex, s32 angeloAbilityId, u16 targetMask);
void TryQueueBattleAngeloReactionToDamage(s32 rinoaSlotIndex);
s32 ShouldQueueBattleAngeloReverseOnRinoaDefeat(s32 targetSlotIndex, s32 attackerSlotIndex);
u8 *CopyBattleDialogueToRingBuffer(const u8 *text);
s8 GetBattlePartyMagicStock(s32 partySlotIndex, s32 magicId);
s32 ResolveBattleMagicTargetMaskFromEnemyPerspective(s32 magicId);
void QueueBattleEnemyReturnDamage(s32 actorSlotIndex);
void TryQueueBattleKamikazeSelfEjection(s32 actorSlotIndex);
void TryQueueBattleOpeningOdinSummon(void);
void TryQueueBattleOpeningGilgameshSummon(void);
s32 TryQueueBattlePhoenixOnPartyDefeat(void);

void QueueBattleMessageCommand(u8 *text, s32 displayFrames, s32 displayPriority, s32 queuePriority, s32 windowIconId);
s32 CreateAndQueueBattleMessageTask(u8 *text, s32 displayFrames, s32 displayPriority, s32 windowIconId);

void TryQueueUltimeciaPartyReplacement(s32 partySlotIndex);
s32 InitializeBattleFrameSystems(void);
void UpdateAndRenderBattleFrame(void);
void RefreshBattleTargetProjectionMask(void);

u8 *CopyBattleMessageToRingBuffer(const u8 *text);

u8 *CopyBattleMessageToScratchBuffer(const u8 *source);

u8 *GetBattleCombineEntryDescription(s32 entryId);

u8 GetBattleMessageDecimalDigits(u32 number, u8 *digits);

u8 *FormatBattleMessageNumber(u32 number, u8 *text);

void StartBattleEntityStatusTimer(s32 entitySlotIndex, u32 statusMask);

void StopBattleEntityStatusTimer(s32 entitySlotIndex, u32 statusMask);

s32 IsBattleEntityStatusTimerInactive(s32 entitySlotIndex, u32 statusMask);

void ResolveBattleActionAndQueueEffect(u16 targetMask);

void UpdateBattleEntityStatusTimers(s32 entitySlotIndex);

void UpdateBattleStatusTimers(void);

enum {
    BATTLE_RANDOM_SELECTION_REQUEST = 0,
    BATTLE_RANDOM_SELECTION_UNAVAILABLE = 0xFF
};

s32 ResolveBattleRandomStockedMagic(s32 partySlotIndex, s32 selectionRequest);

s32 BuildBattleActionTargetModifierFlags(u8 targetInfo);

u16 SelectBattleTargetMaskFromPartyPerspective(s32 targetInfo);

void ChooseBattleConfusionAction(s32 actorSlotIndex, s32 *commandId, s32 *abilityId, u16 *targetMask);

void RequestAutomaticBattleEntityTurn(s32 entitySlotIndex);
void ChooseBattleAngelWingAction(s32 actorSlotIndex, s32 *commandId, s32 *magicId, u16 *targetMask);

void InitializeBattleTaskPool(struct BattleTaskPool *taskPool, void *taskStorage, s32 taskEntrySize,
                              s32 taskCapacity);

void *AllocateAndAppendBattleTask(struct BattleTaskPool *taskPool, BattleTaskCallback callback);
BattleTaskHeader *AllocateAndPrependBattleTask(struct BattleTaskPool *taskPool, BattleTaskCallback callback);
s32 ProcessBattleTaskPool(struct BattleTaskPool *taskPool);

extern u8 g_battleCameraFrequencyIndex;
extern u8 g_battlePausedSoundGroupMask;
void ProcessBattleMusicCommand(void);
void RestoreBattleSoundGroupsAndVolume(void);
void StartBattleMusicLoad(u8 *musicData, u8 *loadComplete);
void QueueBattleMusicVolumeTransition(s32 rampDuration, s32 targetVolume);
void QueueBattleMusicFadeOut(s32 fadeDuration);

/** @brief Take @p byteCount bytes off the scratchpad stack. */
void *AllocateBattleScratchpad(s32 byteCount);
/** @brief Give the last @p byteCount bytes taken back to the scratchpad stack. */
void ReleaseBattleScratchpad(s32 byteCount);
void ResetBattleScratchpad(void);

/**
 * @brief Allocate a shared task and install @p callback.
 * @return The task's storage, or NULL if the pool is full.
 */
void *AllocateBattleSharedTask(BattleTaskCallback callback);

/** @brief Submit @p m to the GTE as the pose for the next model. */
u8 *ClearBattleOverlayLoadRegion(u8 *destination);
void LoadBattleTransformMatrixToGTE(MATRIX *transform);
void MoveBattleBuffer(u8 *destination, const u8 *source, s32 byteCount);
extern u8 g_battleModelEffectTaskCount;

s32 CalculateBattleModelPointWorldPosition(struct BattleEffectSlot *slot, s32 modelPointId,
                                           s32 bonePositionFactor, SVECTOR *worldPosition);

struct EffectMesh;
struct EffectMesh *InstallBattleExternalAnimation(struct BattleEffectSlot *slot, struct EffectMesh *meshCursor,
                                                 u8 *animationData);

void ResetBattleEntityDefaultRotation(struct BattleEffectSlot *slot);
void RenderBattleEntityModel(struct BattleEffectSlot *slot);
void CalculateBattleTargetBoundsCenterXZ(u16 targetMask, SVECTOR *center);

#endif /* BC_OBJECT9_H */
