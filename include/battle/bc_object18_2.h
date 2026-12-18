#ifndef BATTLE_BC_OBJECT18_2_H
#define BATTLE_BC_OBJECT18_2_H

#include "common.h"
#include "battle.h"
#include "psxsdk/libgpu.h"

struct BattleUiTask;

/* Retail leaves the fourth argument unset for reserved submenu selectors. */
void InitializeBattleCommandTargetSubmenu();
void UpdateBattleCommandTargetSubmenu(void);

BattleCommandArgument *GetBattleGfList(s32 partySlotIndex);
s32 GetBattleGfSubmenuWidth(s32 partySlotIndex);
u8 *RenderBattleGfSubmenu(P_TAG *orderingTable, u8 *packetCursor, struct BattleUiTask *task, s32 state);

#endif
