#include "common.h"
#include "battle.h"
#include "game.h"
#include "gamestate.h"
#include "kernel.h"
#include "battle/bc_object3.h"
#include "battle/bc_object4.h"
#include "battle/bc_object7.h"
#include "battle/bc_object17.h"

/**
 * @file bc_object7.c
 * @brief Manages battle stock, party synchronization, rewards.
 *
 * Applies item and magic stock changes, finalizes EXP and AP, and selects the mode to return to after battle.
 */

enum {
    BATTLE_COMMAND_TYPE_AUTO_GF_SUMMON = 0xF5,
    BATTLE_COMMAND_TYPE_DOOM_ACTIVATION = 0xF6,
};

enum {
    BATTLE_REWARD_ACCUMULATOR_INDEX = 0,
    BATTLE_CONFIG_SUPPRESS_EXP_REWARDS = 0x08,
    BATTLE_REWARD_ENTITY_PRESENT = 0x01,
    BATTLE_EXPERIENCE_LIMIT = 60000,
    BATTLE_EXPERIENCE_LEVEL_FACTOR = 5,
    BATTLE_MIN_SCALED_EXPERIENCE = 1
};

enum {
    BATTLE_MENU_TEXT_HIDDEN_DRAW = 10,
    BATTLE_MENU_TEXT_ENEMY_GROUP_TARGET = 12,
    BATTLE_MENU_TEXT_PARTY_GROUP_TARGET = 13,
    BATTLE_MENU_TEXT_BOTH_SIDES_TARGET = 14
};

enum {
    BATTLE_DRAW_STOCK_UNAVAILABLE_TEXT = 15,
    BATTLE_DRAW_NO_OPTIONS_TEXT = 16
};

void FinalizeBattleAndSelectReturnMode(void) {
    SyncBattlePartyAndInventoryAfterBattle();
    
    switch (g_battleConfig.result) {
        case BATTLE_RESULT_ESCAPED:
            g_gameState.mainData.battlesEscaped++;
            g_gameMode = GAME_MODE_BATTLE_RESULTS;
            break;
            
        case BATTLE_RESULT_WIN:
            g_gameState.mainData.battlesWon++;
            if (g_battleSystem.formation.flags & BATTLE_FORMATION_SKIP_RESULTS) {
                g_gameMode = GAME_MODE_EXIT;
            } else {
                g_gameMode = GAME_MODE_BATTLE_RESULTS;
            }
            
            break;
            
        case BATTLE_RESULT_GAMEOVER:
        case BATTLE_RESULT_TIME_UP:
            g_gameState.mainData.battlesLost++;
            g_gameMode = GAME_MODE_EXIT;
            break;
            
        case BATTLE_RESULT_SOFT_RESET:
            g_gameMode = GAME_MODE_EXIT;
            break;
    }
    
    sndCmdF1();
    g_renderMode = RENDER_IDLE;
    VSync(2);
    DrawSync(0);
    CleanupBattleSubsystems();
}

s32 AdjustBattleMagicStock(s32 partySlotIndex, s32 magicId, s32 adjustment) {
    s32 magicSlotIndex;

    if (magicId == MAGIC_NONE) {
        return 0;
    }

    if (adjustment == BATTLE_MAGIC_STOCK_INCREASE) {
        for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
            if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].id == magicId) {
                if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count < BATTLE_MAGIC_STOCK_LIMIT) {
                    g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count++;
                    return 0;
                }

                return BATTLE_MAGIC_STOCK_AT_CAPACITY;
            }
        }

        for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
            if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].id == MAGIC_NONE) {
                g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].id = magicId;
                g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count++;
                RefreshBattleMagicMenuEntries(partySlotIndex);
                return 0;
            }
        }

        return BATTLE_MAGIC_STOCK_AT_CAPACITY;
    }

    for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
        if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].id == magicId) {
            if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count != 0) {
                g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count--;

                if (g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].count == 0) {
                    g_battleChars.chars[partySlotIndex].magicArgs[magicSlotIndex].id = MAGIC_NONE;
                    RefreshBattleMagicMenuEntries(partySlotIndex);
                    return BATTLE_MAGIC_STOCK_EMPTY;
                }

                return 0;
            }

            return BATTLE_MAGIC_STOCK_EMPTY;
        }
    }

    return BATTLE_MAGIC_STOCK_EMPTY;
}

s32 AdjustBattleItemMenuCount(s32 itemId, s32 consumeItem) {
    s32 slotIndex;

    if (itemId == 0) {
        return 0;
    }

    if (consumeItem == BATTLE_ITEM_MENU_ADD) {
        for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
            if (g_battleItemAndEnemyTable.itemArgs[slotIndex].id == itemId) {
                if (g_battleItemAndEnemyTable.itemArgs[slotIndex].count < BATTLE_ITEM_MENU_QUANTITY_LIMIT) {
                    g_battleItemAndEnemyTable.itemArgs[slotIndex].count++;
                    return 0;
                }

                return 1;
            }
        }

        for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
            if (g_battleItemAndEnemyTable.itemArgs[slotIndex].id == 0) {
                g_battleItemAndEnemyTable.itemArgs[slotIndex].id = itemId;
                g_battleItemAndEnemyTable.itemArgs[slotIndex].count++;
                RefreshBattleItemMenuTargeting();
                return 0;
            }
        }

        return 1;
    } else {
        for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
            if (g_battleItemAndEnemyTable.itemArgs[slotIndex].id == itemId) {
                if (g_battleItemAndEnemyTable.itemArgs[slotIndex].count != 0) {
                    g_battleItemAndEnemyTable.itemArgs[slotIndex].count--;

                    if ((g_battleItemAndEnemyTable.itemArgs[slotIndex].count) == 0) {
                        g_battleItemAndEnemyTable.itemArgs[slotIndex].id = 0;
                    }

                    return 0;
                }

                return 1;
            }
        }
    }

    return 1;
}

void SetBattleInventoryItemCount(s32 itemId, s32 quantity, ItemSlot* inventory) {
    ItemSlot *inventorySlot;
    s32 slotIndex;

    if (itemId == 0) {
        return;
    }

    inventorySlot = inventory;
    for (slotIndex = 0; slotIndex < ITEM_SLOT_COUNT; slotIndex++, inventorySlot++) {
        if (inventorySlot->id == itemId) {
            inventorySlot->count = quantity;
            return;
        }
    }

    inventorySlot = inventory;
    for (slotIndex = 0; slotIndex < ITEM_SLOT_COUNT; slotIndex++, inventorySlot++) {
        if (inventorySlot->id == 0) {
            inventorySlot->id = itemId;
            inventorySlot->count = quantity;
            return;
        }
    }
}

void SyncBattleItemMenuToInventory(void) {
    ItemSlot *inventory = g_gameState.mainData.itemSlots;
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < BATTLE_SUBMENU_ENTRY_CAPACITY; slotIndex++) {
        SetBattleInventoryItemCount(g_battleItemAndEnemyTable.itemArgs[slotIndex].id, g_battleItemAndEnemyTable.itemArgs[slotIndex].count, inventory);
    }
}

void SyncBattlePartyMemberHpAndStatus(s32 partySlotIndex) {
    CharacterData *partyMember;
    BattleEntity *entity;

    entity = &g_battleSystem.entities[partySlotIndex];
    partyMember = &g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]];

    partyMember->currentHp = entity->currentHp;
    entity->status &= ~STATUS_BERSERK;
    partyMember->statusFlags = entity->status;
    ReleaseBattleItemReservations(partySlotIndex);
}

void SyncBattlePartyAndInventoryAfterBattle(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId != BATTLE_INVALID_ENTITY_SLOT) {
            SyncBattlePartyMemberHpAndStatus(partySlotIndex);
            g_battleChars.chars[partySlotIndex].persistentStatus = g_battleSystem.entities[partySlotIndex].status;
        }
    }

    SyncBattleItemMenuToInventory();
}

void SyncBattlePartyMagicAndJunctions(void) {
    s32 partySlotIndex;
    s32 magicSlotIndex;
    s32 junctionSlotIndex;
    CharacterData *partyMember;
    BattleCharData *battleCharacter;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId == BATTLE_INVALID_ENTITY_SLOT) {
            continue;
        }

        partyMember = &g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]];
        battleCharacter = &g_battleChars.chars[partySlotIndex];

        for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
            partyMember->magic[magicSlotIndex].magicId = battleCharacter->magicArgs[magicSlotIndex].id;
            partyMember->magic[magicSlotIndex].quantity = battleCharacter->magicArgs[magicSlotIndex].count;
        }

        for (junctionSlotIndex = 0; junctionSlotIndex < (s32)sizeof(partyMember->junctions); junctionSlotIndex++) {
            for (magicSlotIndex = 0; magicSlotIndex < MAGIC_SLOT_COUNT; magicSlotIndex++) {
                if (partyMember->junctions[junctionSlotIndex] == partyMember->magic[magicSlotIndex].magicId) {
                    goto keepJunction;
                }
            }

            partyMember->junctions[junctionSlotIndex] = MAGIC_NONE;
            keepJunction:
        }
    }
}

void ResetBattleEntityAtbAndTurnRequests(s32 entitySlotIndex) {
    ClearBattleEntityAtb(entitySlotIndex);
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_TURN_REQUESTED;
    g_battleSystem.entities[entitySlotIndex].controlFlags &= ~BATTLE_ENTITY_CONTROL_AUTO_TURN_REQUESTED;
    SyncBattlePartyAtb(entitySlotIndex);
}

s32 ListBattlePartyMemberJunctionedGfs(s32 partySlotIndex, u8 *gfIds) {
    s32 gfBit;
    s32 gfId;
    s32 gfCount;

    gfCount = 0;
    gfBit = 1;

    for (gfId = 0; gfId < GF_COUNT; gfId++) {
        if (g_gameState.chars[g_gameState.mainData.party.partyMembers[partySlotIndex]].junctedGfs & gfBit) {
            *gfIds++ = gfId;
            gfCount++;
        }
        gfBit <<= 1;
    }

    return gfCount;
}

s32 GetBattleEntityApReward(s32 entitySlotIndex) {
    return (*g_battleSystem.entities[entitySlotIndex].entityData)->rewardAp;
}

u32 ClampBattleExperienceReward(u16 experience) {
    if (experience > BATTLE_EXPERIENCE_LIMIT) {
        return BATTLE_EXPERIENCE_LIMIT;
    }

    return experience;
}

u16 CalculateBattleKillBonusExp(s32 defeatedSlotIndex, s32 recipientLevel) {
    s32 experience;
    s32 baseKillBonusExp;
    BattleEntity *defeatedEntity;

    baseKillBonusExp = (*g_battleSystem.entities[defeatedSlotIndex].entityData)->baseKillBonusExp;
    defeatedEntity = &g_battleSystem.entities[defeatedSlotIndex];
    experience = (defeatedEntity->level * BATTLE_EXPERIENCE_LEVEL_FACTOR * baseKillBonusExp) / recipientLevel - baseKillBonusExp;

    if (baseKillBonusExp == 0) {
        experience = 0;
    } else if (experience < BATTLE_MIN_SCALED_EXPERIENCE) {
        experience = BATTLE_MIN_SCALED_EXPERIENCE;
    }

    return experience;
}

u16 CalculateBattleSharedExp(s32 targetSlotIndex) {
    BattleEntity *target;
    BattleEntityData *targetData;
    s32 experience;

    targetData = *g_battleSystem.entities[targetSlotIndex].entityData;
    target = &g_battleSystem.entities[targetSlotIndex];

    if (targetData->baseSharedExp == 0) {
        experience = 0;
    } else if (target->maxHp == target->currentHp) {
        experience = 0;
    } else {
        experience = ((target->level * BATTLE_EXPERIENCE_LEVEL_FACTOR * targetData->baseSharedExp) /
                      CalculateAverageBattlePartyLevel() - targetData->baseSharedExp) *
            (target->maxHp - target->currentHp) / target->maxHp;

        if (targetData->baseSharedExp == 0) {
            experience = 0;
        } else if (experience < BATTLE_MIN_SCALED_EXPERIENCE) {
            experience = BATTLE_MIN_SCALED_EXPERIENCE;
        }
    }

    return experience;
}

void AccumulateBattleExpApAndGfKills(s32 actorSlotIndex, s32 targetSlotIndex, s32 commandId, s32 gfEntityId) {
    BattleCharState *battleChars;
    s32 gfIndex;
    u32 experience;

    if (commandId == BATTLE_COMMAND_TYPE_GF_SUMMON) {
        battleChars = &g_battleChars;
        gfIndex = gfEntityId - BATTLE_GF_ID_BASE;

        experience = ClampBattleExperienceReward(
            CalculateBattleKillBonusExp(
                targetSlotIndex,
                battleChars->gfs[gfIndex].level
            )
        );

        battleChars->gfKillBonusExp[gfEntityId - BATTLE_GF_ID_BASE] =
            ClampBattleExperienceReward(
                battleChars->gfKillBonusExp[gfEntityId - BATTLE_GF_ID_BASE] +
                experience
            );

        g_gameState.gfs[gfIndex].kills++;

    } else if (commandId != BATTLE_COMMAND_NONE &&
               commandId != BATTLE_COMMAND_TYPE_AUTO_GF_SUMMON) {

        if (commandId == BATTLE_COMMAND_CARD) {
            goto awardAp;
        }

        if (commandId != BATTLE_COMMAND_DEVOUR &&
            commandId != BATTLE_COMMAND_TYPE_DOOM_ACTIVATION) {

            experience = ClampBattleExperienceReward(
                CalculateBattleKillBonusExp(
                    targetSlotIndex,
                    g_battleSystem.entities[actorSlotIndex].level
                )
            );

            g_battleChars.killBonusExp[actorSlotIndex] =
                ClampBattleExperienceReward(
                    g_battleChars.killBonusExp[actorSlotIndex] + experience
                );
        }
    }

    if (commandId != BATTLE_COMMAND_CARD &&
        commandId != BATTLE_COMMAND_DEVOUR) {

        experience = ClampBattleExperienceReward(CalculateBattleSharedExp(targetSlotIndex));

        g_battleChars.sharedExp[BATTLE_REWARD_ACCUMULATOR_INDEX] =
            ClampBattleExperienceReward(
                g_battleChars.sharedExp[BATTLE_REWARD_ACCUMULATOR_INDEX] + experience
            );
    }

awardAp:
    g_battleChars.gfAp[BATTLE_REWARD_ACCUMULATOR_INDEX] += GetBattleEntityApReward(targetSlotIndex);
}

void FinalizeBattleExpAndApRewards(void) {
    s32 entitySlotIndex;
    s32 gfListIndex;
    s32 junctionedGfCount;
    u16 sharedExperience;
    u16 earnedAp;
    u8 junctionedGfIds[GF_COUNT];

    for (entitySlotIndex = BATTLE_PARTY_SLOT_COUNT;
         entitySlotIndex < BATTLE_ENTITY_SLOT_COUNT;
         entitySlotIndex++) {
        if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
            g_battleChars.sharedExp[BATTLE_REWARD_ACCUMULATOR_INDEX] =
                ClampBattleExperienceReward(g_battleChars.sharedExp[BATTLE_REWARD_ACCUMULATOR_INDEX] +
                                            ClampBattleExperienceReward(CalculateBattleSharedExp(entitySlotIndex)));
        }
    }

    sharedExperience = g_battleChars.sharedExp[BATTLE_REWARD_ACCUMULATOR_INDEX];
    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_PARTY_SLOT_COUNT; entitySlotIndex++) {
        if ((g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) ||
            (g_battleSystem.entities[entitySlotIndex].status & STATUS_PETRIFY)) {
            g_battleChars.sharedExp[entitySlotIndex] = 0;
            g_battleChars.killBonusExp[entitySlotIndex] = 0;
        } else {
            g_battleChars.sharedExp[entitySlotIndex] = sharedExperience;
        }
    }

    earnedAp = g_battleChars.gfAp[BATTLE_REWARD_ACCUMULATOR_INDEX];
    g_battleChars.gfAp[BATTLE_REWARD_ACCUMULATOR_INDEX] = 0;
    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_PARTY_SLOT_COUNT; entitySlotIndex++) {
        if (!(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_REWARD_ENTITY_PRESENT) ||
            ((g_battleSystem.entities[entitySlotIndex].status & STATUS_KO) &&
             (g_battleSystem.entities[entitySlotIndex].status & STATUS_PETRIFY))) {
            continue;
        }

        junctionedGfCount = ListBattlePartyMemberJunctionedGfs(entitySlotIndex, junctionedGfIds);
        if (junctionedGfCount != 0) {
            u16 experiencePerGf = sharedExperience / junctionedGfCount;
            for (gfListIndex = 0; gfListIndex < junctionedGfCount; gfListIndex++) {
                if (g_gameState.gfs[junctionedGfIds[gfListIndex]].hp != 0) {
                    g_battleChars.gfSharedExp[junctionedGfIds[gfListIndex]] = experiencePerGf;
                    g_battleChars.gfAp[junctionedGfIds[gfListIndex]] = earnedAp;
                } else {
                    g_battleChars.gfKillBonusExp[junctionedGfIds[gfListIndex]] = 0;
                }
            }
        }
    }

    if (g_battleConfig.battleFlags & BATTLE_CONFIG_SUPPRESS_EXP_REWARDS) {
        ClearBattleExperienceRewards();
    }
}

u8 *GetBattleNonJunctionableGfAttackName(s32 attackId) {
  return resolveKernelPtr(g_kernel.nonJunctionableGfAttacks[attackId].nameOffset, g_kernel.nonJunctionableGfAttacksText);
}

u8 *GetBattleJunctionableGfAttackName(s32 abilityId) {
    return resolveKernelPtr(g_kernel.junctionableGfs[abilityId - 64].nameOffset, g_kernel.junctionableGfsText);
}

u8 *GetBattleEnemyAttackName(s32 attackId) {
    return resolveKernelPtr(g_kernel.enemyAttacks[attackId].nameOffset, g_kernel.enemyAttacksText);
}

u8 *GetBattleHiddenDrawText(void) {
    return getMenuString(BATTLE_MENU_TEXT_HIDDEN_DRAW);
}

u8 *GetBattleEnemyGroupTargetHelpText(void) {
    return getMenuString(BATTLE_MENU_TEXT_ENEMY_GROUP_TARGET);
}

u8 *GetBattlePartyGroupTargetHelpText(void) {
    return getMenuString(BATTLE_MENU_TEXT_PARTY_GROUP_TARGET);
}

u8 *GetBattleBothSidesTargetHelpText(void) {
    return getMenuString(BATTLE_MENU_TEXT_BOTH_SIDES_TARGET);
}

BattleEntityData *GetBattleEntityData(s32 entitySlotIndex) {
    return *g_battleSystem.entities[entitySlotIndex].entityData;
}

u8 *GetBattleDrawStockUnavailableText(void) {
    return getMenuString(BATTLE_DRAW_STOCK_UNAVAILABLE_TEXT);
}

u8 *GetBattleDrawNoOptionsText(void) {
    return getMenuString(BATTLE_DRAW_NO_OPTIONS_TEXT);
}
