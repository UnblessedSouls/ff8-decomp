#include "common.h"
#include "status.h"
#include "battle/bc_object9.h"
#include "battle/bc_object10.h"
#include "item.h"
#include "battle/bc_object21.h"
#include "ui/text.h"
#include "ui/sprite.h"
#include "ui/icon.h"
#include "battle/bc_object12.h"
#include "psxsdk/libetc.h"
#include "battle.h"
#include "game.h"
#include "gamestate.h"
#include "kernel.h"
#include "battle/bc_object1.h"
#include "battle/bc_object4.h"
#include "battle/bc_object7.h"
#include "battle/bc_object11.h"
#include "battle/bc_object14.h"
#include "battle/bc_object13.h"
#include "battle/bc_object15.h"
#include "battle/bc_object17.h"
#include "battle/bc_object20.h"
#include "snd_init.h"

/**
 * @file bc_object9.c
 * @brief Battle frame and entity tasks, status timers, messages, automatic actions.
 */

enum {
    BATTLE_STATUS_REGEN = 0x10,
    BATTLE_STATUS_PETRIFYING = 0x1000,
    BATTLE_REGEN_INTERVAL = 60
};

enum {
    BATTLE_MESSAGE_DECIMAL_RADIX = 10,
    BATTLE_MESSAGE_BLANK_DIGIT = BATTLE_MESSAGE_DECIMAL_RADIX
};

enum {
    BATTLE_STATUS_TIMER_SPEED_OFFSET = 1,
    BATTLE_STATUS_TIMER_SPEED_SCALE = 4,
    BATTLE_STATUS_TIMER_SLOWED_STEP = 1,
    BATTLE_STATUS_TIMER_NORMAL_STEP = 2,
    BATTLE_STATUS_TIMER_HASTENED_STEP = 3,
    BATTLE_STATUS_TIMER_PAUSED_STEP = 0,
    BATTLE_STATUS_TIMER_SLEEP_INDEX = 0,
    BATTLE_STATUS_TIMER_STOP_INDEX = 3
};

enum {
    BATTLE_STATUS_TEXT_PROTECT = 0x4E,
    BATTLE_STATUS_TEXT_SHELL = 0x4F,
    BATTLE_STATUS_TEXT_REFLECT = 0x50,
    BATTLE_STATUS_TEXT_EXPIRED = 0x74
};

enum {
    BATTLE_CONFUSION_COMMAND_SLOT_COUNT = 4,
    BATTLE_CONFUSION_TARGET_ROLL_DIVISOR = 3
};

enum { BATTLE_ITEM_RANDOM_SELECTION_ALLOWED = 1 };

enum {
    BATTLE_ANGEL_WING_NO_MAGIC = 0xFF
};

enum {
    BATTLE_ODIN_OPENING_SUMMON_RESISTANCE_INDEX = 24,
    BATTLE_ODIN_OPENING_SUMMON_RESISTANCE_THRESHOLD = 200,
    BATTLE_ODIN_OPENING_SUMMON_CHANCE = 32,
    BATTLE_ODIN_OPENING_SUMMON_ABILITY_ID = 0,
    BATTLE_GILGAMESH_FIRST_ABILITY_ID = 7,
    BATTLE_GILGAMESH_ATTACK_ROLL_WIDTH = 64
};

enum {
    BATTLE_GILGAMESH_PERIODIC_SUMMON_CHANCE = 12,
    BATTLE_GILGAMESH_OPENING_SUMMON_CHANCE = 8,
    BATTLE_PHOENIX_PARTY_DEFEAT_CHANCE = 64,
    BATTLE_SCENE_EXCLUDES_DEFEAT_REVIVAL = 317
};

enum {
    BATTLE_ANGELO_LEARNED_RUSH = 0x01,
    BATTLE_ANGELO_LEARNED_RECOVER = 0x02,
    BATTLE_ANGELO_LEARNED_REVERSE = 0x04,
    BATTLE_ANGELO_LEARNED_SEARCH = 0x08,
    BATTLE_ANGELO_DAMAGE_REACTION_CHANCE = 16,
    BATTLE_ANGELO_DEFEAT_REACTION_CHANCE = 32,
    BATTLE_ANGELO_PERIODIC_RECOVER_CHANCE = 8,
    BATTLE_ANGELO_RINOA_REVERSE_CHANCE = 8,
    BATTLE_ANGELO_OTHER_MEMBER_REVERSE_CHANCE = 2,
    BATTLE_ANGELO_PERIODIC_SEARCH_CHANCE = 8
};

enum {
    BATTLE_CAMERA_FREQUENCY_MAX = 4,
    BATTLE_SHARED_TASK_CAPACITY = 8,
    BATTLE_SHARED_TASK_SIZE = 0x2C
};

enum { BATTLE_SCENE_ULTIMECIA_FINAL_BATTLE = 511 };

enum {
    BATTLE_COMMON_RESOURCE_INDEX = 0xA5,
    BATTLE_TEXTURE_WORKSPACE_SIZE = 0x60000
};

enum {
    BATTLE_COMMON_REQUEST_LOAD,
    BATTLE_COMMON_WAIT_FOR_LOAD,
    BATTLE_COMMON_WAIT_FOR_SAMPLE_BANK
};

enum BattleQueueSystemCommandType {
    BATTLE_QUEUE_COMMAND_DISABLE_DISPLAY = 0x02,
    BATTLE_QUEUE_COMMAND_FADE_IN_SCREEN = 0x03,
    BATTLE_QUEUE_COMMAND_UPLOAD_PARTY_NAMES = 0x0E
};

enum {
    BATTLE_SCREEN_FADE_IN_DURATION = 15,
    BATTLE_SCREEN_FADE_OUT_DURATION = 13,
    BATTLE_PACKET_BUFFER_COMMAND_PARAMETER = 20
};

enum {
    BATTLE_MESSAGE_TASK_CAPACITY = 8,
    BATTLE_MESSAGE_PRIORITY_COUNT = BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE - BATTLE_MESSAGE_PRIORITY_ACTION + 1,
    BATTLE_MESSAGE_PRIORITY_UNCLAIMED = 0,
    BATTLE_MESSAGE_PRIORITY_CLAIMED = 1,
    BATTLE_MESSAGE_DURATION_EXPIRED = 0xFF,
    BATTLE_MESSAGE_TASK_STATE_INITIAL = 0,
    BATTLE_MESSAGE_SCREEN_WIDTH = 320,
    BATTLE_MESSAGE_TEXT_VERTICAL_OFFSET = 0,
    BATTLE_MESSAGE_ACTION_NAME_WINDOW_WIDTH = 160,
    BATTLE_MESSAGE_ACTION_NAME_TEXT_WIDTH = 144,
    BATTLE_MESSAGE_WIDE_WINDOW_WIDTH = 304,
    BATTLE_MESSAGE_WIDE_TEXT_WIDTH = 288
};

enum {
    BATTLE_DEFAULT_TIM_RESOURCE_INDEX = 0xA3,
    BATTLE_PARTY_NAME_FONT_RESOURCE_INDEX = 0xA4,
    BATTLE_TEXTURE_LOAD_COMPLETE = 0xFF
};

enum {
    BATTLE_TEXTURE_REQUEST_LOAD,
    BATTLE_TEXTURE_WAIT_FOR_LOAD,
    BATTLE_TEXTURE_UPLOAD_QUEUED
};

enum {
    BATTLE_MUSIC_COMMAND_UPLOAD_BANK = 1,
    BATTLE_MUSIC_COMMAND_START_SEQUENCE = 2,
    BATTLE_MUSIC_COMMAND_SET_VOLUME = 3,
    BATTLE_MUSIC_COMMAND_FADE_OUT = 4
};

enum {
    BATTLE_MUSIC_LOAD_REQUEST_BANK,
    BATTLE_MUSIC_LOAD_WAIT_FOR_BANK,
    BATTLE_MUSIC_LOAD_COMPLETE
};

enum {
    BATTLE_MUSIC_BANK_UPLOAD_MODE = 0,
    BATTLE_MUSIC_ACTIVE_SEQUENCE = 0,
    BATTLE_MUSIC_VOLUME_IMMEDIATE = 0,
    BATTLE_MUSIC_GROUP_MASK = 1 << BATTLE_SOUND_GROUP_MUSIC,
    BATTLE_MASTER_VOLUME_FULL = 0x7F
};

enum {
    BATTLE_SCRATCHPAD_ALIGNMENT = 4
};

enum {
    BATTLE_MODEL_POINT_FORCE_BONE_END = 0x80,
    BATTLE_MODEL_POINT_FACTOR_SHIFT = 12,
    BATTLE_MODEL_POINT_FACTOR_FULL_BONE = ONE,
    BATTLE_MODEL_POINT_POSITION_SUCCESS = 0,
    BATTLE_MODEL_POINT_POSITION_INACTIVE = -1
};

enum {
    BATTLE_MESH_OVERRIDE_SKELETON = 1 << 0,
    BATTLE_MESH_OVERRIDE_PARTS = 1 << 1,
    BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS = 1 << 2,
    BATTLE_MESH_OVERRIDE_ANIMATION_SCRIPTS = 1 << 3
};

enum {
    BATTLE_SAVED_DEFAULT_SCRIPT_VARIABLE = BATTLE_SCRIPT_VARIABLE_BANK_SIZE - 1
};

enum {
    BATTLE_SLOT_FLAG2_HIDE_SHADOW = 0x0020,
    BATTLE_SLOT_SHADOW_BLOCK_MASK = BATTLE_SLOT_FLAG_HIDE_SHADOW | (BATTLE_SLOT_FLAG2_HIDE_SHADOW << 16),
    BATTLE_SHADOW_BLACK_COLOR_CODE = 0x32000000,
    BATTLE_SHADOW_PACKET_BYTES = 0xF0,
    BATTLE_MODEL_YAW_QUARTER_TURN = 0x400
};

enum {
    BATTLE_BLINK_CLOSE_FRAME = 1,
    BATTLE_BLINK_DELAY_RANGE = 45,
    BATTLE_BLINK_DELAY_MIN = 15,
    BATTLE_MODEL_SCALE_FIXED_SHIFT = 12,
    BATTLE_MODEL_FLAG_BLINK_BLOCK_MASK = BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK | BATTLE_MODEL_FLAG_SLEEP,
    BATTLE_SLOT_RENDER_BLOCK_MASK =
        BATTLE_SLOT_FLAG_HIDDEN |
        ((BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE | BATTLE_SLOT_FLAG2_FADE_OUT_COMPLETE) << 16),
    BATTLE_ENTITY_SCRIPT_PAUSE_MASK = BATTLE_STATE_ANIMATION_PAUSED | BATTLE_STATE_PAUSED_FOR_CD_READ,
};

enum {
    BATTLE_SLOT_FLAG_OCCUPIED = 0x0001,
    BATTLE_ENTITY_LOAD_START = 0,
    BATTLE_ENTITY_LOAD_WAIT_PRIMARY = 1,
    BATTLE_ENTITY_LOAD_WAIT_SECONDARY = 2
};

enum {
    BATTLE_ENTITY_MODEL_ANIMATION_NONE = 0xFF,
    BATTLE_ENTITY_SCALE_ONE = 1 << BATTLE_MODEL_SCALE_FIXED_SHIFT,
    BATTLE_ENTITY_EFFECT_SIZE_MULTIPLIER = 4,
    BATTLE_ENTITY_CAMERA_FORCE_SCRIPT_VALUE_4 = 4,
    BATTLE_ENTITY_CAMERA_FORCE_SCRIPT_VALUE_5 = 8,
    BATTLE_ENTITY_CAMERA_SCRIPT_INVERTED_MAX = 3,
    BATTLE_ENTITY_CAMERA_SCRIPT_VALUE_4 = 4,
    BATTLE_ENTITY_CAMERA_SCRIPT_VALUE_5 = 5
};

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *slot;
} BattleEntityTask;

typedef struct {
    u32 unk00;
    u32 textureOffset;
    u32 nameFontOffset;
    u32 sampleBankOffset;
} BattleCommonResourceHeader;

typedef struct {
    union {
        NameStrip strips[PARTY_SLOT_COUNT];
        u32 imageWords[sizeof(NameStrip) * PARTY_SLOT_COUNT / sizeof(u32)];
    } image;
    union {
        NameFont font;
        BattleCommonResourceHeader common;
        u8 bytes[BATTLE_TEXTURE_WORKSPACE_SIZE - sizeof(NameStrip) * PARTY_SLOT_COUNT];
    } resource;
} BattlePartyNameWorkspace;

typedef struct {
    BattleTaskHeader header;
    u8 state;
    u8 unk0D;
    u8 remainingFrames;
    u8 displayPriority;
    s16 windowWidth;
    u8 textHorizontalOffset;
    u8 windowIconId;
    u8 *text;
} BattleMessageTask;

extern struct BattleTaskPool g_battleEntityTaskPool;
extern BattleEntityTask g_battleEntityTasks[BATTLE_ENTITY_SLOT_COUNT];
extern struct BattleTaskPool g_battleSharedTaskPool;
extern u8 g_battleSharedTaskStorage[BATTLE_SHARED_TASK_CAPACITY][BATTLE_SHARED_TASK_SIZE];
/* Party-name rendering uses the overlay load address as workspace. */
extern BattlePartyNameWorkspace func_801A0000;
extern struct BattleTaskPool g_battleMessageTaskPool;
extern BattleMessageTask g_battleMessageTasks[BATTLE_MESSAGE_TASK_CAPACITY];
extern BattleMessageTask *g_battleDisplayedMessage;
extern u8 g_battleMessagePriorityClaims[BATTLE_MESSAGE_PRIORITY_COUNT + 1];
extern u8 g_battleC0M127ModelPointSelectors[BATTLE_MODEL_POINT_SELECTOR_COUNT];
extern struct EffectAttachment g_battlePartyModelAttachments[BATTLE_PARTY_SLOT_COUNT];
extern BattleScriptState g_battleEntityScriptStates[BATTLE_ENTITY_SLOT_COUNT];
extern BattleEntityStatusState g_battleEntityStatusStates[BATTLE_ENTITY_SLOT_COUNT];
extern u8 g_battleMessageScratchBuffer[];
extern u8 *g_battleScratchpadCursor;
extern u8 g_battleMusicCommand;
extern u8 g_battleMusicBankTogglePending;
extern SndBankDesc *g_battleMusicBank;
extern u8 *g_battleMusicSequenceData;
extern s32 g_battleMusicSequenceSize;
extern u8 g_battleMusicCommandPending;
extern s32 g_battleMusicRampDuration;
extern s32 g_battleMusicTargetVolume;
extern u8 *g_battleMusicSequenceBuffer;
extern struct BattleTaskPool *g_battleEntityTaskPoolPtr;
extern struct BattleTaskPool *g_battleActionQueueTaskPoolPtr;
extern struct BattleTaskPool *g_battleSharedTaskPoolPtr;
extern struct BattleTaskPool *g_battleModelEffectTaskPoolPtr;
extern struct BattleTaskPool *g_battleTargetEffectTaskPoolPtr;
extern RECT g_battleCommonPartyNameStripVramRect;
extern RECT g_battlePartyNameStripVramRect;
extern u8 g_battleDisplayedMessagePriority;
extern RECT g_battleMessageWindowRect;
extern SVECTOR g_battleModelPointLocalOffset;

static s32 HandleBattleDoomOrPetrifyingExpiry(s32 entitySlotIndex, s32 statusMask);
static void QueueBattleStatusExpiryMessage(u8 *entityName, u8 *statusName);
static void QueueBattleBarrierExpiryMessages(s32 entitySlotIndex, s32 statusMask);
static void QueueBattleRegenEvent(s32 entitySlotIndex);
static void CheckBattleRegenInterval(s32 statusMask, s16 remainingTimerTicks, s32 entitySlotIndex, s16 timerStep);
static s32 SelectBattleAngelWingMagic(s32 actorSlotIndex);
static s32 CanBattleOdinSummonTargetEnemies(void);
static void InitializeBattleMessageDisplay(void);
static void UpdateBattleMessageDisplay(void);


u8 *CopyBattleMessageToRingBuffer(const u8 *text) {
    g_battleMessageRingWriteIndex %= BATTLE_MESSAGE_RING_SLOT_COUNT;
    CopyBattleText(g_battleCommandBuffer.messageTextRing[g_battleMessageRingWriteIndex], text);
    return g_battleCommandBuffer.messageTextRing[g_battleMessageRingWriteIndex++];
}

/**
 * @brief Copy a string to g_battleMessageScratchBuffer and return the buffer pointer.
 *
 * @param source Source string to copy.
 * @return Pointer to g_battleMessageScratchBuffer.
 */
u8 *CopyBattleMessageToScratchBuffer(const u8 *source) {
    u8 *destination = g_battleMessageScratchBuffer;
    CopyBattleText(destination, source);
    return destination;
}

u8 *GetBattleCombineEntryDescription(s32 entryId) {
    return resolveKernelPtr(g_kernel.rinoaLimitBreaks1[entryId].descOffset, g_kernel.rinoaLimitBreaks1Text);
}

u8 *CopyBattleDialogueToRingBuffer(const u8 *text) {
    g_battleDialogueRingWriteIndex %= BATTLE_MESSAGE_RING_SLOT_COUNT;
    CopyBattleText(g_battleDialogueTextRing[g_battleDialogueRingWriteIndex], text);
    return g_battleDialogueTextRing[g_battleDialogueRingWriteIndex++];
}

u8 GetBattleMessageDecimalDigits(u32 number, u8 *digits) {
    s32 digitIndex;

    for (digitIndex = 0; digitIndex < BATTLE_MESSAGE_NUMBER_DIGITS; digitIndex++) {
        digits[BATTLE_MESSAGE_NUMBER_DIGITS - 1 - digitIndex] = number % BATTLE_MESSAGE_DECIMAL_RADIX;
        number /= BATTLE_MESSAGE_DECIMAL_RADIX;
    }

    for (digitIndex = 0; digitIndex < BATTLE_MESSAGE_NUMBER_DIGITS - 1; digitIndex++) {
        if (digits[digitIndex] != 0) {
            return BATTLE_MESSAGE_NUMBER_DIGITS - digitIndex;
        }

        digits[digitIndex] = BATTLE_MESSAGE_BLANK_DIGIT;
    }

    return 1;
}

u8 *FormatBattleMessageNumber(u32 number, u8 *text) {
    s32 digitIndex;
    u8 digits[BATTLE_MESSAGE_NUMBER_DIGITS];
    u8 *textCursor;

    textCursor = text;
    for (digitIndex = BATTLE_MESSAGE_NUMBER_DIGITS - GetBattleMessageDecimalDigits(number, digits);
         digitIndex < BATTLE_MESSAGE_NUMBER_DIGITS;
         digitIndex++) {
        if (digits[digitIndex] != BATTLE_MESSAGE_BLANK_DIGIT) {
            *textCursor++ = EncodeBattleMessageDigit(digits[digitIndex]);
        }
    }

    *textCursor = 0;
    return text;
}

static s32 GetBattleStatusHighestSetBit(u32 statusMask) {
    s32 bitIndex;

    for (bitIndex = 0; bitIndex < 32; bitIndex++) {
        if (statusMask == 1) {
            return bitIndex;
        }

        statusMask >>= 1;
    }

    return bitIndex;
}

void StartBattleEntityStatusTimer(s32 entitySlotIndex, u32 statusMask) {
    s32 statusBitIndex;

    statusBitIndex = GetBattleStatusHighestSetBit(statusMask);
    if (statusBitIndex < BATTLE_TIMED_STATUS_COUNT) {
        u8 baseDuration = g_kernel.misc.statusTimers[statusBitIndex];
        s32 speedMultiplier = (g_gameState.config.battleSpeed + BATTLE_STATUS_TIMER_SPEED_OFFSET) *
                              BATTLE_STATUS_TIMER_SPEED_SCALE;
        g_battleSystem.entities[entitySlotIndex].statusTimers[statusBitIndex] = baseDuration * speedMultiplier;
    }
}

void StopBattleEntityStatusTimer(s32 entitySlotIndex, u32 statusMask) {
    s32 statusBitIndex = GetBattleStatusHighestSetBit(statusMask);
    if (statusBitIndex < BATTLE_TIMED_STATUS_COUNT) {
        g_battleSystem.entities[entitySlotIndex].statusTimers[statusBitIndex] = BATTLE_STATUS_TIMER_INACTIVE;
    }
}

s32 IsBattleEntityStatusTimerInactive(s32 entitySlotIndex, u32 statusMask) {
    s32 statusBitIndex = GetBattleStatusHighestSetBit(statusMask);
    if (statusBitIndex < BATTLE_TIMED_STATUS_COUNT &&
        g_battleSystem.entities[entitySlotIndex].statusTimers[statusBitIndex] == BATTLE_STATUS_TIMER_INACTIVE) {
        return 1;
    }
    return 0;
}

void ResolveBattleActionAndQueueEffect(u16 targetMask) {
    ProcessBattleActionHitTargets(targetMask);
    if (g_battleSystem.header.noValidActionTargets == 0) {
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);
        QueueBattleActionEffectAndMessage(g_battleSystem.actionEntryIndex - 1);
        g_battleSystem.entries[g_battleSystem.actionEntryIndex - 1].lastRelativeEntryIndex = 0;
        DispatchBattleActionTransition(BATTLE_TRANSITION_WAIT_FOR_ACTION);
    }
}

void PrepareAndResolveImmediateBattleAction(s32 actorSlotIndex, s32 commandId, s32 abilityId, u16 targetMask) {
    PrepareBattleAction(actorSlotIndex, commandId, abilityId, 0, actorSlotIndex, targetMask, 0);
    ResolveBattleActionAndQueueEffect(targetMask);
}

static s32 HandleBattleDoomOrPetrifyingExpiry(s32 entitySlotIndex, s32 statusMask) {
    if (statusMask & BATTLE_STATUS_DOOM) {
        QueueBattleAiScriptEvent(entitySlotIndex, BATTLE_AI_EVENT_DOOM_EXPIRED, BATTLE_AI_QUEUE_DEFAULT_PATH);
        return 1;
    }

    if (statusMask & BATTLE_STATUS_PETRIFYING) {
        g_battleSystem.entities[entitySlotIndex].status |= STATUS_PETRIFY;
        ClearBattlePetrifyConflictingStatuses(entitySlotIndex);
    }

    return 0;
}

static void QueueBattleStatusExpiryMessage(u8 *entityName, u8 *statusName) {
    u8 *namePrefix;
    u8 *message;

    namePrefix = ComposeBattleMessageText(entityName, BATTLE_TEXT_NO_SEPARATOR, getMenuString(BATTLE_MENU_TEXT_NAME_SUFFIX));
    message = ComposeBattleMessageText(namePrefix, *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), statusName);
    SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(
        ComposeBattleMessageText(message, *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(BATTLE_STATUS_TEXT_EXPIRED))));
    QueuePendingBattleActionMessage();
}

static void QueueBattleBarrierExpiryMessages(s32 entitySlotIndex, s32 statusMask) {
    u8 *entityName;

    if (entitySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        entityName = getBattleCharName(entitySlotIndex);
    } else {
        entityName = GetBattleEntityData(entitySlotIndex)->name;
    }

    if (statusMask & BATTLE_STATUS_SHELL) {
        QueueBattleStatusExpiryMessage(entityName, getMenuString(BATTLE_STATUS_TEXT_SHELL));
    }

    if (statusMask & BATTLE_STATUS_PROTECT) {
        QueueBattleStatusExpiryMessage(entityName, getMenuString(BATTLE_STATUS_TEXT_PROTECT));
    }

    if (statusMask & BATTLE_STATUS_REFLECT) {
        QueueBattleStatusExpiryMessage(entityName, getMenuString(BATTLE_STATUS_TEXT_REFLECT));
    }
}

static void QueueBattleRegenEvent(s32 entitySlotIndex) {
    QueueBattleAiScriptEvent(entitySlotIndex, BATTLE_AI_EVENT_REGEN, BATTLE_AI_QUEUE_DEFAULT_PATH);
}

static void CheckBattleRegenInterval(s32 statusMask, s16 remainingTimerTicks, s32 entitySlotIndex, s16 timerStep) {
    if ((statusMask & BATTLE_STATUS_REGEN) && (timerStep != BATTLE_STATUS_TIMER_PAUSED_STEP)) {
        s16 remainingUpdates = remainingTimerTicks / timerStep;

        if ((remainingUpdates % (BATTLE_REGEN_INTERVAL / timerStep)) == 0) {
            QueueBattleRegenEvent(entitySlotIndex);
        }
    }
}

void UpdateBattleEntityStatusTimers(s32 entitySlotIndex) {
    s32 statusBitIndex;
    s32 timerStep;
    s32 statusMask;
    BattleEntity *entity;

    entity = &g_battleSystem.entities[entitySlotIndex];
    for (statusBitIndex = 0; statusBitIndex < BATTLE_TIMED_STATUS_COUNT; statusBitIndex++) {
        if (entity->statusTimers[statusBitIndex] == BATTLE_STATUS_TIMER_INACTIVE) {
            continue;
        }

        statusMask = 1;
        statusMask <<= statusBitIndex;
        if (entity->statusTimers[statusBitIndex] <= 0) {
            entity->statusTimers[statusBitIndex] = BATTLE_STATUS_TIMER_INACTIVE;
            if (HandleBattleDoomOrPetrifyingExpiry(entitySlotIndex, statusMask) != 0) {
                entity->flags &= ~statusMask;
                return;
            }

            QueueBattleBarrierExpiryMessages(entitySlotIndex, statusMask);
            entity->flags &= ~statusMask;
            RefreshBattleHpThresholdFlags(entitySlotIndex,
                                              g_battleSystem.entities[entitySlotIndex].currentHp,
                                              &g_battleSystem.entities[entitySlotIndex].status);
            SnapshotBattleEntityModelStatuses(entitySlotIndex);

            if (entitySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
                ApplyBattlePartyMemberStatusChanges(entitySlotIndex,
                                                   g_battleSystem.entities[entitySlotIndex].status,
                                                   g_battleSystem.entities[entitySlotIndex].flags);
            } else {
                ClearBattleSlotIfKoOrEjected(entitySlotIndex);
            }

            QueueBattleStatusModelRefresh(entitySlotIndex);
        } else {
            timerStep = BATTLE_STATUS_TIMER_NORMAL_STEP;
            if (entity->flags & BATTLE_STATUS_HASTE) {
                timerStep = BATTLE_STATUS_TIMER_HASTENED_STEP;
            }

            if (entity->flags & BATTLE_STATUS_SLOW) {
                timerStep = BATTLE_STATUS_TIMER_SLOWED_STEP;
            }

            if ((entity->flags & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) == (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) {
                if (statusBitIndex != BATTLE_STATUS_TIMER_STOP_INDEX) {
                    timerStep = BATTLE_STATUS_TIMER_PAUSED_STEP;
                }
            } else {
                if (entity->flags & BATTLE_STATUS_STOP) {
                    if (statusBitIndex != BATTLE_STATUS_TIMER_STOP_INDEX) {
                        timerStep = BATTLE_STATUS_TIMER_PAUSED_STEP;
                    }
                }

                if (entity->flags & BATTLE_STATUS_SLEEP) {
                    if (statusBitIndex != BATTLE_STATUS_TIMER_SLEEP_INDEX) {
                        timerStep = BATTLE_STATUS_TIMER_PAUSED_STEP;
                    }
                }
            }

            CheckBattleRegenInterval(statusMask, entity->statusTimers[statusBitIndex], entitySlotIndex, timerStep);
            entity->statusTimers[statusBitIndex] -= timerStep;
        }
    }
}

void UpdateBattleStatusTimers(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if ((g_battleSystem.entities[entitySlotIndex].status & (STATUS_KO | STATUS_PETRIFY)) == 0) {
            UpdateBattleEntityStatusTimers(entitySlotIndex);
        }
    }
}

s8 GetBattlePartyMagicStock(s32 partySlotIndex, s32 magicId) {
    BattleCharData *character;
    s32 magicSlotIndex;

    for (magicSlotIndex = 0; magicSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; magicSlotIndex++) {
        character = &g_battleChars.chars[partySlotIndex];
        if (character->magicArgs[magicSlotIndex].id == magicId) {
            return character->magicArgs[magicSlotIndex].count;
        }
    }

    return 0;
}

s32 ResolveBattleRandomStockedMagic(s32 partySlotIndex, s32 selectionRequest) {
    s32 magicSlotIndex;
    s32 occupiedSlotCount;
    BattleCharData *character;

    occupiedSlotCount = 0;
    character = &g_battleChars.chars[partySlotIndex];

    if (selectionRequest == BATTLE_RANDOM_SELECTION_REQUEST) {
        for (magicSlotIndex = 0; magicSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; magicSlotIndex++) {
            if (character->magicArgs[magicSlotIndex].id != MAGIC_NONE) {
                occupiedSlotCount++;
            }
        }

        if (occupiedSlotCount == 0) {
            selectionRequest = BATTLE_RANDOM_SELECTION_UNAVAILABLE;
        } else {
            selectionRequest = NextBattleRandomByte() % occupiedSlotCount;

            while (1) {
                if (character->magicArgs[selectionRequest].id != MAGIC_NONE) {
                    selectionRequest = character->magicArgs[selectionRequest].id;
                    break;
                }

                selectionRequest++;
                selectionRequest &= BATTLE_SUBMENU_ENTRY_CAPACITY - 1;
            }
        }
    }

    return selectionRequest;
}

static s32 GetBattleRandomSelectionRequestForCommand(s32 actorSlotIndex, s32 commandId) {
    BattleCharData *character;
    s32 commandSlotIndex;

    for (commandSlotIndex = 0; commandSlotIndex < BATTLE_CONFUSION_COMMAND_SLOT_COUNT; commandSlotIndex++) {
        character = &g_battleChars.chars[actorSlotIndex];
        if (character->abilityCommands[commandSlotIndex].commandId == commandId) {
            return BATTLE_RANDOM_SELECTION_REQUEST;
        }
    }

    return BATTLE_RANDOM_SELECTION_UNAVAILABLE;
}

static s32 SelectBattleConfusionMagic(s32 actorSlotIndex) {
    s32 selectionRequest;

    if (g_battleConfig.sealedAbilities & SEALED_MAGIC) {
        selectionRequest = BATTLE_RANDOM_SELECTION_UNAVAILABLE;
    } else {
        selectionRequest = GetBattleRandomSelectionRequestForCommand(actorSlotIndex, BATTLE_COMMAND_MAGIC);
    }

    return ResolveBattleRandomStockedMagic(actorSlotIndex, selectionRequest);
}

static s32 ResolveBattleRandomEligibleItem(s32 selectionRequest) {
    s32 eligibleItemCount;
    s32 itemSlotIndex;

    eligibleItemCount = 0;
    if (selectionRequest == BATTLE_RANDOM_SELECTION_REQUEST) {
        for (itemSlotIndex = 0; itemSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; itemSlotIndex++) {
            if ((g_battleItemAndEnemyTable.itemArgs[itemSlotIndex].id != 0) &&
                (g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[itemSlotIndex].id].randomSelect &
                 BATTLE_ITEM_RANDOM_SELECTION_ALLOWED)) {
                eligibleItemCount++;
            }
        }

        if (eligibleItemCount == 0) {
            selectionRequest = BATTLE_RANDOM_SELECTION_UNAVAILABLE;
        } else {
            selectionRequest = NextBattleRandomByte() % eligibleItemCount;
            while (1) {
                if ((g_battleItemAndEnemyTable.itemArgs[selectionRequest].id != 0) &&
                    (g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[selectionRequest].id].randomSelect &
                     BATTLE_ITEM_RANDOM_SELECTION_ALLOWED)) {
                    selectionRequest = g_battleItemAndEnemyTable.itemArgs[selectionRequest].id;
                    break;
                }

                selectionRequest++;
                selectionRequest &= BATTLE_SUBMENU_ENTRY_CAPACITY - 1;
            }
        }
    }

    return selectionRequest;
}

static s32 SelectBattleConfusionItem(s32 actorSlotIndex) {
    s32 selectionRequest;

    if (g_battleConfig.sealedAbilities & SEALED_ITEM) {
        selectionRequest = BATTLE_RANDOM_SELECTION_UNAVAILABLE;
    } else {
        selectionRequest = GetBattleRandomSelectionRequestForCommand(actorSlotIndex, BATTLE_COMMAND_ITEM);
    }

    return ResolveBattleRandomEligibleItem(selectionRequest);
}

s32 BuildBattleActionTargetModifierFlags(u8 targetInfo) {
    u16 targetFlags = (targetInfo & TARGET_INFO_KO) * BATTLE_TARGET_FLAG_ALLOW_KO;

    if (targetInfo & TARGET_INFO_RANDOM) {
        targetFlags |= BATTLE_TARGET_FLAG_RANDOM;
    }

    return targetFlags;
}

u16 SelectBattleTargetMaskFromPartyPerspective(s32 targetInfo) {
    switch (targetInfo & TARGET_INFO_COUNT_MASK) {
        case TARGET_INFO_ONE_SIDE:
            if (targetInfo & TARGET_INFO_ENEMY_SIDE) {
                return GetAllBattleEnemyTargetMask();
            }
            return GetAllBattlePartyTargetMask();

        case TARGET_INFO_SINGLE:
            if (targetInfo & TARGET_INFO_ENEMY_SIDE) {
                return SelectRandomBattleEnemyTargetMask();
            }
            return SelectRandomBattlePartyTargetMask();

        case TARGET_INFO_EVERYONE:
            return GetAllBattleEntityTargetMask();
    }
}

static u16 SelectBattleTargetMaskFromEnemyPerspective(s32 targetInfo) {
    switch (targetInfo & TARGET_INFO_COUNT_MASK) {
        case TARGET_INFO_ONE_SIDE:
            if (targetInfo & TARGET_INFO_ENEMY_SIDE) {
                return GetAllBattlePartyTargetMask();
            }
            return GetAllBattleEnemyTargetMask();

        case TARGET_INFO_SINGLE:
            if (targetInfo & TARGET_INFO_ENEMY_SIDE) {
                return SelectRandomBattlePartyTargetMask();
            }
            return SelectRandomBattleEnemyTargetMask();

        case TARGET_INFO_EVERYONE:
            return GetAllBattleEntityTargetMask();
    }
}

s32 ResolveBattleMagicTargetMaskFromEnemyPerspective(s32 magicId) {
    return (u16)(SelectBattleTargetMaskFromEnemyPerspective(g_kernel.magic[magicId].targetInfo) |
                 BuildBattleActionTargetModifierFlags(g_kernel.magic[magicId].targetInfo));
}

static s32 ResolveBattleConfusionCommandSlot(s32 actorSlotIndex, s32 commandSlotIndex, s32 *abilityId, u16 *targetMask) {
    u8 targetRoll = NextBattleRandomByte() % BATTLE_CONFUSION_TARGET_ROLL_DIVISOR;
    s32 commandId = g_battleChars.chars[actorSlotIndex].abilityCommands[commandSlotIndex].commandId;
    s32 selectedAbilityId;

    *abilityId = 0;

    switch (commandId) {
        case BATTLE_COMMAND_ATTACK:
        case BATTLE_COMMAND_MUG:
            if (targetRoll != 0) {
                *targetMask = SelectRandomBattlePartyTargetMask();
            } else {
                *targetMask = SelectRandomBattleEnemyTargetMask();
            }

            return commandId;
        case BATTLE_COMMAND_MAGIC:
            selectedAbilityId = SelectBattleConfusionMagic(actorSlotIndex);
            *abilityId = selectedAbilityId;
            if (selectedAbilityId == BATTLE_RANDOM_SELECTION_UNAVAILABLE) {
                return BATTLE_COMMAND_NONE;
            }

            if (targetRoll != 0) {
                *targetMask = ResolveBattleMagicTargetMaskFromEnemyPerspective(selectedAbilityId);
            } else {
                *targetMask =
                    SelectBattleTargetMaskFromPartyPerspective(g_kernel.magic[selectedAbilityId].targetInfo) |
                    BuildBattleActionTargetModifierFlags(g_kernel.magic[*abilityId].targetInfo);
            }
            return commandId;

        case BATTLE_COMMAND_ITEM:
            selectedAbilityId = SelectBattleConfusionItem(actorSlotIndex);
            *abilityId = selectedAbilityId;
            if (selectedAbilityId == BATTLE_RANDOM_SELECTION_UNAVAILABLE) {
                return BATTLE_COMMAND_NONE;
            }
            AdjustBattleItemMenuCount(selectedAbilityId, BATTLE_ITEM_MENU_CONSUME);
            if (targetRoll != 0) {
                *targetMask =
                    SelectBattleTargetMaskFromEnemyPerspective(g_kernel.battleItems[*abilityId].targetInfo) |
                    BuildBattleActionTargetModifierFlags(g_kernel.battleItems[*abilityId].targetInfo);
            } else {
                *targetMask =
                    SelectBattleTargetMaskFromPartyPerspective(g_kernel.battleItems[*abilityId].targetInfo) |
                    BuildBattleActionTargetModifierFlags(g_kernel.battleItems[*abilityId].targetInfo);
            }

            return commandId;
    }

    return BATTLE_COMMAND_NONE;
}

void ChooseBattleConfusionAction(s32 actorSlotIndex, s32 *commandId, s32 *abilityId, u16 *targetMask) {
    u32 commandSlotIndex;

    commandSlotIndex = NextBattleRandomByte() % BATTLE_CONFUSION_COMMAND_SLOT_COUNT;
    while ((*commandId = ResolveBattleConfusionCommandSlot(actorSlotIndex, commandSlotIndex, abilityId, targetMask)) ==
           BATTLE_COMMAND_NONE) {
        commandSlotIndex++;
        commandSlotIndex %= BATTLE_CONFUSION_COMMAND_SLOT_COUNT;
    }
}

static s32 SelectBattleAngelWingMagic(s32 actorSlotIndex) {
    s32 magicSlotIndex;
    s32 candidateSlotOrMagicId;
    s32 eligibleSpellCount;
    BattleCharData *character;

    eligibleSpellCount = 0;
    character = &g_battleChars.chars[actorSlotIndex];

    for (magicSlotIndex = 0; magicSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; magicSlotIndex++) {
        if (character->magicArgs[magicSlotIndex].id != 0 &&
            (g_kernel.magic[character->magicArgs[magicSlotIndex].id].targetInfo & TARGET_INFO_ENEMY_SIDE)) {
            eligibleSpellCount++;
        }
    }

    if (eligibleSpellCount == 0) {
        candidateSlotOrMagicId = BATTLE_ANGEL_WING_NO_MAGIC;
    } else {
        candidateSlotOrMagicId = NextBattleRandomByte() % BATTLE_SUBMENU_ENTRY_CAPACITY;
        while (1) {
            if (character->magicArgs[candidateSlotOrMagicId].id != 0 &&
                (g_kernel.magic[character->magicArgs[candidateSlotOrMagicId].id].targetInfo & TARGET_INFO_ENEMY_SIDE)) {
                candidateSlotOrMagicId = character->magicArgs[candidateSlotOrMagicId].id;
                break;
            }

            candidateSlotOrMagicId++;
            candidateSlotOrMagicId &= BATTLE_SUBMENU_ENTRY_CAPACITY - 1;
        }
    }

    return candidateSlotOrMagicId;
}

void ChooseBattleAngelWingAction(s32 actorSlotIndex, s32 *commandId, s32 *magicId, u16 *targetMask) {
    if ((*magicId = SelectBattleAngelWingMagic(actorSlotIndex)) != BATTLE_ANGEL_WING_NO_MAGIC) {
        *commandId = BATTLE_COMMAND_MAGIC;
        *targetMask = SelectBattleTargetMaskFromPartyPerspective(g_kernel.magic[*magicId].targetInfo)
                    | BuildBattleActionTargetModifierFlags(g_kernel.magic[*magicId].targetInfo);
        return;
    }

    *commandId = BATTLE_COMMAND_ATTACK;
    *magicId = 0;
    *targetMask = SelectRandomBattleEnemyTargetMask();
}

void RequestAutomaticBattleEntityTurn(s32 entitySlotIndex) {
    u16 targetMask;

    if (g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_AI_ENTITY_ENEMY) {
        g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_AI_ENTITY_TURN_PENDING;
        return;
    }

    QueueBattlePartyMemberNotReady(entitySlotIndex);
    targetMask = SelectRandomBattleEnemyTargetMask();
    PrepareBattleCommandPendingActions(BATTLE_PENDING_ACTION_PRIMARY_ENTRY, entitySlotIndex, BATTLE_COMMAND_ATTACK,
                                       0, targetMask);
}

void QueueBattleEnemyReturnDamage(s32 actorSlotIndex) {
    s32 partySlotIndex;

    if (g_battleSystem.processingReflectedMagic != 0) {
        return;
    }

    if (g_battleSystem.entities[actorSlotIndex].status & STATUS_KO) {
        return;
    }

    g_battleSystem.entities[actorSlotIndex].returnDamageAccumulator = 0;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].returnDamageAccumulator != 0) {
            g_battleSystem.entities[actorSlotIndex].returnDamageAccumulator +=
                g_battleSystem.entities[partySlotIndex].returnDamageAccumulator;
            g_battleSystem.entities[partySlotIndex].returnDamageAccumulator = 0;
        }
    }

    if ((g_battleSystem.aiScriptType != BATTLE_AI_SCRIPT_DEATH) && (g_battleSystem.entities[actorSlotIndex].returnDamageAccumulator != 0)) {
        PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_NONE, BATTLE_INTERNAL_ACTION_RETURN_DAMAGE,
                     GetBattleEntitySlotMask(actorSlotIndex));
    }
}

void ProcessPendingBattleDevourEffect(s32 actorSlotIndex) {
    if ((g_battleSystem.processingReflectedMagic == 0) && (g_battleSystem.devourEffectPending != 0)) {
        PrepareAndResolveImmediateBattleAction(actorSlotIndex, 0, BATTLE_DEVOUR_EFFECT_STATUS_CODE, GetBattleEntitySlotMask(actorSlotIndex));
        g_battleSystem.devourEffectPending = 0;
    }
}

void TryQueueBattlePhoenixPinionRevival(s32 actorSlotIndex) {
    if (g_battleSystem.processingReflectedMagic != 0) {
        return;
    }

    if (g_battleCommandBuffer.commandId != BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON) {
        return;
    }

    if (g_battleCommandBuffer.secondaryAbilityId != BATTLE_ITEM_ID_PHOENIX_PINION) {
        return;
    }

    PrepareAndResolveImmediateBattleAction(
        actorSlotIndex,
        BATTLE_COMMAND_NONE,
        BATTLE_INTERNAL_ACTION_PHOENIX_REVIVE,
        GetAllBattlePartyTargetMask() | BATTLE_TARGET_FLAG_ALLOW_KO
    );
}

void TryQueueBattleKamikazeSelfEjection(s32 actorSlotIndex) {
    if (g_battleSystem.processingReflectedMagic != 0) {
        return;
    }

    if (g_battleSystem.entities[actorSlotIndex].status & STATUS_KO) {
        return;
    }

    if (g_battleCommandBuffer.commandId != BATTLE_COMMAND_KAMIKAZE) {
        return;
    }

    PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_NONE, BATTLE_INTERNAL_ACTION_KAMIKAZE_SELF_EJECT, GetBattleEntitySlotMask(actorSlotIndex));
}

s32 QueueBattleTurnEndDamage(s32 actorSlotIndex) {
    s32 queuedDamageCount;

    queuedDamageCount = 0;
    if ((g_battleSystem.processingReflectedMagic == 0) &&
        !(g_battleSystem.entities[actorSlotIndex].status & STATUS_KO)) {
        if ((g_battleCommandBuffer.commandId == BATTLE_COMMAND_DARKSIDE) ||
            (g_battleCommandBuffer.commandId == BATTLE_COMMAND_TYPE_GUNBLADE_DARKSIDE)) {
            PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_NONE,
                         BATTLE_INTERNAL_ACTION_DARKSIDE_COST, GetBattleEntitySlotMask(actorSlotIndex));
            queuedDamageCount = 1;
        }

        if (!(g_battleSystem.entities[actorSlotIndex].status & STATUS_KO) &&
            (g_battleSystem.entities[actorSlotIndex].status & STATUS_POISON)) {
            PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_NONE,
                         BATTLE_INTERNAL_ACTION_POISON_DAMAGE, GetBattleEntitySlotMask(actorSlotIndex));
            queuedDamageCount++;
        }
    }

    if (queuedDamageCount != 0) {
        DispatchBattleActionTransition(BATTLE_TRANSITION_COMPLETE_ACTOR_TURN);
    }

    return queuedDamageCount;
}

void QueueBattleNonJunctionableGfAttack(void) {
    QueueBattleAiScriptEvent(FindFirstActiveBattlePartySlot(), BATTLE_AI_EVENT_NON_JUNCTIONABLE_GF_ATTACK, BATTLE_AI_QUEUE_DEFAULT_PATH);
}

static s32 CanBattleOdinSummonTargetEnemies(void) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].status & STATUS_KO) &&
            g_battleSystem.entities[enemySlotIndex].effectResistances[BATTLE_ODIN_OPENING_SUMMON_RESISTANCE_INDEX] >=
                BATTLE_ODIN_OPENING_SUMMON_RESISTANCE_THRESHOLD) {
            return 0;
        }
    }

    return 1;
}

void TryQueueBattleOpeningOdinSummon(void) {
    if (!(g_gameState.mainData.partyLockFlag & BATTLE_PARTY_FLAG_ODIN_ENABLED)) {
        return;
    }

    if (CanBattleOdinSummonTargetEnemies() == 0) {
        return;
    }

    if (RollBattleChance(BATTLE_ODIN_OPENING_SUMMON_CHANCE, BATTLE_RANDOM_BYTE_MAX) == 0) {
        return;
    }

    g_battleSystem.automaticAbilityId = BATTLE_ODIN_OPENING_SUMMON_ABILITY_ID;
    QueueBattleNonJunctionableGfAttack();
}

s32 RollBattleGilgameshAttackIndex(void) {
    s32 randomByte = NextBattleRandomByte();
    if (randomByte < BATTLE_GILGAMESH_ATTACK_ROLL_WIDTH) {
        return 0;
    }

    if (randomByte < 2 * BATTLE_GILGAMESH_ATTACK_ROLL_WIDTH) {
        return 1;
    }

    if (randomByte < 3 * BATTLE_GILGAMESH_ATTACK_ROLL_WIDTH) {
        return 2;
    }

    return 3;
}

void QueueRandomBattleGilgameshAttack(void) {
    g_battleSystem.automaticAbilityId = RollBattleGilgameshAttackIndex() + BATTLE_GILGAMESH_FIRST_ABILITY_ID;
    QueueBattleNonJunctionableGfAttack();
    g_battleSystem.gilgameshAttackQueued = 1;
}

void QueueBattleAngeloAbility(u8 angeloAbilityId, u16 targetMask) {
    g_battleSystem.automaticAbilityId = angeloAbilityId;
    g_battleSystem.automaticAbilityTargetMask = targetMask;
    QueueBattleAiScriptEvent(FindFirstActiveBattlePartySlot(), BATTLE_AI_EVENT_ANGELO_ABILITY, BATTLE_AI_QUEUE_DEFAULT_PATH);
}

s32 HasOtherActiveBattlePartyMemberWithStatus(s32 excludedSlotIndex, s32 statusMask) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((partySlotIndex != excludedSlotIndex) &&
            (g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) &&
            (g_battleSystem.entities[partySlotIndex].status & statusMask)) {
            return 1;
        }
    }

    return 0;
}

void PrepareBattleAngeloAction(s32 actorSlotIndex, s32 angeloAbilityId, u16 targetMask) {
    PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_TYPE_ANGELO, angeloAbilityId, targetMask);
}

void TryQueueBattleAngeloReactionToDamage(s32 rinoaSlotIndex) {
    if (g_gameState.mainData.partyLockFlag & PARTY_LOCK_FLAG_10) {
        return;
    }

    if ((g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_RECOVER) &&
        (g_battleSystem.entities[rinoaSlotIndex].status & STATUS_HP_CRITICAL) &&
        RollBattleChance(BATTLE_ANGELO_DAMAGE_REACTION_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0) {
        PrepareBattleAngeloAction(rinoaSlotIndex, BATTLE_ANGELO_ABILITY_RECOVER, GetBattleEntitySlotMask(rinoaSlotIndex));
    } else if ((g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_RUSH) &&
               (RollBattleChance(BATTLE_ANGELO_DAMAGE_REACTION_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0)) {
        PrepareBattleAngeloAction(rinoaSlotIndex, BATTLE_ANGELO_ABILITY_RUSH, GetBattleLastAttackerTargetMask(rinoaSlotIndex));
    }
}

s32 ShouldQueueBattleAngeloReverseOnRinoaDefeat(s32 targetSlotIndex, s32 attackerSlotIndex) {
    if (g_gameState.mainData.partyLockFlag & PARTY_LOCK_FLAG_10) {
        return 0;
    }

    if (attackerSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        return 0;
    }

    if (g_battleSystem.entities[targetSlotIndex].comFileId != CHAR_RINOA) {
        return 0;
    }

    if ((g_battleConfig.battleSceneId != BATTLE_SCENE_EXCLUDES_DEFEAT_REVIVAL) &&
        (g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_REVERSE) &&
        (RollBattleChance(BATTLE_ANGELO_DEFEAT_REACTION_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0)) {
        return 1;
    }

    return 0;
}

static void TryQueueBattlePeriodicAutoSummon(void) {
    s32 rinoaSlotIndex;

    if (g_gameState.mainData.partyLockFlag & BATTLE_PARTY_FLAG_GILGAMESH_ENABLED) {
        if ((g_battleSystem.gilgameshAttackQueued == 0) &&
            (RollBattleChance(BATTLE_GILGAMESH_PERIODIC_SUMMON_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0)) {
            QueueRandomBattleGilgameshAttack();
            return;
        }
    }

    if (g_gameState.mainData.partyLockFlag & PARTY_LOCK_FLAG_10) {
        return;
    }

    rinoaSlotIndex = FindBattleEntitySlotByComFileId(CHAR_RINOA);
    if (rinoaSlotIndex == BATTLE_INVALID_ENTITY_SLOT) {
        return;
    }

    if ((g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_RECOVER) &&
        (HasOtherActiveBattlePartyMemberWithStatus(rinoaSlotIndex, STATUS_HP_CRITICAL) != 0) &&
        (RollBattleChance(BATTLE_ANGELO_PERIODIC_RECOVER_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0)) {
        QueueBattleAngeloAbility(BATTLE_ANGELO_ABILITY_RECOVER, ResolveBattleAiFilteredTargetMask(0, 200, 0, 8, 0));
        return;
    }

    if (g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_REVERSE) {
        if (g_battleSystem.entities[rinoaSlotIndex].status & STATUS_KO) {
            if (RollBattleChance(BATTLE_ANGELO_RINOA_REVERSE_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0) {
                QueueBattleAngeloAbility(BATTLE_ANGELO_ABILITY_REVERSE, GetBattleEntitySlotMask(rinoaSlotIndex) | BATTLE_TARGET_FLAG_ALLOW_KO);
                return;
            }
        }

        if ((HasOtherActiveBattlePartyMemberWithStatus(rinoaSlotIndex, STATUS_KO) != 0) &&
            (RollBattleChance(BATTLE_ANGELO_OTHER_MEMBER_REVERSE_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0)) {
            QueueBattleAngeloAbility(BATTLE_ANGELO_ABILITY_REVERSE, ResolveBattleAiFilteredTargetMask(0, 200, 0, 0, 1) | BATTLE_TARGET_FLAG_ALLOW_KO);
            return;
        }
    }

    if (!(g_gameState.mainData.limitBreaks.angeloCompleted & BATTLE_ANGELO_LEARNED_SEARCH) ||
        (g_battleSystem.entities[rinoaSlotIndex].status & (STATUS_KO | STATUS_PETRIFY)) ||
        (g_battleSystem.entities[rinoaSlotIndex].flags & 0x4009) ||
        (RollBattleChance(BATTLE_ANGELO_PERIODIC_SEARCH_CHANCE, BATTLE_RANDOM_BYTE_MAX) == 0)) {
        return;
    }

    QueueBattleAngeloAbility(BATTLE_ANGELO_ABILITY_SEARCH, GetBattleEntitySlotMask(rinoaSlotIndex));
}

void ResetBattleAutoSummonTimer(void) {
    g_battleSystem.autoSummonTimer = g_kernel.misc.summonInterval;
}

void UpdateBattleAutoSummonTimer(void) {
    if (g_battleSystem.autoSummonTimer == 0) {
        TryQueueBattlePeriodicAutoSummon();
        ResetBattleAutoSummonTimer();
        return;
    }

    g_battleSystem.autoSummonTimer--;
}

void TryQueueBattleOpeningGilgameshSummon(void) {
    if ((g_gameState.mainData.partyLockFlag & BATTLE_PARTY_FLAG_GILGAMESH_ENABLED) &&
        RollBattleChance(BATTLE_GILGAMESH_OPENING_SUMMON_CHANCE, BATTLE_RANDOM_BYTE_MAX) != 0) {
        QueueRandomBattleGilgameshAttack();
        return;
    }

    g_battleSystem.gilgameshAttackQueued = 0;
}

static s32 AreAllActiveBattlePartyMembersPetrified(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[partySlotIndex].status & STATUS_PETRIFY)) {
            return 0;
        }
    }

    return 1;
}

s32 TryQueueBattlePhoenixOnPartyDefeat(void) {
    if (FindFirstUndefeatedBattleEnemySlot() == BATTLE_INVALID_ENTITY_SLOT) {
        return 0;
    }

    if (AreAllActiveBattlePartyMembersPetrified() != 0) {
        return 0;
    }

    if (!(g_gameState.mainData.partyLockFlag & BATTLE_PARTY_FLAG_PHOENIX_ENABLED)) {
        return 0;
    }

    if (g_battleConfig.battleSceneId == BATTLE_SCENE_EXCLUDES_DEFEAT_REVIVAL) {
        return 0;
    }

    if (RollBattleChance(BATTLE_PHOENIX_PARTY_DEFEAT_CHANCE, BATTLE_RANDOM_BYTE_MAX) == 0) {
        return 0;
    }

    g_battleSystem.automaticAbilityId = BATTLE_NON_JUNCTIONABLE_GF_PHOENIX;
    QueueBattleNonJunctionableGfAttack();
    return 1;
}

static void SnapshotUltimeciaBattleParty(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        g_battleItemAndEnemyTable.enemyEntries[partySlotIndex].drawSlots[0].partySnapshotCharacterId =
            g_gameState.mainData.party.partyMembers[partySlotIndex];
    }
}

static s32 IsCharacterOutsideUltimeciaPartySnapshot(s32 characterId) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleItemAndEnemyTable.enemyEntries[partySlotIndex].drawSlots[0].partySnapshotCharacterId == characterId) {
            return 0;
        }
    }

    return 1;
}

static s32 FindBattleCharacterWithLowestExperience(const u8 *candidateIds, s32 candidateCount) {
    s32 characterId;
    u32 lowestExperience;
    s32 selectedCharacterId;
    s32 candidateIndex;

    lowestExperience = ~0U;

    for (candidateIndex = 0; candidateIndex < candidateCount; candidateIndex++) {
        characterId = *candidateIds++;
        if (g_gameState.chars[characterId].experience < lowestExperience) {
            selectedCharacterId = characterId;
            lowestExperience = g_gameState.chars[characterId].experience;
        }
    }

    return selectedCharacterId;
}

static s32 SelectUltimeciaPartyReplacementCharacter(void) {
    u8 candidateIds[CHARACTER_COUNT];
    s32 candidateCount;
    s32 characterId;

    candidateCount = 0;
    for (characterId = 0; characterId < CHARACTER_COUNT; characterId++) {
        if ((g_gameState.chars[characterId].exists & CHAR_FLAG_PRESENT) &&
            !(g_gameState.chars[characterId].statusFlags & STATUS_KO) &&
            (IsCharacterOutsideUltimeciaPartySnapshot(characterId) != 0)) {
            candidateIds[candidateCount++] = characterId;
        }
    }

    if (candidateCount == 0) {
        return PARTY_SLOT_EMPTY;
    }

    return FindBattleCharacterWithLowestExperience(candidateIds, candidateCount);
}

/* The original call passes the replacement slot, which the mask refresh does not use. */
static void FinishUltimeciaPartyReplacement(void) {
    RefreshBattleTargetMasksIncludingKo(g_battleSystem.endOrReplacement.ultimeciaReplacementPartySlot);
    SetBattleHudRenderRequest(g_battleSystem.endOrReplacement.ultimeciaReplacementPartySlot, 1);
    RequestBattlePartyHudRefresh();
    ResumeBattleActionUpdatesAndEndChecks();
}

static void ApplyUltimeciaPartyReplacement(void) {
    s32 partySlotIndex;

    partySlotIndex = g_battleSystem.endOrReplacement.ultimeciaReplacementPartySlot;
    g_gameState.mainData.party.partyMembers[partySlotIndex] = g_battleSystem.devourOrReplacement.ultimeciaReplacementCharacterId;
    
    InitializePartyMemberBattleStats(g_gameState.mainData.party.partyMembers[partySlotIndex], partySlotIndex);
    RecalculatePartyMemberBattleStats(g_gameState.mainData.party.partyMembers[partySlotIndex], partySlotIndex);
    recalcAllGfStats();
    InitializeBattlePartyEntity(partySlotIndex);
    CopyBattlePartyCombatStatsToEntity(partySlotIndex);
    QueueBattlePartyMemberModelLoad(partySlotIndex);
    QueueBattleEntityInitialization(partySlotIndex);
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_UPLOAD_PARTY_NAMES, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    QueueBattleActionCallback(&FinishUltimeciaPartyReplacement);
}

void TryQueueUltimeciaPartyReplacement(s32 partySlotIndex) {
    s32 replacementCharacterId;

    if (g_battleConfig.battleSceneId != BATTLE_SCENE_ULTIMECIA_FINAL_BATTLE) {
        return;
    }
    
    SnapshotUltimeciaBattleParty();
    replacementCharacterId = SelectUltimeciaPartyReplacementCharacter();
    if (replacementCharacterId == PARTY_SLOT_EMPTY) {
        return;
    }

    SuspendBattleActionUpdatesAndEndChecks();
    SetBattleHudRenderRequest(partySlotIndex, 0);
    g_battleSystem.endOrReplacement.ultimeciaReplacementPartySlot = partySlotIndex;
    g_battleSystem.devourOrReplacement.ultimeciaReplacementCharacterId = replacementCharacterId;
    QueueBattleActionCallback(&ApplyUltimeciaPartyReplacement);
}

// functions seem to become weird from here, most likely a split occurs

static void InitializeBattleMusicPlayback(void);


static struct BattleTaskPool *InitializeBattleSharedTaskPool(void);
static struct BattleTaskPool *InitializeBattleEntityTaskPool(void);

static s32 LoadBattleCommonResources(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;
    BattleCommonResourceHeader *header;
    u8 *resourceData;
    NameFont *font;
    SndBankDesc *sampleBank;

    switch (handler->state) {
    case BATTLE_COMMON_REQUEST_LOAD:
        RequestCompressedBattleResourceLoad(BATTLE_COMMON_RESOURCE_INDEX, func_801A0000.resource.bytes);
        handler->state++;
        break;

    case BATTLE_COMMON_WAIT_FOR_LOAD:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }
        header = &func_801A0000.resource.common;
        resourceData = func_801A0000.resource.bytes;
        QueueBattleVramTimUpload(&resourceData[header->textureOffset]);
        font = (NameFont *)&resourceData[header->nameFontOffset];
        BuildBattlePartyNameImageStrips(font, func_801A0000.image.strips);
        QueueBattleVramImageUpload(&g_battleCommonPartyNameStripVramRect, func_801A0000.image.imageWords);
        sampleBank = (SndBankDesc *)&resourceData[header->sampleBankOffset];
        StartBattleCommonSampleBankUpload(sampleBank, &handler->resourceTransferComplete);
        handler->state++;

    case BATTLE_COMMON_WAIT_FOR_SAMPLE_BANK:
        if (handler->resourceTransferComplete != 0) {
            handler->queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            return BATTLE_TASK_FINISHED;
        }
        break;
    }

    return BATTLE_TASK_RUNNING;
}

s32 InitializeBattleFrameSystems(void) {
    g_battleStateFlags = 0;
    ResetBattleScratchpad();
    InitializeBattleCameraAnimation();
    InitializeBattleFrameBuffers();
    InitializeBattleModelResourceSystem();
    InitializeBattleMessageDisplay();
    ResetBattleStageTasksAndScreenTints();
    InitializeBattleSoundQueue();
    InitializeBattleMusicPlayback();
    g_battleActionQueueTaskPoolPtr = InitializeBattleActionQueueTaskPool();
    g_battleEntityTaskPoolPtr = InitializeBattleEntityTaskPool();
    g_battleSharedTaskPoolPtr = InitializeBattleSharedTaskPool();
    g_battleModelEffectTaskPoolPtr = InitializeBattleModelEffectTaskPool();
    g_battleTargetEffectTaskPoolPtr = InitializeBattleTargetEffectTaskPool();
    g_battleActionEffectTaskPoolPtr = 0;
    g_battleModelEffectTaskCount = 0;
    g_battleTargetEffectTaskCount = 0;
    g_battleScreenFadeBrightness = 0;
    g_battleCameraFrequencyIndex = BATTLE_CAMERA_FREQUENCY_MAX - g_gameState.config.camera;
    return 0;
}

void UpdateAndRenderBattleFrame(void) {
    UpdateBattleCdRead();
    ProcessBattleTaskPool(g_battleActionQueueTaskPoolPtr);
    ProcessBattleTaskPool(g_battleSharedTaskPoolPtr);
    g_battleModelEffectTaskCount = ProcessBattleTaskPool(g_battleModelEffectTaskPoolPtr);
    if (g_battleActionEffectTaskPoolPtr != NULL) {
        if (ProcessBattleTaskPool(g_battleActionEffectTaskPoolPtr) == 0) {
            g_battleActionEffectTaskPoolPtr = NULL;
        }
    }
    g_battleTargetEffectTaskCount = ProcessBattleTaskPool(g_battleTargetEffectTaskPoolPtr);

    RefreshBattleTargetProjectionMask();
    RenderActiveBattlePartyMemberIndicator();
    UpdateBattleCdRead();
    ProcessBattleTaskPool(g_battleEntityTaskPoolPtr);
    UpdateBattleCdRead();
    ProcessBattleStageTasks();
    UpdateBattleCdRead();

    UpdateBattleCameraAnimation();
    UpdateBattleMessageDisplay();
    UpdateBattleCameraMatrix();
    RefreshBattleTargetProjectionMask();
    RenderBattleFrame();
}

static s32 UpdateBattleAnimationPacketBufferTask(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *entry = handler->queueEntry;

    switch (handler->state) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        g_battleStateFlags |= BATTLE_RENDER_FLAG_EXPANDED_PACKET_BUFFER;
        entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        handler->state++;
        break;

    case BATTLE_EFFECT_HANDLER_STATE_READY:
        if (IsAnyBattleEntityAnimationPending(BATTLE_MODEL_FLAG_FROZEN_MASK, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED)) {
            return BATTLE_TASK_RUNNING;
        }
        g_battleStateFlags &= ~BATTLE_RENDER_FLAG_EXPANDED_PACKET_BUFFER;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattlePartyNameUploadCommand(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *entry = handler->queueEntry;

    switch (handler->state) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        StartBattlePartyNameUpload(&handler->resourceTransferComplete);
        handler->state++;
        break;

    case BATTLE_EFFECT_HANDLER_STATE_READY:
        if (handler->resourceTransferComplete != 0) {
            entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            return BATTLE_TASK_FINISHED;
        }
        break;
    }

    return BATTLE_TASK_RUNNING;
}

s32 DispatchBattleSystemCommand(BattleActionQueueEntry *queueEntry) {
    BattleActionQueueEntry *entry = queueEntry;
    BattleEffectHandlerState *task;

    switch (entry->commandId) {
        case BATTLE_QUEUE_COMMAND_ENABLE_DISPLAY:
            InitializeAndEnableBattleDisplay();
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_DISABLE_DISPLAY:
            RequestBattleDisplayDisable(queueEntry);
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_FADE_IN_SCREEN:
            StartBattleScreenFadeIn(BATTLE_SCREEN_FADE_IN_DURATION);
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_FADE_OUT_SCREEN:
            StartBattleScreenFadeOut(BATTLE_SCREEN_FADE_OUT_DURATION);
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_DISPLAY_MESSAGE:
            CreateAndQueueBattleMessageTask(
                entry->commandData.message,
                entry->arguments.message.displayDuration,
                entry->arguments.message.displayPriority,
                entry->arguments.message.cornerIcon
            );
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_LOAD_COMMON_RESOURCES:
            task = AllocateBattleActionQueueHandlerTask(LoadBattleCommonResources);
            task->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
            task->queueEntry = entry;
            return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

        case BATTLE_QUEUE_COMMAND_EXECUTE_CALLBACK:
            entry->commandData.completionCallback(
                entry->arguments.callbackArgument
            );
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

        case BATTLE_QUEUE_COMMAND_EXPAND_ANIMATION_PACKET_BUFFER:
            task = AllocateBattleActionQueueHandlerTask(UpdateBattleAnimationPacketBufferTask);
            task->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
            task->unk0F = BATTLE_PACKET_BUFFER_COMMAND_PARAMETER;
            task->queueEntry = entry;
            return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

        case BATTLE_QUEUE_COMMAND_UPLOAD_PARTY_NAMES:
            task = AllocateBattleActionQueueHandlerTask(UpdateBattlePartyNameUploadCommand);
            task->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
            task->queueEntry = entry;
            return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

        default:
            return BATTLE_ACTION_QUEUE_STATE_COMPLETE;
    }
}

void InitializeBattleTaskPool(struct BattleTaskPool *taskPool, void *taskStorage, s32 taskEntrySize,
                              s32 taskCapacity) {
    s32 slotIndex = 0;
    u8 *taskEntryCursor = taskStorage;

    taskPool->firstTask = NULL;
    taskPool->lastTask = NULL;
    taskPool->taskStorage = taskEntryCursor;
    taskPool->taskEntrySize = taskEntrySize;
    taskPool->taskCapacity = taskCapacity;

    while (slotIndex < taskCapacity) {
        BattleTaskHeader *task = (BattleTaskHeader *)taskEntryCursor;

        task->flags = BATTLE_TASK_FLAGS_CLEAR;
        slotIndex++;
        taskEntryCursor += taskEntrySize;
    }
}

/* Pool entries share a header, but their strides depend on the allocated task type. */
BattleTaskHeader *FindFreeBattleTask(struct BattleTaskPool *taskPool) {
    u8 *taskEntryCursor = taskPool->taskStorage;
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < taskPool->taskCapacity; slotIndex++) {
        BattleTaskHeader *task = (BattleTaskHeader *)taskEntryCursor;

        if (!(task->flags & BATTLE_TASK_FLAG_ALLOCATED)) {
            return task;
        }

        taskEntryCursor += taskPool->taskEntrySize;
    }

    return NULL;
}

void *AllocateAndAppendBattleTask(struct BattleTaskPool *taskPool, BattleTaskCallback callback) {
    BattleTaskHeader *task = FindFreeBattleTask(taskPool);

    if (task != NULL) {
        task->flags |= BATTLE_TASK_FLAG_ALLOCATED;
        task->unk02 = 0;
        task->next = NULL;
        task->callback = callback;
        if (taskPool->lastTask != NULL) {
            taskPool->lastTask->next = task;
        } else {
            taskPool->firstTask = task;
        }
        taskPool->lastTask = task;
    }
    return task;
}

BattleTaskHeader *AllocateAndPrependBattleTask(struct BattleTaskPool *taskPool, BattleTaskCallback callback) {
    BattleTaskHeader *task = FindFreeBattleTask(taskPool);

    if (task != NULL) {
        task->flags |= BATTLE_TASK_FLAG_ALLOCATED;
        task->unk02 = 0;
        task->callback = callback;
        task->next = taskPool->firstTask;
        taskPool->firstTask = task;
    }
    return task;
}

s32 ProcessBattleTaskPool(struct BattleTaskPool *taskPool) {
    BattleTaskHeader *currentTask = taskPool->firstTask;
    BattleTaskHeader *previousTask = NULL;
    s32 activeTaskCount = 0;

    while (currentTask != NULL) {
        if (currentTask->callback(currentTask) & BATTLE_TASK_FINISHED) {
            currentTask->flags = BATTLE_TASK_FLAGS_CLEAR;
            if (previousTask != NULL) {
                previousTask->next = currentTask->next;
            } else {
                taskPool->firstTask = currentTask->next;
            }
        } else {
            previousTask = currentTask;
            activeTaskCount++;
        }
        currentTask = currentTask->next;
    }
    taskPool->lastTask = previousTask;
    return activeTaskCount;
}

static struct BattleTaskPool *InitializeBattleSharedTaskPool(void) {
    InitializeBattleTaskPool(&g_battleSharedTaskPool, g_battleSharedTaskStorage,
                             BATTLE_SHARED_TASK_SIZE, BATTLE_SHARED_TASK_CAPACITY);
    return &g_battleSharedTaskPool;
}

void *AllocateBattleSharedTask(BattleTaskCallback callback) {
    return AllocateAndAppendBattleTask(&g_battleSharedTaskPool, callback);
}

static s32 UpdateBattleMessageTask(BattleTaskHeader *taskHeader) {
    BattleMessageTask *task;
    u8 *priorityClaims = g_battleMessagePriorityClaims;

    task = (BattleMessageTask *)taskHeader;
    if (priorityClaims[task->displayPriority] == BATTLE_MESSAGE_PRIORITY_UNCLAIMED) {
        task->remainingFrames--;

        if (task->remainingFrames == BATTLE_MESSAGE_DURATION_EXPIRED) {
            return BATTLE_TASK_FINISHED;
        }

        priorityClaims[task->displayPriority] = BATTLE_MESSAGE_PRIORITY_CLAIMED;

        if (task->displayPriority > g_battleDisplayedMessagePriority) {
            g_battleDisplayedMessage = task;
            g_battleDisplayedMessagePriority = task->displayPriority;
        }
    }

    return BATTLE_TASK_RUNNING;
}

static void UpdateBattleMessageDisplay(void) {
    s32 priorityIndex;
    u8 *priorityClaim;

    g_battleDisplayedMessagePriority = BATTLE_MESSAGE_PRIORITY_NONE;

    priorityIndex = BATTLE_MESSAGE_PRIORITY_COUNT - 1;
    priorityClaim = &g_battleMessagePriorityClaims[BATTLE_MESSAGE_PRIORITY_ACTION];
    priorityClaim += priorityIndex;
    do {
        *priorityClaim = BATTLE_MESSAGE_PRIORITY_UNCLAIMED;
        priorityClaim--;
        priorityIndex--;
    } while (priorityIndex >= 0);

    ProcessBattleTaskPool(&g_battleMessageTaskPool);

    if (g_battleDisplayedMessagePriority != BATTLE_MESSAGE_PRIORITY_NONE) {
        SetBattleDialogCornerIcon(BATTLE_MESSAGE_WINDOW_ID, g_battleDisplayedMessage->windowIconId);

        g_battleMessageWindowRect.w = g_battleDisplayedMessage->windowWidth;
        g_battleMessageWindowRect.x = (BATTLE_MESSAGE_SCREEN_WIDTH - g_battleMessageWindowRect.w) / 2;

        SetBattleDialogRect(BATTLE_MESSAGE_WINDOW_ID, &g_battleMessageWindowRect);
        SetBattleDialogTextOrigin(BATTLE_MESSAGE_WINDOW_ID, g_battleDisplayedMessage->textHorizontalOffset,
                      BATTLE_MESSAGE_TEXT_VERTICAL_OFFSET);
        SetBattleDialogMessage(BATTLE_MESSAGE_WINDOW_ID, g_battleDisplayedMessage->text);
        OpenBattleDialogInstantly(BATTLE_MESSAGE_WINDOW_ID);
    } else {
        CloseBattleDialogInstantly(BATTLE_MESSAGE_WINDOW_ID);
    }
}

s32 CreateAndQueueBattleMessageTask(u8 *text, s32 displayFrames, s32 displayPriority, s32 windowIconId) {
    BattleMessageTask *task;
    s32 textWidth;

    task = AllocateAndAppendBattleTask(&g_battleMessageTaskPool, UpdateBattleMessageTask);

    if (task != NULL) {
        task->state = BATTLE_MESSAGE_TASK_STATE_INITIAL;
        task->text = text;
        task->remainingFrames = displayFrames;
        task->windowIconId = windowIconId;

        textWidth = (u16)measureMessage(text);
        task->displayPriority = displayPriority;

        switch ((u8)displayPriority) {
            case BATTLE_MESSAGE_PRIORITY_CANNOT_ESCAPE_NOTICE:
            case BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE:
                task->windowWidth = BATTLE_MESSAGE_WIDE_WINDOW_WIDTH;
                task->textHorizontalOffset = (BATTLE_MESSAGE_WIDE_TEXT_WIDTH - textWidth) / 2;
                break;
            case BATTLE_MESSAGE_PRIORITY_ACTION:
                task->windowWidth = BATTLE_MESSAGE_ACTION_NAME_WINDOW_WIDTH;
                task->textHorizontalOffset = (BATTLE_MESSAGE_ACTION_NAME_TEXT_WIDTH - textWidth) / 2;
                break;
        }
    }

    return 0;
}

static void InitializeBattleMessageDisplay(void) {
    InitializeBattleTaskPool(&g_battleMessageTaskPool, g_battleMessageTasks, sizeof(BattleMessageTask), BATTLE_MESSAGE_TASK_CAPACITY);
    ResetBattleDialogs();
    SetBattleDialogCornerIcon(BATTLE_MESSAGE_WINDOW_ID, ICON_INFO);
    SetBattleDialogOrderingTableLayer(BATTLE_MESSAGE_WINDOW_ID, 0);
    SetBattleDialogTextSpeed(BATTLE_MESSAGE_WINDOW_ID, 0);
}

typedef struct {
    BattleTaskHeader header;
    u8 state;
    u8 reserved[3];
    u8 *textureBuffer;
    u8 *uploadComplete;
} BattleTextureLoadTask;

static s32 UpdateBattleDefaultTimLoadTask(BattleTaskHeader *taskHeader) {
    BattleTextureLoadTask *task = (BattleTextureLoadTask *)taskHeader;

    switch (task->state) {
    case BATTLE_TEXTURE_REQUEST_LOAD:
        RequestCompressedBattleResourceLoad(BATTLE_DEFAULT_TIM_RESOURCE_INDEX, task->textureBuffer);
        task->state++;
        break;

    case BATTLE_TEXTURE_WAIT_FOR_LOAD:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }
        QueueBattleVramTimUpload(task->textureBuffer);
        task->state++;
        break;

    case BATTLE_TEXTURE_UPLOAD_QUEUED:
        *task->uploadComplete = BATTLE_TEXTURE_LOAD_COMPLETE;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

void StartBattleDefaultTimLoad(u8 *textureBuffer, u8 *uploadComplete) {
    BattleTextureLoadTask *task = AllocateBattleSharedTask(UpdateBattleDefaultTimLoadTask);

    if (task != NULL) {
        task->state = BATTLE_TEXTURE_REQUEST_LOAD;
        task->textureBuffer = textureBuffer;
        task->uploadComplete = uploadComplete;
        *uploadComplete = 0;
    }
}

static s32 UpdateBattlePartyNameUploadTask(BattleTaskHeader *taskHeader) {
    BattleTextureLoadTask *task = (BattleTextureLoadTask *)taskHeader;

    switch (task->state) {
    case BATTLE_TEXTURE_REQUEST_LOAD:
        RequestCompressedBattleResourceLoad(BATTLE_PARTY_NAME_FONT_RESOURCE_INDEX, func_801A0000.resource.bytes);
        task->state++;
        break;

    case BATTLE_TEXTURE_WAIT_FOR_LOAD:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }
        BuildBattlePartyNameImageStrips(&func_801A0000.resource.font, func_801A0000.image.strips);
        QueueBattleVramImageUpload(&g_battlePartyNameStripVramRect, func_801A0000.image.imageWords);
        task->state++;
        break;

    case BATTLE_TEXTURE_UPLOAD_QUEUED:
        *task->uploadComplete = BATTLE_TEXTURE_LOAD_COMPLETE;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

void StartBattlePartyNameUpload(u8 *uploadComplete) {
    BattleTextureLoadTask *task = AllocateBattleSharedTask(UpdateBattlePartyNameUploadTask);

    task->state = BATTLE_TEXTURE_REQUEST_LOAD;
    task->uploadComplete = uploadComplete;
    *uploadComplete = 0;
}

typedef struct {
    u32 sectionCount;
    u32 bankOffset;
    u32 sequenceOffset;
    u32 sequenceEndOffset;
} BattleMusicResourceHeader;

typedef struct {
    BattleTaskHeader header;
    u8 state;
    u8 reserved[3];
    u8 *loadComplete;
} BattleMusicLoadTask;

static inline BattleMusicLoadTask *GetBattleMusicLoadTask(BattleTaskHeader *taskHeader) {
    return (BattleMusicLoadTask *)taskHeader;
}

static s32 UpdateBattleMusicLoadTask(BattleTaskHeader *taskHeader) {
    switch (GetBattleMusicLoadTask(taskHeader)->state) {
    case BATTLE_MUSIC_LOAD_REQUEST_BANK:
        g_battleMusicCommandPending = 1;
        g_battleMusicCommand = BATTLE_MUSIC_COMMAND_UPLOAD_BANK;
        GetBattleMusicLoadTask(taskHeader)->state++;
        break;

    case BATTLE_MUSIC_LOAD_WAIT_FOR_BANK:
        if (sndGetEngineState() != 0) {
            return BATTLE_TASK_RUNNING;
        }
        if (g_battleMusicBankTogglePending != 0) {
            g_battleMusicBankTogglePending = 0;
            g_battleConfig.soundBankSelector ^= 1;
        }
        MoveBattleBuffer(g_battleMusicSequenceBuffer, g_battleMusicSequenceData, g_battleMusicSequenceSize);
        g_battleMusicCommandPending = 1;
        g_battleMusicCommand = BATTLE_MUSIC_COMMAND_START_SEQUENCE;
        GetBattleMusicLoadTask(taskHeader)->state++;
        break;

    case BATTLE_MUSIC_LOAD_COMPLETE:
        *GetBattleMusicLoadTask(taskHeader)->loadComplete = 1;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

void StartBattleMusicLoad(u8 *musicData, u8 *loadComplete) {
    BattleMusicResourceHeader *header = (BattleMusicResourceHeader *)musicData;
    BattleMusicLoadTask *task;

    g_battleMusicBank = (SndBankDesc *)&musicData[header->bankOffset];
    g_battleMusicSequenceData = &musicData[header->sequenceOffset];
    g_battleMusicSequenceSize = header->sequenceEndOffset - header->sequenceOffset;
    task = AllocateBattleSharedTask(UpdateBattleMusicLoadTask);
    task->state = BATTLE_MUSIC_LOAD_REQUEST_BANK;
    task->loadComplete = loadComplete;
    *loadComplete = 0;
}

void QueueBattleMusicVolumeTransition(s32 rampDuration, s32 targetVolume) {
    g_battleMusicCommandPending = 1;
    g_battleMusicCommand = BATTLE_MUSIC_COMMAND_SET_VOLUME;
    g_battleMusicRampDuration = rampDuration;
    g_battleMusicTargetVolume = targetVolume;
}

void QueueBattleMusicFadeOut(s32 fadeDuration) {
    g_battleMusicCommandPending = 1;
    g_battleMusicCommand = BATTLE_MUSIC_COMMAND_FADE_OUT;
    g_battleMusicRampDuration = fadeDuration;
}

void ProcessBattleMusicCommand(void) {
    if (g_battleMusicCommandPending != 0) {
        switch (g_battleMusicCommand) {
        case BATTLE_MUSIC_COMMAND_UPLOAD_BANK:
            sndCmdF0();
            sndUploadBank(g_battleMusicBank, BATTLE_MUSIC_BANK_UPLOAD_MODE);
            break;

        case BATTLE_MUSIC_COMMAND_START_SEQUENCE:
            g_battlePausedSoundGroupMask |= BATTLE_MUSIC_GROUP_MASK;
            sndEnableReverb(BATTLE_SOUND_GROUP_MUSIC);
            g_musicSequenceHandle = sndCmd10((s32)g_battleMusicSequenceBuffer);
            break;

        case BATTLE_MUSIC_COMMAND_SET_VOLUME:
            if (g_battleMusicRampDuration != BATTLE_MUSIC_VOLUME_IMMEDIATE) {
                sndCmdC2(g_musicSequenceHandle, g_battleMusicRampDuration, BATTLE_MUSIC_VOLUME_SILENT, g_battleMusicTargetVolume);
            } else {
                sndCmdC0(g_musicSequenceHandle, g_battleMusicTargetVolume);
            }
            sndDisableReverb(BATTLE_SOUND_GROUP_MUSIC);
            g_battlePausedSoundGroupMask &= ~BATTLE_MUSIC_GROUP_MASK;
            break;

        case BATTLE_MUSIC_COMMAND_FADE_OUT:
            sndCmdC1(BATTLE_MUSIC_ACTIVE_SEQUENCE, g_battleMusicRampDuration, BATTLE_MUSIC_VOLUME_SILENT);
            break;
        }
        g_battleMusicCommandPending = 0;
    }
}

static void InitializeBattleMusicPlayback(void) {
    g_battleMusicCommandPending = 0;
    if (g_battleConfig.soundBankSelector == 0) {
        g_battleMusicSequenceBuffer = g_soundSequenceBankBufferA;
    } else {
        g_battleMusicSequenceBuffer = g_soundSequenceBankBufferB;
    }
    g_battlePausedSoundGroupMask = 0;
}

void RestoreBattleSoundGroupsAndVolume(void) {
    s32 soundGroup;

    if (g_battlePausedSoundGroupMask != 0) {
        for (soundGroup = BATTLE_SOUND_GROUP_MUSIC; soundGroup <= BATTLE_SOUND_GROUP_STREAM; soundGroup++) {
            if (!((g_battlePausedSoundGroupMask >> soundGroup) & 1)) {
                sndDisableReverb(soundGroup);
            }
        }
    } else {
        sndDisableReverb(BATTLE_SOUND_GROUP_ALL);
    }
    sndSetMasterVolume(BATTLE_MASTER_VOLUME_FULL);
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object9", ClearBattleOverlayLoadRegion);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object9", MoveBattleBuffer);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object9", LoadBattleTransformMatrixToGTE);

void *AllocateBattleScratchpad(s32 byteCount) {
    u8 *allocation = g_battleScratchpadCursor;

    g_battleScratchpadCursor = allocation + ((byteCount + (BATTLE_SCRATCHPAD_ALIGNMENT - 1)) & ~(BATTLE_SCRATCHPAD_ALIGNMENT - 1));
    return allocation;
}

void ReleaseBattleScratchpad(s32 byteCount) {
    u8 *cursor = g_battleScratchpadCursor;

    g_battleScratchpadCursor = cursor - ((byteCount + (BATTLE_SCRATCHPAD_ALIGNMENT - 1)) & ~(BATTLE_SCRATCHPAD_ALIGNMENT - 1));
}

void ResetBattleScratchpad(void) {
    g_battleScratchpadCursor = (u8 *)getScratchAddr(0);
}

BattleEffectSlot *GetLinkedBattleEntityTransformSource(BattleEffectSlot *linkedSlotCursor) {
    BattleEffectSlot *originSlot;
    BattleEffectSlot *lowestAddressLinkedSlot;

    if (linkedSlotCursor->linkedSlot == NULL) {
        return linkedSlotCursor;
    }

    lowestAddressLinkedSlot = linkedSlotCursor;
    originSlot = lowestAddressLinkedSlot;

    do {
        linkedSlotCursor = linkedSlotCursor->linkedSlot;

        if (linkedSlotCursor == NULL) {
            return originSlot;
        }

        if (linkedSlotCursor < lowestAddressLinkedSlot) {
            lowestAddressLinkedSlot = linkedSlotCursor;
        }
    } while (linkedSlotCursor != originSlot);

    return lowestAddressLinkedSlot;
}

void RefreshBattleTargetProjectionMask(void) {
    s32 slotIndex;

    g_battleTargetProjectionAndCameraFlags &= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
    for (slotIndex = 0; slotIndex < BATTLE_TARGET_SLOT_COUNT; slotIndex++) {
        if ((g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
            !(g_battleEntitySlots[slotIndex].stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE) &&
            !(g_battleEntitySlots[slotIndex].stateFlags.fields.flags & BATTLE_SLOT_FLAG_PENDING_REMOVAL)) {
            g_battleTargetProjectionAndCameraFlags |= 1 << slotIndex;
        }
    }
}

void ResetBattleEntityDefaultRotation(BattleEffectSlot *slot) {
    if (slot < &g_battleEntitySlots[BATTLE_PARTY_SLOT_COUNT]) {
        slot->rotation.vy = 0;
    } else {
        slot->rotation.vy = BATTLE_ANGLE_HALF_TURN;
    }

    slot->rotation.vx = 0;
    slot->rotation.vz = 0;
}

typedef struct {
    s16 minX;
    s16 maxX;
    s16 minZ;
    s16 maxZ;
} BattleTargetBoundsXZ;

void CalculateBattleTargetBoundsCenterXZ(u16 targetMask, SVECTOR *center) {
    BattleTargetBoundsXZ *bounds = NULL;
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        if ((targetMask >> slotIndex) & 1) {
            if (bounds == NULL) {
                bounds = AllocateBattleScratchpad(sizeof(BattleTargetBoundsXZ));
                bounds->minX = bounds->maxX = g_battleEntitySlots[slotIndex].pos.vx;
                bounds->minZ = bounds->maxZ = g_battleEntitySlots[slotIndex].pos.vz;
            } else {
                if (g_battleEntitySlots[slotIndex].pos.vx < bounds->minX) {
                    bounds->minX = g_battleEntitySlots[slotIndex].pos.vx;
                }
                if (g_battleEntitySlots[slotIndex].pos.vx > bounds->maxX) {
                    bounds->maxX = g_battleEntitySlots[slotIndex].pos.vx;
                }
                if (g_battleEntitySlots[slotIndex].pos.vz < bounds->minZ) {
                    bounds->minZ = g_battleEntitySlots[slotIndex].pos.vz;
                }
                if (g_battleEntitySlots[slotIndex].pos.vz > bounds->maxZ) {
                    bounds->maxZ = g_battleEntitySlots[slotIndex].pos.vz;
                }
            }
        }
    }

    if (bounds != NULL) {
        ReleaseBattleScratchpad(sizeof(BattleTargetBoundsXZ));
    }
    center->vx = (bounds->minX + bounds->maxX) / 2;
    center->vy = 0;
    center->vz = (bounds->minZ + bounds->maxZ) / 2;
}

typedef struct {
    MATRIX worldTransform;
    VECTOR worldPosition;
    s32 transformFlags;
} BattleModelPointWork;


s32 CalculateBattleModelPointWorldPosition(BattleEffectSlot *slot, s32 modelPointId,
                                           s32 bonePositionFactor, SVECTOR *worldPosition) {
    BattleModelPointWork *work;
    EffectSkeleton *skeleton;
    EffectJoint *bones;
    EffectJoint *bone;

    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE)) {
        worldPosition->vx = slot->pos.vx;
        worldPosition->vy = slot->pos.vy;
        worldPosition->vz = slot->pos.vz;

        return BATTLE_MODEL_POINT_POSITION_INACTIVE;
    }

    work = AllocateBattleScratchpad(sizeof(BattleModelPointWork));

    skeleton = slot->modelAnimation.object.mesh->skeleton;
    bones = skeleton->joints;

    if (modelPointId >= BATTLE_MODEL_POINT_MAPPED_ID_START) {
        if (slot->entityId != BATTLE_ENTITY_ID_C0M127) {
            modelPointId =
                skeleton->modelPointBoneSelectors[
                    modelPointId - BATTLE_MODEL_POINT_MAPPED_ID_START
                ];
        } else {
            modelPointId =
                g_battleC0M127ModelPointSelectors[
                    modelPointId - BATTLE_MODEL_POINT_MAPPED_ID_START
                ];
        }

        if (modelPointId & BATTLE_MODEL_POINT_FORCE_BONE_END) {
            bonePositionFactor = BATTLE_MODEL_POINT_FACTOR_FULL_BONE;
            modelPointId &= ~BATTLE_MODEL_POINT_FORCE_BONE_END;
        }
    }

    bone = &bones[modelPointId];

    if (bone->parentJointIndex >= 0) {
        g_battleModelPointLocalOffset.vz =
            (bone->boneLength * bonePositionFactor) >>
            BATTLE_MODEL_POINT_FACTOR_SHIFT;
    } else {
        g_battleModelPointLocalOffset.vz = 0;
    }

    CompMatrix(
        &slot->mtx,
        &bone->mtx,
        &work->worldTransform
    );

    LoadBattleTransformMatrixToGTE(&work->worldTransform);

    RotTrans(
        &g_battleModelPointLocalOffset,
        &work->worldPosition,
        &work->transformFlags
    );

    worldPosition->vx = work->worldPosition.vx;
    worldPosition->vy = work->worldPosition.vy;
    worldPosition->vz = work->worldPosition.vz;

    ReleaseBattleScratchpad(sizeof(BattleModelPointWork));

    return BATTLE_MODEL_POINT_POSITION_SUCCESS;
}

void InstallBattleMeshOverride(BattleAnimationObjectRef *object, EffectMesh *overrideMesh, u32 overrideMask) {
    EffectMesh *currentMesh = object->mesh;

    if (!(overrideMask & BATTLE_MESH_OVERRIDE_SKELETON)) {
        overrideMesh->skeleton = currentMesh->skeleton;
    }
    if (!(overrideMask & BATTLE_MESH_OVERRIDE_PARTS)) {
        overrideMesh->parts = currentMesh->parts;
    }
    if (!(overrideMask & BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS)) {
        overrideMesh->modelAnimationBank = currentMesh->modelAnimationBank;
    }
    if (!(overrideMask & BATTLE_MESH_OVERRIDE_ANIMATION_SCRIPTS)) {
        overrideMesh->animationScriptBank = currentMesh->animationScriptBank;
    }
    object->mesh = overrideMesh;
}

typedef struct {
    u32 sectionCount;
    u32 modelAnimationBankOffset;
    u32 animationScriptBankOffset;
    u32 attachmentAnimationBankOrEndOffset;
} BattleExternalAnimationHeader;

EffectMesh *InstallBattleExternalAnimation(BattleEffectSlot *slot, EffectMesh *meshCursor, u8 *animationData) {
    BattleExternalAnimationHeader *header = (BattleExternalAnimationHeader *)animationData;

    slot->stateFlags.fields.secondaryFlags |= BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE;
    meshCursor->modelAnimationBank =
        (union BattleModelAnimationBank *)&animationData[header->modelAnimationBankOffset];
    meshCursor->animationScriptBank =
        (union BattleAnimationScriptBank *)&animationData[header->animationScriptBankOffset];
    InstallBattleMeshOverride(&slot->modelAnimation.object, meshCursor++,
                              BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS | BATTLE_MESH_OVERRIDE_ANIMATION_SCRIPTS);

    if (slot->attachment != NULL) {
        meshCursor->modelAnimationBank =
            (union BattleModelAnimationBank *)&animationData[header->attachmentAnimationBankOrEndOffset];
        InstallBattleMeshOverride(&slot->attachment->animation.object, meshCursor++, BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS);
    }

    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        slot->scriptState->mainScriptVariables[BATTLE_SAVED_DEFAULT_SCRIPT_VARIABLE] = slot->scriptState->defaultScriptId;
        slot->scriptState->defaultScriptId = BATTLE_EXTERNAL_ANIMATION_DEFAULT_SCRIPT_ID;
    }
    return meshCursor;
}

typedef struct {
    SVECTOR facingPosition;
    MATRIX viewMatrix;
    BattleModelRenderState renderState;
} BattleModelRenderWork;

void RenderBattleEntityModel(BattleEffectSlot *slot) {
    BattleModelRenderWork *work;
    BattleAnimationObjectRef *modelObject;
    MATRIX *viewMatrix;
    BattleModelRenderState *renderState;

    work = AllocateBattleScratchpad(sizeof(BattleModelRenderWork));
    modelObject = &slot->modelAnimation.object;

    if (!(slot->stateFlags.packed & BATTLE_SLOT_SHADOW_BLOCK_MASK) &&
        slot->shadowColorCode.packed != BATTLE_SHADOW_BLACK_COLOR_CODE) {
        if ((u32)(g_battlePacketBufferEnd - g_battlePacketCursor) > BATTLE_SHADOW_PACKET_BYTES) {
            g_battlePacketCursor = RenderBattleEntityShadow(
                slot, GetBattleGraphics()->entityShadowOT, BATTLE_SHADOW_DEPTH_SHIFT, g_battlePacketCursor
            );
        }
    }

    viewMatrix = &work->viewMatrix;
    CompMatrix(&g_battleCameraMatrix, &slot->mtx, viewMatrix);

    if (slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_CAMERA_RELATIVE_YAW) {
        work->facingPosition.vx = slot->mtx.t[0];
        work->facingPosition.vy = 0;
        work->facingPosition.vz = slot->mtx.t[2];

        RotMatrixY(
            CalculateBattleFacingYaw(&work->facingPosition, &g_battleCameraPosition) - slot->rotation.vy -
                BATTLE_MODEL_YAW_QUARTER_TURN,
            viewMatrix
        );
    }

    TransformBattleModelBoneMatrices(modelObject, viewMatrix);

    renderState = &work->renderState;
    work->renderState.clipRect.x = 0;
    work->renderState.clipRect.y = 0;
    work->renderState.clipRect.w = BATTLE_MODEL_CLIP_WIDTH;
    work->renderState.clipRect.h = BATTLE_MODEL_CLIP_HEIGHT;
    work->renderState.vertexBuffer = g_battleProjectedVertexBuffer;
    work->renderState.modelColorCode.packed = slot->modelColorCode.packed;
    work->renderState.visibleModelPartsMask = slot->visibleModelPartsMask;
    work->renderState.fadeOverlayColor.channels.r =
        work->renderState.fadeOverlayColor.channels.g =
        work->renderState.fadeOverlayColor.channels.b = slot->fadeOverlayIntensity;
    work->renderState.packetLimit = g_battlePacketBufferEnd;

    g_battlePacketCursor = RenderBattleModelMeshParts(
        modelObject->mesh, renderState, GetBattleGraphics()->ot, BATTLE_MODEL_DEPTH_SHIFT, g_battlePacketCursor
    );

    if (slot->attachment != NULL && !(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDE_ATTACHMENT)) {
        modelObject = &slot->attachment->animation.object;
        work->renderState.visibleModelPartsMask = BATTLE_ALL_MODEL_PARTS_VISIBLE;

        CompMatrix(viewMatrix, &slot->attachment->mtx, viewMatrix);
        TransformBattleModelBoneMatrices(modelObject, viewMatrix);

        g_battlePacketCursor = RenderBattleModelMeshParts(
            modelObject->mesh, renderState, GetBattleGraphics()->ot, BATTLE_MODEL_DEPTH_SHIFT, g_battlePacketCursor
        );
    }

    ReleaseBattleScratchpad(sizeof(BattleModelRenderWork));
}

typedef struct {
    u8 reserved[8];
    VECTOR unscaledRootTranslation;
    VECTOR scaledRootTranslation;
} BattleEntityTransformWork;

s32 RenderAndUpdateBattleEntity(BattleTaskHeader *taskHeader) {
    BattleEntityTask *task = (BattleEntityTask *)taskHeader;
    BattleEffectSlot *slot;
    BattleEffectSlot *transformSource;
    struct EffectAttachment *attachment;
    BattleEntityTransformWork *work;
    MATRIX *modelMatrix;
    VECTOR *rootTranslation;
    VECTOR scale;
    s32 gteFlags;
    s32 effectResult;

    slot = task->slot;

    if (slot->entityId == BATTLE_ENTITY_ID_C0M127) {
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDDEN | BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE;
        slot->scriptState->flags |= BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED;
    }

    if (slot->modelFlags & BATTLE_MODEL_FLAG_EJECT) {
        ReleaseBattleModelResourcesById(slot->entityId);
        slot->stateFlags.fields.flags = 0;
        return BATTLE_TASK_FINISHED;
    }

    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE)) {
        return BATTLE_TASK_RUNNING;
    }

    if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED) &&
        !(slot->modelFlags & BATTLE_MODEL_FLAG_BLINK_BLOCK_MASK)) {
        if (slot->blinkTimer == BATTLE_BLINK_CLOSE_FRAME) {
            CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_CLOSED);
        } else if (slot->blinkTimer == 0) {
            CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_OPEN);
            slot->blinkTimer = (u32)NextSharedRandom15Bit() % BATTLE_BLINK_DELAY_RANGE + BATTLE_BLINK_DELAY_MIN;
        }
    }

    if (!(slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE)) {
        UpdateBattleEntityStatusEffects(slot);

        if (!(slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE) &&
            slot->effectState != BATTLE_SLOT_EFFECT_STATE_NONE) {
            effectResult = UpdateBattleEntityEffect(slot);
            if (effectResult != BATTLE_TASK_RUNNING) {
                return effectResult;
            }
        }
    }

    if (!(slot->stateFlags.packed & BATTLE_SLOT_RENDER_BLOCK_MASK)) {
        UpdateBattleEntityModelBounds(slot);
        RenderBattleEntityModel(slot);
    }

    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_SUPPRESS_SCRIPT_UPDATE) &&
        (!(slot->modelFlags & BATTLE_MODEL_FLAG_FROZEN_MASK) ||
         !(slot->scriptState->flags & BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED)) &&
        !(g_battleStateFlags & BATTLE_ENTITY_SCRIPT_PAUSE_MASK)) {
        UpdateBattleEntityAnimationScripts(slot);
        slot->stateFlags.fields.secondaryFlags &= ~BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE;
    } else if (slot->entityId != BATTLE_ENTITY_ID_C0M127) {
        UpdateBattleEntityBoneMatrices(slot);
    }

    work = AllocateBattleScratchpad(sizeof(BattleEntityTransformWork));
    modelMatrix = &slot->mtx;
    RotMatrixYXZ(&slot->rotation, modelMatrix);

    slot->mtx.t[0] = slot->pos.vx;
    slot->mtx.t[1] = slot->pos.vy + slot->pos.pad;
    slot->mtx.t[2] = slot->pos.vz;
    LoadBattleTransformMatrixToGTE(modelMatrix);

    RotTrans(&slot->scriptState->localPosition.vector, (VECTOR *)slot->mtx.t, &gteFlags);

    rootTranslation = (VECTOR *)slot->modelAnimation.object.mesh->skeleton->joints[0].mtx.t;
    ApplyMatrixLV(modelMatrix, rootTranslation, &work->unscaledRootTranslation);

    if (slot->additionalModelScale != NULL) {
        ScaleMatrix(modelMatrix, slot->additionalModelScale);
    }

    scale.vx = (slot->modelScaleX * slot->modelScale) >> BATTLE_MODEL_SCALE_FIXED_SHIFT;
    scale.vy = (slot->modelScaleY * slot->modelScale) >> BATTLE_MODEL_SCALE_FIXED_SHIFT;
    scale.vz = (slot->modelScaleZ * slot->modelScale) >> BATTLE_MODEL_SCALE_FIXED_SHIFT;
    ScaleMatrix(modelMatrix, &scale);
    ApplyMatrixLV(modelMatrix, rootTranslation, &work->scaledRootTranslation);

    slot->mtx.t[0] -= work->scaledRootTranslation.vx - work->unscaledRootTranslation.vx;
    slot->mtx.t[2] -= work->scaledRootTranslation.vz - work->unscaledRootTranslation.vz;

    attachment = slot->attachment;
    if (attachment != NULL) {
        RotMatrixYXZ(&attachment->rotation, &attachment->mtx);
        attachment->mtx.t[0] = attachment->translation.vx;
        attachment->mtx.t[1] = attachment->translation.vy;
        attachment->mtx.t[2] = attachment->translation.vz;
    }

    transformSource = GetLinkedBattleEntityTransformSource(slot);
    if (transformSource != slot) {
        slot->mtx = transformSource->mtx;
    }

    ReleaseBattleScratchpad(sizeof(BattleEntityTransformWork));
    return BATTLE_TASK_RUNNING;
}

static struct BattleTaskPool *InitializeBattleEntityTaskPool(void) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
        g_battleEntitySlots[slotIndex].stateFlags.fields.flags = 0;
    }

    InitializeBattleTaskPool(&g_battleEntityTaskPool, g_battleEntityTasks,
                             sizeof(BattleEntityTask), BATTLE_ENTITY_SLOT_COUNT);
    g_battleTargetProjectionAndCameraFlags = 0;
    return &g_battleEntityTaskPool;
}


static inline BattleEffectHandlerState *GetBattleModelLoadHandler(BattleTaskHeader *taskHeader) {
    return (BattleEffectHandlerState *)taskHeader;
}

s32 UpdateBattleEntityModelLoadCommand(BattleTaskHeader *taskHeader) {
    BattleActionQueueEntry *entry = GetBattleModelLoadHandler(taskHeader)->queueEntry;
    s32 slotIndex = entry->arguments.modelLoad.slotIndex;
    s32 modelId = entry->arguments.modelLoad.modelId;
    BattleEntity *entity = entry->commandData.entity;
    BattleEffectSlot *slot = &g_battleEntitySlots[slotIndex];

    switch (GetBattleModelLoadHandler(taskHeader)->state) {
    case BATTLE_ENTITY_LOAD_START:
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_OCCUPIED) {
            return BATTLE_TASK_RUNNING;
        }
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_OCCUPIED;
        slot->entityId = modelId;
        if (entity != NULL) {
            slot->pos.vx = slot->basePosition.vx = entity->modelPosition.x;
            slot->pos.vy = slot->basePosition.vy = entity->modelPosition.y;
            slot->pos.vz = slot->basePosition.vz = entity->modelPosition.z;
            if (modelId < BATTLE_PARTY_MODEL_ID_LIMIT) {
                slot->weaponTier = GetBattlePartyWeaponTier(slotIndex);
                slot->modelVariant = GetBattlePartyModelVariant(slotIndex);
            } else {
                slot->weaponTier = 0;
                slot->modelVariant = 0;
            }
        }
        if (modelId < BATTLE_PARTY_MODEL_ID_LIMIT && modelId != CHAR_ZELL &&
            modelId != CHAR_EDEA && modelId != CHAR_KIROS) {
            slot->attachment = &g_battlePartyModelAttachments[slotIndex];
        } else {
            slot->attachment = NULL;
        }
        slot->scriptState = &g_battleEntityScriptStates[slotIndex];
        slot->modelAnimation.object.state = BATTLE_MODEL_ANIMATION_STATE_LOADING;
        QueueBattleModelResourceLoad(modelId, slotIndex, entry->commandData.entity);
        GetBattleModelLoadHandler(taskHeader)->state++;

    case BATTLE_ENTITY_LOAD_WAIT_PRIMARY:
        if (UpdateBattleModelResourceLoad()) {
            return BATTLE_TASK_RUNNING;
        }
        if (modelId < BATTLE_PARTY_MODEL_ID_LIMIT && modelId != CHAR_EDEA) {
            QueueBattleModelResourceLoad(modelId + BATTLE_MODEL_RESOURCE_LOAD_SECONDARY, slotIndex,
                                         entry->commandData.entity);
        }
        GetBattleModelLoadHandler(taskHeader)->state++;
        break;

    case BATTLE_ENTITY_LOAD_WAIT_SECONDARY:
        if (UpdateBattleModelResourceLoad()) {
            return BATTLE_TASK_RUNNING;
        }
        slot->modelAnimation.object.state = BATTLE_MODEL_ANIMATION_STATE_LOADED;
        entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}


s32 InitializeBattleEntityModel(BattleActionQueueEntry *entry) {
    BattleEntityTask *task;
    BattleEffectSlot *slot;
    BattleEntity *entity;
    struct EffectAttachment *attachment;
    s32 slotIndex;
    s32 cameraFlags;
    s32 defaultScriptId;
    s32 enemySlotIndex;
    BattleEffectSlot *linkedSlot;

    task = AllocateAndAppendBattleTask(&g_battleEntityTaskPool, RenderAndUpdateBattleEntity);
    slotIndex = entry->arguments.modelSetup.slotIndex;
    slot = &g_battleEntitySlots[slotIndex];
    task->slot = slot;
    entity = entry->commandData.entity;
    slot->stateFlags.fields.flags = BATTLE_SLOT_FLAG_OCCUPIED | BATTLE_SLOT_FLAG_ACTIVE;
    slot->stateFlags.fields.secondaryFlags = BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE;
    slot->pos.vx = slot->basePosition.vx = entity->modelPosition.x;
    slot->pos.vy = slot->basePosition.vy = entity->modelPosition.y;
    slot->pos.vz = slot->basePosition.vz = entity->modelPosition.z;
    slot->pos.pad = 0;
    slot->shadowPlaneY = 0;
    ResetBattleEntityDefaultRotation(slot);
    slot->additionalModelScale = NULL;
    slot->modelFlags = 0;
    slot->effectSizeFactor = slot->modelAnimation.object.mesh->skeleton->skeletonScale * BATTLE_ENTITY_EFFECT_SIZE_MULTIPLIER;
    slot->scriptState->pendingScriptId = 0;
    slot->scriptState->delayFrames = 0;
    slot->scriptState->localPosition.fields.offsetX = 0;
    slot->scriptState->localPosition.fields.offsetY = 0;
    slot->scriptState->localPosition.fields.offsetZ = 0;
    slot->scriptState->localPosition.fields.secondaryScriptId = 0;
    slot->modelColorCode.channels = g_battleDefaultModelColorCode;
    slot->shadowColorCode.channels = g_battleDefaultShadowColorCode;
    slot->effectState = BATTLE_SLOT_EFFECT_STATE_NONE;
    slot->modelAnimation.alternateMesh = slot->modelAnimation.object.mesh;
    slot->actionCameraVariant = (u32)NextSharedRandom15Bit() % BATTLE_ACTION_CAMERA_VARIANT_COUNT;
    slot->cameraAnimationTriggerAccumulator = NextSharedRandom15Bit();
    slot->modelAnimation.decode.fields.animationId = BATTLE_ENTITY_MODEL_ANIMATION_NONE;
    slot->statusState = &g_battleEntityStatusStates[slotIndex];
    slot->linkedSlot = NULL;
    slot->modelAnimation.decode.controlAndStreamByteOffset &= ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_DOUBLE_SPEED;
    slot->modelAnimation.decode.controlAndStreamByteOffset &= ~BATTLE_MODEL_ANIMATION_PACKED_FLAG_HALF_SPEED;
    slot->blinkTimer = (u32)NextSharedRandom15Bit() % BATTLE_BLINK_DELAY_RANGE + BATTLE_BLINK_DELAY_MIN;
    slot->defaultScriptMinY = 0;
    slot->modelScaleX = BATTLE_ENTITY_SCALE_ONE;
    slot->modelScaleY = BATTLE_ENTITY_SCALE_ONE;
    slot->modelScaleZ = BATTLE_ENTITY_SCALE_ONE;
    slot->modelScale = BATTLE_ENTITY_SCALE_ONE;
    attachment = slot->attachment;
    if (attachment != NULL) {
        attachment->rotation.vx = attachment->rotation.vy = attachment->rotation.vz = 0;
        attachment->translation.vx = attachment->translation.vy = attachment->translation.vz = 0;
        attachment->animation.alternateMesh = attachment->animation.object.mesh;
    }
    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        slot->cameraScriptValue = 0;
    } else {
        cameraFlags = GetBattleEnemyCameraScriptFlags(slotIndex);
        if (cameraFlags & BATTLE_ENTITY_CAMERA_FORCE_SCRIPT_VALUE_5) {
            slot->cameraScriptValue = BATTLE_ENTITY_CAMERA_SCRIPT_VALUE_5;
        } else if (cameraFlags & BATTLE_ENTITY_CAMERA_FORCE_SCRIPT_VALUE_4) {
            slot->cameraScriptValue = BATTLE_ENTITY_CAMERA_SCRIPT_VALUE_4;
        } else {
            slot->cameraScriptValue = BATTLE_ENTITY_CAMERA_SCRIPT_INVERTED_MAX - cameraFlags;
        }
    }
    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT &&
        g_battleModelAnimationOverrideBuffers[slotIndex].modelMesh.modelAnimationBank != NULL) {
        InstallBattleMeshOverride(&slot->modelAnimation.object, &g_battleModelAnimationOverrideBuffers[slotIndex].modelMesh,
                                  BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS);
        if (slot->attachment != NULL) {
            InstallBattleMeshOverride(&slot->attachment->animation.object,
                                      &g_battleModelAnimationOverrideBuffers[slotIndex].attachmentMesh,
                                      BATTLE_MESH_OVERRIDE_MODEL_ANIMATIONS);
        }
    }
    StartBattleAnimationScript(slot, BATTLE_ANIMATION_SCRIPT_BATTLE_ENTRY);
    defaultScriptId = entry->arguments.modelSetup.defaultScriptId;
    if (defaultScriptId != 0) {
        slot->scriptState->defaultScriptId = defaultScriptId;
        ApplyBattleStatusModelFlags(slot, entity->modelPersistentStatus, entity->modelBattleStatus);
    } else {
        ApplyBattleStatusModelFlags(slot, entity->modelPersistentStatus, entity->modelBattleStatus);
        RefreshBattlePartyModelAnimationScript(slot);
        if (slot->scriptState->pendingScriptId != 0) {
            slot->scriptState->defaultScriptId = slot->scriptState->pendingScriptId;
        } else {
            slot->scriptState->defaultScriptId = BATTLE_ANIMATION_SCRIPT_IDLE;
        }
    }
    if (entry->arguments.modelSetup.flags & BATTLE_MODEL_SETUP_START_HIDDEN) {
        slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_HIDDEN;
    }
    slot->visibleModelPartsMask = ~0U;
    if (slot->entityId == BATTLE_ENTITY_ID_C0M127) {
        slot->stateFlags.fields.secondaryFlags &= ~BATTLE_SLOT_FLAG2_WAIT_FOR_SCRIPT_UPDATE;
        for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_ENTITY_SLOT_COUNT; enemySlotIndex++) {
            linkedSlot = &g_battleEntitySlots[enemySlotIndex];
            if ((linkedSlot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
                linkedSlot->entityId == BATTLE_ENTITY_ID_C0M126) {
                slot->linkedSlot = linkedSlot;
                linkedSlot->linkedSlot = slot;
                break;
            }
        }
        slot->effectSizeFactor = BATTLE_ENTITY_SCALE_ONE;
    }
    return 0;
}

s32 UpdateBattleEntityRemovalCommand(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *handler = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *entry = handler->queueEntry;
    BattleEffectSlot *slot = &g_battleEntitySlots[entry->arguments.entity.slotIndex];
    u8 *commandState = &handler->state;

    switch (*commandState) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        if (slot->effectState != BATTLE_SLOT_EFFECT_STATE_NONE) {
            return BATTLE_TASK_RUNNING;
        }
        StartBattleEntityEffect(slot, BATTLE_SLOT_EFFECT_STATE_REMOVE_ENTITY);
        (*commandState)++;
        break;

    case BATTLE_EFFECT_HANDLER_STATE_READY:
        if (slot->effectState == BATTLE_SLOT_EFFECT_STATE_NONE) {
            entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
            return BATTLE_TASK_FINISHED;
        }
        break;
    }

    return BATTLE_TASK_RUNNING;
}
