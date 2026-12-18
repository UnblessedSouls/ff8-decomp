#ifndef BC_OBJECT1_H
#define BC_OBJECT1_H

#include "battle.h"
#include "battle/bc_object10.h"

enum {
    BATTLE_DAMAGE_CAP = 9999
};

enum {
    BATTLE_CD_READ_UNCOMPRESSED = 0,
    BATTLE_CD_READ_COMPRESSED = 1
};

void RunBattleLoop(void);

void UpdateBattleEndTimer(void);

void InitializeBattleDisplayAndUi(void);

void InitializeBattle(void);

void QueueBattleInitialEntitySetup(void);

void BeginBattleUpdatePhase(void);

void QueueBattleEnemyInitializationAiScripts(void);

u32 IsBattlePaused(void);

u32 IsBattlePauseAllowed(void);

void WaitForBattleUnpauseAndUpdateFrame(void);

void QueueBattleStageOverlayLoad(void);

void QueueBattleDisplayAndStageFadeIn(void);

void ShowBattleCountdownIfEnabled(void);

void QueueBattleEnemyModelLoad(s32 entitySlotIndex, s32 formationSlotIndex);

void QueueBattleEnemyModelLoads(void);

s32 TestBattleFormationMaskBit(s32 formationMask, s32 slotBitIndex);

void QueueBattleFormationEnemyInitialization(s32 entitySlotIndex, s32 formationSlotIndex);

void QueueBattleInitialEnemyFormation(void);

void QueueBattleEntityInitialization(s32 entitySlotIndex);

void QueueBattlePartyPlacement(void);

void QueueBattlePartyMemberModelLoad(s32 partySlotIndex);

void QueueBattlePartyModelLoads(void);

void UpdateBattleEndTransitionTask(s32 taskIndex);

void LockBattleActionsAndDisableUi(void);

void StartBattleEndTimer(void);

void QueueBattleEscapeStanceChange(void);

void QueueBattleActionCallback(void (*callback)(void));

void QueueBattleStatusModelRefresh(s32 slotIndex);

void SnapshotBattleEntityModelStatuses(s32 entitySlotIndex);

void QueueBattleStatusModelFlagChange(s32 slotIndex, s32 isBattleStatus, s32 statusIndex, s32 enabled);

void FadeBattleMusicOutIfAllowed(s32 fadeDuration);

s32 NextBattleRandomByte(void);

void SeedBattleRandomCursors(s32 seed);

void ResetBattleTaskLinks(TaskLink *links, u8 *headIndex, s32 linkCount);

u8 FindBattleTaskTailLinkIndex(TaskLink *links, s32 linkCount);

s32 FindBattleTaskHeadLinkIndex(TaskLink *links, s32 linkCount);

u32 AllocateBattleTaskLink(TaskLink *links, u8 *headIndex, s32 linkCount);

void ReleaseBattleTaskLink(u8 slotIndex, TaskLink *links, u8 *headIndex);

void ResetBattleLogicTasks(void);

void RunBattleLogicTasks(void);

void ReleaseCompletedBattleLogicTasks(void);

void GetBattleResourceDiscLocation(s32 resourceIndex, u32 *sector, u32 *fileSize);

void StartBattleResourceRead(s32 resourceIndex, u8 *destination, s32 compressed, BattleResourceReadCallback completion);

void CompleteBattleResourceRead(void);

void UpdateBattleLoopCdRead(void);

void UpdateBattleCdRead(void);

void ReadBattleFormationRecord(u16 encounterId, BattleFormationRecord *formation);

s32 RollBattleScaledChance(s32 chance, s32 chanceScale);

s32 RollBattleChance(s32 chance, s32 chanceScale);

s32 GetBattleRandomInclusive(s32 maximum);

s32 ClampBattleTargetHpAmount(s32 hpAmount, s32 targetSlotIndex);

void AdjustInnateBattleEnemyStatusMasks(s32 entitySlotIndex, u16* statusMask, s32* battleFlagsMask, s32 keepInnateFlags);

void RemoveBattleEntityStatuses(s32 entitySlotIndex, s32 persistentStatusRemovalMask, s32 temporaryStatusRemovalMask);

u16 ResolveBattleDuelFinisherTargetMask(s32 moveId, u16 selectedTargetMask);

#endif /* BC_OBJECT1_H */
