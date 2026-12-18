#ifndef BATTLE_H
#define BATTLE_H

#include "common.h"
#include "battle/bc_object9.h"
#include "psxsdk/libgpu.h"
#include "psxsdk/libgte.h"
#include "tim.h"
#include "battle_anim.h"
#include "battle/bc_object12.h"

enum {
    BATTLE_RENZOKUKEN_WITHOUT_FINISHER = 0xFFFD,
    BATTLE_RENZOKUKEN_WITH_FINISHER = 0xFFFE,
    BATTLE_RENZOKUKEN_FINISHER_ABILITY_ID = 0xFFFF
};

enum {
    BATTLE_ENEMY_INNATE_ZOMBIE = 0x01,
    BATTLE_ENEMY_INNATE_FLYING = 0x02,
    BATTLE_ENEMY_IMMUNE_TO_LEVEL_CHANGE = 0x08,
    BATTLE_ENEMY_STARTS_WITH_REFLECT = 0x20,
    BATTLE_ENEMY_STARTS_WITH_SHELL = 0x40,
    BATTLE_ENEMY_STARTS_WITH_PROTECT = 0x80
};

enum {
    BATTLE_ACTION_QUEUE_SUBENTRY_COUNT = 2,
    BATTLE_AI_VARIABLE_COUNT = 8,
    BATTLE_AI_INVALID_SLOT = 0xFF,
    BATTLE_RANDOM_CURSOR_COUNT = 8,
    BATTLE_RANDOM_BYTE_MAX = 0xFF,
    BATTLE_RANDOM_TABLE_SIZE = 256
};

enum {
    BATTLE_END_MODE_VICTORY = 0,
    BATTLE_END_MODE_VICTORY_WITHOUT_SEQUENCE = 1,
    BATTLE_END_MODE_ESCAPE = 2,
    BATTLE_END_MODE_DEFEAT = 3
};

enum {
    BATTLE_TRANSITION_PREPARE_ACTION = 5,
    BATTLE_TRANSITION_WAIT_FOR_ACTION = 6,
    BATTLE_TRANSITION_FINISH_ACTION = 7,
    BATTLE_TRANSITION_FINISH_TURN = 8,
    BATTLE_TRANSITION_COMPLETE_ACTOR_TURN = 9,
    BATTLE_TRANSITION_LOCK_ACTIONS_AND_DISABLE_UI = 10
};

void DispatchBattleActionTransition(s32 transition);

enum {
    BATTLE_PERSISTENT_STATUS_BIT_COUNT = 16,
    BATTLE_STATUS_INVINCIBLE = 0x00000800,
    BATTLE_STATUS_GF_SUMMONING = 0x80000000
};

enum {
    BATTLE_ESCAPE_IDLE = 0,
    BATTLE_ESCAPE_PENDING = 1,
    BATTLE_ESCAPE_LOCKED = 2
};

/** @brief Battle result values (BattleConfig.result). */
typedef enum {
    BATTLE_RESULT_UNDETERMINED = 0,
    BATTLE_RESULT_GAMEOVER = 1,
    BATTLE_RESULT_ESCAPED = 2,
    BATTLE_RESULT_TIME_UP = 3,
    BATTLE_RESULT_WIN = 4,
    BATTLE_RESULT_SOFT_RESET = 5
} BattleResult;

/** @brief Active countdown in BattleConfig.battleFlags. The menu clock shows it
 * instead of the play time, and a battle ends when it reaches 0. */
#define BATTLE_FLAG_COUNTDOWN 0x04
#define NO_GAMEOVER_ON_TIME_UP 0x100
#define NO_GAMEOVER_ON_LOSS 0x200

#define GET_OFFSET(type, ptr, var) ((type*)(var + (intrptr_t)ptr))

/** @brief Battle command config (g_battleConfig). */
typedef struct {
    u16 battleSceneId;
    u16 battleFlags; /**< Encounter options and restrictions. */
    u8  obtainedGf[3];   // GFs drawn in this battle, to be named after it; GF_NONE for none
    u8 result; // a BattleResult
    u8 sealedAbilities; // see @c SealedAbilityFlag
    u8  soundBankSelector;            /**< Bit 0 toggles the @c FieldVars.soundBankSelector at field-VM init. */
    u8 padA[2];
    u32 stepCount; /**< Copied from the field or world step accumulator. */
} BattleConfig;

enum { BATTLE_CONFIG_FLAG_SKIP_VICTORY_SEQUENCE = 0x02 };

enum { BATTLE_MUSIC_VOLUME_SILENT = 0 };

/** @brief Clipped rectangle result: the clipped rect + saved pre-clip position. */
typedef struct {
    RECT rect; /* 0x00: clipped rectangle */
    s32 savedPos; /* 0x08: packed original x|y before clipping */
} ClipResult;

/** @brief Scratch workspace for rectangle clipping operations. */
typedef struct {
    ClipResult work;
    ClipResult disp;
} ClipWork;

struct BattleDisplayEntity;
typedef void (*EntityCallback)(struct BattleDisplayEntity *entity, u32 input, u32 repeat);

/** @brief Render hook of a battle entity: draws it at @p pkt, returns the next free packet. */
typedef void *(*EntityRenderCallback)(void *ot, struct BattleDisplayEntity *entity, void *pkt);

typedef struct BattleDisplayEntity {
    EntityCallback callback; /* update function pointer */
    EntityRenderCallback render; /**< Draws the entity's contents; NULL for none. */
    RECT boundRect;
    RECT dispRect;
    ClipResult clipBound; /**< @c boundRect clipped by @ref clipBlitRects. */
    ClipResult clipClamp; /**< @c dispRect clipped by @ref clipBlitRects. */
    s32 drawMode;
    u8 activeFlag;
    u8 unk35;
    u8 unk36;
    u8 animSpeed;
    u8 entityType;
    u8 pad39;
    u8 subFields[2];
    s16 brightness; /**< 0x1000 = full: tint of a window's frame, background and icon. */
    s16 pad3E;
} BattleDisplayEntity;

/** @brief Parameters for a double-blit operation with source rects and destination buffers. */
typedef struct {
    u8 pad0[8];
    RECT srcRect1;
    RECT srcRect2;
    u8 dstData1[12];
    u8 dstData2[12];
} BlitParams;

typedef enum {
    CTRL_ACTIVE     = 0x01,
    BATTLE_ENTITY_CONTROL_INITIALLY_HIDDEN = 0x02,
    BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE = 0x40,
    CTRL_FEMALE     = 0x100,
    BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED = 0x400,
    CTRL_MELEE_WEAPON = 0x1000
} ControlFlags;

enum {
    BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED = 0x04,
    BATTLE_ENTITY_CONTROL_TURN_REQUESTED = 0x08,
    BATTLE_ENTITY_CONTROL_HAS_DEATH_AI_SCRIPT = 0x20,
    BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING = 0x4000,
    BATTLE_ENTITY_CONTROL_IMMUNE_TO_LEVEL_CHANGE = 0x8000,
    BATTLE_ENTITY_CONTROL_IMMUNE_TO_HP_FRACTION_DAMAGE = 0x10000,
    BATTLE_ENTITY_CONTROL_MOOGLE_DANCE_HEALING_PENDING = 0x20000
};

enum {
    BATTLE_STATUS_EJECT = 0x10000
};

enum {
    BATTLE_ENEMY_LEVEL_MIN = 1,
    BATTLE_ENEMY_LEVEL_CAP = 100,
    BATTLE_ENEMY_LEVEL_TIER_COUNT = 3,
    BATTLE_DRAW_OPTION_COUNT = 4,
    BATTLE_DRAW_STOCK_EFFECT_ID = 0x0F,
    BATTLE_ENEMY_LOOT_SLOT_COUNT = 4,
    BATTLE_ITEM_DROP_CAPACITY = 24,
    BATTLE_CARD_REWARD_CAPACITY = 8,
    BATTLE_CARD_ID_NONE = 0xFF,
    BATTLE_ENTITY_CONTROL_MUGGED = 0x800
};

typedef struct {
    u8 magicOrGfId;
    u8 quantityPenalty;
} BattleEnemyDrawEntry;

typedef struct {
    u8 itemId;
    u8 quantity;
} BattleEnemyLootEntry;

typedef struct {
    u8 levelCurve;
    u8 baseTens;
    u8 levelHundreds;
    u8 baseThousands;
} BattleEnemyHpFormula;

typedef struct {
    u8 levelMultiplier;
    u8 levelDivisor;
    u8 baseValue;
    u8 reductionDivisor;
} BattleEnemyStatFormula;

enum {
    BATTLE_ENEMY_LOW_LEVEL_TIER = 0,
    BATTLE_ENEMY_MID_LEVEL_TIER = 1,
    BATTLE_ENEMY_HIGH_LEVEL_TIER = 2,
    BATTLE_ENEMY_ACTIONS_PER_TIER = 16
};

typedef struct {
    u8 commandId;
    u8 animationSequenceId;
    u16 abilityId;
} BattleEnemyAction;

typedef struct {
    BattleEnemyAction actions[BATTLE_ENEMY_ACTIONS_PER_TIER];
} BattleEnemyActionSet;

typedef struct {
    u8 name[0x18];
    BattleEnemyHpFormula hpFormula;
    BattleEnemyStatFormula strengthFormula;
    BattleEnemyStatFormula vitalityFormula;
    BattleEnemyStatFormula magicFormula;
    BattleEnemyStatFormula spiritFormula;
    BattleEnemyStatFormula speedFormula;
    BattleEnemyStatFormula evasionFormula;
    BattleEnemyActionSet actionSets[BATTLE_ENEMY_LEVEL_TIER_COUNT];
    u8 midTierMinLevel;
    u8 highTierMinLevel;
    u8 cameraScriptFlags;
    /* 0xF7 */ u8 traitsAndStartingStatusFlags;
    u8 cardDropId;
    u8 standardCardCommandId;
    u8 alternateCardCommandId;
    u8 lowTierDevourId;
    u8 midTierDevourId;
    u8 highTierDevourId;
    u8 enemyFlags;
    u8 devourResultCode;
    u16 baseKillBonusExp;
    u16 baseSharedExp;
    BattleEnemyDrawEntry drawSets[BATTLE_ENEMY_LEVEL_TIER_COUNT][BATTLE_DRAW_OPTION_COUNT];
    BattleEnemyLootEntry mugSets[BATTLE_ENEMY_LEVEL_TIER_COUNT][BATTLE_ENEMY_LOOT_SLOT_COUNT];
    BattleEnemyLootEntry dropSets[BATTLE_ENEMY_LEVEL_TIER_COUNT][BATTLE_ENEMY_LOOT_SLOT_COUNT];
    u8 mugRate;
    u8 dropRate;
    u8 pad14E;
    u8 rewardAp;
    u16 renzokukenEffectIds[8];
    u8 elementDefense[8];
    u8 statusResistanceData[40];
} BattleEntityData;

enum {
    BATTLE_PHASE_WAIT_FOR_INITIAL_SETUP = 0,
    BATTLE_PHASE_SET_UP_ENTITIES = 1,
    BATTLE_PHASE_WAIT_FOR_BATTLE_UPDATE = 2,
    BATTLE_PHASE_BEGIN_BATTLE_UPDATE = 3,
    BATTLE_PHASE_UPDATE = 4,
    BATTLE_PARTY_SLOT_COUNT = 3,
    BATTLE_ENEMY_SLOT_COUNT = 4,
    BATTLE_PARTY_TARGET_MASK = 0x07,
    BATTLE_UI_NO_SELECTED_PARTY_MEMBER = -1,
    BATTLE_FORMATION_SLOT_COUNT = 8,
    BATTLE_FORMATION_SKIP_RESULTS = 0x10,
    BATTLE_INVALID_ENTITY_SLOT = 0xFF
};

enum BattleTargetModifierFlag {
    BATTLE_TARGET_FLAG_RANDOM = 0x2000,
    BATTLE_TARGET_FLAG_ALLOW_KO = 0x4000,
    BATTLE_TARGET_FLAG_GROUP = 0x8000
};

enum {
    BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL = 0
};

enum {
    BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE = 0x01
};

typedef struct {
    /* 0x00 */ s32 actionProcessingLocked;
    /* 0x04 */ s32 volatile battlePhase;
    /* 0x08 */ u8 *gfCompatibilityModifiers;
    /* 0x0C */ u8 volatile endTimer;
    /* 0x0D */ u8 cannotEscapeNoticePending;
    /* 0x0E */ u8 noValidActionTargets;
    /* 0x0F */ u8 activeActorSlotIndex;
} BattleHeader; /* 16 bytes */

typedef struct {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 scriptTableOffset;
    /* 0x08 */ s32 messageOffsetsOffset;
    /* 0x0C */ s32 messageDataOffset;
} BattleEnemyAiSection;

typedef struct {
    u16 x;
    u16 y;
    u16 z;
} BattleVec3u;

enum {
    BATTLE_STATUS_TIMER_SLOT_COUNT = 16,
    BATTLE_TIMED_STATUS_COUNT = 14,
    BATTLE_STATUS_TIMER_INACTIVE = -1111
};

typedef struct {
    /* 0x00 */ BattleEntityData** entityData;
    /* 0x04 */ BattleEnemyAiSection **enemyAiSection;
    /* 0x08 */ u32 flags;
    /* 0x0C */ u32 modelBattleStatus;
    /* 0x10 */ s32 volatile maxAtb;
    /* 0x14 */ s32 volatile curAtb;
    /* 0x18 */ s32 currentHp;
    /* 0x1C */ s32 maxHp;
    /* 0x20 */ s32 attackTemporaryStatusMask;
    /* 0x24 */ s32 localAiVariables[BATTLE_AI_VARIABLE_COUNT];
    /* 0x44 */ u16 elementalDefense[8];
    /* 0x54 */ s16 statusTimers[BATTLE_STATUS_TIMER_SLOT_COUNT];
    /* 0x74 */ BattleVec3u modelPosition;
    /* 0x7A */ u8 pad7A[2];
    /* 0x7C */ ControlFlags volatile controlFlags;
    /* 0x80 */ u16 status;
    /* 0x82 */ u16 modelPersistentStatus;
    /* 0x84 */ union {
        u16 targetMask;
        s16 hpDisplay;
    } actionTarget;
    /* 0x86 */ u16 attackPersistentStatusMask;
    /* 0x88 */ u8 lastAttackerSlotIndex;
    /* 0x89 */ u8 lastAttackDamageType;
    /* 0x8A */ u8 aiTurnCount;
    /* 0x8B */ u8 lastAttackCommandId;
    /* 0x8C */ u8 lastAttackElementMask;
    /* 0x8D */ u8 lastAttackerComFileId;
    /* 0x8E */ u8 lastPrimaryResultWasNonDamaging;
    /* 0x8F */ u8 lastAttackAbilityId;
    /* 0x90 */ u8 effectResistances[40];
    /* 0xB8 */ union {
        u8 reservedItemIds[BATTLE_ACTION_QUEUE_SUBENTRY_COUNT];
        u8 selectedMagicId;
    } actionArguments;
    /* 0xBA */ u8 attackStatusAccuracy;
    /* 0xBB */ u8 comFileId;
    /* 0xBC */ u8 level;
    /* 0xBD */ u8 stats[8];
    /* 0xC5 */ u8 attackElementMask;
    /* 0xC6 */ u8 attackElementPercent;
    /* 0xC7 */ u8 pendingAiScriptType;
    /* 0xC8 */ u8 aiTriggerSequence;
    /* 0xC9 */ u8 remainingHitCount;
    /* 0xCA */ u8 crisisLevel;
    /* 0xCB */ u8 padCB;
    /* 0xCC */ u16 returnDamageAccumulator;
    /* 0xCE */ u8 padCE[2];
} BattleEntity; /* 208 bytes */

/** @brief Linked-list node for the @c BattleSystem.taskLinks queue.
*
* @c fwd is the next slot index (or 0xFF for end), @c bwd is the previous
* slot index (or 0xFF for head). Managed by @c AllocateBattleTaskLink / @c ReleaseBattleTaskLink. */
typedef struct {
    u8 fwd;     /* 0x00: forward link (next slot, 0xFF = tail) */
    u8 bwd;     /* 0x01: backward link (prev slot, 0xFF = head) */
    u8 unk2;    /* 0x02: cleared on free, written 0 on alloc */
    u8 unk3;    /* 0x03 */
} TaskLink; /* 0x4 */


typedef void (*BattleResourceReadCallback)(s32 fileSize);

enum { BATTLE_LOGIC_TASK_CAPACITY = 16 };

typedef void (*BattleLogicTaskCallback)(s32 taskSlotIndex);
s32 AllocateBattleLogicTask(BattleLogicTaskCallback callback);

typedef struct {
    BattleLogicTaskCallback callback;   /* function pointer (called by @c RunBattleLogicTasks). */
    u8 *dialogueText;
    u16 timer;      /* countdown (ticked by callbacks). */
    u16 gfSummonRequestedTargetMask;
    u8 gfSummonerSlotIndex;
    u8 gfSummonCommandId;
    u8 gfSummonAbilityId;
    u8 done;        /* completion flag (1 = ready to free). */
} TaskEntry; /* 16 bytes */

typedef struct {
    u8 originalCommandId;
    u8 magicId;
    u8 reflectorSlotIndex;
} BattleMagicReflection;

enum {
    BATTLE_CAST_COUNT_SINGLE = 1,
    BATTLE_CAST_COUNT_DOUBLE = 2,
    BATTLE_CAST_COUNT_TRIPLE = 3
};

enum {
    BATTLE_COMMAND_TYPE_DUEL_FINISHER = 0xEF,
    BATTLE_COMMAND_TYPE_ANGELO = 0xF0,
    BATTLE_COMMAND_TYPE_DUEL_SEQUENCE = 0xF1,
    BATTLE_DUEL_FIRST_FINISHER = 6,
    BATTLE_DUEL_PREPARE_FINISHER = 0xFFFA,
    BATTLE_DUEL_START_SEQUENCE = 0xFFFB,
    BATTLE_DUEL_END_SEQUENCE = 0xFFFC,
    BATTLE_DUEL_INPUT_WAITING = 0xFE,
    BATTLE_DUEL_INPUT_END = 0xFF
};

enum {
    BATTLE_ACTION_ENTRY_COUNT = 32,
    BATTLE_ACTION_TASK_QUEUE_COUNT = 3,
    BATTLE_ACTION_TASK_SLOT_COUNT = 11,
    BATTLE_ACTION_TARGET_MASK_COUNT = 3,
    BATTLE_EFFECT_ID_NONE = 0,
    BATTLE_REFLECTION_RECORD_CAPACITY = 4,
    BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK = 0xEC,
    BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK = 0xF5,
    BATTLE_COMMAND_TYPE_FORCED_KO = 0xF6,
    BATTLE_COMMAND_TYPE_REFLECTED_MAGIC = 0xF7,
    BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_SEQUENCE = 0xFA,
    BATTLE_COMMAND_TYPE_ANIMATION_ONLY = 0xFC,
    BATTLE_COMMAND_TYPE_GF_SUMMON = 0xFE,
    BATTLE_COMMAND_TYPE_AI_SCRIPT_EVENT = 0xFF,
    BATTLE_STATUS_ANGEL_WING = 0x02000000
};

typedef struct {
    u8 actorSlotIndex;
    u8 commandId;
    u8 secondaryAbilityId;
    u8 commandParameter;
    union {
        u16 abilityId;
        u16 aiScriptType;
    } actionId;
    u16 targetMasks[BATTLE_ACTION_TARGET_MASK_COUNT];
} BattleQueuedAction;

enum {
    BATTLE_PENDING_ACTION_PRIMARY_ENTRY = 0,
    BATTLE_PENDING_ACTION_SLOT_COUNT = 3
};

typedef struct {
    u16 targetMask;
    u8 actorSlotIndex;
    u8 commandId;
    u8 abilityId;
    u8 secondaryAbilityId;
    u8 commandParameter;
    u8 pending;
} BattlePendingAction;

typedef struct {
    BattlePendingAction actions[BATTLE_PENDING_ACTION_SLOT_COUNT];
} BattlePartyPendingActions;

enum {
    BATTLE_INVENTORY_CHANGE_NONE = 0,
    BATTLE_INVENTORY_CHANGE_ADD_ITEM = 1,
    BATTLE_INVENTORY_CHANGE_REMOVE_MAGIC = 2
};

typedef struct {
    u8 stageId;
    u8 flags;
    u8 unk02[2];
    u8 hiddenEnemyMask;
    u8 unk05;
    u8 untargetableEnemyMask;
    u8 activeEnemyMask;
    BattleVec3u positions[BATTLE_FORMATION_SLOT_COUNT];
    u8 modelIds[BATTLE_FORMATION_SLOT_COUNT];
    u8 unk40[0x38];
    u8 enemyLevelSpecs[BATTLE_FORMATION_SLOT_COUNT];
} BattleFormationRecord;

enum {
    BATTLE_OPENING_FORMATION_STANDARD = 0,
    BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE = 1,
    BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED = 2,
    BATTLE_OPENING_FORMATION_PARTY_ADVANTAGE = 3,
    BATTLE_OPENING_FORMATION_ENEMIES_BACK_ATTACKED = 4
};

typedef struct {
    /* 0x0000 */ BattleHeader header;
    /* 0x0010 */ BattleEntity entities[BATTLE_ENTITY_SLOT_COUNT];
    /* 0x05C0 */ u8 actionEntryIndex;
    /* 0x05C1 */ u8 actionResultIndex;
    /* 0x05C2 */ u8 volatile atbUpdatesEnabled;                /**< Battle update enable flag. */
    /* 0x05C3 */ u8 battleLogicBusy;
    /* 0x05C4 */ BattleActionCommand entries[BATTLE_ACTION_ENTRY_COUNT];
    /* 0x0844 */ BattleTargetEffectResult actionResults[49];
    /* 0x0CDC */ BattleFormationRecord formation;
    /* 0x0D5C */ u8 formationSlotActive[BATTLE_FORMATION_SLOT_COUNT];
    /* 0x0D64 */ TaskLink actionQueueLinks[BATTLE_ACTION_TASK_QUEUE_COUNT][BATTLE_ACTION_TASK_SLOT_COUNT];
    /* 0x0DE8 */ BattleQueuedAction actionQueueEntries[BATTLE_ACTION_TASK_QUEUE_COUNT]
                                           [BATTLE_ACTION_TASK_SLOT_COUNT]
                                           [BATTLE_ACTION_QUEUE_SUBENTRY_COUNT];
    /* 0x1100 */ u8 actionQueueHeads[BATTLE_ACTION_TASK_QUEUE_COUNT];
    /* 0x1103 */ TaskLink taskLinks[BATTLE_LOGIC_TASK_CAPACITY];            /**< Task queue link table (16 × 4 bytes). */
    /* 0x1143 */ u8 pad1143;
    /* 0x1144 */ TaskEntry taskData[BATTLE_LOGIC_TASK_CAPACITY];            /**< Task queue data slots (16 × 16 bytes). */
    /* 0x1244 */ BattlePartyPendingActions pendingPartyActions[3];
    /* 0x128C */ BattleResourceReadCallback resourceReadCallback;
    /* 0x1290 */ s16 gunbladeCompletedTriggerCount;
    /* 0x1292 */ s16 gunbladeTriggerCount;
    /* 0x1294 */ s16 gunbladeTriggerTiming;
    /* 0x1296 */ s16 gunbladeNominalEndTiming;
    /* 0x1298 */ s32 sharedAiVariables[BATTLE_AI_VARIABLE_COUNT];
    /* 0x12B8 */ u16 hitTargetMasks[7];
    /* 0x12C6 */ u8 pad12C7[0x12CC - 0x12C6];
    /* 0x12CC */ BattleMagicReflection magicReflections[BATTLE_REFLECTION_RECORD_CAPACITY];
    /* 0x12D8 */ s32 resourceFileSize;
    /* 0x12DC */ u8* pendingActionMessage;
    /* 0x12E0 */ s16 requestedHitTargetMask;            /**< Target bits before per-hit filtering or Cover. */
    /* 0x12E2 */ u16 duelTargetMask;
    /* 0x12E4 */ u16 autoSummonTimer;
    /* 0x12E6 */ u16 automaticAbilityTargetMask;
    /* 0x12E8 */ u8 volatile escapeState;
    /* 0x12E9 */ u8 volatile paused;
    /* 0x12EA */ u8 volatile pauseAllowed;
    /* 0x12EB */ u8 volatile atbUpdateActive;               /**< Misc state. */
    /* 0x12EC */ u8 volatile unk12EC;               /**< Misc state byte (init to 0xFF). */
    /* 0x12ED */ u8 volatile escapeInputActive;
    /* 0x12EE */ u8 volatile previousEscapeInputActive;
    /* 0x12EF */ u8 volatile pendingDuelSequenceIndex;
    /* 0x12F0 */ u8 resolvedCastCount;
    /* 0x12F1 */ u8 activeQueueActionIndex;
    /* 0x12F2 */ u8 activeActionTaskQueueIndex;                        
    /* 0x12F3 */ u8 currentTargetSlotIndex;
    /* 0x12F4 */ u8 actionFailed;
    /* 0x12F5 */ u8 suppressHitAiTrigger;
    /* 0x12F6 */ u8 taskHead;                       /**< Head index of the task queue linked list. */
    /* 0x12F7 */ u8 gfBoostEnabled;
    /* 0x12F8 */ u8 aiTriggerCount;
    /* 0x12F9 */ u8 battleEndCheckDeferred;
    /* 0x12FA */ u8 itemDropCount;
    /* 0x12FB */ u8 pendingEnemySpawnEntitySlotIndex;
    /* 0x12FC */ u8 pendingEnemySpawnFormationSlotIndex;
    /* 0x12FD */ u8 actionUpdatesSuspended;
    /* 0x12FE */ u8 clearActionQueuesOnBattleEnd;
    /* 0x12FF */ u8 unk12FF;
    /* 0x1300 */ u8 deferKoProcessing;
    /* 0x1301 */ union {
        u8 battleEndMode;
        u8 ultimeciaReplacementPartySlot;
    } endOrReplacement;
    /* 0x1302 */ u8 activeQueueSlotIndex;
    /* 0x1303 */ u8 renzokukenDeferKoForFinisher;
    /* 0x1304 */ u8 renzokukenFinisherPending;
    /* 0x1305 */ u8 lastActionTargetResultCount;
    /* 0x1306 */ u8 preserveActionTargetMask;
    /* 0x1307 */ u8 physicalAttackCriticalHit;
    /* 0x1308 */ u8 openingFormation;
    /* 0x1309 */ u8 aiScriptType;
    /* 0x130A */ u8 actionTargetsIncludeKoParty;
    /* 0x130B */ u8 pendingMagicReflectionCount;
    /* 0x130C */ u8 processingReflectedMagic;
    /* 0x130D */ u8 magicReflectionReadIndex;
    /* 0x130E */ u8 attackFlags;
    /* 0x130F */ s8 actionTargetSelectionFlags;        /**< Upper three bits extracted from the packed target mask. */
    /* 0x1310 */ u8 activeCommandId;
    /* 0x1311 */ u8 pendingInventoryChangeType; /**< Operation: none, add item, or remove magic. */
    /* 0x1312 */ u8 pendingInventoryChangeId; /**< Item or magic ID, according to operation. */
    /* 0x1313 */ u8 pendingInventoryChangeQuantity; /**< Number of items to add or spells to remove. */
    /* 0x1314 */ u8 automaticAbilityId;  
    /* 0x1315 */ u8 cardCommandResultId;
    /* 0x1316 */ u8 cardRewardCount;
    /* 0x1317 */ u8 obtainedGfCount;
    /* 0x1318 */ u8 drawMarkerRefreshPending;
    /* 0x1319 */ u8 coveredTargetSlotIndex;
    /* 0x131A */ u8 duelSequenceIndex;
    /* 0x131B */ u8 duelMoveId;
    /* 0x131C */ u8 duelMoveCount;
    /* 0x131D */ u8 gilgameshAttackQueued;
    /* 0x131E */ u8 gfSummonDamageEnabled;
    /* 0x131F */ u8 selphieSlotsSpellId;
    /* 0x1320 */ u8 selphieSlotsCastCount;
    /* 0x1321 */ u8 itemSummonsBoko;
    /* 0x1322 */ u8 moogleDanceMessageQueued;
    /* 0x1323 */ u8 moogleDanceHealingPercent;
    /* 0x1324 */ u8 shotAmmoIndex;
    /* 0x1325 */ u8 shotActionCount;
    /* 0x1326 */ u8 devourEffectPending;
    /* 0x1327 */ u8 devourEntryIndex;
    /* 0x1328 */ union {
        u8 devourResultCode;
        u8 ultimeciaReplacementCharacterId;
    } devourOrReplacement;
    /* 0x1329 */ u8 isRevivalAction;
    /* 0x132A */ u8 activeMagicId;
    /* 0x132B */ u8 stopRemainingCasts;
    /* 0x132C */ u8 selectedCombineAttackIndex;
    /* 0x132D */ u8 aiGameOverRequested;
    /* 0x132E */ u8 renzokukenFinisherId;
    /* 0x132F */ u8 pad132F;
    /* 0x1330 */ u16 previousPartyPersistentStatus[3];
    /* 0x1338 */ s32 previousPartyBattleStatus[3];
} BattleSystem; /* 0x1344 (real size undefined) */

typedef struct {
    /** 0x0 */ u8 id; // An item or magic ID, a GF's battle ID, or a limit break entry such as a Blue Magic
    /** 0x1 */ s8 count; // Item, ammo or spell stock; 1 for other populated entries
    /** 0x2 */ u8 statusWindowFlags; // See @c StatusWindowFlag for bit functions
    /** 0x3 */ u8 targetInfo; // See @c TargetInfoFlag for bit functions
    /** 0x4 */ u8 flags; // See @c BattleCommandArgumentFlag for bit functions
} BattleCommandArgument;

enum { BATTLE_SUBMENU_ENTRY_CAPACITY = 32 };

enum {
    BATTLE_DRAW_CHOICE_COUNT = 2,
    BATTLE_DRAW_OPTION_SHOW_MARKER = 0x04,
    BATTLE_DRAW_OPTION_HIDE_TEXT = 0x08
};

/** @brief One entry in an enemy Draw list. */
typedef struct {
    u8 magicOrGfId;
    u8 flags;
    u8 unk2;
    u8 partySnapshotCharacterId;
} BattleEnemyDrawSlot;


/** @brief 0x47-byte sub-entry in @c BattleItemAndEnemyTable.enemyEntries. */
typedef struct {
    BattleEnemyDrawSlot drawSlots[BATTLE_DRAW_OPTION_COUNT];
    u8 name[24];
    u8 pad28[24];
    u8 enemyStatMultipliers[6];
    u8 enemyLevelTier;
} BattleEnemyRuntimeEntry;   /* 0x47 */

/** @brief Battle items and enemy command data at @c g_battleItemAndEnemyTable. */
typedef struct {
    /* 0x000 */ BattleCommandArgument itemArgs[BATTLE_SUBMENU_ENTRY_CAPACITY];      /**< 32 × 5 = 0xA0 bytes. */
    /* 0x0A0 */ BattleEnemyRuntimeEntry enemyEntries[4];  /**< 4 × 0x47 = 0x11C bytes. */
} BattleItemAndEnemyTable;

/** @brief Memory card subsystem data block (g_cardData). */
typedef struct {
    s32 events[8];
    u8 pad20;
    u8 statusByte;
    u8 pad22[2];
    u8 cmdBytes[2][4];
    u8 status[2][4];
    u8 statusAlt[2][4];
} CardDataBlock;

/** @brief Battle OT buffer state. */
typedef struct {
    s32 pktAlloc;
    u8 pad4[0x6C];
    u32 ot[2];
    s32 pktPtr;
    u8 freeSpace[4];
} BattleOtBuf;

typedef struct {
    /** 0x0 */ u8 commandId; // Index into g_kernel.battleCommands
    /** 0x1 */ u8 subMenuFlags; // See @c SubMenuFlag for bit functions
    /** 0x2 */ u8 targetInfo; // See @c TargetInfoFlag for bit functions
    /** 0x3 */ u8 flags; // See @c BattleCommandFlag for bit functions
} BattleCommand;

enum BattleCommandArgumentFlag {
    BATTLE_COMMAND_ARGUMENT_FLAG_TARGETS_KNOCKED_OUT_ALLIES = 0x01, // the cursor can land on KO'd allies
    BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE = 0x02, // greyed out, and picking it sounds the buzzer
    BATTLE_COMMAND_ARGUMENT_FLAG_JUNCTIONED = 0x04, // the spell is junctioned to a stat
    BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY = 0x10 // an unused limit break entry
};

enum BattleCommandFlag {
    BATTLE_COMMAND_FLAG_TARGETS_KNOCKED_OUT_ALLIES = 0x01, // the cursor can land on KO'd allies
    BATTLE_COMMAND_FLAG_UNAVAILABLE = 0x02, // greyed out, and picking it sounds the buzzer
    BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY = 0x04, // show limit arrow on command if set
    BATTLE_COMMAND_FLAG_SINGLE_OR_DOUBLE = 0x08, // asks single or double before showing the commands submenu
    BATTLE_COMMAND_FLAG_MULTICAST = 0x10, // asks single, double or triple if the double or triple bit is set
    BATTLE_COMMAND_FLAG_FLASH = 0x20 // the line flashes
};

/** @brief Battle ID of GF 0; GF n is BATTLE_GF_ID_BASE + n. */
#define BATTLE_GF_ID_BASE 0x40

enum BattleStat {
    BATTLE_STAT_STR = 0,
    BATTLE_STAT_VIT = 1,
    BATTLE_STAT_MAG = 2,
    BATTLE_STAT_SPR = 3,
    BATTLE_STAT_SPD = 4,
    BATTLE_STAT_LCK = 5,
    BATTLE_STAT_EVA = 6, // out of 256, the menu shows value * 100 / 256 as a percentage
    BATTLE_STAT_HIT = 7
};

typedef struct {
    /* 0x000 */ BattleCommand drawChoices[BATTLE_DRAW_CHOICE_COUNT]; // stock/cast
    /* 0x008 */ BattleCommand multicastChoices[3]; // single/double/triple
    /* 0x014 */ u16 summoningTimeLeft;
    /* 0x016 */ u16 summoningTime;
    /* 0x018 */ s16 summoningCurrentHp;
    /* 0x01A */ u16 summoningMaxHp;
    /* 0x01C */ u8 summoningCountDownInProgress;
    /* 0x01D */ u8 summoningGfId;
    /* 0x01E */ BattleCommand abilityCommands[4]; // Attack/Mug + whatever abilities the character has equipped
    /* 0x02E */ BattleCommand limitBreakCommand;
    /* 0x032 */ BattleCommandArgument limitBreakArgs[16]; // e.g. irvines ammo type and quistis's limit break variants
    /* 0x082 */ BattleCommandArgument magicArgs[BATTLE_SUBMENU_ENTRY_CAPACITY];
    /* 0x122 */ BattleCommandArgument gfArgs[16]; 
    /* 0x172 */ s16 currentHp;
    /* 0x174 */ s16 maxHp;
    /* 0x176 */ s16 pad176; // alignment pad, this can be removed.
    /* 0x178 */ u32 currentExp;
    /* 0x17C */ s32 expToNextLevel;
    /* 0x180 */ u32 maxAtb;
    /* 0x184 */ u32 currentAtb;
    /* 0x188 */ u32 battleStatus; // battle statuses currently inflicted on the character, see @c BattleStatusFlag
    /* 0x18C */ s32 atkBattleStatus; // battle statuses the character has a % chance of inflicting on attack, see @c BattleStatusFlag
    /* 0x190 */ s32 characterAbilities; // equipped character abilities, see @c CharacterAbilityFlag
    /* 0x194 */ u16 elemResistances[8]; // indexed by the @c JunctionElement enum
    /* 0x1A4 */ u8 statusResistances[13]; // indexed by the @c JunctionStatus enum
    /* 0x1B1 */ u8 pad1B1; // alignment pad, can be removed
    /* 0x1B2 */ u16 persistentStatus; // persistent statuses currently inflicted on the character, see @c PersistentStatusFlag
    /* 0x1B4 */ u16 atkPersistentStatus; // persistent statuses the character has a % chance of inflicting on attack, see @c PersistentStatusFlag
    /* 0x1B6 */ u16 atkStatusHitChance; // applies to atkBattleStatus and atkPersistentStatus
    /* 0x1B8 */ u8 currentLevel;
    /* 0x1B9 */ u8 modelVariant; // default, seed uniform, galbadia suit etc
    /* 0x1BA */ u8 weaponId; // currently equipped weapon, index into @c g_kernel.weapons
    /* 0x1BB */ u8 stats[8]; // indexed by the @c BattleStat enum
    /* 0x1C3 */ u8 characterId; // see @c CharacterId enum
    /* 0x1C4 */ u8 atkElements; // one bit per element, in @c JunctionElement order
    /* 0x1C5 */ u8 atkElementPercent;
    /* 0x1C6 */ u8 fieldAbilities; // abilities usable outside battle, see @c FieldAbilityFlag
    /* 0x1C7 */ u8 statMultipliers[9]; // in percent, indexed by the @c JunctionType enum
} BattleCharData;    /* 0x1D0: 464 bytes */

enum FieldAbilityFlag {
    FIELD_ABILITY_MOVE_HP_UP = 0x01, // recovers HP while walking
    FIELD_ABILITY_DRAW = 0x02 // can draw from draw points
};

/** @brief GF battle level entry (12 bytes). */
typedef struct {
    /** 0x0 */ s16 hp;
    /** 0x2 */ s16 maxHp;
    /** 0x4 */ u32 exp;
    /** 0x8 */ u8 level;
    /** 0x9 */ u8 sumMagBonus; // Summon magic bonus, in percent
    /** 0xA */ u8 hpPercent; // Max HP as a percentage of the level's curve value
    /** 0xB */ u8 flags;
} BattleGfEntry;

// Bits of BattleGfEntry.flags
#define GF_STATS_BOOST 0x01
#define GF_STATS_LOW_HP 0x80 // HP is below a quarter of max HP

typedef struct {
    u8 itemId;
    s8 quantity;
} BattleItemDrop;

/** @brief Complete battle character/GF state block. */
typedef struct {
    /* 0x000 */ BattleCharData chars[3];          /* 3 party members × 0x1D0 */
    /* 0x570 */ u16 targetMaskWithKoEnemies;
    /* 0x572 */ u16 targetMaskWithKoParty;
    /* 0x574 */ u16 sharedExp[3];
    /* 0x57A */ u16 killBonusExp[3];
    /* 0x580 */ u16 gfSharedExp[16];
    /* 0x5A0 */ u16 gfKillBonusExp[16];
    /* 0x5C0 */ u16 gfAp[16];
    /* 0x5E0 */ BattleItemDrop itemDrops[BATTLE_ITEM_DROP_CAPACITY];
    /* 0x610 */ u8 cardRewardIds[BATTLE_CARD_REWARD_CAPACITY];
    /* 0x618 */ BattleGfEntry gfs[16]; /* 16 × 12 bytes */
    /* 0x6D8 */ u8 abilityFlags;
    /* 0x6D9 */ u8 pad6D9[7];
} BattleCharState; /* 0x6E0 */


/**
 * @brief Battle/scene context struct pointed to by D_800D244C.
 *
 * The @c primList array at +0x70 holds per-bone OT chain heads (indexed
 * by bone id via @c D_800C53B8 in we_object4). Two specific slots are
 * also accessed by name:
 *  - @c primList[1] (+0x74) is the @c colorTag consumed by
 *    @c renderBattleDisplayList
 *  - @c primList[3] (+0x7C) is the main @c otHead chain head used by
 *    @c addPrim-style inserts.
 *
 * The array runs the full remaining 0x4000 bytes of the struct, so the
 * far end doubles as the HUD layer: the map-view drawers link into
 * @c primList[0xFFF] and @c primList[0xFFE], the last two slots.
 */
typedef struct {
    /* 0x0000 */ DRAWENV drawEnv;       /**< Draw-env template, copied to the active env. */
    /* 0x005C */ DISPENV disp;          /**< Display-env template; copied to D_80082C18 in setupWorldRender. */
    /* 0x0070 */ s32 primList[0x1000];   /**< Ordering table; see the depth aliases below. */
} BattleSceneCtx;                       /* 0x4070 */

/* Named aliases for the two specifically-purposed primList slots. */
#define BSC_COLORTAG_IDX 1   /**< primList[1] @ +0x74 — renderBattleDisplayList color tag. */
#define BSC_OTHEAD_IDX   3   /**< primList[3] @ +0x7C — main addPrim chain head. */
#define BSC_HUD_IDX      0xFFF /**< primList[0xFFF] @ +0x406C — map-view HUD layer. */
#define BSC_MARKER_IDX   0xFFE /**< primList[0xFFE] @ +0x4068 — map-view marker layer. */


/** @brief Sound-command queue slot returned by @c QueueBattleActionCommand.
 *
 * The two parameter bytes at +2/+3 are sometimes written as a single u16
 * and sometimes as two separate u8s (callers vary by command id), so they
 * are exposed via U16Split to keep both views available. */
typedef struct {
    u16 unk0;
    U16Split unk2;
} SoundCmd;

/** @brief 4-byte (x,z) position pair used by @c QueueBattlePartyPlacement battle slot layout tables. */
typedef struct {
    u16 x;
    u16 z;
} BattlePosXZ;

enum {
    BATTLE_MESSAGE_RING_SLOT_COUNT = 16,
    BATTLE_MESSAGE_RING_SLOT_SIZE = 0x50
};

enum BattleResultEffectFlags {
    BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY = 0x01,
    BATTLE_RESULT_EFFECT_REPEAT_SCAN = 0x02,
    BATTLE_RESULT_EFFECT_REFRESH_TARGET_MASKS = 0x04,
    BATTLE_RESULT_EFFECT_DEATH_REACTION = 0x08,
    BATTLE_RESULT_EFFECT_PROTECT = 0x10,
    BATTLE_RESULT_EFFECT_SHELL = 0x20,
    BATTLE_RESULT_EFFECT_ENEMY_DEATH = 0x40,
    BATTLE_RESULT_EFFECT_DEFENSE_MASK = BATTLE_RESULT_EFFECT_PROTECT | BATTLE_RESULT_EFFECT_SHELL,
    BATTLE_RESULT_EFFECT_REFLECT = BATTLE_RESULT_EFFECT_PROTECT | BATTLE_RESULT_EFFECT_SHELL
};

enum BattleResultOutcomeFlags {
    BATTLE_RESULT_OUTCOME_HEAL = 0x01,
    BATTLE_RESULT_OUTCOME_CRITICAL_HIT = 0x02,
    BATTLE_RESULT_OUTCOME_MISS = 0x04,
    BATTLE_RESULT_OUTCOME_COVER = 0x08,
    BATTLE_RESULT_OUTCOME_DOUBLE_TRIPLE = 0x10,
    BATTLE_RESULT_OUTCOME_SUMMON_DAMAGE = 0x20
};

enum {
    BATTLE_RESULT_COVER_TARGET_SHIFT = 6
};

/**
 * @brief Battle command queue / scratch buffer at @c 0x800EE4C0.
 */
typedef struct {
    /* 0x00 */ u8 actorSlotIndex;
    /* 0x01 */ u8 commandId;
    /* 0x02 */ u8 commandParameter;
    /* 0x03 */ u8 secondaryAbilityId;
    /* 0x04 */ u8 hitAnimationId;
    /* 0x05 */ u8 effectFlags;         /**< BattleResultEffectFlags */
    /* 0x06 */ u8 outcomeFlags;        /**< BattleResultOutcomeFlags */
    /* 0x07 */ u8 secondaryTargetSlotIndex;
    /* 0x08 */ u8 secondaryHitAnimationId;
    /* 0x09 */ u8 secondaryEffectFlags;
    /* 0x0A */ u8 secondaryOutcomeFlags;
    /* 0x0B */ u8 hitCount;
    /* 0x0C */ u32 primaryHpAmount;        /**< Primary target HP change; outcome flags distinguish damage and recovery. */
    /* 0x10 */ u32 primaryBattleStatus;
    /* 0x14 */ u32 secondaryHpAmount;
    /* 0x18 */ u32 secondaryBattleStatus;
    /* 0x1C */ u16 primaryAbilityId;   /**< Ability or internal action code for the primary command. */
    /* 0x1E */ u16 primaryPersistentStatus;
    /* 0x20 */ u16 secondaryPersistentStatus;
    /* 0x22 */ u8 pad22[6];
    /* 0x28 */ u8 messageTextRing[BATTLE_MESSAGE_RING_SLOT_COUNT][BATTLE_MESSAGE_RING_SLOT_SIZE];
} BattleCommandBuffer;  /* 0x528 */

/** @brief Animated 3D particle/effect entry processed by @c bc_object16.c. */
typedef struct {
    /* 0x00 */ BattleTaskHeader header;
    /* 0x0C */ u16 frameIndex;
    /* 0x0E */ s16 delayFrames;
    /* 0x10 */ s16 positionX;
    /* 0x12 */ s16 positionY;
    /* 0x14 */ s16 positionZ;
    /* 0x16 */ u16 clut;
    /* 0x18 */ u16 rotationY;
    /* 0x1A */ s16 rotationStep;
    /* 0x1C */ s16 radialScale;
    /* 0x1E */ s16 radialScaleStep;
    /* 0x20 */ s16 verticalScale;
    /* 0x22 */ s16 verticalScaleStep;
} BattleMeshParticleTask;

typedef struct BattleEffectMesh {
    /* 0x00 */ u32 primitiveDataOffset;
    /* 0x04 */ s32 vertexCount;
    /* 0x08 */ SVECTOR vertices[0];
} BattleEffectMesh;

typedef struct {
    /* 0x00 */ BattleEffectMesh *mesh;
    /* 0x04 */ SVECTOR *vertices;
    /* 0x08 */ union {
        u32 packed;
        CVECTOR channels;
    } farColor;
    /* 0x0C */ s32 depthCue;
    /* 0x10 */ u16 texturePage;
    /* 0x12 */ u16 unk12;
    /* 0x14 */ s32 clutOverride;
    /* 0x18 */ u32 textureUvOffset;
    /* 0x1C */ s32 flags;
    /* 0x20 */ s32 *primitiveCursor;
    /* 0x24 */ s32 nclipResult;
    /* 0x28 */ u32 unk28;
    /* 0x2C */ s32 orderingTableDepth;
    /* 0x30 */ u32 gteFlags;
    /* 0x34 */ u8 unk34[0x24];
} BattleEffectPrim; /* 0x58 */

/* ---------------------------------------------------------------- *
 *  Battle data symbols (battle overlay region).
 * ---------------------------------------------------------------- */

extern u8              g_debugMenuEntered;   /**< Cleared once at boot by loadKernel and set only by
                                            the debug overlay's entry, which only RunBattleModes state 4
                                            reaches; gates the magic menu's refill-all shortcut. */
extern BattleCharState g_battleChars;  // 0x80078720
extern BattleConfig    g_battleConfig; // 0x80082C08
extern const u8        g_battleRandomByteTable[BATTLE_RANDOM_TABLE_SIZE];
extern BattleSceneCtx* D_800D244C;
extern BattlePosXZ     g_battleSinglePartyStartPosition;
extern BattlePosXZ     g_battleDuoPartyStartPositions[2];
extern BattlePosXZ     g_battleTrioPartyStartPositions[3];
extern CVECTOR g_battleDefaultModelColorCode;
extern CVECTOR g_battleDefaultShadowColorCode;
extern u8              g_battleCommandAnimationSequenceIds[];
extern u8              g_battlePendingActionQueueSlotIndex;
extern u8              g_battleEmptyAiMessage[];
extern u8 g_battleBerserkScriptEnd[1];
extern u8              g_battleMessageRingWriteIndex;
extern u8              g_battleDialogueRingWriteIndex;
extern u8 g_battleDialogueTextRing[BATTLE_MESSAGE_RING_SLOT_COUNT][BATTLE_MESSAGE_RING_SLOT_SIZE];
extern BattleSystem    g_battleSystem;
extern BattleCommandBuffer    g_battleCommandBuffer;
extern BattleItemAndEnemyTable g_battleItemAndEnemyTable;
extern u8              g_battleRandomCursors[BATTLE_RANDOM_CURSOR_COUNT];
extern u8              g_battleRandomCursorIndex;
extern u8              g_battleAttackElementPercent;
extern u8              g_battleAttackElementMask;
extern u8              g_battleAttackStatusAccuracy;
extern u8              g_battleAttackHitRateOrModifier;
extern u8              g_battleAttackCriticalHitBonus;
extern u8              g_battleGfPowerModifier;
extern u8              g_battleGfLevelModifier;
extern u8              g_battleGfAttackLevel;
extern u8              g_battleGfSumMagBonus;
extern u16             g_battleAttackPersistentStatusMask;
extern s32             g_battleAttackTemporaryStatusMask;
extern u8              g_battleGfDamagePercent;
extern u8              g_battleShotAmmoCount;
extern u8              g_battleAiTargetEligibility[BATTLE_ENTITY_SLOT_COUNT];
extern u8              g_battleMessageComposeBuffer[];

enum {
    BATTLE_MODEL_POLYGON_ALIGNMENT = sizeof(u32)
};

enum {
    BATTLE_ACTION_CAMERA_VARIANT_COUNT = 6,
    BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG = 0x8000,
    BATTLE_SLOT_FLAG2_EXTENDED_LINKED_STATUS_SYNC = 0x0040,
    BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE = 0x0004
};

extern u16 g_battleTargetProjectionAndCameraFlags;

/* ---------------------------------------------------------------- *
 *  Battle-overlay function prototypes (battle internals).
 * ---------------------------------------------------------------- */

void StartBattlePartyNameUpload(u8 *uploadComplete);

enum {
    BATTLE_MENU_TEXT_MAGIC_PLURAL_SUFFIX = 0x08,
    BATTLE_MENU_TEXT_OBTAINED_PREFIX = 0x09,
    BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS = 0x0B,
    BATTLE_MENU_TEXT_STOLEN_PREFIX = 0x13,
    BATTLE_MENU_TEXT_NAME_SUFFIX = 0x1B,
    BATTLE_MENU_TEXT_ALL_MAGIC_STOLEN = 0x75,
    BATTLE_MENU_TEXT_MAGIC_SINGULAR_SUFFIX = 0x76
};

enum { BATTLE_TEXT_NO_SEPARATOR = 7 };

u8 *ComposeBattleMessageText(const u8 *firstPart, u8 separator, const u8 *secondPart);

/* --- Battle animation lifecycle --- */

void UpdateBattleVSyncFrame(void); /* bc_object17: overlay VSync handler (RENDER_BATTLE) */



/* ---------------------------------------------------------------- *
 * Records the effect overlays share with battle.bin
 * ---------------------------------------------------------------- */

enum {
    BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED = 0x0100,
    BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED = 0x0200,
    BATTLE_MODEL_ANIMATION_STATE_UNLOADED = 0,
    BATTLE_MODEL_ANIMATION_STATE_LOADING = 1,
    BATTLE_MODEL_ANIMATION_STATE_LOADED = 2
};

typedef struct BattleAnimationObjectRef {
    u8 modelId;
    u8 state;
    u16 unk02;
    struct EffectMesh *mesh;
} BattleAnimationObjectRef;

typedef struct BattleModelAnimationState {
    u8 animationId;
    u8 flags;
    s16 streamByteOffset;
    s16 streamBitOffset;
    u8 currentFrame;
    u8 frameCount;
} BattleModelAnimationState;

union BattleAnimationDecodeState {
    BattleModelAnimationState fields;
    u16 packedControl;
    u32 controlAndStreamByteOffset;
};

typedef struct BattleAnimationObject {
    BattleAnimationObjectRef object;
    struct EffectMesh *alternateMesh;
    union BattleAnimationDecodeState decode;
} BattleAnimationObject;

struct EffectAttachment {
    /* 0x00 */ BattleAnimationObject animation;
    /* 0x14 */ SVECTOR rotation;
    /* 0x1C */ SVECTOR translation;
    /* 0x24 */ MATRIX mtx;
}; /* 0x44 */

enum {
    BATTLE_SCRIPT_VARIABLE_BANK_SIZE = 8,
    BATTLE_SCRIPT_BANK_VARIABLE_FIRST = 0x78,
    BATTLE_SCRIPT_BANK_VARIABLE_LAST = 0x7F
};

typedef struct {
    /* 0x00 */ u8 scriptId;
    /* 0x01 */ u8 delayFrames;
    /* 0x02 */ u8 defaultScriptId;
    /* 0x03 */ u8 pendingScriptId;
    /* 0x04 */ s16 mainScriptVariables[BATTLE_SCRIPT_VARIABLE_BANK_SIZE];
    /* 0x14 */ s16 localVariables[BATTLE_SCRIPT_VARIABLE_BANK_SIZE];
    /* 0x24 */ union {
        SVECTOR vector;
        struct {
            s16 offsetX;
            s16 offsetY;
            s16 offsetZ;
            u8 frameCount;
            u8 secondaryScriptId;
        } fields;
    } localPosition;
    /* 0x2C */ u16 flags;
    /* 0x2E */ u16 scriptOffset;
    /* 0x30 */ s16 secondaryScriptVariables[BATTLE_SCRIPT_VARIABLE_BANK_SIZE];
} BattleScriptState; /* 0x40 */

typedef struct {
    s16 minX;
    u16 minY;
    s16 minZ;
    s16 maxX;
    s16 maxY;
    s16 maxZ;
} BattleModelBounds;

/**
 * @brief One battle entity slot; @ref g_battleEntitySlots holds seven of them.
 *
 * Both binaries index the table: battle.bin through the symbol, the effect
 * overlays through a pointer they are handed. Three sites in battle take the
 * table address into a local before indexing -- indexing inline emits the
 * multiply ahead of the address and does not match.
 */
enum {
    BATTLE_MODEL_FLAG_BIT_COUNT = 32
};

typedef struct {
    u8 modelFlagCounters[BATTLE_MODEL_FLAG_BIT_COUNT];
} BattleEntityStatusState;

union BattleModelColorCode {
    u32 packed;
    CVECTOR channels;
};

typedef struct BattleEffectSlot {
    /* 0x00 */ union {
        u32 packed;
        struct {
            u16 flags;
            u16 secondaryFlags;
        } fields;
    } stateFlags;
    /* 0x04 */ u8 entityId;
    /* 0x05 */ u8 effectState;
    /* 0x06 */ u8 effectFrame;
    /* 0x07 */ u8 fadeOverlayIntensity;
    /* 0x08 */ s32 modelFlags;
    /* 0x0C */ SVECTOR rotation;   /**< The Y component is the model's facing angle. */
    /* 0x14 */ SVECTOR basePosition;
    /* 0x1C */ SVECTOR pos;        /**< Where the slot's model stands; @c vy is
                                        the origin a model's Y bounds are summed
                                        with. @c pad holds its vertical offset. */
    /* 0x24 */ s16 shadowPlaneY;
    /* 0x26 */ s16 effectSizeFactor;
    /* 0x28 */ union BattleModelColorCode modelColorCode;
    /* 0x2C */ union BattleModelColorCode shadowColorCode;
    /* 0x30 */ VECTOR *additionalModelScale;
    /* 0x34 */ BattleModelBounds bounds;
    /* 0x40 */ MATRIX mtx;         /**< Pose the effect's render matrices start from. */
    /* 0x60 */ BattleAnimationObject modelAnimation;
    /* 0x74 */ BattleScriptState *scriptState;
    /* 0x78 */ struct EffectAttachment *attachment;
    /* 0x7C */ u32 visibleModelPartsMask;         /**< Bit @c n set: mesh part @c n is drawn. */
    /* 0x80 */ u8 weaponTier;
    /* 0x81 */ u8 modelVariant;
    /* 0x82 */ u8 actionCameraVariant;
    /* 0x83 */ u8 cameraAnimationTriggerAccumulator;
    /* 0x84 */ struct BattleModelResource *modelResource;
    /* 0x88 */ BattleEntityStatusState *statusState;
    /* 0x8C */ struct BattleEffectSlot *linkedSlot;
    /* 0x90 */ u8 blinkTimer;
    /* 0x91 */ u8 cameraScriptValue;
    /* 0x92 */ s16 defaultScriptMinY;
    /* 0x94 */ s16 modelScaleX;
    /* 0x96 */ s16 modelScaleY;
    /* 0x98 */ s16 modelScaleZ;
    /* 0x9A */ s16 modelScale;
} BattleEffectSlot; /* 0x9C */

/** @brief Per-entity battle records the effect overlays pose their models from. */
enum {
    BATTLE_ENTITY_ID_C0M126 = 0x8E,
    BATTLE_ENTITY_ID_C0M127 = 0x8F
};

extern BattleEffectSlot g_battleEntitySlots[7];

struct BattleTaskPool;
extern struct BattleTaskPool *g_battleActionEffectTaskPoolPtr;

enum {
    BATTLE_CAMERA_SELECTION_NONE = -1,
    BATTLE_CAMERA_RESET_TARGET_SELECTION = 1,
    BATTLE_CAMERA_SCRIPT_VAR_ANIMATION_INDEX = 0,
    BATTLE_CAMERA_SCRIPT_VAR_FINISHER_PENDING = 1,
    BATTLE_CAMERA_SCRIPT_VAR_FLAGS = 0x10
};

extern s16 g_battleCameraScriptLocalVariables[BATTLE_SCRIPT_VARIABLE_BANK_SIZE];

union BattleCameraAnimationFlags {
    u16 value;
    struct {
        u8 activeMask;
        u8 controlFlags;
    } bytes;
};

extern union BattleCameraAnimationFlags g_battleCameraAnimationFlags;

enum {
    BATTLE_SLOT_FLAG_ACTIVE = 0x0002,
    BATTLE_SLOT_FLAG_HIDDEN = 0x0004
};
#define BATTLE_SLOT_FLAG_HIDE_SHADOW 0x20

/**
 * @brief The battle renderer's graphics context.
 *
 * Only the members reached from C are named; the rest of the record is still
 * battle.bin's own.
 */
typedef struct {
    /* 0x0000 */ u32 leadingOT[5];
    /* 0x0014 */ u32 frontOT[12]; /**< Ordering table the screen overlays link into. */
    /* 0x0044 */ u32 ot[0xFFF]; /**< Base for model and effect primitives. */
    /* 0x4040 */ u32 effectShadowOT[4];
    /* 0x4050 */ u32 betweenShadowOTs[5];
    /* 0x4064 */ u32 entityShadowOT[4];
    /* 0x4074 */ u32 remainingOT[0x105];
} BattleGfx;

enum {
    BATTLE_SCREEN_TINT_COUNT = 4
};

union BattleTintColor {
    u32 packed;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 unk2B;
    } channels;
};

/**
 * @brief The skeleton and part table an effect's mesh is drawn from.
 *
 * @c parts[0] is the part count; @c parts[1..] are the byte offsets of each
 * part's command stream, measured from the table itself.
 */
typedef struct EffectMesh {
    /* 0x00 */ struct EffectSkeleton *skeleton;
    /* 0x04 */ u32 *parts;
    /* 0x08 */ union BattleModelAnimationBank *modelAnimationBank;
    /* 0x0C */ union BattleAnimationScriptBank *animationScriptBank;
} EffectMesh;

/** Each stage model carries its own screen-tint level and color. */
typedef struct {
    /* 0x00 */ union {
        u32 packed;
        struct {
            u8 stageOverlayId;
            u8 flags;
            u16 level;
        } fields;
    } control;
    /* 0x04 */ EffectMesh mesh;
    /* 0x14 */ BattleAnimationObjectRef animationObject;
    /* 0x1C */ EffectMesh *alternateMesh;
    /* 0x20 */ u8 animationId;
    /* 0x21 */ u8 animationFlags;
    /* 0x22 */ s16 streamByteOffset;
    /* 0x24 */ s16 streamBitOffset;
    /* 0x26 */ u8 currentFrame;
    /* 0x27 */ u8 frameCount;
    /* 0x28 */ union BattleTintColor color;
} BattleTint; /* 0x2C */

extern BattleTint g_battleStageModelTints[BATTLE_SCREEN_TINT_COUNT];

/**
 * @name Battle state flags -- @ref g_battleStateFlags
 *
 * One word the battle loop and its effects both test.
 * @{
 */
#define BATTLE_STATE_ANIMATION_PAUSED 0x1
#define BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE 0x10
#define BATTLE_STATE_CAMERA_SCRIPT_PAUSED 0x100
#define BATTLE_STATE_PAUSED_FOR_CD_READ 0x200
/** @} */

/** @brief State the battle loop and its effects share; see the flags above. */
extern s32 g_battleStateFlags;

enum {
    BATTLE_CAMERA_MODE_DISABLED = 0,
    BATTLE_CAMERA_MODE_FREQUENCY_BASED = 1,
    BATTLE_CAMERA_MODE_ALWAYS = 2,
    BATTLE_CAMERA_MODE_PRESERVE_ANIMATION = 3
};

enum {
    BATTLE_CAMERA_BLEND_SHIFT = 12,
    BATTLE_CAMERA_BLEND_COMPLETE = 1 << BATTLE_CAMERA_BLEND_SHIFT
};

extern s16 g_battleCameraReturnBlend;
extern s16 g_battleProjectionDistance;
extern u8 g_battleActionCameraMode;
extern SVECTOR g_battleCameraPosition;
extern SVECTOR g_battleCameraTargetPosition;
extern s16 g_battleCameraRoll;
extern SVECTOR g_battleCameraTranslationOffset;
extern MATRIX g_battleCameraMatrix;
extern s32 g_battleCameraTargetDistance;

typedef struct {
    BattleGfx *graphics;
    s32 polygonPacketCount;
    u8 *cursor;
} BattleFramePacketState;

extern BattleFramePacketState g_battleFramePackets;

static inline BattleGfx *GetBattleGraphics(void) {
    BattleGfx **graphics = &g_battleFramePackets.graphics;
    return *graphics;
}

extern u8 *g_battlePacketBufferEnd;
extern u8 *g_battlePacketCursor;


#endif /* BATTLE_H */
