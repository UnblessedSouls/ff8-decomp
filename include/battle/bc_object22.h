#ifndef BC_OBJECT22_H
#define BC_OBJECT22_H

#include "battle/bc_object20.h"

enum {
    IRVINE_SHOT_FIRST_AMMO_ITEM_ID = 101,
    IRVINE_SHOT_AMMO_TYPE_COUNT = 8
};

typedef enum {
    BATTLE_LIMIT_BREAK_LIST_MODE_TEMPORARY = 0,
    BATTLE_LIMIT_BREAK_LIST_MODE_BLUE_MAGIC = 1,
    BATTLE_LIMIT_BREAK_LIST_MODE_COMBINE = 2,
    BATTLE_LIMIT_BREAK_LIST_MODE_SHOT = 3
} BattleLimitBreakListMode;

void StartBattleGfBoost(s32 boostEnabled, s32 abilityId);

void InitializeBattleLimitBreakSubmenu(
    BattleLimitBreakListMode limitBreakListMode,
    s32 partySlotIndex,
    s32 commandId,
    s32 submenuMode,
    s32 entryCount,
    BattleSubmenuEntryProvider getEntries);
void OpenBattleTemporaryLimitBreakSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                                          s32 entryCount, BattleSubmenuEntryProvider getEntries);
void OpenBattleBlueMagicSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                                s32 entryCount, BattleSubmenuEntryProvider getEntries);
void OpenBattleCombineSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                              s32 entryCount, BattleSubmenuEntryProvider getEntries);
void OpenBattleShotSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                           s32 entryCount, BattleSubmenuEntryProvider getEntries);

BattleCommandArgument *GetBattleLimitBreakEntries(s32 partySlotIndex);
void OpenSelphieSlotsSubmenu(s32 partySlotIndex, s32 commandId);
void MarkIrvineShotReadyToFire(void);
void InitializeIrvineShotLimitBreak(s32 allowsMultipleTargets, s32 timerUnits);

#endif /* BC_OBJECT22_H */
