#ifndef BC_OBJECT3_H
#define BC_OBJECT3_H

void ClearBattlePartyTurnReadiness(s32);

void ResetBattlePartyTurnAndAtb(s32);

void UpdateBattleGfSummonForStatus(s32, u16, s32);

void ApplyBattlePartyMemberStatusChanges(s32, u16, s32);

void ResetBattleEntityAtbAndQueuedActions(s32);

void ClearBattleSlotIfKoOrEjected(s32);

void ApplyBattleSummonHpDamage(s32, s32, s32, BattleCharData*, s32);

void ApplyBattlePartyHpChange(s32, s32, s32, BattleCharData*, s32);

void ApplyBattlePartyHpResult(s32, s32, u16, s32, s32);

void CommitBattleTargetHpAndStatus(s32, s32, s32, u16, s32, s32);

struct BattleTargetEffectResult;
void CommitBattleActionTargetResults(struct BattleTargetEffectResult *targetResult);

void RecordBattlePartyKillAndKoCounts(s32, s32, s32);

s32 CalculateBattleStatusCrisisWeight(s32 partySlotIndex);

s32 CountKnockedOutBattlePartyMembers(void);

s32 RollBattlePartyCrisisLevel(s32);

s32 RollBattleRenzokukenFinisherChance(s32);

void RefreshBattlePartyLimitBreakAvailability(s32);

void RefreshBattleHpThresholdFlags(s32 entitySlotIndex, s32 currentHp, u16* persistentStatus);

void UpdateBattleKoOrHpThresholdFlags(s32 entitySlotIndex, s32 currentHp, u16* persistentStatus);

void ClearBattlePetrifyConflictingStatuses(s32 entitySlotIndex);

void ClearBattleInvincibilityConflictingStatuses(s32 entitySlotIndex);

void ClearBattleStatusesOnDefeat(s32 entitySlotIndex);

void SetBattleEnemyDeathEffectFlag(s32 targetSlotIndex);

void ApplyBattleTargetHpAndStatusResult(
    s32 targetSlotIndex, s32 hpAmount, u8 *outcomeFlags, u8 *effectFlags,
    s32 attackerSlotIndex, s8 *hitAnimationId, u16 *appliedPersistentStatus,
    s32 *appliedBattleStatus, s32 isSecondaryResult
);

s32 ResolveBattleBokoAttack(u16* abilityId);

s32 PrepareBattleMiniMogDance(void);

u8 GetDuelStartSequenceIndex(s32 actorSlotIndex);

u16 RollBattleRenzokukenEffectId(BattleEntityData* enemyData, s32 actorSlotIndex);

s32 SelectAvailableBattleLimitBreakIndex(s32 level, s32 availableMask);

s32 HasBattleMagicForCast(s32 actorSlotIndex, s32 magicId);

void StartIrvineShotForCurrentActor(void);

void StartDuelForCurrentActor(void);

void RefreshCurrentDuelMoveChoices(void);

void SetBattleQueuedFollowUpAction(s32 actorSlotIndex, s32 commandId, s32 abilityId, s32 secondaryAbilityId, s32 targetMask);

s32 IsBattleEnemyDrawOption(s32 enemyEntitySlotIndex, s32 magicOrGfId);

void ResetBattleActionQueueIndices(void);

/* The action queue supplies an unused trailing word at one retail call site. */
s32 PrepareBattleAction(s32 actorSlotIndex, u8 commandId, u16 abilityId, u8 secondaryAbilityId,
                        u8 commandParameter, u16 targetMask, u8 animationSequenceId, ...);

void SetBattleActionFailure(u8*, u8*, u16*, u16*);

void SetBattleActionFailureWithMessage(s32, u8*, u8*, u16*, u16*);

void SetPendingBattleActionMessage(u8*);

void SetPendingBattleActionMessageById(s32);

void CancelBattleGfSummon(s32 partySlotIndex);

void FinishBattleGfSummonCountdown(u32 partySlotIndex, s32 unusedGfAbilityId, TaskEntry *task, BattleCharData *character);

void UpdateBattleGfSummonCountdownTask(s32 taskSlotIndex);

void StartBattleGfSummonCountdown(s16 summonDelay, s32 partySlotIndex, s32 commandId, s32 gfAbilityId, s32 requestedTargetMask);

u16 SelectRandomBattleTargetOnMaskedSide(u16 sideTargetMask);

s32 CountBattleHitsForTarget(u32 targetSlotIndex, s32 hitCount);

void InitializeBattleRemainingHitCounts(s32 hitCount);

void UnpackBattleActionTargetMask(u16 packedTargetMask);

void BuildBattleActionHitTargetMasks(u16 packedTargetMask, s32 hitCount);

void ProcessBattleActionHitTargets(u16 packedTargetMask);

void FinalizeBattleActionTargetResultCount(s32 targetResultCount);

u16 BuildBattleTargetGroupMask(u16 requestedTargetMask, u32 includeKnockedOutParty);

u16 FilterOrReplaceBattleTargetMask(u16 requestedTargetMask, u32 includeKnockedOutParty);

u16 FindBattleFallbackTargetMask(u16 validTargetMask, u16 requestedTargetMask, u16 targetSideMask);

u8 WriteBattleMaskBitIndices(u32 mask, u8 *bitIndices);

s32 CanContinueBattleActionCasts(void);

s32 TryProcessBattleActionTargetHit(s32 targetSlotIndex, s32 includeKnockedOutParty);

void AppendBattleActionResult(s32 targetSlotIndex);

void UpdateBattleAtbLogic(void);

void InitializeBattleEntityAtb(s32 entitySlotIndex);

void RollBattleEntityStartingAtb(u32 entitySlotIndex);

void ClearBattleEntityAtb(s32 entitySlotIndex);

void SyncBattlePartyAtb(s32 entitySlotIndex);

void ReleaseActiveBattleActionQueueSlot(s32 queueSlotIndex);

s32 CountBattleQueuedActionsForActor(s32 actorSlotIndex);

void RemoveBattleQueuedActionsForActor(s32 actorSlotIndex);

void ClearBattleQueuedActionSlot(s32 actionSlotIndex, s32 queueIndex);

void QueueBattleAiScriptEvent(s32 actorSlotIndex, s16 aiScriptType, s32 queuePath);

void PrepareBattlePendingAction(s32 actorSlotIndex, s32 commandId, s32 abilityId,
                                s32 secondaryAbilityId, u16 targetMask, s32 commandParameter,
                                BattlePendingAction *pendingAction);

void QueuePendingBattleEnemyAiTurnScripts(void);

void QueuePendingBattlePartyActions(BattlePendingAction *pendingActions);

void PrepareBattleCommandPendingActions(s32 actionSlotIndex, s32 partySlotIndex, s32 commandId, s32 commandArgument, u16 targetMask);

#endif /* BC_OBJECT3_H */
