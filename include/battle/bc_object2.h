#ifndef BC_OBJECT2_H
#define BC_OBJECT2_H

enum {
    BATTLE_STATUS_DEFEND_INDEX = 19,
    BATTLE_STATUS_DEFEND = 1 << BATTLE_STATUS_DEFEND_INDEX,
    BATTLE_STATUS_BACK_ATTACKED_INDEX = 23,
    BATTLE_STATUS_BACK_ATTACKED = 1 << BATTLE_STATUS_BACK_ATTACKED_INDEX
};

enum BattleResistanceIndex {
    BATTLE_RESISTANCE_KO = 0,
    BATTLE_RESISTANCE_POISON = 1,
    BATTLE_RESISTANCE_PETRIFY = 2,
    BATTLE_RESISTANCE_DARKNESS = 3,
    BATTLE_RESISTANCE_SILENCE = 4,
    BATTLE_RESISTANCE_BERSERK = 5,
    BATTLE_RESISTANCE_ZOMBIE = 6,
    BATTLE_RESISTANCE_SLEEP = 8,
    BATTLE_RESISTANCE_HASTE = 9,
    BATTLE_RESISTANCE_SLOW = 10,
    BATTLE_RESISTANCE_STOP = 11,
    BATTLE_RESISTANCE_REGEN = 12,
    BATTLE_RESISTANCE_REFLECT = 15,
    BATTLE_RESISTANCE_CURSE = 17,
    BATTLE_RESISTANCE_DOOM = 18,
    BATTLE_RESISTANCE_PETRIFYING = 20,
    BATTLE_RESISTANCE_FLOAT = 21,
    BATTLE_RESISTANCE_CONFUSE = 22,
    BATTLE_RESISTANCE_DRAIN = 23,
    BATTLE_RESISTANCE_EJECT = 24,
    BATTLE_RESISTANCE_VITALITY_ZERO = 32
};

enum {
    BATTLE_STATUS_RESISTANCE_NORMAL = 100,
    BATTLE_STATUS_RESISTANCE_IMMUNE = 200
};

u16 ResolveBattleRenzokukenFinisherTargetMask(s32, u16);

u16 GetBattleGfTargetMask(s32 gfEntityId);

void ResolveRenzokukenMultiHitFinisher(void);

void ResolveRenzokukenFinisherPerTarget(void);

s32 IsBattlePhysicalAttackBlocked(s32 targetSlotIndex);

s32 IsBattlePhysicalAttackGuaranteedHit(s32 attackerSlotIndex, s32 targetSlotIndex);

void RollBattlePhysicalAttackCriticalHit(s32 attackerSlotIndex, s32 targetSlotIndex);

s32 CheckBattlePhysicalAttackHit(s32 attackerSlotIndex, s32 targetSlotIndex);

s32 GetReconciledBattleStatusBits(s32 previousBattleStatus, s32 *battleStatus, s32 statusMask);

void ReconcileBattleStatusChanges(s32 previousBattleStatus, s32 *battleStatus);

s32 TryApplyBattlePersistentStatus(s32, u16*, s32*, s32);

s32 TryApplyBattleStatus(s32, s32, s32*, u32);

s32 TryApplyBattleAttackStatus(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 resistanceIndex, s32 statusFlag,
                               s32 isBattleStatus, s32 attackStat, s32 defenseStat, s32 statusAccuracy);

s32 GetBattleEntityEffectiveDefense(s32 entitySlotIndex, s32 defenseType);

u8 ApplyBattleAttackStatusesOnFinalHit(s32 attackerSlotIndex, s32 targetSlotIndex, s32 damageCategory);

u8 GetBattleAttackElementIndex(u16);

s32 GetBattleTargetElementDefense(s32, s32);

s32 ResolveBattleDrainPolarity(s32, s32, s32);

s32 CapBattleDamage(s32);

void CalculateBattleDrainResult(s32 attackerSlotIndex, s32 targetSlotIndex, s32 damage);

void ApplyBattleThunderRetaliation(s32, s32, s32);

void ResolveBattleDamageSideEffects(s32, s32, s32, s32, s32);

void ApplyPendingBattleInventoryChange(s32);

void ProcessBattleMug(s32 actorSlotIndex, s32 targetSlotIndex);

void ClearBattleBackAttackStatusIfPhysical(s32);

s32 ApplyBattlePhysicalDamageModifiers(s32, s32, s32, s32);

s32 GetBattleDamageRandomMultiplier(void);

s32 CalculateBattlePhysicalDamage(s32, s32, s32, u32);

s32 ResolveBattlePhysicalAttackDamage(s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower, s32 damageType);

s32 CalculateBattleGunbladeAttackDamage(s32 attackerSlotIndex, s32 targetSlotIndex, s32 attackPower);

s32 NormalizeBattleRecoveryAmount(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 recoveryAmount);

void ResolveBattleRecoveryStatusRemoval(s32 targetSlotIndex, s32 recoveryPower,
    u16 persistentStatusMask, u32 temporaryStatusMask);

s32 CalculateBattleMagicRecovery(s32 actorSlotIndex, s32 targetSlotIndex, s32 recoveryPower, s32 recoveryMode);

s32 CalculateBattleRolledRecovery(s32 actorSlotIndex, s32 targetSlotIndex, s32 recoveryPower, s32 recoveryMode);

void QueueBattleEnemyLevelChangeMessage(s32 newLevel, s32 previousLevel, s32 isLevelIncrease, s32 targetSlotIndex);

s32 TryChangeBattleEnemyLevel(s32 unusedActorSlotIndex, s32 targetSlotIndex, s32 levelMultiplier,
                              s32 isLevelIncrease);

s32 RollBattleRandomRewardItemId(void);

s32 QueueBattleRandomItemReward(void);

s32 MarkBattleMoogleDanceHealingPending(s32, s32);

void ApplyPendingBattleMoogleDanceHealing(s32);

s32 PrepareBattleCardCommand(s32 targetSlotIndex);

void ApplyBattleCardCommandResult(s32 unusedActorSlotIndex, s32 targetSlotIndex);

s32 TrySelectBattleDevourEntry(s32 targetSlotIndex);

s32 ResolveBattleDevourAttempt(s32 attackerSlotIndex, s32 targetSlotIndex, s32 unusedAttackPower);

void ApplyBattleDevourStatBonuses(s32 partySlotIndex, s32 devourEntryIndex);

s32 ApplyBattleDevourHpEffect(s32 actorSlotIndex, s32 recipientSlotIndex);

s32 GetBattleEnemyDrawQuantityPenalty(s32 entitySlotIndex, s32 magicId);

s32 GetBattleMagicDrawResistance(s32 magicId);

s32 RollBattleDrawQuantity(s32 actorSlotIndex, s32 targetSlotIndex, s32 magicId);

void FinalizeBattleTargetHitAnimation(void);

s32 IsBattleGunbladeTriggerTimingSuccessful(s32 triggerTiming);

void ResolveBattleActionHitForTarget(s32 targetSlotIndex);

void StoreBattlePartyMemberStatusFlags(s32, u16, s32);

void RefreshBattlePartyCommandsForSilence(s32);

#endif /* BC_OBJECT2_H */
