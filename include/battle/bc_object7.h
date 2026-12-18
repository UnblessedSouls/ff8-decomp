#ifndef BC_OBJECT7_H
#define BC_OBJECT7_H

enum {
    BATTLE_ITEM_MENU_ADD = 0,
    BATTLE_ITEM_MENU_CONSUME = 1,
    BATTLE_ITEM_MENU_QUANTITY_LIMIT = 100
};

void FinalizeBattleAndSelectReturnMode(void);

enum {
    BATTLE_MAGIC_STOCK_INCREASE = 0,
    BATTLE_MAGIC_STOCK_DECREASE = 1,
    BATTLE_MAGIC_STOCK_LIMIT = 100,
    BATTLE_MAGIC_STOCK_AT_CAPACITY = 1,
    BATTLE_MAGIC_STOCK_EMPTY = 0xFF
};

s32 AdjustBattleMagicStock(s32 partySlotIndex, s32 magicId, s32 adjustment);

s32 AdjustBattleItemMenuCount(s32 itemId, s32 consumeItem);

void SetBattleInventoryItemCount(s32 itemId, s32 quantity, ItemSlot* inventory);

void SyncBattleItemMenuToInventory(void);

void SyncBattlePartyMemberHpAndStatus(s32 partySlotIndex);

void SyncBattlePartyAndInventoryAfterBattle(void);

void SyncBattlePartyMagicAndJunctions(void);

void ResetBattleEntityAtbAndTurnRequests(s32 entitySlotIndex);

s32 ListBattlePartyMemberJunctionedGfs(s32 partySlotIndex, u8 *gfIds);

s32 GetBattleEntityApReward(s32 entitySlotIndex);

u32 ClampBattleExperienceReward(u16 experience);

u16 CalculateBattleKillBonusExp(s32 defeatedSlotIndex, s32 recipientLevel);

u16 CalculateBattleSharedExp(s32 targetSlotIndex);

void AccumulateBattleExpApAndGfKills(s32 actorSlotIndex, s32 targetSlotIndex, s32 commandId, s32 gfEntityId);

void FinalizeBattleExpAndApRewards(void);

u8* GetBattleNonJunctionableGfAttackName(s32);

u8* GetBattleJunctionableGfAttackName(s32);

u8* GetBattleEnemyAttackName(s32);

u8 *GetBattleHiddenDrawText(void);

u8 *GetBattleEnemyGroupTargetHelpText(void);

u8 *GetBattlePartyGroupTargetHelpText(void);

u8 *GetBattleBothSidesTargetHelpText(void);

BattleEntityData* GetBattleEntityData(s32 entitySlotIndex);

u8 *GetBattleDrawStockUnavailableText(void);

u8 *GetBattleDrawNoOptionsText(void);

#endif /* BC_OBJECT7_H */
