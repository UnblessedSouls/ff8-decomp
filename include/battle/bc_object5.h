#ifndef BC_OBJECT5_H
#define BC_OBJECT5_H

enum {
    BATTLE_AI_TARGET_SELF = 0xC8,
    BATTLE_AI_TARGET_LAST_ATTACKER = 0xCB,
    BATTLE_AI_LOCAL_VARIABLE_BASE = 0xDC
};

s32 ResolveBattleAiFilteredTargetMask(s32 selectAllMatches, s32 targetGroupOrComFileId, s32 filterComparison, s32 targetFilter);

s32 CountLivingBattleAiTargets(s32 entitySelector);

s32 SelectOtherBattleEnemyTargetMask(s32 actorSlotIndex);

s32 GetAllBattlePartyTargetMask(void);

s32 GetAllBattleEnemyTargetMask(void);

s32 GetAllBattleEntityTargetMask(void);

s32 FindBattleEntitySlotByComFileId(s32 comFileId);

s32 FindLivingBattleEntitySlotByComFileId(s32 comFileId);

BattleEntity *ResolveBattleAiEntityReference(s32 entityReference, s32 actorSlotIndex);

s32 CompareBattleAiValues(s32 leftValue, u32 comparison, u32 rightValue);

s32 TestBattleAiEntityExists(s32 comparison, s32 comFileId);

s32 TestBattleAiEntityAlive(s32 comparison, s32 comFileId);

s32 TestBattleAiLivingPartyMemberByGender(s32 comparison, s32 genderSelector);

s32 TestBattleAiSlotAlive(s32 comparison, s32 entitySlotIndex);

s32 TestBattleAiDrawListHasGf(s32 comparison, s32 enemySlotIndex);

s32 TestBattleAiPartyLockFlag(s32 comparison, s32 flagBitIndex);

s32 TestBattleAiCountdownTimer(s32 comparison);

s32 TestBattleAiBitFlag(s32 flags, s32 comparison, s32 flagBitIndex);

s32 TestBattleAiEntityStatus(s32 comparison, u32 statusBitIndex, BattleEntity* entity);

s32 TestBattleAiEntityHp(s32 comparison, u32 hpThresholdSpec, BattleEntity* entity);

s32 CountBattleAiEntityConditionMatch(s32 comparison, s32 conditionValue, s32 matchCount, s32 entitySlotIndex, s32 useStatusCondition);

s32 TestBattleAiGroupCondition(s32 targetGroup, s32 comparison, s32 conditionValue, s32 useStatusCondition);

s32 AccumulateLivingBattlePartyStatusCount(s32 statusBitIndex, s32 matchingPartyCount, s32 partySlotIndex);

s32 TestAllLivingBattlePartyMembersHaveStatus(s32 statusBitIndex);

void RestoreBattleAiActorHp(s32 actorSlotIndex);

void AdjustBattleAiActorHp(s32 actorSlotIndex, s16 hpAdjustment);

void DisplayBattleDialogueTask(s32);

void QueueBattleDialogueTask(u8 *message);

void UpdateDelayedBattleDialogueTask(s32);

void QueueDelayedBattleDialogueTask(u8 *message, u16 delay);

void ActivateBattleAiEnemyEntity(s16 entitySlotIndex);

void QueueBattleActionDelay(s32 durationFrames);

s32 FindFreeBattleEnemyEntitySlot(void);

void FinishBattleFormationEnemySpawn(s16 unusedEntitySlotIndex);

void ResumeBattleActionUpdatesAndEndChecks(void);

void SuspendBattleActionUpdatesAndEndChecks(void);

void QueueBattleEnemyDialogueForFrames(s32 entitySlotIndex, s32 messageIndex, s32 displayFrames);

void QueueBattleEnemyDialogue(s32 entitySlotIndex, s32 messageIndex);

#endif /* BC_OBJECT5_H */
