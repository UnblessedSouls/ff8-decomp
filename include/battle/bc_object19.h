#ifndef BATTLE_BC_OBJECT19_H
#define BATTLE_BC_OBJECT19_H

#include "battle/bc_object20.h"

/**
 * @file
 * @brief Battle Item, Draw, Magic submenu entry points and GF submenu initialization.
 */

BattleCommandArgument *GetBattleItemList(s32 partySlotIndex);
BattleCommandArgument *GetBattlePartyMagicList(s32 partySlotIndex);
void OpenBattleMagicSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount, s32 castCount,
                            BattleSubmenuEntryProvider getEntries);
void OpenBattleItemSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount, BattleSubmenuEntryProvider getEntries);
void InitializeBattleDoubleItemSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount,
                                       BattleSubmenuEntryProvider getEntries);
void InitializeBattleGfSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount,
                               BattleSubmenuEntryProvider getEntries);
void InitializeBattleDrawMenu(s32 partySlotIndex, s32 commandId, s32 targetInfo, s32 commandFlags);
void RequestBattleDrawMarkerRefresh(void);
void RequestBattleDrawOptionCacheRefresh(void);

#endif /* BATTLE_BC_OBJECT19_H */
