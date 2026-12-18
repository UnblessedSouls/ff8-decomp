#include "common.h"
#include "ability.h"
#include "gamestate.h"
#include "battle.h"
#include "battle/bc_object10.h"
#include "battle/bc_object9.h"
#include "battle/bc_object7.h"
#include "kernel.h"
#include "game.h"
#include "battle/bc_object2.h"
#include "battle/bc_object3.h"
#include "battle/bc_object4.h"
#include "battle/bc_object12.h"
#include "battle/bc_object17.h"
#include "battle/bc_object21.h"
#include "battle/bc_object22.h"

/**
 * @file bc_object3.c
 * @brief Prepares battle actions and commits their effects to targets.
 *
 * Handles target masks and Cover, ATB and turn readiness, Limit Break setup, and GF summon countdowns.
 */

typedef union {
    u8 targetSlotIndex;
    u8 drawQuantity;
    u8 obtainedGfIndex;
} BattleActionPreparationByte;

enum {
    BATTLE_ACTION_ALL_SLOTS_MASK = 0xFF,
    BATTLE_ACTION_ENEMY_SLOTS_MASK = BATTLE_ACTION_ALL_SLOTS_MASK & ~BATTLE_PARTY_TARGET_MASK,
    BATTLE_ACTION_TARGET_MASK_SEARCH_BITS = 8
};

enum {
    BATTLE_CRISIS_STAT_SCALE = 10,
    BATTLE_CRISIS_BASE_WEIGHT = 1600,
    BATTLE_CRISIS_KNOCKED_OUT_PARTY_WEIGHT = 200,
    BATTLE_CRISIS_RANDOM_DIVISOR_BASE = 160,
    BATTLE_CRISIS_RESULT_BIAS = 4,
    BATTLE_CRISIS_MAX_LEVEL = 4,
    BATTLE_RENZOKUKEN_FINISHER_CHANCE_PER_CRISIS_LEVEL = 60
};

enum {
    BATTLE_COVER_FIRST_SLOT = 0,
    BATTLE_COVER_MIDDLE_SLOT = 1,
    BATTLE_COVER_LAST_SLOT = 2,
    BATTLE_COVER_TIE_THRESHOLD = 128,
    BATTLE_COVER_EMPTY_SLOT = 0xFE
};

enum {
    BATTLE_BOKO_NOT_ACQUIRED = 0,
    BATTLE_BOKO_AWAY = 1,
    BATTLE_BOKO_ATTACK_AVAILABLE = 2,
    BATTLE_BOKO_ATTACK_ID_BASE = 2,
    BATTLE_ITEM_ID_BOKO_SUMMON = 30,
    BATTLE_ITEM_ATTACK_TYPE_GF_SUMMON = 14,
    BATTLE_BOKO_NOT_ACQUIRED_ABILITY_ID = 0xFFF8,
    BATTLE_BOKO_AWAY_ABILITY_ID = 0xFFF9,
    BATTLE_BOKO_NOT_ACQUIRED_MESSAGE = 0x37,
    BATTLE_BOKO_AWAY_MESSAGE = 0x38,
    BATTLE_MINIMOG_UNAVAILABLE = 0,
    BATTLE_MINIMOG_INSUFFICIENT_GIL = 1,
    BATTLE_MINIMOG_READY = 2,
    BATTLE_MINIMOG_GIL_PER_LEVEL = 100,
    BATTLE_MINIMOG_MIN_HEALING_PERCENT = 1,
    BATTLE_MINIMOG_UNAVAILABLE_MESSAGE = 0x48,
    BATTLE_MINIMOG_INSUFFICIENT_GIL_MESSAGE = 0x35,
    BATTLE_RENZOKUKEN_EFFECT_ROLL_MAX = 2,
    BATTLE_PARTY_STATUS_SNAPSHOT_MASK = 0x030E7FFF,
    BATTLE_DEFERRED_ACTION_QUEUE_BANK = 2,
    BATTLE_EXECUTING_ACTION_QUEUE_BANK = 1,
    BATTLE_ACTION_QUEUE_FOLLOW_UP_ENTRY = 1
};

enum {
    BATTLE_FAILED_ACTION_ABILITY_ID = 9,
    BATTLE_FAILED_ACTION_SEQUENCE_ID = 10
};

enum {
    BATTLE_PETRIFY_PERSISTENT_STATUS_CLEAR_MASK = 0x7A,
    BATTLE_PETRIFY_TEMPORARY_STATUS_CLEAR_MASK = 0x030E77FF,
    BATTLE_INVINCIBILITY_PERSISTENT_STATUS_CLEAR_MASK = 0x7E,
    BATTLE_INVINCIBILITY_TEMPORARY_STATUS_CLEAR_MASK = 0x0180560D,
    BATTLE_DEFEAT_PERSISTENT_STATUS_CLEAR_MASK = 0x37E,
    BATTLE_DEFEAT_TEMPORARY_STATUS_CLEAR_MASK = 0x038E7FFF
};

enum {
    BATTLE_ENEMY_SLOT_FIRST = 3,
    BATTLE_ATTACK_REACTION_TYPE_MASK = 0x03,
    BATTLE_ACTION_EFFECT_REACTION_MASK = BATTLE_RESULT_EFFECT_DEFENSE_MASK | BATTLE_RESULT_EFFECT_ENEMY_DEATH
};

enum {
    BATTLE_ENTITY_CONTROL_DEFEAT_RECORDED = 0x40000,
    BATTLE_ACTION_EFFECT_PARTY_DEATH_MASK = BATTLE_RESULT_EFFECT_REFRESH_TARGET_MASKS | BATTLE_RESULT_EFFECT_DEATH_REACTION
};

enum {
    BATTLE_ATB_BASE_TIME = 4000,
    BATTLE_ATB_SPEED_BONUS = 30,
    BATTLE_ATB_NORMAL_RATE = 10,
    BATTLE_ATB_HASTE_RATE = 15,
    BATTLE_ATB_SLOW_RATE = 5,
    BATTLE_GF_SUMMON_DELAY_SCALE = 4,
    BATTLE_GF_SUMMON_NORMAL_TICK = 2,
    BATTLE_GF_SUMMON_HASTE_TICK = 3,
    BATTLE_GF_SUMMON_SLOW_TICK = 1,
    BATTLE_STARTING_ATB_RANDOM_MASK = 0x7F,
    BATTLE_STARTING_ATB_SPEED_DIVISOR = 4,
    BATTLE_ATB_PERCENT_DIVISOR = 100,
    BATTLE_STARTING_ATB_ROLL_BIAS = 34
};

enum {
    BATTLE_PENDING_ACTION_READY = 1
};

enum {
    BATTLE_COMBINE_FIXED_COMMAND_ARGUMENT = 1,
    BATTLE_COMBINE_FIXED_ATTACK_INDEX = 4,
    BATTLE_ANGELO_ATTACK_MASK_SHIFT = 4
};

enum {
    BATTLE_TARGET_FLAG_SELECT_RANDOM = 0x01,
    BATTLE_TARGET_FLAG_INCLUDE_KNOCKED_OUT_PARTY = 0x02,
    BATTLE_TARGET_FLAG_BLOCK_COVER = 0x04,
    BATTLE_PACKED_TARGET_MASK = 0x1FFF,
    BATTLE_PACKED_TARGET_FLAG_MASK = 0xE000,
    BATTLE_PACKED_TARGET_FLAG_SHIFT = 13,
    BATTLE_BIT_INDEX_MASK_WIDTH = 16
};

static s32 CanBattlePartyMemberCoverByStatus(s32 partySlotIndex);
static s32 GetBattleCoverCandidateSlot(s32 partySlotIndex);
static s32 SelectBattleCoveringPartyMember(s32 targetSlotIndex);
static u16 RedirectBattleEnemyAttackTargetForCover(s32 hitCount, u16 targetMask);
static void MarkBattlePartyActorActionReady(u32 actorSlotIndex);
static void RecordBattleAiReactionTrigger(s32 targetSlotIndex, s8 aiScriptType);
static void RecordBattlePrimaryDamageFlag(s32 hpAmount, s32 outcomeFlags, s32 isSecondaryResult, s32 targetSlotIndex);
static void UpdateBattleEntityAtbAndRequestTurn(s32 entitySlotIndex);
static void TickBattleGfSummonTimers(void);
static s32 AdvanceBattleEntityAtb(s32 entitySlotIndex);
static void DisableDefeatedBattleGfCommand(s32 partySlotIndex, s32 gfId);


void ClearBattlePartyTurnReadiness(s32 partySlotIndex) {
    g_battleSystem.entities[partySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_TURN_REQUESTED;
    g_battleSystem.entities[partySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED;
    QueueBattlePartyMemberNotReady(partySlotIndex);
}

void ResetBattlePartyTurnAndAtb(s32 partySlotIndex) {
    ClearBattlePartyTurnReadiness(partySlotIndex);
    RemoveBattleQueuedActionsForActor(partySlotIndex);

    g_battleSystem.entities[partySlotIndex].curAtb = 0;
    g_battleChars.chars[partySlotIndex].currentAtb = g_battleSystem.entities[partySlotIndex].curAtb;
}

void UpdateBattleGfSummonForStatus(s32 partySlotIndex, u16 persistentStatus, s32 battleStatus) {
    if (battleStatus & BATTLE_STATUS_GF_SUMMONING) {
        if (g_battleChars.chars[partySlotIndex].summoningCurrentHp == 0 ||
            (persistentStatus & (STATUS_KO | STATUS_PETRIFY | STATUS_SILENCE | STATUS_BERSERK)) ||
            (battleStatus & (BATTLE_STATUS_CONFUSE | BATTLE_STATUS_EJECT))) {
            g_battleSystem.entities[partySlotIndex].flags &= ~BATTLE_STATUS_GF_SUMMONING;
            g_battleSystem.entities[partySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED;
            return;
        }

        if (battleStatus & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) {
            g_battleSystem.entities[partySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED;
            return;
        }

        g_battleSystem.entities[partySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED;
    }
}

void ApplyBattlePartyMemberStatusChanges(s32 partySlotIndex, u16 persistentStatus, s32 battleStatus) {
    UpdateBattleGfSummonForStatus(partySlotIndex, persistentStatus, battleStatus);

    if (((persistentStatus & STATUS_PETRIFY) ||
         (battleStatus & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP))) &&
        CountBattleQueuedActionsForActor(partySlotIndex) == 0 &&
        !(battleStatus & BATTLE_STATUS_GF_SUMMONING)) {
        ClearBattlePartyTurnReadiness(partySlotIndex);
    }

    if (!(battleStatus & BATTLE_STATUS_GF_SUMMONING)) {
        s32 persistentStatusChanges, battleStatusChanges;
        persistentStatusChanges = persistentStatus ^ g_battleSystem.previousPartyPersistentStatus[partySlotIndex];
        battleStatusChanges = battleStatus ^ g_battleSystem.previousPartyBattleStatus[partySlotIndex];
        if (((persistentStatusChanges & STATUS_BERSERK) ||
             (battleStatusChanges & (BATTLE_STATUS_ANGEL_WING | BATTLE_STATUS_CONFUSE))) &&
            CountBattleQueuedActionsForActor(partySlotIndex) == 0 &&
            partySlotIndex != g_battleSystem.header.activeActorSlotIndex) {
            ClearBattlePartyTurnReadiness(partySlotIndex);
        }
    }


    g_battleSystem.previousPartyPersistentStatus[partySlotIndex] = g_battleSystem.entities[partySlotIndex].modelPersistentStatus;
    g_battleSystem.previousPartyBattleStatus[partySlotIndex] = g_battleSystem.entities[partySlotIndex].modelBattleStatus;

    if (battleStatus & BATTLE_STATUS_EJECT) {
        g_battleSystem.entities[partySlotIndex].flags &= ~BATTLE_STATUS_EJECT;
        SyncBattlePartyMemberHpAndStatus(partySlotIndex);
        ResetBattlePartyTurnAndAtb(partySlotIndex);
        ClearBattleEntitySlot(partySlotIndex);
        g_battleChars.chars[partySlotIndex].characterId = PARTY_SLOT_EMPTY;
        RefreshBattleTargetMasksIncludingKo();
        RequestBattlePartyHudRefresh();
        TryQueueUltimeciaPartyReplacement(partySlotIndex);
    }

    else if (persistentStatus & STATUS_KO) {
        ResetBattlePartyTurnAndAtb(partySlotIndex);
        ReleaseBattleItemReservations(partySlotIndex);
    }

    StoreBattlePartyMemberStatusFlags(partySlotIndex, persistentStatus, battleStatus);
    RefreshBattlePartyCommandsForSilence(partySlotIndex);
}

void ResetBattleEntityAtbAndQueuedActions(s32 entitySlotIndex) {
    g_battleSystem.entities[entitySlotIndex].curAtb = 0;
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_TURN_REQUESTED;
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED;
    RemoveBattleQueuedActionsForActor(entitySlotIndex);
}

void ClearBattleSlotIfKoOrEjected(s32 entitySlotIndex) {
    if ((g_battleSystem.entities[entitySlotIndex].flags & BATTLE_STATUS_EJECT) ||
        (g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
        ResetBattleEntityAtbAndQueuedActions(entitySlotIndex);
        ClearBattleEntitySlot(entitySlotIndex);
    }
}

void ApplyBattleSummonHpDamage(s32 unusedPartySlotIndex, s32 unusedOutcomeFlags, s32 hpAmount,
                                 BattleCharData *partyMember, s32 unusedPersistentStatus) {
    partyMember->summoningCurrentHp -= hpAmount;

    if (partyMember->summoningCurrentHp <= 0) {
        partyMember->summoningCurrentHp = 0;
    }
}

void ApplyBattlePartyHpChange(s32 unusedPartySlotIndex, s32 outcomeFlags, s32 hpAmount,
                                 BattleCharData *partyMember, s32 unusedPersistentStatus) {
    if (outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL) {
        partyMember->currentHp += hpAmount;
        if (partyMember->currentHp > partyMember->maxHp) {
            partyMember->currentHp = partyMember->maxHp;
        }
    } else {
        partyMember->currentHp -= hpAmount;
        if (partyMember->currentHp <= 0) {
            partyMember->currentHp = 0;
        }
    }
}

void ApplyBattlePartyHpResult(s32 partySlotIndex, s32 outcomeFlags, u16 hpAmount,
                              s32 persistentStatus, s32 unusedBattleStatus) {
    BattleCharData *partyMember;

    partyMember = &g_battleChars.chars[partySlotIndex];
    if (outcomeFlags & BATTLE_RESULT_OUTCOME_SUMMON_DAMAGE) {
        ApplyBattleSummonHpDamage(partySlotIndex, outcomeFlags, hpAmount, partyMember, persistentStatus);
    } else {
        ApplyBattlePartyHpChange(partySlotIndex, outcomeFlags, hpAmount, partyMember, persistentStatus);
    }

    if (persistentStatus & STATUS_KO) {
        partyMember->currentHp = 0;
    }

    RefreshBattleHpThresholdFlags(partySlotIndex, partyMember->currentHp,
                                  &g_battleSystem.entities[partySlotIndex].status);
}

void CommitBattleTargetHpAndStatus(s32 targetSlotIndex, s32 effectFlags, s32 outcomeFlags, u16 hpAmount, s32 persistentStatus, s32 battleStatus) {
    if (effectFlags & BATTLE_RESULT_EFFECT_REFRESH_TARGET_MASKS) {
        RefreshBattleTargetMasksIncludingKo();
    }

    if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        ApplyBattlePartyHpResult(targetSlotIndex, outcomeFlags, hpAmount, persistentStatus, battleStatus);
        ApplyBattlePartyMemberStatusChanges(targetSlotIndex, persistentStatus, battleStatus);
    }

    else {
        ClearBattleSlotIfKoOrEjected(targetSlotIndex);
    }

    SnapshotBattleEntityModelStatuses(targetSlotIndex);
}

void CommitBattleActionTargetResults(BattleTargetEffectResult *targetResult) {
    ApplyPendingBattleMoogleDanceHealing(targetResult->primary.slotIndex);
    ApplyPendingBattleInventoryChange(targetResult->primary.slotIndex);
    CommitBattleTargetHpAndStatus(targetResult->primary.slotIndex, targetResult->primary.effectFlags,
                  targetResult->primary.outcomeFlags, targetResult->primary.hpAmount,
                  targetResult->primary.persistentStatus.value, targetResult->primary.battleStatus.value);

    if (targetResult->secondary.slotIndex != BATTLE_INVALID_ENTITY_SLOT) {
        CommitBattleTargetHpAndStatus(targetResult->secondary.slotIndex, targetResult->secondary.effectFlags,
                      targetResult->secondary.outcomeFlags, targetResult->secondary.hpAmount,
                      targetResult->secondary.persistentStatus.value, targetResult->secondary.battleStatus.value);
    }
}

void RecordBattlePartyKillAndKoCounts(s32 attackerSlotIndex, s32 targetSlotIndex, s32 commandId) {
    if (attackerSlotIndex < BATTLE_PARTY_SLOT_COUNT && targetSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        if (commandId != BATTLE_COMMAND_TYPE_GF_SUMMON) {
            g_gameState.chars[g_gameState.mainData.party.partyMembers[attackerSlotIndex]].kills++;
        }
    }

    if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        g_gameState.chars[g_gameState.mainData.party.partyMembers[targetSlotIndex]].kos++;
    }
}

s32 CalculateBattleStatusCrisisWeight(s32 partySlotIndex) {
    BattleCharData* partyMember;
    s32 statusBitIndex;
    s32 statusFlag;
    s32 crisisWeight;

    partyMember = &g_battleChars.chars[partySlotIndex];
    crisisWeight = 0;

    statusFlag = 1;
    for (statusBitIndex = 0; statusBitIndex < (s32)sizeof(g_kernel.misc.status1LimitEffects); statusBitIndex++) {
        if (partyMember->persistentStatus & statusFlag) {
            crisisWeight += g_kernel.misc.status1LimitEffects[statusBitIndex];
        }

        statusFlag <<= 1;
    }

    statusFlag = 1;
    for (statusBitIndex = 0; statusBitIndex < (s32)sizeof(g_kernel.misc.status2LimitEffects); statusBitIndex++) {
        if (partyMember->battleStatus & statusFlag) {
            crisisWeight += g_kernel.misc.status2LimitEffects[statusBitIndex];
        }

        statusFlag <<= 1;
    }

    return crisisWeight;
}

s32 CountKnockedOutBattlePartyMembers(void) {
    s32 partySlotIndex;
    s32 knockedOutCount;

    for (partySlotIndex = knockedOutCount = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) && (g_battleChars.chars[partySlotIndex].persistentStatus & STATUS_KO)) {
            knockedOutCount++;
        }
    }

    return knockedOutCount;
}

s32 RollBattlePartyCrisisLevel(s32 partySlotIndex) {
    BattleCharData* partyMember;
    s32 crisisLevel;
    u8 hpMultiplier;

    partyMember = &g_battleChars.chars[partySlotIndex];
    hpMultiplier = g_kernel.characters[g_battleSystem.entities[partySlotIndex].comFileId].crisisLevelHpMultiplier;

    if (!(g_battleConfig.sealedAbilities & SEALED_LIMIT_BREAK)) {
        if (!(partyMember->battleStatus & BATTLE_STATUS_CURSE)) {
            crisisLevel = ((((CalculateBattleStatusCrisisWeight(partySlotIndex) * BATTLE_CRISIS_STAT_SCALE) + BATTLE_CRISIS_BASE_WEIGHT) + (CountKnockedOutBattlePartyMembers() * BATTLE_CRISIS_KNOCKED_OUT_PARTY_WEIGHT)) -
                       ((partyMember->currentHp * BATTLE_CRISIS_STAT_SCALE * hpMultiplier) / partyMember->maxHp)) /
                      (NextBattleRandomByte() + BATTLE_CRISIS_RANDOM_DIVISOR_BASE) - BATTLE_CRISIS_RESULT_BIAS;
            if (crisisLevel > 0) {
                if (crisisLevel > BATTLE_CRISIS_MAX_LEVEL) {
                    return BATTLE_CRISIS_MAX_LEVEL;
                }

                return crisisLevel;
            }
        }
    }

    return 0;
}

s32 RollBattleRenzokukenFinisherChance(s32 actorSlotIndex) {
    return RollBattleChance(g_battleSystem.entities[actorSlotIndex].crisisLevel * BATTLE_RENZOKUKEN_FINISHER_CHANCE_PER_CRISIS_LEVEL, BATTLE_RANDOM_BYTE_MAX) != 0 ? 1 : 0;
}

void RefreshBattlePartyLimitBreakAvailability(s32 partySlotIndex) {
    u8 crisisLevel;

    crisisLevel = RollBattlePartyCrisisLevel(partySlotIndex);

    g_battleSystem.entities[partySlotIndex].crisisLevel = crisisLevel;

    if (crisisLevel != 0) {
        g_battleChars.chars[partySlotIndex].abilityCommands[0].flags |= BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY;
    }

    else {
        g_battleChars.chars[partySlotIndex].abilityCommands[0].flags &= ~BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY;
    }
}

void RefreshBattleHpThresholdFlags(s32 entitySlotIndex, s32 currentHp, u16* persistentStatus) {
    u16 statusWithoutHpThresholds;

    statusWithoutHpThresholds = *persistentStatus & ~(STATUS_HP_LOW | STATUS_HP_CRITICAL);
    *persistentStatus &= ~(STATUS_HP_LOW | STATUS_HP_CRITICAL);

    if (currentHp != 0) {
        if (currentHp < (g_battleSystem.entities[entitySlotIndex].maxHp >> 1)) {
            *persistentStatus = statusWithoutHpThresholds | STATUS_HP_LOW;

            if (currentHp < (g_battleSystem.entities[entitySlotIndex].maxHp >> 2)) {
                *persistentStatus = statusWithoutHpThresholds | STATUS_HP_LOW | STATUS_HP_CRITICAL;
            }
        }
    }
}

void UpdateBattleKoOrHpThresholdFlags(s32 entitySlotIndex, s32 currentHp, u16* persistentStatus) {
    if (g_battleSystem.deferKoProcessing == 0 &&
        g_battleSystem.entities[entitySlotIndex].remainingHitCount == 0 &&
        (currentHp == 0 || (*persistentStatus & STATUS_KO))) {
        if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_HAS_DEATH_AI_SCRIPT)) {
            *persistentStatus |= STATUS_KO;
        }
    } else {
        RefreshBattleHpThresholdFlags(entitySlotIndex, currentHp, persistentStatus);
    }
}

void ClearBattlePetrifyConflictingStatuses(s32 entitySlotIndex) {
    RemoveBattleEntityStatuses(entitySlotIndex, BATTLE_PETRIFY_PERSISTENT_STATUS_CLEAR_MASK,
                               BATTLE_PETRIFY_TEMPORARY_STATUS_CLEAR_MASK);
}

void ClearBattleInvincibilityConflictingStatuses(s32 entitySlotIndex) {
    RemoveBattleEntityStatuses(entitySlotIndex, BATTLE_INVINCIBILITY_PERSISTENT_STATUS_CLEAR_MASK,
                               BATTLE_INVINCIBILITY_TEMPORARY_STATUS_CLEAR_MASK);
}

void ClearBattleStatusesOnDefeat(s32 entitySlotIndex) {
    RemoveBattleEntityStatuses(entitySlotIndex, BATTLE_DEFEAT_PERSISTENT_STATUS_CLEAR_MASK,
                               BATTLE_DEFEAT_TEMPORARY_STATUS_CLEAR_MASK);
}

static void RecordBattleAiReactionTrigger(s32 targetSlotIndex, s8 aiScriptType) {
    g_battleSystem.entities[targetSlotIndex].lastAttackerSlotIndex = g_battleCommandBuffer.actorSlotIndex;
    g_battleSystem.entities[targetSlotIndex].lastAttackerComFileId = g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].comFileId;
    g_battleSystem.entities[targetSlotIndex].lastAttackCommandId = g_battleSystem.activeCommandId;
    g_battleSystem.entities[targetSlotIndex].lastAttackAbilityId = g_battleCommandBuffer.primaryAbilityId;
    g_battleSystem.entities[targetSlotIndex].lastAttackElementMask = g_battleAttackElementMask;
    g_battleSystem.entities[targetSlotIndex].pendingAiScriptType = aiScriptType;
    g_battleSystem.entities[targetSlotIndex].aiTriggerSequence = g_battleSystem.aiTriggerCount;
    g_battleSystem.aiTriggerCount++;
}

static void RecordBattlePrimaryDamageFlag(s32 hpAmount, s32 outcomeFlags, s32 isSecondaryResult, s32 targetSlotIndex) {
    if (isSecondaryResult == 0) {
        if (!(outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL) && hpAmount != 0) {
            g_battleSystem.entities[targetSlotIndex].lastPrimaryResultWasNonDamaging = 0;
            return;
        }

        g_battleSystem.entities[targetSlotIndex].lastPrimaryResultWasNonDamaging = 1;
    }
}

void SetBattleEnemyDeathEffectFlag(s32 targetSlotIndex) {
    if ((g_battleSystem.entities[targetSlotIndex].status & STATUS_KO)
        && !(g_battleSystem.attackFlags & BATTLE_ATTACK_REACTION_TYPE_MASK)
        && (targetSlotIndex >= BATTLE_ENEMY_SLOT_FIRST)
        && !(g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_HAS_DEATH_AI_SCRIPT)) {
        g_battleCommandBuffer.effectFlags = (g_battleCommandBuffer.effectFlags & ~BATTLE_ACTION_EFFECT_REACTION_MASK)
            | BATTLE_RESULT_EFFECT_ENEMY_DEATH;
    }
}

void ApplyBattleTargetHpAndStatusResult(
    s32 targetSlotIndex, s32 hpAmount, u8 *outcomeFlags, u8 *effectFlags,
    s32 attackerSlotIndex, s8 *hitAnimationId, u16 *appliedPersistentStatus,
    s32 *appliedBattleStatus, s32 isSecondaryResult
) {
    s32 remainingSummonHp;
    s32 remainingHp;

    RecordBattlePrimaryDamageFlag(hpAmount, *outcomeFlags, isSecondaryResult, targetSlotIndex);
    if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_INVINCIBLE) {
        ClearBattleInvincibilityConflictingStatuses(targetSlotIndex);
    }

    else if (g_battleSystem.entities[targetSlotIndex].status & STATUS_PETRIFY) {
        ClearBattlePetrifyConflictingStatuses(targetSlotIndex);
    }

    else if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_ANGEL_WING) {
        RemoveBattleEntityStatuses(targetSlotIndex, 16, 0);
    }

    remainingHp = g_battleSystem.entities[targetSlotIndex].currentHp;
    if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT &&
        g_battleSystem.entities[targetSlotIndex].actionTarget.hpDisplay != 0 &&
        (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_GF_SUMMONING) &&
        !(*effectFlags & BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY) &&
        g_battleChars.chars[targetSlotIndex].summoningTimeLeft != 0 &&
        !(*outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL)) {
        remainingSummonHp = g_battleSystem.entities[targetSlotIndex].actionTarget.hpDisplay - hpAmount;
        if (remainingSummonHp < 0) {
            remainingSummonHp = 0;
        }

        g_battleSystem.entities[targetSlotIndex].actionTarget.hpDisplay = remainingSummonHp;
        if (remainingSummonHp == 0) {
            g_gameState.gfs[g_battleChars.chars[targetSlotIndex].summoningGfId - BATTLE_GF_ID_BASE].kos++;
        }

        UpdateBattleKoOrHpThresholdFlags(targetSlotIndex, g_battleSystem.entities[targetSlotIndex].currentHp, &g_battleSystem.entities[targetSlotIndex].status);
        *outcomeFlags |= BATTLE_RESULT_OUTCOME_SUMMON_DAMAGE;
    }

    else {
        if (*outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL) {
            remainingHp += hpAmount;
            if (g_battleSystem.entities[targetSlotIndex].maxHp < remainingHp) {
                remainingHp = g_battleSystem.entities[targetSlotIndex].maxHp;
            }
        }

        else {
            if ((attackerSlotIndex >= BATTLE_PARTY_SLOT_COUNT) && (hpAmount != 0) && (g_battleChars.chars[targetSlotIndex].characterAbilities & CHAR_ABILITY_RETURN_DAMAGE)) {
                g_battleSystem.entities[targetSlotIndex].returnDamageAccumulator += hpAmount;
            }

            remainingHp -= hpAmount;
            if (remainingHp < 0) {
                remainingHp = 0;
            }
        }

        RefreshBattleHpThresholdFlags(targetSlotIndex, remainingHp, &g_battleSystem.entities[targetSlotIndex].status);
    }

    SetBattleEnemyDeathEffectFlag(targetSlotIndex);

    if ((remainingHp == 0) || (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO) || (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_EJECT)) {
        g_battleSystem.entities[targetSlotIndex].currentHp = 0;

        if ((g_battleSystem.deferKoProcessing == 0) && (g_battleSystem.entities[targetSlotIndex].remainingHitCount == 0)) {
            g_battleSystem.entities[targetSlotIndex].status |= STATUS_KO;
            if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
                ClearBattleStatusesOnDefeat(targetSlotIndex);
                if (!(g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_EJECT) && (ShouldQueueBattleAngeloReverseOnRinoaDefeat(targetSlotIndex, attackerSlotIndex) != 0)) {
                    g_battleSystem.battleEndCheckDeferred = 1;
                    RecordBattleAiReactionTrigger(targetSlotIndex, BATTLE_AI_SCRIPT_DEATH);
                }

                *effectFlags |= BATTLE_ACTION_EFFECT_PARTY_DEATH_MASK;
                RecordBattlePartyKillAndKoCounts(attackerSlotIndex, targetSlotIndex, g_battleCommandBuffer.commandId);
            }

            else {
                if (!(g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_DEFEAT_RECORDED)) {
                    TryAddBattleEnemyCardDrop(targetSlotIndex);
                    TryAddBattleEnemyItemDrop(targetSlotIndex);
                    AccumulateBattleExpApAndGfKills(attackerSlotIndex, targetSlotIndex, g_battleCommandBuffer.commandId, g_battleCommandBuffer.primaryAbilityId);
                    RecordBattlePartyKillAndKoCounts(attackerSlotIndex, targetSlotIndex, g_battleCommandBuffer.commandId);
                    g_battleSystem.entities[targetSlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_DEFEAT_RECORDED;
                }

                if (g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_HAS_DEATH_AI_SCRIPT) {
                    if (!(g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_EJECT)) {
                        RecordBattleAiReactionTrigger(targetSlotIndex, BATTLE_AI_SCRIPT_DEATH);
                        DispatchBattleEntityAiScriptEvent(targetSlotIndex, BATTLE_AI_SCRIPT_PRE_DEATH);
                        g_battleSystem.entities[targetSlotIndex].status &= ~STATUS_KO;
                    }
                }

                else {
                    ClearBattleStatusesOnDefeat(targetSlotIndex);
                    *effectFlags |= BATTLE_RESULT_EFFECT_DEATH_REACTION;
                    *hitAnimationId = BATTLE_HIT_ANIMATION_DEATH;
                }
            }
        }
    }

    else {
        g_battleSystem.entities[targetSlotIndex].currentHp = remainingHp;
        if ((isSecondaryResult == 0) && (g_battleSystem.suppressHitAiTrigger == 0)) {
            if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
                RecordBattleAiReactionTrigger(targetSlotIndex, BATTLE_AI_SCRIPT_COUNTER);
            }

            else if (g_battleSystem.activeActionTaskQueueIndex != 0) {
                RecordBattleAiReactionTrigger(targetSlotIndex, BATTLE_AI_SCRIPT_COUNTER);
                if ((g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_AI_ENTITY_ENEMY) && (g_battleSystem.deferKoProcessing == 0) && (g_battleSystem.entities[targetSlotIndex].remainingHitCount == 0)) {
                    DispatchBattleEntityAiScriptEvent(targetSlotIndex, BATTLE_AI_SCRIPT_PRE_DEATH);
                }
            }
        }
    }

    SnapshotBattleEntityModelStatuses(targetSlotIndex);
    *appliedPersistentStatus = g_battleSystem.entities[targetSlotIndex].modelPersistentStatus;
    *appliedBattleStatus = g_battleSystem.entities[targetSlotIndex].modelBattleStatus;
}

s32 ResolveBattleBokoAttack(u16* abilityId) {
    ChocoboWorldData* chocoboData = &g_gameState.chocobo;
    
    if (chocoboData->flags & CHOCOBO_WORLD_BOKO_ACQUIRED) {
        if (!(chocoboData->flags & CHOCOBO_WORLD_BOKO_AWAY)) {
            *abilityId = chocoboData->bokoAttack + BATTLE_BOKO_ATTACK_ID_BASE;
            return BATTLE_BOKO_ATTACK_AVAILABLE;
        }
       
        return BATTLE_BOKO_AWAY;
    }
    
    return BATTLE_BOKO_NOT_ACQUIRED;
}

s32 PrepareBattleMiniMogDance(void) {
    u32 requiredGil;
    ChocoboWorldData * chocoboData = &g_gameState.chocobo;

    g_battleSystem.moogleDanceHealingPercent = chocoboData->bokoLevel;
    if (chocoboData->bokoLevel == 0) {
        g_battleSystem.moogleDanceHealingPercent = BATTLE_MINIMOG_MIN_HEALING_PERCENT;
    }

    if ((chocoboData->flags & CHOCOBO_WORLD_MINIMOG_WITH_BOKO) &&
        (chocoboData->flags & CHOCOBO_WORLD_MINIMOG_FOUND) &&
        !(chocoboData->flags & CHOCOBO_WORLD_BOKO_AWAY) &&
        (chocoboData->flags & CHOCOBO_WORLD_BOKO_ACQUIRED)) {
        requiredGil = CalculateAverageBattlePartyLevel() * BATTLE_MINIMOG_GIL_PER_LEVEL;
        if (g_gameState.mainData.partyLockFlag & PARTY_LOCK_LOCKED) {
            if (g_gameState.mainData.party.dreamGil >= requiredGil) {
                g_gameState.mainData.party.dreamGil -= requiredGil;
                return BATTLE_MINIMOG_READY;
            }
        } else if (g_gameState.mainData.party.gil >= requiredGil) {
            g_gameState.mainData.party.gil -= requiredGil;
            return BATTLE_MINIMOG_READY;
        }

        return BATTLE_MINIMOG_INSUFFICIENT_GIL;
    }

    return BATTLE_MINIMOG_UNAVAILABLE;
}

u8 GetDuelStartSequenceIndex(s32 actorSlotIndex) {
    return g_kernel.misc.duel[g_battleSystem.entities[actorSlotIndex].crisisLevel - 1].startSequence;
}

u16 RollBattleRenzokukenEffectId(BattleEntityData* enemyData, s32 actorSlotIndex) {
    s32 randomOffset = GetBattleRandomInclusive(BATTLE_RENZOKUKEN_EFFECT_ROLL_MAX);

    return enemyData->renzokukenEffectIds[g_battleSystem.entities[actorSlotIndex].crisisLevel + randomOffset];
}

s32 SelectAvailableBattleLimitBreakIndex(s32 level, s32 availableMask) {
    s32 candidateIndex;
    s32 candidateMask;
    s32 bitIndex;

    candidateIndex = level - 1;
    if (candidateIndex < 0) {
        candidateIndex = 0;
    }

    do {
        candidateMask = 1;
        for (bitIndex = 0; bitIndex < candidateIndex; bitIndex++) {
            candidateMask <<= 1;
        }

        candidateIndex--;
    } while (!(candidateMask & availableMask));

    return candidateIndex + 1;
}

s32 HasBattleMagicForCast(s32 actorSlotIndex, s32 magicId) {
    s32 magicSlotIndex;

    if (actorSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        return 1;
    }

    for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
        if (g_battleChars.chars[actorSlotIndex].magicArgs[magicSlotIndex].id == magicId) {
            return 1;
        }
    }

    return 0;
}

void StartIrvineShotForCurrentActor(void) {
    s32 singleTarget = g_kernel.shot[g_battleSystem.shotAmmoIndex].targetInfo & TARGET_INFO_SINGLE;

    InitializeIrvineShotLimitBreak(
        !singleTarget,
        g_kernel.misc.shotTimers[g_battleSystem.entities[g_battleSystem.header.activeActorSlotIndex].crisisLevel - 1]
    );
}


void StartDuelForCurrentActor(void) {
    s32 actorSlotIndex = g_battleSystem.header.activeActorSlotIndex;

    InitializeDuelLimitBreak(g_battleSystem.duelSequenceIndex,
                             g_kernel.misc.duel[g_battleSystem.entities[actorSlotIndex].crisisLevel - 1].timerUnits);
}

void RefreshCurrentDuelMoveChoices(void) {
    RefreshDuelMoveChoices(g_battleSystem.duelSequenceIndex);
}

void SetBattleQueuedFollowUpAction(s32 actorSlotIndex, s32 commandId, s32 abilityId, s32 secondaryAbilityId, s32 targetMask) {
    BattleQueuedAction *followUpAction;

    followUpAction = &g_battleSystem.actionQueueEntries[BATTLE_EXECUTING_ACTION_QUEUE_BANK][g_battleSystem.activeQueueSlotIndex]
        [BATTLE_ACTION_QUEUE_FOLLOW_UP_ENTRY];
    followUpAction->actorSlotIndex = actorSlotIndex;
    followUpAction->commandId = commandId;
    followUpAction->actionId.abilityId = abilityId;
    followUpAction->secondaryAbilityId = secondaryAbilityId;
    followUpAction->commandParameter = 0;
    followUpAction->targetMasks[0] = targetMask;
}

s32 IsBattleEnemyDrawOption(s32 enemyEntitySlotIndex, s32 magicOrGfId) {
    s32 drawSlotIndex;

    for (drawSlotIndex = 0; drawSlotIndex < BATTLE_DRAW_OPTION_COUNT; drawSlotIndex++) {
        if (g_battleItemAndEnemyTable.enemyEntries[enemyEntitySlotIndex - BATTLE_PARTY_SLOT_COUNT]
                .drawSlots[drawSlotIndex].magicOrGfId == magicOrGfId) {
            return 1;
        }
    }

    return 0;
}

void ResetBattleActionQueueIndices(void) {
    g_battleSystem.actionResultIndex = 0;
    g_battleSystem.actionEntryIndex = 0;
}

s32 PrepareBattleAction(s32 actorSlotIndex, u8 commandId, u16 abilityId, u8 secondaryAbilityId,
                        u8 commandParameter, u16 targetMask, u8 animationSequenceId, ...) {
    s32 cameraAnimationSelection;
    u16 effectId;
    BattleActionPreparationByte actionByte;
    u8 pad[2];
    u8 drawQuantityText[2];
    BattleActionCommand *actionEntry;
    s32 finisherId;
    s32 stockedSpellCount;
    s32 hitCount;
    u8* actionName;

    cameraAnimationSelection = 255;
    hitCount = 1;
    g_battleSystem.deferKoProcessing = 0;
    actionEntry = &g_battleSystem.entries[g_battleSystem.actionEntryIndex];

    if (actorSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        animationSequenceId = 0;
        if ((commandId == BATTLE_COMMAND_ITEM || commandId == BATTLE_COMMAND_DOUBLE_ITEM) && g_kernel.battleItems[abilityId].attackType == BATTLE_ITEM_ATTACK_TYPE_GF_SUMMON) {
            commandId = BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON;
            secondaryAbilityId = abilityId;
            if (abilityId == BATTLE_ITEM_ID_BOKO_SUMMON) {
                g_battleSystem.itemSummonsBoko = 1;

                switch (ResolveBattleBokoAttack(&abilityId)) {
                    case BATTLE_BOKO_NOT_ACQUIRED:
                        abilityId = BATTLE_BOKO_NOT_ACQUIRED_ABILITY_ID;
                        break;

                    case BATTLE_BOKO_AWAY:
                        abilityId = BATTLE_BOKO_AWAY_ABILITY_ID;
                        break;

                    case BATTLE_BOKO_ATTACK_AVAILABLE:
                        break;
                }
            } 

            else {
                if (abilityId == BATTLE_ITEM_ID_PHOENIX_PINION) {
                    g_gameState.mainData.partyLockFlag |= BATTLE_PARTY_FLAG_PHOENIX_ENABLED;
                }

                g_battleSystem.itemSummonsBoko = 0;
                abilityId = g_kernel.battleItems[abilityId].animation;
            }
        }

        if (commandId <= BATTLE_COMMAND_MINIMOG) {
            animationSequenceId = g_battleCommandAnimationSequenceIds[commandId];
        } 

        else {
            switch (commandId) {                             
                default:                                    
                    break;

                case BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK:
                case BATTLE_COMMAND_TYPE_ANGELO:
                case BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK:
                    animationSequenceId = 0;
                    break;

                case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
                case BATTLE_COMMAND_TYPE_GF_SUMMON:                                  
                    animationSequenceId = 14;
                    break;

                case BATTLE_COMMAND_TYPE_REFLECTED_MAGIC:
                    animationSequenceId = 11;
                    break;

                case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
                    animationSequenceId = 28;
                    break;
            }
        }
    }

    g_battleSystem.actionFailed = 0;
    g_battleSystem.suppressHitAiTrigger = 0;

    switch (commandId) {                                
        case BATTLE_COMMAND_CARD:
            actionName = getBattleCommandName(commandId);
            WriteBattleMaskBitIndices(FilterOrReplaceBattleTargetMask(targetMask, 0), &actionByte.targetSlotIndex);
            if (PrepareBattleCardCommand(actionByte.targetSlotIndex) == 0) {
                SetBattleActionFailureWithMessage(50, &commandId, &animationSequenceId, &effectId, &abilityId);
            }

            else {
                abilityId = g_kernel.battleCommands[commandId].abilityDataId;
                hitCount = g_kernel.commandAbilityData[abilityId].hitCount;
                effectId = g_kernel.commandAbilityData[abilityId].animation;
                break;
            }

            break;

        case BATTLE_COMMAND_DRAW:
            if ((IsBattleEnemyDrawOption(commandParameter, abilityId) != 0) && !(g_battleSystem.entities[commandParameter].status & STATUS_KO) && ((g_battleSystem.entities[actorSlotIndex].status & STATUS_SILENCE) == 0)) {
                switch (secondaryAbilityId) {
                case BATTLE_COMMAND_CAST:
                    if (RollBattleDrawQuantity(actorSlotIndex, commandParameter, abilityId) != 0) {
                        MarkBattleMagicKnown(abilityId);
                        animationSequenceId = g_battleCommandAnimationSequenceIds[BATTLE_COMMAND_CAST];
                        hitCount = g_kernel.magic[abilityId].hitCount;
                        effectId = g_kernel.magic[abilityId].animation;
                        actionName = CopyBattleMessageToRingBuffer(ComposeBattleMessageText(getBattleCommandName(BATTLE_COMMAND_CAST), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMagicNamePtr(abilityId)));
                        g_battleSystem.header.gfCompatibilityModifiers = g_kernel.magic[abilityId].gfCompatibility;
                    } 

                    else {
                        actionName = getBattleCommandName(commandId);
                        SetBattleActionFailureWithMessage(5, &commandId, &animationSequenceId, &effectId, &abilityId);
                    }

                    break;

                case BATTLE_COMMAND_STOCK:
                    if (abilityId < BATTLE_GF_ID_BASE) {
                        actionByte.drawQuantity = RollBattleDrawQuantity(actorSlotIndex, commandParameter, abilityId);
                        if (actionByte.drawQuantity != 0) {
                            for (stockedSpellCount = 0; stockedSpellCount < actionByte.drawQuantity; stockedSpellCount++) {
                                if (AdjustBattleMagicStock(actorSlotIndex, abilityId, BATTLE_MAGIC_STOCK_INCREASE) != 0) {
                                    break;
                                }
                            }

                            animationSequenceId = g_battleCommandAnimationSequenceIds[secondaryAbilityId];
                            effectId = BATTLE_DRAW_STOCK_EFFECT_ID;
                            actionName = getBattleCommandName(commandId);

                            if (stockedSpellCount == 1) {
                                SetPendingBattleActionMessage(
                                    CopyBattleMessageToRingBuffer(
                                        ComposeBattleMessageText(
                                            ComposeBattleMessageText(
                                                ComposeBattleMessageText(
                                                    getMenuString(BATTLE_MENU_TEXT_OBTAINED_PREFIX),
                                                    *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                                                    FormatBattleMessageNumber(1, drawQuantityText)
                                                ),
                                                *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                                                getMagicNamePtr(abilityId)
                                            ),
                                            BATTLE_TEXT_NO_SEPARATOR,
                                            getMenuString(BATTLE_MENU_TEXT_MAGIC_SINGULAR_SUFFIX)
                                        )
                                    )
                                );
                            } 

                            else {
                                SetPendingBattleActionMessage(
                                    CopyBattleMessageToRingBuffer(
                                        ComposeBattleMessageText(
                                            ComposeBattleMessageText(
                                                ComposeBattleMessageText(
                                                    getMenuString(BATTLE_MENU_TEXT_OBTAINED_PREFIX),
                                                    *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                                                    FormatBattleMessageNumber(stockedSpellCount, drawQuantityText)
                                                ),
                                                *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                                                getMagicNamePtr(abilityId)
                                            ),
                                            BATTLE_TEXT_NO_SEPARATOR,
                                            getMenuString(BATTLE_MENU_TEXT_MAGIC_PLURAL_SUFFIX)
                                        )
                                    )
                                );
                            }

                            break;
                        }

                        actionName = getBattleCommandName(commandId);
                        SetBattleActionFailureWithMessage(5, &commandId, &animationSequenceId, &effectId, &abilityId);
                        break;
                    }
                    actionByte.obtainedGfIndex = abilityId - BATTLE_GF_ID_BASE;
                    if (!(g_gameState.gfs[actionByte.obtainedGfIndex].exists & GF_EXISTS)) {
                        setGfExists(actionByte.obtainedGfIndex);
                        g_battleConfig.obtainedGf[g_battleSystem.obtainedGfCount++] = actionByte.obtainedGfIndex;
                        g_battleSystem.drawMarkerRefreshPending = 1;
                        effectId = BATTLE_DRAW_STOCK_EFFECT_ID;
                        animationSequenceId = g_battleCommandAnimationSequenceIds[BATTLE_COMMAND_STOCK];
                        actionName = getBattleCommandName(commandId);
                        SetPendingBattleActionMessage(
                            CopyBattleMessageToRingBuffer(
                                ComposeBattleMessageText(
                                    ComposeBattleMessageText(
                                        getMenuString(0x33),
                                        *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                                        getMagicNamePtr(abilityId)
                                    ),
                                    BATTLE_TEXT_NO_SEPARATOR,
                                    getMenuString(BATTLE_MENU_TEXT_MAGIC_SINGULAR_SUFFIX)
                                )
                            )
                        );
                    } 

                    else {
                        actionName = getBattleCommandName(commandId);
                        SetBattleActionFailureWithMessage(5, &commandId, &animationSequenceId, &effectId, &abilityId);
                    }

                    break;

                default:
                    actionName = getBattleCommandName(commandId);
                    SetBattleActionFailureWithMessage(5, &commandId, &animationSequenceId, &effectId, &abilityId);
                    break;
                }
            }

            else {
                actionName = getBattleCommandName(commandId);
                SetBattleActionFailureWithMessage(5, &commandId, &animationSequenceId, &effectId, &abilityId);
            }
            break;

        case BATTLE_COMMAND_TYPE_FORCED_KO:
            actionName = 0;
            animationSequenceId = 0;
            effectId = 9;
            break;

        case BATTLE_COMMAND_TYPE_REFLECTED_MAGIC:
            actionName = 0;
            MarkBattleMagicKnown(abilityId);
            hitCount = g_kernel.magic[abilityId].hitCount;
            effectId = g_kernel.magic[abilityId].animation;
            break;

        case BATTLE_COMMAND_MAGIC:
            actionName = getMagicNamePtr(abilityId);
            if (HasBattleMagicForCast(actorSlotIndex, abilityId) != 0) {
                if (g_battleSystem.entities[actorSlotIndex].status & STATUS_SILENCE) {
                    SetBattleActionFailureWithMessage(100, &commandId, &animationSequenceId, &effectId, &abilityId);
                    break;
                }

                MarkBattleMagicKnown(abilityId);
                hitCount = g_kernel.magic[abilityId].hitCount;
                effectId = g_kernel.magic[abilityId].animation;
                g_battleSystem.header.gfCompatibilityModifiers = g_kernel.magic[abilityId].gfCompatibility;
                g_battleSystem.activeMagicId = abilityId;
            }

            else {
                SetBattleActionFailure(&commandId, &animationSequenceId, &effectId, &abilityId);
            }
            break;

        case BATTLE_COMMAND_GF:
            actionName = 0;
            if (!(g_battleSystem.entities[actorSlotIndex].status & STATUS_SILENCE)) {
                StartBattleGfSummonCountdown(
                    ((g_gameState.chars[g_gameState.mainData.party.partyMembers[actorSlotIndex]].gfCompatibility[abilityId - BATTLE_GF_ID_BASE] * (g_gameState.config.battleSpeed + 1)) / 35),
                    actorSlotIndex,
                    BATTLE_COMMAND_TYPE_GF_SUMMON,
                    abilityId,
                    targetMask
                );
                return 1;
            }

            SetBattleActionFailure(&commandId, &animationSequenceId, &effectId, &abilityId);
            break;

        case BATTLE_COMMAND_TYPE_GF_SUMMON:
            actionName = 0;
            if (g_battleSystem.entities[actorSlotIndex].status & STATUS_SILENCE) {
                SetBattleActionFailure(&commandId, &animationSequenceId, &effectId, &abilityId);
                break;
            }

            if (g_battleChars.gfs[abilityId - BATTLE_GF_ID_BASE].flags & GF_STATS_BOOST) {
                g_battleSystem.gfBoostEnabled = 1;
            }

            else {
                g_battleSystem.gfBoostEnabled = 0;
            }

            g_battleGfDamagePercent = 0;
            g_battleSystem.deferKoProcessing = 1;
            hitCount = g_kernel.junctionableGfs[abilityId - BATTLE_GF_ID_BASE].hitCount;
            effectId = g_kernel.junctionableGfs[abilityId - BATTLE_GF_ID_BASE].animation;
            actionName = GetBattleJunctionableGfAttackName(abilityId);
            g_battleSystem.gfSummonDamageEnabled = 0;
            g_battleSystem.header.gfCompatibilityModifiers = g_kernel.junctionableGfs[abilityId - BATTLE_GF_ID_BASE].gfCompatibility;
            break;

        case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
            actionName = getItemName(secondaryAbilityId);
            switch (abilityId) {
                case BATTLE_BOKO_NOT_ACQUIRED_ABILITY_ID:
                    SetBattleActionFailureWithMessage(BATTLE_BOKO_NOT_ACQUIRED_MESSAGE, &commandId, &animationSequenceId, &effectId, &abilityId);
                    break;

                case BATTLE_BOKO_AWAY_ABILITY_ID:
                    SetBattleActionFailure(&commandId, &animationSequenceId, &effectId, &abilityId);
                    SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(ComposeBattleMessageText(getBokoName(), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(BATTLE_BOKO_AWAY_MESSAGE))));
                    break;

                default:
                    hitCount = g_kernel.nonJunctionableGfAttacks[abilityId].hitCount;
                    effectId = g_kernel.nonJunctionableGfAttacks[abilityId].animation;
                    actionName = GetBattleNonJunctionableGfAttackName(abilityId);
                    break;
            }
            break;

        case BATTLE_COMMAND_TYPE_ANGELO:
        case BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK:
            hitCount = g_kernel.nonJunctionableGfAttacks[abilityId].hitCount;
            effectId = g_kernel.nonJunctionableGfAttacks[abilityId].animation;
            actionName = GetBattleNonJunctionableGfAttackName(abilityId);
            break;

        case BATTLE_COMMAND_ITEM:
        case BATTLE_COMMAND_DOUBLE_ITEM:
            hitCount = g_kernel.battleItems[abilityId].hitCount;
            effectId = g_kernel.battleItems[abilityId].animation;
            actionName = getItemName(abilityId);
            break;

        case BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_SEQUENCE:
            hitCount = g_kernel.renzokukenFinishers[secondaryAbilityId].hitCount;
            effectId = g_kernel.renzokukenFinishers[secondaryAbilityId].animation;
            actionName = getRenzokukenFinisherName(secondaryAbilityId);
            break;

        case BATTLE_COMMAND_SLOT:
            actionName = getMagicNamePtr(abilityId);
            hitCount = g_kernel.magic[abilityId].hitCount;
            effectId = g_kernel.magic[abilityId].animation;
            if (abilityId >= MAGIC_FULL_CURE) {
                g_gameState.mainData.limitBreaks.selphieLimits |= 1 << (abilityId - MAGIC_FULL_CURE);
            }
            break;

        case BATTLE_COMMAND_SHOT:
            g_battleSystem.shotActionCount = 1;
            g_battleShotAmmoCount = GetBattleInventoryItemCount(abilityId);
            g_battleSystem.shotAmmoIndex = abilityId - IRVINE_SHOT_FIRST_AMMO_ITEM_ID;
            actionName = getShotName(g_battleSystem.shotAmmoIndex);
            goto dummy;
            break;

        case BATTLE_COMMAND_TYPE_SHOT_FIRE:                                     
            actionName = 0;
            g_gameState.mainData.limitBreaks.irvineLimits |= 1 << g_battleSystem.shotAmmoIndex;
            g_battleSystem.shotActionCount++;
            goto dummy;
            break;
        case BATTLE_COMMAND_TYPE_SHOT_FINISH:                                     
            g_battleSystem.shotActionCount = 0;
            actionName = 0;
            dummy:
            hitCount = g_kernel.shot[g_battleSystem.shotAmmoIndex].hitCount;
            effectId = g_kernel.shot[g_battleSystem.shotAmmoIndex].animation;
            break;

        case BATTLE_COMMAND_COMBINE:
            hitCount = g_kernel.rinoaLimitBreaks2[secondaryAbilityId].hitCount;
            effectId = g_kernel.rinoaLimitBreaks2[secondaryAbilityId].animation;
            actionName = getRinoaLimitBreak2Name(secondaryAbilityId);
            break;

        case BATTLE_COMMAND_FIRE_CROSS:
        case BATTLE_COMMAND_SORCERY:
        case BATTLE_COMMAND_DESPERADO:
        case BATTLE_COMMAND_BLOOD_PAIN:
        case BATTLE_COMMAND_MASSIVE_ANCHOR:
            hitCount = g_kernel.tempLimitBreaks[abilityId].hitCount;
            effectId = g_kernel.tempLimitBreaks[abilityId].animation;
            actionName = getTempLimitBreakName(abilityId);
            break;

        case BATTLE_COMMAND_BLUE_MAGIC:
            hitCount = g_kernel.blueMagic[abilityId].hitCount;
            effectId = g_kernel.blueMagic[abilityId].animation;
            actionName = getBlueMagicName(abilityId);
            break;

        case BATTLE_COMMAND_RENZOKUKEN:
            targetMask = FilterOrReplaceBattleTargetMask(targetMask, 0);
            WriteBattleMaskBitIndices(targetMask, &actionByte.targetSlotIndex);
            effectId = RollBattleRenzokukenEffectId(*g_battleSystem.entities[actionByte.targetSlotIndex].entityData, actorSlotIndex);
            actionName = getBattleCommandName(commandId);
            if (RollBattleRenzokukenFinisherChance(actorSlotIndex) == 0) {
                g_battleSystem.renzokukenDeferKoForFinisher = 0;
                abilityId = BATTLE_RENZOKUKEN_WITHOUT_FINISHER;
            } 

            else {
                g_battleSystem.renzokukenDeferKoForFinisher = 1;
                g_battleSystem.renzokukenFinisherPending = 1;
                abilityId = BATTLE_RENZOKUKEN_WITH_FINISHER;
                finisherId = SelectAvailableBattleLimitBreakIndex(GetBattleRandomInclusive(4), g_kernel.weapons[g_battleChars.chars[actorSlotIndex].weaponId].renzokukenFinishers);
                SetBattleQueuedFollowUpAction(actorSlotIndex, BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_SEQUENCE, BATTLE_RENZOKUKEN_FINISHER_ABILITY_ID, finisherId, ResolveBattleRenzokukenFinisherTargetMask(finisherId, targetMask));
            }
            break;

        case BATTLE_COMMAND_DUEL:
            g_battleSystem.duelSequenceIndex = GetDuelStartSequenceIndex(actorSlotIndex);
            actionName = 0;
            g_battleSystem.duelMoveId = g_kernel.duelParams[g_battleSystem.duelSequenceIndex].startMove;
            abilityId = BATTLE_DUEL_START_SEQUENCE;
            effectId = g_kernel.duel[g_battleSystem.duelMoveId].animation;
            SetBattleQueuedFollowUpAction(actorSlotIndex, BATTLE_COMMAND_TYPE_DUEL_SEQUENCE, g_battleSystem.duelMoveId, 0, targetMask);
            g_battleSystem.duelTargetMask = targetMask;
            g_battleSystem.duelMoveCount = 0;
            break;

        case BATTLE_COMMAND_TYPE_DUEL_SEQUENCE:
            if (g_battleSystem.duelMoveCount == 0) {
                g_battleSystem.pendingDuelSequenceIndex = BATTLE_DUEL_INPUT_WAITING;
                QueueBattleActionCallback(&StartDuelForCurrentActor);
            } else if ((abilityId != BATTLE_DUEL_PREPARE_FINISHER) && (abilityId != BATTLE_DUEL_END_SEQUENCE)) {
                QueueBattleActionCallback(&RefreshCurrentDuelMoveChoices);
            }

            switch (abilityId) {
                case BATTLE_DUEL_END_SEQUENCE:
                    effectId = 0;
                    actionName = 0;
                    break;

                case BATTLE_DUEL_PREPARE_FINISHER:
                    effectId = secondaryAbilityId;
                    actionName = 0;
                    break;

                default:
                    hitCount = g_kernel.duel[abilityId].hitCount;
                    effectId = g_kernel.duel[abilityId].animation;
                    actionName = getDuelName(abilityId);
                    g_battleSystem.duelMoveCount++;
                    break;
            }
            break;

        case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
            hitCount = g_kernel.duel[abilityId].hitCount;
            effectId = g_kernel.duel[abilityId].animation;
            actionName = getDuelName(abilityId);
            break;

        case BATTLE_COMMAND_ENEMY_ATTACK:
        case BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK:
            if (g_kernel.enemyAttacks[abilityId].hitCount & ENEMY_ATTACK_SHOW_NAME) {
                actionName = GetBattleEnemyAttackName(abilityId);
            } 

            else {
                actionName = 0;
            }

            hitCount = g_kernel.enemyAttacks[abilityId].hitCount & ENEMY_ATTACK_HIT_COUNT;
            effectId = g_kernel.enemyAttacks[abilityId].animation;
            cameraAnimationSelection = g_kernel.enemyAttacks[abilityId].camera;
            break;

        case BATTLE_COMMAND_MINIMOG:
            actionName = getBattleCommandName(commandId);
            switch (PrepareBattleMiniMogDance()) {
                case BATTLE_MINIMOG_UNAVAILABLE:
                    SetBattleActionFailureWithMessage(BATTLE_MINIMOG_UNAVAILABLE_MESSAGE, &commandId, &animationSequenceId, &effectId, &abilityId);
                    break;

                case BATTLE_MINIMOG_INSUFFICIENT_GIL:
                    SetBattleActionFailureWithMessage(BATTLE_MINIMOG_INSUFFICIENT_GIL_MESSAGE, &commandId, &animationSequenceId, &effectId, &abilityId);
                    break;

                case BATTLE_MINIMOG_READY:
                    hitCount = g_kernel.nonJunctionableGfAttacks[GF_ATTACK_MOOGLE_DANCE].hitCount;
                    abilityId = GF_ATTACK_MOOGLE_DANCE;
                    effectId = g_kernel.nonJunctionableGfAttacks[GF_ATTACK_MOOGLE_DANCE].animation;
                    actionName = GetBattleNonJunctionableGfAttackName(GF_ATTACK_MOOGLE_DANCE);
                    g_battleSystem.moogleDanceMessageQueued = 0;
                    break;
            }
            break;

        case BATTLE_COMMAND_DEVOUR:
            actionName = getBattleCommandName(commandId);
            g_battleSystem.devourEffectPending = 0;
            WriteBattleMaskBitIndices(FilterOrReplaceBattleTargetMask(targetMask, 0), &actionByte.targetSlotIndex);

            if (!(g_battleSystem.entities[actionByte.targetSlotIndex].status & STATUS_PETRIFY)) {
                if (TrySelectBattleDevourEntry(actionByte.targetSlotIndex) != 0) {
                    abilityId = g_kernel.battleCommands[commandId].abilityDataId;
                    hitCount = g_kernel.commandAbilityData[abilityId].hitCount;
                    effectId = g_kernel.commandAbilityData[abilityId].animation;
                    break;
                }
            }

            SetBattleActionFailureWithMessage(112, &commandId, &animationSequenceId, &effectId, &abilityId);
            break;

        case BATTLE_COMMAND_DEFEND ... BATTLE_COMMAND_REVIVE:                                   
        case BATTLE_COMMAND_DOOM ... BATTLE_COMMAND_LV_UP:                                   
            abilityId = g_kernel.battleCommands[commandId].abilityDataId;
            hitCount = g_kernel.commandAbilityData[abilityId].hitCount;
            effectId = g_kernel.commandAbilityData[abilityId].animation;
            actionName = getBattleCommandName(commandId);
            break;

        case BATTLE_COMMAND_TYPE_ANIMATION_ONLY:
            actionName = 0;
            effectId = commandParameter;
            break;

        case BATTLE_COMMAND_DARKSIDE:
            actionName = getBattleCommandName(commandId);
            effectId = 0;
            break;

        case BATTLE_COMMAND_ATTACK:
        default:                                       
            actionName = 0;
            effectId = 0;
            break; 
    }

    g_battleCommandBuffer.actorSlotIndex = actorSlotIndex;
    g_battleCommandBuffer.secondaryAbilityId = secondaryAbilityId;
    g_battleCommandBuffer.commandParameter = commandParameter;
    g_battleCommandBuffer.hitCount = hitCount;
    g_battleCommandBuffer.commandId = commandId;
    g_battleCommandBuffer.primaryAbilityId = abilityId;
    actionEntry->animationSequenceId = animationSequenceId;
    actionEntry->commandType = commandId;
    actionEntry->abilityId = abilityId;
    actionEntry->cameraAnimationSelection = cameraAnimationSelection;
    actionEntry->effectId = effectId;
    actionEntry->targetResults = &g_battleSystem.actionResults[g_battleSystem.actionResultIndex];
    actionEntry->displayName = actionName;

    if (g_battleSystem.processingReflectedMagic == 0) {
        actionEntry->actorSlotIndex = actorSlotIndex;
    } 

    else {
        actionEntry->actorSlotIndex = g_battleSystem.magicReflections[g_battleSystem.magicReflectionReadIndex++].reflectorSlotIndex;
    }

    return 0;
}

void SetBattleActionFailure(u8 *commandId, u8 *animationSequenceId, u16 *effectId, u16 *abilityId) {
    g_battleSystem.actionFailed = 1;
    *commandId = BATTLE_COMMAND_NONE;
    *abilityId = BATTLE_FAILED_ACTION_ABILITY_ID;
    *animationSequenceId = BATTLE_FAILED_ACTION_SEQUENCE_ID;
    *effectId = BATTLE_EFFECT_ID_NONE;
}

void SetBattleActionFailureWithMessage(s32 menuStringId, u8 *commandId, u8 *animationSequenceId,
                                       u16 *effectId, u16 *abilityId) {
    SetBattleActionFailure(commandId, animationSequenceId, effectId, abilityId);
    SetPendingBattleActionMessageById(menuStringId);
}

void SetPendingBattleActionMessage(u8 *message) {
    g_battleSystem.pendingActionMessage = message;
}

void SetPendingBattleActionMessageById(s32 menuStringId) {
    g_battleSystem.pendingActionMessage = getMenuString(menuStringId);
}

static void DisableDefeatedBattleGfCommand(s32 partySlotIndex, s32 gfId) {
    BattleCharData *character;
    s32 gfArgumentIndex;

    character = &g_battleChars.chars[partySlotIndex];
    if (character->summoningCurrentHp == 0) {
        for (gfArgumentIndex = 0; gfArgumentIndex < GF_COUNT; gfArgumentIndex++) {
            if (character->gfArgs[gfArgumentIndex].id == gfId) {
                character->gfArgs[gfArgumentIndex].flags |= BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE;
                return;
            }
        }
    }
}

void CancelBattleGfSummon(s32 partySlotIndex) {
    BattleActionQueueArguments *arguments;

    if (!(g_battleSystem.entities[partySlotIndex].status & STATUS_KO)) {
        ResetBattleEntityAtbAndTurnRequests(partySlotIndex);
        arguments = QueueBattleActionCommand(
            BATTLE_QUEUE_COMMAND_CLEAR_ACTION_READY,
            BATTLE_QUEUE_PRIORITY_HIGH,
            0
        );
        arguments->entity.slotIndex = partySlotIndex;
    }
}

void FinishBattleGfSummonCountdown(u32 partySlotIndex, s32 unusedGfAbilityId, TaskEntry *task, BattleCharData *character) {
    DisableDefeatedBattleGfCommand(partySlotIndex, g_battleChars.chars[partySlotIndex].summoningGfId);
    g_battleSystem.entities[partySlotIndex].flags &= ~BATTLE_STATUS_GF_SUMMONING;
    character->summoningCountDownInProgress &= ~BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE;
    g_battleSystem.entities[partySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED;
    recalcAllGfStats();
    task->done = 1;
}

void UpdateBattleGfSummonCountdownTask(s32 taskSlotIndex) {
    TaskEntry *task;
    BattleCharData *character;

    task = &g_battleSystem.taskData[taskSlotIndex];
    character = &g_battleChars.chars[task->gfSummonerSlotIndex];
    g_gameState.gfs[character->summoningGfId - BATTLE_GF_ID_BASE].hp = character->summoningCurrentHp;

    if (g_battleSystem.entities[task->gfSummonerSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED) {
        return;
    }

    if (g_battleSystem.entities[task->gfSummonerSlotIndex].flags & BATTLE_STATUS_GF_SUMMONING) {
        if (character->summoningTimeLeft != 0) {
            return;
        }

        PrepareBattleGfAction(task->gfSummonerSlotIndex, task->gfSummonCommandId, task->gfSummonAbilityId,
                              GetBattleGfTargetMask(task->gfSummonAbilityId));
    } else {
        CancelBattleGfSummon(task->gfSummonerSlotIndex);
    }

    FinishBattleGfSummonCountdown(task->gfSummonerSlotIndex, character->summoningGfId, task, character);
}

void StartBattleGfSummonCountdown(s16 summonDelay, s32 partySlotIndex, s32 commandId, s32 gfAbilityId, s32 requestedTargetMask) {
    BattleCharData *character;
    TaskEntry *task;
    s32 currentGfHp;

    character = &g_battleChars.chars[partySlotIndex];
    task = &g_battleSystem.taskData[AllocateBattleLogicTask(UpdateBattleGfSummonCountdownTask)];

    task->gfSummonerSlotIndex = partySlotIndex;
    task->gfSummonCommandId = commandId;
    task->gfSummonAbilityId = gfAbilityId;
    task->gfSummonRequestedTargetMask = requestedTargetMask;
    character->summoningGfId = gfAbilityId;
    character->summoningTime = summonDelay * BATTLE_GF_SUMMON_DELAY_SCALE;
    character->summoningTimeLeft = summonDelay * BATTLE_GF_SUMMON_DELAY_SCALE;

    currentGfHp = g_gameState.gfs[gfAbilityId - BATTLE_GF_ID_BASE].hp;
    character->summoningCurrentHp = currentGfHp;
    g_battleSystem.entities[partySlotIndex].actionTarget.hpDisplay = currentGfHp;
    character->summoningMaxHp = g_battleChars.gfs[gfAbilityId - BATTLE_GF_ID_BASE].maxHp;
    g_battleSystem.entities[partySlotIndex].flags |= BATTLE_STATUS_GF_SUMMONING;
    character->summoningCountDownInProgress |= BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE;
}

u16 SelectRandomBattleTargetOnMaskedSide(u16 sideTargetMask) {
    if (sideTargetMask > BATTLE_PARTY_TARGET_MASK) {
        return SelectRandomBattleEnemyTargetMask();
    } else {
        return SelectRandomBattlePartyTargetMask();
    }
}

s32 CountBattleHitsForTarget(u32 targetSlotIndex, s32 hitCount) {
    s32 hitIndex;
    s32 targetHitCount = 0;
    u16 targetBit = 1 << targetSlotIndex;

    for (hitIndex = 0; hitIndex < hitCount; hitIndex++) {
        if (targetBit & g_battleSystem.hitTargetMasks[hitIndex]) {
            targetHitCount++;
        }
    }

    return targetHitCount;
}

void InitializeBattleRemainingHitCounts(s32 hitCount) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        g_battleSystem.entities[entitySlotIndex].remainingHitCount = CountBattleHitsForTarget(entitySlotIndex, hitCount);
    }
}

static s32 CanBattlePartyMemberCoverByStatus(s32 partySlotIndex) {
    s32 persistentStatus = g_battleSystem.entities[partySlotIndex].status;
    s32 battleStatus = g_battleSystem.entities[partySlotIndex].flags;

    if ((persistentStatus & (STATUS_KO | STATUS_PETRIFY | STATUS_BERSERK)) ||
        (battleStatus & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP | BATTLE_STATUS_CONFUSE | BATTLE_STATUS_ANGEL_WING))) {
        return 0;
    }

    return 1;
}

static s32 GetBattleCoverCandidateSlot(s32 partySlotIndex) {
    if (g_battleSystem.entities[partySlotIndex].comFileId != PARTY_SLOT_EMPTY) {
        if ((g_battleChars.chars[partySlotIndex].characterAbilities & CHAR_ABILITY_COVER) &&
            (CanBattlePartyMemberCoverByStatus(partySlotIndex) != 0)) {
            return partySlotIndex;
        }

        return BATTLE_INVALID_ENTITY_SLOT;
    }

    return BATTLE_COVER_EMPTY_SLOT;
}

static s32 SelectBattleCoveringPartyMember(s32 targetSlotIndex) {
    s32 lastCandidateSlot;
    s32 firstCandidateSlot;
    s32 candidateSlot;

    if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_HP_CRITICAL)) {
        return BATTLE_INVALID_ENTITY_SLOT;
    }

    switch (targetSlotIndex) {
        case BATTLE_COVER_FIRST_SLOT:
            if ((candidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_MIDDLE_SLOT)) == BATTLE_COVER_EMPTY_SLOT &&
                (candidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_LAST_SLOT)) == BATTLE_COVER_EMPTY_SLOT) {
                return BATTLE_INVALID_ENTITY_SLOT;
            }

            return candidateSlot;

        case BATTLE_COVER_MIDDLE_SLOT:
            firstCandidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_FIRST_SLOT);
            lastCandidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_LAST_SLOT);

            if (firstCandidateSlot == BATTLE_COVER_FIRST_SLOT) {
                if (lastCandidateSlot == BATTLE_COVER_LAST_SLOT) {
                    return (NextBattleRandomByte() < BATTLE_COVER_TIE_THRESHOLD) * BATTLE_COVER_LAST_SLOT;
                }

                return BATTLE_COVER_FIRST_SLOT;
            }

            if (lastCandidateSlot == BATTLE_COVER_LAST_SLOT) {
                return lastCandidateSlot;
            }
            return BATTLE_INVALID_ENTITY_SLOT;

        case BATTLE_COVER_LAST_SLOT:
            if ((candidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_MIDDLE_SLOT)) == BATTLE_COVER_EMPTY_SLOT &&
                (candidateSlot = GetBattleCoverCandidateSlot(BATTLE_COVER_FIRST_SLOT)) == BATTLE_COVER_EMPTY_SLOT) {
                return BATTLE_INVALID_ENTITY_SLOT;
            }

            return candidateSlot;
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

static u16 RedirectBattleEnemyAttackTargetForCover(s32 hitCount, u16 targetMask) {
    u8 targetSlotIndex;
    s32 coveringSlotIndex;

    if (hitCount == 1 && g_battleCommandBuffer.actorSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        if (g_battleCommandBuffer.commandId == BATTLE_COMMAND_ENEMY_ATTACK &&
            !(g_battleSystem.actionTargetSelectionFlags & BATTLE_TARGET_FLAG_BLOCK_COVER) &&
            !(g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].attackFlags & ATTACK_DAMAGE_TYPE)) {
            WriteBattleMaskBitIndices(targetMask, &targetSlotIndex);
            coveringSlotIndex = SelectBattleCoveringPartyMember(targetSlotIndex);
            if (coveringSlotIndex != BATTLE_INVALID_ENTITY_SLOT) {
                g_battleSystem.coveredTargetSlotIndex = targetSlotIndex;
                return GetBattleEntitySlotMask(coveringSlotIndex);
            }
        }
    }

    g_battleSystem.coveredTargetSlotIndex = BATTLE_INVALID_ENTITY_SLOT;
    return targetMask;
}

void UnpackBattleActionTargetMask(u16 packedTargetMask) {
    g_battleSystem.requestedHitTargetMask = packedTargetMask & BATTLE_PACKED_TARGET_MASK;
    packedTargetMask = (packedTargetMask & BATTLE_PACKED_TARGET_FLAG_MASK) >> BATTLE_PACKED_TARGET_FLAG_SHIFT;
 
    g_battleSystem.actionTargetSelectionFlags = packedTargetMask;
}

void BuildBattleActionHitTargetMasks(u16 packedTargetMask, s32 hitCount) {
    s32 hitIndex;
    s32 includeKnockedOutParty;
    u16 targetMask;

    UnpackBattleActionTargetMask(packedTargetMask);
    for (hitIndex = 0; hitIndex < hitCount; hitIndex++) {
        if (g_battleSystem.actionTargetSelectionFlags & BATTLE_TARGET_FLAG_SELECT_RANDOM) {
            g_battleSystem.actionTargetSelectionFlags &= ~BATTLE_TARGET_FLAG_BLOCK_COVER;
            targetMask = SelectRandomBattleTargetOnMaskedSide(g_battleSystem.requestedHitTargetMask);
        } 
        
        else {
            targetMask = g_battleSystem.requestedHitTargetMask;
        }
        
        
        if (!(g_battleSystem.actionTargetSelectionFlags & BATTLE_TARGET_FLAG_BLOCK_COVER)) {
            if (g_battleSystem.actionTargetSelectionFlags & BATTLE_TARGET_FLAG_INCLUDE_KNOCKED_OUT_PARTY) {
                includeKnockedOutParty = 1;
           }
               
           else {
                includeKnockedOutParty = 0;
            }
            
            targetMask = FilterOrReplaceBattleTargetMask(targetMask, includeKnockedOutParty);
        } 
        
        else {
            
           if (g_battleSystem.actionTargetSelectionFlags & BATTLE_TARGET_FLAG_INCLUDE_KNOCKED_OUT_PARTY) {
                includeKnockedOutParty = 1;
           }
               
           else {
                includeKnockedOutParty = 0;
            }
            
            targetMask = BuildBattleTargetGroupMask(targetMask, includeKnockedOutParty);
        }
        
        g_battleSystem.hitTargetMasks[hitIndex] = RedirectBattleEnemyAttackTargetForCover(hitCount, targetMask);
    }
    
    g_battleSystem.actionTargetsIncludeKoParty = includeKnockedOutParty;
    InitializeBattleRemainingHitCounts(hitCount);
}

void ProcessBattleActionHitTargets(u16 packedTargetMask) {
    u8 targetSlotIndices[8];
    s32 targetCount;
    s32 targetIndex;
    s32 hitIndex;
    s32 totalTargetCount = 0;
    s32 canProcessHits;
    s32 targetResultCount;


    BuildBattleActionHitTargetMasks(packedTargetMask, g_battleCommandBuffer.hitCount);
    
    for (hitIndex = 0; hitIndex < g_battleCommandBuffer.hitCount; hitIndex++) {
        targetCount = WriteBattleMaskBitIndices(g_battleSystem.hitTargetMasks[hitIndex], targetSlotIndices);
        totalTargetCount += targetCount;

        if (targetCount != 0) {
            if (hitIndex == 0) {
                canProcessHits = CanContinueBattleActionCasts();
            }
            
            if (canProcessHits != 0) {
                for (targetIndex = 0; targetIndex < targetCount; targetIndex++) {
                    if (TryProcessBattleActionTargetHit(targetSlotIndices[targetIndex], g_battleSystem.actionTargetsIncludeKoParty) != 0) {
                        goto end;
                    }
                }
            }
                
            else {
                g_battleSystem.stopRemainingCasts = 1;
                g_battleSystem.resolvedCastCount--;
                break;
            }
        } 
            
        else {
            g_battleSystem.stopRemainingCasts = 1;
            g_battleSystem.resolvedCastCount--;
            break;
        }
    }


    end:
    targetResultCount = 0;
    if (g_battleSystem.actionFailed == 0) {
        targetResultCount = totalTargetCount;
    }
    FinalizeBattleActionTargetResultCount(targetResultCount);
}

void FinalizeBattleActionTargetResultCount(s32 targetResultCount) {
    g_battleSystem.entries[g_battleSystem.actionEntryIndex++].targetResultCount = targetResultCount;
    g_battleSystem.lastActionTargetResultCount = targetResultCount;
}

u16 BuildBattleTargetGroupMask(u16 requestedTargetMask, u32 includeKnockedOutParty) {
    u32 targetMask;
    if (includeKnockedOutParty == 0) {
        targetMask = BuildBattleLivingTargetMask();
    }

    else {
        targetMask = BuildBattleTargetMaskIncludingKoParty();
    }

    if (requestedTargetMask == BATTLE_ACTION_ALL_SLOTS_MASK) {
        targetMask &= BATTLE_ACTION_ALL_SLOTS_MASK;
    }

    else if (requestedTargetMask > BATTLE_PARTY_TARGET_MASK) {
        targetMask &= BATTLE_ACTION_ENEMY_SLOTS_MASK;
    }

    else {
        targetMask &= BATTLE_PARTY_TARGET_MASK;
    }

    requestedTargetMask = targetMask;

    if (requestedTargetMask == 0) {
        g_battleSystem.header.noValidActionTargets = 1;
    }

    else {
        g_battleSystem.header.noValidActionTargets = 0;
    }

    return requestedTargetMask;
}

u16 FilterOrReplaceBattleTargetMask(u16 requestedTargetMask, u32 includeKnockedOutParty) {
    u32 validTargetMask;
    u8 targetSideMask;
    u16 targetMask = requestedTargetMask;

    g_battleSystem.header.noValidActionTargets = 0;

    if (includeKnockedOutParty == 0) {
        validTargetMask = BuildBattleLivingTargetMask();
    }

    else {
        validTargetMask = BuildBattleTargetMaskIncludingKoParty();
    }
    targetMask &= validTargetMask;

    if (targetMask == 0) {
        targetSideMask = BATTLE_PARTY_TARGET_MASK;
        if (requestedTargetMask > BATTLE_PARTY_TARGET_MASK) {
            targetSideMask = BATTLE_ACTION_ENEMY_SLOTS_MASK;
        }

        targetMask = FindBattleFallbackTargetMask(validTargetMask, requestedTargetMask, targetSideMask);
    }

    return targetMask;
}

u16 FindBattleFallbackTargetMask(u16 validTargetMask, u16 requestedTargetMask, u16 targetSideMask) {
    s32 shiftIndex;
    u16 availableTargetsOnSide;
    u16 higherSlotMask;
    u16 lowerSlotMask;

    if (g_battleSystem.preserveActionTargetMask != 0) {
        return requestedTargetMask;
    }

    availableTargetsOnSide = validTargetMask & targetSideMask;
    lowerSlotMask = higherSlotMask = requestedTargetMask;

    for (shiftIndex = 0; shiftIndex < BATTLE_ACTION_TARGET_MASK_SEARCH_BITS; shiftIndex++) {
        higherSlotMask <<= 1;
        if (availableTargetsOnSide & higherSlotMask) {
            return higherSlotMask;
        }
    }

    for (shiftIndex = 0; shiftIndex < BATTLE_ACTION_TARGET_MASK_SEARCH_BITS; shiftIndex++) {
        lowerSlotMask >>= 1;
        if (availableTargetsOnSide & lowerSlotMask) {
            return lowerSlotMask;
        }
    }

    g_battleSystem.header.noValidActionTargets = 1;
    return requestedTargetMask;
}

u8 WriteBattleMaskBitIndices(u32 mask, u8* bitIndices) {
    u16 narrowedMask = mask;
    s32 setBitCount;
    u16 bit;
    s32 bitIndex;

    setBitCount = 0;
    bit = 1;

    for (bitIndex = 0; bitIndex < BATTLE_BIT_INDEX_MASK_WIDTH; bitIndex++) {
        if (narrowedMask & bit) {
            *bitIndices++ = bitIndex;
            setBitCount++;
        }

        bit <<= 1;
    }
    
    return setBitCount;
}

s32 CanContinueBattleActionCasts(void) {
    if ((g_battleSystem.activeActionTaskQueueIndex == 0) || (g_battleSystem.resolvedCastCount == 0)) {
        return 1;
    }

    if(g_battleSystem.processingReflectedMagic != 0) {
        return 1;
    }

    if (g_battleCommandBuffer.commandId == BATTLE_COMMAND_SLOT) {
        if (g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].status & STATUS_KO) {
            goto cannotContinueCasts;
        }

        return 1;
    }


    if (g_battleSystem.resolvedCastCount == 1) {
        if (!(g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].flags & BATTLE_STATUS_DOUBLE) && !(g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].flags & BATTLE_STATUS_TRIPLE)) {
            return 0;
        }
    }

    if ((g_battleSystem.resolvedCastCount == 2) && !((g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].flags & BATTLE_STATUS_TRIPLE))) {
      return 0;
    }

    if ((g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].status & (STATUS_KO | STATUS_PETRIFY | STATUS_SILENCE | STATUS_BERSERK))) {
        return 0;
    }

    if ((g_battleSystem.entities[g_battleCommandBuffer.actorSlotIndex].flags & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP | BATTLE_STATUS_CONFUSE))) {
        cannotContinueCasts:
        return 0;
    }

    return 1;
}

s32 TryProcessBattleActionTargetHit(s32 targetSlotIndex, s32 includeKnockedOutParty) {
    if (((includeKnockedOutParty == 0) || (targetSlotIndex >= BATTLE_PARTY_SLOT_COUNT)) && (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO)) {
        g_battleSystem.stopRemainingCasts = 1;
        g_battleSystem.resolvedCastCount--;
        return 1;
    }

    ResolveBattleActionHitForTarget(targetSlotIndex);
    AppendBattleActionResult(targetSlotIndex);
    return 0;
}

void AppendBattleActionResult(s32 targetSlotIndex) {
    BattleTargetEffectResult *targetResult;

    targetResult = &g_battleSystem.actionResults[g_battleSystem.actionResultIndex++];
    targetResult->primary.slotIndex = targetSlotIndex;
    targetResult->primary.hitAnimationId = g_battleCommandBuffer.hitAnimationId;
    targetResult->primary.effectFlags = g_battleCommandBuffer.effectFlags;
    targetResult->primary.outcomeFlags = g_battleCommandBuffer.outcomeFlags;
    targetResult->primary.persistentStatus.value = g_battleCommandBuffer.primaryPersistentStatus;
    targetResult->primary.hpAmount = g_battleCommandBuffer.primaryHpAmount;
    targetResult->primary.battleStatus.value = g_battleCommandBuffer.primaryBattleStatus;
    targetResult->secondary.slotIndex = g_battleCommandBuffer.secondaryTargetSlotIndex;
    targetResult->secondary.hitAnimationId = g_battleCommandBuffer.secondaryHitAnimationId;
    targetResult->secondary.effectFlags = g_battleCommandBuffer.secondaryEffectFlags;
    targetResult->secondary.outcomeFlags = g_battleCommandBuffer.secondaryOutcomeFlags;
    targetResult->secondary.persistentStatus.value = g_battleCommandBuffer.secondaryPersistentStatus;
    targetResult->secondary.hpAmount = g_battleCommandBuffer.secondaryHpAmount;
    targetResult->secondary.battleStatus.value = g_battleCommandBuffer.secondaryBattleStatus;
}

static void UpdateBattleEntityAtbAndRequestTurn(s32 entitySlotIndex) {
    if (AdvanceBattleEntityAtb(entitySlotIndex) != 0) {
        if (!((g_battleSystem.entities[entitySlotIndex].status & STATUS_PETRIFY) ||
              (g_battleSystem.entities[entitySlotIndex].flags & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) ||
              (g_battleSystem.entities[entitySlotIndex].controlFlags &
               (BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED | BATTLE_ENTITY_CONTROL_TURN_REQUESTED)))) {
            if ((g_battleSystem.entities[entitySlotIndex].status & STATUS_BERSERK) ||
                (g_battleSystem.entities[entitySlotIndex].flags & (BATTLE_STATUS_CONFUSE | BATTLE_STATUS_ANGEL_WING))) {
                RequestAutomaticBattleEntityTurn(entitySlotIndex);
                g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED;
            } else {
                RequestBattleEntityTurn(entitySlotIndex);
                g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_TURN_REQUESTED;
            }
        }
    }

    SyncBattlePartyAtb(entitySlotIndex);
}

static void TickBattleGfSummonTimers(void) {
    s32 partySlotIndex;
    BattleCharData *character;
    s32 timeLeft;
    s32 decrement;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        character = &g_battleChars.chars[partySlotIndex];
        if (!(g_battleSystem.entities[partySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_GF_SUMMON_PAUSED)) {
            timeLeft = character->summoningTimeLeft;
            if (timeLeft != 0) {
                if (character->battleStatus & BATTLE_STATUS_HASTE) {
                    decrement = BATTLE_GF_SUMMON_HASTE_TICK;
                } else {
                    decrement = BATTLE_GF_SUMMON_NORMAL_TICK;
                }

                if (character->battleStatus & BATTLE_STATUS_SLOW) {
                    decrement = BATTLE_GF_SUMMON_SLOW_TICK;
                }

                timeLeft -= decrement;
                if (timeLeft < 0) {
                    timeLeft = 0;
                }

                character->summoningTimeLeft = timeLeft;
            }
        }
    }
}

void UpdateBattleAtbLogic(void) {
    s32 entitySlotIndex;

    if (g_battleSystem.battleLogicBusy == 0) {
        g_battleSystem.atbUpdateActive = 0;
        if ((g_battleSystem.atbUpdatesEnabled != 0) && (CanAdvanceBattleAtb() != 0) && (g_battleSystem.header.actionProcessingLocked == 0)) {
            g_battleSystem.atbUpdateActive = 1;
            entitySlotIndex = 0;
            TickBattleGfSummonTimers();
            while (entitySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT) {
                if ((g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) && !(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) && !(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_AI_ENTITY_ACTION_DISABLED)) {
                    UpdateBattleEntityAtbAndRequestTurn(entitySlotIndex);
                }
                
                entitySlotIndex++;
            }
        }
        
        if (g_battleSystem.pauseAllowed != 0) {
            UpdateBattleEscapeAttemptFromInput();
        }
    }
}

void InitializeBattleEntityAtb(s32 entitySlotIndex) {
    BattleEntity *entity;

    entity = &g_battleSystem.entities[entitySlotIndex];
    entity->maxAtb = (g_gameState.config.battleSpeed + 1) * BATTLE_ATB_BASE_TIME;
    entity->curAtb = 0;
}

void RollBattleEntityStartingAtb(u32 entitySlotIndex) {
    s32 randomRoll;
    BattleEntity *entity;

    randomRoll = NextBattleRandomByte() & BATTLE_STARTING_ATB_RANDOM_MASK;
    entity = &g_battleSystem.entities[entitySlotIndex];

    entity->curAtb = (entity->maxAtb / BATTLE_ATB_PERCENT_DIVISOR) *
        (randomRoll + entity->stats[BATTLE_STAT_SPD] / BATTLE_STARTING_ATB_SPEED_DIVISOR - BATTLE_STARTING_ATB_ROLL_BIAS);

    if (entity->maxAtb < entity->curAtb) {
        entity->curAtb = entity->maxAtb;
    }

    if (entity->curAtb < 0) {
        entity->curAtb = 0;
    }
}

void ClearBattleEntityAtb(s32 entitySlotIndex) {
    g_battleSystem.entities[entitySlotIndex].curAtb = 0;
}

static s32 AdvanceBattleEntityAtb(s32 entitySlotIndex) {
    s32 atbRate;
    BattleEntity *entity;

    if ((g_battleSystem.entities[entitySlotIndex].flags & (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) ||
        (g_battleSystem.entities[entitySlotIndex].status & STATUS_PETRIFY)) {
        return 0;
    }

    entity = &g_battleSystem.entities[entitySlotIndex];
    atbRate = BATTLE_ATB_NORMAL_RATE;
    if (entity->flags & BATTLE_STATUS_HASTE) {
        atbRate = BATTLE_ATB_HASTE_RATE;
    }

    if (entity->flags & BATTLE_STATUS_SLOW) {
        atbRate = BATTLE_ATB_SLOW_RATE;
    }

    entity->curAtb += ((entity->stats[BATTLE_STAT_SPD] + BATTLE_ATB_SPEED_BONUS) *
                      g_kernel.misc.atbSpeed * atbRate) / BATTLE_ATB_PERCENT_DIVISOR;

    if (entity->maxAtb <= entity->curAtb) {
        entity->curAtb = entity->maxAtb;
        return 1;
    }

    return 0;
}

void SyncBattlePartyAtb(s32 entitySlotIndex) {
    BattleEntity *entity;
    BattleCharData *character;

    entity = &g_battleSystem.entities[entitySlotIndex];
    character = &g_battleChars.chars[entitySlotIndex];

    if (entitySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        character->currentAtb = entity->curAtb;
        character->maxAtb = entity->maxAtb;
    }
}

/**
 * @brief Set up entity battle data and process action.
 *
 * Reads the entity index from g_battleSystem[0x12F2], computes the entity
 * data pointer (stride 44 at offset 0xD64) and status pointer (offset 0x1100),
 * calls ReleaseBattleTaskLink to initialize them, then ClearBattleQueuedActionSlot to process.
 *
 * @param a0 Battle action parameter.
 */
void ReleaseActiveBattleActionQueueSlot(s32 queueSlotIndex) {
    u8 queueIndex = g_battleSystem.activeActionTaskQueueIndex;

    ReleaseBattleTaskLink(queueSlotIndex, g_battleSystem.actionQueueLinks[queueIndex], &g_battleSystem.actionQueueHeads[queueIndex]);
    ClearBattleQueuedActionSlot(queueSlotIndex, queueIndex);
}

s32 CountBattleQueuedActionsForActor(s32 actorSlotIndex) {
    s32 queuedActionCount;
    s32 queueSlotIndex;

    for (queuedActionCount = 0, queueSlotIndex = 0; queueSlotIndex < BATTLE_ACTION_TASK_SLOT_COUNT; queueSlotIndex++) {
       if (g_battleSystem.actionQueueEntries[BATTLE_DEFERRED_ACTION_QUEUE_BANK][queueSlotIndex][0].actorSlotIndex == actorSlotIndex) {
            queuedActionCount++;
        }
        if (g_battleSystem.actionQueueEntries[BATTLE_EXECUTING_ACTION_QUEUE_BANK][queueSlotIndex][0].actorSlotIndex == actorSlotIndex) {
            queuedActionCount++;
        }
    }

    return queuedActionCount;
}

void RemoveBattleQueuedActionsForActor(s32 actorSlotIndex) {
    s32 queueSlotIndex;

    for (queueSlotIndex = 0; queueSlotIndex < BATTLE_ACTION_TASK_SLOT_COUNT; queueSlotIndex++) {
        if (g_battleSystem.actionQueueEntries[BATTLE_DEFERRED_ACTION_QUEUE_BANK][queueSlotIndex][0].actorSlotIndex == actorSlotIndex) {
            ReleaseBattleTaskLink(queueSlotIndex, g_battleSystem.actionQueueLinks[BATTLE_DEFERRED_ACTION_QUEUE_BANK], &g_battleSystem.actionQueueHeads[BATTLE_DEFERRED_ACTION_QUEUE_BANK]);
            ClearBattleQueuedActionSlot(queueSlotIndex, BATTLE_DEFERRED_ACTION_QUEUE_BANK);
        }

        if (g_battleSystem.actionQueueEntries[BATTLE_EXECUTING_ACTION_QUEUE_BANK][queueSlotIndex][0].actorSlotIndex == actorSlotIndex) {
            ReleaseBattleTaskLink(queueSlotIndex, g_battleSystem.actionQueueLinks[BATTLE_EXECUTING_ACTION_QUEUE_BANK], &g_battleSystem.actionQueueHeads[BATTLE_EXECUTING_ACTION_QUEUE_BANK]);
            ClearBattleQueuedActionSlot(queueSlotIndex, BATTLE_EXECUTING_ACTION_QUEUE_BANK);
        }
    }
}

void ClearBattleQueuedActionSlot(s32 actionSlotIndex, s32 queueIndex) {
    s32 subentryIndex;
    s32 targetMaskIndex;

    for (subentryIndex = 0; subentryIndex < BATTLE_ACTION_QUEUE_SUBENTRY_COUNT; subentryIndex++) {
        g_battleSystem.actionQueueEntries[queueIndex][actionSlotIndex][subentryIndex].actorSlotIndex =
            BATTLE_INVALID_ENTITY_SLOT;

        for (targetMaskIndex = 0; targetMaskIndex < BATTLE_ACTION_TARGET_MASK_COUNT; targetMaskIndex++) {
            g_battleSystem.actionQueueEntries[queueIndex][actionSlotIndex][subentryIndex].targetMasks[targetMaskIndex] = 0;
        }
    }
}

void QueueBattleAiScriptEvent(s32 actorSlotIndex, s16 aiScriptType, s32 queuePath) {
    BattleQueuedAction *queuedAction;
    s32 queueSlotIndex;

    if (queuePath != BATTLE_AI_QUEUE_DEFAULT_PATH) {
        queueSlotIndex = AllocateBattleTaskLink(g_battleSystem.actionQueueLinks[BATTLE_AI_QUEUE_DEFERRED_PATH],
                                                &g_battleSystem.actionQueueHeads[BATTLE_AI_QUEUE_DEFERRED_PATH],
                                                BATTLE_ACTION_TASK_SLOT_COUNT);
        queuedAction = &g_battleSystem.actionQueueEntries[BATTLE_AI_QUEUE_DEFERRED_PATH][queueSlotIndex][0];
    } else {
        g_battleSystem.entities[actorSlotIndex].pendingAiScriptType = 0;
        queueSlotIndex = AllocateBattleTaskLink(g_battleSystem.actionQueueLinks[BATTLE_AI_QUEUE_DEFAULT_PATH],
                                                &g_battleSystem.actionQueueHeads[BATTLE_AI_QUEUE_DEFAULT_PATH],
                                                BATTLE_ACTION_TASK_SLOT_COUNT);
        queuedAction = &g_battleSystem.actionQueueEntries[BATTLE_AI_QUEUE_DEFAULT_PATH][queueSlotIndex][0];
    }

    queuedAction->actorSlotIndex = actorSlotIndex;
    queuedAction->commandId = BATTLE_COMMAND_TYPE_AI_SCRIPT_EVENT;
    queuedAction->actionId.aiScriptType = aiScriptType;
    queuedAction->secondaryAbilityId = 0;
    queuedAction->targetMasks[2] = 0;
    queuedAction->targetMasks[1] = 0;
    queuedAction->targetMasks[0] = 0;
}

void PrepareBattlePendingAction(s32 actorSlotIndex, s32 commandId, s32 abilityId, s32 secondaryAbilityId, u16 targetMask, s32 commandParameter, BattlePendingAction * pendingAction) {
    if (!(g_battleSystem.entities[actorSlotIndex].status & STATUS_KO)) {
        pendingAction->actorSlotIndex = actorSlotIndex;
        pendingAction->commandId = commandId;
        pendingAction->abilityId = abilityId;
        pendingAction->secondaryAbilityId = secondaryAbilityId;
        pendingAction->targetMask = targetMask;
        pendingAction->commandParameter = commandParameter;
        pendingAction->pending = BATTLE_PENDING_ACTION_READY;
        return;
    }

    if (commandId == BATTLE_COMMAND_ITEM) {
        g_battleSystem.entities[actorSlotIndex].actionArguments.reservedItemIds[0] = abilityId;
    }
}

static void MarkBattlePartyActorActionReady(u32 actorSlotIndex) {
    BattleActionQueueArguments *queueArguments;

    g_battleSystem.entities[actorSlotIndex].flags &= ~(BATTLE_STATUS_DEFEND | BATTLE_STATUS_BACK_ATTACKED);
    queueArguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_SET_ACTION_READY, BATTLE_QUEUE_PRIORITY_HIGH, 0);
    queueArguments->entity.slotIndex = actorSlotIndex;
    QueueBattleStatusModelFlagChange(actorSlotIndex, 1, BATTLE_STATUS_DEFEND_INDEX, 0);
    QueueBattleStatusModelFlagChange(actorSlotIndex, 1, BATTLE_STATUS_BACK_ATTACKED_INDEX, 0);
    g_battleChars.chars[actorSlotIndex].battleStatus = g_battleSystem.entities[actorSlotIndex].flags & BATTLE_PARTY_STATUS_SNAPSHOT_MASK;
}

void QueuePendingBattleEnemyAiTurnScripts(void) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_ENEMY_SLOT_FIRST; enemySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (g_battleSystem.entities[enemySlotIndex].controlFlags & BATTLE_AI_ENTITY_TURN_PENDING) {
            QueueBattleAiScriptEvent(enemySlotIndex, BATTLE_AI_SCRIPT_TURN, BATTLE_AI_QUEUE_DEFERRED_PATH);
            g_battleSystem.entities[enemySlotIndex].controlFlags &= ~BATTLE_AI_ENTITY_TURN_PENDING;
        }
    }
}

void QueuePendingBattlePartyActions(BattlePendingAction *pendingActions) {
    s32 pendingActionIndex;
    s32 targetMaskIndex;
    s32 queuedActionIndex;
    s32 queueBankIndex;
    BattleQueuedAction *queuedAction;

    queueBankIndex = BATTLE_DEFERRED_ACTION_QUEUE_BANK;
    for (pendingActionIndex = 0; pendingActionIndex < BATTLE_PENDING_ACTION_SLOT_COUNT; pendingActionIndex++) {
        BattlePendingAction *pendingAction = &pendingActions[pendingActionIndex];
        if (pendingAction->pending == 0) {
            return;
        }

        queuedActionIndex = targetMaskIndex = 0;
        switch (pendingAction->commandId) {
            case BATTLE_COMMAND_MAGIC:
                if (pendingActionIndex == 0) {
                    g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_DEFERRED_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_DEFERRED_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                    MarkBattlePartyActorActionReady(pendingAction->actorSlotIndex);
                }
                targetMaskIndex = pendingActionIndex;
                break;

            case BATTLE_COMMAND_DOUBLE_ITEM:
            case BATTLE_COMMAND_ITEM:
                if (pendingActionIndex == 0) {
                    g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_DEFERRED_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_DEFERRED_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                    MarkBattlePartyActorActionReady(pendingAction->actorSlotIndex);
                }

                g_battleSystem.entities[pendingAction->actorSlotIndex].actionArguments.reservedItemIds[pendingActionIndex] = pendingAction->abilityId;
                queuedActionIndex = pendingActionIndex;
                break;

            case BATTLE_COMMAND_SLOT:
                if (pendingActionIndex == 0) {
                    g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_EXECUTING_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_EXECUTING_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                    queueBankIndex = BATTLE_EXECUTING_ACTION_QUEUE_BANK;
                    MarkBattlePartyActorActionReady(pendingAction->actorSlotIndex);
                }
                targetMaskIndex = pendingActionIndex;
                break;

            case BATTLE_COMMAND_RENZOKUKEN:
            case BATTLE_COMMAND_DUEL:
            case BATTLE_COMMAND_SHOT:
            case BATTLE_COMMAND_BLUE_MAGIC:
            case BATTLE_COMMAND_FIRE_CROSS ... BATTLE_COMMAND_MASSIVE_ANCHOR:
                g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_EXECUTING_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_EXECUTING_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                queueBankIndex = BATTLE_EXECUTING_ACTION_QUEUE_BANK;
                MarkBattlePartyActorActionReady(pendingAction->actorSlotIndex);
                break;

            case BATTLE_COMMAND_TYPE_GF_SUMMON:
                g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_EXECUTING_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_EXECUTING_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                queueBankIndex = BATTLE_EXECUTING_ACTION_QUEUE_BANK;
                break;

            case BATTLE_COMMAND_NONE:
                g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_DEFERRED_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_DEFERRED_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                break;

            default:
                g_battlePendingActionQueueSlotIndex = AllocateBattleTaskLink(
                    g_battleSystem.actionQueueLinks[BATTLE_DEFERRED_ACTION_QUEUE_BANK],
                    &g_battleSystem.actionQueueHeads[BATTLE_DEFERRED_ACTION_QUEUE_BANK], BATTLE_ACTION_TASK_SLOT_COUNT);
                MarkBattlePartyActorActionReady(pendingAction->actorSlotIndex);
                break;
        }

        g_battleSystem.actionQueueEntries[queueBankIndex][g_battlePendingActionQueueSlotIndex][queuedActionIndex].targetMasks[targetMaskIndex] = pendingAction->targetMask;

        queuedAction = &g_battleSystem.actionQueueEntries[queueBankIndex][g_battlePendingActionQueueSlotIndex][queuedActionIndex];
        queuedAction->actorSlotIndex = pendingAction->actorSlotIndex;
        queuedAction->commandId = pendingAction->commandId;
        queuedAction->actionId.abilityId = pendingAction->abilityId;
        queuedAction->secondaryAbilityId = pendingAction->secondaryAbilityId;
        queuedAction->commandParameter = pendingAction->commandParameter;

        pendingAction->pending = 0;
    }
}

void PrepareBattleCommandPendingActions(s32 actionSlotIndex, s32 partySlotIndex, s32 commandId, s32 commandArgument, u16 targetMask) {
    s32 castIndex;

    switch (commandId) {
        case BATTLE_COMMAND_SLOT:
            for (castIndex = 0; castIndex < g_battleSystem.selphieSlotsCastCount; castIndex++) {
                PrepareBattlePendingAction(
                    partySlotIndex, commandId, g_battleSystem.selphieSlotsSpellId, 0,
                    SelectBattleTargetMaskFromPartyPerspective(g_kernel.magic[g_battleSystem.selphieSlotsSpellId].targetInfo) |
                        BuildBattleActionTargetModifierFlags(g_kernel.magic[g_battleSystem.selphieSlotsSpellId].targetInfo),
                    0, &g_battleSystem.pendingPartyActions[partySlotIndex].actions[castIndex]);
            }
            return;

        case BATTLE_COMMAND_COMBINE:
            if (commandArgument == BATTLE_COMBINE_FIXED_COMMAND_ARGUMENT) {
                PrepareBattlePendingAction(
                    partySlotIndex, commandId, commandArgument, BATTLE_COMBINE_FIXED_ATTACK_INDEX,
                    targetMask, 0, &g_battleSystem.pendingPartyActions[partySlotIndex].actions[actionSlotIndex]);
                return;
            }

            g_battleSystem.selectedCombineAttackIndex = SelectAvailableBattleLimitBreakIndex(
                g_battleSystem.entities[partySlotIndex].crisisLevel,
                g_gameState.mainData.limitBreaks.angeloCompleted >> BATTLE_ANGELO_ATTACK_MASK_SHIFT);
            PrepareBattlePendingAction(
                partySlotIndex, commandId, commandArgument, g_battleSystem.selectedCombineAttackIndex,
                SelectBattleTargetMaskFromPartyPerspective(g_kernel.rinoaLimitBreaks2[g_battleSystem.selectedCombineAttackIndex].targetInfo) |
                    BuildBattleActionTargetModifierFlags(g_kernel.rinoaLimitBreaks2[g_battleSystem.selectedCombineAttackIndex].targetInfo),
                0, &g_battleSystem.pendingPartyActions[partySlotIndex].actions[actionSlotIndex]);
            return;
    }

    PrepareBattlePendingAction(partySlotIndex, commandId, commandArgument, 0, targetMask, 0,
                               &g_battleSystem.pendingPartyActions[partySlotIndex].actions[actionSlotIndex]);
}
