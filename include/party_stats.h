#ifndef PARTY_STATS_H
#define PARTY_STATS_H

#include "common.h"
#include "battle.h"

extern void RefreshBattleMagicMenuEntries(s32 slot);
extern void InitializePartyMemberBattleStats(s32 charIdx, s32 slot);
extern void RecalculatePartyMemberBattleStats(s32 charIdx, s32 battleSlot);
extern void RecalculateSingleGfBattleStats(s32 gfIdx);
extern s32 findCommandSlot(BattleCharData *bc, s32 commandId);
extern s32 clampToByte(s32 value);
extern s32 clampToMaxHp(s32 value);
extern void recalcAllGfStats(void);
extern void recalcPartyStats(void);

#endif
