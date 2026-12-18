#include "common.h"
#include "battle/bc_object18.h"
#include "battle/bc_object18_2.h"
#include "game.h"
#include "battle.h"
#include "battle/bc_object4.h"
#include "ui/icon.h"
#include "battle/bc_object17.h"
#include "battle/bc_object16.h"
#include "battle/bc_object21.h"
#include "battle_results/number.h"

/**
 * @file
 * @brief Battle command target selection, GF submenu rendering.
 */

enum {
    BATTLE_COMMAND_TARGET_STATE_INIT = 0,
    BATTLE_COMMAND_TARGET_STATE_INPUT = 1,
    BATTLE_COMMAND_TARGET_STATE_CONFIRM = 2,
    BATTLE_COMMAND_TARGET_STATE_CONFIRM_START = 3,
    BATTLE_COMMAND_TARGET_STATE_CONFIRM_WAIT = 4,
    BATTLE_COMMAND_TARGET_STATE_CANCEL = 5,
    BATTLE_COMMAND_TARGET_STATE_CANCEL_START = 6,
    BATTLE_COMMAND_TARGET_STATE_CANCEL_WAIT = 7
};

enum {
    BATTLE_GF_SUBMENU_HP_RIGHT = 150,
    BATTLE_GF_SUBMENU_TEXT_LOW_HP = 2
};

enum {
    BATTLE_GF_HP_LABEL_X_OFFSET = 110,
    BATTLE_GF_PAGE_NAVIGATION_X_OFFSET = 16
};

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

void UpdateBattleCommandTargetSubmenu(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandTargetSubmenu *submenu;
    BattleCommandTargetSubmenu *stateToUpdate;
    s32 dispatchState;
    u16 selectedTargetMask;
    s32 partySlotIndex;
    s32 repeatedInput;
    s32 pressedInput;

    selectedTargetMask = 0;

    if (IsBattleLimitBreakInputUiActive() != 0) {
        return;
    }

    submenu = &g_battleCommandSubmenuState.targeting;

    if (battleUiScratch->battleUiMode == BATTLE_UI_MODE_TARGET_SELECTION) {
        repeatedInput = battleUiScratch->input.masks.repeated;
        pressedInput = battleUiScratch->input.masks.pressed;
    } else {
        repeatedInput = 0;
        pressedInput = 0;
    }

    partySlotIndex = GetSelectedBattlePartyMember();

    if (partySlotIndex != submenu->partySlotIndex || partySlotIndex < 0) {
        battleUiScratch->battleUiMode = BATTLE_UI_MODE_NORMAL;
        battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        battleUiScratch->flags.masks.window &= ~BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;
        updateCallback.withTask = NULL;
        RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, NULL, NULL);
        return;
    }

    stateToUpdate = submenu;
    dispatchState = submenu->state;

dispatch:
    switch (dispatchState) {
    case BATTLE_COMMAND_TARGET_STATE_INIT: {
        BattleCommandMenuState *menu;
        BattleCommand *command;
        s32 submenuRowIndex;
        s32 targetX;
        s32 targetY;
        s32 listMode;

        menu = &g_battleCommandMenuState;

        if (menu->limitBreakTransitionProgress == BATTLE_COMMAND_LIMIT_SLIDE_SCALE) {
            command = menu->limitBreakCommand;
        } else {
            command = GetSelectedBattleCommand();
        }

        submenuRowIndex = menu->selectedCommandIndex;
        targetX = BATTLE_COMMAND_CURSOR_X;
        targetY = submenuRowIndex * BATTLE_COMMAND_ROW_HEIGHT + BATTLE_COMMAND_CURSOR_Y;
        listMode = battleUiScratch->frame.targetListFlags & BATTLE_SUBMENU_LIST_MODE_MASK;

        if (submenu->ignoreHeldRight == 0) {
            StartBattleTargetSelection(
                listMode,
                command->targetInfo,
                command->subMenuFlags,
                command->flags,
                targetX,
                targetY
            );
        } else {
            StartBattleTargetSelectionIgnoringHeldRight(
                listMode,
                command->targetInfo,
                command->subMenuFlags,
                command->flags,
                targetX,
                targetY
            );
        }

        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        g_battlePauseHelpText = NULL;
        stateToUpdate->state = BATTLE_COMMAND_TARGET_STATE_INPUT;
        return;
    }

    case BATTLE_COMMAND_TARGET_STATE_INPUT:
        selectedTargetMask = UpdateBattleTargetSelection();

        if ((selectedTargetMask & BATTLE_SUBMENU_TARGET_MASK) == 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_ERROR);
            dispatchState = BATTLE_COMMAND_TARGET_STATE_CANCEL;
            goto dispatch;
        }

        if ((repeatedInput & BATTLE_INPUT_CONFIRM) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CONFIRM);
            dispatchState = BATTLE_COMMAND_TARGET_STATE_CONFIRM;
            goto dispatch;
        }

        if ((pressedInput & BATTLE_INPUT_MENU_CLOSE) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_BACK);
            dispatchState = BATTLE_COMMAND_TARGET_STATE_CANCEL;
            goto dispatch;
        }

        if ((pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) == 0) {
            return;
        }

        if (CanSwitchBattleCommandPartyMember() == 0) {
            return;
        }

        PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CYCLE);
        battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        PrepareBattleCommandPartyMemberSwitch();
        return;

    case BATTLE_COMMAND_TARGET_STATE_CONFIRM: {
        void (*const appendSelectionForImmediateDispatch)() = AppendBattleCommandSelection;

        appendSelectionForImmediateDispatch(submenu->commandId, 0, selectedTargetMask, 0);
        DispatchBattleSelectionsToSeparateActionSlots(submenu->partySlotIndex);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
        SetBattleTargetListVisibility(0);
        RequestBattleTargetPartyPanel(0, 0);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        stateToUpdate->state = BATTLE_COMMAND_TARGET_STATE_CONFIRM_START;
        return;
    }

    case BATTLE_COMMAND_TARGET_STATE_CONFIRM_START:
        EnqueueBattleUiCommand(
            submenu->partySlotIndex,
            BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        stateToUpdate->state = BATTLE_COMMAND_TARGET_STATE_CONFIRM_WAIT;
        return;

    case BATTLE_COMMAND_TARGET_STATE_CONFIRM_WAIT:
        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        }

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        return;

    case BATTLE_COMMAND_TARGET_STATE_CANCEL:
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleTargetListVisibility(0);
        stateToUpdate->state = BATTLE_COMMAND_TARGET_STATE_CANCEL_START;
        return;

    case BATTLE_COMMAND_TARGET_STATE_CANCEL_START:
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        stateToUpdate->state = BATTLE_COMMAND_TARGET_STATE_CANCEL_WAIT;
        return;

    case BATTLE_COMMAND_TARGET_STATE_CANCEL_WAIT:
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            ReturnToBattleCommandMenuFromSubmenu();
            submenu->partySlotIndex = BATTLE_SUBMENU_CLOSED_SLOT;
        }

        return;
    }
}

u8 *RenderBattleTargetSelectionSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    return RenderBattleTargetList(orderingTable, packetCursor);
}

void InitializeBattleCommandTargetSubmenu(s32 partySlotIndex, s32 commandId, s32 subMenuFlags, s32 ignoreHeldRight) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandTargetSubmenu *submenu = &g_battleCommandSubmenuState.targeting;

    battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
    submenu->partySlotIndex = partySlotIndex;
    submenu->state = BATTLE_COMMAND_TARGET_STATE_INIT;
    submenu->commandId = commandId;
    submenu->subMenuFlags = subMenuFlags;
    submenu->ignoreHeldRight = ignoreHeldRight;
    battleUiScratch->battleUiMode = BATTLE_UI_MODE_TARGET_SELECTION;
    updateCallback.withoutTask = UpdateBattleCommandTargetSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderBattleTargetSelectionSubmenu, RenderBattleUnselectedTargetMarkers);
    UpdateBattleCommandTargetSubmenu();
}

u8 *RenderBattleGfSubmenuRow(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context, s32 entryIndex) {
    BattleCommandSubmenu *submenu = context.standard;
    BattleCommandArgument *gfEntries;
    BattleCommandArgument *gfEntry;
    s32 windowX;
    s32 textX;
    u32 rowPosition;
    s32 gfIndex;
    s32 currentHp;
    s32 paletteIndex;
    s32 gfFlags;
    s32 remainingCount;
    u8 gfId;

    windowX = battleUiScratch->workRect.rect.x;
    textX = windowX + BATTLE_SUBMENU_NAME_INSET_X;
    rowPosition = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    rowPosition += (entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;

    gfEntries = submenu->getEntries(submenu->partySlotIndex);
    gfEntry = &gfEntries[entryIndex];
    remainingCount = gfEntry->count - submenu->selectedCounts[entryIndex];
    if (remainingCount <= 0) {
        return packetCursor;
    }

    gfId = gfEntry->id;
    gfIndex = gfId - BATTLE_GF_ID_BASE;
    gfFlags = g_battleChars.gfs[gfIndex].flags;
    currentHp = g_battleChars.gfs[gfIndex].hp;

    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    if (gfFlags & GF_STATS_LOW_HP) {
        paletteIndex = BATTLE_GF_SUBMENU_TEXT_LOW_HP;
    }
    if (gfEntry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
    }

    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, rowPosition, getMagicNamePtr(gfId), paletteIndex);

    textX = windowX + BATTLE_GF_SUBMENU_HP_RIGHT;
    rowPosition = (rowPosition << 16) | (u16)textX;
    return drawNumber(orderingTable, (SPRT *)packetCursor, rowPosition,
                      currentHp, BATTLE_SUBMENU_NUMBER_SPRITE_COLOR, paletteIndex);
}

u8 *RenderBattleGfSubmenuHeader(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context) {
    s32 windowX = battleUiScratch->workRect.rect.x;
    s32 windowY = battleUiScratch->workRect.rect.y;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_GF;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX, windowY);
    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_HP;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX + BATTLE_GF_HP_LABEL_X_OFFSET, windowY);
    return RenderBattlePageNavigationIndicators(orderingTable, packetCursor, BATTLE_GF_PAGE_NAVIGATION_X_OFFSET);
}

u8 *RenderBattleGfSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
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
    battleUiScratch->workRect.rect.w = submenu->windowWidth;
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
    return RenderBattleSubmenuPageTransition(orderingTable, packetCursor, renderContext, RenderBattleGfSubmenuRow, RenderBattleGfSubmenuHeader);
}

BattleCommandArgument *GetBattleGfList(s32 partySlotIndex) {
    return g_battleChars.chars[partySlotIndex].gfArgs;
}

s32 GetBattleGfSubmenuWidth(s32 partySlotIndex) {
    return 0xA2;
}
