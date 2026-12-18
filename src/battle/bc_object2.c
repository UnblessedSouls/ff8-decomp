#include "common.h"
#include "ability.h"
#include "battle.h"
#include "status.h"
#include "kernel.h"
#include "gamestate.h"
#include "game.h"
#include "item.h"
#include "psxsdk/libetc.h"
#include "battle/bc_object1.h"
#include "battle/bc_object2.h"
#include "battle/bc_object6.h"
#include "battle/bc_object7.h"
#include "battle/bc_object9.h"
#include "battle/bc_object12.h"

/**
 * @file bc_object2.c
 * @brief Resolves battle hits, damage, healing, status effects.
 *
 * Loads attack parameters and handles reflection, revival, and command-specific effects.
 */

enum {
    BATTLE_MOOGLE_DANCE_HEALING_MESSAGE = 0x36,
    BATTLE_MOOGLE_DANCE_PERCENT_DIVISOR = 100
};

enum {
    BATTLE_STATUS_SPEED_CHANGE_MASK = BATTLE_STATUS_HASTE | BATTLE_STATUS_SLOW | BATTLE_STATUS_STOP,
    BATTLE_STATUS_AURA_CURSE_MASK = BATTLE_STATUS_AURA | BATTLE_STATUS_CURSE
};

enum {
    BATTLE_ENEMY_LEVEL_MULTIPLIER_BASE = 8,
    BATTLE_MESSAGE_LEVEL_LABEL = 0x58,
    BATTLE_MESSAGE_LEVEL_INCREASE = 0x59,
    BATTLE_MESSAGE_LEVEL_DECREASE = 0x5F
};

enum {
    BATTLE_PARTY_ABILITY_COMMAND_SLOT_COUNT = 4,
    BATTLE_PARTY_STORED_PERSISTENT_STATUS_MASK = 0x7F,
    BATTLE_PARTY_STORED_BATTLE_STATUS_MASK = 0x030E7FFF
};

enum {
    BATTLE_ATTACK_STATUS_ACCURACY_SKIP_RESISTANCE = 255,
    BATTLE_ATTACK_STATUS_ACCURACY_SKIP_ROLL = 250,
    BATTLE_ATTACK_STATUS_STAT_DIVISOR = 4,
    BATTLE_ATTACK_STATUS_PERCENT_SCALE = 100,
    BATTLE_PERSISTENT_STATUS_RESISTANCE_END = BATTLE_RESISTANCE_ZOMBIE + 1,
    BATTLE_TEMPORARY_STATUS_RESISTANCE_START = BATTLE_RESISTANCE_SLEEP,
    BATTLE_TEMPORARY_STATUS_RESISTANCE_END = 40
};

enum {
    BATTLE_DAMAGE_CATEGORY_PHYSICAL = 0,
    BATTLE_DAMAGE_CATEGORY_MAGICAL = 1,
    BATTLE_ACTION_STATUS_FLAG_DRAIN = 1 << 15,
    BATTLE_STATUS_THUNDER_RETALIATION = 1 << 22,
    BATTLE_RETALIATION_HP_DIVISOR = 10,
    BATTLE_DAMAGE_PERCENT_SCALE = 100,
    BATTLE_POISON_MIN_PERCENT = 5,
    BATTLE_POISON_PERCENT_RANGE = 5,
    BATTLE_RETURN_DAMAGE_DIVISOR = 4,
    BATTLE_DARKSIDE_HP_COST_DIVISOR = 10,
    BATTLE_REGEN_HP_DIVISOR = 20,
    BATTLE_ELEMENT_DAMAGE_BASE = 900,
    BATTLE_ATTACK_CATEGORY_MASK = 3,
    BATTLE_ATTACK_DAMAGE_TYPE_TARGET_CURRENT_HP = 1,
    BATTLE_ATTACK_DAMAGE_TYPE_ATTACKER_MAX_HP = 3,
    BATTLE_ATTACK_DAMAGE_TYPE_TARGET_KILLS = 16,
    BATTLE_ATTACK_DAMAGE_TYPE_IGNORE_DEFENSE = 19,
    BATTLE_PHYSICAL_POWER_SCALE = 16,
    BATTLE_ATTACKER_MAX_HP_MULTIPLIER = 5,
    BATTLE_ZOMBIE_HOLY_DEFENSE = 700,
    BATTLE_ELEMENT_NEUTRAL_DEFENSE = 800,
    BATTLE_ELEMENT_PERCENT_PRODUCT_SCALE = 10000
};

enum {
    BATTLE_SPECIAL_DAMAGE_POWER_MINUS_MODIFIER = 11,
    BATTLE_SPECIAL_DAMAGE_LEAVE_ONE_HP = 12,
    BATTLE_SPECIAL_DAMAGE_NEXT_THOUSAND = 13,
    BATTLE_SPECIAL_DAMAGE_ONE_HP = 18,
    BATTLE_SPECIAL_DAMAGE_POWER_SCALE = 100,
    BATTLE_SPECIAL_DAMAGE_STEP = 1000
};

enum {
    BATTLE_RECOVERY_MAGIC_POWER = 7,
    BATTLE_RECOVERY_MAGIC_MAX_HP_FRACTION = 8,
    BATTLE_RECOVERY_ACTOR_MISSING_HP = 9,
    BATTLE_RECOVERY_FIXED_POWER = 14,
    BATTLE_RECOVERY_ROLLED_MAX_HP_FRACTION = 15,
    BATTLE_RECOVERY_HP_DENOMINATOR = 16,
    BATTLE_RECOVERY_FIXED_UNIT = 50,
    BATTLE_RECOVERY_PERSISTENT_STATUS_COUNT = 7,
    BATTLE_RECOVERY_TEMPORARY_STATUS_FIRST = 8,
    BATTLE_RECOVERY_STATUS_LIMIT = 40,
    BATTLE_ATTACK_CATEGORY_MED_DATA_ELIGIBLE = 2
};

enum {
    BATTLE_ATTACK_TYPE_NO_HP_DISPLAY = 0,
    BATTLE_ATTACK_TYPE_PHYSICAL = 1,
    BATTLE_ATTACK_TYPE_MAGICAL = 2,
    BATTLE_ATTACK_TYPE_MAGIC_RECOVERY = 3,
    BATTLE_ATTACK_TYPE_FIXED_RECOVERY = 4,
    BATTLE_ATTACK_TYPE_PARTIAL_REVIVAL = 5,
    BATTLE_ATTACK_TYPE_FULL_REVIVAL = 6,
    BATTLE_ATTACK_TYPE_PHYSICAL_CURRENT_HP_FRACTION = 7,
    BATTLE_ATTACK_TYPE_MAGIC_CURRENT_HP_FRACTION = 8,
    BATTLE_ATTACK_TYPE_ALTERNATE_PHYSICAL = 9,
    BATTLE_ATTACK_TYPE_GUNBLADE = 10,
    BATTLE_ATTACK_TYPE_GF = 11,
    BATTLE_ATTACK_TYPE_SCAN = 12,
    BATTLE_ATTACK_TYPE_LEVEL_DOWN = 13,
    BATTLE_ATTACK_TYPE_GF_IGNORE_SPIRIT = 15,
    BATTLE_ATTACK_TYPE_LEVEL_UP = 16,
    BATTLE_ATTACK_TYPE_CARD = 17,
    BATTLE_ATTACK_TYPE_ATTACKER_MAX_HP = 18,
    BATTLE_ATTACK_TYPE_DEVOUR = 19,
    BATTLE_ATTACK_TYPE_GF_MAX_HP_FRACTION = 20,
    BATTLE_ATTACK_TYPE_MAGIC_MAX_HP_RECOVERY = 21,
    BATTLE_ATTACK_TYPE_MAGIC_IGNORE_SPIRIT = 22,
    BATTLE_ATTACK_TYPE_RANDOM_ITEM = 23,
    BATTLE_ATTACK_TYPE_JUNCTIONED_GF_EFFECT = 24,
    BATTLE_ATTACK_TYPE_ACTOR_MISSING_HP_RECOVERY = 25,
    BATTLE_ATTACK_TYPE_LEVEL_MULTIPLE_MAGIC = 26,
    BATTLE_ATTACK_TYPE_POWER_MINUS_MODIFIER = 27,
    BATTLE_ATTACK_TYPE_LEAVE_ONE_HP = 28,
    BATTLE_ATTACK_TYPE_NEXT_THOUSAND = 29,
    BATTLE_ATTACK_TYPE_ROLLED_MAX_HP_RECOVERY = 32,
    BATTLE_ATTACK_TYPE_STEP_COUNT = 33,
    BATTLE_ATTACK_TYPE_TARGET_KILLS = 34,
    BATTLE_ATTACK_TYPE_ONE_HP = 35,
    BATTLE_ATTACK_TYPE_PHYSICAL_IGNORE_DEFENSE = 36
};

enum {
    BATTLE_BLUE_MAGIC_CRISIS_LEVEL_COUNT = 4,
    BATTLE_SCAN_HISTORY_WORD_BITS = 32
};

enum {
    BATTLE_CARD_CHANCE_SCALE = 256,
    BATTLE_CARD_ALTERNATE_ROLL_LIMIT = 16,
    BATTLE_DEVOUR_STATUS_ACCURACY = 200,
    BATTLE_DEVOUR_ENTRY_NONE = 0xFF,
    BATTLE_DEVOUR_RESULT_FAILED = 8,
    BATTLE_DEVOUR_HP_DENOMINATOR = 16
};

enum {
    BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY = 0x04000000,
    BATTLE_ELEMENT_EARTH_MASK = 1 << JUNCTION_ELEMENT_EARTH
};

enum {
    BATTLE_HIT_RATE_ALWAYS_HIT = 0xFF
};

enum {
    BATTLE_DARKNESS_HIT_RATE_DIVISOR = 4,
    BATTLE_ATTACKER_LUCK_DIVISOR = 2,
    BATTLE_HIT_RATE_PERCENT_SCALE = 100
};

enum {
    BATTLE_DEFENSE_TYPE_PHYSICAL = 0,
    BATTLE_DEFENSE_TYPE_MAGICAL = 1
};

enum {
    BATTLE_DAMAGE_RANDOM_MULTIPLIER_RANGE = 33,
    BATTLE_DAMAGE_RANDOM_MULTIPLIER_OFFSET = 239
};

enum {
    BATTLE_HIT_ANIMATION_DEFAULT = 4,
    BATTLE_HIT_ANIMATION_SUPPRESSED = 0xFF,

    BATTLE_PHYSICAL_STRENGTH_DIVISOR = 16,
    BATTLE_DAMAGE_DEFENSE_BASE = 265,
    BATTLE_DAMAGE_FIXED_SCALE = 256,

    BATTLE_GUNBLADE_DAMAGE_POWER_SCALE = 32,
    BATTLE_GUNBLADE_TRIGGER_TIMING_DIVISOR = 20,
    BATTLE_GUNBLADE_BASE_DAMAGE_FACTOR = 2
};

enum {
    BATTLE_HIT_ANIMATION_NONE = 0,
    BATTLE_HIT_ANIMATION_DAMAGE_FALLBACK = 5,
    BATTLE_HIT_ANIMATION_CRITICAL_HIT = 6,
    BATTLE_HIT_ANIMATION_PHYSICAL_MISS = 9
};

enum {
    BATTLE_GUNBLADE_TRIGGER_SUCCESS_TIMING = 20
};

enum {
    BATTLE_DRAW_DEFAULT_QUANTITY_PENALTY = 1,
    BATTLE_DRAW_RANDOM_RANGE = 32,
    BATTLE_DRAW_LEVEL_BONUS = 10,
    BATTLE_DRAW_QUANTITY_DIVISOR = 5,
    BATTLE_DRAW_MAX_QUANTITY = 9,
    BATTLE_MUG_FAILED_MESSAGE = 17,
    BATTLE_MUG_NOTHING_TO_STEAL_MESSAGE = 18
};

enum {
    BATTLE_ATTACK_FLAG_REFLECTABLE = 0x10
};

enum {
    BATTLE_MAGIC_DAMAGE_STANDARD = 0,
    BATTLE_MAGIC_DAMAGE_GF = 2,
    BATTLE_MAGIC_DAMAGE_MAX_HP_RATIO = 4,
    BATTLE_MAGIC_DAMAGE_GF_IGNORE_SPIRIT = 5,
    BATTLE_MAGIC_DAMAGE_IGNORE_SPIRIT = 6,
    BATTLE_MAGIC_DAMAGE_LEVEL_MULTIPLE = 10,
    BATTLE_MAGIC_DAMAGE_STEP_COUNT = 17,
    BATTLE_MAGIC_DAMAGE_POWER_DIVISOR = 4,
    BATTLE_MAGIC_DAMAGE_HP_DENOMINATOR = 16,
    BATTLE_GF_LEVEL_SCALE = 10,
    BATTLE_GF_POWER_DIVISOR = 8,
    BATTLE_MAGIC_DAMAGE_STEP_COUNT_DIVISOR = 1000
};

enum {
    BATTLE_REVIVAL_STATUS_ACCURACY = 255,
    BATTLE_REVIVAL_CALCULATE_HP = -100000,
    BATTLE_REVIVAL_HP_DIVISOR = 8,
    BATTLE_REVIVAL_MED_DATA_HP_DIVISOR = 4
};

enum {
    BATTLE_COVER_OUTCOME_BASE_MASK = (1 << BATTLE_RESULT_COVER_TARGET_SHIFT) - 1,
    BATTLE_COVER_SLOT_ONE_BITS = 1 << BATTLE_RESULT_COVER_TARGET_SHIFT,
    BATTLE_COVER_SLOT_TWO_BITS = 2 << BATTLE_RESULT_COVER_TARGET_SHIFT,
    BATTLE_HIT_ANIMATION_COVER = 22,
    BATTLE_BERSERK_DAMAGE_NUMERATOR = 3,
    BATTLE_BERSERK_DAMAGE_DENOMINATOR = 2,
    BATTLE_DARKSIDE_DAMAGE_MULTIPLIER = 3,
    BATTLE_DRAW_CAST_RANDOM_BONUS = 10,
    BATTLE_DRAW_CAST_POWER_DIVISOR = 150,
    BATTLE_GF_FULL_DAMAGE_PERCENT = 100
};

enum {
    BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_HIT = 0xF9,
};

static void EncodeBattleCoverHitResult(s32 unusedActorSlotIndex, s32 unusedTargetSlotIndex);
static s32 ApplyBattleKamikazeSelfEjection(s32 targetSlotIndex);
static void ApplyBattleBerserkDamageBonus(s32 actorSlotIndex);
static s32 FindRenzokukenFinisherActionEntryIndex(void);
static BattleActionCommand *PrepareRenzokukenFinisherCommand(void);
static void ClearBattleSleepAndConfuseIfPhysical(s32 targetSlotIndex);
static s32 ResolveBattleAttackHpAmount(s32 attackType, s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower);
static void SetBattleAttackFlags(u8 attackFlags);
static s32 ResolveBattleSpellHpAmount(s32 targetSlotIndex, s32 actorSlotIndex);
static s32 GetBattleBlueMagicParameterIndex(s32 actorSlotIndex, s32 blueMagicId);
static void LoadBattleActionAttackParameters(s32 actorSlotIndex);
static void MarkBattleCerberusDoubleTripleDisplay(void);
static s32 CalculateBattleMagicDamage(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower, u32 damageMode);
static s32 PrepareBattleRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower);
static s32 CalculateBattlePartialRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower);
static s32 CalculateBattleFullRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower);
static s32 GetBattleAverageOwnedGfLevel(void);
static u8 GetBattleBokoLevel(void);
static s32 DoesPetrifyBlockBattleMagicDamage(s32 actorSlotIndex, s32 targetSlotIndex);
static s32 IsBattleMagicDamageTargetImmune(s32 actorSlotIndex, s32 targetSlotIndex);
static s32 IsBattleMagicRecoveryBlocked(s32 actorSlotIndex, s32 targetSlotIndex);
static s32 CalculateBattleSpecialDamage(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damageMode);
static s32 TryRecordBattleMagicReflection(s32 actorSlotIndex, s32 targetSlotIndex);
static s32 CalculateBattlePoisonDamage(s32 targetSlotIndex);
static s32 ConsumeBattleReturnDamage(s32 targetSlotIndex);
static s32 CalculateBattleDarksideHpCost(s32 targetSlotIndex);
static s32 CalculateBattleRegenHpAmount(s32 targetSlotIndex);
static s32 HasBattleModelBeenScanned(s32 modelId);
static void MarkBattleModelScanned(s32 modelId);
static void UpdateBattleScanHistory(s32 targetSlotIndex);
static void SetBattlePartyMagicCommandAvailability(s32 isSilenced, BattleCharData *partyMember);

u16 ResolveBattleRenzokukenFinisherTargetMask(s32 finisherId, u16 selectedTargetMask) {
    s16 finisherTargetMask;

    g_battleSystem.renzokukenFinisherId = finisherId;
    finisherTargetMask = SelectBattleTargetMaskFromPartyPerspective(g_kernel.renzokukenFinishers[finisherId].targetInfo)
           | BuildBattleActionTargetModifierFlags(g_kernel.renzokukenFinishers[finisherId].targetInfo);

    if (finisherTargetMask & BATTLE_TARGET_FLAG_GROUP) {
        return finisherTargetMask;
    }

    return selectedTargetMask;
}

/**
 * @brief Look up entity ability flags with adjusted index.
 *
 * Reads the target info of junctionable GF a0 - 0x40 and combines
 * results of SelectBattleTargetMaskFromPartyPerspective and BuildBattleActionTargetModifierFlags.
 *
 * @param a0 Junctionable GF index plus 0x40.
 * @return Combined ability flags (u16).
 */


u16 GetBattleGfTargetMask(s32 gfEntityId) {
    return SelectBattleTargetMaskFromPartyPerspective(g_kernel.junctionableGfs[gfEntityId - BATTLE_GF_ID_BASE].targetInfo)
         | BuildBattleActionTargetModifierFlags(g_kernel.junctionableGfs[gfEntityId - BATTLE_GF_ID_BASE].targetInfo);
}

/* A pending Renzokuken finisher requires a matching action entry. */
static s32 FindRenzokukenFinisherActionEntryIndex(void) {
    s32 actionEntryIndex;

    for (actionEntryIndex = 0; actionEntryIndex < BATTLE_ACTION_ENTRY_COUNT; actionEntryIndex++) {
        if (g_battleSystem.entries[actionEntryIndex].commandType == BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_SEQUENCE) {
            return actionEntryIndex;
        }
    }
}

static BattleActionCommand *PrepareRenzokukenFinisherCommand(void) {
    BattleActionCommand *finisherEntry;

    finisherEntry = &g_battleSystem.entries[FindRenzokukenFinisherActionEntryIndex()];
    g_battleCommandBuffer.actorSlotIndex = finisherEntry->actorSlotIndex;
    g_battleCommandBuffer.commandId = BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_HIT;
    g_battleCommandBuffer.secondaryAbilityId = g_battleSystem.renzokukenFinisherId;

    return finisherEntry;
}

void ResolveRenzokukenMultiHitFinisher(void) {
    BattleTargetEffectResult *targetResult;
    s32 hitCount;
    s32 hitIndex;

    hitCount = g_kernel.renzokukenFinishers[g_battleSystem.renzokukenFinisherId].hitCount;
    targetResult = PrepareRenzokukenFinisherCommand()->targetResults;
    g_battleSystem.entities[targetResult->primary.slotIndex].remainingHitCount = hitCount;

    for (hitIndex = 0; hitIndex < hitCount; hitIndex++, targetResult++) {
        ResolveBattleActionHitForTarget(targetResult->primary.slotIndex);
        AppendBattleActionResult(targetResult->primary.slotIndex);
    }
}

void ResolveRenzokukenFinisherPerTarget(void) {
    s32 targetResultIndex;
    BattleTargetEffectResult *targetResult;

    targetResult = PrepareRenzokukenFinisherCommand()->targetResults;
    for (targetResultIndex = 0; targetResultIndex < g_battleSystem.lastActionTargetResultCount; targetResultIndex++, targetResult++) {
        ResolveBattleActionHitForTarget(targetResult->primary.slotIndex);
        AppendBattleActionResult(targetResult->primary.slotIndex);
    }
}

s32 IsBattlePhysicalAttackBlocked(s32 targetSlotIndex) {
    if (!(g_battleAttackTemporaryStatusMask & BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY)) {
        if ((g_battleSystem.entities[targetSlotIndex].status &
             STATUS_PETRIFY) ||
            (g_battleSystem.entities[targetSlotIndex].flags &
             (BATTLE_STATUS_INVINCIBLE |
              BATTLE_STATUS_DEFEND |
              BATTLE_STATUS_PHYSICAL_IMMUNE))) {
            return 1;
        }
    }

    return 0;
}

s32 IsBattlePhysicalAttackGuaranteedHit(s32 attackerSlotIndex, s32 targetSlotIndex) {
    if ((g_battleSystem.entities[targetSlotIndex].flags &
         (BATTLE_STATUS_SLEEP | BATTLE_STATUS_STOP)) ||
        g_battleAttackHitRateOrModifier == BATTLE_HIT_RATE_ALWAYS_HIT) {
        return 1;
    }

    return 0;
}

void RollBattlePhysicalAttackCriticalHit(s32 attackerSlotIndex, s32 targetSlotIndex) {
    if (RollBattleChance(
            g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_LCK] + g_battleAttackCriticalHitBonus,
            BATTLE_RANDOM_BYTE_MAX)) {
        g_battleSystem.physicalAttackCriticalHit = 1;
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_CRITICAL_HIT;
    } else {
        g_battleSystem.physicalAttackCriticalHit = 0;
    }
}

s32 CheckBattlePhysicalAttackHit(s32 attackerSlotIndex, s32 targetSlotIndex) {
    s32 hitRate;
    s32 hitChance;

    if (g_battleSystem.entities[attackerSlotIndex].status &
        STATUS_DARKNESS) {
        g_battleAttackHitRateOrModifier /= BATTLE_DARKNESS_HIT_RATE_DIVISOR;
    }

    hitRate = g_battleAttackHitRateOrModifier +
        g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_LCK] /
        BATTLE_ATTACKER_LUCK_DIVISOR;

    hitChance = hitRate -
        g_battleSystem.entities[targetSlotIndex].stats[BATTLE_STAT_EVA] -
        g_battleSystem.entities[targetSlotIndex].stats[BATTLE_STAT_LCK];

    if (hitChance < 0) {
        hitChance = 0;
    }

    return RollBattleChance(hitChance, BATTLE_HIT_RATE_PERCENT_SCALE);
}

s32 GetReconciledBattleStatusBits(s32 previousBattleStatus, s32 *battleStatus, s32 statusMask) {
    s32 currentBattleStatus = *battleStatus;
    previousBattleStatus &= statusMask;
    currentBattleStatus &= statusMask;
    if (currentBattleStatus != previousBattleStatus) {
        currentBattleStatus ^= previousBattleStatus;
    }
    return currentBattleStatus;
}

void ReconcileBattleStatusChanges(s32 previousBattleStatus, s32 *battleStatus) {
    s32 currentBattleStatus = *battleStatus;
    if (currentBattleStatus != previousBattleStatus) {
        s32 unchangedStatusGroups = currentBattleStatus & ~(BATTLE_STATUS_SPEED_CHANGE_MASK | BATTLE_STATUS_AURA_CURSE_MASK);
        *battleStatus = unchangedStatusGroups
                      | GetReconciledBattleStatusBits(previousBattleStatus, battleStatus, BATTLE_STATUS_SPEED_CHANGE_MASK)
                      | GetReconciledBattleStatusBits(previousBattleStatus, battleStatus, BATTLE_STATUS_AURA_CURSE_MASK);
    }
}

s32 TryApplyBattlePersistentStatus(s32 targetSlotIndex, u16* persistentStatuses, s32* temporaryStatuses, s32 statusFlag) {
    if ((g_battleSystem.isRevivalAction == 0) && (*persistentStatuses & STATUS_ZOMBIE) && (statusFlag & STATUS_KO)) {
        return 0;
    }


    if((*temporaryStatuses & BATTLE_STATUS_ANGEL_WING) && (statusFlag & (STATUS_SILENCE | STATUS_BERSERK)) != 0) {
        return 0;
    }

    if ((*temporaryStatuses & BATTLE_STATUS_DOOM) && (statusFlag & STATUS_ZOMBIE)) {
            *temporaryStatuses = *temporaryStatuses & ~BATTLE_STATUS_DOOM;
            StopBattleEntityStatusTimer(targetSlotIndex, BATTLE_STATUS_DOOM);
    }

    *persistentStatuses |= statusFlag;
    return 1;
}

s32 TryApplyBattleStatus(s32 targetSlotIndex, s32 persistentStatuses, s32* battleStatuses, u32 statusFlag) {
    s32 currentPersistentStatuses = persistentStatuses;

    if ((statusFlag & BATTLE_STATUS_INVINCIBLE) && (targetSlotIndex >= BATTLE_PARTY_SLOT_COUNT)) {
        return 0;
    }

    if ((currentPersistentStatuses & STATUS_ZOMBIE) && (statusFlag & BATTLE_STATUS_DOOM)) {
        return 0;

    }

    if ((*battleStatuses & BATTLE_STATUS_ANGEL_WING) && (statusFlag & BATTLE_STATUS_CONFUSE)) {
        return 0;
    }

    *battleStatuses |= statusFlag;
    StartBattleEntityStatusTimer(targetSlotIndex, statusFlag);

    return 1;
}

s32 TryApplyBattleAttackStatus(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 resistanceIndex, s32 statusFlag, s32 isBattleStatus, s32 attackStat, s32 defenseStat, s32 statusAccuracy) {
    s32 existingStatus;

    if (isBattleStatus == 0) {
        existingStatus = g_battleSystem.entities[targetSlotIndex].status & statusFlag;
        if (existingStatus != 0) {
            return 0;
        }
    }

    else {
        existingStatus = g_battleSystem.entities[targetSlotIndex].flags & statusFlag;
        if (existingStatus != 0) {
            return 0;
        }
    }


    if (statusAccuracy != BATTLE_ATTACK_STATUS_ACCURACY_SKIP_RESISTANCE) {
        if (g_battleSystem.entities[targetSlotIndex].effectResistances[resistanceIndex] >= BATTLE_STATUS_RESISTANCE_IMMUNE) {
            goto bail;
        }

        if ((statusAccuracy + 300 + (attackStat / BATTLE_ATTACK_STATUS_STAT_DIVISOR) - g_battleSystem.entities[targetSlotIndex].effectResistances[resistanceIndex] - (defenseStat / BATTLE_ATTACK_STATUS_STAT_DIVISOR) <= 300) ||
            (statusAccuracy < BATTLE_ATTACK_STATUS_ACCURACY_SKIP_ROLL && RollBattleChance((statusAccuracy + (attackStat / BATTLE_ATTACK_STATUS_STAT_DIVISOR) - g_battleSystem.entities[targetSlotIndex].effectResistances[resistanceIndex] - (defenseStat / BATTLE_ATTACK_STATUS_STAT_DIVISOR)) * BATTLE_RANDOM_BYTE_MAX / BATTLE_ATTACK_STATUS_PERCENT_SCALE, BATTLE_RANDOM_BYTE_MAX) == 0)) {
            return 0;
        }
    }

    if (isBattleStatus == 0) {
        return TryApplyBattlePersistentStatus(targetSlotIndex, &g_battleSystem.entities[targetSlotIndex].status, &g_battleSystem.entities[targetSlotIndex].flags, statusFlag);
    }

    return TryApplyBattleStatus(targetSlotIndex, g_battleSystem.entities[targetSlotIndex].status, &g_battleSystem.entities[targetSlotIndex].flags, statusFlag);

    bail:
    return 0;
}

s32 GetBattleEntityEffectiveDefense(s32 entitySlotIndex, s32 defenseType) {
    u8 defense;

    if (defenseType == BATTLE_DEFENSE_TYPE_PHYSICAL) {
        defense = g_battleSystem.entities[entitySlotIndex].stats[BATTLE_STAT_VIT];
    } else {
        defense = g_battleSystem.entities[entitySlotIndex].stats[BATTLE_STAT_SPR];
    }

    if (g_battleSystem.entities[entitySlotIndex].flags &
        BATTLE_STATUS_VITALITY_ZERO) {
        defense = 0;
    }

    return defense;
}

u8 ApplyBattleAttackStatusesOnFinalHit(s32 attackerSlotIndex, s32 targetSlotIndex, s32 damageCategory) {
    s32 defenseStat;
    s32 resistanceIndex;
    s32 statusFlag;
    s32 appliedStatusCount;
    s32 attackStat;
    s32 previousBattleStatus;

    appliedStatusCount = 0;
    if (g_battleSystem.entities[targetSlotIndex].remainingHitCount == 0) {
        previousBattleStatus = g_battleSystem.entities[targetSlotIndex].flags;

        if (damageCategory == BATTLE_DAMAGE_CATEGORY_PHYSICAL) {
            attackStat = g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_STR];
            defenseStat = GetBattleEntityEffectiveDefense(targetSlotIndex, BATTLE_DEFENSE_TYPE_PHYSICAL);
        }

        else {
            attackStat = g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_MAG];
            defenseStat = GetBattleEntityEffectiveDefense(targetSlotIndex, BATTLE_DEFENSE_TYPE_MAGICAL);
        }

        statusFlag = 1;
        for (resistanceIndex = 0; resistanceIndex < BATTLE_PERSISTENT_STATUS_RESISTANCE_END; resistanceIndex++) {
            if (g_battleAttackPersistentStatusMask & statusFlag) {
                appliedStatusCount += TryApplyBattleAttackStatus(attackerSlotIndex, targetSlotIndex, resistanceIndex, statusFlag, 0, attackStat, defenseStat, g_battleAttackStatusAccuracy);
            }

            statusFlag <<= 1;
        }

        statusFlag = 1;
        for (resistanceIndex = BATTLE_TEMPORARY_STATUS_RESISTANCE_START; resistanceIndex < BATTLE_TEMPORARY_STATUS_RESISTANCE_END; resistanceIndex++) {
            if (g_battleAttackTemporaryStatusMask & statusFlag) {
                appliedStatusCount += TryApplyBattleAttackStatus(attackerSlotIndex, targetSlotIndex, resistanceIndex, statusFlag, 1, attackStat, defenseStat, g_battleAttackStatusAccuracy);
            }

            statusFlag <<= 1;
        }

        ReconcileBattleStatusChanges(previousBattleStatus, &g_battleSystem.entities[targetSlotIndex].flags);
    }

    return appliedStatusCount;
}

/** Requires a single set bit because the mask decoder writes one index per bit. */
u8 GetBattleAttackElementIndex(u16 elementMask) {
    u8 elementIndex;

    WriteBattleMaskBitIndices(elementMask, &elementIndex);
    return elementIndex;
}

s32 GetBattleTargetElementDefense(s32 targetSlotIndex, s32 elementIndex) {
    if (g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE) {
        if (elementIndex == JUNCTION_ELEMENT_HOLY) {
            return BATTLE_ZOMBIE_HOLY_DEFENSE;
        }
    }

    return g_battleSystem.entities[targetSlotIndex].elementalDefense[elementIndex];
}

s32 ResolveBattleDrainPolarity(s32 attackerSlotIndex, s32 targetSlotIndex, s32 drainAmount) {
    if (!(g_battleSystem.entities[attackerSlotIndex].status & STATUS_ZOMBIE)) {
        if (g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE) {
            drainAmount = -drainAmount;
        }
    } else if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE)) {
        drainAmount = -drainAmount;
    }

    drainAmount = -drainAmount;
    if (drainAmount < 0) {
        g_battleCommandBuffer.secondaryOutcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
        drainAmount = ~drainAmount + 1;
    }

    return drainAmount;
}

s32 CapBattleDamage(s32 damage) {
    if (damage > BATTLE_DAMAGE_CAP) {
        damage = BATTLE_DAMAGE_CAP;
    }

    return damage;
}

void CalculateBattleDrainResult(s32 attackerSlotIndex, s32 targetSlotIndex, s32 damage) {
    s32 drainPercent;
    s32 scaledDrain;
    s32 drainMagnitude;

    g_battleCommandBuffer.secondaryTargetSlotIndex = attackerSlotIndex;
    drainPercent = g_battleAttackStatusAccuracy - g_battleSystem.entities[targetSlotIndex].effectResistances[BATTLE_RESISTANCE_DRAIN];
    if (drainPercent > 0) {
        scaledDrain = (damage * drainPercent) / BATTLE_DAMAGE_PERCENT_SCALE;
        drainMagnitude = ResolveBattleDrainPolarity(attackerSlotIndex, targetSlotIndex, scaledDrain);
        g_battleCommandBuffer.secondaryHpAmount = CapBattleDamage(drainMagnitude);
        return;
    }

    g_battleCommandBuffer.secondaryHpAmount = 0;
    g_battleCommandBuffer.secondaryOutcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
}

void ApplyBattleThunderRetaliation(s32 attackerSlotIndex, s32 unusedTargetSlotIndex, s32 unusedAttackPower) {
    s32 secondaryDamage;

    if (g_battleCommandBuffer.secondaryOutcomeFlags & BATTLE_RESULT_OUTCOME_HEAL) {
        secondaryDamage = ~g_battleCommandBuffer.secondaryHpAmount + 1;
    } else {
        secondaryDamage = g_battleCommandBuffer.secondaryHpAmount;
    }

    secondaryDamage += (g_battleSystem.entities[attackerSlotIndex].maxHp / BATTLE_RETALIATION_HP_DIVISOR) *
        (BATTLE_ELEMENT_DAMAGE_BASE - g_battleSystem.entities[attackerSlotIndex].elementalDefense[JUNCTION_ELEMENT_THUNDER]) /
        BATTLE_DAMAGE_PERCENT_SCALE;

    if (secondaryDamage < 0) {
        g_battleCommandBuffer.secondaryOutcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
        secondaryDamage = ~secondaryDamage + 1;
    } else {
        g_battleCommandBuffer.secondaryOutcomeFlags &= ~BATTLE_RESULT_OUTCOME_HEAL;
    }

    g_battleCommandBuffer.secondaryTargetSlotIndex = attackerSlotIndex;
    g_battleCommandBuffer.secondaryHpAmount = CapBattleDamage(secondaryDamage);
}

void ResolveBattleDamageSideEffects(s32 damageCategory, s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damage) {
    g_battleAttackTemporaryStatusMask &= ~BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY;

    if (g_battleAttackTemporaryStatusMask & BATTLE_ACTION_STATUS_FLAG_DRAIN) {
        CalculateBattleDrainResult(attackerSlotIndex, targetSlotIndex, damage);
        g_battleAttackTemporaryStatusMask &= ~BATTLE_ACTION_STATUS_FLAG_DRAIN;
    }

    if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_THUNDER_RETALIATION) {
        if (g_battleSystem.entities[attackerSlotIndex].controlFlags & CTRL_MELEE_WEAPON) {
            if (damageCategory == BATTLE_DAMAGE_CATEGORY_PHYSICAL) {
                ApplyBattleThunderRetaliation(attackerSlotIndex, targetSlotIndex, attackPower);
            }
        }
    }

    if (ApplyBattleAttackStatusesOnFinalHit(attackerSlotIndex, targetSlotIndex, damageCategory) == 0) {
        if (attackPower == 0) {
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        }

    } else if (attackPower == 0) {
        g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
    }
}

void ApplyPendingBattleInventoryChange(s32 targetSlotIndex) {
    s32 spellIndex;

    if (g_battleSystem.pendingInventoryChangeType != BATTLE_INVENTORY_CHANGE_ADD_ITEM) {
        if (g_battleSystem.pendingInventoryChangeType == BATTLE_INVENTORY_CHANGE_REMOVE_MAGIC) {
            for (spellIndex = 0; spellIndex < g_battleSystem.pendingInventoryChangeQuantity; spellIndex++) {
                AdjustBattleMagicStock(targetSlotIndex, g_battleSystem.pendingInventoryChangeId, BATTLE_MAGIC_STOCK_DECREASE);
            }
        }
    }

    else {
        SyncBattleItemMenuToInventory();
        addItemToInventory(g_battleSystem.pendingInventoryChangeId, g_battleSystem.pendingInventoryChangeQuantity);
        PopulateBattleItemMenu();
    }

    g_battleSystem.pendingInventoryChangeType = BATTLE_INVENTORY_CHANGE_NONE;
    g_battleSystem.pendingInventoryChangeQuantity = 0;
    g_battleSystem.pendingInventoryChangeId = 0;
}

void ProcessBattleMug(s32 actorSlotIndex, s32 targetSlotIndex) {
    u8 quantityText[BATTLE_MESSAGE_NUMBER_TEXT_SIZE];
    u8 itemId;
    u8 quantity;
    u8* message;

    g_battleSystem.pendingInventoryChangeType = BATTLE_INVENTORY_CHANGE_NONE;
    if (g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_MUGGED) {
        SetPendingBattleActionMessageById(BATTLE_MUG_NOTHING_TO_STEAL_MESSAGE);
        return;
    }

    switch (RollBattleMugReward(targetSlotIndex, &itemId, &quantity, g_battleSystem.entities[actorSlotIndex].stats[BATTLE_STAT_SPD])) {
        case BATTLE_MUG_SUCCESS:
            g_battleSystem.pendingInventoryChangeType = BATTLE_INVENTORY_CHANGE_ADD_ITEM;
            g_battleSystem.pendingInventoryChangeId = itemId;
            g_battleSystem.pendingInventoryChangeQuantity = quantity;
            g_battleSystem.entities[targetSlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_MUGGED;

            if (quantity == 1) {
                message = ComposeBattleMessageText(ComposeBattleMessageText(getMenuString(BATTLE_MENU_TEXT_STOLEN_PREFIX), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), FormatBattleMessageNumber(quantity, quantityText)), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(0x47));
                message = ComposeBattleMessageText(ComposeBattleMessageText(message, BATTLE_TEXT_NO_SEPARATOR, getItemName(itemId)), BATTLE_TEXT_NO_SEPARATOR, getMenuString(0x73));
                SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(message));
            } else {
                message = ComposeBattleMessageText(ComposeBattleMessageText(getMenuString(BATTLE_MENU_TEXT_STOLEN_PREFIX), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), FormatBattleMessageNumber(quantity, quantityText)), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(0x47));
                message = ComposeBattleMessageText(ComposeBattleMessageText(ComposeBattleMessageText(message, BATTLE_TEXT_NO_SEPARATOR, getItemName(itemId)), BATTLE_TEXT_NO_SEPARATOR, getMenuString(0x77)), BATTLE_TEXT_NO_SEPARATOR, getMenuString(0x73));
                SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(message));
            }
            break;
        case BATTLE_MUG_FAILED:
            SetPendingBattleActionMessageById(BATTLE_MUG_FAILED_MESSAGE);
            break;
        case BATTLE_MUG_UNAVAILABLE:
            SetPendingBattleActionMessageById(BATTLE_MUG_NOTHING_TO_STEAL_MESSAGE);
            break;
    }
}

static void ClearBattleSleepAndConfuseIfPhysical(s32 targetSlotIndex) {
    if (!(g_battleSystem.attackFlags & BATTLE_ATTACK_CATEGORY_MASK)) {
        RemoveBattleEntityStatuses(targetSlotIndex, 0, BATTLE_STATUS_CONFUSE | BATTLE_STATUS_SLEEP);
    }
}

void ClearBattleBackAttackStatusIfPhysical(s32 targetSlotIndex) {
    if (!(g_battleSystem.attackFlags & BATTLE_ATTACK_CATEGORY_MASK)) {
        RemoveBattleEntityStatuses(targetSlotIndex, 0, BATTLE_STATUS_BACK_ATTACKED);
    }
}

s32 ApplyBattlePhysicalDamageModifiers(s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damage) {
    u8 elementIndex;

    if ((g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_PROTECT) && (damage != 0)) {
        damage >>= 1;
        g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_PROTECT;
    }

    if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_BACK_ATTACKED) {
        damage *= 2;
    }

    if (g_battleSystem.physicalAttackCriticalHit != 0) {
        damage *= 2;
    }

    if (g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE) {
        damage >>= 1;
    }

    if (g_battleAttackElementMask != 0) {
        elementIndex = GetBattleAttackElementIndex(g_battleAttackElementMask);
        damage += damage * g_battleAttackElementPercent *
            (BATTLE_ELEMENT_NEUTRAL_DEFENSE - GetBattleTargetElementDefense(targetSlotIndex, elementIndex)) /
             BATTLE_ELEMENT_PERCENT_PRODUCT_SCALE;
    }

    ResolveBattleDamageSideEffects(BATTLE_DAMAGE_CATEGORY_PHYSICAL, attackerSlotIndex, targetSlotIndex, attackPower, damage);
    if (damage < 0) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
        damage = ~damage + 1;
    }

    return damage;
}

/** Fixed-point multiplier in [240, 272], with 256 representing 1.0. */
s32 GetBattleDamageRandomMultiplier(void) {
    return GetBattleRandomInclusive(BATTLE_DAMAGE_RANDOM_MULTIPLIER_RANGE) +
        BATTLE_DAMAGE_RANDOM_MULTIPLIER_OFFSET;
}


s32 CalculateBattlePhysicalDamage(s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower, u32 damageType) {
    s32 defense;
    s32 damage;
    s32 strength;
    s32 randomMultiplier;
    s32 strengthFactor;

    defense = GetBattleEntityEffectiveDefense(targetSlotIndex, BATTLE_DEFENSE_TYPE_PHYSICAL);

    if (damageType <= BATTLE_ATTACK_DAMAGE_TYPE_IGNORE_DEFENSE) {
        switch (damageType) {
            case BATTLE_ATTACK_DAMAGE_TYPE_IGNORE_DEFENSE:
                defense = 0;
            case BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL:
                randomMultiplier = GetBattleDamageRandomMultiplier();
                strength = g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_STR];
                strengthFactor = strength * strength / BATTLE_PHYSICAL_STRENGTH_DIVISOR + strength;
                damage = strengthFactor *
                    (BATTLE_DAMAGE_DEFENSE_BASE - defense) / BATTLE_DAMAGE_FIXED_SCALE *
                    attackPower / BATTLE_PHYSICAL_POWER_SCALE * randomMultiplier / BATTLE_DAMAGE_FIXED_SCALE;
                break;

            case BATTLE_ATTACK_DAMAGE_TYPE_TARGET_CURRENT_HP:
                if (g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_IMMUNE_TO_HP_FRACTION_DAMAGE) {
                    damage = 0;
                    g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
                } else {
                    damage = g_battleSystem.entities[targetSlotIndex].currentHp * attackPower / BATTLE_PHYSICAL_POWER_SCALE;
                }
                break;

            case BATTLE_ATTACK_DAMAGE_TYPE_ATTACKER_MAX_HP:
                damage = g_battleSystem.entities[attackerSlotIndex].maxHp * BATTLE_ATTACKER_MAX_HP_MULTIPLIER;
                break;

            case BATTLE_ATTACK_DAMAGE_TYPE_TARGET_KILLS:
                if (targetSlotIndex < BATTLE_PARTY_SLOT_COUNT) {
                    damage = g_gameState.chars[g_gameState.mainData.party.partyMembers[targetSlotIndex]].kills * attackPower;
                } else {
                    damage = 0;
                }
                break;
        }
    }

    return ApplyBattlePhysicalDamageModifiers(attackerSlotIndex, targetSlotIndex, attackPower, damage);
}

s32 ResolveBattlePhysicalAttackDamage(s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damageType) {
    if (IsBattlePhysicalAttackBlocked(targetSlotIndex) == 0) {
        if (IsBattlePhysicalAttackGuaranteedHit(attackerSlotIndex, targetSlotIndex) == 0 &&
            CheckBattlePhysicalAttackHit(attackerSlotIndex, targetSlotIndex) == 0) {
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
            return 0;
        }

        RollBattlePhysicalAttackCriticalHit(attackerSlotIndex, targetSlotIndex);

        return CalculateBattlePhysicalDamage(
            attackerSlotIndex,
            targetSlotIndex,
            attackPower,
            damageType
        );
    }

    return 0;
}

s32 CalculateBattleGunbladeAttackDamage(
    s32 attackerSlotIndex,
    s32 targetSlotIndex,
    s32 attackPower
) {
    s32 defense;
    s32 randomMultiplier;
    s32 damageWithPower;
    s32 damageBeforePower;
    s32 scaledDamage;
    s32 strengthSquared;

    if (g_battleSystem.gunbladeTriggerCount != g_battleSystem.gunbladeCompletedTriggerCount) {
        g_battleSystem.deferKoProcessing = 1;
        g_battleCommandBuffer.hitAnimationId =
            BATTLE_HIT_ANIMATION_SUPPRESSED;
    } else if (g_battleSystem.renzokukenDeferKoForFinisher != 0) {
        g_battleSystem.deferKoProcessing = 1;
        g_battleSystem.renzokukenDeferKoForFinisher = 0;

        g_battleCommandBuffer.hitAnimationId =
            BATTLE_HIT_ANIMATION_SUPPRESSED;
    } else {
        g_battleSystem.deferKoProcessing = 0;

        if (g_battleCommandBuffer.commandId ==
            BATTLE_COMMAND_TYPE_RENZOKUKEN_HIT) {

            if (!(g_battleSystem.entities[targetSlotIndex].status &
                  STATUS_KO)) {

                g_battleCommandBuffer.hitAnimationId =
                    BATTLE_HIT_ANIMATION_SUPPRESSED;
            } else {
                g_battleCommandBuffer.hitAnimationId =
                    BATTLE_HIT_ANIMATION_DEFAULT;
            }
        }
    }

    if (IsBattlePhysicalAttackBlocked(targetSlotIndex) == 0) {
        g_battleSystem.physicalAttackCriticalHit = 0;

        defense = GetBattleEntityEffectiveDefense(
            targetSlotIndex,
            BATTLE_DEFENSE_TYPE_PHYSICAL
        );

        randomMultiplier = GetBattleDamageRandomMultiplier();

        strengthSquared =
            g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_STR] *
            g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_STR];

        damageBeforePower =
            (strengthSquared / BATTLE_PHYSICAL_STRENGTH_DIVISOR +
             g_battleSystem.entities[attackerSlotIndex].stats[BATTLE_STAT_STR]) *
            (BATTLE_DAMAGE_DEFENSE_BASE - defense);

        damageWithPower =
            (damageBeforePower / BATTLE_DAMAGE_FIXED_SCALE) *
            attackPower;

        scaledDamage =
            (damageWithPower / BATTLE_GUNBLADE_DAMAGE_POWER_SCALE) *
            ((g_battleSystem.gunbladeTriggerTiming /
              BATTLE_GUNBLADE_TRIGGER_TIMING_DIVISOR) +
             BATTLE_GUNBLADE_BASE_DAMAGE_FACTOR) *
            randomMultiplier;

        return ApplyBattlePhysicalDamageModifiers(
            attackerSlotIndex,
            targetSlotIndex,
            attackPower,
            scaledDamage / BATTLE_DAMAGE_FIXED_SCALE
        );
    }

    return 0;
}

static s32 DoesPetrifyBlockBattleMagicDamage(s32 actorSlotIndex, s32 targetSlotIndex) {
    if (!(g_battleAttackTemporaryStatusMask & BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY)) {
        if (g_battleSystem.entities[targetSlotIndex].status & STATUS_PETRIFY) {
            return 1;
        }
    }

    return 0;
}

static s32 IsBattleMagicDamageTargetImmune(s32 actorSlotIndex, s32 targetSlotIndex) {
    if (!(g_battleAttackTemporaryStatusMask & BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY)) {
        if ((g_battleSystem.entities[targetSlotIndex].flags &
             (BATTLE_STATUS_MAGIC_HP_CHANGE_IMMUNE | BATTLE_STATUS_INVINCIBLE)) ||
            (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO)) {
            return 1;
        }

        if ((g_battleAttackElementMask & BATTLE_ELEMENT_EARTH_MASK) &&
            (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_FLOAT)) {
            return 1;
        }
    }

    return 0;
}

static s32 IsBattleMagicRecoveryBlocked(s32 actorSlotIndex, s32 targetSlotIndex) {
    if (!(g_battleAttackTemporaryStatusMask & BATTLE_ACTION_STATUS_FLAG_BYPASS_TARGET_IMMUNITY)) {
        if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_MAGIC_HP_CHANGE_IMMUNE) {
            return 1;
        }

        if (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO) {
            return 1;
        }

        if ((g_battleAttackElementMask & BATTLE_ELEMENT_EARTH_MASK) &&
            (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_FLOAT)) {
            return 1;
        }
    }

    return 0;
}

static s32 TryRecordBattleMagicReflection(s32 actorSlotIndex, s32 targetSlotIndex) {
    BattleMagicReflection *reflection;

    if ((g_battleCommandBuffer.commandId != BATTLE_COMMAND_TYPE_REFLECTED_MAGIC) && (g_battleSystem.attackFlags & BATTLE_ATTACK_FLAG_REFLECTABLE)) {
        if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_REFLECT) {
            reflection = &g_battleSystem.magicReflections[g_battleSystem.pendingMagicReflectionCount];
            reflection->originalCommandId = g_battleCommandBuffer.commandId;
            reflection->magicId = g_battleCommandBuffer.primaryAbilityId;
            reflection->reflectorSlotIndex = targetSlotIndex;
            g_battleSystem.pendingMagicReflectionCount += 1;
            g_battleSystem.entities[targetSlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING;
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY |
                BATTLE_RESULT_EFFECT_REFLECT;
            return 1;
        }
    }

    g_battleSystem.entities[targetSlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING;
    return 0;
}

static void MarkBattleCerberusDoubleTripleDisplay(void) {
    if (!(g_battleCommandBuffer.outcomeFlags & BATTLE_RESULT_OUTCOME_MISS) &&
        (g_battleCommandBuffer.primaryAbilityId == BATTLE_GF_ID_BASE + GF_CERBERUS)) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_DOUBLE_TRIPLE;
    }
}

static s32 CalculateBattleSpecialDamage(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damageMode) {
    s32 damageAmount = actorSlotIndex;

    if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_PETRIFY) &&
        !(g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_INVINCIBLE)) {
        switch (damageMode) {
            case BATTLE_SPECIAL_DAMAGE_POWER_MINUS_MODIFIER:
                damageAmount = (attackPower * BATTLE_SPECIAL_DAMAGE_POWER_SCALE) - g_battleAttackHitRateOrModifier;
                break;

            case BATTLE_SPECIAL_DAMAGE_LEAVE_ONE_HP:
                damageAmount = g_battleSystem.entities[targetSlotIndex].currentHp - 1;
                break;

            case BATTLE_SPECIAL_DAMAGE_NEXT_THOUSAND:
                damageAmount = ((g_battleGfAttackLevel * attackPower / BATTLE_SPECIAL_DAMAGE_STEP) + 1) * BATTLE_SPECIAL_DAMAGE_STEP;
                break;

            case BATTLE_SPECIAL_DAMAGE_ONE_HP:
                damageAmount = 1;
                break;
        }

        return damageAmount;
    }

    return 0;
}

static s32 CalculateBattleMagicDamage(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower, u32 damageMode) {
    s32 damageAmount;
    s32 spirit;
    s32 scaledMagicPower;
    s32 baseDamage;
    s32 rolledDamage;
    s32 randomMultiplier;

    if (TryRecordBattleMagicReflection(actorSlotIndex, targetSlotIndex) != 0) {
        return 0;
    }

    if (DoesPetrifyBlockBattleMagicDamage(actorSlotIndex, targetSlotIndex) != 0 || IsBattleMagicDamageTargetImmune(actorSlotIndex, targetSlotIndex) != 0) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        return 0;
    }

    spirit = GetBattleEntityEffectiveDefense(targetSlotIndex, BATTLE_DEFENSE_TYPE_MAGICAL);

    switch (damageMode) {
        case BATTLE_MAGIC_DAMAGE_LEVEL_MULTIPLE:
            if ((g_battleSystem.entities[targetSlotIndex].level % g_battleAttackHitRateOrModifier) != 0) {
                g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
                return 0;
            }

            goto standardMagicDamage;
        case BATTLE_MAGIC_DAMAGE_IGNORE_SPIRIT:
            spirit = 0;

        case BATTLE_MAGIC_DAMAGE_STANDARD:
        standardMagicDamage:
            randomMultiplier = GetBattleDamageRandomMultiplier();

            scaledMagicPower = (g_battleSystem.entities[actorSlotIndex].stats[BATTLE_STAT_MAG] + attackPower) * (BATTLE_DAMAGE_DEFENSE_BASE - spirit);

            baseDamage = ((scaledMagicPower / BATTLE_MAGIC_DAMAGE_POWER_DIVISOR) * attackPower) / BATTLE_DAMAGE_FIXED_SCALE;

            rolledDamage = baseDamage * randomMultiplier / BATTLE_DAMAGE_FIXED_SCALE;

            damageAmount = rolledDamage;
            if (actorSlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
                damageAmount = rolledDamage >> 1;
            }
            break;

        case BATTLE_ATTACK_DAMAGE_TYPE_TARGET_CURRENT_HP:
            if (!(g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_IMMUNE_TO_HP_FRACTION_DAMAGE)) {
                damageAmount = (g_battleSystem.entities[targetSlotIndex].currentHp * attackPower) / BATTLE_MAGIC_DAMAGE_HP_DENOMINATOR;
                break;
            }

            damageAmount = 0;
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
            break;

        case BATTLE_MAGIC_DAMAGE_GF_IGNORE_SPIRIT:
            spirit = 0;

        case BATTLE_MAGIC_DAMAGE_GF:
            damageAmount = (g_battleGfPowerModifier + g_battleGfLevelModifier * g_battleGfAttackLevel / BATTLE_GF_LEVEL_SCALE + attackPower) *
                (BATTLE_DAMAGE_DEFENSE_BASE - spirit) / BATTLE_GF_POWER_DIVISOR * attackPower /
                BATTLE_DAMAGE_FIXED_SCALE * g_battleGfDamagePercent / BATTLE_DAMAGE_PERCENT_SCALE *
                (g_battleGfSumMagBonus + BATTLE_DAMAGE_PERCENT_SCALE) / BATTLE_DAMAGE_PERCENT_SCALE *
                GetBattleDamageRandomMultiplier() / BATTLE_DAMAGE_FIXED_SCALE;
            MarkBattleCerberusDoubleTripleDisplay();
            break;

        case BATTLE_MAGIC_DAMAGE_MAX_HP_RATIO:
            if (g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_IMMUNE_TO_HP_FRACTION_DAMAGE) {
                damageAmount = 0;
                g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
                break;
            }

            damageAmount = (g_battleSystem.entities[targetSlotIndex].maxHp * g_battleGfAttackLevel) /
                ((g_battleGfPowerModifier + BATTLE_DAMAGE_PERCENT_SCALE) - g_battleGfLevelModifier);
            break;

        case BATTLE_MAGIC_DAMAGE_STEP_COUNT:
            damageAmount = (g_battleConfig.stepCount / BATTLE_MAGIC_DAMAGE_STEP_COUNT_DIVISOR) * attackPower;
            break;

        default:
            damageAmount = 0;
            break;
    }

    if (((g_battleSystem.attackFlags & BATTLE_ATTACK_CATEGORY_MASK) == BATTLE_DAMAGE_CATEGORY_MAGICAL) &&
        (damageAmount != 0) && (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_SHELL)) {
        damageAmount = damageAmount >> 1;
        g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SHELL;
    }

    if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_DEFEND) {
        damageAmount = damageAmount >> 1;
    }

    if (g_battleAttackElementMask != 0) {
        damageAmount = damageAmount * (BATTLE_ELEMENT_DAMAGE_BASE -
            GetBattleTargetElementDefense(targetSlotIndex, GetBattleAttackElementIndex(g_battleAttackElementMask))) / BATTLE_DAMAGE_PERCENT_SCALE;
    }

    ResolveBattleDamageSideEffects(BATTLE_DAMAGE_CATEGORY_MAGICAL, actorSlotIndex, targetSlotIndex, attackPower, damageAmount);

    if (damageAmount < 0) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
        damageAmount = ~damageAmount + 1;
    }

    return damageAmount;
}

s32 NormalizeBattleRecoveryAmount(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 recoveryAmount) {
    if (g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE) {
        recoveryAmount = -recoveryAmount;
    }

    if (recoveryAmount < 0) {
        g_battleCommandBuffer.outcomeFlags &= ~BATTLE_RESULT_OUTCOME_HEAL;
        recoveryAmount = ~recoveryAmount + 1;
    }

    return recoveryAmount;
}

void ResolveBattleRecoveryStatusRemoval(s32 targetSlotIndex, s32 recoveryPower,
    u16 persistentStatusMask, u32 temporaryStatusMask) {
    s32 statusIndex;
    u32 statusBit;
    s32 canRemoveStatus;

    if (g_battleSystem.entities[targetSlotIndex].remainingHitCount == 0) {
        AdjustInnateBattleEnemyStatusMasks(targetSlotIndex, &persistentStatusMask,
            &g_battleAttackTemporaryStatusMask, 0);
        canRemoveStatus = 0;

        statusBit = 1;
        for (statusIndex = 0; statusIndex < BATTLE_RECOVERY_PERSISTENT_STATUS_COUNT; statusIndex++) {
            if ((persistentStatusMask & statusBit) &&
                (g_battleSystem.entities[targetSlotIndex].status & statusBit)) {
                canRemoveStatus = 1;
            }

            statusBit <<= 1;
        }

        statusBit = 1;
        for (statusIndex = BATTLE_RECOVERY_TEMPORARY_STATUS_FIRST;
             statusIndex < BATTLE_RECOVERY_STATUS_LIMIT; statusIndex++) {
            if ((temporaryStatusMask & statusBit) &&
                (g_battleSystem.entities[targetSlotIndex].flags & statusBit) &&
                (IsBattleEntityStatusTimerInactive(targetSlotIndex, statusBit) == 0)) {
                canRemoveStatus = 1;
            }

            statusBit <<= 1;
        }

        if ((persistentStatusMask == 0) && (temporaryStatusMask == 0)) {
            canRemoveStatus = 1;
        }

        if (canRemoveStatus == 0) {
            if (recoveryPower == 0) {
                g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
            }
        } else if (recoveryPower == 0) {
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
        }

        RemoveBattleEntityStatuses(targetSlotIndex, persistentStatusMask, temporaryStatusMask);
    }
}

s32 CalculateBattleMagicRecovery(s32 actorSlotIndex, s32 targetSlotIndex, s32 recoveryPower, s32 recoveryMode) {
    s32 recoveryAmount;
    s32 scaledPower;
    s32 randomMultiplier;

    if (TryRecordBattleMagicReflection(actorSlotIndex, targetSlotIndex)) {
        return 0;
    }

    g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
    if (IsBattleMagicRecoveryBlocked(actorSlotIndex, targetSlotIndex)) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        return 0;
    }

    switch (recoveryMode) {
        case BATTLE_RECOVERY_MAGIC_POWER:
            randomMultiplier = GetBattleDamageRandomMultiplier();
            scaledPower = (g_battleSystem.entities[actorSlotIndex].stats[BATTLE_STAT_MAG] + recoveryPower) / 2;
            scaledPower *= recoveryPower;
            recoveryAmount = (scaledPower * randomMultiplier) / BATTLE_DAMAGE_FIXED_SCALE;
            break;

        case BATTLE_RECOVERY_MAGIC_MAX_HP_FRACTION:
            recoveryAmount = (g_battleSystem.entities[targetSlotIndex].maxHp * recoveryPower) /
                BATTLE_RECOVERY_HP_DENOMINATOR;
            break;
    }

    if ((g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_SHELL) && recoveryAmount) {
        g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SHELL;
        recoveryAmount >>= 1;
    }

    if (g_battleSystem.entities[targetSlotIndex].status & STATUS_PETRIFY) {
        recoveryAmount = 0;
    }

    recoveryAmount = NormalizeBattleRecoveryAmount(actorSlotIndex, targetSlotIndex, recoveryAmount);
    ResolveBattleRecoveryStatusRemoval(targetSlotIndex, recoveryPower, g_battleAttackPersistentStatusMask, g_battleAttackTemporaryStatusMask);

    return recoveryAmount;
}

s32 CalculateBattleRolledRecovery(s32 actorSlotIndex, s32 targetSlotIndex, s32 recoveryPower, s32 recoveryMode) {
    s32 recoveryAmount;
    u8 recoveryHitRate;
    u8 statusAccuracy;

    g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
    recoveryHitRate = g_battleAttackHitRateOrModifier;
    if (GetBattleRandomInclusive(BATTLE_HIT_RATE_PERCENT_SCALE) < recoveryHitRate) {
        switch (recoveryMode) {
            case BATTLE_RECOVERY_FIXED_POWER:
                recoveryAmount = recoveryPower * BATTLE_RECOVERY_FIXED_UNIT;
                break;

            case BATTLE_RECOVERY_ROLLED_MAX_HP_FRACTION:
                recoveryAmount = (g_battleSystem.entities[targetSlotIndex].maxHp * recoveryPower) /
                    BATTLE_RECOVERY_HP_DENOMINATOR;
                break;

            case BATTLE_RECOVERY_ACTOR_MISSING_HP:
                recoveryAmount = g_battleSystem.entities[actorSlotIndex].maxHp -
                    g_battleChars.chars[actorSlotIndex].currentHp;
                break;
        }

        if (((g_battleSystem.attackFlags & BATTLE_ATTACK_CATEGORY_MASK) == BATTLE_ATTACK_CATEGORY_MED_DATA_ELIGIBLE) &&
            (actorSlotIndex < BATTLE_PARTY_SLOT_COUNT)) {
            if (g_battleChars.chars[actorSlotIndex].characterAbilities & CHAR_ABILITY_MED_DATA) {
                recoveryAmount *= 2;
            }
        }

        recoveryAmount = NormalizeBattleRecoveryAmount(actorSlotIndex, targetSlotIndex, recoveryAmount);
        statusAccuracy = g_battleAttackStatusAccuracy;
        if (GetBattleRandomInclusive(BATTLE_HIT_RATE_PERCENT_SCALE) < statusAccuracy) {
            ResolveBattleRecoveryStatusRemoval(targetSlotIndex, recoveryPower, g_battleAttackPersistentStatusMask, g_battleAttackTemporaryStatusMask);
        }

        return recoveryAmount;
    }

    g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
    return 0;
}

static s32 PrepareBattleRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower) {
    g_battleSystem.isRevivalAction = 1;
    if (g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE) {
        return CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_STANDARD);
    }

    g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;

    if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_KO)) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL | BATTLE_RESULT_OUTCOME_MISS;
        return 0;
    }

    if (g_battleConfig.sealedAbilities & SEALED_RESURRECTION) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL | BATTLE_RESULT_OUTCOME_MISS;
    } else {
        g_battleSystem.entities[targetSlotIndex].status &= ~STATUS_KO;
    }

    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_REFRESH_TARGET_MASKS;
    return BATTLE_REVIVAL_CALCULATE_HP;
}

static s32 CalculateBattlePartialRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower) {
    s32 revivedHp;
    s32 revivalResult;

     if (TryRecordBattleMagicReflection(actorSlotIndex, targetSlotIndex)) {
         return 0;
     }

    revivalResult = PrepareBattleRevival(actorSlotIndex, targetSlotIndex, attackPower);
    if (revivalResult != BATTLE_REVIVAL_CALCULATE_HP) {
        return revivalResult;
    }


    revivedHp = g_battleSystem.entities[targetSlotIndex].maxHp / BATTLE_REVIVAL_HP_DIVISOR;
    if ((g_battleCommandBuffer.commandId == BATTLE_COMMAND_ITEM || g_battleCommandBuffer.commandId == BATTLE_COMMAND_DOUBLE_ITEM) &&
        actorSlotIndex < BATTLE_PARTY_SLOT_COUNT &&
        (g_battleChars.chars[actorSlotIndex].characterAbilities & CHAR_ABILITY_MED_DATA)) {
        revivedHp = g_battleSystem.entities[targetSlotIndex].maxHp / BATTLE_REVIVAL_MED_DATA_HP_DIVISOR;
    }

    if (revivedHp == 0) {
        return 1;
    }

    return revivedHp;
}

static s32 CalculateBattleFullRevival(s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower) {
    s32 revivalResult;

    if (TryRecordBattleMagicReflection(actorSlotIndex, targetSlotIndex)) {
        return 0;
    }

    revivalResult = PrepareBattleRevival(actorSlotIndex, targetSlotIndex, attackPower);
    if (revivalResult != BATTLE_REVIVAL_CALCULATE_HP) {
        return revivalResult;
    }

    if (g_battleSystem.entities[targetSlotIndex].maxHp == 0) {
        return 1;
    }

    return g_battleSystem.entities[targetSlotIndex].maxHp;
}

void QueueBattleEnemyLevelChangeMessage(s32 newLevel, s32 previousLevel, s32 isLevelIncrease, s32 targetSlotIndex) {
    u8 numberText[BATTLE_MESSAGE_NUMBER_TEXT_SIZE];
    s32 directionTextId;
    u8 *targetLevelMessage;
    u8 *directionMessage;
    s32 levelChange;

    if (isLevelIncrease == 0) {
        levelChange = previousLevel - newLevel;
        directionTextId = BATTLE_MESSAGE_LEVEL_DECREASE;
    } else {
        levelChange = newLevel - previousLevel;
        directionTextId = BATTLE_MESSAGE_LEVEL_INCREASE;
    }

    targetLevelMessage = ComposeBattleMessageText(GetBattleEntityData(targetSlotIndex)->name, BATTLE_TEXT_NO_SEPARATOR, getMenuString(BATTLE_MESSAGE_LEVEL_LABEL));
    directionMessage = ComposeBattleMessageText(targetLevelMessage, BATTLE_TEXT_NO_SEPARATOR, getMenuString(directionTextId));
    SetPendingBattleActionMessage(
        CopyBattleMessageToRingBuffer(
            ComposeBattleMessageText(
                directionMessage,
                *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS),
                FormatBattleMessageNumber(levelChange, numberText)
            )
        )
    );
}

s32 TryChangeBattleEnemyLevel(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 levelMultiplier, s32 isLevelIncrease) {
    s32 newLevel;
    u8 previousLevel;
    u8 successThreshold;

    if (!(g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_IMMUNE_TO_LEVEL_CHANGE)) {
        successThreshold = g_battleAttackStatusAccuracy;

        if (NextBattleRandomByte() < successThreshold) {
            previousLevel = g_battleSystem.entities[targetSlotIndex].level;

            newLevel = previousLevel * levelMultiplier / BATTLE_ENEMY_LEVEL_MULTIPLIER_BASE;
            if (newLevel == 0) {
                newLevel = BATTLE_ENEMY_LEVEL_MIN;
            }

            if (newLevel > BATTLE_ENEMY_LEVEL_CAP) {
                newLevel = BATTLE_ENEMY_LEVEL_CAP;
            }

            g_battleSystem.entities[targetSlotIndex].level = newLevel;
            QueueBattleEnemyLevelChangeMessage(newLevel, previousLevel, isLevelIncrease, targetSlotIndex);
            RefreshBattleEnemyLevelStats(targetSlotIndex);
            g_battleSystem.drawMarkerRefreshPending = 1;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
        }

        else {
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        }
    }

    else {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
    }

    return 0;
}

s32 RollBattleRandomRewardItemId(void) {
    s32 adjustedRandomByte;
    u8 vblankCounterLowByte;
    s32 randomByte;

    vblankCounterLowByte = VSync(-1);

    if (vblankCounterLowByte < 128) {
        adjustedRandomByte = NextBattleRandomByte();

        randomByte = adjustedRandomByte;
        if (randomByte < 0) {
            adjustedRandomByte = randomByte + 7;
        }

        return (randomByte - ((adjustedRandomByte >> 3) * 8)) + 1;
    }

    if (vblankCounterLowByte < 160) {
        return (NextBattleRandomByte() % 98) + 101;
    }

    if (vblankCounterLowByte < 176) {
        return (NextBattleRandomByte() % 23) + 9;
    }

    if (vblankCounterLowByte < 192) {
        return (NextBattleRandomByte() % 34) + 66;
    }

    if (vblankCounterLowByte < 200) {
        adjustedRandomByte = NextBattleRandomByte();

        randomByte = adjustedRandomByte;
        if (randomByte < 0) {
            adjustedRandomByte = randomByte + 31;
        }

        return randomByte - ((adjustedRandomByte >> 5) << 5) + 33;
    }

    return NextBattleRandomByte() % 7 + 33;
}

s32 QueueBattleRandomItemReward(void) {
    u8 *rewardMessage;

    g_battleSystem.pendingInventoryChangeType = BATTLE_INVENTORY_CHANGE_ADD_ITEM;
    g_battleSystem.pendingInventoryChangeId = RollBattleRandomRewardItemId();
    g_battleSystem.pendingInventoryChangeQuantity = 1;
    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;

    rewardMessage = ComposeBattleMessageText(getMenuString(0x47), BATTLE_TEXT_NO_SEPARATOR, getItemName(g_battleSystem.pendingInventoryChangeId));
    SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(ComposeBattleMessageText(rewardMessage, BATTLE_TEXT_NO_SEPARATOR, getMenuString(0x40))));
    return 0;
}

s32 MarkBattleMoogleDanceHealingPending(s32 unusedActorSlotIndex, s32 targetSlotIndex) {
    s32 junctionedGfCount;
    s32 gfIndex;
    u8 junctionedGfIds[GF_COUNT];

    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;

    if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_KO)) {

        junctionedGfCount = ListBattlePartyMemberJunctionedGfs(targetSlotIndex, junctionedGfIds);

        if (junctionedGfCount != 0) {
            for (gfIndex = 0; gfIndex < junctionedGfCount; gfIndex++) {
                g_battleSystem.entities[targetSlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_MOOGLE_DANCE_HEALING_PENDING;
            }
        }
    }

    if (g_battleSystem.moogleDanceMessageQueued == 0) {
        SetPendingBattleActionMessage(getMenuString(BATTLE_MOOGLE_DANCE_HEALING_MESSAGE));
        g_battleSystem.moogleDanceMessageQueued++;
    }

    return 0;
}

void ApplyPendingBattleMoogleDanceHealing(s32 targetSlotIndex) {
    u8 junctionedGfIds[GF_COUNT];
    s32 junctionedGfCount, gfIndex, gfArgumentIndex;
    s32 summoningGfIndex;

    if (!(g_battleSystem.entities[targetSlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_MOOGLE_DANCE_HEALING_PENDING)) {
        return;
    }

    junctionedGfCount = ListBattlePartyMemberJunctionedGfs(targetSlotIndex, junctionedGfIds);

    if (junctionedGfCount != 0) {
        for (gfIndex = 0; gfIndex < junctionedGfCount; gfIndex++) {
            g_gameState.gfs[junctionedGfIds[gfIndex]].hp +=
                (g_battleSystem.moogleDanceHealingPercent * g_battleChars.gfs[junctionedGfIds[gfIndex]].maxHp) /
                BATTLE_MOOGLE_DANCE_PERCENT_DIVISOR;

            RecalculateSingleGfBattleStats(junctionedGfIds[gfIndex]);

            for (gfArgumentIndex = 0; gfArgumentIndex < GF_COUNT; gfArgumentIndex++) {
                if (g_battleChars.chars[targetSlotIndex].gfArgs[gfArgumentIndex].id == junctionedGfIds[gfIndex] + BATTLE_GF_ID_BASE) {
                    g_battleChars.chars[targetSlotIndex].gfArgs[gfArgumentIndex].flags &= ~BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE;
                    break;
                }
            }
        }

        if (g_battleSystem.entities[targetSlotIndex].flags & BATTLE_STATUS_GF_SUMMONING) {
            summoningGfIndex = g_battleChars.chars[targetSlotIndex].summoningGfId - BATTLE_GF_ID_BASE;
            g_battleChars.chars[targetSlotIndex].summoningCurrentHp = g_battleChars.gfs[summoningGfIndex].hp;
            g_battleSystem.entities[targetSlotIndex].actionTarget.hpDisplay = g_battleChars.chars[targetSlotIndex].summoningCurrentHp;
        }
    }

    g_battleSystem.entities[targetSlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_MOOGLE_DANCE_HEALING_PENDING;
}



s32 PrepareBattleCardCommand(s32 targetSlotIndex) {
    BattleEntityData* enemyData;

    enemyData = *g_battleSystem.entities[targetSlotIndex].entityData;
    if ((enemyData->standardCardCommandId == BATTLE_CARD_ID_NONE) &&
        (enemyData->alternateCardCommandId == enemyData->standardCardCommandId)) {
        return 0;
    }

    if (RollBattleChance(BATTLE_CARD_CHANCE_SCALE - (g_battleSystem.entities[targetSlotIndex].currentHp *
                         BATTLE_RANDOM_BYTE_MAX / g_battleSystem.entities[targetSlotIndex].maxHp), BATTLE_RANDOM_BYTE_MAX) != 0) {
        if (NextBattleRandomByte() < BATTLE_CARD_ALTERNATE_ROLL_LIMIT) {
            g_battleSystem.cardCommandResultId = enemyData->alternateCardCommandId;
        } else {
            g_battleSystem.cardCommandResultId = enemyData->standardCardCommandId;
        }

        if (markItemPresent(g_battleSystem.cardCommandResultId) != 0) {
            return 0;
        }
    } else {
        g_battleSystem.cardCommandResultId = BATTLE_CARD_ID_NONE;
    }

    return 1;
}

void ApplyBattleCardCommandResult(s32 unusedActorSlotIndex, s32 targetSlotIndex) {
    u8* messagePrefix;
    u8* messageWithCardName;

    if (g_battleSystem.cardCommandResultId == BATTLE_CARD_ID_NONE) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        return;
    }

    g_battleSystem.entities[targetSlotIndex].flags |= BATTLE_STATUS_EJECT;
    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
    messagePrefix = ComposeBattleMessageText(getMenuString(BATTLE_MENU_TEXT_OBTAINED_PREFIX), *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(0x47));
    messageWithCardName = ComposeBattleMessageText(messagePrefix, BATTLE_TEXT_NO_SEPARATOR, GetTripleTriadCardName(g_battleSystem.cardCommandResultId));
    SetPendingBattleActionMessage(CopyBattleMessageToRingBuffer(ComposeBattleMessageText(messageWithCardName, *getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS), getMenuString(0x10))));
}

s32 TrySelectBattleDevourEntry(s32 targetSlotIndex) {
    s32 devourEntryIndex;
    BattleEntityData* enemyData;

    enemyData = *g_battleSystem.entities[targetSlotIndex].entityData;
    switch (g_battleItemAndEnemyTable.enemyEntries[targetSlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier) {
        case BATTLE_ENEMY_LOW_LEVEL_TIER:
            devourEntryIndex = enemyData->lowTierDevourId;
            break;

        case BATTLE_ENEMY_MID_LEVEL_TIER:
            devourEntryIndex = enemyData->midTierDevourId;
            break;

        case BATTLE_ENEMY_HIGH_LEVEL_TIER:
            devourEntryIndex = enemyData->highTierDevourId;
            break;
    }

    if (devourEntryIndex == BATTLE_DEVOUR_ENTRY_NONE) {
        g_battleSystem.devourEffectPending = 0;
        return 0;
    }

    g_battleSystem.devourEffectPending = 1;
    g_battleSystem.devourEntryIndex = devourEntryIndex;
    g_battleSystem.devourOrReplacement.devourResultCode = enemyData->devourResultCode;
    return 1;
}

s32 ResolveBattleDevourAttempt(s32 attackerSlotIndex, s32 targetSlotIndex, s32 unusedAttackPower) {
    s32 attackerHp;
    s32 targetHp;

    attackerHp = g_battleSystem.entities[attackerSlotIndex].currentHp;
    targetHp = g_battleSystem.entities[targetSlotIndex].currentHp;

    if (attackerHp >= targetHp) {
        if (RollBattleChance(((attackerHp - targetHp) * BATTLE_RANDOM_BYTE_MAX / attackerHp), BATTLE_RANDOM_BYTE_MAX)) {
            g_battleSystem.entities[targetSlotIndex].flags |= BATTLE_STATUS_EJECT;
            g_battleSystem.devourEffectPending = 1;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;

            SetPendingBattleActionMessage(resolveKernelPtr(
                g_kernel.devour[g_battleSystem.devourEntryIndex].descOffset,
                g_kernel.devourText
            ));
        } else {
            g_battleSystem.devourEffectPending = 0;
            g_battleSystem.devourOrReplacement.devourResultCode = BATTLE_DEVOUR_RESULT_FAILED;
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
        }
    } else {
        g_battleSystem.devourEffectPending = 0;
        g_battleSystem.devourOrReplacement.devourResultCode = BATTLE_DEVOUR_RESULT_FAILED;
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_MISS;
    }

    return g_battleSystem.devourOrReplacement.devourResultCode;
}

void ApplyBattleDevourStatBonuses(s32 partySlotIndex, s32 devourEntryIndex) {
    u8 raisedStatMask;

    raisedStatMask = g_kernel.devour[devourEntryIndex].raisedStat;
    if (raisedStatMask & DEVOUR_RAISE_STR) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_STR);
    }

    if (raisedStatMask & DEVOUR_RAISE_VIT) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_VIT);
    }

    if (raisedStatMask & DEVOUR_RAISE_MAG) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_MAG);
    }

    if (raisedStatMask & DEVOUR_RAISE_SPR) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_SPR);
    }

    if (raisedStatMask & DEVOUR_RAISE_SPD) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_SPD);
    }

    if (raisedStatMask & DEVOUR_RAISE_LUCK) {
        IncrementPartyMemberPermanentStatBonus(partySlotIndex, BATTLE_STAT_LCK);
    }

    addCharMaxHp(partySlotIndex, g_kernel.devour[devourEntryIndex].raisedMaxHp);
}

s32 ApplyBattleDevourHpEffect(s32 actorSlotIndex, s32 recipientSlotIndex) {
    s32 hpAmount;
    s32 hpSixteenths;

    hpSixteenths = g_kernel.devour[g_battleSystem.devourEntryIndex].hpAmount;
    hpAmount = g_battleSystem.entities[recipientSlotIndex].maxHp * hpSixteenths / BATTLE_DEVOUR_HP_DENOMINATOR;

    switch (g_kernel.devour[g_battleSystem.devourEntryIndex].hpMode) {
        case DEVOUR_CURE:
            g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
            ResolveBattleRecoveryStatusRemoval(recipientSlotIndex, hpSixteenths, g_battleAttackPersistentStatusMask, g_battleAttackTemporaryStatusMask);
            ApplyBattleDevourStatBonuses(recipientSlotIndex, g_battleSystem.devourEntryIndex);
            break;

        case DEVOUR_DAMAGE:
            ResolveBattleDamageSideEffects(BATTLE_DAMAGE_CATEGORY_MAGICAL, actorSlotIndex, recipientSlotIndex, hpSixteenths, hpAmount);
            break;
    }

    return hpAmount;
}

static s32 CalculateBattlePoisonDamage(s32 targetSlotIndex) {
    s32 damageRoll;

    damageRoll = NextBattleRandomByte();
    g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_DAMAGE_FALLBACK;
    damageRoll %= BATTLE_POISON_PERCENT_RANGE;

    return g_battleSystem.entities[targetSlotIndex].maxHp *
           (damageRoll + BATTLE_POISON_MIN_PERCENT) / BATTLE_DAMAGE_PERCENT_SCALE;
}

static s32 ConsumeBattleReturnDamage(s32 targetSlotIndex) {
    s32 returnedDamage;

    returnedDamage = g_battleSystem.entities[targetSlotIndex].returnDamageAccumulator / BATTLE_RETURN_DAMAGE_DIVISOR;
    g_battleSystem.entities[targetSlotIndex].returnDamageAccumulator = 0;
    return returnedDamage;
}

static s32 CalculateBattleDarksideHpCost(s32 targetSlotIndex) {
    return g_battleSystem.entities[targetSlotIndex].maxHp / BATTLE_DARKSIDE_HP_COST_DIVISOR;
}

static s32 ApplyBattleKamikazeSelfEjection(s32 targetSlotIndex) {
    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
    g_battleSystem.entities[targetSlotIndex].flags |= BATTLE_STATUS_EJECT;

    return 0;
}

static s32 CalculateBattleRegenHpAmount(s32 targetSlotIndex) {
    if (!(g_battleSystem.entities[targetSlotIndex].status & STATUS_ZOMBIE)) {
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_HEAL;
    }

    return g_battleSystem.entities[targetSlotIndex].maxHp / BATTLE_REGEN_HP_DIVISOR;
}

static s32 HasBattleModelBeenScanned(s32 modelId) {
    s32 wordIndex;
    s32 bitIndex;

    wordIndex = modelId / BATTLE_SCAN_HISTORY_WORD_BITS;
    bitIndex = modelId % BATTLE_SCAN_HISTORY_WORD_BITS;

    if (g_gameState.mainData.scannedModelBits[wordIndex] & (1 << bitIndex)) {
        return 1;
    }

    return 0;
}

static void MarkBattleModelScanned(s32 modelId) {
    s32 wordIndex;
    s32 bitIndex;

    wordIndex = modelId / BATTLE_SCAN_HISTORY_WORD_BITS;
    bitIndex = modelId % BATTLE_SCAN_HISTORY_WORD_BITS;

    g_gameState.mainData.scannedModelBits[wordIndex] |= 1 << bitIndex;
}

static void UpdateBattleScanHistory(s32 targetSlotIndex) {
    if (!(g_gameState.config.flags & CONFIG_SCAN) &&
        HasBattleModelBeenScanned(g_battleSystem.entities[targetSlotIndex].comFileId)) {
        g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_REPEAT_SCAN;
    }

    MarkBattleModelScanned(g_battleSystem.entities[targetSlotIndex].comFileId);
}

s32 GetBattleEnemyDrawQuantityPenalty(s32 entitySlotIndex, s32 magicId) {
    s32 optionIndex;
    BattleEntityData* enemyData;

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;

    for (optionIndex = 0; optionIndex < BATTLE_DRAW_OPTION_COUNT; optionIndex++) {
        if (magicId == enemyData->drawSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][optionIndex].magicOrGfId) {
            return enemyData->drawSets[g_battleItemAndEnemyTable.enemyEntries[entitySlotIndex - BATTLE_PARTY_SLOT_COUNT].enemyLevelTier][optionIndex].quantityPenalty;
        }
    }

    return BATTLE_DRAW_DEFAULT_QUANTITY_PENALTY;
}

s32 GetBattleMagicDrawResistance(s32 magicId) {
    return g_kernel.magic[magicId].drawResist;
}

s32 RollBattleDrawQuantity(s32 actorSlotIndex, s32 targetSlotIndex, s32 magicId) {
    s32 drawResistance;
    s32 randomRoll;
    s32 quantity;
    s32 quantityPenalty;
    s32 levelBonus;
    s32 adjustedLevelDifference;
    s32 drawPower;

    randomRoll = GetBattleRandomInclusive(BATTLE_DRAW_RANDOM_RANGE);
    drawResistance = GetBattleMagicDrawResistance(magicId);
    quantityPenalty = GetBattleEnemyDrawQuantityPenalty(targetSlotIndex, magicId);
    levelBonus = BATTLE_DRAW_LEVEL_BONUS;

    adjustedLevelDifference = g_battleSystem.entities[actorSlotIndex].level - (g_battleSystem.entities[targetSlotIndex].level - levelBonus);
    drawPower = (adjustedLevelDifference >> 1) + randomRoll + g_battleSystem.entities[actorSlotIndex].stats[BATTLE_STAT_MAG];
    quantity = ((drawPower - drawResistance) / BATTLE_DRAW_QUANTITY_DIVISOR) - quantityPenalty;

    if (quantity < 0) {
        quantity = 0;
    }

    if (quantity > BATTLE_DRAW_MAX_QUANTITY) {
        quantity = BATTLE_DRAW_MAX_QUANTITY;
    }

    return quantity;
}

void FinalizeBattleTargetHitAnimation(void) {
    if (g_battleCommandBuffer.outcomeFlags & BATTLE_RESULT_OUTCOME_MISS) {
        if (g_battleSystem.entities[g_battleSystem.currentTargetSlotIndex].lastAttackDamageType ==
            BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL) {
            g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_PHYSICAL_MISS;
        } else {
            g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_NONE;
        }
    }

    if ((g_battleCommandBuffer.outcomeFlags & BATTLE_RESULT_OUTCOME_CRITICAL_HIT) &&
        (g_battleCommandBuffer.hitAnimationId != BATTLE_HIT_ANIMATION_SUPPRESSED)) {
        g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_CRITICAL_HIT;
    }

    if (!((g_battleCommandBuffer.effectFlags & BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY) ||
          (g_battleCommandBuffer.outcomeFlags & BATTLE_RESULT_OUTCOME_MISS))) {
        if (!(g_battleCommandBuffer.outcomeFlags & BATTLE_RESULT_OUTCOME_HEAL)) {
            if (g_battleCommandBuffer.hitAnimationId == BATTLE_HIT_ANIMATION_NONE) {
                g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_DAMAGE_FALLBACK;
            }
        } else {
            g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_NONE;
        }
    }

    if (g_battleCommandBuffer.hitAnimationId == BATTLE_HIT_ANIMATION_SUPPRESSED) {
        g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_NONE;
    }
}

static s32 ResolveBattleAttackHpAmount(s32 attackType, s32 actorSlotIndex, s32 targetSlotIndex, s32 attackPower) {
    s32 hpAmount;

    ClearBattleSleepAndConfuseIfPhysical(targetSlotIndex);
    switch (attackType) {
        case BATTLE_ATTACK_TYPE_GUNBLADE:
            hpAmount = CalculateBattleGunbladeAttackDamage(actorSlotIndex, targetSlotIndex, attackPower);
            break;

        case BATTLE_ATTACK_TYPE_PHYSICAL:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL);
            break;

        case BATTLE_ATTACK_TYPE_MAGICAL:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_STANDARD);
            break;

        case BATTLE_ATTACK_TYPE_MAGIC_RECOVERY:
            hpAmount = CalculateBattleMagicRecovery(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_RECOVERY_MAGIC_POWER);
            break;

        case BATTLE_ATTACK_TYPE_FIXED_RECOVERY:
            hpAmount = CalculateBattleRolledRecovery(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_RECOVERY_FIXED_POWER);
            break;

        case BATTLE_ATTACK_TYPE_PARTIAL_REVIVAL:
            hpAmount = CalculateBattlePartialRevival(actorSlotIndex, targetSlotIndex, attackPower);
            break;

        case BATTLE_ATTACK_TYPE_FULL_REVIVAL:
            hpAmount = CalculateBattleFullRevival(actorSlotIndex, targetSlotIndex, attackPower);
            break;

        case BATTLE_ATTACK_TYPE_PHYSICAL_CURRENT_HP_FRACTION:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_TARGET_CURRENT_HP);
            break;

        case BATTLE_ATTACK_TYPE_MAGIC_CURRENT_HP_FRACTION:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_TARGET_CURRENT_HP);
            break;

        case BATTLE_ATTACK_TYPE_MAGIC_IGNORE_SPIRIT:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_IGNORE_SPIRIT);
            break;

        case BATTLE_ATTACK_TYPE_ALTERNATE_PHYSICAL:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_PHYSICAL);
            break;

        case BATTLE_ATTACK_TYPE_GF_MAX_HP_FRACTION:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_MAX_HP_RATIO);
            break;

        case BATTLE_ATTACK_TYPE_GF:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_GF);
            break;

        case BATTLE_ATTACK_TYPE_GF_IGNORE_SPIRIT:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_GF_IGNORE_SPIRIT);
            break;

        case BATTLE_ATTACK_TYPE_SCAN:
            UpdateBattleScanHistory(targetSlotIndex);
        case BATTLE_ATTACK_TYPE_NO_HP_DISPLAY:
            hpAmount = 0;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
            break;

        case BATTLE_ATTACK_TYPE_LEVEL_DOWN:
            hpAmount = TryChangeBattleEnemyLevel(actorSlotIndex, targetSlotIndex, attackPower, 0);
            break;

        case BATTLE_ATTACK_TYPE_LEVEL_UP:
            hpAmount = g_battleSystem.entities[targetSlotIndex].maxHp - g_battleSystem.entities[targetSlotIndex].currentHp;
            TryChangeBattleEnemyLevel(actorSlotIndex, targetSlotIndex, attackPower, 1);
            g_battleSystem.entities[targetSlotIndex].currentHp = g_battleSystem.entities[targetSlotIndex].maxHp - hpAmount;
            hpAmount = 0;
            break;

        case BATTLE_ATTACK_TYPE_ATTACKER_MAX_HP:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_ATTACKER_MAX_HP);
            break;

        case BATTLE_ATTACK_TYPE_DEVOUR:
            hpAmount = ResolveBattleDevourAttempt(actorSlotIndex, targetSlotIndex, attackPower);
            break;

        case BATTLE_ATTACK_TYPE_MAGIC_MAX_HP_RECOVERY:
            hpAmount = CalculateBattleMagicRecovery(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_RECOVERY_MAGIC_MAX_HP_FRACTION);
            break;

        case BATTLE_ATTACK_TYPE_CARD:
            hpAmount = 0;
            ApplyBattleCardCommandResult(actorSlotIndex, targetSlotIndex);
            break;

        case BATTLE_ATTACK_TYPE_RANDOM_ITEM:
            hpAmount = QueueBattleRandomItemReward();
            break;

        case BATTLE_ATTACK_TYPE_ACTOR_MISSING_HP_RECOVERY:
            hpAmount = CalculateBattleRolledRecovery(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_RECOVERY_ACTOR_MISSING_HP);
            break;

        case BATTLE_ATTACK_TYPE_JUNCTIONED_GF_EFFECT:
            hpAmount = MarkBattleMoogleDanceHealingPending(actorSlotIndex, targetSlotIndex);
            break;

        case BATTLE_ATTACK_TYPE_LEVEL_MULTIPLE_MAGIC:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_LEVEL_MULTIPLE);
            break;

        case BATTLE_ATTACK_TYPE_POWER_MINUS_MODIFIER:
            hpAmount = CalculateBattleSpecialDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_SPECIAL_DAMAGE_POWER_MINUS_MODIFIER);
            break;

        case BATTLE_ATTACK_TYPE_LEAVE_ONE_HP:
            hpAmount = CalculateBattleSpecialDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_SPECIAL_DAMAGE_LEAVE_ONE_HP);
            break;

        case BATTLE_ATTACK_TYPE_NEXT_THOUSAND:
            hpAmount = CalculateBattleSpecialDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_SPECIAL_DAMAGE_NEXT_THOUSAND);
            break;

        case BATTLE_ATTACK_TYPE_ROLLED_MAX_HP_RECOVERY:
            hpAmount = CalculateBattleRolledRecovery(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_RECOVERY_ROLLED_MAX_HP_FRACTION);
            break;

        case BATTLE_ATTACK_TYPE_STEP_COUNT:
            hpAmount = CalculateBattleMagicDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_MAGIC_DAMAGE_STEP_COUNT);
            break;

        case BATTLE_ATTACK_TYPE_TARGET_KILLS:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_TARGET_KILLS);
            break;

        case BATTLE_ATTACK_TYPE_ONE_HP:
            hpAmount = CalculateBattleSpecialDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_SPECIAL_DAMAGE_ONE_HP);
            break;

        case BATTLE_ATTACK_TYPE_PHYSICAL_IGNORE_DEFENSE:
            hpAmount = ResolveBattlePhysicalAttackDamage(actorSlotIndex, targetSlotIndex, attackPower, BATTLE_ATTACK_DAMAGE_TYPE_IGNORE_DEFENSE);
            break;

        default:
            hpAmount = 0;
            break;
    }

    ClearBattleBackAttackStatusIfPhysical(targetSlotIndex);
    return hpAmount;
}

static void SetBattleAttackFlags(u8 attackFlags) {
    g_battleSystem.attackFlags = attackFlags;
    g_battleSystem.entities[g_battleSystem.currentTargetSlotIndex].lastAttackDamageType = attackFlags & BATTLE_ATTACK_CATEGORY_MASK;
}

static s32 ResolveBattleSpellHpAmount(s32 targetSlotIndex, s32 actorSlotIndex) {
    u8 attackPower;

    SetBattleAttackFlags(g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].attackFlags);
    attackPower = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].power;
    g_battleCommandBuffer.hitAnimationId = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
    return ResolveBattleAttackHpAmount(g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].attackType, actorSlotIndex, targetSlotIndex, attackPower);
}

s32 IsBattleGunbladeTriggerTimingSuccessful(s32 triggerTiming) {
    if (triggerTiming >= BATTLE_GUNBLADE_TRIGGER_SUCCESS_TIMING) {
        return 1;
    }
    return 0;
}

static s32 GetBattleBlueMagicParameterIndex(s32 actorSlotIndex, s32 blueMagicId) {
    s32 firstParameterIndex;

    firstParameterIndex = blueMagicId * BATTLE_BLUE_MAGIC_CRISIS_LEVEL_COUNT - 1;
    return firstParameterIndex + g_battleSystem.entities[actorSlotIndex].crisisLevel;
}

static void LoadBattleActionAttackParameters(s32 actorSlotIndex) {
    s32 blueMagicParameterIndex;

    g_battleAttackHitRateOrModifier = BATTLE_HIT_RATE_ALWAYS_HIT;
    g_battleAttackCriticalHitBonus = 0;
    g_battleAttackElementPercent = 0;

    switch (g_battleCommandBuffer.commandId) {
        case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
            g_battleAttackElementPercent = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].elementPercent;
            g_battleAttackElementMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_TYPE_DUEL_SEQUENCE: {
            s32 firstSequenceMarker = BATTLE_DUEL_PREPARE_FINISHER;
            s32 lastSequenceMarker = BATTLE_DUEL_END_SEQUENCE;
            if ((g_battleCommandBuffer.primaryAbilityId <= lastSequenceMarker) && (g_battleCommandBuffer.primaryAbilityId >= firstSequenceMarker)) {
                g_battleAttackElementPercent = 0;
                g_battleAttackElementMask = 0;
                g_battleAttackStatusAccuracy = 0;
                g_battleAttackPersistentStatusMask = 0;
                g_battleAttackTemporaryStatusMask = 0;
            } else {
                g_battleAttackElementPercent = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].elementPercent;
                g_battleAttackElementMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].element;
                g_battleAttackStatusAccuracy = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
                g_battleAttackPersistentStatusMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].status1;
                g_battleAttackTemporaryStatusMask = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].status2;
            }
            break;
        }

        case BATTLE_COMMAND_TYPE_ANGELO:
        case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
        case BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK:
            g_battleGfSumMagBonus = 0;
            g_battleAttackHitRateOrModifier = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].levelModifier;
            g_battleAttackElementMask = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_TYPE_GF_SUMMON:
            g_battleGfSumMagBonus = g_battleChars.gfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].sumMagBonus;
            g_battleAttackElementMask = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].element;
            g_battleAttackStatusAccuracy = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].status2;
            break;

        case BATTLE_COMMAND_DEVOUR:
        case BATTLE_COMMAND_DEFEND ... BATTLE_COMMAND_REVIVE:
        case BATTLE_COMMAND_CARD ... BATTLE_COMMAND_LV_UP:
        case BATTLE_COMMAND_MINIMOG:
            g_battleAttackElementMask = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_MAGIC:
        case BATTLE_COMMAND_DRAW:
        case BATTLE_COMMAND_SLOT:
        case BATTLE_COMMAND_TYPE_REFLECTED_MAGIC:
            g_battleAttackElementMask = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.magic[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_COMBINE:
            g_battleAttackElementPercent = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].elementPercent;
            g_battleAttackElementMask = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_FIRE_CROSS:
        case BATTLE_COMMAND_SORCERY:
        case BATTLE_COMMAND_DESPERADO:
        case BATTLE_COMMAND_BLOOD_PAIN:
        case BATTLE_COMMAND_MASSIVE_ANCHOR:
            g_battleAttackElementPercent = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].elementPercent;
            g_battleAttackElementMask = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_BLUE_MAGIC:
            g_battleAttackElementMask = g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            blueMagicParameterIndex = GetBattleBlueMagicParameterIndex(actorSlotIndex, g_battleCommandBuffer.primaryAbilityId);
            g_battleAttackPersistentStatusMask = g_kernel.blueMagicParams[blueMagicParameterIndex].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.blueMagicParams[blueMagicParameterIndex].status2;
            g_battleAttackHitRateOrModifier = g_kernel.blueMagicParams[blueMagicParameterIndex].hitRate;
            g_battleAttackCriticalHitBonus = g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].critBonus;
            break;

        case BATTLE_COMMAND_SHOT:
        case BATTLE_COMMAND_TYPE_SHOT_FIRE:
        case BATTLE_COMMAND_TYPE_SHOT_FINISH:
            g_battleAttackElementPercent = g_kernel.shot[g_battleSystem.shotAmmoIndex].elementPercent;
            g_battleAttackElementMask = g_kernel.shot[g_battleSystem.shotAmmoIndex].element;
            g_battleAttackStatusAccuracy = g_kernel.shot[g_battleSystem.shotAmmoIndex].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.shot[g_battleSystem.shotAmmoIndex].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.shot[g_battleSystem.shotAmmoIndex].status2;
            g_battleAttackCriticalHitBonus = g_kernel.shot[g_battleSystem.shotAmmoIndex].critBonus;
            break;

        case BATTLE_COMMAND_ITEM:
        case BATTLE_COMMAND_DOUBLE_ITEM:
            g_battleAttackHitRateOrModifier = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].hitRate;
            g_battleAttackElementMask = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_ENEMY_ATTACK:
        case BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK:
            g_battleAttackElementMask = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].status2;
            g_battleAttackHitRateOrModifier = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].hitRate;
            g_battleAttackCriticalHitBonus = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].critBonus;
            break;

        case BATTLE_COMMAND_NONE:
            switch (g_battleCommandBuffer.primaryAbilityId) {
                case BATTLE_DEVOUR_EFFECT_STATUS_CODE:
                    g_battleAttackElementMask = 0;
                    g_battleAttackStatusAccuracy = BATTLE_DEVOUR_STATUS_ACCURACY;
                    g_battleAttackPersistentStatusMask = g_kernel.devour[g_battleSystem.devourEntryIndex].status1;
                    g_battleAttackTemporaryStatusMask = g_kernel.devour[g_battleSystem.devourEntryIndex].status2;
                    break;

                case BATTLE_INTERNAL_ACTION_PHOENIX_REVIVE:
                    g_battleAttackElementMask = 0;
                    g_battleAttackStatusAccuracy = BATTLE_REVIVAL_STATUS_ACCURACY;
                    g_battleAttackPersistentStatusMask = STATUS_KO;
                    g_battleAttackTemporaryStatusMask = 0;
                    break;
            }
            break;

        case BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_HIT:
            g_battleAttackElementPercent = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].elementPercent;
            g_battleAttackElementMask = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].element;
            g_battleAttackStatusAccuracy = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].statusAccuracy;
            g_battleAttackPersistentStatusMask = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].status1;
            g_battleAttackTemporaryStatusMask = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].status2;
            break;

        case BATTLE_COMMAND_TYPE_RENZOKUKEN_HIT:
            g_battleAttackElementMask = 0;
            g_battleAttackStatusAccuracy = 0;
            g_battleAttackPersistentStatusMask = 0;
            g_battleAttackTemporaryStatusMask = 0;
            break;

        default:
            g_battleAttackElementPercent = g_battleSystem.entities[actorSlotIndex].attackElementPercent;
            g_battleAttackElementMask = g_battleSystem.entities[actorSlotIndex].attackElementMask;
            g_battleAttackStatusAccuracy = g_battleSystem.entities[actorSlotIndex].attackStatusAccuracy;
            g_battleAttackPersistentStatusMask = g_battleSystem.entities[actorSlotIndex].attackPersistentStatusMask;
            g_battleAttackTemporaryStatusMask = g_battleSystem.entities[actorSlotIndex].attackTemporaryStatusMask;
            g_battleAttackHitRateOrModifier = g_battleSystem.entities[actorSlotIndex].stats[BATTLE_STAT_HIT];
            g_battleAttackCriticalHitBonus = g_kernel.weapons[g_battleChars.chars[actorSlotIndex].weaponId].critBonus;
            break;
    }
}

static s32 GetBattleAverageOwnedGfLevel(void) {
    s32 gfId;
    u16 levelTotal = 0;
    s32 ownedGfCount = 0;

    for (gfId = 0; gfId < GF_COUNT; gfId++) {
        if (g_gameState.gfs[gfId].exists & GF_EXISTS) {
            ownedGfCount++;
            levelTotal += g_battleChars.gfs[gfId].level;
        }
    }

    return levelTotal / ownedGfCount;
}

static u8 GetBattleBokoLevel(void) {
    u8 bokoLevel;

    bokoLevel = g_gameState.chocobo.bokoLevel;
    if (bokoLevel == 0) {
        return 1;
    }

    return bokoLevel;
}

static void EncodeBattleCoverHitResult(s32 unusedActorSlotIndex, s32 unusedTargetSlotIndex) {
    u8 baseOutcomeFlags;

    if (g_battleSystem.coveredTargetSlotIndex != BATTLE_INVALID_ENTITY_SLOT) {
        baseOutcomeFlags = g_battleCommandBuffer.outcomeFlags & BATTLE_COVER_OUTCOME_BASE_MASK;

        switch (g_battleSystem.coveredTargetSlotIndex) {
            case 0:
                g_battleCommandBuffer.outcomeFlags = baseOutcomeFlags;
                break;

            case 1:
                g_battleCommandBuffer.outcomeFlags = baseOutcomeFlags | BATTLE_COVER_SLOT_ONE_BITS;
                break;

            case 2:
                g_battleCommandBuffer.outcomeFlags = baseOutcomeFlags | BATTLE_COVER_SLOT_TWO_BITS;
                break;
        }

        g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_COVER;
        g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_COVER;
    }
}

static void ApplyBattleBerserkDamageBonus(s32 actorSlotIndex) {
    if (g_battleSystem.entities[actorSlotIndex].status & STATUS_BERSERK) {
        g_battleCommandBuffer.primaryHpAmount = (g_battleCommandBuffer.primaryHpAmount * BATTLE_BERSERK_DAMAGE_NUMERATOR) /
            BATTLE_BERSERK_DAMAGE_DENOMINATOR;
    }
}

void ResolveBattleActionHitForTarget(s32 targetSlotIndex) {
    s32 actorSlotIndex;
    u8 attackType;
    u8 attackPower;

    g_battleSystem.entities[targetSlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_REFLECTED_MAGIC_PENDING;
    if (g_battleSystem.entities[targetSlotIndex].remainingHitCount != 0) {
        g_battleSystem.entities[targetSlotIndex].remainingHitCount--;
    }

    g_battleSystem.isRevivalAction = 0;
    g_battleSystem.currentTargetSlotIndex = targetSlotIndex;
    SetBattleAttackFlags(3);
    g_battleCommandBuffer.secondaryBattleStatus = 0;
    g_battleCommandBuffer.secondaryPersistentStatus = 0;
    g_battleCommandBuffer.secondaryOutcomeFlags = 0;
    g_battleCommandBuffer.secondaryEffectFlags = 0;
    g_battleCommandBuffer.secondaryHpAmount = 0;
    g_battleCommandBuffer.secondaryHitAnimationId = 0;
    g_battleCommandBuffer.hitAnimationId = 0;
    g_battleCommandBuffer.primaryBattleStatus = 0;
    g_battleCommandBuffer.primaryPersistentStatus = 0;
    g_battleCommandBuffer.outcomeFlags = 0;
    g_battleCommandBuffer.effectFlags = 0;
    g_battleCommandBuffer.primaryHpAmount = 0;
    g_battleCommandBuffer.secondaryTargetSlotIndex = BATTLE_INVALID_ENTITY_SLOT;
    actorSlotIndex = g_battleCommandBuffer.actorSlotIndex;
    LoadBattleActionAttackParameters(actorSlotIndex);

    switch (g_battleCommandBuffer.commandId) {
        case BATTLE_COMMAND_NONE:
            g_battleSystem.suppressHitAiTrigger = 1;
            switch (g_battleCommandBuffer.primaryAbilityId) {
                case BATTLE_DEVOUR_EFFECT_STATUS_CODE:
                    g_battleCommandBuffer.primaryHpAmount = ApplyBattleDevourHpEffect(actorSlotIndex, targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_PHOENIX_REVIVE:
                    g_battleCommandBuffer.primaryHpAmount = CalculateBattlePartialRevival(actorSlotIndex, targetSlotIndex, 0);
                    break;

                case BATTLE_INTERNAL_ACTION_REGEN:
                    g_battleCommandBuffer.primaryHpAmount = CalculateBattleRegenHpAmount(targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_POISON_DAMAGE:
                    g_battleCommandBuffer.primaryHpAmount = CalculateBattlePoisonDamage(targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_RETURN_DAMAGE:
                    g_battleCommandBuffer.primaryHpAmount = ConsumeBattleReturnDamage(targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_DARKSIDE_COST:
                    g_battleCommandBuffer.primaryHpAmount = CalculateBattleDarksideHpCost(targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_KAMIKAZE_SELF_EJECT:
                    g_battleCommandBuffer.primaryHpAmount = ApplyBattleKamikazeSelfEjection(targetSlotIndex);
                    break;

                case BATTLE_INTERNAL_ACTION_PLAY_ACTIVATION_EFFECT:
                    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
                    g_battleCommandBuffer.hitAnimationId = g_battleCommandBuffer.commandParameter;
                    break;
            }

        default:
            break;

        case BATTLE_COMMAND_RENZOKUKEN:
        case BATTLE_COMMAND_DUEL:
        case BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_SEQUENCE:
            g_battleSystem.deferKoProcessing = 1;
            break;

        case BATTLE_COMMAND_TYPE_DUEL_FINISHER:
            g_battleSystem.deferKoProcessing = 0;
            goto resolveDuelHit;

        case BATTLE_COMMAND_TYPE_DUEL_SEQUENCE:
            switch (g_battleCommandBuffer.primaryAbilityId) {
                case BATTLE_DUEL_PREPARE_FINISHER:
                    g_battleSystem.deferKoProcessing = 1;
                    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
                    break;

                case BATTLE_DUEL_END_SEQUENCE:
                    g_battleCommandBuffer.secondaryTargetSlotIndex = actorSlotIndex;
                    g_battleSystem.deferKoProcessing = 0;
                    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
                    g_battleCommandBuffer.secondaryEffectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
                    break;

                default:
                    g_battleSystem.deferKoProcessing = 1;
                    goto resolveDuelHit;
            }
            break;
        resolveDuelHit:
            SetBattleAttackFlags(g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].power;

            g_battleCommandBuffer.hitAnimationId = g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(g_kernel.duel[g_battleCommandBuffer.primaryAbilityId].attackType,
                actorSlotIndex, targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_MUG:
            ProcessBattleMug(actorSlotIndex, targetSlotIndex);

        case BATTLE_COMMAND_ATTACK:
        case BATTLE_COMMAND_DARKSIDE:
            if (g_battleSystem.entities[actorSlotIndex].comFileId != CHAR_SQUALL && g_battleSystem.entities[actorSlotIndex].comFileId != CHAR_SEIFER) {
                SetBattleAttackFlags(0);
                attackPower = g_kernel.weapons[g_battleChars.chars[actorSlotIndex].weaponId].power;
                g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_DEFAULT;
                attackType = g_kernel.weapons[g_battleChars.chars[actorSlotIndex].weaponId].attackType;
                g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                    targetSlotIndex, attackPower);
            } else {
                g_battleSystem.deferKoProcessing = 1;
            }

            ApplyBattleBerserkDamageBonus(actorSlotIndex);
            break;

        case BATTLE_COMMAND_CARD:
            SetBattleAttackFlags(g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_DRAW:
            switch (g_battleCommandBuffer.secondaryAbilityId) {
                case BATTLE_COMMAND_CAST:
                    g_battleCommandBuffer.primaryHpAmount = (ResolveBattleSpellHpAmount(targetSlotIndex, actorSlotIndex) * (NextBattleRandomByte() + BATTLE_DRAW_CAST_RANDOM_BONUS)) / BATTLE_DRAW_CAST_POWER_DIVISOR;
                    break;

                case BATTLE_COMMAND_STOCK:
                    g_battleCommandBuffer.primaryHpAmount = 0;
                    g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
                    break;
            }
            break;

        case BATTLE_COMMAND_TYPE_ITEM_GF_SUMMON:
            if (g_battleSystem.itemSummonsBoko != 0) {
                g_battleGfAttackLevel = GetBattleBokoLevel();
            } else {
            case BATTLE_COMMAND_MINIMOG:
            case BATTLE_COMMAND_TYPE_ANGELO:
            case BATTLE_COMMAND_TYPE_NON_JUNCTIONABLE_GF_ATTACK:
                g_battleGfAttackLevel = GetBattleAverageOwnedGfLevel();
            }

            g_battleGfDamagePercent = BATTLE_GF_FULL_DAMAGE_PERCENT;
            g_battleGfPowerModifier = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].powerModifier;
            g_battleGfLevelModifier = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].levelModifier;
            SetBattleAttackFlags(g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.nonJunctionableGfAttacks[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_TYPE_FORCED_KO:
            g_battleSystem.entities[targetSlotIndex].status |= STATUS_KO;
            g_battleCommandBuffer.primaryHpAmount = 0;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
            break;

        case BATTLE_COMMAND_MAGIC:
        case BATTLE_COMMAND_SLOT:
        case BATTLE_COMMAND_TYPE_REFLECTED_MAGIC:
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleSpellHpAmount(targetSlotIndex, actorSlotIndex);
            break;

        case BATTLE_COMMAND_COMBINE:
            SetBattleAttackFlags(g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].attackFlags);
            attackPower = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].hitAnimation;
            attackType = g_kernel.rinoaLimitBreaks2[g_battleCommandBuffer.secondaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_FIRE_CROSS:
        case BATTLE_COMMAND_SORCERY:
        case BATTLE_COMMAND_DESPERADO:
        case BATTLE_COMMAND_BLOOD_PAIN:
        case BATTLE_COMMAND_MASSIVE_ANCHOR:
            SetBattleAttackFlags(g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.tempLimitBreaks[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_BLUE_MAGIC:
            SetBattleAttackFlags(g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.blueMagicParams[GetBattleBlueMagicParameterIndex(actorSlotIndex,
                g_battleCommandBuffer.primaryAbilityId)].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.blueMagic[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_ITEM:
        case BATTLE_COMMAND_DOUBLE_ITEM:
            SetBattleAttackFlags(g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.battleItems[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_DEVOUR:
        case BATTLE_COMMAND_DEFEND ... BATTLE_COMMAND_REVIVE:
        case BATTLE_COMMAND_DOOM ... BATTLE_COMMAND_LV_UP:
            SetBattleAttackFlags(g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.commandAbilityData[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_SHOT:
            g_battleSystem.deferKoProcessing = 1;
            g_battleCommandBuffer.hitAnimationId = 0;
            g_battleSystem.suppressHitAiTrigger = 1;
            goto suppressShotHpDisplay;

        case BATTLE_COMMAND_TYPE_SHOT_FINISH:
            g_battleSystem.deferKoProcessing = 0;
            if (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO) {
                g_battleCommandBuffer.hitAnimationId = g_kernel.shot[g_battleSystem.shotAmmoIndex].hitAnimation;
            } else {
                g_battleCommandBuffer.hitAnimationId = 0;
            }

        suppressShotHpDisplay:
            g_battleCommandBuffer.primaryHpAmount = 0;
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
            break;

        case BATTLE_COMMAND_TYPE_SHOT_FIRE:
            g_battleSystem.deferKoProcessing = 1;
            SetBattleAttackFlags(g_kernel.shot[g_battleSystem.shotAmmoIndex].attackFlags);
            attackPower = g_kernel.shot[g_battleSystem.shotAmmoIndex].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.shot[g_battleSystem.shotAmmoIndex].hitAnimation;
            attackType = g_kernel.shot[g_battleSystem.shotAmmoIndex].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_ENEMY_ATTACK:
        case BATTLE_COMMAND_TYPE_INTERNAL_ENEMY_ATTACK:
            SetBattleAttackFlags(g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].attackFlags);
            attackPower = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].hitAnimation;
            attackType = g_kernel.enemyAttacks[g_battleCommandBuffer.primaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_TYPE_ANIMATION_ONLY:
            g_battleCommandBuffer.effectFlags |= BATTLE_RESULT_EFFECT_SUPPRESS_HP_DISPLAY;
            break;

        case BATTLE_COMMAND_TYPE_GF_SUMMON:
            if (g_battleSystem.gfSummonDamageEnabled != 0) {
                g_battleGfPowerModifier = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].powerModifier;
                g_battleGfLevelModifier = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].levelModifier;
                g_battleGfAttackLevel = g_battleChars.gfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].level;
                SetBattleAttackFlags(g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].attackFlags);
                attackPower = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].power;
                g_battleCommandBuffer.hitAnimationId = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].hitAnimation;
                attackType = g_kernel.junctionableGfs[g_battleCommandBuffer.primaryAbilityId - BATTLE_GF_ID_BASE].attackType;
                g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                    targetSlotIndex, attackPower);
                break;
            }
            break;

        case BATTLE_COMMAND_TYPE_RENZOKUKEN_FINISHER_HIT:
            g_battleSystem.deferKoProcessing = 0;
            SetBattleAttackFlags(g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].attackFlags);
            attackPower = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].power;
            g_battleCommandBuffer.hitAnimationId = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].hitAnimation;
            attackType = g_kernel.renzokukenFinishers[g_battleCommandBuffer.secondaryAbilityId].attackType;
            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(attackType, actorSlotIndex,
                targetSlotIndex, attackPower);
            break;

        case BATTLE_COMMAND_TYPE_RENZOKUKEN_HIT:
            attackPower = g_kernel.characters[g_gameState.chars[g_gameState.mainData.party.partyMembers[actorSlotIndex]].characterId].renzokukenHitPower;
            goto resolveGunbladeHit;

        case BATTLE_COMMAND_TYPE_GUNBLADE_DARKSIDE:
        case BATTLE_COMMAND_TYPE_GUNBLADE_MUG:
        case BATTLE_COMMAND_TYPE_GUNBLADE_ATTACK:
            attackPower = g_kernel.weapons[g_battleChars.chars[actorSlotIndex].weaponId].power;
        resolveGunbladeHit:
            SetBattleAttackFlags(0);
            g_battleCommandBuffer.hitAnimationId = BATTLE_HIT_ANIMATION_DEFAULT;
            if (IsBattleGunbladeTriggerTimingSuccessful(g_battleSystem.gunbladeTriggerTiming) != 0) {
                g_battleCommandBuffer.outcomeFlags |= BATTLE_RESULT_OUTCOME_CRITICAL_HIT;
            }

            g_battleCommandBuffer.primaryHpAmount = ResolveBattleAttackHpAmount(BATTLE_ATTACK_TYPE_GUNBLADE,
                actorSlotIndex, targetSlotIndex, attackPower);
            ApplyBattleBerserkDamageBonus(actorSlotIndex);
            break;
    }

    if ((g_battleCommandBuffer.commandId == BATTLE_COMMAND_TYPE_GUNBLADE_DARKSIDE) || (g_battleCommandBuffer.commandId == BATTLE_COMMAND_DARKSIDE)) {
        g_battleCommandBuffer.primaryHpAmount *= BATTLE_DARKSIDE_DAMAGE_MULTIPLIER;
    }

    if (g_battleSystem.entities[actorSlotIndex].flags & BATTLE_STATUS_ANGEL_WING) {
        if (g_battleCommandBuffer.commandId == BATTLE_COMMAND_MAGIC) {
            g_battleCommandBuffer.primaryHpAmount *= 5;
        }
    }

    if (g_battleSystem.coveredTargetSlotIndex != BATTLE_INVALID_ENTITY_SLOT) {
        g_battleCommandBuffer.primaryHpAmount = g_battleCommandBuffer.primaryHpAmount / 2;
    }

    FinalizeBattleTargetHitAnimation();
    g_battleCommandBuffer.primaryHpAmount = ClampBattleTargetHpAmount(g_battleCommandBuffer.primaryHpAmount, targetSlotIndex);
    EncodeBattleCoverHitResult(actorSlotIndex, targetSlotIndex);
    ApplyBattleTargetHpAndStatusResult(targetSlotIndex, g_battleCommandBuffer.primaryHpAmount, &g_battleCommandBuffer.outcomeFlags,
            &g_battleCommandBuffer.effectFlags, g_battleCommandBuffer.actorSlotIndex, &g_battleCommandBuffer.hitAnimationId,
            &g_battleCommandBuffer.primaryPersistentStatus, &g_battleCommandBuffer.primaryBattleStatus, 0);

    if (g_battleCommandBuffer.secondaryTargetSlotIndex != BATTLE_INVALID_ENTITY_SLOT) {
        ApplyBattleTargetHpAndStatusResult(actorSlotIndex, g_battleCommandBuffer.secondaryHpAmount,
            &g_battleCommandBuffer.secondaryOutcomeFlags, &g_battleCommandBuffer.secondaryEffectFlags, g_battleCommandBuffer.actorSlotIndex,
            &g_battleCommandBuffer.secondaryHitAnimationId, &g_battleCommandBuffer.secondaryPersistentStatus,
            &g_battleCommandBuffer.secondaryBattleStatus, 1);
    }
}

static void SetBattlePartyMagicCommandAvailability(s32 isSilenced, BattleCharData* partyMember) {
    s32 commandIndex;

    for (commandIndex = 0; commandIndex < BATTLE_PARTY_ABILITY_COMMAND_SLOT_COUNT; commandIndex++) {
        switch (partyMember->abilityCommands[commandIndex].commandId) {
            case BATTLE_COMMAND_MAGIC:
                if (isSilenced == 0) {
                    if (!(g_battleConfig.sealedAbilities & SEALED_MAGIC)) {
                        partyMember->abilityCommands[commandIndex].flags &= ~BATTLE_COMMAND_FLAG_UNAVAILABLE;
                    }
                }

                else {
                    partyMember->abilityCommands[commandIndex].flags |= BATTLE_COMMAND_FLAG_UNAVAILABLE;
                }
            break;

            case BATTLE_COMMAND_GF:
                if (isSilenced == 0) {
                    if (!(g_battleConfig.sealedAbilities & SEALED_GF)) {
                        partyMember->abilityCommands[commandIndex].flags &= ~BATTLE_COMMAND_FLAG_UNAVAILABLE;
                    }
                }

                else {
                    partyMember->abilityCommands[commandIndex].flags |= BATTLE_COMMAND_FLAG_UNAVAILABLE;
                }
            break;

            case BATTLE_COMMAND_DRAW:
                if (isSilenced == 0) {
                    if (!(g_battleConfig.sealedAbilities & SEALED_DRAW)) {
                        partyMember->abilityCommands[commandIndex].flags &= ~BATTLE_COMMAND_FLAG_UNAVAILABLE;
                    }
                }

                else {
                    partyMember->abilityCommands[commandIndex].flags |= BATTLE_COMMAND_FLAG_UNAVAILABLE;
                }
            break;
        }
    }
}


void StoreBattlePartyMemberStatusFlags(s32 partySlotIndex, u16 persistentStatus, s32 battleStatus) {
    BattleCharData* partyMember;

    partyMember = &g_battleChars.chars[partySlotIndex];
    partyMember->persistentStatus = persistentStatus & BATTLE_PARTY_STORED_PERSISTENT_STATUS_MASK;
    partyMember->battleStatus = battleStatus & BATTLE_PARTY_STORED_BATTLE_STATUS_MASK;
}

void RefreshBattlePartyCommandsForSilence(s32 partySlotIndex) {
    BattleCharData* partyMember = &g_battleChars.chars[partySlotIndex];

    if (partyMember->persistentStatus & STATUS_SILENCE) {
        SetBattlePartyMagicCommandAvailability(1, partyMember);
    }

    else {
        SetBattlePartyMagicCommandAvailability(0, partyMember);
    }
}
