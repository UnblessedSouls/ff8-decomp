#include "common.h"
#include "status.h"
#include "battle/bc_object9.h"
#include "game.h"
#include "ability.h"
#include "battle.h"
#include "kernel.h"
#include "gamestate.h"
#include "battle/bc_object4.h"
#include "battle/bc_object2.h"
#include "battle/bc_object6.h"
#include "battle/bc_object7.h"
#include "battle/bc_object12.h"
#include "battle/bc_object22.h"

/**
 * @file bc_object4.c
 * @brief Sets up battle entities, opening formations, action menus.
 *
 * Calculates enemy stats and Draw options, builds Limit Break entries, and provides targeting helpers.
 */

enum {
    BATTLE_ENEMY_FULL_ELEMENTAL_ATTACK_PERCENT = 100,
    BATTLE_ENEMY_ZOMBIE_RESISTANCE_MAX = 255
};

enum {
    BATTLE_AI_TARGET_MAXIMUM_BYTE_STAT = 255,
    BATTLE_AI_TARGET_MAXIMUM_ELEMENTAL_DEFENSE = 65535,
    BATTLE_AI_TARGET_MAXIMUM_CURRENT_HP_SEARCH = 0x7FFFFFFF
};

enum {
    BATTLE_AUTO_POTION_MINIMUM_MISSING_HP = 200,
    BATTLE_AUTO_POTION_HIGH_MISSING_HP = 1000,
    BATTLE_AUTO_POTION_ITEM_ID_POTION = 1,
    BATTLE_AUTO_POTION_ITEM_ID_POTION_PLUS = 2,
    BATTLE_AUTO_POTION_ITEM_ID_HI_POTION = 3,
    BATTLE_AUTO_POTION_ITEM_ID_HI_POTION_PLUS = 4,
    BATTLE_AUTO_POTION_ITEM_ID_X_POTION = 5,
    BATTLE_AUTO_POTION_ITEM_ID_ELIXIR = 9
};

enum {
    BATTLE_KNOWN_MAGIC_WORD_BITS = 32
};

enum {
    BATTLE_ENEMY_FLAG_IMMUNE_TO_HP_FRACTION_DAMAGE = 0x40,
    BATTLE_ENEMY_LEVEL_VARIATION_DIVISOR = 5,
    BATTLE_ENEMY_LEVEL_VARIATION_RANGE = 4,
    BATTLE_ENEMY_LEVEL_REDUCED_CAP = 65,
    BATTLE_ENEMY_LEVEL_INCREASE_BIT = 1,
    BATTLE_ENEMY_HP_CURVE_DIVISOR = 20,
    BATTLE_ENEMY_ELEMENT_DEFENSE_SCALE = 10,
    BATTLE_ENEMY_STAT_MULTIPLIER_BASE = 10,
    BATTLE_ENEMY_STAT_MULTIPLIER_COUNT = 6,
    BATTLE_ENEMY_OFFENSIVE_LEVEL_DIVISOR = 10,
    BATTLE_ENEMY_OFFENSIVE_REDUCTION_DIVISOR = 2,
    BATTLE_ENEMY_OFFENSIVE_RESULT_DIVISOR = 4,
    BATTLE_ENEMY_STAT_MAX_VALUE = 255
};

enum BattleEnemyLevelSpec {
    BATTLE_ENEMY_LEVEL_LIMIT_BASE = 100,
    BATTLE_ENEMY_LEVEL_BONUS_BASE = 200,
    BATTLE_ENEMY_LEVEL_SPEC_CAPPED_AT_65 = 251,
    BATTLE_ENEMY_LEVEL_SPEC_RANDOM = 252,
    BATTLE_ENEMY_LEVEL_SPEC_MODULO_SCALED = 253,
    BATTLE_ENEMY_LEVEL_SPEC_PARTY_AVERAGE = 254,
    BATTLE_ENEMY_LEVEL_SPEC_PARTY_SCALED = 255
};

enum BattleEnemyStatFormulaIndex {
    BATTLE_ENEMY_STAT_FORMULA_STR = 0,
    BATTLE_ENEMY_STAT_FORMULA_VIT = 1,
    BATTLE_ENEMY_STAT_FORMULA_MAG = 2,
    BATTLE_ENEMY_STAT_FORMULA_SPR = 3,
    BATTLE_ENEMY_STAT_FORMULA_SPD = 4,
    BATTLE_ENEMY_STAT_FORMULA_EVA = 5,
};

enum {
    BATTLE_STATUS_HAS_STOCKED_MAGIC = 0x40000000,
    BATTLE_ENEMY_TRAIT_FLAG_10 = 0x10,
    BATTLE_ENTITY_CONTROL_FLAG_2000 = 0x2000
};

enum {
    BATTLE_CLEAR_PARTY_COMMAND_SLOT_COUNT = 3
};

enum {
    BATTLE_DRAW_STOCK_CHOICE_INDEX = 0,
    BATTLE_DRAW_CAST_CHOICE_INDEX = 1
};

enum {
    SELPHIE_SLOTS_CAST_COUNT_LABEL_TEXT_ID = 65,
    SELPHIE_SLOTS_CAST_TEXT_ID = 66,
    SELPHIE_SLOTS_DO_OVER_TEXT_ID = 67,
    SELPHIE_SLOTS_MENU_ENTRY_COUNT = 3,
    SELPHIE_SLOTS_LEVEL_STEP = 10,
    SELPHIE_SLOTS_COLUMN_VARIANTS = 5,
    SELPHIE_SLOTS_ROW_1_START = 39,
    SELPHIE_SLOTS_ROW_2_START = 159,
    SELPHIE_SLOTS_ROW_3_START = 209,
    SELPHIE_SLOTS_ROW_4_START = 249,
    SELPHIE_SLOTS_SPELLS_PER_SET = 8
};

enum {
    BATTLE_AI_MESSAGE_OFFSET_NONE = 0xFFFF
};

enum {
    BATTLE_GUEST_LIMIT_NO_MERCY = 0,
    BATTLE_GUEST_LIMIT_ICE_STRIKE = 1,
    BATTLE_GUEST_LIMIT_DESPERADO = 2,
    BATTLE_GUEST_LIMIT_BLOOD_PAIN = 3,
    BATTLE_GUEST_LIMIT_MASSIVE_ANCHOR = 4
};

enum {
    QUISTIS_BLUE_MAGIC_COUNT = 16,
    BATTLE_LIMIT_BREAK_MENU_CAPACITY = 16,
    RINOA_LIMIT_RANDOM_COMBINE = 0,
    RINOA_LIMIT_FIXED_COMBINE = 1
};

enum {
    BATTLE_OPENING_ADVANTAGE_PARTY,
    BATTLE_OPENING_ADVANTAGE_NONE,
    BATTLE_OPENING_ADVANTAGE_ENEMIES
};

enum {
    BATTLE_OPENING_FLAG_FORCE_ENEMY_ADVANTAGE = 0x20,
    BATTLE_OPENING_FLAG_FORCE_PARTY_BACK_ATTACKED = 0x40,
    BATTLE_OPENING_FLAG_FORCE_STANDARD = 0x80,
    BATTLE_ENEMY_FLAG_FAVOR_ENEMY_OPENING = 0x01,
    BATTLE_ENEMY_FLAG_FAVOR_PARTY_OPENING = 0x02,
    BATTLE_ENEMY_FLAG_PREVENT_PARTY_OPENING_ADVANTAGE = 0x04,
    BATTLE_PARTY_ABILITY_ALERT = 0x01
};

enum {
    BATTLE_OPENING_FLAG_ROLL_ADJUSTMENT = 20,
    BATTLE_OPENING_ALERT_ROLL_ADJUSTMENT = 20,
    BATTLE_OPENING_PARTY_ADVANTAGE_MAX_ROLL = 19,
    BATTLE_OPENING_ENEMY_ADVANTAGE_MIN_ROLL = 236,
    BATTLE_OPENING_FRONT_ADVANTAGE_CHANCE = 128
};

enum {
    BATTLE_OPENING_ATB_FILL_PARTY,
    BATTLE_OPENING_ATB_CLEAR_PARTY_EXCEPT_INITIATIVE,
    BATTLE_OPENING_ATB_FILL_ENEMIES,
    BATTLE_OPENING_ATB_CLEAR_ENEMIES
};

enum {
    BATTLE_OPENING_BACK_ATTACKED_PARTY,
    BATTLE_OPENING_BACK_ATTACKED_ENEMIES
};

enum {
    BATTLE_OPENING_NOTICE_PARTY_ADVANTAGE = 0x2C,
    BATTLE_OPENING_NOTICE_PARTY_BACK_ATTACKED = 0x2D,
    BATTLE_OPENING_NOTICE_ENEMY_ADVANTAGE = 0x2E,
    BATTLE_OPENING_NOTICE_ENEMIES_BACK_ATTACKED = 0x2F,
    BATTLE_OPENING_NOTICE_FRAMES_PER_SPEED_STEP = 8,
    BATTLE_OPENING_NOTICE_BASE_FRAMES = 8,
    BATTLE_OPENING_NOTICE_QUEUE_PRIORITY = 128,
    BATTLE_OPENING_NOTICE_ICON_ID = 86
};

static void ClearBattleDrawFlagsForPresentEnemies(void);
static void SetBattleGuestLimitBreakMenuEntry(BattleCharData *character, s32 guestLimitIndex);
static s32 BuildQuistisBlueMagicMenuEntries(BattleCharData *character);
static void SetRinoaLimitBreakMenuEntry(BattleCharData *character, s32 limitBreakId, s32 entryIndex);
static s32 BuildRinoaLimitBreakMenuEntries(BattleCharData *character);
static s32 BuildIrvineShotAmmoMenuEntries(BattleCharData *character);


void PrepareBattleGfAction(s32 partySlotIndex, s32 commandId, s32 gfId, u16 targetMask) {
    PrepareBattlePendingAction(partySlotIndex, commandId, gfId, 0, targetMask, 0,
                  &g_battleSystem.pendingPartyActions[partySlotIndex].actions[BATTLE_PENDING_ACTION_PRIMARY_ENTRY]);
}

void PrepareBattlePrimaryPendingAction(s32 partySlotIndex, s32 commandId, s32 abilityId, s32 commandParameter,
                       s32 secondaryAbilityId, u16 targetMask) {
    PrepareBattlePendingAction(partySlotIndex, commandId, abilityId, secondaryAbilityId, targetMask, commandParameter,
                               &g_battleSystem.pendingPartyActions[partySlotIndex].actions[BATTLE_PENDING_ACTION_PRIMARY_ENTRY]);
}

void RequestBattleEntityTurn(s32 entitySlotIndex) {
    if (g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_AI_ENTITY_ENEMY) {
        g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_AI_ENTITY_TURN_PENDING;
    } else {
        QueueBattleUiCommand(entitySlotIndex, BATTLE_UI_COMMAND_PARTY_MEMBER_READY, BATTLE_UI_COMMAND_PRIORITY_DEFAULT, 0);
    }
}

void QueueBattlePartyMemberNotReady(s32 entitySlotIndex) {
    QueueBattleUiCommand(entitySlotIndex, BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY, BATTLE_UI_COMMAND_PRIORITY_DEFAULT, 0);
}

void QueueBattleUiTaskDisable(void) {
    QueueBattleUiCommand(0, BATTLE_UI_COMMAND_DISABLE_TASKS, BATTLE_UI_COMMAND_PRIORITY_DEFAULT, 0);
}

void QueueBattleUiCommand(s32 entitySlotIndex, s32 commandId, s32 priority, s32 commandData) {
    EnqueueBattleUiCommand(entitySlotIndex, commandId, priority, commandData);
}

s32 IsBattleAtbUpdateActive(void) {
    return g_battleSystem.atbUpdateActive;
}

void FinalizeBattleGfSummonResults(u16 boostPercent) {
    s32 targetResultIndex;
    BattleActionCommand *action;
    BattleTargetEffectResult *targetResult;

    g_battleSystem.gfSummonDamageEnabled = 1;
    g_battleGfDamagePercent = boostPercent;
    g_battleSystem.deferKoProcessing = 0;
    g_battleSystem.actionResultIndex = 0;
    action = g_battleSystem.entries;
    g_battleCommandBuffer.actorSlotIndex = action->actorSlotIndex;
    g_battleCommandBuffer.commandId = action->commandType;
    g_battleCommandBuffer.primaryAbilityId = action->abilityId;

    for (targetResultIndex = 0; targetResultIndex < action->targetResultCount; targetResultIndex++) {
        targetResult = &g_battleSystem.actionResults[targetResultIndex];
        ResolveBattleActionHitForTarget(targetResult->primary.slotIndex);
        AppendBattleActionResult(targetResult->primary.slotIndex);
    }
}

void SetBattleGunbladeTriggerResult(s16 completedTriggerCount, s16 triggerCount, s16 triggerTiming, s16 nominalEndTiming) {
    g_battleSystem.gunbladeCompletedTriggerCount = completedTriggerCount;
    g_battleSystem.gunbladeTriggerCount = triggerCount;
    g_battleSystem.gunbladeNominalEndTiming = nominalEndTiming;
    g_battleSystem.gunbladeTriggerTiming = triggerTiming;
}

void ResolvePendingBattleGunbladeTriggerHit(void) {
    BattleActionCommand *entry;
    BattleTargetEffectResult *targetResult;

    if (g_battleSystem.gunbladeCompletedTriggerCount != 0) {
        entry = &g_battleSystem.entries[0];
        g_battleCommandBuffer.commandId = entry->commandType;

        if (g_battleSystem.gunbladeTriggerCount == 1) {
            if (entry->commandType == BATTLE_COMMAND_MUG) {
                g_battleCommandBuffer.commandId = BATTLE_COMMAND_TYPE_GUNBLADE_MUG;
            }

            else if (entry->commandType == BATTLE_COMMAND_DARKSIDE) {
                g_battleCommandBuffer.commandId = BATTLE_COMMAND_TYPE_GUNBLADE_DARKSIDE;
            }

            else {
                g_battleCommandBuffer.commandId = BATTLE_COMMAND_TYPE_GUNBLADE_ATTACK;
            }
        }

        else {
            g_battleCommandBuffer.commandId = BATTLE_COMMAND_TYPE_RENZOKUKEN_HIT;
        }

        g_battleCommandBuffer.actorSlotIndex = entry->actorSlotIndex;
        targetResult = &g_battleSystem.actionResults[0];

        if ((g_battleSystem.gunbladeTriggerCount == 1) && (g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].status & STATUS_DARKNESS)) {
            g_battleSystem.gunbladeTriggerTiming = 1;
        }

        g_battleSystem.actionResultIndex = 0;
        ResolveBattleActionHitForTarget(targetResult->primary.slotIndex);
        AppendBattleActionResult(targetResult->primary.slotIndex);
        g_battleSystem.gunbladeCompletedTriggerCount = 0;
    }
}

void QueueIrvineShotAction(s32 action, u16 targetMask) {
    if (action == IRVINE_SHOT_ACTION_FIRE) {
        PrepareAndResolveImmediateBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_SHOT_FIRE,
                      g_battleSystem.shotAmmoIndex, targetMask);
        decrementItemByType(g_battleSystem.shotAmmoIndex + IRVINE_SHOT_FIRST_AMMO_ITEM_ID);
        QueueBattleActionCallback(MarkIrvineShotReadyToFire);
        return;
    }

    PrepareAndResolveImmediateBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_SHOT_FINISH,
                  g_battleSystem.shotAmmoIndex, GetAllBattleEnemyTargetMask());
    DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_TURN);
}

void SetPendingDuelSequence(u8 sequenceIndex) {
    g_battleSystem.pendingDuelSequenceIndex = sequenceIndex;
}

void FinishBattleDuelSequence(void) {
    g_battleSystem.duelMoveCount = 0;
    DispatchBattleActionTransition(BATTLE_TRANSITION_FINISH_TURN);
}

void ProcessPendingDuelSequence(void) {
    u8 pendingSequenceIndex;
    u8 moveId;

    pendingSequenceIndex = g_battleSystem.pendingDuelSequenceIndex;
    if (pendingSequenceIndex == BATTLE_DUEL_INPUT_END) {
        g_battleSystem.pendingDuelSequenceIndex = BATTLE_DUEL_INPUT_WAITING;
        PrepareAndResolveImmediateBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_DUEL_SEQUENCE,
                      BATTLE_DUEL_END_SEQUENCE, g_battleSystem.duelTargetMask);
        FinishBattleDuelSequence();
        return;
    }

    if (pendingSequenceIndex == BATTLE_DUEL_INPUT_WAITING) {
        QueueBattleActionCallback(ProcessPendingDuelSequence);
        return;
    }

    g_battleSystem.duelSequenceIndex = g_battleSystem.pendingDuelSequenceIndex;
    moveId = g_kernel.duelParams[g_battleSystem.duelSequenceIndex].startMove;
    g_battleSystem.pendingDuelSequenceIndex = BATTLE_DUEL_INPUT_WAITING;
    g_battleSystem.duelMoveId = moveId;

    if (moveId < BATTLE_DUEL_FIRST_FINISHER) {
        PrepareAndResolveImmediateBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_DUEL_SEQUENCE,
                      g_battleSystem.duelMoveId, g_battleSystem.duelTargetMask);
        QueueBattleActionCallback(ProcessPendingDuelSequence);
        return;
    }

    PrepareBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_DUEL_SEQUENCE,
                        BATTLE_DUEL_PREPARE_FINISHER, g_battleSystem.duelMoveId,
                        g_battleSystem.header.activeActorSlotIndex, g_battleSystem.duelTargetMask, 0);
    ResolveBattleActionAndQueueEffect(g_battleSystem.duelTargetMask);
    PrepareAndResolveImmediateBattleAction(g_battleSystem.header.activeActorSlotIndex, BATTLE_COMMAND_TYPE_DUEL_FINISHER,
                  g_battleSystem.duelMoveId, ResolveBattleDuelFinisherTargetMask(g_battleSystem.duelMoveId, g_battleSystem.duelTargetMask));
    FinishBattleDuelSequence();
}

void ActivateBattleFormationSlotIfMasked(s32 formationSlotIndex) {
    if (TestBattleFormationMaskBit(g_battleSystem.formation.activeEnemyMask, BATTLE_FORMATION_SLOT_COUNT - 1 - formationSlotIndex) != 0) {
        g_battleSystem.formationSlotActive[formationSlotIndex] = 1;
    }
}

void RefreshBattleFormationSlotActivity(void) {
    s32 formationSlotIndex;

    for (formationSlotIndex = 0; formationSlotIndex < BATTLE_FORMATION_SLOT_COUNT; formationSlotIndex++) {
        g_battleSystem.formationSlotActive[formationSlotIndex] = 0;
    }

    for (formationSlotIndex = 0; formationSlotIndex < BATTLE_FORMATION_SLOT_COUNT; formationSlotIndex++) {
        ActivateBattleFormationSlotIfMasked(formationSlotIndex);
    }
}

static void SetBattleOpeningEntityAtb(s32 entitySlotIndex) {

    if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) && !(g_battleSystem.entities[entitySlotIndex].status & STATUS_PETRIFY)) {
        g_battleSystem.entities[entitySlotIndex].curAtb = g_battleSystem.entities[entitySlotIndex].maxAtb;
        return;
    }

    g_battleSystem.entities[entitySlotIndex].curAtb = 0;
}

static void ApplyBattleOpeningBackAttackStatus(s32 backAttackedSide) {
    s32 slotIndex;

    if (backAttackedSide == BATTLE_OPENING_BACK_ATTACKED_PARTY) {
        for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
            if (!(g_battleSystem.entities[slotIndex].status & STATUS_KO)) {
                g_battleSystem.entities[slotIndex].flags |= BATTLE_STATUS_BACK_ATTACKED;
                g_battleChars.chars[slotIndex].battleStatus = g_battleSystem.entities[slotIndex].flags;
            }
        }
    }

    else {
        for (slotIndex = BATTLE_PARTY_SLOT_COUNT; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
            if (!(g_battleSystem.entities[slotIndex].status & STATUS_KO)) {
                g_battleSystem.entities[slotIndex].flags |= BATTLE_STATUS_BACK_ATTACKED;
            }
        }
    }
}

static void ApplyBattleOpeningAtbMode(s32 openingAtbMode) {
    s32 slotIndex;

    switch (openingAtbMode) {
        case BATTLE_OPENING_ATB_FILL_PARTY:
            for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
                SetBattleOpeningEntityAtb(slotIndex);
            }
            break;

        case BATTLE_OPENING_ATB_CLEAR_PARTY_EXCEPT_INITIATIVE:
            for (slotIndex = 0; slotIndex < BATTLE_PARTY_SLOT_COUNT; slotIndex++) {
                if (!(g_battleChars.chars[slotIndex].characterAbilities & CHAR_ABILITY_INITIATIVE)) {
                    g_battleSystem.entities[slotIndex].curAtb = 0;
                }
            }
            break;

        case BATTLE_OPENING_ATB_FILL_ENEMIES:
            for (slotIndex = BATTLE_PARTY_SLOT_COUNT; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
                SetBattleOpeningEntityAtb(slotIndex);
            }
            break;

        case BATTLE_OPENING_ATB_CLEAR_ENEMIES:
            for (slotIndex = BATTLE_PARTY_SLOT_COUNT; slotIndex < BATTLE_ENTITY_SLOT_COUNT; slotIndex++) {
                g_battleSystem.entities[slotIndex].curAtb = 0;
            }
            break;

        default:
            break;
    }
}

void QueueBattleOpeningFormationNotice(void) {
    switch (g_battleSystem.openingFormation) {
        case BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE:
            QueueBattleMessageCommand(getMenuString(BATTLE_OPENING_NOTICE_ENEMY_ADVANTAGE), (g_gameState.config.battleMsgSpeed * BATTLE_OPENING_NOTICE_FRAMES_PER_SPEED_STEP) + BATTLE_OPENING_NOTICE_BASE_FRAMES,
                                      BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
                                      BATTLE_OPENING_NOTICE_QUEUE_PRIORITY, BATTLE_OPENING_NOTICE_ICON_ID);
            break;

        case BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED:
            QueueBattleMessageCommand(getMenuString(BATTLE_OPENING_NOTICE_PARTY_BACK_ATTACKED), (g_gameState.config.battleMsgSpeed * BATTLE_OPENING_NOTICE_FRAMES_PER_SPEED_STEP) + BATTLE_OPENING_NOTICE_BASE_FRAMES,
                                      BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
                                      BATTLE_OPENING_NOTICE_QUEUE_PRIORITY, BATTLE_OPENING_NOTICE_ICON_ID);
            break;

        case BATTLE_OPENING_FORMATION_PARTY_ADVANTAGE:
            QueueBattleMessageCommand(getMenuString(BATTLE_OPENING_NOTICE_PARTY_ADVANTAGE), (g_gameState.config.battleMsgSpeed * BATTLE_OPENING_NOTICE_FRAMES_PER_SPEED_STEP) + BATTLE_OPENING_NOTICE_BASE_FRAMES,
                                      BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
                                      BATTLE_OPENING_NOTICE_QUEUE_PRIORITY, BATTLE_OPENING_NOTICE_ICON_ID);
            break;

        case BATTLE_OPENING_FORMATION_ENEMIES_BACK_ATTACKED:
            QueueBattleMessageCommand(getMenuString(BATTLE_OPENING_NOTICE_ENEMIES_BACK_ATTACKED), (g_gameState.config.battleMsgSpeed * BATTLE_OPENING_NOTICE_FRAMES_PER_SPEED_STEP) + BATTLE_OPENING_NOTICE_BASE_FRAMES,
                                      BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
                                      BATTLE_OPENING_NOTICE_QUEUE_PRIORITY, BATTLE_OPENING_NOTICE_ICON_ID);
            break;
    }
}

static void ApplyBattlePartyBackAttackedOpening(void) {
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_CLEAR_PARTY_EXCEPT_INITIATIVE);
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_FILL_ENEMIES);
    ApplyBattleOpeningBackAttackStatus(BATTLE_OPENING_BACK_ATTACKED_PARTY);
}

static void ApplyBattleEnemyAdvantageOpening(void) {
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_CLEAR_PARTY_EXCEPT_INITIATIVE);
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_FILL_ENEMIES);
}

static void ApplyBattleEnemyBackAttackedOpening(void) {
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_FILL_PARTY);
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_CLEAR_ENEMIES);
    ApplyBattleOpeningBackAttackStatus(BATTLE_OPENING_BACK_ATTACKED_ENEMIES);
}

static void ApplyBattlePartyAdvantageOpening(void) {
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_FILL_PARTY);
    ApplyBattleOpeningAtbMode(BATTLE_OPENING_ATB_CLEAR_ENEMIES);
}

static s32 HasBattleEnemyBlockingPartyOpeningAdvantage(void) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].status & STATUS_KO) &&
            ((*g_battleSystem.entities[enemySlotIndex].entityData)->enemyFlags &
             BATTLE_ENEMY_FLAG_PREVENT_PARTY_OPENING_ADVANTAGE)) {
            return 1;
        }
    }

    return 0;
}

static s32 GetBattleOpeningRollModifierForEnemyFlags(s32 enemyFlagMask, s32 rollModifier) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].status & STATUS_KO) &&
            !((*g_battleSystem.entities[enemySlotIndex].entityData)->enemyFlags & enemyFlagMask)) {
            return 0;
        }
    }

    return rollModifier;
}

static s32 RollBattleOpeningFormationFromAdvantage(s32 openingAdvantage) {
    if (openingAdvantage == BATTLE_OPENING_ADVANTAGE_NONE) {
        return BATTLE_OPENING_FORMATION_STANDARD;
    }

    if (openingAdvantage == BATTLE_OPENING_ADVANTAGE_PARTY) {
        if (RollBattleScaledChance(BATTLE_OPENING_FRONT_ADVANTAGE_CHANCE, BATTLE_RANDOM_BYTE_MAX)) {
            return BATTLE_OPENING_FORMATION_PARTY_ADVANTAGE;
        }

        return BATTLE_OPENING_FORMATION_ENEMIES_BACK_ATTACKED;
    }

    if (RollBattleScaledChance(BATTLE_OPENING_FRONT_ADVANTAGE_CHANCE, BATTLE_RANDOM_BYTE_MAX)) {
        return BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE;
    }

    return BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED;
}

static s32 DetermineBattleOpeningFormation(void) {
    s32 openingRoll;
    s32 openingAdvantage;

    if (g_battleConfig.battleFlags & BATTLE_OPENING_FLAG_FORCE_STANDARD) {
        return BATTLE_OPENING_FORMATION_STANDARD;
    }

    if (g_battleConfig.battleFlags & BATTLE_OPENING_FLAG_FORCE_ENEMY_ADVANTAGE) {
        return BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE;
    }

    if (g_battleConfig.battleFlags & BATTLE_OPENING_FLAG_FORCE_PARTY_BACK_ATTACKED) {
        return BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED;
    }

    openingRoll = GetBattleOpeningRollModifierForEnemyFlags(BATTLE_ENEMY_FLAG_FAVOR_ENEMY_OPENING,
                                                           BATTLE_OPENING_FLAG_ROLL_ADJUSTMENT);
    openingRoll += GetBattleOpeningRollModifierForEnemyFlags(BATTLE_ENEMY_FLAG_FAVOR_PARTY_OPENING,
                                                            -BATTLE_OPENING_FLAG_ROLL_ADJUSTMENT);
    openingRoll += NextBattleRandomByte();

    if (g_battleChars.abilityFlags & BATTLE_PARTY_ABILITY_ALERT) {
        openingRoll -= BATTLE_OPENING_ALERT_ROLL_ADJUSTMENT;
    }

    openingAdvantage = BATTLE_OPENING_ADVANTAGE_PARTY;
    if (openingRoll > BATTLE_OPENING_PARTY_ADVANTAGE_MAX_ROLL) {
        openingAdvantage = BATTLE_OPENING_ADVANTAGE_ENEMIES;
        if (openingRoll < BATTLE_OPENING_ENEMY_ADVANTAGE_MIN_ROLL) {
            openingAdvantage = BATTLE_OPENING_ADVANTAGE_NONE;
        }
    }

    if ((g_battleChars.abilityFlags & BATTLE_PARTY_ABILITY_ALERT) &&
        (openingAdvantage == BATTLE_OPENING_ADVANTAGE_ENEMIES)) {
        openingAdvantage = BATTLE_OPENING_ADVANTAGE_NONE;
    }

    if ((HasBattleEnemyBlockingPartyOpeningAdvantage() != 0) &&
        (openingAdvantage == BATTLE_OPENING_ADVANTAGE_PARTY)) {
        openingAdvantage = BATTLE_OPENING_ADVANTAGE_NONE;
    }

    return RollBattleOpeningFormationFromAdvantage(openingAdvantage);
}

void InitializeBattleOpeningFormation(void) {
    g_battleSystem.openingFormation = DetermineBattleOpeningFormation();
    switch (g_battleSystem.openingFormation) {
        case BATTLE_OPENING_FORMATION_ENEMY_ADVANTAGE:
            ApplyBattleEnemyAdvantageOpening();
            return;

        case BATTLE_OPENING_FORMATION_PARTY_BACK_ATTACKED:
            ApplyBattlePartyBackAttackedOpening();
            return;

        case BATTLE_OPENING_FORMATION_PARTY_ADVANTAGE:
            ApplyBattlePartyAdvantageOpening();
            return;

        case BATTLE_OPENING_FORMATION_ENEMIES_BACK_ATTACKED:
            ApplyBattleEnemyBackAttackedOpening();
            return;
    }
}

s32 CalculateAverageBattlePartyLevel(void) {
    s32 partySlotIndex;
    s32 partyMemberCount;
    s32 totalLevel;

    partyMemberCount = 0;
    totalLevel = 0;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId != PARTY_SLOT_EMPTY) {
            partyMemberCount++;
            totalLevel += g_battleSystem.entities[partySlotIndex].level;
        }
    }

    return totalLevel / partyMemberCount;
}

s32 RollBattlePartyScaledEnemyLevel(void) {
    s32 enemyLevel;

    enemyLevel = CalculateAverageBattlePartyLevel();

    if (NextBattleRandomByte() & BATTLE_ENEMY_LEVEL_INCREASE_BIT) {
        enemyLevel += (enemyLevel / BATTLE_ENEMY_LEVEL_VARIATION_DIVISOR);
    } else {
        enemyLevel -= (enemyLevel / BATTLE_ENEMY_LEVEL_VARIATION_DIVISOR);
    }

    if (enemyLevel < BATTLE_ENEMY_LEVEL_MIN) {
        return BATTLE_ENEMY_LEVEL_MIN;
    }

    if (enemyLevel > BATTLE_ENEMY_LEVEL_CAP) {
        return BATTLE_ENEMY_LEVEL_CAP;
    }

    return enemyLevel;
}

s32 RollBattleEnemyLevelCappedAt65(void) {
    s32 enemyLevel;
    s32 randomByte;

    enemyLevel = CalculateAverageBattlePartyLevel();

    if (NextBattleRandomByte() & BATTLE_ENEMY_LEVEL_INCREASE_BIT) {
        randomByte = NextBattleRandomByte();
        enemyLevel += (randomByte % BATTLE_ENEMY_LEVEL_VARIATION_RANGE);
    } else {
        randomByte = NextBattleRandomByte();
        enemyLevel -= (randomByte % BATTLE_ENEMY_LEVEL_VARIATION_RANGE);
    }

    if (enemyLevel < BATTLE_ENEMY_LEVEL_MIN) {
        return BATTLE_ENEMY_LEVEL_MIN;
    }

    if (enemyLevel > BATTLE_ENEMY_LEVEL_REDUCED_CAP) {
        return BATTLE_ENEMY_LEVEL_REDUCED_CAP;
    }

    return enemyLevel;
}

s32 RollBattleEnemyLevelModuloScaledLevel(void) {
    s32 enemyLevel;

    enemyLevel = NextBattleRandomByte() % RollBattlePartyScaledEnemyLevel();
    if (enemyLevel == 0) {
        return BATTLE_ENEMY_LEVEL_MIN;
    } else {
        if (enemyLevel > BATTLE_ENEMY_LEVEL_CAP) {
            return BATTLE_ENEMY_LEVEL_CAP;
        }

        return enemyLevel;
    }
}

s32 RollBattleRandomEnemyLevel(void) {
    return NextBattleRandomByte() % 100 + 1;
}

s32 ApplyBattleEnemyLevelBonus(s32 levelSpec) {
    return RollBattlePartyScaledEnemyLevel() + (levelSpec - BATTLE_ENEMY_LEVEL_BONUS_BASE);
}

s32 ApplyBattleEnemyLevelLimit(s32 levelSpec) {
    s32 scaledLevel = RollBattlePartyScaledEnemyLevel();
    levelSpec -= BATTLE_ENEMY_LEVEL_LIMIT_BASE;

    if (levelSpec < scaledLevel) {
        return levelSpec;
    }

    return scaledLevel;
}

s32 DecodeBattleEnemyLevelSpec(s32 levelSpec) {
    if (levelSpec <= BATTLE_ENEMY_LEVEL_CAP) {
        return levelSpec;
    }

    if (levelSpec == BATTLE_ENEMY_LEVEL_SPEC_PARTY_SCALED) {
        return RollBattlePartyScaledEnemyLevel();
    }

    if (levelSpec == BATTLE_ENEMY_LEVEL_SPEC_PARTY_AVERAGE) {
        return CalculateAverageBattlePartyLevel();
    }

    if (levelSpec == BATTLE_ENEMY_LEVEL_SPEC_MODULO_SCALED) {
        return RollBattleEnemyLevelModuloScaledLevel();
    }

    if (levelSpec == BATTLE_ENEMY_LEVEL_SPEC_RANDOM) {
        return RollBattleRandomEnemyLevel();
    }

    if (levelSpec == BATTLE_ENEMY_LEVEL_SPEC_CAPPED_AT_65) {
        return RollBattleEnemyLevelCappedAt65();
    }

    if (levelSpec > BATTLE_ENEMY_LEVEL_BONUS_BASE && levelSpec < BATTLE_ENEMY_LEVEL_SPEC_CAPPED_AT_65) {
        return ApplyBattleEnemyLevelBonus(levelSpec);
    }

    if (levelSpec > BATTLE_ENEMY_LEVEL_LIMIT_BASE && levelSpec <= BATTLE_ENEMY_LEVEL_BONUS_BASE) {
        return ApplyBattleEnemyLevelLimit(levelSpec);
    }
}

s32 ResolveBattleEnemyLevel(s32 levelSpec) {
    s32 level = DecodeBattleEnemyLevelSpec(levelSpec);
    if (level > BATTLE_ENEMY_LEVEL_CAP) {
        return BATTLE_ENEMY_LEVEL_CAP;
    }

    return level;
}

void ResetBattleEntityAiTracking(BattleEntity *entity) {
    entity->aiTurnCount = 0;
    entity->lastAttackDamageType = 0;
    entity->lastAttackerSlotIndex = 0;
    entity->pendingAiScriptType = 0;
    entity->aiTriggerSequence = 0;
}

void ClearBattleEntityLocalAiVariables(BattleEntity *entity) {
    s32 aiVariableIndex;

    for (aiVariableIndex = 0; aiVariableIndex < BATTLE_AI_VARIABLE_COUNT; aiVariableIndex++) {
        entity->localAiVariables[aiVariableIndex] = 0;
    }
}

void CopyBattlePartyCombatStatsToEntity(s32 partySlotIndex) {
    BattleCharData *character;
    BattleEntity *entity;
    s32 slotIndex;

    character = &g_battleChars.chars[partySlotIndex];
    entity = &g_battleSystem.entities[partySlotIndex];

    if (character->characterId == PARTY_SLOT_EMPTY) {
        return;
    }

    entity->maxHp = character->maxHp;
    entity->currentHp = character->currentHp;
    entity->level = character->currentLevel;
    entity->stats[BATTLE_STAT_STR] = character->stats[BATTLE_STAT_STR];
    entity->stats[BATTLE_STAT_VIT] = character->stats[BATTLE_STAT_VIT];
    entity->stats[BATTLE_STAT_MAG] = character->stats[BATTLE_STAT_MAG];
    entity->stats[BATTLE_STAT_SPR] = character->stats[BATTLE_STAT_SPR];
    entity->stats[BATTLE_STAT_SPD] = character->stats[BATTLE_STAT_SPD];
    entity->stats[BATTLE_STAT_LCK] = character->stats[BATTLE_STAT_LCK];
    entity->stats[BATTLE_STAT_HIT] = character->stats[BATTLE_STAT_HIT];
    entity->stats[BATTLE_STAT_EVA] = character->stats[BATTLE_STAT_EVA];

    for (slotIndex = 0; slotIndex < MAGIC_SLOT_COUNT; slotIndex++) {
        if (character->magicArgs[slotIndex].id != MAGIC_NONE) {
            entity->flags |= BATTLE_STATUS_HAS_STOCKED_MAGIC;
            goto found;
        }
    }

    entity->flags &= ~BATTLE_STATUS_HAS_STOCKED_MAGIC;

found:
    for (slotIndex = 0; slotIndex < (s32)(sizeof(entity->elementalDefense) / sizeof(entity->elementalDefense[0])); slotIndex++) {
        entity->elementalDefense[slotIndex] = character->elemResistances[slotIndex];
    }

    for (slotIndex = 0; slotIndex < (s32)(sizeof(entity->effectResistances) / sizeof(entity->effectResistances[0])); slotIndex++) {
        entity->effectResistances[slotIndex] = BATTLE_STATUS_RESISTANCE_NORMAL;
    }

    entity->effectResistances[BATTLE_RESISTANCE_PETRIFY] =
        entity->effectResistances[BATTLE_RESISTANCE_PETRIFYING] = character->statusResistances[JUNCTION_STATUS_PETRIFY];
    entity->effectResistances[BATTLE_RESISTANCE_KO] = character->statusResistances[JUNCTION_STATUS_DEATH];
    entity->effectResistances[BATTLE_RESISTANCE_POISON] = character->statusResistances[JUNCTION_STATUS_POISON];
    entity->effectResistances[BATTLE_RESISTANCE_DARKNESS] = character->statusResistances[JUNCTION_STATUS_DARKNESS];
    entity->effectResistances[BATTLE_RESISTANCE_SILENCE] = character->statusResistances[JUNCTION_STATUS_SILENCE];
    entity->effectResistances[BATTLE_RESISTANCE_BERSERK] = character->statusResistances[JUNCTION_STATUS_BERSERK];
    entity->effectResistances[BATTLE_RESISTANCE_ZOMBIE] = character->statusResistances[JUNCTION_STATUS_ZOMBIE];
    entity->effectResistances[BATTLE_RESISTANCE_CONFUSE] = character->statusResistances[JUNCTION_STATUS_CONFUSE];
    entity->effectResistances[BATTLE_RESISTANCE_SLEEP] = character->statusResistances[JUNCTION_STATUS_SLEEP];
    entity->effectResistances[BATTLE_RESISTANCE_SLOW] = character->statusResistances[JUNCTION_STATUS_SLOW];
    entity->effectResistances[BATTLE_RESISTANCE_STOP] = character->statusResistances[JUNCTION_STATUS_STOP];
    entity->effectResistances[BATTLE_RESISTANCE_CURSE] = character->statusResistances[JUNCTION_STATUS_CURSE];
    entity->effectResistances[BATTLE_RESISTANCE_DRAIN] = character->statusResistances[JUNCTION_STATUS_DRAIN];
    entity->attackTemporaryStatusMask = character->atkBattleStatus;
    entity->attackPersistentStatusMask = character->atkPersistentStatus;
    entity->attackStatusAccuracy = character->atkStatusHitChance;
    entity->attackElementMask = character->atkElements;
    entity->attackElementPercent = character->atkElementPercent;

    if (character->characterAbilities & CHAR_ABILITY_AUTO_HASTE) {
        entity->effectResistances[BATTLE_RESISTANCE_STOP] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_SLOW] = BATTLE_STATUS_RESISTANCE_IMMUNE;
    }

    if (character->characterAbilities & CHAR_ABILITY_RIBBON) {
        entity->effectResistances[BATTLE_RESISTANCE_EJECT] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_VITALITY_ZERO] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_DRAIN] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_CONFUSE] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_PETRIFYING] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_DOOM] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_CURSE] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_STOP] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_SLOW] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_SLEEP] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_ZOMBIE] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_BERSERK] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_SILENCE] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_DARKNESS] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_PETRIFY] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_POISON] = BATTLE_STATUS_RESISTANCE_IMMUNE;
        entity->effectResistances[BATTLE_RESISTANCE_KO] = BATTLE_STATUS_RESISTANCE_IMMUNE;
    }

    RefreshBattleHpThresholdFlags(partySlotIndex, g_battleSystem.entities[partySlotIndex].currentHp, &g_battleSystem.entities[partySlotIndex].status);
    if (g_battleSystem.header.battlePhase == BATTLE_PHASE_UPDATE) {
        if (g_battleSystem.entities[partySlotIndex].status & STATUS_HP_CRITICAL) {
            QueueBattleStatusModelFlagChange(partySlotIndex, 0, 8, 1);
        }

        else {
            QueueBattleStatusModelFlagChange(partySlotIndex, 0, 8, 0);
        }
    }
}

/**
 * @brief Initialise a party member's battle entity data.
 *
 * Copies the character and its statuses, flags a melee weapon and a female
 * character in its control flags, and starts the ATB gauge.
 *
 * @param partySlotIndex Party slot.
 */
void InitializeBattlePartyEntity(s32 partySlotIndex) {
    BattleCharData *character;
    BattleEntity *entity;
    s32 statusIndex;

    character = &g_battleChars.chars[partySlotIndex];
    entity = &g_battleSystem.entities[partySlotIndex];

    if (character->characterId == PARTY_SLOT_EMPTY) {
        entity->controlFlags = 0;
        entity->comFileId = PARTY_SLOT_EMPTY;
        return;
    }

    entity->comFileId = character->characterId;
    entity->status = character->persistentStatus;
    entity->controlFlags = CTRL_ACTIVE | BATTLE_ENTITY_CONTROL_MUGGED | BATTLE_ENTITY_CONTROL_IMMUNE_TO_LEVEL_CHANGE;

    if (g_kernel.weapons[character->weaponId].melee & WEAPON_MELEE) {
        entity->controlFlags |= CTRL_MELEE_WEAPON;
    }

    if (g_kernel.characters[entity->comFileId].gender & GENDER_FEMALE) {
        entity->controlFlags |= CTRL_FEMALE;
    }

    entity->flags = 0;
    if (character->characterAbilities & CHAR_ABILITY_AUTO_REFLECT) {
        entity->flags = BATTLE_STATUS_REFLECT;
    }

    if (character->characterAbilities & CHAR_ABILITY_AUTO_PROTECT) {
        entity->flags |= BATTLE_STATUS_PROTECT;
    }

    if (character->characterAbilities & CHAR_ABILITY_AUTO_SHELL) {
        entity->flags |= BATTLE_STATUS_SHELL;
    }

    if (character->characterAbilities & CHAR_ABILITY_AUTO_HASTE) {
        entity->flags |= BATTLE_STATUS_HASTE;
    }

    ResetBattleEntityAiTracking(entity);
    ClearBattleEntityLocalAiVariables(entity);
    InitializeBattleEntityAtb(partySlotIndex);

    if (!(entity->status & STATUS_PETRIFY) && !(entity->status & STATUS_KO)) {
        if (character->characterAbilities & CHAR_ABILITY_INITIATIVE) {
            g_battleSystem.entities[partySlotIndex].curAtb = g_battleSystem.entities[partySlotIndex].maxAtb;
        }

        else {
            RollBattleEntityStartingAtb(partySlotIndex);
        }
    }

    for (statusIndex = 0; statusIndex < (s32)(sizeof(entity->effectResistances) / sizeof(entity->effectResistances[0])); statusIndex++) {
        entity->effectResistances[statusIndex] = BATTLE_STATUS_RESISTANCE_NORMAL;
    }
} 

s32 IsBattleMagicKnown(s32 magicId) {
    if (magicId != MAGIC_NONE) {
        s32 magicIndex = magicId - 1;
        s32 wordIndex = magicIndex / BATTLE_KNOWN_MAGIC_WORD_BITS;
        s32 bitIndex = magicIndex - wordIndex * BATTLE_KNOWN_MAGIC_WORD_BITS;

        return (g_gameState.mainData.knownMagicBits[wordIndex] & (1 << bitIndex)) ? 1 : 0;
    }
}

void MarkBattleMagicKnown(s32 magicId) {
    s32 wordIndex;
    s32 bitIndex;
    s32 magicIndex;

    magicIndex = magicId - 1;
    if (magicId != MAGIC_NONE) {
        wordIndex = magicIndex / BATTLE_KNOWN_MAGIC_WORD_BITS;
        bitIndex = magicIndex - wordIndex * BATTLE_KNOWN_MAGIC_WORD_BITS;
        g_gameState.mainData.knownMagicBits[wordIndex] |= 1 << bitIndex;
    }
}

void MarkBattlePartyStockedMagicKnown(void) {
    s32 magicSlotIndex;
    s32 partySlotIndex;
    u8 characterId;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        characterId = g_gameState.mainData.party.partyMembers[partySlotIndex];
        if (characterId != PARTY_SLOT_EMPTY) {
            for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
                MarkBattleMagicKnown(g_gameState.chars[characterId].magic[magicSlotIndex].magicId);
            }
        }
    }
}

void InitializeBattleParty(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        g_battleChars.chars[partySlotIndex].maxAtb = 0;
        g_battleChars.chars[partySlotIndex].currentAtb = 0;
    }

    MarkBattlePartyStockedMagicKnown();
    g_battleChars.abilityFlags = 0;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        InitializePartyMemberBattleStats(g_gameState.mainData.party.partyMembers[partySlotIndex], partySlotIndex);
        RecalculatePartyMemberBattleStats(g_gameState.mainData.party.partyMembers[partySlotIndex], partySlotIndex);
        InitializeBattlePartyEntity(partySlotIndex);
        CopyBattlePartyCombatStatsToEntity(partySlotIndex);
    }

    recalcAllGfStats();
}

void SyncBattlePartyCurrentHp(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        GameState* gameState = &g_gameState;
        if (g_battleSystem.entities[partySlotIndex].comFileId != PARTY_SLOT_EMPTY) {
            CharacterData* characters = gameState->chars;
            characters[g_gameState.mainData.party.partyMembers[partySlotIndex]].currentHp = g_battleSystem.entities[partySlotIndex].currentHp;
        }
    }
}

void RefreshBattlePartyAndDrawOptions(void) {
    s32 partySlotIndex;

    SyncBattlePartyCurrentHp();
    SyncBattlePartyMagicAndJunctions();
    MarkBattlePartyStockedMagicKnown();
    PopulateBattleEnemyDrawOptions();
    RequestBattleDrawOptionCacheRefresh();

    if (g_battleSystem.drawMarkerRefreshPending != 0) {
        RequestBattleDrawMarkerRefresh();
        g_battleSystem.drawMarkerRefreshPending = 0;
    }

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        RecalculatePartyMemberBattleStats(g_gameState.mainData.party.partyMembers[partySlotIndex], partySlotIndex);
        CopyBattlePartyCombatStatsToEntity(partySlotIndex);
    }
}

u8 GetBattlePartyWeaponTier(s32 partySlotIndex) {
    return g_kernel.weapons[g_battleChars.chars[partySlotIndex].weaponId].tier;
}

u8 GetBattlePartyModelVariant(s32 partySlotIndex) {
    return g_battleChars.chars[partySlotIndex].modelVariant;
}

s32 GetBattleEnemyCameraScriptFlags(s32 entitySlotIndex) {
    return (*g_battleSystem.entities[entitySlotIndex].entityData)->cameraScriptFlags;
}

s32 GetBattleEnemyDeathAiScriptFirstOpcode(s32 entitySlotIndex) {
    BattleEnemyAiSection *enemyAiSection;
    BattleEnemyAiScriptTable *scriptTable;

    enemyAiSection = *g_battleSystem.entities[entitySlotIndex].enemyAiSection;
    scriptTable = GET_OFFSET(BattleEnemyAiScriptTable, enemyAiSection, enemyAiSection->scriptTableOffset);
    return *((u8 *)scriptTable + scriptTable->scriptOffsets[BATTLE_AI_SCRIPT_DEATH]);
}

void InitializeBattleFormationEnemies(void) {
    s32 formationFlagBitIndex;
    s32 formationSlotIndex;
    s32 entitySlotIndex;

    for (entitySlotIndex = BATTLE_PARTY_SLOT_COUNT, formationSlotIndex = 0; formationSlotIndex < BATTLE_FORMATION_SLOT_COUNT; formationSlotIndex++) {
        if (g_battleSystem.formationSlotActive[formationSlotIndex] != 0) {
            InitializeBattleEnemyEntity(entitySlotIndex, g_battleSystem.formation.enemyLevelSpecs[formationSlotIndex], g_battleSystem.formation.modelIds[formationSlotIndex]);
            RefreshBattleEnemyLevelStats(entitySlotIndex);

            formationFlagBitIndex = (BATTLE_FORMATION_SLOT_COUNT - 1) - formationSlotIndex;
            if (TestBattleFormationMaskBit(g_battleSystem.formation.hiddenEnemyMask, formationFlagBitIndex) != 0) {
                g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_INITIALLY_HIDDEN;
            }

            if (TestBattleFormationMaskBit(g_battleSystem.formation.untargetableEnemyMask, formationFlagBitIndex) != 0) {
                g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;
            }

            if (TestBattleFormationMaskBit(g_battleSystem.formation.unk05, formationFlagBitIndex) != 0) {
                g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_AI_ENTITY_ACTION_DISABLED;
            }


            entitySlotIndex++;
        }
    }

    ClearBattleDrawFlagsForPresentEnemies();
    PopulateBattleEnemyDrawOptions();
}

void SetBattleEnemyLevelTier(s32 entitySlotIndex, s32 enemyLevel) {
    BattleEntityData* enemyData;
    u8 levelTier;

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;
    levelTier = BATTLE_ENEMY_LOW_LEVEL_TIER;

    if (enemyLevel >= enemyData->midTierMinLevel) {
        levelTier = BATTLE_ENEMY_HIGH_LEVEL_TIER;
        if (enemyLevel < enemyData->highTierMinLevel) {
            levelTier = BATTLE_ENEMY_MID_LEVEL_TIER;
        }
    }

    g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier = levelTier;
}

s32 CalculateBattleEnemyMaxHp(s32 enemyLevel, BattleEntityData* enemyData) {
    s32 maxHp;

    maxHp = enemyLevel * enemyLevel * enemyData->hpFormula.levelCurve / BATTLE_ENEMY_HP_CURVE_DIVISOR;
    maxHp += enemyLevel * enemyData->hpFormula.levelCurve;
    maxHp += enemyData->hpFormula.baseTens * 10;
    maxHp += enemyLevel * 100 * enemyData->hpFormula.levelHundreds;
    maxHp += enemyData->hpFormula.baseThousands * 1000;

    return maxHp;
}

s32 CalculateBattleEnemyBaseStat(s32 enemyLevel, BattleEntityData* enemyData, s32 statIndex) {
    s32 offensiveStat;
    BattleEnemyStatFormula *statFormula;

    switch (statIndex) {
        case BATTLE_ENEMY_STAT_FORMULA_STR:
            statFormula = &enemyData->strengthFormula;
            break;

        case BATTLE_ENEMY_STAT_FORMULA_VIT:
            statFormula = &enemyData->vitalityFormula;
            break;

        case BATTLE_ENEMY_STAT_FORMULA_MAG:
            statFormula = &enemyData->magicFormula;
            break;

        case BATTLE_ENEMY_STAT_FORMULA_SPR:
            statFormula = &enemyData->spiritFormula;
            break;

        case BATTLE_ENEMY_STAT_FORMULA_SPD:
            statFormula = &enemyData->speedFormula;
            break;

        case BATTLE_ENEMY_STAT_FORMULA_EVA:
            statFormula = &enemyData->evasionFormula;
            break;
    }

    if ((statIndex == BATTLE_ENEMY_STAT_FORMULA_STR) || (statIndex == BATTLE_ENEMY_STAT_FORMULA_MAG)) {
        offensiveStat = ((enemyLevel * statFormula->levelMultiplier) / BATTLE_ENEMY_OFFENSIVE_LEVEL_DIVISOR) + (enemyLevel / statFormula->levelDivisor) + statFormula->baseValue - (((enemyLevel * enemyLevel) / statFormula->reductionDivisor) / BATTLE_ENEMY_OFFENSIVE_REDUCTION_DIVISOR);

        return clampToByte(offensiveStat / BATTLE_ENEMY_OFFENSIVE_RESULT_DIVISOR);
    }

    else {
        return clampToByte(((enemyLevel * statFormula->levelMultiplier) + (enemyLevel / statFormula->levelDivisor) + statFormula->baseValue) - (enemyLevel / statFormula->reductionDivisor));
    }
}

u8 GetBattleEnemyStatusResistance(BattleEntityData *enemyData, s32 statusIndex) {
    switch (statusIndex) {
        case BATTLE_RESISTANCE_KO ... BATTLE_RESISTANCE_ZOMBIE:
            return enemyData->statusResistanceData[statusIndex];

        case BATTLE_RESISTANCE_SLEEP:
            return enemyData->statusResistanceData[7];

        case BATTLE_RESISTANCE_HASTE:
            return enemyData->statusResistanceData[8];

        case BATTLE_RESISTANCE_SLOW:
            return enemyData->statusResistanceData[9];

        case BATTLE_RESISTANCE_STOP:
            return enemyData->statusResistanceData[10];

        case BATTLE_RESISTANCE_REGEN:
            return enemyData->statusResistanceData[11];

        case BATTLE_RESISTANCE_REFLECT:
            return enemyData->statusResistanceData[12];

        case BATTLE_RESISTANCE_DOOM:
            return enemyData->statusResistanceData[13];

        case BATTLE_RESISTANCE_PETRIFYING:
            return enemyData->statusResistanceData[14];

        case BATTLE_RESISTANCE_FLOAT:
            return enemyData->statusResistanceData[15];

        case BATTLE_RESISTANCE_CONFUSE:
            return enemyData->statusResistanceData[16];

        case BATTLE_RESISTANCE_DRAIN:
            return enemyData->statusResistanceData[17];

        case BATTLE_RESISTANCE_EJECT:
            return enemyData->statusResistanceData[18];

        default:
            return BATTLE_STATUS_RESISTANCE_NORMAL;
    }
}
 
s32 GetBattleEnemyElementDefense(BattleEntityData* enemyData, s32 elementIndex) {
    return enemyData->elementDefense[elementIndex] * BATTLE_ENEMY_ELEMENT_DEFENSE_SCALE;
}

void InitializeBattleEnemyEntity(s32 entitySlotIndex, s32 levelSpec, s32 modelId) {
    s32 maxHp;
    s32 entryIndex;
    BattleEntity* entity;
    BattleEntityData* enemyData;


    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;
    entity = &g_battleSystem.entities[entitySlotIndex];
    g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].name[0] = 0;

    entity->level = ResolveBattleEnemyLevel(levelSpec);
    entity->controlFlags = CTRL_ACTIVE | BATTLE_AI_ENTITY_ENEMY;

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_TRAIT_FLAG_10) {
        entity->controlFlags |= BATTLE_ENTITY_CONTROL_FLAG_2000;
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_IMMUNE_TO_LEVEL_CHANGE) {
        entity->controlFlags |= BATTLE_ENTITY_CONTROL_IMMUNE_TO_LEVEL_CHANGE;
    }

    if (enemyData->enemyFlags & BATTLE_ENEMY_FLAG_IMMUNE_TO_HP_FRACTION_DAMAGE) {
        entity->controlFlags |= BATTLE_ENTITY_CONTROL_IMMUNE_TO_HP_FRACTION_DAMAGE;
    }

    if (GetBattleEnemyDeathAiScriptFirstOpcode(entitySlotIndex) != 0) {
        entity->controlFlags |= BATTLE_ENTITY_CONTROL_HAS_DEATH_AI_SCRIPT;
    }

    entity->comFileId = modelId;
    maxHp = CalculateBattleEnemyMaxHp(entity->level, enemyData);
    entity->currentHp = maxHp;
    entity->maxHp = maxHp;
    entity->stats[BATTLE_STAT_HIT] = 0;
    entity->stats[BATTLE_STAT_LCK] = 0;
    entity->status = 0;
    entity->flags = 0;
    entity->attackElementPercent = BATTLE_ENEMY_FULL_ELEMENTAL_ATTACK_PERCENT;

    for (entryIndex = 0; entryIndex < (s32)(sizeof(entity->elementalDefense) / sizeof(entity->elementalDefense[0])); entryIndex++) {
        entity->elementalDefense[entryIndex] = GetBattleEnemyElementDefense(enemyData, entryIndex);
    }

    for (entryIndex = 0; entryIndex < (s32)(sizeof(entity->effectResistances) / sizeof(entity->effectResistances[0])); entryIndex++) {
        entity->effectResistances[entryIndex] = GetBattleEnemyStatusResistance(enemyData, entryIndex);
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_ZOMBIE) {
        entity->effectResistances[BATTLE_RESISTANCE_ZOMBIE] = BATTLE_ENEMY_ZOMBIE_RESISTANCE_MAX;
        entity->status |= STATUS_ZOMBIE;
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_FLYING) {
        entity->flags |= BATTLE_STATUS_FLOAT;
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_STARTS_WITH_REFLECT) {
        entity->flags |= BATTLE_STATUS_REFLECT;
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_STARTS_WITH_PROTECT) {
        entity->flags |= BATTLE_STATUS_PROTECT;
    }

    if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_STARTS_WITH_SHELL) {
        entity->flags |= BATTLE_STATUS_SHELL;
    }

    for (entryIndex = 0; entryIndex < BATTLE_ENEMY_STAT_MULTIPLIER_COUNT; entryIndex++) {
        g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyStatMultipliers[entryIndex] = BATTLE_ENEMY_STAT_MULTIPLIER_BASE;
    }

    ResetBattleEntityAiTracking(entity);
    ClearBattleEntityLocalAiVariables(entity);
    InitializeBattleEntityAtb(entitySlotIndex);
    RollBattleEntityStartingAtb(entitySlotIndex);
}

s32 CalculateBattleEnemyModifiedStat(BattleEnemyRuntimeEntry* enemyEntry, BattleEntityData* enemyData, BattleEntity* entity, s32 statIndex) {
    s32 scaledStat;

    scaledStat = (enemyEntry->enemyStatMultipliers[statIndex] * CalculateBattleEnemyBaseStat(entity->level, enemyData, statIndex)) / BATTLE_ENEMY_STAT_MULTIPLIER_BASE;

    if (scaledStat > BATTLE_ENEMY_STAT_MAX_VALUE) {
        scaledStat = BATTLE_ENEMY_STAT_MAX_VALUE;
    }

    return scaledStat;
}

void RecalculateBattleEnemyStats(s32 entitySlotIndex) {
    BattleEntityData* enemyData;
    BattleEntity* entity;
    BattleEnemyRuntimeEntry* enemyEntry;

    enemyEntry = &g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT];
    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;
    entity = &g_battleSystem.entities[entitySlotIndex];

    entity->stats[BATTLE_STAT_STR] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_STR);
    entity->stats[BATTLE_STAT_VIT] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_VIT);
    entity->stats[BATTLE_STAT_MAG] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_MAG);
    entity->stats[BATTLE_STAT_SPR] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_SPR);
    entity->stats[BATTLE_STAT_SPD] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_SPD);
    entity->stats[BATTLE_STAT_EVA] = CalculateBattleEnemyModifiedStat(enemyEntry, enemyData, entity, BATTLE_ENEMY_STAT_FORMULA_EVA);
}

void RefreshBattleEnemyLevelStats(s32 entitySlotIndex) {
    BattleEntityData* enemyData;
    BattleEntity* entity;
    s32 maxHp;

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;
    entity = &g_battleSystem.entities[entitySlotIndex];

    SetBattleEnemyLevelTier(entitySlotIndex, entity->level);
    maxHp = CalculateBattleEnemyMaxHp(entity->level, enemyData);
    entity->maxHp = maxHp;

    if (maxHp < entity->currentHp) {
        entity->currentHp = maxHp;
    }

    RecalculateBattleEnemyStats(entitySlotIndex);
}

void ClearBattleEntitySlot(s32 entitySlotIndex) {
    s32 statusTimerIndex;
    BattleEntity* entity = &g_battleSystem.entities[entitySlotIndex];

    entity->comFileId    = BATTLE_INVALID_ENTITY_SLOT;
    entity->controlFlags = 0;
    entity->actionArguments.reservedItemIds[1]     = 0;
    entity->actionArguments.reservedItemIds[0]     = 0;
    entity->actionTarget.hpDisplay    = 0;
    entity->crisisLevel  = 0;
    entity->returnDamageAccumulator        = 0;
    entity->status      |= STATUS_KO;

    for (statusTimerIndex = 0; statusTimerIndex < BATTLE_STATUS_TIMER_SLOT_COUNT; statusTimerIndex++) {
        entity->statusTimers[statusTimerIndex] = BATTLE_STATUS_TIMER_INACTIVE;
    }
}

void ClearAllBattleEntitySlots(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        ClearBattleEntitySlot(entitySlotIndex);
    }
}

void RefreshBattleItemMenuTargeting(void) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
        g_battleItemAndEnemyTable.itemArgs[slotIndex].flags = 0;

        if (g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[slotIndex].id].attackFlags & ATTACK_FLAG_TARGET_KO) {
            g_battleItemAndEnemyTable.itemArgs[slotIndex].flags = BATTLE_COMMAND_ARGUMENT_FLAG_TARGETS_KNOCKED_OUT_ALLIES;
        }

        if (!(g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[slotIndex].id].attackFlags & ATTACK_FLAG_SELECTABLE)) {
            g_battleItemAndEnemyTable.itemArgs[slotIndex].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE;
        }

        g_battleItemAndEnemyTable.itemArgs[slotIndex].targetInfo = g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[slotIndex].id].targetInfo;
        g_battleItemAndEnemyTable.itemArgs[slotIndex].statusWindowFlags = g_kernel.battleItems[g_battleItemAndEnemyTable.itemArgs[slotIndex].id].statusWindowFlags;
    }
}

void PopulateBattleItemMenu(void) {
    BattleCommandArgument *itemEntry;
    s32 slotIndex;
    s32 itemId;

    for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
        g_battleItemAndEnemyTable.itemArgs[slotIndex].count = 0;
        g_battleItemAndEnemyTable.itemArgs[slotIndex].id    = 0;
    }

    for (slotIndex = 0; slotIndex < ITEM_SLOT_COUNT; slotIndex++) {
        itemId = g_gameState.mainData.itemSlots[slotIndex].id;

        if ((itemId != 0) && (itemId <= BATTLE_ITEM_COUNT)) {
            itemEntry = &g_battleItemAndEnemyTable.itemArgs[g_gameState.mainData.battleOrder[itemId - 1]];
            itemEntry->count = g_gameState.mainData.itemSlots[slotIndex].count;
            itemEntry->id = itemId;
        }
    }

    RefreshBattleItemMenuTargeting();
}

void ClearBattleActionQueue(s32 queueIndex) {
    s32 slotIndex;

    ResetBattleTaskLinks(&g_battleSystem.actionQueueLinks[queueIndex][0], &g_battleSystem.actionQueueHeads[queueIndex],
                  BATTLE_ACTION_TASK_SLOT_COUNT);

    for (slotIndex = 0; slotIndex < BATTLE_ACTION_TASK_SLOT_COUNT; slotIndex++) {
        ClearBattleQueuedActionSlot(slotIndex, queueIndex);
    }

    for (slotIndex = 0; slotIndex < BATTLE_CLEAR_PARTY_COMMAND_SLOT_COUNT; slotIndex++) {
        g_battleSystem.pendingPartyActions[slotIndex].actions[2].pending = 0;
        g_battleSystem.pendingPartyActions[slotIndex].actions[1].pending = 0;
        g_battleSystem.pendingPartyActions[slotIndex].actions[0].pending = 0;
    }
}

void PopulateBattleEnemyDrawOptions(void) {
    BattleEntityData* enemyData;
    s32 optionIndex;
    s32 enemyIndex;
    s32 magicOrGfId;
    BattleEnemyDrawSlot* drawOptions;

    for (enemyIndex = 0; enemyIndex < BATTLE_ENEMY_SLOT_COUNT; enemyIndex++) {
        if (g_battleSystem.entities[enemyIndex + BATTLE_PARTY_SLOT_COUNT].controlFlags & CTRL_ACTIVE) {
            enemyData = *g_battleSystem.entities[enemyIndex + BATTLE_PARTY_SLOT_COUNT].entityData;
            drawOptions = g_battleItemAndEnemyTable.enemyEntries[enemyIndex].drawSlots;

            for (optionIndex = 0; optionIndex < BATTLE_DRAW_OPTION_COUNT; optionIndex++) {
                magicOrGfId = enemyData->drawSets[g_battleItemAndEnemyTable.enemyEntries[enemyIndex].enemyLevelTier][optionIndex].magicOrGfId;
                if (magicOrGfId < BATTLE_GF_ID_BASE) {
                    drawOptions[optionIndex].magicOrGfId = magicOrGfId;
                    drawOptions[optionIndex].unk2 = 0;

                    if (IsBattleMagicKnown(drawOptions[optionIndex].magicOrGfId) == 0) {
                        drawOptions[optionIndex].flags |= BATTLE_DRAW_OPTION_HIDE_TEXT;
                    } else {
                        drawOptions[optionIndex].flags &= ~BATTLE_DRAW_OPTION_HIDE_TEXT;
                    }
                } else {
                    drawOptions[optionIndex].unk2 = 0;
                    if (!(g_gameState.gfs[magicOrGfId - BATTLE_GF_ID_BASE].exists & GF_EXISTS)) {
                        drawOptions[optionIndex].magicOrGfId = magicOrGfId;
                    } else {
                        drawOptions[optionIndex].magicOrGfId = 0;
                    }
                }
            }
        }
    }
}

void ClearBattleEnemyDrawOptionFlags(s32 enemySlotIndex) {
    BattleEnemyDrawSlot *drawOptions = g_battleItemAndEnemyTable.enemyEntries[enemySlotIndex - BATTLE_PARTY_SLOT_COUNT].drawSlots;
    s32 optionIndex;

    for (optionIndex = 0; optionIndex < BATTLE_DRAW_OPTION_COUNT; optionIndex++) {
        drawOptions[optionIndex].flags = 0;
    }
}

static void ClearBattleDrawFlagsForPresentEnemies(void) {
    s32 enemyIndex;

    for (enemyIndex = 0; enemyIndex < BATTLE_ENEMY_SLOT_COUNT; enemyIndex++) {
        if (g_battleSystem.entities[enemyIndex + BATTLE_PARTY_SLOT_COUNT].controlFlags & CTRL_ACTIVE) {
            ClearBattleEnemyDrawOptionFlags(enemyIndex + BATTLE_PARTY_SLOT_COUNT);
        }
    }
}

s32 IsBattleMagicStockUnavailable(s32 partySlotIndex, s32 magicId) {
    BattleCharData *character;
    s32 magicSlotIndex;

    character = &g_battleChars.chars[partySlotIndex];

    for (magicSlotIndex = 0; magicSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; magicSlotIndex++) {
        if (character->magicArgs[magicSlotIndex].id == magicId) {
            return character->magicArgs[magicSlotIndex].count == BATTLE_MAGIC_STOCK_LIMIT;
        }
    }

    for (magicSlotIndex = 0; magicSlotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; magicSlotIndex++) {
        if (character->magicArgs[magicSlotIndex].id == 0) {
            return 0;
        }
    }

    return 1;
}

void SetBattleCastCountChoice(BattleCharData *character, s32 choiceIndex, u8 commandId, s32 inheritMagicCommandFlags) {
    character->multicastChoices[choiceIndex].commandId = commandId;
    character->multicastChoices[choiceIndex].targetInfo = g_kernel.battleCommands[character->multicastChoices[choiceIndex].commandId].targetInfo;

    if (inheritMagicCommandFlags == 0) {
        character->multicastChoices[choiceIndex].subMenuFlags = character->abilityCommands[findCommandSlot(character, BATTLE_COMMAND_DOUBLE_ITEM)].subMenuFlags;
        character->multicastChoices[choiceIndex].flags = character->abilityCommands[findCommandSlot(character, BATTLE_COMMAND_DOUBLE_ITEM)].flags;
    } else {
        character->multicastChoices[choiceIndex].subMenuFlags = character->abilityCommands[findCommandSlot(character, BATTLE_COMMAND_MAGIC)].subMenuFlags;
        character->multicastChoices[choiceIndex].flags = character->abilityCommands[findCommandSlot(character, BATTLE_COMMAND_MAGIC)].flags;
    }
}

s32 BuildBattleSingleOrDoubleCastChoices(s32 partySlotIndex) {
    BattleCharData *character = &g_battleChars.chars[partySlotIndex];

    SetBattleCastCountChoice(character, 0, BATTLE_COMMAND_SINGLE, 0);
    SetBattleCastCountChoice(character, 1, BATTLE_COMMAND_DOUBLE, 0);
    SetBattleCastCountChoice(character, 2, BATTLE_COMMAND_NONE, 0);

    return 2;
}

s32 BuildBattleMulticastStatusChoices(s32 partySlotIndex) {
    BattleCharData *character;

    character = &g_battleChars.chars[partySlotIndex];
    SetBattleCastCountChoice(character, 2, BATTLE_COMMAND_NONE, 1);

    switch (character->battleStatus & (BATTLE_STATUS_DOUBLE | BATTLE_STATUS_TRIPLE)) {
        case 0:
            return 0;

        case BATTLE_STATUS_DOUBLE | BATTLE_STATUS_TRIPLE:
            SetBattleCastCountChoice(character, 0, BATTLE_COMMAND_SINGLE, 1);
            SetBattleCastCountChoice(character, 1, BATTLE_COMMAND_DOUBLE, 1);
            SetBattleCastCountChoice(character, 2, BATTLE_COMMAND_TRIPLE, 1);
            return 3;

        case BATTLE_STATUS_DOUBLE:
            SetBattleCastCountChoice(character, 0, BATTLE_COMMAND_SINGLE, 1);
            SetBattleCastCountChoice(character, 1, BATTLE_COMMAND_DOUBLE, 1);
            return 2;

        case BATTLE_STATUS_TRIPLE:
            SetBattleCastCountChoice(character, 0, BATTLE_COMMAND_SINGLE, 1);
            SetBattleCastCountChoice(character, 1, BATTLE_COMMAND_TRIPLE, 1);
            return 2;
    }
}

void RefreshBattleDrawJunctionMarkers(s32 partySlotIndex, s32 sourceSlotIndex) {
    BattleEnemyRuntimeEntry *sourceOptions;
    s32 optionIndex;

    if (g_battleSystem.entities[sourceSlotIndex].controlFlags & CTRL_ACTIVE) {
        for (optionIndex = 0; optionIndex < BATTLE_DRAW_OPTION_COUNT; optionIndex++) {
            sourceOptions = &g_battleItemAndEnemyTable.enemyEntries[sourceSlotIndex - BATTLE_PARTY_SLOT_COUNT];
            if (sourceOptions->drawSlots[optionIndex].magicOrGfId < BATTLE_GF_ID_BASE) {
                if (hasJunctionedAbility(partySlotIndex, sourceOptions->drawSlots[optionIndex].magicOrGfId) != 0) {
                    sourceOptions->drawSlots[optionIndex].flags |= BATTLE_DRAW_OPTION_SHOW_MARKER;
                } else {
                    sourceOptions->drawSlots[optionIndex].flags &= ~BATTLE_DRAW_OPTION_SHOW_MARKER;
                }
            }
        }
    }
}

void BuildBattleDrawStockAndCastChoices(s32 partySlotIndex, s32 magicOrGfId) {
    BattleCharData *character;

    character = &g_battleChars.chars[partySlotIndex];
    character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].commandId = BATTLE_COMMAND_STOCK;
    character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].subMenuFlags = g_kernel.battleCommands[BATTLE_COMMAND_STOCK].subMenuFlags;
    character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].targetInfo = g_kernel.battleCommands[BATTLE_COMMAND_STOCK].targetInfo;
    character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].flags = 0;

    if (magicOrGfId < BATTLE_GF_ID_BASE) {
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].commandId = BATTLE_COMMAND_CAST;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].subMenuFlags = g_kernel.magic[magicOrGfId].statusWindowFlags;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].targetInfo = g_kernel.magic[magicOrGfId].targetInfo;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].flags = 0;

        if (g_kernel.magic[magicOrGfId].attackFlags & ATTACK_FLAG_TARGET_KO) {
            character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].flags = BATTLE_COMMAND_FLAG_TARGETS_KNOCKED_OUT_ALLIES;

            if (g_kernel.magic[magicOrGfId].attackFlags & ATTACK_FLAG_TARGET_KO) {
                character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].flags |= BATTLE_COMMAND_FLAG_TARGETS_KNOCKED_OUT_ALLIES;
            }
        }

        if (IsBattleMagicStockUnavailable(partySlotIndex, magicOrGfId) != 0) {
            character->drawChoices[BATTLE_DRAW_STOCK_CHOICE_INDEX].flags |= BATTLE_COMMAND_FLAG_UNAVAILABLE;
        }
    } else {
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].commandId = BATTLE_COMMAND_CAST;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].subMenuFlags = 0;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].targetInfo = 0;
        character->drawChoices[BATTLE_DRAW_CAST_CHOICE_INDEX].flags = BATTLE_COMMAND_FLAG_UNAVAILABLE;
    }
}

static void SetBattleGuestLimitBreakMenuEntry(BattleCharData *character, s32 guestLimitIndex) {
    character->limitBreakArgs[0].id = guestLimitIndex;
    character->limitBreakArgs[0].statusWindowFlags = g_kernel.tempLimitBreaks[guestLimitIndex].statusWindowFlags;
    character->limitBreakArgs[0].targetInfo = g_kernel.tempLimitBreaks[guestLimitIndex].targetInfo;
    character->limitBreakArgs[0].flags = 0;
    character->limitBreakArgs[0].count = 1;

    if (g_kernel.tempLimitBreaks[guestLimitIndex].attackFlags & ATTACK_FLAG_TARGET_KO) {
        character->limitBreakArgs[0].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_TARGETS_KNOCKED_OUT_ALLIES;
    }
}

static s32 BuildQuistisBlueMagicMenuEntries(BattleCharData *character) {
    s32 learnedSpellMask;
    s32 spellIndex;
    s32 entryCount;

    entryCount = 0;
    learnedSpellMask = 1;

    for (spellIndex = 0; spellIndex < QUISTIS_BLUE_MAGIC_COUNT; spellIndex++) {
        if (g_gameState.mainData.limitBreaks.quistisLimits & learnedSpellMask) {
            character->limitBreakArgs[entryCount].id = spellIndex;
            character->limitBreakArgs[entryCount].statusWindowFlags = g_kernel.blueMagic[spellIndex].statusWindowFlags;
            character->limitBreakArgs[entryCount].targetInfo = g_kernel.blueMagic[spellIndex].targetInfo;
            character->limitBreakArgs[entryCount].flags = 0;
            character->limitBreakArgs[entryCount].count = 1;
            character->limitBreakArgs[entryCount].flags &= ~BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY;

            if (g_kernel.blueMagic[spellIndex].attackFlags & ATTACK_FLAG_TARGET_KO) {
                character->limitBreakArgs[entryCount].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_TARGETS_KNOCKED_OUT_ALLIES;
            }

            entryCount++;
        }

        learnedSpellMask <<= 1;
    }

    return entryCount;
}

static void SetRinoaLimitBreakMenuEntry(BattleCharData *character, s32 limitBreakId, s32 entryIndex) {
    character->limitBreakArgs[entryIndex].id = limitBreakId;
    character->limitBreakArgs[entryIndex].statusWindowFlags = g_kernel.rinoaLimitBreaks1[limitBreakId].statusWindowFlags;
    character->limitBreakArgs[entryIndex].targetInfo = g_kernel.rinoaLimitBreaks1[limitBreakId].targetInfo;
    character->limitBreakArgs[entryIndex].flags = 0;
    character->limitBreakArgs[entryIndex].count = 1;
}

static s32 BuildRinoaLimitBreakMenuEntries(BattleCharData *character) {
    s32 entryCount = 0;

    if (!(g_gameState.mainData.partyLockFlag & PARTY_LOCK_FLAG_10)) {
        entryCount++;
        SetRinoaLimitBreakMenuEntry(character, RINOA_LIMIT_RANDOM_COMBINE, 0);
    }

    if (g_gameState.mainData.partyLockFlag & PARTY_LOCK_FLAG_20) {
        SetRinoaLimitBreakMenuEntry(character, RINOA_LIMIT_FIXED_COMBINE, entryCount++);
    }

    return entryCount;
}

s32 BuildSelphieSlotsMenuEntries(BattleCharData *character) {
    character->limitBreakArgs[0].id = SELPHIE_SLOTS_CAST_COUNT_LABEL_TEXT_ID;
    character->limitBreakArgs[1].id = SELPHIE_SLOTS_DO_OVER_TEXT_ID;
    character->limitBreakArgs[2].id = SELPHIE_SLOTS_CAST_TEXT_ID;

    return SELPHIE_SLOTS_MENU_ENTRY_COUNT;
}

void RollSelphieSlotsSpellAndCastCount(u8 *spellId, u8 *castCount) {
    s32 partySlotIndex;
    s32 slotColumn;
    s32 slotRoll;
    s32 slotRow;
    s32 slotSetIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleChars.chars[partySlotIndex].characterId == CHAR_SELPHIE) {
            break;
        }
    }

    slotColumn = (g_battleSystem.entities[partySlotIndex].level / SELPHIE_SLOTS_LEVEL_STEP) +
                 (NextBattleRandomByte() % SELPHIE_SLOTS_COLUMN_VARIANTS) +
                 g_battleSystem.entities[partySlotIndex].crisisLevel - 1;
    slotRoll = NextBattleRandomByte();

    if (slotRoll < SELPHIE_SLOTS_ROW_1_START) {
        slotRow = 0;
    } else if (slotRoll < SELPHIE_SLOTS_ROW_2_START) {
        slotRow = 1;
    } else if (slotRoll < SELPHIE_SLOTS_ROW_3_START) {
        slotRow = 2;
    } else if (slotRoll < SELPHIE_SLOTS_ROW_4_START) {
        slotRow = 3;
    } else {
        slotRow = 4;
    }

    slotSetIndex = g_kernel.slotArray[slotRow][slotColumn];
    slotRoll = NextBattleRandomByte() % SELPHIE_SLOTS_SPELLS_PER_SET;

    g_battleSystem.selphieSlotsSpellId = *spellId = g_kernel.slotSets[slotSetIndex][slotRoll].magicId;
    g_battleSystem.selphieSlotsCastCount = *castCount =
        (NextBattleRandomByte() % g_kernel.slotSets[slotSetIndex][slotRoll].count) + 1;
}

s32 GetBattleInventoryItemCount(s32 itemId) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < ITEM_SLOT_COUNT; slotIndex++) {
        if (g_gameState.mainData.itemSlots[slotIndex].id == itemId) {
            return g_gameState.mainData.itemSlots[slotIndex].count;
        }
    }

    return 0;
}

static s32 BuildIrvineShotAmmoMenuEntries(BattleCharData *character) {
    s32 ammoIndex;
    u16 learnedAmmoMask;
    s32 entryCount;
    s32 ammoCount;
    s32 ammoItemId;

    entryCount = 0;
    learnedAmmoMask = 1;
    ammoItemId = IRVINE_SHOT_FIRST_AMMO_ITEM_ID;

    for (ammoIndex = 0; ammoIndex < IRVINE_SHOT_AMMO_TYPE_COUNT; ammoIndex++) {
        ammoCount = GetBattleInventoryItemCount(ammoItemId);
        if ((g_gameState.mainData.limitBreaks.irvineLimits & learnedAmmoMask) || (ammoCount != 0)) {
            character->limitBreakArgs[entryCount].id = ammoItemId;
            character->limitBreakArgs[entryCount].statusWindowFlags = STATUS_WINDOW_NO_PARTY_BOX;
            character->limitBreakArgs[entryCount].targetInfo = g_kernel.battleCommands[BATTLE_COMMAND_SHOT].targetInfo;
            character->limitBreakArgs[entryCount].flags = 0;
            character->limitBreakArgs[entryCount].count = ammoCount;
            character->limitBreakArgs[entryCount].flags &= ~BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY;

            if (ammoCount == 0) {
                character->limitBreakArgs[entryCount].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE;
            }

            entryCount++;
        }

        ammoItemId++;
        learnedAmmoMask <<= 1;
    }

    return entryCount;
}

s32 BuildBattleLimitBreakMenuEntries(s32 partySlotIndex) {
    BattleCharData *character;
    s32 entryIndex;

    character = &g_battleChars.chars[partySlotIndex];

    for (entryIndex = 0; entryIndex < BATTLE_LIMIT_BREAK_MENU_CAPACITY; entryIndex++) {
        character->limitBreakArgs[entryIndex].flags = 0;
        character->limitBreakArgs[entryIndex].count = 0;
        character->limitBreakArgs[entryIndex].targetInfo = 0;
        character->limitBreakArgs[entryIndex].statusWindowFlags = 0;
        character->limitBreakArgs[entryIndex].id = 0;
        character->limitBreakArgs[entryIndex].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY;
    }

    switch (character->characterId) {
        case CHAR_SQUALL:
        case CHAR_ZELL:
            return 0;

        case CHAR_IRVINE:
            return BuildIrvineShotAmmoMenuEntries(character);

        case CHAR_QUISTIS:
            return BuildQuistisBlueMagicMenuEntries(character);

        case CHAR_RINOA:
            return BuildRinoaLimitBreakMenuEntries(character);

        case CHAR_SELPHIE:
            return BuildSelphieSlotsMenuEntries(character);

        case CHAR_SEIFER:
            SetBattleGuestLimitBreakMenuEntry(character, BATTLE_GUEST_LIMIT_NO_MERCY);
            return 1;

        case CHAR_EDEA:
            SetBattleGuestLimitBreakMenuEntry(character, BATTLE_GUEST_LIMIT_ICE_STRIKE);
            return 1;

        case CHAR_LAGUNA:
            SetBattleGuestLimitBreakMenuEntry(character, BATTLE_GUEST_LIMIT_DESPERADO);
            return 1;

        case CHAR_KIROS:
            SetBattleGuestLimitBreakMenuEntry(character, BATTLE_GUEST_LIMIT_BLOOD_PAIN);
            return 1;

        case CHAR_WARD:
            SetBattleGuestLimitBreakMenuEntry(character, BATTLE_GUEST_LIMIT_MASSIVE_ANCHOR);
            return 1;
    }
}

void ClearBattleExperienceRewards(void) {
    s32 rewardIndex;

    for (rewardIndex = 0; rewardIndex < BATTLE_PARTY_SLOT_COUNT; rewardIndex++) {
        g_battleChars.killBonusExp[rewardIndex] = 0;
        g_battleChars.sharedExp[rewardIndex] = 0;
    }

    for (rewardIndex = 0; rewardIndex < GF_COUNT; rewardIndex++) {
        g_battleChars.gfKillBonusExp[rewardIndex] = 0;
        g_battleChars.gfSharedExp[rewardIndex] = 0;
    }
}

void ClearBattleRewards(void) {
    s32 rewardIndex;

    ClearBattleExperienceRewards();

    for (rewardIndex = 0; rewardIndex < GF_COUNT; rewardIndex++) {
        g_battleChars.gfAp[rewardIndex] = 0;
    }

    for (rewardIndex = 0; rewardIndex < BATTLE_ITEM_DROP_CAPACITY; rewardIndex++) {
        g_battleChars.itemDrops[rewardIndex].quantity = 0;
        g_battleChars.itemDrops[rewardIndex].itemId = 0;
    }

    for (rewardIndex = 0; rewardIndex < BATTLE_CARD_REWARD_CAPACITY; rewardIndex++) {
        g_battleChars.cardRewardIds[rewardIndex] = BATTLE_CARD_ID_NONE;
    }
}

s32 IsItemInBattleMenu(s32 itemId) {
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
        if (g_battleItemAndEnemyTable.itemArgs[slotIndex].id == itemId) {
            return 1;
        }
    }

    return 0;
}

void UseBattleAutoPotionItem(s32 actorSlotIndex, s32 itemId) {
    PrepareAndResolveImmediateBattleAction(actorSlotIndex, BATTLE_COMMAND_ITEM, itemId, (u16)GetBattleEntitySlotMask(actorSlotIndex));
    AdjustBattleItemMenuCount(itemId, BATTLE_ITEM_MENU_CONSUME);

    if (GetBattleItemMenuCount(itemId) == 0) {
        ClearBattleInventoryItem(itemId);
    }
}

void TryUseBattleAutoPotion(s32 actorSlotIndex) {
    s32 missingHp;

    if (g_battleSystem.entities[actorSlotIndex].status & STATUS_HP_LOW) {
        missingHp = g_battleSystem.entities[actorSlotIndex].maxHp - g_battleSystem.entities[actorSlotIndex].currentHp;
        if (missingHp <= BATTLE_AUTO_POTION_MINIMUM_MISSING_HP) {
            return;
        }

        if (missingHp > BATTLE_AUTO_POTION_HIGH_MISSING_HP) {
            if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_HI_POTION) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_HI_POTION);
            }

            else if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_POTION) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_POTION);
            }

            else if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_POTION_PLUS) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_POTION_PLUS);
            }

            else if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_HI_POTION_PLUS) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_HI_POTION_PLUS);
            }

            else if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_X_POTION) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_X_POTION);
            }

            else if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_ELIXIR) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_ELIXIR);
            }
        }

        else {
            if (IsItemInBattleMenu(BATTLE_AUTO_POTION_ITEM_ID_POTION) != 0) {
                UseBattleAutoPotionItem(actorSlotIndex, BATTLE_AUTO_POTION_ITEM_ID_POTION);
            }
        }
    }
}

u16 ResolveBattleNonJunctionableGfAttackTargetMask(s32 attackId) {
    return SelectBattleTargetMaskFromPartyPerspective(g_kernel.nonJunctionableGfAttacks[attackId].targetInfo) |
           BuildBattleActionTargetModifierFlags(g_kernel.nonJunctionableGfAttacks[attackId].targetInfo);
}

u8 *ResolveBattleAiMessage(u16 messageOffset, u8 *messageData) {
    if (messageOffset == BATTLE_AI_MESSAGE_OFFSET_NONE) {
        return g_battleEmptyAiMessage;
    }

    return GET_OFFSET(u8, messageData, messageOffset);
}

/** Returns a roll from zero through exclusiveUpperBound - 1. */
s32 GetBattleRandomBelow(s32 exclusiveUpperBound) {
    return NextBattleRandomByte() % exclusiveUpperBound;
}

void ClearSharedBattleAiVariables(void) {
    s32 variableIndex;

    for (variableIndex = 0; variableIndex < BATTLE_AI_VARIABLE_COUNT; variableIndex++) {
        g_battleSystem.sharedAiVariables[variableIndex] = 0;
    }
}

s32 GetBattleEntitySlotMask(s32 entitySlotIndex) {
    return (u16)(1 << entitySlotIndex);
}

s32 SelectRandomBattlePartyTargetMask(void) {
    s32 partySlotIndex;

    if (FindFirstUndefeatedBattlePartySlot() == BATTLE_AI_INVALID_SLOT) {
        return 0;
    }

    do {
        partySlotIndex = GetBattleRandomBelow(BATTLE_PARTY_SLOT_COUNT);
    } while (g_battleSystem.entities[partySlotIndex].status & STATUS_KO);

    return (u16)(1 << partySlotIndex);
}

s32 SelectRandomBattleEnemyTargetMask(void) {
    s32 enemySlotIndex;

    if (FindFirstUndefeatedBattleEnemySlot() == BATTLE_AI_INVALID_SLOT) {
        return 1 << BATTLE_PARTY_SLOT_COUNT;
    }

    do {
        enemySlotIndex = GetBattleRandomBelow(BATTLE_ENEMY_SLOT_COUNT) + BATTLE_PARTY_SLOT_COUNT;
    } while (g_battleSystem.entities[enemySlotIndex].status & STATUS_KO);

    return (u16)(1 << enemySlotIndex);
}

s32 GetBattleLastAttackerTargetMask(s32 entitySlotIndex) {
    return (u16)(1 << g_battleSystem.entities[entitySlotIndex].lastAttackerSlotIndex);
}

void InvertBattleAiTargetEligibility(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        g_battleAiTargetEligibility[entitySlotIndex] = ~g_battleAiTargetEligibility[entitySlotIndex] & 1;
    }
}

void SetBattleAiTargetEligibilityByGender(s32 genderFilter) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_FEMALE) {
            g_battleAiTargetEligibility[entitySlotIndex] = 1;
        }

        else {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }

    if (genderFilter == BATTLE_AI_TARGET_FILTER_MALE) {
        InvertBattleAiTargetEligibility();
    }
}

void SetBattleAiTargetEligibilityByStatus(s32 statusBitIndex) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (statusBitIndex < BATTLE_PERSISTENT_STATUS_BIT_COUNT) {
            if ((g_battleSystem.entities[entitySlotIndex].status >> statusBitIndex) & 1) {
                g_battleAiTargetEligibility[entitySlotIndex] = 1;
            }

            else {
                g_battleAiTargetEligibility[entitySlotIndex] = 0;
            }
        }

        else {
            s32 battleStatusMask = 1 << (statusBitIndex - BATTLE_PERSISTENT_STATUS_BIT_COUNT);
            if (g_battleSystem.entities[entitySlotIndex].flags & battleStatusMask) {
                g_battleAiTargetEligibility[entitySlotIndex] = 1;
            }

            else {
                g_battleAiTargetEligibility[entitySlotIndex] = 0;
            }
        }
    }
}

void SetBattleAiTargetComparisonRange(s32 targetGroup) {
    switch (targetGroup) {
        case BATTLE_AI_TARGET_GROUP_PARTY:
            g_battleAiTargetComparisonFirstSlot = 0;
            g_battleAiTargetComparisonEndSlot = BATTLE_PARTY_SLOT_COUNT;
            break;

        case BATTLE_AI_TARGET_GROUP_ENEMIES:
            g_battleAiTargetComparisonFirstSlot = BATTLE_PARTY_SLOT_COUNT;
            g_battleAiTargetComparisonEndSlot = BATTLE_ENTITY_SLOT_COUNT;
            break;

        default:
            g_battleAiTargetComparisonFirstSlot = 0;
            g_battleAiTargetComparisonEndSlot = BATTLE_ENTITY_SLOT_COUNT;
            break;
    }
}

void SetBattleAiTargetEligibilityByExtremeStat(s32 targetFilter, s32 targetGroup) {
    s32 entitySlotIndex;
    s32 extremeStatValue;
    s32 statIndex;

    SetBattleAiTargetComparisonRange(targetGroup);

    if (targetFilter < BATTLE_AI_TARGET_FILTER_LOWEST_STAT_BASE) {
        extremeStatValue = 0;
        statIndex = targetFilter - BATTLE_AI_TARGET_FILTER_HIGHEST_STAT_BASE;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                const u8 *entityStats = g_battleSystem.entities[entitySlotIndex].stats;
                if (extremeStatValue < entityStats[statIndex]) {
                    extremeStatValue = entityStats[statIndex];
                }
            }
        }
    }

    else {
        extremeStatValue = BATTLE_AI_TARGET_MAXIMUM_BYTE_STAT;
        statIndex = targetFilter - BATTLE_AI_TARGET_FILTER_LOWEST_STAT_BASE;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                const u8 *entityStats = g_battleSystem.entities[entitySlotIndex].stats;
                if (entityStats[statIndex] < extremeStatValue) {
                    extremeStatValue = entityStats[statIndex];
                }
            }
        }
    }

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        const u8 *entityStats = g_battleSystem.entities[entitySlotIndex].stats;
        if (extremeStatValue == entityStats[statIndex]) {
            g_battleAiTargetEligibility[entitySlotIndex] = 1;
        }

        else {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }
}

void SetBattleAiTargetEligibilityByExtremeElementalDefense(s32 targetFilter, s32 targetGroup) {
    s32 entitySlotIndex;
    u16 extremeElementalDefense;
    s32 elementIndex;

    SetBattleAiTargetComparisonRange(targetGroup);

    if (targetFilter < BATTLE_AI_TARGET_FILTER_LOWEST_ELEMENTAL_DEFENSE_BASE) {
        extremeElementalDefense = 0;
        elementIndex = targetFilter - BATTLE_AI_TARGET_FILTER_HIGHEST_ELEMENTAL_DEFENSE_BASE;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
                extremeElementalDefense < g_battleSystem.entities[entitySlotIndex].elementalDefense[elementIndex]) {
                extremeElementalDefense = g_battleSystem.entities[entitySlotIndex].elementalDefense[elementIndex];
            }
        }
    }

    else {
        extremeElementalDefense = BATTLE_AI_TARGET_MAXIMUM_ELEMENTAL_DEFENSE;
        elementIndex = targetFilter - BATTLE_AI_TARGET_FILTER_LOWEST_ELEMENTAL_DEFENSE_BASE;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
                g_battleSystem.entities[entitySlotIndex].elementalDefense[elementIndex] < extremeElementalDefense) {
                extremeElementalDefense = g_battleSystem.entities[entitySlotIndex].elementalDefense[elementIndex];
            }
        }
    }

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (extremeElementalDefense == g_battleSystem.entities[entitySlotIndex].elementalDefense[elementIndex]) {
            g_battleAiTargetEligibility[entitySlotIndex] = 1;
        }

        else {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }
}

void SetBattleAiTargetEligibilityByExtremeCurrentHp(s32 targetFilter, s32 targetGroup) {
    s32 entitySlotIndex;
    s32 extremeCurrentHp;

    SetBattleAiTargetComparisonRange(targetGroup);

    if (targetFilter == BATTLE_AI_TARGET_FILTER_HIGHEST_CURRENT_HP) {
        extremeCurrentHp = 0;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
                extremeCurrentHp < g_battleSystem.entities[entitySlotIndex].currentHp) {
                extremeCurrentHp = g_battleSystem.entities[entitySlotIndex].currentHp;
            }
        }
    }

    else {
        extremeCurrentHp = BATTLE_AI_TARGET_MAXIMUM_CURRENT_HP_SEARCH;
        for (entitySlotIndex = g_battleAiTargetComparisonFirstSlot; entitySlotIndex < g_battleAiTargetComparisonEndSlot; entitySlotIndex++) {
            if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
                (g_battleSystem.entities[entitySlotIndex].currentHp < extremeCurrentHp) && (g_battleSystem.entities[entitySlotIndex].currentHp != 0)) {
                extremeCurrentHp = g_battleSystem.entities[entitySlotIndex].currentHp;
            }
        }
    }

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (extremeCurrentHp == g_battleSystem.entities[entitySlotIndex].currentHp) {
            g_battleAiTargetEligibility[entitySlotIndex] = 1;
        }

        else {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }
}

void ExcludeInactiveBattleAiTargets(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE)) {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }
}

void ExcludeInactiveOrKnockedOutBattleAiTargets(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) || (g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
            g_battleAiTargetEligibility[entitySlotIndex] = 0;
        }
    }
}
