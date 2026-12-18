#include "common.h"
#include "ui/icon.h"
#include "battle/bc_object9.h"
#include "ability.h"
#include "character.h"
#include "battle.h"
#include "gamestate.h"
#include "kernel.h"
#include "game.h"
#include "battle/bc_object1.h"
#include "battle/bc_object2.h"
#include "battle/bc_object3.h"
#include "battle/bc_object4.h"
#include "battle/bc_object5.h"
#include "battle/bc_object6.h"
#include "battle/bc_object7.h"
#include "battle/bc_object10.h"
#include "battle/bc_object16.h"

/**
 * @file bc_object6.c
 * @brief Interprets enemy AI scripts and runs the battle action queues.
 *
 * Dispatches reaction scripts, resolves queued actions and reflections, and checks escape and battle outcomes.
 */

enum {
    BATTLE_PARTY_ABILITY_RARE_ITEM = 0x02,
    BATTLE_ENEMY_FLAG_ALWAYS_DROP_CARD = 0x80,
    BATTLE_CARD_DROP_ROLL_MAX = 8,
    BATTLE_GUARANTEED_CARD_DROP_ROLL_MAX = 255,
    BATTLE_LOOT_SECOND_SLOT_MIN = 178,
    BATTLE_LOOT_THIRD_SLOT_MIN = 229,
    BATTLE_LOOT_FOURTH_SLOT_MIN = 244,
    BATTLE_RARE_ITEM_SECOND_SLOT_MIN = 128,
    BATTLE_RARE_ITEM_THIRD_SLOT_MIN = 242,
    BATTLE_RARE_ITEM_FOURTH_SLOT_MIN = 261,
    BATTLE_MUG_SPEED_DIVISOR = 2
};

enum BattleAiOpcode {
    BATTLE_AI_END = 0x00,
    BATTLE_AI_SHOW_MESSAGE = 0x01,
    BATTLE_AI_IF = 0x02,
    BATTLE_AI_SELECT_MAGIC = 0x03,
    BATTLE_AI_SELECT_TARGET = 0x04,
    BATTLE_AI_SELECT_ANIMATION = 0x05,
    BATTLE_AI_EXECUTE_ACTION = 0x06,
    BATTLE_AI_SELECT_ENEMY_ATTACK = 0x07,
    BATTLE_AI_KO_SELF = 0x08,
    BATTLE_AI_SET_ACTION_PARAMETER = 0x09,
    BATTLE_AI_SELECT_RANDOM_ACTION = 0x0B,
    BATTLE_AI_EXECUTE_INDEXED_ACTION = 0x0C,
    BATTLE_AI_UNUSED_0D = 0x0D,
    BATTLE_AI_SET_LOCAL_VARIABLE = 0x0E,
    BATTLE_AI_SET_BATTLE_VARIABLE = 0x0F,
    BATTLE_AI_SET_SAVE_VARIABLE = 0x11,
    BATTLE_AI_ADD_LOCAL_VARIABLE = 0x12,
    BATTLE_AI_ADD_BATTLE_VARIABLE = 0x13,
    BATTLE_AI_ADD_SAVE_VARIABLE = 0x15,
    BATTLE_AI_RESTORE_HP = 0x16,
    BATTLE_AI_SET_ESCAPE_DISABLED = 0x17,
    BATTLE_AI_SHOW_ACTION_MESSAGE = 0x18,
    BATTLE_AI_SKIP_BYTE_19 = 0x19,
    BATTLE_AI_QUEUE_MESSAGE = 0x1A,
    BATTLE_AI_ACTIVATE_ENTITY_WITH_EFFECT = 0x1B,
    BATTLE_AI_DELAY_30_FRAMES = 0x1C,
    BATTLE_AI_REMOVE_ENTITY_MODEL = 0x1D,
    BATTLE_AI_EXECUTE_SCRIPTED_SEQUENCE = 0x1E,
    BATTLE_AI_SPAWN_MONSTER = 0x1F,
    BATTLE_AI_DELAY_15_FRAMES = 0x20,
    BATTLE_AI_QUEUE_DELAYED_MESSAGE = 0x22,
    BATTLE_AI_JUMP = 0x23,
    BATTLE_AI_FILL_ATB = 0x24,
    BATTLE_AI_SET_MONSTER_NAME = 0x25,
    BATTLE_AI_SELECT_FILTERED_TARGET = 0x26,
    BATTLE_AI_SET_STATUS = 0x27,
    BATTLE_AI_SET_STAT_MULTIPLIER = 0x28,
    BATTLE_AI_PREPARE_TAKE_ONE_MAGIC = 0x29,
    BATTLE_AI_CAST_SELECTED_MAGIC = 0x2A,
    BATTLE_AI_SELECT_SLOT = 0x2B,
    BATTLE_AI_DEACTIVATE_SELF = 0x2C,
    BATTLE_AI_SET_ELEMENTAL_DEFENSE = 0x2D,
    BATTLE_AI_PREPARE_TAKE_ALL_MAGIC = 0x2E,
    BATTLE_AI_ENABLE_SELF_TARGETING = 0x2F,
    BATTLE_AI_DISABLE_SELF_TARGETING = 0x30,
    BATTLE_AI_OBTAIN_GF = 0x31,
    BATTLE_AI_PRESERVE_TARGET_MASK = 0x32,
    BATTLE_AI_WAIT_FOR_EFFECTS = 0x33,
    BATTLE_AI_LOAD_MONSTER = 0x34,
    BATTLE_AI_ACTIVATE_ENTITY = 0x35,
    BATTLE_AI_ENABLE_GILGAMESH = 0x36,
    BATTLE_AI_ADD_CARD_REWARD = 0x37,
    BATTLE_AI_ADD_ITEM_DROP = 0x38,
    BATTLE_AI_REQUEST_GAME_OVER = 0x39,
    BATTLE_AI_ENABLE_SLOT_TARGETING = 0x3A,
    BATTLE_AI_SPAWN_MONSTER_IN_SLOT = 0x3B,
    BATTLE_AI_ADJUST_HP = 0x3C,
    BATTLE_AI_SET_FIELD_FLAG = 0x3D
};

enum BattleAiCondition {
    BATTLE_AI_CONDITION_HP = 0x00,
    BATTLE_AI_CONDITION_GROUP_HP = 0x01,
    BATTLE_AI_CONDITION_RANDOM = 0x02,
    BATTLE_AI_CONDITION_ENCOUNTER = 0x03,
    BATTLE_AI_CONDITION_STATUS = 0x04,
    BATTLE_AI_CONDITION_GROUP_STATUS = 0x05,
    BATTLE_AI_CONDITION_ALIVE_COUNT = 0x06,
    BATTLE_AI_CONDITION_LEVEL = 0x07,
    BATTLE_AI_CONDITION_ENTITY_EXISTS = 0x08,
    BATTLE_AI_CONDITION_ENTITY_ALIVE = 0x09,
    BATTLE_AI_CONDITION_LAST_ACTION = 0x0A,
    BATTLE_AI_CONDITION_LEVEL_TIER = 0x0E,
    BATTLE_AI_CONDITION_SLOT_ALIVE = 0x0F,
    BATTLE_AI_CONDITION_PARTY_MEMBER_ALIVE_BY_GENDER = 0x10,
    BATTLE_AI_CONDITION_DRAW_GF = 0x11,
    BATTLE_AI_CONDITION_PARTY_FLAG = 0x12,
    BATTLE_AI_CONDITION_COUNTDOWN = 0x13,
    BATTLE_AI_CONDITION_ALL_LIVING_PARTY_STATUS = 0x14
};

enum BattleAiTarget {
    BATTLE_AI_TARGET_RANDOM_PARTY = 0xC9,
    BATTLE_AI_TARGET_RANDOM_MONSTER = 0xCA,
    BATTLE_AI_TARGET_ALL_PARTY = 0xCC,
    BATTLE_AI_TARGET_ALL_MONSTERS = 0xCD,
    BATTLE_AI_TARGET_ALL_ENTITIES = 0xCE,
    BATTLE_AI_TARGET_OTHER_MONSTER = 0xCF,
    BATTLE_AI_TARGET_ALL_PARTY_SPECIAL = 0xD0,
    BATTLE_AI_TARGET_LAST_SPAWNED = 0xD1
};

enum {
    BATTLE_AI_LAST_ACTION_DAMAGE_TYPE = 0,
    BATTLE_AI_LAST_ACTION_ATTACKER_MODEL_ID = 1,
    BATTLE_AI_LAST_ACTION_ACTOR_TURN_COUNT = 2,
    BATTLE_AI_LAST_ACTION_COMMAND_ID = 3,
    BATTLE_AI_LAST_ACTION_ABILITY_ID = 4,
    BATTLE_AI_LAST_ACTION_ELEMENT_MASK = 5
};

enum {
    BATTLE_ESCAPE_INPUT_INTERVAL = 60,
    BATTLE_ESCAPE_THRESHOLD_LOW = 16,
    BATTLE_ESCAPE_THRESHOLD_NORMAL = 64,
    BATTLE_ESCAPE_THRESHOLD_HIGH = 128,
    BATTLE_ESCAPE_THRESHOLD_MAX = 255,
    BATTLE_ESCAPE_FLAG_MATCH_VALUE = 100,
    BATTLE_ENEMY_FLAG_EASIER_ESCAPE = 0x08,
    BATTLE_ENEMY_FLAG_HARDER_ESCAPE = 0x10,
    BATTLE_ESCAPE_MESSAGE_INDEX = 1
};

enum {
    BATTLE_END_MESSAGE_NONE = -1,
    BATTLE_DEFEAT_MESSAGE_INDEX = 0,
    BATTLE_SCENE_EXEMPT_FROM_TIME_UP = 317
};

enum {
    BATTLE_AI_SAVE_VARIABLE_BASE = 0x50,
    BATTLE_AI_BATTLE_VARIABLE_BASE = 0x60,
    BATTLE_AI_RANDOM_ACTION_NONE = 0xFD,
    BATTLE_AI_CLEAR_NAME = 0xFF,
    BATTLE_AI_AUTO_SPAWN_SLOT = 0,
    BATTLE_MONSTER_SLOT_COUNT = 4,
    BATTLE_MONSTER_NAME_LENGTH = 24,
    BATTLE_STATUS_KO = 0x0001,
    BATTLE_STATUS_BERSERK = 0x0020,
    BATTLE_CONFIG_FLAG_ESCAPE_DISABLED = 0x01,
    BATTLE_COMMAND_TYPE_MONSTER_SCRIPTED_SEQUENCE = 0xFC,
    BATTLE_QUEUE_COMMAND_RESET_ENTITY_MODEL = 0x6A,
    BATTLE_QUEUE_IMMEDIATE = 0x80
};

enum {
    BATTLE_MAGIC_ID_DEATH = 0x2B
};

enum {
    BATTLE_STATUS_GROUP_BATTLE = 1,
    BATTLE_RENZOKUKEN_FINISHER_MULTI_HIT = 3
};

enum {
    BATTLE_GF_COMPATIBILITY_MODIFIER_NEUTRAL = 100,
    BATTLE_GF_COMPATIBILITY_MIN = 1000,
    BATTLE_GF_COMPATIBILITY_MAX = 6000
};

enum {
    BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP = 8
};

enum {
    BATTLE_ACTION_QUEUE_LINK_END = 0xFF,
    BATTLE_ACTION_SLOT_PROCESSED = 0,
    BATTLE_ACTION_SLOT_DEFERRED = 1,
    BATTLE_REFLECTED_ACTION_INDEX = 1
};

static void QueueFirstBattleAiReflectedSpell(s32 actorSlotIndex);
static s32 CanBattlePartyMemberReactOrEscape(s32 partySlotIndex);
static s32 CanBattleEnemyRunCounterScript(s32 enemySlotIndex);
static u8 IsBattleDeathScriptAtQueueFront(void);
static s32 GetBattleEscapeModifierForEnemyFlag(s32 enemyFlagMask, s32 modifier);
static s32 HasBattlePartyMemberAbleToEscape(void);
static void RollBattleEscapeAttempt(void);
static void PrepareBattleEndSequence(s32 messageIndex);
static void QueueBattleGameOverTimer(void);
static u8 ProcessBattleActionQueueSlot(s32 queueSlotIndex);
static u16 SelectRandomBattleReflectionTargetMask(s32 reflectorSlotIndex);
static void PrepareBattleReflectedMagicSubentry(s32 actorSlotIndex);
static void ApplyBattleGfCompatibilityModifiers(s32 partySlotIndex, u8 *compatibilityModifiers);
static void ReplaceQueuedBattleAction(BattleQueuedAction *queuedAction, s32 queueSlotIndex, s32 commandId, s32 abilityId, u16 targetMask);
static void ApplyQueuedBattleStatusOverride(BattleQueuedAction *queuedAction, s32 queueSlotIndex);
static s32 CanProcessQueuedBattleActor(s32 actorSlotIndex);
static void FinalizeBattleItemReservation(s32 actorSlotIndex);

s32 ApplyBattleAiActionTargetModifiers(s32 commandId, s32 abilityId, u16 targetMask) {
    if (commandId == BATTLE_COMMAND_MAGIC) {
        return (u16)(targetMask | BuildBattleActionTargetModifierFlags(g_kernel.magic[abilityId].targetInfo));
    }

    if (commandId == BATTLE_COMMAND_ITEM) {
        return (u16)(targetMask | BuildBattleActionTargetModifierFlags(g_kernel.battleItems[abilityId].targetInfo));
    }

    if ((g_kernel.enemyAttacks[abilityId].attackFlags & ATTACK_FLAG_TARGET_KO)) {
        return (u16)(targetMask | BATTLE_TARGET_FLAG_ALLOW_KO);
    }

    return targetMask;
}

static void QueueFirstBattleAiReflectedSpell(s32 actorSlotIndex) {
    u16 targetMask;
    BattleMagicReflection *reflection;

    if (g_battleSystem.pendingMagicReflectionCount == 0) {
        return;
    }

    reflection = &g_battleSystem.magicReflections[0];

    targetMask = BuildBattleActionTargetModifierFlags(g_kernel.magic[reflection->magicId].targetInfo);
    targetMask |= SelectRandomBattleReflectionTargetMask(reflection->reflectorSlotIndex);
    PrepareBattleAction(actorSlotIndex, BATTLE_COMMAND_TYPE_REFLECTED_MAGIC, reflection->magicId, 0, 0, targetMask, 0);
    ProcessBattleActionHitTargets(targetMask);
    DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);
    QueueBattleActionEffectAndMessage(g_battleSystem.actionEntryIndex - 1);
    g_battleSystem.entries[g_battleSystem.actionEntryIndex - 1].lastRelativeEntryIndex = 0;
    DispatchBattleActionTransition(BATTLE_TRANSITION_WAIT_FOR_ACTION);

    g_battleSystem.pendingMagicReflectionCount = 0;
    g_battleSystem.magicReflectionReadIndex = 0;
}

u8 PrepareBattleAiMagicTheft(s32 actorSlotIndex) {
    u8 targetPartySlotIndex;
    u8 selectedMagicId;

    WriteBattleMaskBitIndices((s16)g_battleSystem.entities[actorSlotIndex].actionTarget.targetMask, &targetPartySlotIndex);
    selectedMagicId = ResolveBattleRandomStockedMagic(targetPartySlotIndex, BATTLE_RANDOM_SELECTION_REQUEST);
    g_battleSystem.entities[actorSlotIndex].actionArguments.selectedMagicId = selectedMagicId;

    if (selectedMagicId == BATTLE_RANDOM_SELECTION_UNAVAILABLE) {
        return BATTLE_AI_INVALID_SLOT;
    }

    g_battleSystem.pendingInventoryChangeType = BATTLE_INVENTORY_CHANGE_REMOVE_MAGIC;
    g_battleSystem.pendingInventoryChangeId = g_battleSystem.entities[actorSlotIndex].actionArguments.selectedMagicId;
    return targetPartySlotIndex;
}

void QueueBattleAiMagicTheftQuantityMessage(s32 stolenSpellCount) {
    u8 quantityText[BATTLE_MESSAGE_NUMBER_TEXT_SIZE];

    if (stolenSpellCount == 1) {
        QueueBattleMessageCommand(
            CopyBattleMessageToRingBuffer(
                ComposeBattleMessageText(
                    ComposeBattleMessageText(
                        ComposeBattleMessageText(
                            getMenuString(BATTLE_MENU_TEXT_STOLEN_PREFIX),
                            *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                            FormatBattleMessageNumber(1, quantityText)
                        ),
                        *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                        getMagicNamePtr(g_battleSystem.pendingInventoryChangeId)
                    ),
                    BATTLE_TEXT_NO_SEPARATOR,
                    getMenuString(BATTLE_MENU_TEXT_MAGIC_SINGULAR_SUFFIX)
                )
            ),
            (g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP) + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
            BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
            BATTLE_QUEUE_PRIORITY_NORMAL,
            ICON_NOTICE
        );
    } else {
        QueueBattleMessageCommand(
            CopyBattleMessageToRingBuffer(
                ComposeBattleMessageText(
                    ComposeBattleMessageText(
                        ComposeBattleMessageText(
                            getMenuString(BATTLE_MENU_TEXT_STOLEN_PREFIX),
                            *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                            FormatBattleMessageNumber(stolenSpellCount, quantityText)
                        ),
                        *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                        getMagicNamePtr(g_battleSystem.pendingInventoryChangeId)
                    ),
                    BATTLE_TEXT_NO_SEPARATOR,
                    getMenuString(BATTLE_MENU_TEXT_MAGIC_PLURAL_SUFFIX)
                )
            ),
            (g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP) + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
            BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
            BATTLE_QUEUE_PRIORITY_NORMAL,
            ICON_NOTICE
        );
    }
}

void QueueBattleAiTakeAllMagicMessage(s32 targetPartySlotIndex) {
    u8 *targetAndActionText;
    u8 *targetAndSpellText;

    targetAndActionText = ComposeBattleMessageText(getBattleCharName(targetPartySlotIndex), BATTLE_TEXT_NO_SEPARATOR, getMenuString(BATTLE_MENU_TEXT_NAME_SUFFIX));
    targetAndSpellText = ComposeBattleMessageText(targetAndActionText, *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMagicNamePtr(g_battleSystem.pendingInventoryChangeId));

    QueueBattleMessageCommand(
        CopyBattleMessageToRingBuffer(
            ComposeBattleMessageText(
                targetAndSpellText,
                *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                getMenuString(BATTLE_MENU_TEXT_ALL_MAGIC_STOLEN)
            )
        ),
        (g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP) + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
        BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
        BATTLE_QUEUE_PRIORITY_NORMAL,
        ICON_NOTICE
    );
}

s32 QueueBattleFormationEnemySpawn(s32 formationSlotIndex, s32 entitySlotIndex) {
    BattleActionQueueCommandData commandData;


    SuspendBattleActionUpdatesAndEndChecks();
    if (entitySlotIndex == BATTLE_AI_AUTO_SPAWN_SLOT) {
        entitySlotIndex = FindFreeBattleEnemyEntitySlot();
    }
    
    ClearBattleEntitySlot(entitySlotIndex);
    QueueBattleEnemyModelLoad(entitySlotIndex, formationSlotIndex);
    g_battleSystem.pendingEnemySpawnEntitySlotIndex = entitySlotIndex;
    g_battleSystem.pendingEnemySpawnFormationSlotIndex = formationSlotIndex;
    commandData.entitySlotCallback = FinishBattleFormationEnemySpawn;
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    return entitySlotIndex;
}

s16 ReadBattleAiScriptSignedHalfword(const u8 *scriptCursor) {
    return scriptCursor[0] + (scriptCursor[1] << 8);
}

typedef struct {
    u8 operands[4];
    u8 unk04[20];
    u16 relativeOffset;
    u16 unk1A[2];
    u16 conditionValue;
} BattleAiScriptOperands;


void ExecuteBattleEnemyAiScript(s32 actorSlotIndex, u8 *scriptCursor, u8 *messageData, u16 *messageOffsets) {
    BattleActionQueueCommandData activationCommandData;
    u8 animationSequenceId = 0;
    u8 commandId = 0;
    u32 targetMask = 0;
    u16 abilityId = 0;
    u8 overlayId = 0;
    s32 actorIndex = actorSlotIndex;
    BattleAiScriptOperands scriptOperands;
    BattleEntityData *entityData;
    s32 levelTier = g_battleItemAndEnemyTable.enemyEntries[actorSlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier;
    BattleEntity *entity;
    u32 actionIndex;
    u32 targetBit;
    u32 variableOperand;
    s32 conditionOperand;
    u8 opcode;

    entityData = *g_battleSystem.entities[actorSlotIndex].entityData;

    if (g_battleSystem.aiScriptType == BATTLE_AI_SCRIPT_TURN &&
        (g_battleSystem.entities[actorSlotIndex].status &
         BATTLE_STATUS_BERSERK)) {

        targetMask = SelectRandomBattlePartyTargetMask();
        scriptOperands.operands[0] = 0;
        scriptCursor = g_battleBerserkScriptEnd;

        goto select_indexed_action;
    }

    while ((opcode = *scriptCursor++) != BATTLE_AI_END) {
        switch (opcode) {
        case BATTLE_AI_FILL_ATB:
            entity = ResolveBattleAiEntityReference(
                BATTLE_AI_TARGET_SELF,
                actorSlotIndex
            );

            entity->curAtb = entity->maxAtb;
            break;

        case BATTLE_AI_DELAY_30_FRAMES:
            scriptOperands.operands[0] = *scriptCursor++;
            QueueBattleActionDelay(scriptOperands.operands[0] * 30);
            break;

        case BATTLE_AI_DELAY_15_FRAMES:
            scriptOperands.operands[0] = *scriptCursor++;
            QueueBattleActionDelay(scriptOperands.operands[0] * 15);
            break;

        case BATTLE_AI_LOAD_MONSTER:
            scriptOperands.operands[1] = *scriptCursor++;

            QueueBattleFormationEnemySpawn(
                scriptOperands.operands[1],
                BATTLE_AI_AUTO_SPAWN_SLOT
            );

            QueueBattleActionCallback(ResumeBattleActionUpdatesAndEndChecks);
            break;

        case BATTLE_AI_SPAWN_MONSTER_IN_SLOT:
            scriptOperands.operands[1] = *scriptCursor++;
            scriptOperands.operands[2] = *scriptCursor++;

            scriptOperands.operands[0] = QueueBattleFormationEnemySpawn(
                scriptOperands.operands[1], scriptOperands.operands[2]
            );
            goto activate_spawned_monster;

        case BATTLE_AI_SPAWN_MONSTER:
            scriptOperands.operands[1] = *scriptCursor++;

            scriptOperands.operands[0] = QueueBattleFormationEnemySpawn(
                scriptOperands.operands[1], BATTLE_AI_AUTO_SPAWN_SLOT
            );

activate_spawned_monster:
            activationCommandData.entitySlotCallback = ActivateBattleAiEnemyEntity;
            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION,
                BATTLE_QUEUE_IMMEDIATE,
                activationCommandData.rawData
            )->entity.slotIndex = scriptOperands.operands[0];

            QueueBattleActionCallback(ResumeBattleActionUpdatesAndEndChecks);
            DispatchBattleActionTransition(BATTLE_TRANSITION_WAIT_FOR_ACTION);
            break;

        case BATTLE_AI_ACTIVATE_ENTITY_WITH_EFFECT:
            scriptOperands.operands[0] =
                *scriptCursor++ + BATTLE_PARTY_SLOT_COUNT;

            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION,
                BATTLE_QUEUE_IMMEDIATE,
                0
            );
            commandId = BATTLE_COMMAND_NONE;
            abilityId = BATTLE_INTERNAL_ACTION_PLAY_ACTIVATION_EFFECT;

            targetBit = 1;
            g_battleSystem.preserveActionTargetMask = targetBit;
            overlayId = *scriptCursor++;
            targetMask = targetBit << scriptOperands.operands[0];

            PrepareBattleAction(
                actorIndex,
                BATTLE_COMMAND_NONE,
                BATTLE_INTERNAL_ACTION_PLAY_ACTIVATION_EFFECT,
                0,
                overlayId,
                (u16)targetMask,
                0
            );

            ProcessBattleActionHitTargets(targetMask);

            DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

            animationSequenceId = commandId;

            QueueBattleActionEffectAndMessage(
                g_battleSystem.actionEntryIndex - 1
            );

            g_battleSystem.entries[
                g_battleSystem.actionEntryIndex - 1
            ].lastRelativeEntryIndex = 0;

            activationCommandData.entitySlotCallback = ActivateBattleAiEnemyEntity;
            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION,
                BATTLE_QUEUE_IMMEDIATE,
                activationCommandData.rawData
            )->entity.slotIndex = scriptOperands.operands[0];

            DispatchBattleActionTransition(BATTLE_TRANSITION_WAIT_FOR_ACTION);
            break;

        case BATTLE_AI_PREPARE_TAKE_ALL_MAGIC:
            scriptOperands.operands[0] = PrepareBattleAiMagicTheft(actorSlotIndex);

            if (scriptOperands.operands[0] != BATTLE_AI_INVALID_SLOT) {
                g_battleSystem.pendingInventoryChangeQuantity =
                    GetBattlePartyMagicStock(
                        scriptOperands.operands[0],
                        g_battleSystem.entities[
                            actorSlotIndex
                        ].actionArguments.selectedMagicId
                    );

                QueueBattleAiTakeAllMagicMessage(scriptOperands.operands[0]);
            }

            break;

        case BATTLE_AI_PREPARE_TAKE_ONE_MAGIC:
            scriptOperands.operands[0] = PrepareBattleAiMagicTheft(actorSlotIndex);

            if (scriptOperands.operands[0] != BATTLE_AI_INVALID_SLOT) {
                g_battleSystem.pendingInventoryChangeQuantity = 1;
                QueueBattleAiMagicTheftQuantityMessage(1);
            }

            break;

        case BATTLE_AI_QUEUE_MESSAGE:
            scriptOperands.operands[0] = *scriptCursor++;

            QueueBattleDialogueTask(
                ResolveBattleAiMessage(
                    messageOffsets[scriptOperands.operands[0]],
                    messageData
                )
            );

            break;

        case BATTLE_AI_QUEUE_DELAYED_MESSAGE:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            QueueDelayedBattleDialogueTask(
                ResolveBattleAiMessage(
                    messageOffsets[scriptOperands.operands[0]],
                    messageData
                ),
                scriptOperands.operands[1]
            );

            break;

        case BATTLE_AI_SHOW_ACTION_MESSAGE:
            scriptOperands.operands[0] = *scriptCursor++;

            QueueBattleMessageCommand(
                CopyBattleDialogueToRingBuffer(
                    ResolveBattleAiMessage(
                        messageOffsets[scriptOperands.operands[0]],
                        messageData
                    )
                ),
                g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
                BATTLE_MESSAGE_PRIORITY_ACTION,
                BATTLE_QUEUE_PRIORITY_NORMAL,
                ICON_NONE
            );

            break;

        case BATTLE_AI_SHOW_MESSAGE:
            scriptOperands.operands[0] = *scriptCursor++;

            QueueBattleMessageCommand(
                CopyBattleDialogueToRingBuffer(
                    ResolveBattleAiMessage(
                        messageOffsets[scriptOperands.operands[0]],
                        messageData
                    )
                ),
                30,
                BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
                BATTLE_QUEUE_PRIORITY_NORMAL,
                ICON_NONE
            );

            break;

        case BATTLE_AI_SET_MONSTER_NAME:
            scriptOperands.operands[0] = *scriptCursor++;

            if (scriptOperands.operands[0] == BATTLE_AI_CLEAR_NAME) {
                g_battleItemAndEnemyTable.enemyEntries[
                    actorSlotIndex - BATTLE_PARTY_SLOT_COUNT
                ].name[0] = 0;
            } else {
                memcopy(
                    ResolveBattleAiMessage(
                        messageOffsets[scriptOperands.operands[0]],
                        messageData
                    ),
                    g_battleItemAndEnemyTable.enemyEntries[actorSlotIndex - BATTLE_PARTY_SLOT_COUNT].name,
                    BATTLE_MONSTER_NAME_LENGTH
                );
            }

            break;

        case BATTLE_AI_SET_LOCAL_VARIABLE:
            entity = ResolveBattleAiEntityReference(
                BATTLE_AI_TARGET_SELF,
                actorSlotIndex
            );

            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor;
            variableOperand = scriptOperands.operands[1];
            scriptCursor++;
            if (variableOperand == BATTLE_AI_TARGET_LAST_ATTACKER) {
                scriptOperands.operands[1] =
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].lastAttackerSlotIndex;
            }

            entity->localAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_LOCAL_VARIABLE_BASE
            ] = scriptOperands.operands[1];

            break;

        case BATTLE_AI_SET_BATTLE_VARIABLE:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            g_battleSystem.sharedAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_BATTLE_VARIABLE_BASE
            ] = scriptOperands.operands[1];

            break;

        case BATTLE_AI_SET_SAVE_VARIABLE:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            g_gameState.mainData.battleAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_SAVE_VARIABLE_BASE
            ] = scriptOperands.operands[1];

            break;

        case BATTLE_AI_ADD_LOCAL_VARIABLE:
            entity = ResolveBattleAiEntityReference(
                BATTLE_AI_TARGET_SELF,
                actorSlotIndex
            );

            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor;
            variableOperand = scriptOperands.operands[1];
            scriptCursor++;
            if (variableOperand == BATTLE_AI_TARGET_LAST_ATTACKER) {
                scriptOperands.operands[1] =
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].lastAttackerSlotIndex;
            }

            entity->localAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_LOCAL_VARIABLE_BASE
            ] += scriptOperands.operands[1];

            break;

        case BATTLE_AI_ADD_BATTLE_VARIABLE:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            g_battleSystem.sharedAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_BATTLE_VARIABLE_BASE
            ] += scriptOperands.operands[1];

            break;

        case BATTLE_AI_ADD_SAVE_VARIABLE:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            g_gameState.mainData.battleAiVariables[
                scriptOperands.operands[0] - BATTLE_AI_SAVE_VARIABLE_BASE
            ] += scriptOperands.operands[1];

            break;

        case BATTLE_AI_SET_ELEMENTAL_DEFENSE:
            scriptOperands.operands[0] = *scriptCursor++;

            scriptOperands.relativeOffset = ReadBattleAiScriptSignedHalfword(scriptCursor);
            scriptCursor = &scriptCursor[2];

            g_battleSystem.entities[
                actorSlotIndex
            ].elementalDefense[scriptOperands.operands[0]] = scriptOperands.relativeOffset;

            break;

        case BATTLE_AI_IF:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;
            scriptOperands.operands[2] = *scriptCursor++;

            scriptOperands.conditionValue = ReadBattleAiScriptSignedHalfword(scriptCursor);
            scriptCursor = &scriptCursor[2];

            scriptOperands.relativeOffset = ReadBattleAiScriptSignedHalfword(scriptCursor);
            scriptCursor = &scriptCursor[2];

            switch (scriptOperands.operands[0]) {
            case BATTLE_AI_CONDITION_LAST_ACTION:
                switch (scriptOperands.operands[1]) {
                case BATTLE_AI_LAST_ACTION_DAMAGE_TYPE:
                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[actorSlotIndex].lastAttackDamageType,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;

                case BATTLE_AI_LAST_ACTION_ATTACKER_MODEL_ID:
                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[ actorSlotIndex ].lastAttackerComFileId,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;

                case BATTLE_AI_LAST_ACTION_COMMAND_ID:
                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[ actorSlotIndex ].lastAttackCommandId,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;

                case BATTLE_AI_LAST_ACTION_ABILITY_ID:
                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[ actorSlotIndex ].lastAttackAbilityId,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;

                case BATTLE_AI_LAST_ACTION_ELEMENT_MASK:
                    if (!TestBattleAiBitFlag(
                            g_battleSystem.entities[
                                actorSlotIndex
                            ].lastAttackElementMask,
                            scriptOperands.operands[2],
                            scriptOperands.conditionValue)) {

                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }

                    break;

                case BATTLE_AI_TARGET_LAST_ATTACKER:
                    conditionOperand = scriptOperands.conditionValue;
                    if (conditionOperand == BATTLE_AI_TARGET_SELF) {

                        scriptOperands.conditionValue = actorSlotIndex;
                    } else {
                        scriptOperands.conditionValue =
                            FindBattleEntitySlotByComFileId(conditionOperand);
                    }

                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[ actorSlotIndex ].lastAttackerSlotIndex,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;

                case BATTLE_AI_LAST_ACTION_ACTOR_TURN_COUNT:
                    if (!CompareBattleAiValues(
                        g_battleSystem.entities[actorSlotIndex].aiTurnCount,
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue
                    )) {
                        scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                    }
                    break;
                }

                break;

            case BATTLE_AI_CONDITION_RANDOM:
                scriptOperands.operands[1] =
                    GetBattleRandomBelow(scriptOperands.operands[1]);

                if (!CompareBattleAiValues(

                    scriptOperands.operands[1],

                    scriptOperands.operands[2],

                    scriptOperands.conditionValue

                )) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];

                }

                break;

            case BATTLE_AI_CONDITION_ENCOUNTER:
                if (!CompareBattleAiValues(
                    g_battleConfig.battleSceneId,
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_CONDITION_HP:
                if (!TestBattleAiEntityHp(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue,
                        ResolveBattleAiEntityReference(
                            scriptOperands.operands[1],
                            actorSlotIndex
                        ))) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_GROUP_HP:
                if (!TestBattleAiGroupCondition(
                        scriptOperands.operands[1],
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue,
                        0)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_STATUS:
                if (!TestBattleAiEntityStatus(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue,
                        ResolveBattleAiEntityReference(
                            scriptOperands.operands[1],
                            actorSlotIndex
                        ))) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_GROUP_STATUS:
                if (!TestBattleAiGroupCondition(
                        scriptOperands.operands[1],
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue,
                        1)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_ALIVE_COUNT:
                if (!CompareBattleAiValues(
                    CountLivingBattleAiTargets(scriptOperands.operands[1]),
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_CONDITION_LEVEL:
                if (!CompareBattleAiValues(
                    ResolveBattleAiEntityReference( scriptOperands.operands[1], actorSlotIndex )->level,
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_CONDITION_LEVEL_TIER:
                if (!CompareBattleAiValues(
                    levelTier,
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_CONDITION_ENTITY_EXISTS:
                if (!TestBattleAiEntityExists(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_ENTITY_ALIVE:
                if (!TestBattleAiEntityAlive(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_PARTY_MEMBER_ALIVE_BY_GENDER:
                if (!TestBattleAiLivingPartyMemberByGender(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_SLOT_ALIVE:
                if (!TestBattleAiSlotAlive(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_DRAW_GF:
                if (!TestBattleAiDrawListHasGf(
                        scriptOperands.operands[2],
                        actorSlotIndex)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_PARTY_FLAG:
                if (!TestBattleAiPartyLockFlag(
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_COUNTDOWN:
                if (!TestBattleAiCountdownTimer(scriptOperands.operands[2])) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_CONDITION_ALL_LIVING_PARTY_STATUS:
                if (!TestAllLivingBattlePartyMembersHaveStatus(scriptOperands.conditionValue)) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;

            case BATTLE_AI_LOCAL_VARIABLE_BASE ...
                 BATTLE_AI_LOCAL_VARIABLE_BASE +
                 BATTLE_AI_VARIABLE_COUNT - 1:

                if (!CompareBattleAiValues(
                    ResolveBattleAiEntityReference(
                        scriptOperands.operands[1], actorSlotIndex
                    )->localAiVariables[
                        scriptOperands.operands[0] - BATTLE_AI_LOCAL_VARIABLE_BASE
                    ],
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_BATTLE_VARIABLE_BASE ...
                 BATTLE_AI_BATTLE_VARIABLE_BASE +
                 BATTLE_AI_VARIABLE_COUNT - 1:

                if (!CompareBattleAiValues(
                    g_battleSystem.sharedAiVariables[ scriptOperands.operands[0] - BATTLE_AI_BATTLE_VARIABLE_BASE ],
                    scriptOperands.operands[2],
                    scriptOperands.conditionValue
                )) {
                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }
                break;

            case BATTLE_AI_SAVE_VARIABLE_BASE ...
    BATTLE_AI_SAVE_VARIABLE_BASE +
                 BATTLE_AI_VARIABLE_COUNT - 1:

                if (!CompareBattleAiValues(
                    g_gameState.mainData.battleAiVariables[
                        scriptOperands.operands[0] -
    BATTLE_AI_SAVE_VARIABLE_BASE
                    ],
                        scriptOperands.operands[2],
                        scriptOperands.conditionValue)) {

                    scriptCursor = &scriptCursor[scriptOperands.relativeOffset];
                }

                break;
            }

            break;

        case BATTLE_AI_JUMP:
            scriptOperands.relativeOffset =
                ReadBattleAiScriptSignedHalfword(scriptCursor);

            scriptCursor = &scriptCursor[2];

            if (scriptOperands.relativeOffset & 0x8000) {
                scriptCursor =
                    &scriptCursor[(s32)(scriptOperands.relativeOffset | 0xFFFF0000)];

                break;
            }

skip_script_bytes:
            scriptCursor =
                &scriptCursor[scriptOperands.relativeOffset];

            break;

        case BATTLE_AI_EXECUTE_INDEXED_ACTION:
            scriptOperands.operands[0] = *scriptCursor++;

select_indexed_action:
            actionIndex = scriptOperands.operands[0];
            goto select_action;

        case BATTLE_AI_UNUSED_0D:
            scriptOperands.operands[0] = *scriptCursor++;
            break;

        case BATTLE_AI_SELECT_RANDOM_ACTION:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;
            scriptOperands.operands[2] = *scriptCursor++;

            scriptOperands.operands[3] = GetBattleRandomBelow(3);

            scriptOperands.relativeOffset = scriptOperands.operands[scriptOperands.operands[3]];

            if (scriptOperands.relativeOffset == BATTLE_AI_RANDOM_ACTION_NONE) {
                break;
            }

            actionIndex = scriptOperands.relativeOffset;
select_action:
            commandId = entityData->actionSets[levelTier].actions[actionIndex].commandId;
            abilityId = entityData->actionSets[levelTier].actions[actionIndex].abilityId;
            animationSequenceId = entityData->actionSets[levelTier].actions[actionIndex].animationSequenceId;

            goto execute_action;

        case BATTLE_AI_RESTORE_HP:
            RestoreBattleAiActorHp(actorSlotIndex);
            break;

        case BATTLE_AI_SET_ESCAPE_DISABLED:
            if (*scriptCursor++ == 1) {
                g_battleConfig.battleFlags |=
                    BATTLE_CONFIG_FLAG_ESCAPE_DISABLED;
            } else {
                g_battleConfig.battleFlags &=
                    ~BATTLE_CONFIG_FLAG_ESCAPE_DISABLED;
            }

            break;

        case BATTLE_AI_SET_STATUS:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            if (scriptOperands.operands[0] <
                BATTLE_PERSISTENT_STATUS_BIT_COUNT) {

                if (scriptOperands.operands[1] == 1) {
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].status |= 1U << scriptOperands.operands[0];
                } else {
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].status &= ~(1U << scriptOperands.operands[0]);
                }
            } else {
                if (scriptOperands.operands[1] == 1) {
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].flags |=
                        1U << (
                            scriptOperands.operands[0] -
                            BATTLE_PERSISTENT_STATUS_BIT_COUNT
                        );
                } else {
                    g_battleSystem.entities[
                        actorSlotIndex
                    ].flags &=
                        ~(1U << (
                            scriptOperands.operands[0] -
                            BATTLE_PERSISTENT_STATUS_BIT_COUNT
                        ));
                }
            }

            break;

        case BATTLE_AI_SET_STAT_MULTIPLIER:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;

            g_battleItemAndEnemyTable.enemyEntries[
                actorSlotIndex - BATTLE_PARTY_SLOT_COUNT
            ].enemyStatMultipliers[scriptOperands.operands[0]] = scriptOperands.operands[1];

            RecalculateBattleEnemyStats(actorSlotIndex);
            break;

        case BATTLE_AI_SET_ACTION_PARAMETER:
            g_battleCommandBuffer.hitAnimationId = *scriptCursor++;
            break;

        case BATTLE_AI_SELECT_ANIMATION:
            animationSequenceId = *scriptCursor++;
            break;

        case BATTLE_AI_SKIP_BYTE_19:
            scriptCursor++;
            break;

        case BATTLE_AI_EXECUTE_SCRIPTED_SEQUENCE:
            commandId =
                BATTLE_COMMAND_TYPE_MONSTER_SCRIPTED_SEQUENCE;

            abilityId = 1;
            overlayId = *scriptCursor++;

            goto execute_action;

        case BATTLE_AI_SELECT_MAGIC:
            commandId = BATTLE_COMMAND_MAGIC;
            goto select_ability_id;

        case BATTLE_AI_SELECT_ENEMY_ATTACK:
            commandId = BATTLE_COMMAND_ENEMY_ATTACK;
select_ability_id:
            abilityId = *scriptCursor++;
            break;

        case BATTLE_AI_CAST_SELECTED_MAGIC:
            commandId = BATTLE_COMMAND_MAGIC;

            abilityId =
                g_battleSystem.entities[
                    actorSlotIndex
                ].actionArguments.selectedMagicId;

            animationSequenceId = 11;

            targetMask = ResolveBattleMagicTargetMaskFromEnemyPerspective(abilityId);

            goto execute_action;

        case BATTLE_AI_SELECT_FILTERED_TARGET:
            scriptOperands.operands[0] = *scriptCursor++;
            scriptOperands.operands[1] = *scriptCursor++;
            scriptOperands.operands[2] = *scriptCursor++;
            scriptOperands.operands[3] = *scriptCursor++;

            targetMask = ResolveBattleAiFilteredTargetMask(
                scriptOperands.operands[0],
                scriptOperands.operands[1],
                scriptOperands.operands[2],
                scriptOperands.operands[3]
            );

            break;

        case BATTLE_AI_SELECT_SLOT:
            targetMask =
                1U << (
                    *scriptCursor++
                );

            break;

        case BATTLE_AI_SELECT_TARGET:
            scriptOperands.operands[0] = *scriptCursor++;

            switch (scriptOperands.operands[0]) {
            case BATTLE_AI_TARGET_SELF:
                targetMask =
                    GetBattleEntitySlotMask(actorSlotIndex);

                break;

            case BATTLE_AI_TARGET_RANDOM_PARTY:
                targetMask = SelectRandomBattlePartyTargetMask();
                break;

            case BATTLE_AI_TARGET_RANDOM_MONSTER:
                targetMask = SelectRandomBattleEnemyTargetMask();
                break;

            case BATTLE_AI_TARGET_LAST_ATTACKER:
                targetMask =
                    GetBattleLastAttackerTargetMask(actorSlotIndex);

                break;

            case BATTLE_AI_TARGET_ALL_PARTY:
                targetMask = GetAllBattlePartyTargetMask();
                break;

            case BATTLE_AI_TARGET_ALL_MONSTERS:
                targetMask = GetAllBattleEnemyTargetMask();
                break;

            case BATTLE_AI_TARGET_ALL_ENTITIES:
                targetMask = GetAllBattleEntityTargetMask();
                break;

            case BATTLE_AI_TARGET_OTHER_MONSTER:
                targetMask =
                    SelectOtherBattleEnemyTargetMask(actorSlotIndex);

                break;

            case BATTLE_AI_TARGET_ALL_PARTY_SPECIAL:
                targetMask =
                    GetAllBattlePartyTargetMask() | BATTLE_TARGET_FLAG_RANDOM;

                break;

            case BATTLE_AI_TARGET_LAST_SPAWNED:
                targetMask =
                    1U << (
                        g_battleSystem.pendingEnemySpawnEntitySlotIndex
                    );

                break;

            case BATTLE_AI_LOCAL_VARIABLE_BASE ...
                 BATTLE_AI_LOCAL_VARIABLE_BASE +
                 BATTLE_AI_VARIABLE_COUNT - 1:

                targetMask =
                    1U << (
                        ResolveBattleAiEntityReference(
                            BATTLE_AI_TARGET_SELF,
                            actorSlotIndex
                        )->localAiVariables[
                            scriptOperands.operands[0] -
                            BATTLE_AI_LOCAL_VARIABLE_BASE
                        ]
                    );

                break;

            default:
                targetMask =
                    1U << (
                        FindBattleEntitySlotByComFileId(scriptOperands.operands[0])
                    );

                break;
            }

            break;

        case BATTLE_AI_REMOVE_ENTITY_MODEL:
            scriptOperands.operands[1] = *scriptCursor++;

            if (scriptOperands.operands[1] == BATTLE_AI_TARGET_SELF) {
                scriptOperands.operands[0] = actorSlotIndex;
            } else {
                scriptOperands.operands[0] =
                    scriptOperands.operands[1] + BATTLE_PARTY_SLOT_COUNT;
            }

            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_REMOVE_ENTITY,
                BATTLE_QUEUE_IMMEDIATE,
                0
            )->entity.slotIndex = scriptOperands.operands[0];

            ResetBattleEntityAtbAndQueuedActions(actorSlotIndex);
            break;

        case BATTLE_AI_KO_SELF:
            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_RESET_ENTITY_MODEL,
                BATTLE_QUEUE_IMMEDIATE,
                0
            )->entity.slotIndex = actorSlotIndex;

            g_battleSystem.entities[
                actorSlotIndex
            ].status |= BATTLE_STATUS_KO;

            ResetBattleEntityAtbAndQueuedActions(actorSlotIndex);
            break;

        case BATTLE_AI_DEACTIVATE_SELF:
            ResetBattleEntityAtbAndQueuedActions(actorSlotIndex);
            DeactivateBattleEntity(actorSlotIndex);
            break;

        case BATTLE_AI_ENABLE_SELF_TARGETING:
            g_battleSystem.entities[
                actorSlotIndex
            ].controlFlags &=
                ~BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;

            QueueBattleActionCallback(RefreshBattleTargetMasksIncludingKo);
            break;

        case BATTLE_AI_DISABLE_SELF_TARGETING:
            g_battleSystem.entities[
                actorSlotIndex
            ].controlFlags |=
                BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;

            QueueBattleActionCallback(RefreshBattleTargetMasksIncludingKo);
            break;

        case BATTLE_AI_OBTAIN_GF:
            scriptOperands.operands[1] = *scriptCursor++;

            setGfExists(scriptOperands.operands[1]);

            g_battleConfig.obtainedGf[
                g_battleSystem.obtainedGfCount++
            ] = scriptOperands.operands[1];

            break;

        case BATTLE_AI_PRESERVE_TARGET_MASK:
            g_battleSystem.preserveActionTargetMask = 1;
            break;

        case BATTLE_AI_WAIT_FOR_EFFECTS:
            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION,
                BATTLE_QUEUE_IMMEDIATE,
                0
            );

            break;

        case BATTLE_AI_ACTIVATE_ENTITY:
            scriptOperands.operands[0] = *scriptCursor++;

            if (scriptOperands.operands[0] ==
                BATTLE_AI_TARGET_LAST_SPAWNED) {

                scriptOperands.operands[0] =
                    g_battleSystem.pendingEnemySpawnEntitySlotIndex;
            }

            activationCommandData.entitySlotCallback = ActivateBattleAiEnemyEntity;
            QueueBattleActionCommand(
                BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION,
                BATTLE_QUEUE_IMMEDIATE,
                activationCommandData.rawData
            )->entity.slotIndex = scriptOperands.operands[0];

            break;

        case BATTLE_AI_ENABLE_GILGAMESH:
            g_gameState.mainData.partyLockFlag |=
                BATTLE_PARTY_FLAG_GILGAMESH_ENABLED;

            g_gameState.mainData.partyLockFlag &=
                ~BATTLE_PARTY_FLAG_ODIN_ENABLED;

            break;

        case BATTLE_AI_ADD_CARD_REWARD:
            g_battleChars.cardRewardIds[
                g_battleSystem.cardRewardCount++
            ] = *scriptCursor++;

            break;

        case BATTLE_AI_ADD_ITEM_DROP:
            g_battleChars.itemDrops[
                g_battleSystem.itemDropCount
            ].itemId = *scriptCursor++;

            g_battleChars.itemDrops[
                g_battleSystem.itemDropCount++
            ].quantity = 1;

            break;

        case BATTLE_AI_REQUEST_GAME_OVER:
            g_battleSystem.aiGameOverRequested = 1;
            break;

        case BATTLE_AI_ENABLE_SLOT_TARGETING:
            scriptOperands.operands[0] = *scriptCursor++;

            g_battleSystem.entities[
                scriptOperands.operands[0]
            ].controlFlags &=
                ~BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;

            QueueBattleActionCallback(RefreshBattleTargetMasksIncludingKo);
            break;

        case BATTLE_AI_ADJUST_HP:
            scriptOperands.relativeOffset =
                ReadBattleAiScriptSignedHalfword(scriptCursor);

            scriptCursor = &scriptCursor[2];

            AdjustBattleAiActorHp(
                actorSlotIndex,
                (s16)scriptOperands.relativeOffset
            );

            break;

        case BATTLE_AI_SET_FIELD_FLAG:
            SetTutorialUnlockFlag(0x7F);
            break;

        case BATTLE_AI_EXECUTE_ACTION:
execute_action:
            if ((u16)abilityId != 0) {
                g_battleSystem.entities[
                    actorSlotIndex
                ].actionTarget.targetMask = targetMask;

                targetMask = ApplyBattleAiActionTargetModifiers(
                    (u8)commandId,
                    (u16)abilityId,
                    targetMask
                );

                PrepareBattleAction(
                    actorIndex,
                    commandId,
                    abilityId,
                    0,
                    overlayId,
                    (u16)targetMask,
                    animationSequenceId
                );

                ProcessBattleActionHitTargets(targetMask);

                if (g_battleSystem.header.noValidActionTargets != 0) {
                    return;
                }

                DispatchBattleActionTransition(
                    BATTLE_TRANSITION_PREPARE_ACTION
                );

                QueueBattleActionEffectAndMessage(
                    g_battleSystem.actionEntryIndex - 1
                );

                g_battleSystem.entries[
                    g_battleSystem.actionEntryIndex - 1
                ].lastRelativeEntryIndex = 0;

                QueueFirstBattleAiReflectedSpell(actorIndex);

                DispatchBattleActionTransition(
                    BATTLE_TRANSITION_WAIT_FOR_ACTION
                );

                QueueBattleEnemyReturnDamage(actorSlotIndex);
            }

            break;

        default:
            break;
        }
    }
}

static s32 CanBattlePartyMemberReactOrEscape(s32 partySlotIndex) {
    s32 persistentStatus = g_battleSystem.entities[partySlotIndex].status;
    s32 battleStatus = g_battleSystem.entities[partySlotIndex].flags;

    if ((persistentStatus & (STATUS_KO | STATUS_PETRIFY)) ||
        (battleStatus & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP | BATTLE_STATUS_CONFUSE))) {
        return 0;
    }

    if (g_battleSystem.entities[partySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING) {
        return 0;
    }

    return 1;
}

static s32 CanBattleEnemyRunCounterScript(s32 enemySlotIndex) {
    s32 persistentStatus = g_battleSystem.entities[enemySlotIndex].status;
    s32 battleStatus = g_battleSystem.entities[enemySlotIndex].flags;

    if ((persistentStatus & (STATUS_KO | STATUS_PETRIFY | BATTLE_STATUS_BERSERK)) ||
        (battleStatus & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP))) {
        return 0;
    }

    if (g_battleSystem.entities[enemySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING) {
        return 0;
    }

    return 1;
}

void DispatchBattleEntityAiScriptEvent(s32 actorSlotIndex, s32 aiScriptType) {
    BattleEnemyAiSection *aiSection;
    BattleEnemyAiScriptTable *scriptTable;
    u8 *eventData;
    u8 *messageData;
    u16 *messageOffsets;
    u8 automaticAbilityId;
    u16 targetMask;

    g_battleSystem.aiScriptType = aiScriptType;

    if (!(g_battleSystem.entities[actorSlotIndex].controlFlags &
          CTRL_ACTIVE)) {
        return;
    }

    if (actorSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        aiSection =
            *g_battleSystem.entities[actorSlotIndex].enemyAiSection;

        messageData = GET_OFFSET(u8, aiSection, aiSection->messageDataOffset);

        scriptTable = GET_OFFSET(BattleEnemyAiScriptTable, aiSection, aiSection->scriptTableOffset);

        messageOffsets = GET_OFFSET(u16, aiSection, aiSection->messageOffsetsOffset);

        eventData = (u8 *)scriptTable;
    }

    switch (aiScriptType) {
    case BATTLE_AI_SCRIPT_INITIALIZATION:
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        eventData = &eventData[scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_INITIALIZATION]];
        ExecuteBattleEnemyAiScript(
            actorSlotIndex,
            eventData,
            messageData,
            messageOffsets
        );

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_SCRIPT_TURN:
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        g_battleSystem.entities[actorSlotIndex].aiTurnCount++;

        eventData = &eventData[scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_TURN]];
        ExecuteBattleEnemyAiScript(
            actorSlotIndex,
            eventData,
            messageData,
            messageOffsets
        );

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_TURN);
        break;

    case BATTLE_AI_SCRIPT_COUNTER:
        if (g_battleSystem.entities[actorSlotIndex].status &
            STATUS_KO) {
            break;
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        if (actorSlotIndex < BATTLE_PARTY_SLOT_COUNT) {

            if (g_battleSystem.entities[actorSlotIndex].lastAttackerSlotIndex >=
                    BATTLE_PARTY_SLOT_COUNT &&
                (g_battleChars.chars[actorSlotIndex].characterAbilities &
                 CHAR_ABILITY_COUNTER) &&
                CanBattlePartyMemberReactOrEscape(actorSlotIndex) &&
                g_battleSystem.entities[actorSlotIndex].lastAttackDamageType == BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL) {

                PrepareAndResolveImmediateBattleAction(
                    actorSlotIndex,
                    BATTLE_COMMAND_ATTACK,
                    0,
                    (u16)GetBattleLastAttackerTargetMask(actorSlotIndex)
                );
            }

            if (g_battleSystem.entities[actorSlotIndex].lastAttackerSlotIndex >=
                    BATTLE_PARTY_SLOT_COUNT &&
                g_battleSystem.entities[actorSlotIndex].comFileId ==
                    CHAR_RINOA &&
                g_battleSystem.entities[actorSlotIndex].lastPrimaryResultWasNonDamaging == 0 &&
                CanBattlePartyMemberReactOrEscape(actorSlotIndex)) {

                TryQueueBattleAngeloReactionToDamage(actorSlotIndex);
            }

            if ((g_battleChars.chars[actorSlotIndex].characterAbilities &
                 CHAR_ABILITY_AUTO_POTION) &&
                g_battleSystem.entities[actorSlotIndex].lastAttackerSlotIndex != actorSlotIndex &&
                CanBattlePartyMemberReactOrEscape(actorSlotIndex) &&
                g_battleSystem.entities[actorSlotIndex].lastPrimaryResultWasNonDamaging == 0) {
                TryUseBattleAutoPotion(actorSlotIndex);
            }

        } else if (CanBattleEnemyRunCounterScript(actorSlotIndex)) {

            eventData = &eventData[scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_COUNTER]];
            ExecuteBattleEnemyAiScript(
                actorSlotIndex,
                eventData,
                messageData,
                messageOffsets
            );
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_SCRIPT_DEATH:
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        if (actorSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
            PrepareBattleAngeloAction(
                actorSlotIndex,
                BATTLE_ANGELO_ABILITY_REVERSE,
                (u16)GetBattleEntitySlotMask(actorSlotIndex) |
                    BATTLE_TARGET_FLAG_ALLOW_KO
            );

            g_battleSystem.battleEndCheckDeferred = 0;

        } else {
            eventData = &eventData[scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_DEATH]];
            ExecuteBattleEnemyAiScript(
                actorSlotIndex,
                eventData,
                messageData,
                messageOffsets
            );
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_SCRIPT_PRE_DEATH:
        eventData = &eventData[scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_PRE_DEATH]];
        ExecuteBattleEnemyAiScript(
            actorSlotIndex,
            eventData,
            messageData,
            messageOffsets
        );
        break;

    case BATTLE_AI_EVENT_DOOM_EXPIRED:
        if (g_battleSystem.entities[actorSlotIndex].status &
            STATUS_KO) {
            break;
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        PrepareAndResolveImmediateBattleAction(
            actorSlotIndex,
            BATTLE_COMMAND_TYPE_FORCED_KO,
            BATTLE_MAGIC_ID_DEATH,
            (u16)GetBattleEntitySlotMask(actorSlotIndex)
        );

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_EVENT_REGEN:
        if (g_battleSystem.entities[actorSlotIndex].status &
            STATUS_KO) {
            break;
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        PrepareAndResolveImmediateBattleAction(
            actorSlotIndex,
            BATTLE_COMMAND_NONE,
            BATTLE_INTERNAL_ACTION_REGEN,
            (u16)GetBattleEntitySlotMask(actorSlotIndex)
        );

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_EVENT_NON_JUNCTIONABLE_GF_ATTACK:
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        automaticAbilityId = g_battleSystem.automaticAbilityId;

        if (automaticAbilityId == BATTLE_NON_JUNCTIONABLE_GF_PHOENIX) {
            targetMask = ResolveBattleNonJunctionableGfAttackTargetMask(
                BATTLE_NON_JUNCTIONABLE_GF_PHOENIX
            );

            PrepareAndResolveImmediateBattleAction(
                actorSlotIndex,
                BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK,
                g_battleSystem.automaticAbilityId,
                targetMask
            );

            PrepareAndResolveImmediateBattleAction(
                actorSlotIndex,
                BATTLE_COMMAND_NONE,
                BATTLE_INTERNAL_ACTION_PHOENIX_REVIVE,
                GetAllBattlePartyTargetMask() | BATTLE_TARGET_FLAG_ALLOW_KO
            );

        } else {
            targetMask = ResolveBattleNonJunctionableGfAttackTargetMask(automaticAbilityId);

            PrepareAndResolveImmediateBattleAction(
                actorSlotIndex,
                BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK,
                g_battleSystem.automaticAbilityId,
                targetMask
            );
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;

    case BATTLE_AI_EVENT_ANGELO_ABILITY:
        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        PrepareAndResolveImmediateBattleAction(
            actorSlotIndex,
            BATTLE_COMMAND_TYPE_ANGELO,
            g_battleSystem.automaticAbilityId,
            g_battleSystem.automaticAbilityTargetMask
        );

        DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
        break;
    }
}

void MarkBattleEntityUntargetableAndKo(s32 entitySlotIndex) {
    g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;
    RefreshBattleTargetMasksIncludingKo();
    g_battleSystem.entities[entitySlotIndex].status |= BATTLE_STATUS_KO;
}

void DeactivateBattleEntity(s32 entitySlotIndex) {
    MarkBattleEntityUntargetableAndKo(entitySlotIndex);
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~CTRL_ACTIVE;
}

u8 *CopyBattleEnemyAiMessageToRingBuffer(s32 entitySlotIndex, s32 messageIndex) {
    BattleEnemyAiSection *enemyAiSection;
    u16 *messageOffsets;
    u8 *messageData;

    enemyAiSection = *g_battleSystem.entities[entitySlotIndex].enemyAiSection;
    messageOffsets = GET_OFFSET(u16, enemyAiSection, enemyAiSection->messageOffsetsOffset);
    messageData = GET_OFFSET(u8, enemyAiSection, enemyAiSection->messageDataOffset);
    return CopyBattleDialogueToRingBuffer(ResolveBattleAiMessage(messageOffsets[messageIndex], messageData));
}

static void ApplyBattleGfCompatibilityModifiers(s32 partySlotIndex, u8 *compatibilityModifiers) {
    s32 gfId;

    if (compatibilityModifiers != NULL && partySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        for (gfId = 0; gfId < GF_COUNT; gfId++) {
            if (g_gameState.gfs[gfId].exists & GF_EXISTS) {
                g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] =
                    g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] +
                    compatibilityModifiers[gfId] - BATTLE_GF_COMPATIBILITY_MODIFIER_NEUTRAL;

                if (g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] >
                    BATTLE_GF_COMPATIBILITY_MAX) {
                    g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] =
                        BATTLE_GF_COMPATIBILITY_MAX;
                }

                if (g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] <
                    BATTLE_GF_COMPATIBILITY_MIN) {
                    g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].gfCompatibility[gfId] =
                        BATTLE_GF_COMPATIBILITY_MIN;
                }
            }
        }
    }
}

static void ReplaceQueuedBattleAction(BattleQueuedAction *queuedAction, s32 queueSlotIndex, s32 commandId, s32 abilityId, u16 targetMask) {
    ReleaseBattleItemReservations(queuedAction->actorSlotIndex);
    if (commandId == BATTLE_COMMAND_ITEM) {
        g_battleSystem.entities[queuedAction->actorSlotIndex].actionArguments.reservedItemIds[0] = abilityId;
    }

    queuedAction->commandId = commandId;
    queuedAction->actionId.abilityId = abilityId;
    queuedAction->targetMasks[0] = targetMask;
    queuedAction->targetMasks[1] = 0;
    g_battleSystem.actionQueueEntries[g_battleSystem.activeActionTaskQueueIndex][queueSlotIndex][1].actorSlotIndex = BATTLE_INVALID_ENTITY_SLOT;
}

static void ApplyQueuedBattleStatusOverride(BattleQueuedAction *queuedAction, s32 queueSlotIndex) {
    s32 commandId;
    s32 abilityId;
    u16 targetMask;

    abilityId = 0;
    if ((g_battleSystem.processingReflectedMagic != 0) || (g_battleSystem.activeActionTaskQueueIndex == 0)) {
        return;
    }

    if (g_battleSystem.entities[queuedAction->actorSlotIndex].flags & BATTLE_STATUS_ANGEL_WING) {
        ChooseBattleAngelWingAction(queuedAction->actorSlotIndex, &commandId, &abilityId, &targetMask);
        ReplaceQueuedBattleAction(queuedAction, queueSlotIndex, commandId, abilityId, targetMask);
        return;
    }

    if (g_battleSystem.entities[queuedAction->actorSlotIndex].status & BATTLE_STATUS_BERSERK) {
        commandId = BATTLE_COMMAND_ATTACK;
        targetMask = (g_battleSystem.entities[queuedAction->actorSlotIndex].flags & BATTLE_STATUS_CONFUSE)
                         ? SelectRandomBattlePartyTargetMask()
                         : SelectRandomBattleEnemyTargetMask();
        ReplaceQueuedBattleAction(queuedAction, queueSlotIndex, commandId, abilityId, targetMask);
        return;
    }

    if (g_battleSystem.entities[queuedAction->actorSlotIndex].flags & BATTLE_STATUS_CONFUSE) {
        ChooseBattleConfusionAction(queuedAction->actorSlotIndex, &commandId, &abilityId, &targetMask);
        ReplaceQueuedBattleAction(queuedAction, queueSlotIndex, commandId, abilityId, targetMask);
        return;
    }
}

static s32 CanProcessQueuedBattleActor(s32 actorSlotIndex) {
    if (actorSlotIndex == BATTLE_INVALID_ENTITY_SLOT) {
        return 0;
    }

    if (g_battleSystem.activeActionTaskQueueIndex == 0) {
        return 1;
    }

    if ((g_battleSystem.entities[actorSlotIndex].status & STATUS_PETRIFY) ||
        (g_battleSystem.entities[actorSlotIndex].flags & BATTLE_STATUS_SLEEP) ||
        (g_battleSystem.entities[actorSlotIndex].flags & BATTLE_STATUS_STOP)) {
        return 0;
    }

    return 1;
}

void QueuePendingBattleActionMessage(void) {
    if (g_battleSystem.pendingActionMessage != NULL) {
        QueueBattleMessageCommand(
            g_battleSystem.pendingActionMessage,
            g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
            BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
            BATTLE_QUEUE_PRIORITY_NORMAL,
            ICON_NOTICE
        );
        g_battleSystem.pendingActionMessage = NULL;
    }
}

void ProcessNextBattleActionQueueSlot(void) {
    s32 queueIndex;
    s32 queueSlotIndex;

    g_battleSystem.renzokukenFinisherPending = 0;
    g_battleSystem.preserveActionTargetMask = 0;

    if (g_battleSystem.header.actionProcessingLocked != 0) {
        return;
    }

    for (queueIndex = 0; queueIndex < BATTLE_ACTION_TASK_QUEUE_COUNT; queueIndex++) {
        g_battleSystem.activeActionTaskQueueIndex = queueIndex;
        g_battleSystem.aiTriggerCount = 0;

        for (queueSlotIndex = 0; queueSlotIndex < BATTLE_ACTION_TASK_SLOT_COUNT; queueSlotIndex++) {
            if (g_battleSystem.actionQueueLinks[queueIndex][queueSlotIndex].fwd != BATTLE_ACTION_QUEUE_LINK_END) {
                continue;
            }

            while (1) {
                if (ProcessBattleActionQueueSlot(queueSlotIndex) == BATTLE_ACTION_SLOT_PROCESSED) {
                    ReleaseActiveBattleActionQueueSlot(queueSlotIndex);
                    return;
                }

                queueSlotIndex = g_battleSystem.actionQueueLinks[queueIndex][queueSlotIndex].bwd;
                if (queueSlotIndex == BATTLE_ACTION_QUEUE_LINK_END) {
                    goto nextQueue;
                }
            }
        }
        nextQueue:
    }
}

static u8 ProcessBattleActionQueueSlot(s32 queueSlotIndex) {
    s32 queueActionIndex;
    BattleQueuedAction *firstAction;

    g_battleSystem.activeQueueSlotIndex = queueSlotIndex;

    firstAction = &g_battleSystem.actionQueueEntries[g_battleSystem.activeActionTaskQueueIndex][queueSlotIndex][0];
    if (CanProcessQueuedBattleActor(firstAction->actorSlotIndex) != 0) {
        if (firstAction->commandId == BATTLE_COMMAND_TYPE_AI_SCRIPT_EVENT) {
            ExecuteQueuedBattleAction(queueSlotIndex, 0);
            return BATTLE_ACTION_SLOT_PROCESSED;
        }

        for (queueActionIndex = 0; queueActionIndex < BATTLE_ACTION_QUEUE_SUBENTRY_COUNT; queueActionIndex++) {
            if (ExecuteQueuedBattleAction(queueSlotIndex, queueActionIndex) != 0) {
                return BATTLE_ACTION_SLOT_PROCESSED;
            }

            ProcessPendingBattleDevourEffect(g_battleSystem.header.activeActorSlotIndex);
            TryQueueBattlePhoenixPinionRevival(g_battleSystem.header.activeActorSlotIndex);

            if (FindFirstUndefeatedBattlePartySlot() == BATTLE_INVALID_ENTITY_SLOT || FindFirstUndefeatedBattleEnemySlot() == BATTLE_INVALID_ENTITY_SLOT) {
                break;
            }
        }

        g_battleSystem.processingReflectedMagic = 0;
        TryQueueBattleKamikazeSelfEjection(g_battleSystem.header.activeActorSlotIndex);

        if (g_battleSystem.duelMoveCount == 0 && g_battleSystem.shotActionCount == 0) {
            DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_TURN);
        }

        return BATTLE_ACTION_SLOT_PROCESSED;
    }

    return BATTLE_ACTION_SLOT_DEFERRED;
}

static u16 SelectRandomBattleReflectionTargetMask(s32 reflectorSlotIndex) {
    u16 targetMask;

    if (reflectorSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        targetMask = SelectRandomBattlePartyTargetMask();
    } else {
        targetMask = SelectRandomBattleEnemyTargetMask();
    }

    return targetMask;
}

static void PrepareBattleReflectedMagicSubentry(s32 actorSlotIndex) {
    s32 reflectionIndex;
    s32 targetFlags;
    BattleQueuedAction *reflectedAction;

    if (g_battleSystem.pendingMagicReflectionCount == 0) {
        return;
    }

    g_battleSystem.processingReflectedMagic = 1;
    reflectedAction = &g_battleSystem.actionQueueEntries[g_battleSystem.activeActionTaskQueueIndex]
        [g_battleSystem.activeQueueSlotIndex][BATTLE_REFLECTED_ACTION_INDEX];
    reflectedAction->actorSlotIndex = actorSlotIndex;
    reflectedAction->commandId = BATTLE_COMMAND_TYPE_REFLECTED_MAGIC;
    reflectedAction->secondaryAbilityId = 0;
    reflectedAction->commandParameter = 0;

    for (reflectionIndex = 0; reflectionIndex < g_battleSystem.pendingMagicReflectionCount; reflectionIndex++) {
        BattleMagicReflection *reflection = &g_battleSystem.magicReflections[reflectionIndex];
        reflectedAction->actionId.abilityId = reflection->magicId;
        targetFlags = BuildBattleActionTargetModifierFlags(g_kernel.magic[reflection->magicId].targetInfo);
        g_battleSystem.actionQueueEntries[g_battleSystem.activeActionTaskQueueIndex]
            [g_battleSystem.activeQueueSlotIndex][BATTLE_REFLECTED_ACTION_INDEX].targetMasks[reflectionIndex] =
            SelectRandomBattleReflectionTargetMask(reflection->reflectorSlotIndex) | targetFlags;
    }

    g_battleSystem.pendingMagicReflectionCount = 0;
    g_battleSystem.magicReflectionReadIndex = 0;
}

s32 ResolveQueuedBattleActionCastCount(BattleQueuedAction *queuedAction) {
    s32 castCount;

    if (queuedAction->commandId == BATTLE_COMMAND_MAGIC) {
        if (g_battleSystem.entities[queuedAction->actorSlotIndex].flags & BATTLE_STATUS_TRIPLE) {
            if (queuedAction->targetMasks[BATTLE_CAST_COUNT_TRIPLE - 1] != 0) {
                return BATTLE_CAST_COUNT_TRIPLE;
            }
        }

        else {
            queuedAction->targetMasks[BATTLE_CAST_COUNT_TRIPLE - 1] = 0;
        }

        if (g_battleSystem.entities[queuedAction->actorSlotIndex].flags & BATTLE_STATUS_DOUBLE) {
            if (queuedAction->targetMasks[BATTLE_CAST_COUNT_DOUBLE - 1] != 0) {
                return BATTLE_CAST_COUNT_DOUBLE;
            }
        }

        else {
            queuedAction->targetMasks[BATTLE_CAST_COUNT_DOUBLE - 1] = 0;
        }

        return BATTLE_CAST_COUNT_SINGLE;
    }

    for (castCount = 0; castCount < BATTLE_ACTION_TARGET_MASK_COUNT; castCount++) {
        if (queuedAction->targetMasks[castCount] == 0) {
            break;
        }
    }

    return castCount;
}

s32 ShouldSkipQueuedBattleFollowUpAction(s32 actorSlotIndex, s32 queueActionIndex) {
    if ((g_battleSystem.processingReflectedMagic == 0) && (queueActionIndex != 0) &&
        ((g_battleSystem.entities[actorSlotIndex].status & (STATUS_KO | STATUS_PETRIFY | STATUS_BERSERK)) ||
         (g_battleSystem.entities[actorSlotIndex].flags &
          (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP | BATTLE_STATUS_CONFUSE)))) {
        return 1;
    }

    return 0;
}

s32 ExecuteQueuedBattleAction(s32 queueSlotIndex, s32 queueActionIndex) {
    BattleQueuedAction *entry;
    s32 castCount;
    s32 castIndex;
    s32 consumeOneSpellForMulticast;
    s32 firstActionEntryIndex;

    g_battleSystem.header.gfCompatibilityModifiers = NULL;
    g_battleSystem.stopRemainingCasts = 0;
    g_battleSystem.activeQueueActionIndex = queueActionIndex;

    entry = &g_battleSystem.actionQueueEntries
        [g_battleSystem.activeActionTaskQueueIndex]
        [queueSlotIndex]
        [queueActionIndex];

    if (entry->actorSlotIndex == BATTLE_INVALID_ENTITY_SLOT) {
        return 0;
    }

    g_battleSystem.header.activeActorSlotIndex = entry->actorSlotIndex;
    g_battleSystem.activeCommandId = entry->commandId;

    if (entry->commandId == BATTLE_COMMAND_TYPE_AI_SCRIPT_EVENT) {
        DispatchBattleEntityAiScriptEvent(
            entry->actorSlotIndex,
            entry->actionId.aiScriptType
        );

        if (entry->actionId.aiScriptType == BATTLE_AI_SCRIPT_TURN &&
            g_battleSystem.entities[entry->actorSlotIndex].aiTurnCount == entry->actionId.aiScriptType) {
            g_battleSystem.entities[entry->actorSlotIndex].flags &= ~BATTLE_STATUS_BACK_ATTACKED;
            QueueBattleStatusModelFlagChange(entry->actorSlotIndex, BATTLE_STATUS_GROUP_BATTLE,
                                             BATTLE_STATUS_BACK_ATTACKED_INDEX, 0);
        }
    } else {
        if (ShouldSkipQueuedBattleFollowUpAction(entry->actorSlotIndex, queueActionIndex) != 0) {
            return 0;
        }

        DispatchBattleActionTransition(BATTLE_TRANSITION_PREPARE_ACTION);

        firstActionEntryIndex = g_battleSystem.actionEntryIndex;
        g_battleSystem.resolvedCastCount = 0;
        castCount = ResolveQueuedBattleActionCastCount(entry);
        consumeOneSpellForMulticast = 0;

        for (castIndex = 0; castIndex < BATTLE_ACTION_TARGET_MASK_COUNT; castIndex++) {
            if (entry->targetMasks[castIndex] == 0) {
                break;
            }
            if (castIndex == 0) {
                ApplyQueuedBattleStatusOverride(entry, queueSlotIndex);
            }

            if (PrepareBattleAction(
                    entry->actorSlotIndex,
                    entry->commandId,
                    entry->actionId.abilityId,
                    entry->secondaryAbilityId,
                    entry->commandParameter,
                    entry->targetMasks[castIndex],
                    0,
                    0
                ) != 0) {
                DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_ACTION);
                return 1;
            }

            ProcessBattleActionHitTargets(entry->targetMasks[castIndex]);
            g_battleSystem.resolvedCastCount++;

            if (!(g_battleSystem.entities[entry->actorSlotIndex].flags &
                  BATTLE_STATUS_ANGEL_WING) &&
                g_battleCommandBuffer.commandId == BATTLE_COMMAND_MAGIC &&
                g_battleSystem.actionFailed == 0) {
                if ((g_battleChars.chars[entry->actorSlotIndex].characterAbilities &
                     CHAR_ABILITY_EXPENDX2_1) &&
                    castCount == BATTLE_CAST_COUNT_DOUBLE) {
                    consumeOneSpellForMulticast = 1;
                } else if ((g_battleChars.chars[entry->actorSlotIndex].characterAbilities &
                            CHAR_ABILITY_EXPENDX3_1) &&
                           castCount == BATTLE_CAST_COUNT_TRIPLE) {
                    consumeOneSpellForMulticast = 1;
                } else {
                    consumeOneSpellForMulticast = 0;

                    if (castIndex == g_battleSystem.resolvedCastCount - 1 &&
                        AdjustBattleMagicStock(
                            g_battleCommandBuffer.actorSlotIndex,
                            g_battleSystem.activeMagicId,
                            BATTLE_MAGIC_STOCK_DECREASE
                        ) == BATTLE_MAGIC_STOCK_EMPTY) {
                        break;
                    }
                }
            }

            if (g_battleSystem.stopRemainingCasts != 0) {
                break;
            }
            if (g_battleSystem.processingReflectedMagic == 0) {
                ApplyBattleGfCompatibilityModifiers(entry->actorSlotIndex, g_battleSystem.header.gfCompatibilityModifiers);
            }
        }

        if (consumeOneSpellForMulticast != 0) {
            AdjustBattleMagicStock(
                g_battleCommandBuffer.actorSlotIndex,
                g_battleSystem.activeMagicId,
                BATTLE_MAGIC_STOCK_DECREASE
            );
        }

        g_battleSystem.entries[firstActionEntryIndex].lastRelativeEntryIndex =
            g_battleSystem.resolvedCastCount - 1;

        if (g_battleCommandBuffer.commandId == BATTLE_COMMAND_ITEM ||
            g_battleCommandBuffer.commandId == BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON) {
            FinalizeBattleItemReservation(entry->actorSlotIndex);
        } else {
            ReleaseBattleItemReservations(entry->actorSlotIndex);
        }

        PrepareBattleReflectedMagicSubentry(entry->actorSlotIndex);
        QueueBattleActionEffectAndMessage(firstActionEntryIndex);
    }

    if (g_battleSystem.duelMoveCount == 1) {
        QueueBattleActionCallback(&ProcessPendingDuelSequence);
    } else if (g_battleSystem.renzokukenFinisherPending != 0) {
        if (g_battleSystem.renzokukenFinisherId ==
            BATTLE_RENZOKUKEN_FINISHER_MULTI_HIT) {
            QueueBattleActionCallback(&ResolveRenzokukenMultiHitFinisher);
        } else {
            QueueBattleActionCallback(&ResolveRenzokukenFinisherPerTarget);
        }

        g_battleSystem.renzokukenFinisherPending = 0;
    } else if (g_battleSystem.shotActionCount == 1) {
        QueueBattleActionCallback(&StartIrvineShotForCurrentActor);
    }

    g_battleSystem.resolvedCastCount = 0;

    return 0;
}

s32 GetBattleItemMenuCount(s32 itemId) {
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
        if (itemId == g_battleItemAndEnemyTable.itemArgs[slotIndex].id) {
            return g_battleItemAndEnemyTable.itemArgs[slotIndex].count;
        }
    }

    return 0;
}

void ClearBattleInventoryItem(s32 itemId) {
    s32 slotIndex;
    ItemSlot* inventorySlot = g_gameState.mainData.itemSlots;
    for (slotIndex = 0; slotIndex < ITEM_SLOT_COUNT; slotIndex++, inventorySlot++) {
        if (inventorySlot->id == itemId) {
            inventorySlot->id = 0;
            inventorySlot->count = 0;
            break;
        }
    }
}

static void FinalizeBattleItemReservation(s32 actorSlotIndex) {
    if (GetBattleItemMenuCount(g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[g_battleSystem.activeQueueActionIndex]) == 0) {
        ClearBattleInventoryItem(g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[g_battleSystem.activeQueueActionIndex]);
    }

    g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[g_battleSystem.activeQueueActionIndex] = 0;
}

void ReleaseBattleItemReservations(s32 actorSlotIndex) {
    s32 reservationIndex;

    for (reservationIndex = 0; reservationIndex < BATTLE_ACTION_QUEUE_SUBENTRY_COUNT; reservationIndex++) {
        if (g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[reservationIndex] != 0) {
            AdjustBattleItemMenuCount(g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[reservationIndex],
                                      BATTLE_ITEM_MENU_ADD);
            g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[reservationIndex] = 0;
        }
    }
}

void QueueBattleActionEffectAndMessage(s32 actionEntryIndex) {
    BattleActionQueueCommandData commandData;

    commandData.command = &g_battleSystem.entries[actionEntryIndex];
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_DISPATCH_EFFECT, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    QueuePendingBattleActionMessage();
}

s32 BuildBattleLivingTargetMask(void) {
    u16 targetMask;
    s32 entitySlotIndex;

    targetMask = 0;
    for (entitySlotIndex = BATTLE_ENTITY_SLOT_COUNT - 1; entitySlotIndex >= 0; entitySlotIndex--) {
        targetMask <<= 1;
        if ((g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE) &&
            ((g_battleSystem.entities[entitySlotIndex].status ^ BATTLE_STATUS_KO) & BATTLE_STATUS_KO)) {
            targetMask |= 1;
        }
    }

    return targetMask;
}

s32 BuildBattleTargetMaskIncludingKoEnemies(void) {
    u16 targetMask;
    s32 entitySlotIndex;

    targetMask = 0;
    for (entitySlotIndex = BATTLE_ENTITY_SLOT_COUNT - 1; entitySlotIndex >= 0; entitySlotIndex--) {
        targetMask <<= 1;
        if (g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) {
            if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE)) {
                if (entitySlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
                    targetMask |= 1;
                }

                else if (!(g_battleSystem.entities[entitySlotIndex].status & BATTLE_STATUS_KO)) {
                    targetMask |= 1;
                }
            }
        }
    }

    return targetMask;
}

s32 BuildBattleTargetMaskIncludingKoParty(void) {
    u16 targetMask;
    s32 entitySlotIndex;

    targetMask = 0;
    for (entitySlotIndex = BATTLE_ENTITY_SLOT_COUNT - 1; entitySlotIndex >= 0; entitySlotIndex--) {
        targetMask <<= 1;
        if (g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) {
            if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE)) {
                if (entitySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
                    targetMask |= 1;
                }

                else if (!(g_battleSystem.entities[entitySlotIndex].status & BATTLE_STATUS_KO)) {
                    targetMask |= 1;
                }
            }
        }
    }

    return targetMask;
}

void RefreshBattleTargetMasksIncludingKo(void) {
    g_battleChars.targetMaskWithKoEnemies = BuildBattleTargetMaskIncludingKoEnemies();
    g_battleChars.targetMaskWithKoParty = BuildBattleTargetMaskIncludingKoParty();
}

s32 FindFirstActiveBattlePartySlot(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) {
            return partySlotIndex;
        }
    }
}

s32 FindFirstUndefeatedBattlePartySlot(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[partySlotIndex].status & STATUS_KO) &&
            !(g_battleSystem.entities[partySlotIndex].status & STATUS_PETRIFY)) {
            return partySlotIndex;
        }
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

s32 FindFirstUndefeatedBattleEnemySlot(void) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].status & STATUS_KO) &&
            !(g_battleSystem.entities[enemySlotIndex].status & STATUS_PETRIFY)) {
            return enemySlotIndex;
        }
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

static u8 IsBattleDeathScriptAtQueueFront(void) {
    s32 queueSlotIndex;

    for (queueSlotIndex = 0; queueSlotIndex < BATTLE_ACTION_TASK_SLOT_COUNT; queueSlotIndex++) {
        if (g_battleSystem.actionQueueLinks[BATTLE_AI_QUEUE_DEFAULT_PATH][queueSlotIndex].fwd == BATTLE_ACTION_QUEUE_LINK_END) {
            BattleQueuedAction *queuedAction = &g_battleSystem.actionQueueEntries[BATTLE_AI_QUEUE_DEFAULT_PATH][queueSlotIndex][0];
            if (queuedAction->commandId == BATTLE_COMMAND_TYPE_AI_SCRIPT_EVENT &&
                queuedAction->actionId.aiScriptType == BATTLE_AI_SCRIPT_DEATH) {
                return 1;
            }
        }
    }

    return 0;
}

static s32 GetBattleEscapeModifierForEnemyFlag(s32 enemyFlagMask, s32 modifier) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].status & STATUS_KO) &&
            ((*g_battleSystem.entities[enemySlotIndex].entityData)->enemyFlags & enemyFlagMask)) {
            return modifier;
        }
    }

    return 0;
}

static s32 HasBattlePartyMemberAbleToEscape(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) &&
            CanBattlePartyMemberReactOrEscape(partySlotIndex)) {
            return 1;
        }
    }

    return 0;
}

static void RollBattleEscapeAttempt(void) {
    s32 escapeThreshold;
    s32 enemySlotIndex;
    s32 opposingEnemyCount;

    switch (g_battleSystem.openingFormation) {
        case BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE:
        case BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED:
            escapeThreshold = BATTLE_ESCAPE_THRESHOLD_LOW;
            break;
        case BATTLE_OPENING_FORMATION_PARTY_ADVANTAGE:
        case BATTLE_OPENING_FORMATION_ENEMIES_BACK_ATTACKED:
            escapeThreshold = BATTLE_ESCAPE_THRESHOLD_MAX;
            break;
        default:
            opposingEnemyCount = 0;
            for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; enemySlotIndex++) {
                if (!(g_battleSystem.entities[enemySlotIndex].status & (STATUS_KO | STATUS_PETRIFY | BATTLE_STATUS_BERSERK)) &&
                    !(g_battleSystem.entities[enemySlotIndex].flags & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_CONFUSE))) {
                    opposingEnemyCount++;
                }
            }

            if (opposingEnemyCount != 0) {
                if (GetBattleEscapeModifierForEnemyFlag(BATTLE_ENEMY_FLAG_HARDER_ESCAPE, BATTLE_ESCAPE_FLAG_MATCH_VALUE) == BATTLE_ESCAPE_FLAG_MATCH_VALUE) {
                    escapeThreshold = BATTLE_ESCAPE_THRESHOLD_LOW;
                } else if (GetBattleEscapeModifierForEnemyFlag(BATTLE_ENEMY_FLAG_EASIER_ESCAPE, BATTLE_ESCAPE_FLAG_MATCH_VALUE) == 0) {
                    escapeThreshold = BATTLE_ESCAPE_THRESHOLD_NORMAL;
                } else {
                    escapeThreshold = BATTLE_ESCAPE_THRESHOLD_HIGH;
                }
            } else {
                escapeThreshold = BATTLE_ESCAPE_THRESHOLD_MAX;
            }
    }

    if (HasBattlePartyMemberAbleToEscape() && RollBattleChance(escapeThreshold, BATTLE_ESCAPE_THRESHOLD_MAX)) {
        g_battleSystem.escapeState = BATTLE_ESCAPE_PENDING;
    }
}

void UpdateBattleEscapeAttemptFromInput(void) {
    s32 escapeInputCounter;

    g_battleSystem.header.cannotEscapeNoticePending = 0;
    g_battleSystem.escapeInputActive = IsBattleEscapeInputActive();
    if (g_battleSystem.escapeInputActive != 0) {
        if (g_battleConfig.battleFlags & BATTLE_CONFIG_FLAG_ESCAPE_DISABLED) {
            g_battleSystem.header.cannotEscapeNoticePending = 1;
            return;
        }

        escapeInputCounter = GetBattleEscapeInputCounter();
        if (escapeInputCounter % BATTLE_ESCAPE_INPUT_INTERVAL == 0) {
            RollBattleEscapeAttempt();
        }
    } else if (g_battleSystem.escapeState != BATTLE_ESCAPE_LOCKED) {
        g_battleSystem.escapeState = BATTLE_ESCAPE_IDLE;
    }
}

static void PrepareBattleEndSequence(s32 messageIndex) {
    g_battleSystem.clearActionQueuesOnBattleEnd = 1;
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    DispatchBattleActionTransition(BATTLE_TRANSITION_LOCK_ACTIONS_AND_DISABLE_UI);

    if (messageIndex != BATTLE_END_MESSAGE_NONE) {
        QueueBattleMessageCommand(
            getMenuString(messageIndex),
            g_gameState.config.battleMsgSpeed * BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP + BATTLE_MESSAGE_FRAMES_PER_SPEED_STEP,
            BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
            BATTLE_QUEUE_PRIORITY_NORMAL,
            ICON_NOTICE
        );
    }
}

void TryQueueBattleEscapeSequence(void) {
    if (g_battleConfig.result != BATTLE_RESULT_UNDETERMINED ||
        IsBattleDeathScriptAtQueueFront() ||
        g_battleSystem.escapeState != BATTLE_ESCAPE_PENDING ||
        !HasBattlePartyMemberAbleToEscape()) {
        return;
    }

    PrepareBattleEndSequence(BATTLE_ESCAPE_MESSAGE_INDEX);
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_ESCAPE_SEQUENCE, BATTLE_QUEUE_IMMEDIATE, 0);
    g_battleConfig.result = BATTLE_RESULT_ESCAPED;
    FinalizeBattleExpAndApRewards();
    g_battleSystem.endOrReplacement.battleEndMode = BATTLE_END_MODE_ESCAPE;
    QueueBattleActionCallback(&StartBattleEndTimer);
}

void TryQueueBattleTimeUp(void) {
    if ((g_battleConfig.result == BATTLE_RESULT_UNDETERMINED) &&
        (g_battleConfig.battleFlags & BATTLE_FLAG_COUNTDOWN) &&
        (g_gameState.mainData.countdownTimer == 0) &&
        (g_battleConfig.battleSceneId != BATTLE_SCENE_EXEMPT_FROM_TIME_UP)) {
        PrepareBattleEndSequence(BATTLE_END_MESSAGE_NONE);
        g_battleConfig.result = BATTLE_RESULT_TIME_UP;
        g_battleSystem.endOrReplacement.battleEndMode = BATTLE_END_MODE_DEFEAT;
        QueueBattleActionCallback(&StartBattleEndTimer);
    }
}

static void QueueBattleGameOverTimer(void) {
    g_battleConfig.result = BATTLE_RESULT_GAMEOVER;
    g_battleSystem.endOrReplacement.battleEndMode = BATTLE_END_MODE_DEFEAT;
    QueueBattleActionCallback(&StartBattleEndTimer);
}

void TryQueueBattleAiGameOver(void) {
    if ((g_battleConfig.result == BATTLE_RESULT_UNDETERMINED) &&
        (g_battleSystem.battleEndCheckDeferred != 1) &&
        (g_battleSystem.aiGameOverRequested != 0)) {
        PrepareBattleEndSequence(BATTLE_END_MESSAGE_NONE);
        QueueBattleGameOverTimer();
    }
}

void TryQueueBattlePartyDefeat(void) {
    if (g_battleConfig.result != BATTLE_RESULT_UNDETERMINED) {
        return;
    }

    if (g_battleSystem.battleEndCheckDeferred == 1) {
        return;
    }

    if (FindFirstUndefeatedBattlePartySlot() != BATTLE_INVALID_ENTITY_SLOT) {
        return;
    }

    if (TryQueueBattlePhoenixOnPartyDefeat() != 0) {
        return;
    }

    PrepareBattleEndSequence(BATTLE_DEFEAT_MESSAGE_INDEX);
    QueueBattleGameOverTimer();
}

void TryQueueBattleVictory(void) {
    if ((g_battleConfig.result != BATTLE_RESULT_UNDETERMINED) ||
        (g_battleSystem.battleEndCheckDeferred == 1) ||
        (FindFirstUndefeatedBattleEnemySlot() != BATTLE_INVALID_ENTITY_SLOT)) {
        return;
    }

    PrepareBattleEndSequence(BATTLE_END_MESSAGE_NONE);
    g_battleConfig.result = BATTLE_RESULT_WIN;
    FinalizeBattleExpAndApRewards();

    if (!(g_battleConfig.battleFlags & BATTLE_CONFIG_FLAG_SKIP_VICTORY_SEQUENCE)) {
        QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_VICTORY_SEQUENCE, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
        g_battleSystem.endOrReplacement.battleEndMode = BATTLE_END_MODE_VICTORY;
    } else {
        QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_END_ESCAPE_STANCE, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
        g_battleSystem.endOrReplacement.battleEndMode = BATTLE_END_MODE_VICTORY_WITHOUT_SEQUENCE;
    }

    QueueBattleActionCallback(&StartBattleEndTimer);
}

void PrepareBattleSoftReset(void) {
    SetDispMask(0);
    g_battleConfig.result = BATTLE_RESULT_SOFT_RESET;
    g_battleSystem.header.endTimer = 0;
    sndStopAll();
    resetCdDrive();
}


s32 RollBattleEnemyLootSlot(void) {
    s32 roll;

    roll = NextBattleRandomByte();
    if (g_battleChars.abilityFlags & BATTLE_PARTY_ABILITY_RARE_ITEM) {
        if (roll < BATTLE_RARE_ITEM_SECOND_SLOT_MIN) return 0;
        if (roll < BATTLE_RARE_ITEM_THIRD_SLOT_MIN) return 1;
        if (roll < BATTLE_RARE_ITEM_FOURTH_SLOT_MIN) return 2;
        return 3;
    } else {
        if (roll < BATTLE_LOOT_SECOND_SLOT_MIN) return 0;
        if (roll < BATTLE_LOOT_THIRD_SLOT_MIN) return 1;
        if (roll < BATTLE_LOOT_FOURTH_SLOT_MIN) return 2;
        return 3;
    }
}

void TryAddBattleEnemyItemDrop(s32 entitySlotIndex) {
    BattleEntityData* enemyData;
    s32 lootSlotIndex;

    if (g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_MUGGED) {
        return;
    }

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;

    if ((enemyData->dropRate >= NextBattleRandomByte()) && (g_battleSystem.itemDropCount < BATTLE_ITEM_DROP_CAPACITY)) {
        lootSlotIndex = RollBattleEnemyLootSlot();
        g_battleChars.itemDrops[g_battleSystem.itemDropCount].itemId =
            enemyData->dropSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][lootSlotIndex].itemId;
        g_battleChars.itemDrops[g_battleSystem.itemDropCount++].quantity =
            enemyData->dropSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][lootSlotIndex].quantity;
    }
}

void TryAddBattleEnemyCardDrop(s32 entitySlotIndex) {
    BattleEntityData* enemyData;
    s32 maxCardDropRoll;

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;

    maxCardDropRoll = BATTLE_CARD_DROP_ROLL_MAX;
    if (enemyData->enemyFlags & BATTLE_ENEMY_FLAG_ALWAYS_DROP_CARD) {
        maxCardDropRoll = BATTLE_GUARANTEED_CARD_DROP_ROLL_MAX;
    }

    if (maxCardDropRoll >= NextBattleRandomByte()) {
        if ((g_battleSystem.cardRewardCount < BATTLE_CARD_REWARD_CAPACITY) && (enemyData->cardDropId != BATTLE_CARD_ID_NONE)) {
            g_battleChars.cardRewardIds[g_battleSystem.cardRewardCount++] = enemyData->cardDropId;
        }
    }
}

s32 RollBattleMugReward(s32 entitySlotIndex, u8* itemId, u8* quantity, s32 actorSpeed) {
    BattleEntityData* enemyData;
    s32 mugRate;
    s32 lootSlotIndex;

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;
    mugRate = enemyData->mugRate;

    if (mugRate != 0) {
        if (NextBattleRandomByte() <= (mugRate + (actorSpeed / BATTLE_MUG_SPEED_DIVISOR))) {
            lootSlotIndex = RollBattleEnemyLootSlot();
            *itemId = enemyData->mugSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][lootSlotIndex].itemId;
            *quantity = enemyData->mugSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][lootSlotIndex].quantity;
            return BATTLE_MUG_SUCCESS;
        }

        return BATTLE_MUG_FAILED;
    }

    return BATTLE_MUG_UNAVAILABLE;
}
