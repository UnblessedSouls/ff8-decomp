#include "common.h"
#include "ui/icon.h"
#include "battle/bc_object16.h"
#include "battle/bc_object17.h"
#include "battle.h"
#include "gamestate.h"
#include "ui/text.h"
#include "battle/bc_object7.h"
#include "game.h"
#include "kernel.h"
#include "battle/bc_object20.h"
#include "battle/bc_object19.h"
#include "battle/bc_object21.h"
#include "battle_results/number.h"

/**
 * @file
 * @brief Battle Item, Draw, Magic submenus and GF submenu initialization.
 */

enum {
    BATTLE_SUBMENU_INITIAL_SELECTION_COUNT = 1,
    BATTLE_ITEM_SUBMENU_WIDTH = 150,
    BATTLE_DOUBLE_ITEM_SELECTION_COUNT = 2
};

enum { BATTLE_ITEM_SUBMENU_COUNT_RIGHT = 138 };

enum {
    BATTLE_ITEM_QUANTITY_LABEL_X_OFFSET = 114,
    BATTLE_ITEM_PAGE_NAVIGATION_X_OFFSET = 21
};

enum {
    BATTLE_DRAW_OPTION_EMPTY_ID = 0,
    BATTLE_DRAW_OPTION_MARKER_SPACE = 14,
    BATTLE_DRAW_OPTION_TEXT_INSET = 10,
    BATTLE_DRAW_OPTION_RIGHT_PADDING = 10,
    BATTLE_DRAW_OPTION_RIGHT_X = 122,
    BATTLE_DRAW_OPTION_VERTICAL_PADDING = 12,
    BATTLE_DRAW_ROW_COUNT_FIELD_MAX = 0x0F
};

enum {
    BATTLE_DRAW_NOTICE_NONE = 0,
    BATTLE_DRAW_NOTICE_STOCK_UNAVAILABLE = 1,
    BATTLE_DRAW_NOTICE_NO_OPTIONS = 2,
    BATTLE_DRAW_NOTICE_CAST_UNAVAILABLE = 3,
    BATTLE_DRAW_CAST_UNAVAILABLE_TEXT = 52,
    BATTLE_DRAW_NOTICE_TEXT_INSET = 8,
    BATTLE_DRAW_NOTICE_Y = 93,
    BATTLE_DRAW_NOTICE_TEXT_Y = 102,
    BATTLE_DRAW_NOTICE_HEIGHT = 30,
    BATTLE_DRAW_NOTICE_BACKGROUND_OFFSET = 8,
    BATTLE_DRAW_NOTICE_FULL_PROGRESS = 0x1000
};

enum {
    BATTLE_UI_FLAG_REFRESH_DRAW_OPTIONS = 0x2000,
    BATTLE_UI_FLAG_REFRESH_DRAW_MARKERS = 0x4000
};

enum {
    BATTLE_DRAW_STATE_INIT = 0,
    BATTLE_DRAW_SPELL_LIST_REFRESH_REQUIRED = 1,
    BATTLE_DRAW_NO_SOURCE = 0xFF,
    BATTLE_DRAW_NO_SELECTION = -1
};

enum {
    BATTLE_MAGIC_SUBMENU_JUNCTION_INSET_X = 77,
    BATTLE_MAGIC_SUBMENU_STOCK_RIGHT = 112
};

enum {
    BATTLE_MAGIC_PAGE_NAVIGATION_X_OFFSET = 30,
    BATTLE_DOUBLE_PAGE_NAVIGATION_X_OFFSET = 35,
    BATTLE_TRIPLE_PAGE_NAVIGATION_X_OFFSET = 31,
    BATTLE_MAGIC_QUANTITY_LABEL_X_OFFSET = 88,
    BATTLE_MAGIC_SUBMENU_WIDTH = 124
};

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

extern BattleEnemyDrawSlot g_battleDrawOptionCache[BATTLE_DRAW_OPTION_COUNT];

void UpdateBattleDrawMenu(void);

void InitializeBattleGfSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount,
                               BattleSubmenuEntryProvider getEntries) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandSubmenu *menu = &g_battleCommandSubmenuState.standard;
    BattleUiScratch *scratch;
    s32 windowWidth;

    InitializeBattleCommandSubmenuSelection(
        partySlotIndex,
        submenuMode,
        BATTLE_COMMAND_GF,
        entryCount,
        BATTLE_SUBMENU_INITIAL_SELECTION_COUNT,
        getEntries
    );

    menu->windowWidth = GetBattleGfSubmenuWidth(partySlotIndex);

    updateCallback.withoutTask = UpdateBattleCommandSubmenu;
    RegisterBattleUiTask(
        BATTLE_UI_TASK_COMMAND_SUBMENU,
        updateCallback,
        RenderBattleGfSubmenu,
        RenderBattleUnselectedTargetMarkers
    );

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    scratch->workRect.submenu.x = BATTLE_SUBMENU_RECT_X;
    scratch->workRect.submenu.y = BATTLE_SUBMENU_RECT_Y;
    windowWidth = menu->windowWidth;
    scratch->workRect.submenu.height = BATTLE_SUBMENU_RECT_HEIGHT;
    scratch->workRect.submenu.width = windowWidth;

    SetBattleSubmenuRedrawRect(&scratch->workRect.submenu);
    UpdateBattleCommandSubmenu();
}

u8 *RenderBattleItemSubmenuRow(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context, s32 entryIndex) {
    BattleCommandSubmenu *submenu = context.standard;
    BattleCommandArgument *itemEntries;
    BattleCommandArgument *itemEntry;
    s32 windowX;
    s32 nameX;
    s32 rowY;
    s32 remainingCount;
    s32 paletteIndex;
    u32 countRight;

    windowX = battleUiScratch->workRect.rect.x;
    rowY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    nameX = windowX + BATTLE_SUBMENU_NAME_INSET_X;
    rowY += (entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;

    itemEntries = submenu->getEntries(submenu->partySlotIndex);
    itemEntry = &itemEntries[entryIndex];
    remainingCount = itemEntry->count;
    remainingCount -= submenu->selectedCounts[entryIndex];
    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    if (remainingCount <= 0) {
        return packetCursor;
    }

    if (itemEntry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
    }

    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, nameX, rowY,
                                       getItemName(itemEntry->id), paletteIndex);
    countRight = windowX + BATTLE_ITEM_SUBMENU_COUNT_RIGHT;
    packetCursor = drawNumber(orderingTable, (SPRT *)packetCursor, ((u32)rowY << 16) | (u16)countRight,
                              remainingCount, BATTLE_SUBMENU_NUMBER_SPRITE_COLOR, paletteIndex);
    return packetCursor;
}

u8 *RenderBattleItemSubmenuHeader(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context) {
    s32 windowX = battleUiScratch->workRect.rect.x;
    s32 windowY = battleUiScratch->workRect.rect.y;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_ITEM;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX, windowY);
    battleUiScratch->iconId = ICON_NUM;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX + BATTLE_ITEM_QUANTITY_LABEL_X_OFFSET, windowY);
    return RenderBattlePageNavigationIndicators(orderingTable, packetCursor, BATTLE_ITEM_PAGE_NAVIGATION_X_OFFSET);
}


u8 *RenderBattleItemSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    union BattleSubmenuRenderContext renderContext;
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    s32 windowProgress;
    u8 pageCount;

    if (battleUiScratch->frame.fields.frameAdvanced && submenu->windowProgress < 0) {
        submenu->windowProgress = 0;
    }
    if (submenu->windowProgress == 0) {
        return packetCursor;
    }

    packetCursor = RenderBattleTargetList(orderingTable, packetCursor);
    battleUiScratch->workRect.rect.x = BATTLE_SUBMENU_RECT_X;
    battleUiScratch->workRect.rect.y = BATTLE_SUBMENU_RECT_Y;
    battleUiScratch->workRect.rect.w = BATTLE_ITEM_SUBMENU_WIDTH;
    battleUiScratch->workRect.rect.h = BATTLE_SUBMENU_RECT_HEIGHT;

    windowProgress = submenu->windowProgress;
    battleUiScratch->submenuWindowProgress = windowProgress >= 0 ? windowProgress : -windowProgress;
    battleUiScratch->submenuPageTransition = submenu->pageTransition;
    pageCount = submenu->pageCount;
    battleUiScratch->submenuVisibleRowCount = BATTLE_SUBMENU_ROWS_PER_PAGE;
    battleUiScratch->submenuPageCount = pageCount;

    if (submenu->noticeTimer != 0) {
        packetCursor = RenderBattleSelectionNotice(orderingTable, packetCursor, g_battleCommandMenuState.noticeWindowX,
                                   g_battleCommandMenuState.noticeWindowWidth);
    }

    renderContext.standard = submenu;
    return RenderBattleSubmenuPageTransition(
        orderingTable, packetCursor, renderContext,
        RenderBattleItemSubmenuRow, RenderBattleItemSubmenuHeader
    );
}

BattleCommandArgument *GetBattleItemList(s32 partySlotIndex) {
    return g_battleItemAndEnemyTable.itemArgs;
}

void OpenBattleItemSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount, BattleSubmenuEntryProvider getEntries) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;

    InitializeBattleCommandSubmenuSelection(partySlotIndex, submenuMode, BATTLE_COMMAND_ITEM, entryCount,
                                            BATTLE_SUBMENU_INITIAL_SELECTION_COUNT, getEntries);
    submenu->getEntryDescription = getItemDesc;
    updateCallback.withoutTask = UpdateBattleCommandSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderBattleItemSubmenu, RenderBattleUnselectedTargetMarkers);
    UpdateBattleCommandSubmenu();
}

void InitializeBattleDoubleItemSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount,
                                       BattleSubmenuEntryProvider getEntries) {
    union BattleUiTaskUpdate updateCallback;
    BattleUiScratch *scratch;

    InitializeBattleCommandSubmenuSelection(partySlotIndex, submenuMode, BATTLE_COMMAND_DOUBLE_ITEM, entryCount, BATTLE_DOUBLE_ITEM_SELECTION_COUNT, getEntries);
    g_battleCommandSubmenuState.standard.getEntryDescription = getItemDesc;
    updateCallback.withoutTask = UpdateBattleCommandSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderBattleItemSubmenu, RenderBattleUnselectedTargetMarkers);

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    battleUiScratch->workRect.submenu.x = BATTLE_SUBMENU_RECT_X;
    battleUiScratch->workRect.submenu.y = BATTLE_SUBMENU_RECT_Y;
    battleUiScratch->workRect.submenu.width = BATTLE_ITEM_SUBMENU_WIDTH;
    battleUiScratch->workRect.submenu.height = BATTLE_SUBMENU_RECT_HEIGHT;
    SetBattleSubmenuRedrawRect(&scratch->workRect.submenu);
    UpdateBattleCommandSubmenu();
}

void RefreshBattleDrawOptionCache(s32 enemySlotIndex) {
    s32 drawSlotIndex = 0;
    BattleEnemyDrawSlot *displaySlots = g_battleDrawOptionCache;
    BattleEnemyDrawSlot *enemySlots;
    enemySlotIndex -= BATTLE_PARTY_SLOT_COUNT;
    enemySlots = g_battleItemAndEnemyTable.enemyEntries[enemySlotIndex].drawSlots;

    do {
        *displaySlots = *enemySlots;
        displaySlots++;
        drawSlotIndex++;
        enemySlots++;
    } while (drawSlotIndex < BATTLE_DRAW_OPTION_COUNT);
}

s32 GetBattleDrawOptionRowCount(const BattleEnemyDrawSlot *options) {
    s32 rowCount = 0;
    s32 optionIndex = 0;

    do {
        if (options->magicOrGfId != BATTLE_DRAW_OPTION_EMPTY_ID) {
            rowCount = optionIndex + 1;
        }
        optionIndex++;
        options++;
    } while (optionIndex < BATTLE_DRAW_OPTION_COUNT);
    return rowCount;
}

s32 GetBattleDrawChoiceRowCount(const BattleCommand *choices) {
    s32 lastChoiceIndex = 0;
    s32 choiceIndex = 0;

    do {
        if (choices->commandId != BATTLE_COMMAND_NONE) {
            lastChoiceIndex = choiceIndex;
        }
        choiceIndex++;
        choices++;
    } while (choiceIndex < BATTLE_DRAW_CHOICE_COUNT);
    return lastChoiceIndex + 1;
}

u32 MeasureBattleDrawOptionWindowWidth(const BattleEnemyDrawSlot *options) {
    u32 widestRow = 0;
    s32 optionIndex = 0;
    u8 *optionName;
    u32 rowWidth;

    do {
        if (options->flags & BATTLE_DRAW_OPTION_HIDE_TEXT) {
            optionName = GetBattleHiddenDrawText();
        } else {
            optionName = getMagicNamePtr(options->magicOrGfId);
        }
        rowWidth = getFirstLineWidth(optionName) + BATTLE_DRAW_OPTION_MARKER_SPACE;
        if (widestRow < rowWidth) {
            widestRow = rowWidth;
        }
        optionIndex++;
        options++;
    } while (optionIndex < BATTLE_DRAW_OPTION_COUNT);

    widestRow += BATTLE_DRAW_OPTION_TEXT_INSET;
    widestRow += BATTLE_DRAW_OPTION_RIGHT_PADDING;
    return ((widestRow + 1) >> 1) << 1;
}

void UpdateBattleDrawOptionWindowLayout(BattleDrawMenu *drawMenu) {
    s32 rowCount = GetBattleDrawOptionRowCount(drawMenu->options);
    u32 windowWidth = MeasureBattleDrawOptionWindowWidth(drawMenu->options);

    drawMenu->optionWindowX = BATTLE_DRAW_OPTION_RIGHT_X - windowWidth;
    drawMenu->optionWindowY = BATTLE_UI_DRAW_AREA_HEIGHT - BATTLE_DRAW_OPTION_VERTICAL_PADDING -
                              rowCount * BATTLE_SUBMENU_ROW_HEIGHT;
    drawMenu->optionWindowWidth = windowWidth;
    drawMenu->optionWindowHeight = rowCount * BATTLE_SUBMENU_ROW_HEIGHT +
                                   BATTLE_DRAW_OPTION_VERTICAL_PADDING;
    if (rowCount & 1) {
        drawMenu->optionWindowY--;
        drawMenu->optionWindowHeight++;
    }
    drawMenu->optionRowCount = CLAMP(rowCount, 0, BATTLE_DRAW_ROW_COUNT_FIELD_MAX);
}

void RefreshBattleDrawOptionSelection(BattleDrawMenu *drawMenu, s32 refreshMarkersOnRowCountChange) {
    u16 uiFlags;
    s32 previousRowCount = drawMenu->optionRowCount;

    UpdateBattleDrawOptionWindowLayout(drawMenu);
    uiFlags = battleUiScratch->flags.masks.ui;
    if ((uiFlags & BATTLE_UI_FLAG_REFRESH_DRAW_MARKERS) ||
        (previousRowCount != drawMenu->optionRowCount && refreshMarkersOnRowCountChange)) {
        battleUiScratch->flags.masks.ui = uiFlags & ~BATTLE_UI_FLAG_REFRESH_DRAW_MARKERS;
        RefreshBattleDrawJunctionMarkers(drawMenu->partySlotIndex, drawMenu->sourceSlotIndex);
        drawMenu->optionsRefreshed = BATTLE_DRAW_SPELL_LIST_REFRESH_REQUIRED;
        uiFlags = battleUiScratch->flags.masks.ui;
    }
    if (uiFlags & BATTLE_UI_FLAG_REFRESH_DRAW_OPTIONS) {
        battleUiScratch->flags.masks.ui = uiFlags & ~BATTLE_UI_FLAG_REFRESH_DRAW_OPTIONS;
        RefreshBattleDrawOptionCache(drawMenu->sourceSlotIndex);
    }
    if (drawMenu->optionIndex >= drawMenu->optionRowCount) {
        drawMenu->optionIndex = drawMenu->optionRowCount - 1;
    }
    drawMenu->selectedMagicOrGfId = drawMenu->options[drawMenu->optionIndex].magicOrGfId;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object19", UpdateBattleDrawMenu);

u8 *RenderBattleDrawChoiceRow(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context, s32 choiceIndex) {
    const BattleCommand *choice = context.drawChoices;
    s32 textX;
    s32 textY;
    s32 paletteIndex;
    s32 commandId;
    u8 *commandName;

    choice = &choice[choiceIndex];
    commandId = choice->commandId;
    if (commandId == BATTLE_COMMAND_NONE) {
        return packetCursor;
    }
    textY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    textX = battleUiScratch->workRect.rect.x + BATTLE_DRAW_OPTION_TEXT_INSET;
    textY += (choiceIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;
    commandName = getBattleCommandName(commandId);
    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    if (choice->flags & BATTLE_COMMAND_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
    }
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, commandName, paletteIndex);
    return packetCursor;
}

u8 *RenderBattleDrawOptionRow(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context, s32 optionIndex) {
    const BattleEnemyDrawSlot *options = context.drawOptions;
    const BattleEnemyDrawSlot *option;
    s32 windowX;
    s32 textX;
    s32 textY;
    s32 magicOrGfId;
    u8 *optionName;

    option = options;
    option = &option[optionIndex];
    magicOrGfId = option->magicOrGfId;
    if (magicOrGfId == BATTLE_DRAW_OPTION_EMPTY_ID) {
        return packetCursor;
    }

    textY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    windowX = battleUiScratch->workRect.rect.x;
    textX = windowX + BATTLE_DRAW_OPTION_TEXT_INSET;
    textY += (optionIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;

    if (option->flags & BATTLE_DRAW_OPTION_HIDE_TEXT) {
        optionName = GetBattleHiddenDrawText();
    } else {
        optionName = getMagicNamePtr(magicOrGfId);
    }
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, optionName, BATTLE_COMMAND_TEXT_NORMAL);

    if (option->flags & BATTLE_DRAW_OPTION_SHOW_MARKER) {
        battleUiScratch->iconClutOffset = 0;
        battleUiScratch->iconId = ICON_JUNCTION_MARK;
        textX = windowX + battleUiScratch->workRect.rect.w - BATTLE_DRAW_OPTION_MARKER_SPACE;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, textX, textY);
    }
    return packetCursor;
}


u8 *RenderBattleDrawChoiceIcon(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context) {
    s32 x = battleUiScratch->workRect.rect.x;
    s32 y = battleUiScratch->workRect.rect.y;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_CHOICE;
    return RenderBattleUiIcon(orderingTable, packetCursor, x, y);
}

u8 *RenderBattleDrawMenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    union BattleSubmenuRenderContext renderContext;
    BattleDrawMenu *menu = &g_battleCommandSubmenuState.draw;
    u8 *noticeText;
    s32 textWidth;
    s32 windowX;
    s32 transitionProgress;

    packetCursor = RenderBattleTargetList(orderingTable, packetCursor);
    if (menu->noticeTimer != 0) {
        switch (menu->noticeType) {
        case BATTLE_DRAW_NOTICE_STOCK_UNAVAILABLE:
            noticeText = GetBattleDrawStockUnavailableText();
            break;
        case BATTLE_DRAW_NOTICE_CAST_UNAVAILABLE:
            noticeText = getMenuString(BATTLE_DRAW_CAST_UNAVAILABLE_TEXT);
            break;
        case BATTLE_DRAW_NOTICE_NO_OPTIONS:
        default:
            noticeText = GetBattleDrawNoOptionsText();
            break;
        }

        textWidth = getTextWidth(noticeText);
        windowX = BATTLE_UI_DRAW_AREA_WIDTH - BATTLE_DRAW_NOTICE_TEXT_INSET * 2 - textWidth;
        windowX += windowX < 0;
        windowX >>= 1;
        battleUiScratch->workRect.rect.x = windowX;
        battleUiScratch->workRect.rect.y = BATTLE_DRAW_NOTICE_Y;
        battleUiScratch->workRect.rect.w = textWidth + BATTLE_DRAW_NOTICE_TEXT_INSET * 2;
        battleUiScratch->workRect.rect.h = BATTLE_DRAW_NOTICE_HEIGHT;
        battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_DRAW_NOTICE_BACKGROUND_OFFSET;
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, windowX + BATTLE_DRAW_NOTICE_TEXT_INSET,
                                           BATTLE_DRAW_NOTICE_TEXT_Y, noticeText, BATTLE_COMMAND_TEXT_NORMAL);
        packetCursor = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, BATTLE_DRAW_NOTICE_FULL_PROGRESS, ICON_NOTICE);
    }

    battleUiScratch->submenuPageIndex = 0;
    battleUiScratch->submenuPageCount = 0;
    battleUiScratch->submenuPageTransition = 0;

    transitionProgress = menu->choiceWindowProgress;
    if (transitionProgress != 0) {
        if (battleUiScratch->frame.fields.frameAdvanced && transitionProgress < 0) {
            menu->choiceWindowProgress = 0;
            transitionProgress = 0;
        }
        transitionProgress = __builtin_abs(transitionProgress);
        if (transitionProgress != 0) {
            battleUiScratch->workRect.rect.x = menu->choiceWindowX;
            battleUiScratch->workRect.rect.y = menu->choiceWindowY;
            battleUiScratch->workRect.rect.w = menu->choiceWindowWidth;
            battleUiScratch->workRect.rect.h = menu->choiceWindowHeight;
            battleUiScratch->submenuWindowProgress = transitionProgress;
            battleUiScratch->submenuVisibleRowCount = menu->choiceRowCount;
            renderContext.drawChoices = menu->choices;
            packetCursor = RenderBattleSubmenuPageTransition(orderingTable, packetCursor, renderContext,
                                         RenderBattleDrawChoiceRow, RenderBattleDrawChoiceIcon);
        }
    }

    transitionProgress = menu->optionWindowProgress;
    if (transitionProgress != 0) {
        if (battleUiScratch->frame.fields.frameAdvanced && transitionProgress < 0) {
            menu->optionWindowProgress = 0;
            transitionProgress = 0;
        }
        transitionProgress = __builtin_abs(transitionProgress);
        if (transitionProgress != 0) {
            battleUiScratch->workRect.rect.x = menu->optionWindowX;
            battleUiScratch->workRect.rect.y = menu->optionWindowY;
            battleUiScratch->workRect.rect.w = menu->optionWindowWidth;
            battleUiScratch->workRect.rect.h = menu->optionWindowHeight;
            battleUiScratch->submenuWindowProgress = transitionProgress;
            battleUiScratch->submenuVisibleRowCount = menu->optionRowCount;
            renderContext.drawOptions = menu->options;
            packetCursor = RenderBattleSubmenuPageTransition(orderingTable, packetCursor, renderContext,
                                         RenderBattleDrawOptionRow, RenderBattleDrawChoiceIcon);
        }
    }

    return AddBattleDrawAreaPacket(orderingTable, packetCursor);
}


void RequestBattleDrawMarkerRefresh(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_REFRESH_DRAW_MARKERS;
}

void RequestBattleDrawOptionCacheRefresh(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_REFRESH_DRAW_OPTIONS;
}

void InitializeBattleDrawMenu(s32 partySlotIndex, s32 commandId, s32 targetInfo, s32 commandFlags) {
    union BattleUiTaskUpdate updateCallback;
    BattleDrawMenu *menu = &g_battleCommandSubmenuState.draw;

    menu->targetInfo = targetInfo;
    menu->commandFlags = commandFlags;
    menu->partySlotIndex = partySlotIndex;
    menu->commandId = commandId;
    menu->optionWindowProgress = 0;
    menu->choiceWindowProgress = 0;
    g_battleCommandSubmenuState.draw.state = BATTLE_DRAW_STATE_INIT;
    menu->sourceSlotIndex = BATTLE_DRAW_NO_SOURCE;
    menu->cursorVisible = 1;
    battleUiScratch->selectionIndex = BATTLE_DRAW_NO_SELECTION;
    battleUiScratch->battleUiMode = BATTLE_UI_MODE_TARGET_SELECTION;
    menu->noticeType = BATTLE_DRAW_NOTICE_NONE;
    menu->noticeTimer = 0;
    menu->optionsRefreshed = 0;
    menu->suppressAutoCancel = 0;
    updateCallback.withoutTask = UpdateBattleDrawMenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderBattleDrawMenu, RenderBattleUnselectedTargetMarkers);
    menu->reserved30 = 0;
    UpdateBattleDrawMenu();
}

u8 *RenderBattleMagicSubmenuRow(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context, s32 entryIndex) {
    BattleCommandSubmenu *submenu = context.standard;
    BattleCommandArgument *spell;
    s32 windowX;
    s32 nameX;
    s32 rowY;
    s32 paletteIndex;
    u32 stockRight;

    windowX = battleUiScratch->workRect.rect.x;
    rowY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    nameX = windowX + BATTLE_SUBMENU_NAME_INSET_X;
    rowY += (entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;

    spell = submenu->getEntries(submenu->partySlotIndex);
    spell = &spell[entryIndex];
    if (spell->flags & BATTLE_COMMAND_ARGUMENT_FLAG_JUNCTIONED) {
        battleUiScratch->iconClutOffset = 0;
        battleUiScratch->iconId = ICON_JUNCTION_MARK;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor,
                                          windowX + BATTLE_MAGIC_SUBMENU_JUNCTION_INSET_X, rowY);
    }

    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    if (spell->count > 0) {
        if (spell->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE) {
            paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
        }
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, nameX, rowY,
                                           getMagicNamePtr(spell->id), paletteIndex);
        if (paletteIndex != BATTLE_COMMAND_TEXT_DISABLED) {
            stockRight = windowX + BATTLE_MAGIC_SUBMENU_STOCK_RIGHT;
            packetCursor = drawNumberMenuTintDefault(orderingTable, packetCursor,
                                                      ((u32)rowY << 16) | (u16)stockRight, spell->count);
        }
    }
    return packetCursor;
}

u8 *RenderBattleMagicSubmenuHeader(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context) {
    BattleCommandSubmenu *submenu = context.standard;
    s32 pageNavigationOffset;
    s32 windowX;
    s32 windowY;

    windowX = battleUiScratch->workRect.rect.x;
    battleUiScratch->iconClutOffset = 0;
    windowY = battleUiScratch->workRect.rect.y;

    switch (submenu->castCount) {
        case BATTLE_CAST_COUNT_DOUBLE:
            battleUiScratch->iconId = ICON_DOUBLE;
            pageNavigationOffset = BATTLE_DOUBLE_PAGE_NAVIGATION_X_OFFSET;
            break;
        case BATTLE_CAST_COUNT_TRIPLE:
            battleUiScratch->iconId = ICON_TRIPLE;
            pageNavigationOffset = BATTLE_TRIPLE_PAGE_NAVIGATION_X_OFFSET;
            break;
        default:
            battleUiScratch->iconId = ICON_MAGIC;
            pageNavigationOffset = BATTLE_MAGIC_PAGE_NAVIGATION_X_OFFSET;
            break;
    }

    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX, windowY);
    battleUiScratch->iconId = ICON_NUM;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX + BATTLE_MAGIC_QUANTITY_LABEL_X_OFFSET, windowY);
    return RenderBattlePageNavigationIndicators(orderingTable, packetCursor, pageNavigationOffset);
}

u8 *RenderBattleMagicSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    union BattleSubmenuRenderContext renderContext;
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    s32 windowProgress;
    u8 pageCount;

    if (battleUiScratch->frame.fields.frameAdvanced && submenu->windowProgress < 0) {
        submenu->windowProgress = 0;
    }
    if (submenu->windowProgress == 0) {
        return packetCursor;
    }

    packetCursor = RenderBattleTargetList(orderingTable, packetCursor);
    battleUiScratch->workRect.rect.x = BATTLE_SUBMENU_RECT_X;
    battleUiScratch->workRect.rect.y = BATTLE_SUBMENU_RECT_Y;
    battleUiScratch->workRect.rect.w = BATTLE_MAGIC_SUBMENU_WIDTH;
    battleUiScratch->workRect.rect.h = BATTLE_SUBMENU_RECT_HEIGHT;

    windowProgress = submenu->windowProgress;
    battleUiScratch->submenuWindowProgress = windowProgress >= 0 ? windowProgress : -windowProgress;
    battleUiScratch->submenuPageTransition = submenu->pageTransition;
    pageCount = submenu->pageCount;
    battleUiScratch->submenuVisibleRowCount = BATTLE_SUBMENU_ROWS_PER_PAGE;
    battleUiScratch->submenuPageCount = pageCount;

    if (submenu->noticeTimer != 0) {
        packetCursor = RenderBattleSelectionNotice(orderingTable, packetCursor, g_battleCommandMenuState.noticeWindowX,
                                   g_battleCommandMenuState.noticeWindowWidth);
    }

    renderContext.standard = submenu;
    return RenderBattleSubmenuPageTransition(
        orderingTable, packetCursor, renderContext,
        RenderBattleMagicSubmenuRow, RenderBattleMagicSubmenuHeader
    );
}


BattleCommandArgument *GetBattlePartyMagicList(s32 partySlotIndex) {
    return g_battleChars.chars[partySlotIndex].magicArgs;
}

void OpenBattleMagicSubmenu(s32 partySlotIndex, s32 submenuMode, s32 entryCount, s32 castCount,
                            BattleSubmenuEntryProvider getEntries) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;

    InitializeBattleCommandSubmenuSelection(partySlotIndex, submenuMode, BATTLE_COMMAND_MAGIC, entryCount,
                                            BATTLE_SUBMENU_INITIAL_SELECTION_COUNT, getEntries);
    updateCallback.withoutTask = UpdateBattleCommandSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderBattleMagicSubmenu, RenderBattleUnselectedTargetMarkers);

    battleUiScratch->workRect.submenu.x = BATTLE_SUBMENU_RECT_X;
    battleUiScratch->workRect.submenu.y = BATTLE_SUBMENU_RECT_Y;
    battleUiScratch->workRect.submenu.width = BATTLE_MAGIC_SUBMENU_WIDTH;
    battleUiScratch->workRect.submenu.height = BATTLE_SUBMENU_RECT_HEIGHT;
    submenu->castCount = castCount;
    SetBattleSubmenuRedrawRect(&battleUiScratch->workRect.submenu);
    UpdateBattleCommandSubmenu();
}

void ClearBattleSubmenuSelectedCounts(void) {
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    s32 entryIndex = 0;

    while (entryIndex < submenu->entryCount) {
        submenu->selectedCounts[entryIndex] = 0;
        entryIndex++;
    }
}
