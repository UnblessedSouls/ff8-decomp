#include "common.h"
#include "battle/bc_object9.h"
#include "battle.h"
#include "status.h"
#include "gamestate.h"
#include "battle/bc_object4.h"
#include "battle/bc_object5.h"
#include "battle/bc_object12.h"

/**
 * @file bc_object5.c
 * @brief Provides targeting, conditions, utility tasks for enemy AI.
 *
 * Resolves entity references, schedules dialogue and delays, and handles formation enemy activation.
 */

enum {
    BATTLE_AI_COMPARE_EQUAL = 0,
    BATTLE_AI_COMPARE_LESS = 1,
    BATTLE_AI_COMPARE_GREATER = 2,
    BATTLE_AI_COMPARE_NOT_EQUAL = 3,
    BATTLE_AI_COMPARE_LESS_OR_EQUAL = 4,
    BATTLE_AI_COMPARE_GREATER_OR_EQUAL = 5,
    BATTLE_AI_HP_QUARTER_SPEC = 10,
    BATTLE_AI_HP_PERCENT_DIVISOR = 10
};

enum {
    BATTLE_AI_SELECT_MALE = 202,
    BATTLE_AI_REQUIRE_PRESENT = 0,
    BATTLE_AI_REQUIRE_ABSENT = 3,
    BATTLE_ALL_PARTY_TARGET_MASK = BATTLE_TARGET_FLAG_GROUP | BATTLE_PARTY_TARGET_MASK,
    BATTLE_ALL_ENEMY_TARGET_MASK = BATTLE_TARGET_FLAG_GROUP | 0xF8,
    BATTLE_ALL_ENTITY_TARGET_MASK = BATTLE_TARGET_FLAG_GROUP | 0xFF
};

enum {
    BATTLE_ENEMY_DIALOGUE_QUEUE_PRIORITY = 240,
    BATTLE_ENEMY_DIALOGUE_NO_ICON = 0,
    BATTLE_ENEMY_DIALOGUE_DEFAULT_FRAMES = 30
};

static s32 FindLivingBattlePartySlotByGender(s32 unused, s32 genderSelector);
static s32 BattleEnemyDrawListHasGf(s32 enemySlotIndex);

s32 ResolveBattleAiFilteredTargetMask(s32 selectAllMatches, s32 targetGroupOrComFileId, s32 filterComparison, s32 targetFilter) {
    s32 entitySlotIndex;
    s32 targetMask;
    s32 allowKoTargets;

    allowKoTargets = 0;
    
    switch (targetFilter) {
        case BATTLE_AI_TARGET_FILTER_MALE ... BATTLE_AI_TARGET_FILTER_FEMALE:
            SetBattleAiTargetEligibilityByGender(targetFilter);
            break;
        
        case 0:
            allowKoTargets = 1;
            /* fallthrough */
        case 1  ... 9:
        case 16 ... 42:
        case 46 ... 47:
            SetBattleAiTargetEligibilityByStatus(targetFilter);
            break;
        
        case BATTLE_AI_TARGET_FILTER_HIGHEST_STAT_BASE ... BATTLE_AI_TARGET_FILTER_LOWEST_STAT_LAST:
            SetBattleAiTargetEligibilityByExtremeStat(targetFilter, targetGroupOrComFileId);
            break;

        case BATTLE_AI_TARGET_FILTER_HIGHEST_ELEMENTAL_DEFENSE_BASE ... BATTLE_AI_TARGET_FILTER_LOWEST_ELEMENTAL_DEFENSE_LAST:
            SetBattleAiTargetEligibilityByExtremeElementalDefense(targetFilter, targetGroupOrComFileId);
            break;
        
        case BATTLE_AI_TARGET_FILTER_HIGHEST_CURRENT_HP ... BATTLE_AI_TARGET_FILTER_LOWEST_CURRENT_HP:
            SetBattleAiTargetEligibilityByExtremeCurrentHp(targetFilter, targetGroupOrComFileId);
            break;
        
        default:
            break;
    }
    
    if (filterComparison == BATTLE_AI_REQUIRE_ABSENT) {
        InvertBattleAiTargetEligibility();
    }
    
    if (allowKoTargets == 0) {
        ExcludeInactiveOrKnockedOutBattleAiTargets();
    }
        
    else {
        ExcludeInactiveBattleAiTargets();
    }
    
    if (selectAllMatches == 0) {
        switch (targetGroupOrComFileId) {
            case BATTLE_AI_TARGET_GROUP_PARTY:
                do {
                    entitySlotIndex = GetBattleRandomBelow(BATTLE_PARTY_SLOT_COUNT);
                } while (g_battleAiTargetEligibility[entitySlotIndex] == 0);
                targetMask = GetBattleEntitySlotMask(entitySlotIndex);
                break;
            
            case BATTLE_AI_TARGET_GROUP_ENEMIES:
                do {
                    entitySlotIndex = GetBattleRandomBelow(BATTLE_ENEMY_SLOT_COUNT) + BATTLE_PARTY_SLOT_COUNT;
                } while (g_battleAiTargetEligibility[entitySlotIndex] == 0);
                targetMask = GetBattleEntitySlotMask(entitySlotIndex);
                break;
                
            default:
                do {
                    entitySlotIndex = GetBattleRandomBelow(BATTLE_ENTITY_SLOT_COUNT);
                } while ((g_battleAiTargetEligibility[entitySlotIndex] == 0) || g_battleSystem.entities[entitySlotIndex].comFileId != targetGroupOrComFileId);
                targetMask = GetBattleEntitySlotMask(entitySlotIndex);
                break;
        }
    }
        
    else {
        targetMask = BATTLE_TARGET_FLAG_GROUP;
        switch (targetGroupOrComFileId) {
            case BATTLE_AI_TARGET_GROUP_PARTY:
                for (entitySlotIndex = 0; entitySlotIndex < BATTLE_PARTY_SLOT_COUNT; entitySlotIndex++) {
                    if (g_battleAiTargetEligibility[entitySlotIndex] != 0) {
                        targetMask |= GetBattleEntitySlotMask(entitySlotIndex);
                    }
                }
                break;
            
            case BATTLE_AI_TARGET_GROUP_ENEMIES:
                for (entitySlotIndex = BATTLE_PARTY_SLOT_COUNT; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
                    if (g_battleAiTargetEligibility[entitySlotIndex] != 0) {
                        targetMask |= GetBattleEntitySlotMask(entitySlotIndex);
                    }
                }
                break;
            
            default:
                for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
                    if ((g_battleSystem.entities[entitySlotIndex].comFileId == targetGroupOrComFileId) && (g_battleAiTargetEligibility[entitySlotIndex] != 0)) {
                        targetMask |= GetBattleEntitySlotMask(entitySlotIndex);
                    }
                }
                break;
        }
    }
    
    return (u16)targetMask;
}

s32 CountLivingBattleAiTargets(s32 entitySelector) {
    s32 entitySlotIndex;
    s32 livingCount;

    livingCount = 0;
    switch (entitySelector) {
        case BATTLE_AI_TARGET_GROUP_PARTY:
            for (entitySlotIndex = 0; entitySlotIndex < BATTLE_PARTY_SLOT_COUNT; entitySlotIndex++) {
                if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                    livingCount++;
                }
            }
            break;

        case BATTLE_AI_TARGET_GROUP_ENEMIES:
            for (entitySlotIndex = BATTLE_PARTY_SLOT_COUNT; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
                if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                    livingCount++;
                }
            }
            break;

        default:
            for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
                if ((g_battleSystem.entities[entitySlotIndex].comFileId == entitySelector) &&
                    !(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                    livingCount++;
                }
            }
            break;
    }

    return livingCount;
}

s32 SelectOtherBattleEnemyTargetMask(s32 actorSlotIndex) {
    s32 targetSlotIndex;

    if (CountLivingBattleAiTargets(BATTLE_AI_TARGET_GROUP_ENEMIES) == 1) {
        targetSlotIndex = actorSlotIndex;
    } else {
        do {
            targetSlotIndex = GetBattleRandomBelow(BATTLE_ENTITY_SLOT_COUNT - BATTLE_PARTY_SLOT_COUNT) +
                              BATTLE_PARTY_SLOT_COUNT;
        } while (targetSlotIndex == actorSlotIndex ||
                 (g_battleSystem.entities[targetSlotIndex].status & STATUS_KO));
    }

    return (u16)(1 << targetSlotIndex);
}

s32 GetAllBattlePartyTargetMask(void) {
    return BATTLE_ALL_PARTY_TARGET_MASK;
}

s32 GetAllBattleEnemyTargetMask(void) {
    return BATTLE_ALL_ENEMY_TARGET_MASK;
}

s32 GetAllBattleEntityTargetMask(void) {
    return BATTLE_ALL_ENTITY_TARGET_MASK;
}

s32 FindBattleEntitySlotByComFileId(s32 comFileId) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (g_battleSystem.entities[entitySlotIndex].comFileId == comFileId) {
            return entitySlotIndex;
        }
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

s32 FindLivingBattleEntitySlotByComFileId(s32 comFileId) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
            (g_battleSystem.entities[entitySlotIndex].comFileId == comFileId)) {
            return entitySlotIndex;
        }
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

BattleEntity *ResolveBattleAiEntityReference(s32 entityReference, s32 actorSlotIndex) {
    switch (entityReference) {
        case BATTLE_AI_TARGET_LAST_ATTACKER:
            return &g_battleSystem.entities[g_battleSystem.entities[actorSlotIndex].lastAttackerSlotIndex];

        case BATTLE_AI_TARGET_SELF:
            return &g_battleSystem.entities[actorSlotIndex];

        case BATTLE_AI_LOCAL_VARIABLE_BASE ... BATTLE_AI_LOCAL_VARIABLE_BASE + BATTLE_AI_VARIABLE_COUNT - 1:
            return &g_battleSystem.entities[g_battleSystem.entities[actorSlotIndex].localAiVariables[entityReference - BATTLE_AI_LOCAL_VARIABLE_BASE]];

        case 0 ... 199:
        default:
            return &g_battleSystem.entities[FindBattleEntitySlotByComFileId(entityReference)];
    }
}

s32 CompareBattleAiValues(s32 leftValue, u32 comparison, u32 rightValue) {
    switch (comparison) {
        case BATTLE_AI_COMPARE_EQUAL:
            if (leftValue == rightValue) {
                return 1;
            }
            break;
            
        case BATTLE_AI_COMPARE_LESS:
            if (leftValue < rightValue) {
                return 1;
            }
            break;
            
        case BATTLE_AI_COMPARE_GREATER:
            if (rightValue < leftValue) {
                return 1;
            }
            break;
            
        case BATTLE_AI_COMPARE_NOT_EQUAL:
            if (leftValue != rightValue) {
                return 1;
            }
            break;
            
        case BATTLE_AI_COMPARE_LESS_OR_EQUAL:
            if (rightValue >= leftValue) {
                return 1;
            }
            break;
            
        case BATTLE_AI_COMPARE_GREATER_OR_EQUAL:
            if (leftValue >= rightValue) {
                return 1;
            }
            break;
    }

    return 0;
}

s32 TestBattleAiEntityExists(s32 comparison, s32 comFileId) {
    if (comparison == BATTLE_AI_REQUIRE_PRESENT) {
        return FindBattleEntitySlotByComFileId(comFileId) != BATTLE_INVALID_ENTITY_SLOT;
    }

    if (comparison == BATTLE_AI_REQUIRE_ABSENT) {
        return FindBattleEntitySlotByComFileId(comFileId) == BATTLE_INVALID_ENTITY_SLOT;
    }
}

s32 TestBattleAiEntityAlive(s32 comparison, s32 comFileId) {
    if (comparison == BATTLE_AI_REQUIRE_PRESENT) {
        return FindLivingBattleEntitySlotByComFileId(comFileId) != BATTLE_INVALID_ENTITY_SLOT;
    }

    if (comparison == BATTLE_AI_REQUIRE_ABSENT) {
        return FindLivingBattleEntitySlotByComFileId(comFileId) == BATTLE_INVALID_ENTITY_SLOT;
    }
}

static s32 FindLivingBattlePartySlotByGender(s32 unused, s32 genderSelector) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[partySlotIndex].status & STATUS_KO)) {
            if (genderSelector == BATTLE_AI_SELECT_MALE) {
                if (!(g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_FEMALE)) {
                    return partySlotIndex;
                }
            } else if (g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_FEMALE) {
                return partySlotIndex;
            }
        }
    }

    return BATTLE_INVALID_ENTITY_SLOT;
}

s32 TestBattleAiLivingPartyMemberByGender(s32 comparison, s32 genderSelector) {
    if (comparison == BATTLE_AI_REQUIRE_PRESENT) {
        return FindLivingBattlePartySlotByGender(genderSelector, genderSelector) != BATTLE_INVALID_ENTITY_SLOT;
    }

    if (comparison == BATTLE_AI_REQUIRE_ABSENT) {
        return FindLivingBattlePartySlotByGender(genderSelector, genderSelector) == BATTLE_INVALID_ENTITY_SLOT;
    }
}

s32 TestBattleAiSlotAlive(s32 comparison, s32 entitySlotIndex) {
    if (comparison == BATTLE_AI_REQUIRE_PRESENT) {
        if ((g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
            return 1;
        }

        return 0;
    }

    if (comparison == BATTLE_AI_REQUIRE_ABSENT) {
        if ((g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) &&
            !(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
            return 0;
        }

        return 1;
    }
}

static s32 BattleEnemyDrawListHasGf(s32 enemySlotIndex) {
    BattleEnemyDrawSlot *drawOptions;
    s32 optionIndex;

    drawOptions = g_battleItemAndEnemyTable.enemyEntries[enemySlotIndex - BATTLE_PARTY_SLOT_COUNT].drawSlots;
    for (optionIndex = 0; optionIndex < BATTLE_DRAW_OPTION_COUNT; optionIndex++) {
        if (drawOptions[optionIndex].magicOrGfId >= BATTLE_GF_ID_BASE) {
            return 1;
        }
    }

    return 0;
}

s32 TestBattleAiDrawListHasGf(s32 comparison, s32 enemySlotIndex) {
    if (comparison == BATTLE_AI_REQUIRE_PRESENT) {
        return BattleEnemyDrawListHasGf(enemySlotIndex);
    }

    if (comparison == BATTLE_AI_REQUIRE_ABSENT) {
        return (~BattleEnemyDrawListHasGf(enemySlotIndex)) & 1;
    }
}

/** Tests the selected party lock bit with the script comparison mode. */
s32 TestBattleAiPartyLockFlag(s32 comparison, s32 flagBitIndex) {
    if (comparison == BATTLE_AI_COMPARE_EQUAL) {
        return (g_gameState.mainData.partyLockFlag >> flagBitIndex) & 1;
    }

    if (comparison == BATTLE_AI_COMPARE_NOT_EQUAL) {
        return ((g_gameState.mainData.partyLockFlag >> flagBitIndex) & 1) ^ 1;
    }
}

/** Tests whether the saved countdown has reached zero. */
s32 TestBattleAiCountdownTimer(s32 comparison) {
    if (comparison == BATTLE_AI_COMPARE_EQUAL) {
        return g_gameState.mainData.countdownTimer == 0;
    }

    if (comparison == BATTLE_AI_COMPARE_NOT_EQUAL) {
        return g_gameState.mainData.countdownTimer != 0;
    }
}

s32 TestBattleAiBitFlag(s32 flags, s32 comparison, s32 flagBitIndex) {
    if (comparison == BATTLE_AI_COMPARE_EQUAL) {
        s32 mask = (1 << flagBitIndex);
        if (flags & mask) {
            return 1;
        }
    }

    if (comparison == BATTLE_AI_COMPARE_NOT_EQUAL) {
        s32 mask = (1 << flagBitIndex);
        if (!(flags & mask)) {
            return 1;
        }
    }

    return 0;
}

s32 TestBattleAiEntityStatus(s32 comparison, u32 statusBitIndex, BattleEntity* entity) {
    if (statusBitIndex < BATTLE_PERSISTENT_STATUS_BIT_COUNT) {
        if (comparison == BATTLE_AI_COMPARE_EQUAL && ((entity->status >> statusBitIndex) & 1)) {
            return 1;
        }
        
        if (comparison == BATTLE_AI_COMPARE_NOT_EQUAL && !((entity->status >> statusBitIndex) & 1)) {
            return 1;
        }
    }
    
    else if (comparison == BATTLE_AI_COMPARE_EQUAL && (entity->flags & (1 << (statusBitIndex - BATTLE_PERSISTENT_STATUS_BIT_COUNT)))) {
        return 1;
    } 
    
    else if (comparison == BATTLE_AI_COMPARE_NOT_EQUAL && !(entity->flags & (1 << (statusBitIndex - BATTLE_PERSISTENT_STATUS_BIT_COUNT)))) {
        return 1;  
    }
        
    
    return 0;
}

s32 TestBattleAiEntityHp(s32 comparison, u32 hpThresholdSpec, BattleEntity* entity) {
    switch (hpThresholdSpec) {
        case 1 ... 9:
            return CompareBattleAiValues(entity->currentHp, comparison, (entity->maxHp / BATTLE_AI_HP_PERCENT_DIVISOR) * hpThresholdSpec);
        
        case BATTLE_AI_HP_QUARTER_SPEC:
            return CompareBattleAiValues(entity->currentHp, comparison, entity->maxHp >> 2);        

        default:
            return CompareBattleAiValues(entity->currentHp, comparison, hpThresholdSpec);
    }
}

s32 CountBattleAiEntityConditionMatch(s32 comparison, s32 conditionValue, s32 matchCount, s32 entitySlotIndex, s32 useStatusCondition) {
    if (useStatusCondition != 0 && conditionValue == 0) {
        if (g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) {
            BattleEntity* entity = &g_battleSystem.entities[entitySlotIndex];
            matchCount += TestBattleAiEntityStatus(comparison, conditionValue, entity);
        }
        
        return matchCount;
    }

    else if (g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE) {
        if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
            BattleEntity* entity = &g_battleSystem.entities[entitySlotIndex];
            if (useStatusCondition == 0) {
                matchCount += TestBattleAiEntityHp(comparison, conditionValue, entity);
            } 
            
            else {
                matchCount += TestBattleAiEntityStatus(comparison, conditionValue, entity);
            }      
        }
    }
    
    return matchCount;
}

s32 TestBattleAiGroupCondition(s32 targetGroup, s32 comparison, s32 conditionValue, s32 useStatusCondition) {
    s32 matchCount;
    s32 entityComparison;
    s32 entitySlotIndex;
    
    entityComparison = 0;
    if (useStatusCondition == 0) {
        entityComparison = comparison;
    }
    
    matchCount = 0;
    switch(targetGroup) {
        case BATTLE_AI_TARGET_GROUP_PARTY:
            for (entitySlotIndex = 0; entitySlotIndex < BATTLE_PARTY_SLOT_COUNT; entitySlotIndex++) {
                matchCount = CountBattleAiEntityConditionMatch(entityComparison, conditionValue, matchCount, entitySlotIndex, useStatusCondition);
            }
            break;

        case BATTLE_AI_TARGET_GROUP_ENEMIES:
            for (entitySlotIndex = BATTLE_PARTY_SLOT_COUNT; entitySlotIndex < (s32)(sizeof(g_battleSystem.entities) / sizeof(g_battleSystem.entities[0])); entitySlotIndex++) {
                matchCount = CountBattleAiEntityConditionMatch(entityComparison, conditionValue, matchCount, entitySlotIndex, useStatusCondition);
            }
            break;

        default:
            for (entitySlotIndex = 0; entitySlotIndex < (s32)(sizeof(g_battleSystem.entities) / sizeof(g_battleSystem.entities[0])); entitySlotIndex++) {
                if (g_battleSystem.entities[entitySlotIndex].comFileId == targetGroup) {
                    matchCount = CountBattleAiEntityConditionMatch(entityComparison, conditionValue, matchCount, entitySlotIndex, useStatusCondition);
                }
            }
            break;
    }
    
    if (useStatusCondition == 0) {
        return matchCount != 0;
    }
    
    if (matchCount == 0) {
        return comparison != 0;
    }
    
    return comparison == 0;
}

s32 AccumulateLivingBattlePartyStatusCount(s32 statusBitIndex, s32 matchingPartyCount, s32 partySlotIndex) {
    if (g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) {
        if ((g_battleSystem.entities[partySlotIndex].status & STATUS_KO)) {
            return matchingPartyCount;
        }

        matchingPartyCount += TestBattleAiEntityStatus(BATTLE_AI_COMPARE_EQUAL, statusBitIndex, &g_battleSystem.entities[partySlotIndex]);
    }

    return matchingPartyCount;
}

s32 TestAllLivingBattlePartyMembersHaveStatus(s32 statusBitIndex) {
    s32 matchingPartyCount;
    s32 livingPartyCount;
    s32 partySlotIndex;

    matchingPartyCount = 0;
    livingPartyCount = 0;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if ((g_battleSystem.entities[partySlotIndex].controlFlags & CTRL_ACTIVE) && !(g_battleSystem.entities[partySlotIndex].status & STATUS_KO)) {
            livingPartyCount++;
        }
    }

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        matchingPartyCount = AccumulateLivingBattlePartyStatusCount(statusBitIndex, matchingPartyCount, partySlotIndex);
    }

    return matchingPartyCount == livingPartyCount;
}

void RestoreBattleAiActorHp(s32 actorSlotIndex) {
    BattleEntity *actor;

    actor = ResolveBattleAiEntityReference(BATTLE_AI_TARGET_SELF, actorSlotIndex);
    actor->currentHp = actor->maxHp;
}

void AdjustBattleAiActorHp(s32 actorSlotIndex, s16 hpAdjustment) {
    BattleEntity *actor;

    actor = ResolveBattleAiEntityReference(BATTLE_AI_TARGET_SELF, actorSlotIndex);
    actor->currentHp += hpAdjustment;
}

void DisplayBattleDialogueTask(s32 taskIndex) {
    TaskEntry *taskEntry;

    taskEntry = &g_battleSystem.taskData[taskIndex];
    QueueBattleMessageCommand(taskEntry->dialogueText, 30, BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE, 128, 0);
    taskEntry->done = 1;
}

void QueueBattleDialogueTask(u8 *text) {
    TaskEntry *task = &g_battleSystem.taskData[AllocateBattleLogicTask(&DisplayBattleDialogueTask)];
    task->dialogueText = CopyBattleDialogueToRingBuffer(text);
}

void UpdateDelayedBattleDialogueTask(s32 taskIndex) {
    TaskEntry *taskEntry = &g_battleSystem.taskData[taskIndex];

    if (taskEntry->timer == 0) {
        QueueBattleMessageCommand(taskEntry->dialogueText, 30, BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE, 240, 0);
        taskEntry->done = 1;
    }

    taskEntry->timer--;
}

void QueueDelayedBattleDialogueTask(u8 *text, u16 delayFrames) {
    TaskEntry *taskEntry;

    taskEntry = &g_battleSystem.taskData[AllocateBattleLogicTask(UpdateDelayedBattleDialogueTask)];
    taskEntry->dialogueText = CopyBattleDialogueToRingBuffer(text);
    taskEntry->timer = delayFrames;
}


void ActivateBattleAiEnemyEntity(s16 entitySlotIndex) {
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_AI_ENTITY_ACTION_DISABLED;
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_INITIALLY_HIDDEN;

    RefreshBattleTargetMasksIncludingKo();
    QueueBattleAiScriptEvent(entitySlotIndex, BATTLE_AI_SCRIPT_INITIALIZATION, BATTLE_AI_QUEUE_DEFAULT_PATH);
}

static void UpdateBattleActionDelayTask(s32 taskIndex) {
    TaskEntry *task;

    task = &g_battleSystem.taskData[taskIndex];
    if (task->timer == 0) {
        g_battleSystem.atbUpdatesEnabled = 1;
        g_battleSystem.actionUpdatesSuspended = 0;
        task->done = 1;
        return;
    }
    

    g_battleSystem.atbUpdatesEnabled = 0;
    g_battleSystem.actionUpdatesSuspended = 1;
    task->timer--;
}

void QueueBattleActionDelay(s32 durationFrames) {
    TaskEntry *task = &g_battleSystem.taskData[AllocateBattleLogicTask(UpdateBattleActionDelayTask)];
    
    task->timer = durationFrames;
}

s32 FindFreeBattleEnemyEntitySlot(void) {
    s32 enemySlotIndex;

    for (enemySlotIndex = BATTLE_PARTY_SLOT_COUNT; enemySlotIndex < BATTLE_ENTITY_SLOT_COUNT; enemySlotIndex++) {
        if (!(g_battleSystem.entities[enemySlotIndex].controlFlags & CTRL_ACTIVE)) {
            return enemySlotIndex;
        }
    }
        
    return BATTLE_AI_INVALID_SLOT;
}

void FinishBattleFormationEnemySpawn(s16 unusedEntitySlotIndex) {
    u8 entitySlotIndex;
    u8 formationSlotIndex;

    formationSlotIndex = g_battleSystem.pendingEnemySpawnFormationSlotIndex;
    entitySlotIndex = g_battleSystem.pendingEnemySpawnEntitySlotIndex;
    InitializeBattleEnemyEntity(entitySlotIndex, g_battleSystem.formation.enemyLevelSpecs[formationSlotIndex], g_battleSystem.formation.modelIds[formationSlotIndex]);
    RefreshBattleEnemyLevelStats(entitySlotIndex);

    if (TestBattleFormationMaskBit(g_battleSystem.formation.hiddenEnemyMask, (BATTLE_FORMATION_SLOT_COUNT - 1) - formationSlotIndex) != 0) {
        g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_INITIALLY_HIDDEN;
    }
    
    if (TestBattleFormationMaskBit(g_battleSystem.formation.untargetableEnemyMask, (BATTLE_FORMATION_SLOT_COUNT - 1) - formationSlotIndex) != 0) {
        g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_ENTITY_CONTROL_FLAG_UNTARGETABLE;
    }
    
    if (TestBattleFormationMaskBit(g_battleSystem.formation.unk05, (BATTLE_FORMATION_SLOT_COUNT - 1) - formationSlotIndex) != 0) {
        g_battleSystem.entities[entitySlotIndex].controlFlags |= BATTLE_AI_ENTITY_ACTION_DISABLED;
    }
    
    ClearBattleEnemyDrawOptionFlags(entitySlotIndex);
    PopulateBattleEnemyDrawOptions();
    RequestBattleDrawOptionCacheRefresh();
    QueueBattleFormationEnemyInitialization(entitySlotIndex, formationSlotIndex);
}

void ResumeBattleActionUpdatesAndEndChecks(void) {
    g_battleSystem.atbUpdatesEnabled = 1;
    g_battleSystem.battleEndCheckDeferred = 0;
    g_battleSystem.actionUpdatesSuspended = 0;
}

void SuspendBattleActionUpdatesAndEndChecks(void) {
    g_battleSystem.atbUpdatesEnabled = 0;
    g_battleSystem.battleEndCheckDeferred = 1;
    g_battleSystem.actionUpdatesSuspended = 1;
}

void QueueBattleEnemyDialogueForFrames(s32 entitySlotIndex, s32 messageIndex, s32 displayFrames) {
    BattleEnemyAiSection *enemyAiSection;
    u16 *messageOffsets;
    u8 *messageData;

    enemyAiSection = *g_battleSystem.entities[entitySlotIndex].enemyAiSection;
    messageOffsets = GET_OFFSET(u16, enemyAiSection, enemyAiSection->messageOffsetsOffset);
    messageData = GET_OFFSET(u8, enemyAiSection, enemyAiSection->messageDataOffset);
    QueueBattleMessageCommand(
        CopyBattleDialogueToRingBuffer(ResolveBattleAiMessage(messageOffsets[messageIndex], messageData)),
        displayFrames,
        BATTLE_MESSAGE_PRIORITY_DIALOGUE_OR_NOTICE,
        BATTLE_ENEMY_DIALOGUE_QUEUE_PRIORITY,
        BATTLE_ENEMY_DIALOGUE_NO_ICON
    );
}

void QueueBattleEnemyDialogue(s32 entitySlotIndex, s32 messageIndex) {
    QueueBattleEnemyDialogueForFrames(entitySlotIndex, messageIndex, BATTLE_ENEMY_DIALOGUE_DEFAULT_FRAMES);
}
