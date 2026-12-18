#ifndef BC_OBJECT6_H
#define BC_OBJECT6_H

enum BattleMugResult {
    BATTLE_MUG_FAILED = 0,
    BATTLE_MUG_SUCCESS = 1,
    BATTLE_MUG_UNAVAILABLE = 2
};

s32 ApplyBattleAiActionTargetModifiers(s32 commandId, s32 abilityId, u16 targetMask);

u8 PrepareBattleAiMagicTheft(s32 actorSlotIndex);

void QueueBattleAiMagicTheftQuantityMessage(s32 stolenSpellCount);

void QueueBattleAiTakeAllMagicMessage(s32 targetPartySlotIndex);

s32 QueueBattleFormationEnemySpawn(s32 formationSlotIndex, s32 entitySlotIndex);

s16 ReadBattleAiScriptSignedHalfword(const u8 *scriptCursor);

void ExecuteBattleEnemyAiScript(s32 actorSlotIndex, u8 *scriptCursor, u8 *messageData, u16 *messageOffsets);

void DispatchBattleEntityAiScriptEvent(s32 actorSlotIndex, s32 aiScriptType);

void MarkBattleEntityUntargetableAndKo(s32 entitySlotIndex);

void DeactivateBattleEntity(s32 entitySlotIndex);

u8 *CopyBattleEnemyAiMessageToRingBuffer(s32 entitySlotIndex, s32 messageIndex);

void QueuePendingBattleActionMessage(void);

void ProcessNextBattleActionQueueSlot(void);

s32 ResolveQueuedBattleActionCastCount(BattleQueuedAction *queuedAction);

s32 ShouldSkipQueuedBattleFollowUpAction(s32 actorSlotIndex, s32 queueActionIndex);

s32 ExecuteQueuedBattleAction(s32 queueSlotIndex, s32 queueActionIndex);

s32 GetBattleItemMenuCount(s32 itemId);

void ClearBattleInventoryItem(s32 itemId);

void ReleaseBattleItemReservations(s32 actorSlotIndex);

void QueueBattleActionEffectAndMessage(s32 actionEntryIndex);

s32 BuildBattleLivingTargetMask(void);

s32 BuildBattleTargetMaskIncludingKoEnemies(void);

s32 BuildBattleTargetMaskIncludingKoParty(void);

void RefreshBattleTargetMasksIncludingKo(void);

s32 FindFirstActiveBattlePartySlot(void);

s32 FindFirstUndefeatedBattlePartySlot(void);

s32 FindFirstUndefeatedBattleEnemySlot(void);

void UpdateBattleEscapeAttemptFromInput(void);

void TryQueueBattleEscapeSequence(void);

void TryQueueBattleTimeUp(void);

void TryQueueBattleAiGameOver(void);

void TryQueueBattlePartyDefeat(void);

void TryQueueBattleVictory(void);

void PrepareBattleSoftReset(void);

s32 RollBattleEnemyLootSlot(void);

void TryAddBattleEnemyItemDrop(s32 entitySlotIndex);

void TryAddBattleEnemyCardDrop(s32 entitySlotIndex);

s32 RollBattleMugReward(s32 entitySlotIndex, u8* itemId, u8* quantity, s32 actorSpeed);

#endif /* BC_OBJECT6_H */
