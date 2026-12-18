#ifndef BC_OBJECT4_H
#define BC_OBJECT4_H

#include "battle.h"
#include "common.h"

enum {
    BATTLE_AI_TARGET_GROUP_PARTY = 200,
    BATTLE_AI_TARGET_GROUP_ENEMIES = 201
};

enum {
    BATTLE_AI_TARGET_FILTER_MALE = 200,
    BATTLE_AI_TARGET_FILTER_FEMALE = 201,
    BATTLE_AI_TARGET_FILTER_HIGHEST_CURRENT_HP = 203,
    BATTLE_AI_TARGET_FILTER_LOWEST_CURRENT_HP = 204,
    BATTLE_AI_TARGET_FILTER_HIGHEST_STAT_BASE = 205,
    BATTLE_AI_TARGET_FILTER_LOWEST_STAT_BASE = 213,
    BATTLE_AI_TARGET_FILTER_LOWEST_STAT_LAST = 220,
    BATTLE_AI_TARGET_FILTER_HIGHEST_ELEMENTAL_DEFENSE_BASE = 221,
    BATTLE_AI_TARGET_FILTER_LOWEST_ELEMENTAL_DEFENSE_BASE = 229,
    BATTLE_AI_TARGET_FILTER_LOWEST_ELEMENTAL_DEFENSE_LAST = 236
};

enum {
    BATTLE_UI_COMMAND_PARTY_MEMBER_READY = 0x11,
    BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY = 0x12,
    BATTLE_UI_COMMAND_ENABLE_TASKS = 0x40,
    BATTLE_UI_COMMAND_DISABLE_TASKS = 0x41,
    BATTLE_UI_COMMAND_REQUEST_HUD_DISPLAY = 0x50,
    BATTLE_UI_COMMAND_PRIORITY_DEFAULT = 0x80
};

enum {
    IRVINE_SHOT_ACTION_FIRE = 0,
    IRVINE_SHOT_ACTION_FINISH = 1
};

extern s32 g_battleAiTargetComparisonFirstSlot;
extern s32 g_battleAiTargetComparisonEndSlot; /* Exclusive upper bound. */

s32 GetBattleInventoryItemCount(s32 itemId);

void PrepareBattleGfAction(s32 partySlotIndex, s32 commandId, s32 gfId, u16 targetMask);

void PrepareBattlePrimaryPendingAction(s32 partySlotIndex, s32 commandId, s32 abilityId, s32 commandParameter,
                                       s32 secondaryAbilityId, u16 targetMask);

void RequestBattleEntityTurn(s32 entitySlotIndex);

void QueueBattlePartyMemberNotReady(s32 entitySlotIndex);

void QueueBattleUiTaskDisable(void);

union BattleActionQueueArguments;
union BattleActionQueueArguments *EnqueueBattleUiCommand(s32 partySlotIndex, s32 commandId, s32 priority, u32 commandData);

void QueueBattleUiCommand(s32 entitySlotIndex, s32 commandId, s32 priority, s32 commandData);

s32 IsBattleAtbUpdateActive(void);

void FinalizeBattleGfSummonResults(u16 boostPercent);

void SetBattleGunbladeTriggerResult(s16 completedTriggerCount, s16 triggerCount, s16 triggerTiming, s16 nominalEndTiming);

void ResolvePendingBattleGunbladeTriggerHit(void);

void QueueIrvineShotAction(s32 action, u16 targetMask);

void SetPendingDuelSequence(u8 sequenceIndex);

void FinishBattleDuelSequence(void);

void ProcessPendingDuelSequence(void);

void ActivateBattleFormationSlotIfMasked(s32 formationSlotIndex);

void RefreshBattleFormationSlotActivity(void);

void QueueBattleOpeningFormationNotice(void);

void InitializeBattleOpeningFormation(void);

s32 CalculateAverageBattlePartyLevel(void);

s32 RollBattlePartyScaledEnemyLevel(void);

s32 RollBattleEnemyLevelCappedAt65(void);

s32 RollBattleEnemyLevelModuloScaledLevel(void);

s32 RollBattleRandomEnemyLevel(void);

s32 ApplyBattleEnemyLevelBonus(s32);

s32 ApplyBattleEnemyLevelLimit(s32);

s32 DecodeBattleEnemyLevelSpec(s32);

s32 ResolveBattleEnemyLevel(s32 levelSpec);

void ResetBattleEntityAiTracking(BattleEntity *entity);

void ClearBattleEntityLocalAiVariables(BattleEntity *entity);

void CopyBattlePartyCombatStatsToEntity(s32 partySlotIndex);

void InitializeBattlePartyEntity(s32 partySlotIndex);

s32 IsBattleMagicKnown(s32);

void MarkBattleMagicKnown(s32);

void MarkBattlePartyStockedMagicKnown(void);

void InitializeBattleParty(void);

void SyncBattlePartyCurrentHp(void);

void RefreshBattlePartyAndDrawOptions(void);

u8 GetBattlePartyWeaponTier(s32 partySlotIndex);

u8 GetBattlePartyModelVariant(s32 partySlotIndex);

s32 GetBattleEnemyCameraScriptFlags(s32 entitySlotIndex);

s32 GetBattleEnemyDeathAiScriptFirstOpcode(s32 entitySlotIndex);

void InitializeBattleFormationEnemies(void);

void SetBattleEnemyLevelTier(s32 entitySlotIndex, s32 enemyLevel);

s32 CalculateBattleEnemyMaxHp(s32 enemyLevel, BattleEntityData *enemyData);

s32 CalculateBattleEnemyBaseStat(s32 enemyLevel, BattleEntityData *enemyData, s32 statIndex);

u8 GetBattleEnemyStatusResistance(BattleEntityData *enemyData, s32 statusIndex);

s32 GetBattleEnemyElementDefense(BattleEntityData *enemyData, s32 elementIndex);

void InitializeBattleEnemyEntity(s32 entitySlotIndex, s32 levelSpec, s32 modelId);

s32 CalculateBattleEnemyModifiedStat(BattleEnemyRuntimeEntry *enemyEntry, BattleEntityData *enemyData, BattleEntity *entity, s32 statIndex);

void RecalculateBattleEnemyStats(s32 entitySlotIndex);

void RefreshBattleEnemyLevelStats(s32 entitySlotIndex);

void ClearBattleEntitySlot(s32 entitySlotIndex);

void ClearAllBattleEntitySlots(void);

void RefreshBattleItemMenuTargeting(void);

void PopulateBattleItemMenu(void);

void ClearBattleActionQueue(s32 queueIndex);

void PopulateBattleEnemyDrawOptions(void);

void ClearBattleEnemyDrawOptionFlags(s32 enemySlotIndex);

s32 IsBattleMagicStockUnavailable(s32 partySlotIndex, s32 magicId);

void SetBattleCastCountChoice(BattleCharData *character, s32 choiceIndex, u8 commandId, s32 inheritMagicCommandFlags);

s32 BuildBattleSingleOrDoubleCastChoices(s32 partySlotIndex);

s32 BuildBattleMulticastStatusChoices(s32 partySlotIndex);

void RefreshBattleDrawJunctionMarkers(s32 partySlotIndex, s32 sourceSlotIndex);

void BuildBattleDrawStockAndCastChoices(s32 partySlotIndex, s32 magicOrGfId);

s32 BuildSelphieSlotsMenuEntries(BattleCharData *character);

void RollSelphieSlotsSpellAndCastCount(u8 *spellId, u8 *castCount);

s32 BuildBattleLimitBreakMenuEntries(s32 partySlotIndex);

void ClearBattleExperienceRewards(void);

void ClearBattleRewards(void);

s32 IsItemInBattleMenu(s32 itemId);

void UseBattleAutoPotionItem(s32 actorSlotIndex, s32 itemId);

void TryUseBattleAutoPotion(s32 actorSlotIndex);

u16 ResolveBattleNonJunctionableGfAttackTargetMask(s32 attackId);

u8 *ResolveBattleAiMessage(u16 messageOffset, u8 *messageData);

s32 GetBattleRandomBelow(s32 exclusiveUpperBound);

void ClearSharedBattleAiVariables(void);

s32 GetBattleEntitySlotMask(s32 entitySlotIndex);

s32 SelectRandomBattlePartyTargetMask(void);

s32 SelectRandomBattleEnemyTargetMask(void);

s32 GetBattleLastAttackerTargetMask(s32);

void InvertBattleAiTargetEligibility(void);

void SetBattleAiTargetEligibilityByGender(s32 genderFilter);

void SetBattleAiTargetEligibilityByStatus(s32 statusBitIndex);

void SetBattleAiTargetComparisonRange(s32);

void SetBattleAiTargetEligibilityByExtremeStat(s32, s32);

void SetBattleAiTargetEligibilityByExtremeElementalDefense(s32, s32);

void SetBattleAiTargetEligibilityByExtremeCurrentHp(s32, s32);

void ExcludeInactiveBattleAiTargets(void);

void ExcludeInactiveOrKnockedOutBattleAiTargets(void);

#endif /* BC_OBJECT4_H */
