#include "common.h"
#include "battle.h"
#include "game.h"
#include "psxsdk/libetc.h"
#include "battle/bc_object4.h"
#include "gamestate.h"
#include "btl_anim.h"
#include "psxsdk/libapi.h"
#include "battle/bc_object7.h"
#include "ui/icon.h"
#include "ui/text.h"
#include "battle/bc_object16.h"
#include "kernel.h"
#include "battle/bc_object17.h"
#include "status.h"
#include "battle/bc_object12.h"
#include "battle/bc_object8.h"
#include "battle/bc_object20.h"
#include "battle/bc_object9.h"

/**
 * @file
 * @brief Battle command submenu navigation, target selection, target projection.
 */

enum {
    BATTLE_TARGET_SELECTION_STATE_INIT = 0,
    BATTLE_TARGET_SELECTION_STATE_RESUME = 1,
    BATTLE_TARGET_LIST_MODE_OFF = 0,
    BATTLE_TARGET_LIST_MODE_ON = 1,
    BATTLE_TARGET_FORCE_LIST_ON = 0x10,
    BATTLE_TARGET_LIST_MODE_UNINITIALIZED = 0xFF,
    BATTLE_TARGET_FIRST_ENEMY_MASK = 0x08,
    BATTLE_TARGET_PARTY_LIST_X = 126,
    BATTLE_TARGET_PARTY_LIST_WIDTH = 92,
    BATTLE_TARGET_ENEMY_LIST_X = 18,
    BATTLE_TARGET_ENEMY_LIST_PADDING = 18,
    BATTLE_TARGET_ENEMY_LIST_MIN_WIDTH = 108,
    BATTLE_TARGET_LIST_FULLY_OPEN = 0x1000,
    BATTLE_TARGET_LIST_ENEMIES = 1,
    BATTLE_TARGET_LIST_PARTY = 2,
    BATTLE_TARGET_MASK_PAST_END = BATTLE_TARGET_MASK_ALL_BITS + 1,
    BATTLE_TARGET_MASK_HIGHEST_BIT = BATTLE_TARGET_MASK_PAST_END >> 1,
    BATTLE_TARGET_MOVEMENT_SHIFT = 2
};

enum {
    BATTLE_UI_ENEMY_NAME_CAPACITY = 32
};

enum {
    BATTLE_TARGET_LINK_GROUP = 0,
    BATTLE_TARGET_LINK_OVERALL = 1,
    BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT = 4,
    BATTLE_TARGET_GROUP_MASK_SHIFT = 16,
    BATTLE_TARGET_RANGE_END_SHIFT = 16,
    BATTLE_TARGET_RANGE_SLOT_MASK = 0xFF,
    BATTLE_TARGET_NO_WRAP_SHIFT = 31
};

enum {
    BATTLE_TARGET_PROJECTION_SCREEN_X = 0,
    BATTLE_TARGET_PROJECTION_NEGATIVE_DEPTH = 2
};

enum {
    BATTLE_TARGET_SORT_SAMPLE_X_OFFSET = 0x80,
    BATTLE_TARGET_SORT_ANGLE_BIAS = 0x200,
    BATTLE_TARGET_SORT_ANGLE_MASK = 0xFFF,
    BATTLE_TARGET_SORT_ANGLE_LIMIT_0 = 0x400,
    BATTLE_TARGET_SORT_ANGLE_LIMIT_1 = 0x801,
    BATTLE_TARGET_SORT_ANGLE_LIMIT_2 = 0xC00
};

enum {
    BATTLE_TARGET_NAVIGATION_SORT_BY_SCREEN_X = 1,
    BATTLE_TARGET_NAVIGATION_SWAP_DIRECTION_PAIRS = 2,
    BATTLE_TARGET_NAVIGATION_SWAP_HORIZONTAL_INPUT = 4
};

enum {
    BATTLE_TARGET_NAVIGATION_DEFAULT = 0,
    BATTLE_TARGET_NAVIGATION_FIRST_QUADRANT =
        BATTLE_TARGET_NAVIGATION_SORT_BY_SCREEN_X | BATTLE_TARGET_NAVIGATION_SWAP_DIRECTION_PAIRS,
    BATTLE_TARGET_NAVIGATION_SECOND_QUADRANT = BATTLE_TARGET_NAVIGATION_SWAP_HORIZONTAL_INPUT,
    BATTLE_TARGET_NAVIGATION_THIRD_QUADRANT =
        BATTLE_TARGET_NAVIGATION_SORT_BY_SCREEN_X | BATTLE_TARGET_NAVIGATION_SWAP_HORIZONTAL_INPUT
};

#define BATTLE_TARGET_SORT_NO_WRAP 0x80000000U
#define BATTLE_TARGET_NAVIGATION_DEPTH_THRESHOLD 2896.7468175388967


enum {
    BATTLE_TARGET_CURSOR_PARTY = 2,
    BATTLE_TARGET_CURSOR_ENEMY = 3,
    BATTLE_TARGET_CURSOR_ALTERNATE_ENEMY = 6,
    BATTLE_TARGET_CURSOR_LIST_INSET_X = 7,
    BATTLE_TARGET_CURSOR_ANCHOR_OFFSET_Y = 3,
    BATTLE_TARGET_LIST_MIN_ROWS = 3,
    BATTLE_TARGET_LIST_ROW_BASE_Y = 203
};

enum {
    BATTLE_TARGET_CURSOR_OFFSCREEN = -128
};

enum {
    BATTLE_SUBMENU_CURSOR_INSET_X = 7,
    BATTLE_SUBMENU_CURSOR_INSET_Y = 9
};

typedef enum {
    BATTLE_COMMAND_SUBMENU_STATE_INIT = 0,
    BATTLE_COMMAND_SUBMENU_STATE_OPEN = 1,
    BATTLE_COMMAND_SUBMENU_STATE_PAGE_TRANSITION = 2,
    BATTLE_COMMAND_SUBMENU_STATE_INPUT_INIT = 3,
    BATTLE_COMMAND_SUBMENU_STATE_INPUT = 4,
    BATTLE_COMMAND_SUBMENU_STATE_PREVIOUS_SLOT = 5,
    BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT = 6,
    BATTLE_COMMAND_SUBMENU_STATE_CLOSE_WAIT = 7,
    BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INIT = 8,
    BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INPUT = 9,
    BATTLE_COMMAND_SUBMENU_STATE_SELECTION_CLOSE_WAIT = 10,
    BATTLE_COMMAND_SUBMENU_STATE_ROLLBACK_SELECTION = 11,
    BATTLE_COMMAND_SUBMENU_STATE_RESET_SELECTION = 12,
    BATTLE_COMMAND_SUBMENU_STATE_RESET_WAIT = 13,
    BATTLE_COMMAND_SUBMENU_STATE_COMMIT_SELECTION = 14,
    BATTLE_COMMAND_SUBMENU_STATE_FINALIZE_SELECTIONS = 15,
    BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_TRANSITION = 16,
    BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_WAIT = 17,
    BATTLE_COMMAND_SUBMENU_STATE_ACTION_CLOSE = 18,
    BATTLE_COMMAND_SUBMENU_STATE_ACTION_START = 19,
    BATTLE_COMMAND_SUBMENU_STATE_ACTION_WAIT = 20,
    BATTLE_COMMAND_SUBMENU_STATE_EXIT_WAIT = 21,
    BATTLE_COMMAND_SUBMENU_STATE_VALIDATE_ENTRY = 22,
    BATTLE_COMMAND_SUBMENU_STATE_ERROR_INIT = 23,
    BATTLE_COMMAND_SUBMENU_STATE_ERROR_WAIT = 24,
    BATTLE_COMMAND_SUBMENU_STATE_PAGE_NEXT = 25,
    BATTLE_COMMAND_SUBMENU_STATE_PAGE_PREVIOUS = 26
} BattleCommandSubmenuState;

enum {
    BATTLE_TARGET_INFO_COUNT_SHIFT = 4,
    BATTLE_SELECTION_MULTI_TARGET = 0x8000
};

enum {
    BATTLE_TARGET_LIST_SELECTION_ACTIVE = 1,
    BATTLE_TARGET_LIST_SELECTION_ALTERNATE = -2,
    BATTLE_TARGET_LIST_BACKGROUND_OFFSET = 8,
    BATTLE_TARGET_LIST_ORDERING_TABLE_BUCKET = 1,
    BATTLE_TARGET_LIST_TEXT_INSET_X = 10,
    BATTLE_TARGET_LIST_TEXT_INSET_Y = 9,
    BATTLE_TARGET_LIST_ROW_HEIGHT = 13
};

enum {
    BATTLE_MARKER_CELL_COUNT_SHIFT = 16,
    BATTLE_MARKER_CELL_OFFSET_MASK = 0xFFFF
};

enum {
    BATTLE_ENEMY_NAME_REFERENCE = 3,
    BATTLE_ENEMY_NAME_REFERENCE_BASE = 0x30,
    BATTLE_ENEMY_CHARACTER_REFERENCE_LIMIT = 16,
    BATTLE_ENEMY_GRIEVER_REFERENCE = 0x20
};

enum {
    BATTLE_TARGET_COORDINATE_BITS = 16,
    BATTLE_GTE_CLIP_FLAG_MASK = 0x66000,
    BATTLE_SCREEN_MIN_X = -0x30,
    BATTLE_SCREEN_MAX_X = 0x171,
    BATTLE_SCREEN_MIN_Y = -0x30,
    BATTLE_SCREEN_MAX_Y = 0x109
};

typedef union {
    SVECTOR vector;
    struct {
        u32 xy;
        u32 zAndPad;
    } packed;
} BattleTargetAnchorPoint;

typedef union {
    s32 packed;
    DVECTOR coordinates;
} BattleTargetScreenPosition;

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

union BattleTargetProjectionWorkspace {
    BattleTargetProjection bySlot[BATTLE_TARGET_SLOT_COUNT];
    s16 axisCoordinates[BATTLE_TARGET_SLOT_COUNT * BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT];
};

extern u16 g_battleTargetNavigationDirectionFlags;
extern u16 g_battleTargetNavigationCameraAngle;
extern DVECTOR g_battleFallbackTargetBottomAnchors[];
extern u32 g_battleTargetProjectionSequenceNumber;
extern BattleTargetProjectionFrame g_battleTargetProjectionFrames[BATTLE_TARGET_PROJECTION_FRAME_COUNT];
extern s32 g_battleTargetProjectionWriteIndex;
extern s32 g_battleTargetProjectionReadIndex;
extern BattleTargetProjectionFrame *g_battleTargetProjectionWriteFrame;
extern BattleTargetProjectionFrame *g_battleTargetProjectionReadFrame;

typedef struct {
    u8 text[BATTLE_UI_ENEMY_NAME_CAPACITY];
} BattleUiEnemyName;

extern BattleUiEnemyName g_battleUiEnemyNameCache[BATTLE_UI_ENEMY_COUNT];

typedef struct {
    u8 *name;
    s16 projectedCursorX;
    s16 projectedCursorY;
    s16 listCursorX;
    s16 listCursorY;
    u8 cursorFlags;
    u8 hasProjectedPosition;
    u8 partyMemberSelectable;
    u8 reserved0F;
} BattleTargetCursorEntry;

extern BattleTargetCursorEntry g_battleTargetCursorEntries[BATTLE_TARGET_SLOT_COUNT];
extern u16 g_battleUiTargetMaskWithKoParty;


void InitializeBattleTargetSelection(s32 listMode, s32 targetInfo, s32 statusWindowFlags, s32 entryFlags,
                   s32 menuCursorX, s32 menuCursorY);

void LoadBattleTargetCameraMatrixToGTE(void);

static void UpdateBattleTargetCursorEntries(BattleTargetSelection *selection, s32 availableMask);

s32 GetBattleSubmenuLastPopulatedIndex(s32 partySlotIndex) {
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    BattleCommandArgument *entry = submenu->getEntries(partySlotIndex);
    s32 entryIndex = 0;
    s32 lastPopulatedIndex = 0;

    while (entryIndex < submenu->entryCount) {
        if (entry->id != 0 && entry->count != 0) {
            lastPopulatedIndex = entryIndex;
        }
        entryIndex++;
        entry++;
    }
    return lastPopulatedIndex;
}

s32 IsBattleSpellCastCountAllowed(u32 battleStatus, s32 castCount) {
    if (castCount == BATTLE_CAST_COUNT_TRIPLE && (battleStatus & BATTLE_STATUS_TRIPLE)) {
        return 1;
    }
    if (castCount == BATTLE_CAST_COUNT_DOUBLE && (battleStatus & BATTLE_STATUS_DOUBLE)) {
        return 1;
    }
    if (castCount == BATTLE_CAST_COUNT_SINGLE) {
        return 1;
    }
    return 0;
}

void UpdateBattleSubmenuCursorCounts(BattleCommandSubmenu *submenu) {
    s32 remainingSelections = submenu->selectionCount;

    if (remainingSelections >= 2) {
        remainingSelections -= submenu->selectionIndex;
        SetBattleCursorSelectionCount(BATTLE_UI_CURSOR_PRIMARY, remainingSelections);
        SetBattleCursorSelectionCount(BATTLE_UI_CURSOR_SECONDARY, remainingSelections);
    }
}

void UpdateBattleCommandSubmenu(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandSubmenu *menu;
    BattleHudEntry *hudEntry;
    BattleCharData *character;
    u8 *menuStateField;
    u8 dispatchState;
    s32 targetMask;
    s32 lastPopulatedIndex;
    u16 heldInput;
    u16 pressedInput;
    u16 repeatedInput;

    targetMask = 0;
    menu = &g_battleCommandSubmenuState.standard;

    hudEntry = g_battleHudEntries;
    hudEntry = &hudEntry[menu->partySlotIndex];

    if (IsBattleLimitBreakInputUiActive() != 0) {
        goto return_without_redraw;
    }

    if (battleUiScratch->battleUiMode == BATTLE_UI_MODE_TARGET_SELECTION) {
        heldInput = battleUiScratch->input.masks.held;
        repeatedInput = battleUiScratch->input.masks.repeated;
        pressedInput = battleUiScratch->input.masks.pressed;
    } else {
        heldInput = 0;
        repeatedInput = 0;
        pressedInput = repeatedInput;
    }

    if ((heldInput & (PADLleft | PADLright)) != 0) {
        repeatedInput &= ~(PADLup | PADLdown);
        pressedInput &= ~(PADLup | PADLdown);
    }

    {
        s32 selectedPartySlot;

        selectedPartySlot = GetSelectedBattlePartyMember();

        if (menu->submenuMode != BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK) {
            if (menu->windowProgress == BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
                battleUiScratch->flags.masks.window |= BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;
            } else {
                battleUiScratch->flags.masks.window &= ~BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;
            }
        }

        if ((selectedPartySlot != menu->partySlotIndex) ||
            (selectedPartySlot < 0)) {
            menu->windowProgress = 0;

            hudEntry->savedMenuCursors[menu->submenuMode] =
                menu->selectionIndices[menu->selectionIndex];

            menu->noticeTimer = 0;

            battleUiScratch->battleUiMode =
                BATTLE_UI_MODE_NORMAL;

            battleUiScratch->flags.masks.window &= ~BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;

            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);

            g_battlePauseHelpText = NULL;

            battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
            SetBattleAtbWaitRequest(0);
            updateCallback.withTask = NULL;
            RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, NULL, NULL);
            ClearBattleCommandSelections();
            ClearBattleSubmenuSelectedCounts();

            goto return_without_redraw;
        }

        character = &g_battleChars.chars[selectedPartySlot];

        lastPopulatedIndex = GetBattleSubmenuLastPopulatedIndex(selectedPartySlot);
    }

    menu->lastPopulatedIndex = lastPopulatedIndex;

    {
        s32 pageCount;

        pageCount = menu->lastPopulatedIndex;

        if (pageCount == 0) {
            pageCount = 1;
        }

        pageCount = (pageCount + BATTLE_SUBMENU_ROWS_PER_PAGE) / BATTLE_SUBMENU_ROWS_PER_PAGE;

        dispatchState = menu->state;
        menuStateField = &menu->state;
        menu->pageCount = pageCount;
    }

dispatch:
    switch (dispatchState) {
    case BATTLE_COMMAND_SUBMENU_STATE_INIT:
    {
        s32 cursorX;
        s32 cursorY;
        s32 entryIndex;

        menu->windowProgress = 0;

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK) {
            menu->suppressInitialRightInput = 1;
        }

        entryIndex = menu->selectionIndices[menu->selectionIndex];
        cursorY = entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE;
        cursorY *= BATTLE_SUBMENU_ROW_HEIGHT;

        cursorX = menu->cursorBaseX;
        cursorX += BATTLE_SUBMENU_CURSOR_INSET_X;
        cursorY += menu->cursorBaseY;
        cursorY += BATTLE_SUBMENU_CURSOR_INSET_Y;

        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleAtbWaitRequest(1);

        SetBattleCursorPosition(cursorX, cursorY, 1, BATTLE_UI_CURSOR_PRIMARY);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_SECONDARY);

        UpdateBattleSubmenuCursorCounts(menu);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_OPEN;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_OPEN:
        UpdateBattleSubmenuCursorCounts(menu);

        menu->windowProgress += BATTLE_MENU_TRANSITION_STEP;

        SetBattleAtbWaitRequest(1);

        if (menu->windowProgress >= BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_SUBMENU);

            menu->windowProgress = BATTLE_COMMAND_MENU_TRANSITION_COMPLETE;
            *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT_INIT;
        }

        if (pressedInput & BATTLE_INPUT_MENU_CLOSE) {
            goto cancel_selection;
        }

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_PAGE_TRANSITION:
    {
        s32 pageProgress;

        SetBattleAtbWaitRequest(1);
        UpdateBattleSubmenuCursorCounts(menu);

        pageProgress =
            (u16)menu->pageTransition +
            (u16)menu->pageTransitionStep;

        menu->pageTransition = pageProgress;

        pageProgress = (s16)pageProgress;

        if (pageProgress < 0) {
            pageProgress = -pageProgress;
        }

        if (pageProgress >= BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_SUBMENU);

            menu->pageTransition = 0;

            battleUiScratch->submenuAdjacentPageIndex =
                battleUiScratch->submenuPageIndex;

            *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT;
        }

        if (pressedInput & BATTLE_INPUT_MENU_CLOSE) {
            goto cancel_selection;
        }

        if (menu->pageCount < 2) {
            goto update_redraw_bounds;
        }

        if (pressedInput & PADLright) {
            goto next_page;
        }

        if (pressedInput & PADLleft) {
            goto previous_page;
        }

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_INPUT_INIT:
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleAtbWaitRequest(1);

        if (menu->suppressInitialRightInput != 0) {
            if (heldInput & PADLright) {
                heldInput &= ~PADLright;
                repeatedInput &= ~PADLright;
                pressedInput &= ~PADLright;

                goto handle_input;
            }
        }

        menu->suppressInitialRightInput = 0;
        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT;

    case BATTLE_COMMAND_SUBMENU_STATE_INPUT:
handle_input:
    {
        s32 entryIndex;
        s32 row;

        entryIndex = menu->selectionIndices[menu->selectionIndex];

        row = entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE;

        if (repeatedInput & BATTLE_INPUT_CONFIRM) {
            dispatchState = BATTLE_COMMAND_SUBMENU_STATE_VALIDATE_ENTRY;
            goto dispatch;
        }

        if (pressedInput & BATTLE_INPUT_MENU_CLOSE) {
cancel_selection:
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_BACK);

            dispatchState = BATTLE_COMMAND_SUBMENU_STATE_PREVIOUS_SLOT;
            goto dispatch;
        }

        if (menu->entryCount >= 2) {
            s32 visibleRowCount;

            visibleRowCount = menu->visibleRowCount;

            if (repeatedInput & PADLdown) {
                row++;

                if (row >= visibleRowCount) {
                    row = 0;
                }

                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);
            }

            if (repeatedInput & PADLup) {
                row--;

                if (row < 0) {
                    row = visibleRowCount - 1;
                }

                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);
            }
        }

        if (menu->pageCount >= 2) {
            if (repeatedInput & PADLright) {
next_page:
                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_PAGE);

                dispatchState = BATTLE_COMMAND_SUBMENU_STATE_PAGE_NEXT;
                goto dispatch;
            }

            if (repeatedInput & PADLleft) {
previous_page:
                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_PAGE);

                dispatchState = BATTLE_COMMAND_SUBMENU_STATE_PAGE_PREVIOUS;
                goto dispatch;
            }
        }

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_MAGIC) {
            if (IsBattleSpellCastCountAllowed(
                    character->battleStatus,
                    menu->castCount) == 0) {
                dispatchState = BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT;
                goto dispatch;
            }

            if (character->persistentStatus & STATUS_SILENCE) {
                dispatchState = BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT;
                goto dispatch;
            }
        }

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_GF) {
            if (character->persistentStatus & STATUS_SILENCE) {
                dispatchState = BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT;
                goto dispatch;
            }
        }

        if (pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) {
            if (CanSwitchBattleCommandPartyMember() != 0) {
                s32 windowProgress;

                QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
                QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
                SetBattleTargetListVisibility(-1);

                windowProgress = menu->windowProgress;
                menu->windowProgress = -windowProgress;

                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CYCLE);

                hudEntry->savedMenuCursors[menu->submenuMode] =
                    menu->selectionIndices[menu->selectionIndex];

                NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

                *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_EXIT_WAIT;

                goto update_redraw_bounds;
            }
        }

        entryIndex /= BATTLE_SUBMENU_ROWS_PER_PAGE;
        entryIndex *= BATTLE_SUBMENU_ROWS_PER_PAGE;
        entryIndex += row;

        {
            s32 cursorX;
            BattleCommandArgument *entries;
            BattleCommandArgument *entry;

            row *= BATTLE_SUBMENU_ROW_HEIGHT;

            cursorX = menu->cursorBaseX + BATTLE_SUBMENU_CURSOR_INSET_X;
            row += menu->cursorBaseY;

            menu->selectionIndices[menu->selectionIndex] =
                entryIndex;

            SetBattleCursorPosition(cursorX, row + BATTLE_SUBMENU_CURSOR_INSET_Y, 1, BATTLE_UI_CURSOR_PRIMARY);
            SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_SECONDARY);

            UpdateBattleSubmenuCursorCounts(menu);

            entries =
                menu->getEntries(menu->partySlotIndex);

            entry = &entries[entryIndex];

            if (!(entry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY)) {
                g_battlePauseHelpText =
                    menu->getEntryDescription(entry->id);
            } else {
                g_battlePauseHelpText = NULL;
            }
        }

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_EXIT_WAIT:
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            goto update_redraw_bounds;
        }

        goto close_menu;

    case BATTLE_COMMAND_SUBMENU_STATE_VALIDATE_ENTRY:
    {
        BattleCommandArgument *entries;
        s32 entryIndex;
        s32 remainingCount;
        s32 submenuMode;

        entryIndex = menu->selectionIndices[menu->selectionIndex];

        entries = menu->getEntries(menu->partySlotIndex);
        entries = &entries[entryIndex];

        submenuMode = menu->submenuMode;
        remainingCount = entries->count;

        if ((submenuMode != BATTLE_COMMAND_SUBMENU_MODE_MAGIC) &&
            (submenuMode != BATTLE_COMMAND_SUBMENU_MODE_GF)) {
            remainingCount -= menu->selectedCounts[entryIndex];
        }

        if (remainingCount > 0) {
            if (!(entries->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE)) {
                menu->selectionIndices[menu->selectionIndex] =
                    entryIndex;

                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CONFIRM);

                dispatchState =
                    BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INIT;
                goto dispatch;
            }
        }

        PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_ERROR);

        dispatchState = BATTLE_COMMAND_SUBMENU_STATE_ERROR_INIT;
        goto dispatch;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_ERROR_INIT:
        menu->noticeTimer = BATTLE_MENU_RETURN_WAIT_FRAMES;

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_ERROR_WAIT;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_ERROR_WAIT:
        menu->noticeTimer--;

        if (pressedInput & BATTLE_INPUT_WAIT_EXIT_MASK) {
            menu->noticeTimer = 0;

            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

            *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT;
        }

        if (menu->noticeTimer < 2) {
            menu->noticeTimer = 0;

            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

            *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT;
        }

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_PAGE_NEXT:
    {
        s32 entryIndex;
        s32 pageCount;
        s32 nextPageNumber;

        g_battlePauseHelpText = NULL;

        entryIndex = menu->selectionIndices[menu->selectionIndex];

        UpdateBattleSubmenuCursorCounts(menu);

        battleUiScratch->submenuAdjacentPageIndex =
            entryIndex / BATTLE_SUBMENU_ROWS_PER_PAGE;

        entryIndex += BATTLE_SUBMENU_ROWS_PER_PAGE;

        pageCount = entryIndex;

        if (pageCount == 0) {
            pageCount = 1;
        }

        nextPageNumber = (pageCount + BATTLE_SUBMENU_ROWS_PER_PAGE) / BATTLE_SUBMENU_ROWS_PER_PAGE;

        pageCount = lastPopulatedIndex;

        if (pageCount == 0) {
            pageCount = 1;
        }

        pageCount = (pageCount + BATTLE_SUBMENU_ROWS_PER_PAGE) / BATTLE_SUBMENU_ROWS_PER_PAGE;

        if (pageCount < nextPageNumber) {
            entryIndex %= BATTLE_SUBMENU_ROWS_PER_PAGE;
        }

        menu->pageTransition = -BATTLE_MENU_TRANSITION_STEP;
        menu->pageTransitionStep = -BATTLE_MENU_TRANSITION_STEP;

        battleUiScratch->submenuPageIndex =
            entryIndex / BATTLE_SUBMENU_ROWS_PER_PAGE;

        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_SUBMENU);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_PAGE_TRANSITION;

        menu->selectionIndices[menu->selectionIndex] =
            entryIndex;

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_PAGE_PREVIOUS:
    {
        s32 entryIndex;

        entryIndex = menu->selectionIndices[menu->selectionIndex];

        battleUiScratch->submenuAdjacentPageIndex =
            entryIndex / BATTLE_SUBMENU_ROWS_PER_PAGE;

        entryIndex -= BATTLE_SUBMENU_ROWS_PER_PAGE;

        g_battlePauseHelpText = NULL;

        UpdateBattleSubmenuCursorCounts(menu);

        if (entryIndex < 0) {
            entryIndex += BATTLE_SUBMENU_ROWS_PER_PAGE;
            entryIndex += (menu->pageCount - 1) * BATTLE_SUBMENU_ROWS_PER_PAGE;
        }

        menu->pageTransition = BATTLE_MENU_TRANSITION_STEP;
        menu->pageTransitionStep = BATTLE_MENU_TRANSITION_STEP;

        battleUiScratch->submenuPageIndex =
            entryIndex / BATTLE_SUBMENU_ROWS_PER_PAGE;

        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_SUBMENU);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_PAGE_TRANSITION;

        menu->selectionIndices[menu->selectionIndex] =
            entryIndex;

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_PREVIOUS_SLOT:
    {
        s32 selectionSlot;
        s32 selectionCount;
        s32 selectedEntryIndex;
        u8 entryIndex;

        selectionSlot = menu->selectionIndex;

        if (selectionSlot == 0) {
            dispatchState = BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT;
            goto dispatch;
        }

        menu->selectionIndex = selectionSlot - 1;

        selectionCount = GetBattleCommandSelectionCount();

        selectedEntryIndex = GetBattleCommandSelectionEntryIndex(selectionCount - 1);

        menu->selectedCounts[selectedEntryIndex]--;

        UndoLastBattleCommandSelection();

        entryIndex =
            menu->selectionIndices[menu->selectionIndex];

        battleUiScratch->submenuPageIndex =
            entryIndex / BATTLE_SUBMENU_ROWS_PER_PAGE;

        dispatchState = BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INIT;
        goto dispatch;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_CLOSE_INIT:
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_CLOSE_WAIT;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_CLOSE_WAIT:
    {
        s32 noSelection;

        noSelection = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        battleUiScratch->selectionIndex = noSelection;
        battleUiScratch->flags.masks.window &= ~BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;

        ClearBattleCommandSelections();
        ClearBattleSubmenuSelectedCounts();

        hudEntry->savedMenuCursors[menu->submenuMode] =
            menu->selectionIndices[menu->selectionIndex];

        menu->noticeTimer = 0;

        BattleCommandSubmenuCloseStub();

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            ReturnToBattleCommandMenuFromSubmenu();

            menu->partySlotIndex = BATTLE_SUBMENU_CLOSED_SLOT;
            battleUiScratch->selectionIndex = noSelection;
        }

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INIT:
    {
        BattleCommandArgument *entries;
        BattleCommandArgument *entry;
        s32 entryIndex;
        s32 cursorX;
        s32 cursorY;
        s32 targetListFlags;
        s32 targetInfo;
        s32 statusWindowFlags;
        s32 entryFlags;

        g_battlePauseHelpText = NULL;

        entryIndex =
            menu->selectionIndices[menu->selectionIndex];

        entries =
            menu->getEntries(menu->partySlotIndex);

        entry = &entries[entryIndex];

        cursorY = entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE;
        cursorY *= BATTLE_SUBMENU_ROW_HEIGHT;

        cursorX = menu->cursorBaseX;
        cursorX += BATTLE_SUBMENU_CURSOR_INSET_X;
        cursorY += menu->cursorBaseY;

        targetListFlags = battleUiScratch->frame.targetListFlags;
        targetInfo = entry->targetInfo;
        statusWindowFlags = entry->statusWindowFlags;
        entryFlags = entry->flags;

        cursorY += BATTLE_SUBMENU_CURSOR_INSET_Y;

        StartBattleTargetSelection(
            targetListFlags & BATTLE_SUBMENU_LIST_MODE_MASK,
            targetInfo,
            statusWindowFlags,
            entryFlags,
            cursorX,
            cursorY
        );

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INPUT;

        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleAtbWaitRequest(0);

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_SELECTION_INPUT:
    {
        BattleCommandArgument *entries;
        BattleCommandArgument *entry;
        s32 entryIndex;
        s32 submenuMode;

        targetMask = UpdateBattleTargetSelection();

        if ((targetMask & BATTLE_SUBMENU_TARGET_MASK) == 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_ERROR);

            dispatchState = BATTLE_COMMAND_SUBMENU_STATE_RESET_SELECTION;
            goto dispatch;
        }

        submenuMode = menu->submenuMode;

        if (submenuMode == BATTLE_COMMAND_SUBMENU_MODE_MAGIC) {
            s32 remainingCasts;

            remainingCasts = menu->castCount;

            if (remainingCasts >= BATTLE_CAST_COUNT_DOUBLE) {
                remainingCasts -= GetBattleCommandSelectionCount();

                SetBattleCursorSelectionCount(BATTLE_UI_CURSOR_SECONDARY, remainingCasts);

                if (GetBattleTargetListMode() == BATTLE_TARGET_LIST_MODE_ON) {
                    SetBattleCursorSelectionCount(BATTLE_UI_CURSOR_PRIMARY, remainingCasts);
                }
            }

            entryIndex =
                menu->selectionIndices[menu->selectionIndex];

            entries =
                menu->getEntries(menu->partySlotIndex);

            entry = &entries[entryIndex];

            remainingCasts = entry->count;

            if (remainingCasts <= 0) {
                goto clear_selections;
            }
        }

        if (GetBattleTargetListMode() == BATTLE_TARGET_LIST_MODE_OFF) {
            s32 selectionCount;

            selectionCount = menu->selectionCount;

            if (selectionCount >= 2) {
                SetBattleCursorSelectionCount(
                    BATTLE_UI_CURSOR_PRIMARY,
                    selectionCount - menu->selectionIndex
                );
            }
        }

        if (repeatedInput & BATTLE_INPUT_CONFIRM) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CONFIRM);

            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_COMMIT_SELECTION;
            goto dispatch;
        }

        if (targetMask & BATTLE_SELECTION_NO_CURSOR) {
            targetMask &= ~BATTLE_SELECTION_NO_CURSOR;

            battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_COMMIT_SELECTION;
            goto dispatch;
        }

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_MAGIC) {
            if (IsBattleSpellCastCountAllowed(
                    character->battleStatus,
                    menu->castCount) == 0) {
                goto clear_selections;
            }

            if (character->persistentStatus & STATUS_SILENCE) {
                goto clear_selections;
            }
        }

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_GF) {
            if (character->persistentStatus & STATUS_SILENCE) {
                goto clear_selections;
            }
        }

        if (pressedInput & BATTLE_INPUT_MENU_CLOSE) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_BACK);

            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_ROLLBACK_SELECTION;
            goto dispatch;
        }

        if (!(pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER)) {
            goto update_redraw_bounds;
        }

        if (CanSwitchBattleCommandPartyMember() == 0) {
            goto update_redraw_bounds;
        }

        {
            s32 windowProgress;

            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CYCLE);
            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
            SetBattleTargetListVisibility(-1);

            windowProgress = menu->windowProgress;
            menu->windowProgress = -windowProgress;
        }

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        *menuStateField =
            BATTLE_COMMAND_SUBMENU_STATE_SELECTION_CLOSE_WAIT;

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_SELECTION_CLOSE_WAIT:
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            goto update_redraw_bounds;
        }

        battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

close_menu:
        menu->partySlotIndex = BATTLE_SUBMENU_CLOSED_SLOT;
        menu->noticeTimer = 0;

        PrepareBattleCommandPartyMemberSwitch();

        updateCallback.withTask = NULL;
        RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, NULL, NULL);

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_ROLLBACK_SELECTION:
    {
        BattleCommandArgument *entries;
        BattleCommandArgument *entry;
        s32 selectionCount;
        s32 selectedEntryIndex;
        s32 entryIndex;
        s32 cursorX;
        s32 cursorY;
        s32 targetListFlags;
        s32 resumeTargetMask;
        s32 resumeSideMask;

        if (menu->submenuMode != BATTLE_COMMAND_SUBMENU_MODE_MAGIC) {
            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_RESET_SELECTION;
            goto dispatch;
        }

        selectionCount = GetBattleCommandSelectionCount();

        if (selectionCount == 0) {
clear_selections:
            ClearBattleCommandSelections();
            ClearBattleSubmenuSelectedCounts();

            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_RESET_SELECTION;
            goto dispatch;
        }

        selectedEntryIndex = GetBattleCommandSelectionEntryIndex(selectionCount - 1);

        menu->selectedCounts[selectedEntryIndex]--;

        UndoLastBattleCommandSelection();

        g_battlePauseHelpText = NULL;

        entryIndex =
            menu->selectionIndices[menu->selectionIndex];

        entries =
            menu->getEntries(menu->partySlotIndex);

        entry = &entries[entryIndex];

        cursorY = entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE;
        cursorY = cursorY * BATTLE_SUBMENU_ROW_HEIGHT;

        cursorX = menu->cursorBaseX;
        targetListFlags = battleUiScratch->frame.targetListFlags & BATTLE_SUBMENU_LIST_MODE_MASK;

        cursorX += BATTLE_SUBMENU_CURSOR_INSET_X;
        cursorY += menu->cursorBaseY;
        cursorY += BATTLE_SUBMENU_CURSOR_INSET_Y;

        resumeTargetMask = GetBattleCommandSelectionCount();
        resumeTargetMask = GetBattleCommandSelectionTargetMask(resumeTargetMask);

        resumeSideMask = GetBattleCommandSelectionCount();
        resumeSideMask = GetBattleCommandSelectionSideMask(resumeSideMask);

        ResumeBattleTargetSelection(
            targetListFlags,
            entry->targetInfo,
            entry->statusWindowFlags,
            entry->flags,
            cursorX,
            cursorY,
            resumeTargetMask & BATTLE_TARGET_MASK_ALL_BITS,
            resumeSideMask & BATTLE_TARGET_MASK_ALL_BITS
        );

        goto update_redraw_bounds;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_RESET_SELECTION:
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_TARGET_PARTY_PANEL);

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        RequestBattleTargetPartyPanel(0, 0);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleTargetListVisibility(0);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_RESET_WAIT;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_COMMIT_SELECTION:
    {
        BattleCommandArgument *entries;
        BattleCommandArgument *entry;
        s32 entryIndex;
        s32 targetSideMask;

        entryIndex =
            menu->selectionIndices[menu->selectionIndex];

        entries =
            menu->getEntries(menu->partySlotIndex);

        entry = &entries[entryIndex];

        targetSideMask = GetBattleTargetSideMask();

        AppendBattleCommandSelection(
            menu->commandId,
            entry->id,
            targetMask,
            entryIndex,
            targetSideMask
        );

        menu->selectedCounts[entryIndex]++;

        if (menu->submenuMode != BATTLE_COMMAND_SUBMENU_MODE_MAGIC) {
            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_FINALIZE_SELECTIONS;
            goto dispatch;
        }

        if (GetBattleCommandSelectionCount() < menu->castCount) {
            goto update_redraw_bounds;
        }

        dispatchState =
            BATTLE_COMMAND_SUBMENU_STATE_FINALIZE_SELECTIONS;
        goto dispatch;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_FINALIZE_SELECTIONS:
    {
        BattleCommandSubmenu *menuData;
        BattleCommandArgument *entries;
        s32 selectedEntryIndex;
        s32 remainingCount;
        u32 selectionIndex;
        u32 commandId;
        u32 submenuMode;

        menu->selectionIndex++;

        menu->selectionIndices[menu->selectionIndex] =
            menu->selectionIndices[menu->selectionIndex - 1];

        if (menu->selectionIndex < menu->selectionCount) {
            dispatchState =
                BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_TRANSITION;
            goto dispatch;
        }

        selectionIndex = menu->selectionIndex;
        commandId = menu->commandId;
        submenuMode = menu->submenuMode;

        hudEntry->savedMenuCursors[submenuMode] =
            menu->selectionIndices[selectionIndex - 1];

        if ((commandId - BATTLE_COMMAND_MAGIC) < (BATTLE_COMMAND_ITEM - BATTLE_COMMAND_MAGIC)) {
            ClearBattleSubmenuSelectedCounts();
        }

        if (menu->submenuMode == BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK) {
            ClearBattleSubmenuSelectedCounts();
        }

        DispatchBattleSelectionsToSeparateActionSlots(menu->partySlotIndex);

        menuData = &g_battleCommandSubmenuState.standard;

        entries =
            menuData->getEntries(menu->partySlotIndex);

        selectedEntryIndex = 0;

        if (menuData->entryCount != 0) {
            do {
                remainingCount =
                    entries[selectedEntryIndex].count -
                    menuData->selectedCounts[selectedEntryIndex];

                if (remainingCount < 0) {
                    remainingCount = 0;
                }

                if (remainingCount == 0) {
                    entries[selectedEntryIndex].id = 0;
                }

                entries[selectedEntryIndex].count = remainingCount;

                selectedEntryIndex++;
            } while (selectedEntryIndex < menuData->entryCount);
        }

        ClearBattleSubmenuSelectedCounts();
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_ACTION_CLOSE;

        dispatchState = BATTLE_COMMAND_SUBMENU_STATE_ACTION_CLOSE;
        goto dispatch;
    }

    case BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_TRANSITION:
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_TARGET_PARTY_PANEL);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        RequestBattleTargetPartyPanel(0, 0);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleTargetListVisibility(0);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_WAIT;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_RESET_WAIT:
    case BATTLE_COMMAND_SUBMENU_STATE_NEXT_SLOT_WAIT:
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        RequestBattleTargetPartyPanel(0, 0);

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
            *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_INPUT_INIT;
        }

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_ACTION_CLOSE:
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
        SetBattleTargetListVisibility(0);
        RequestBattleTargetPartyPanel(0, 0);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_ACTION_START;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_ACTION_START:
        EnqueueBattleUiCommand(
            menu->partySlotIndex,
            BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        RequestBattleTargetPartyPanel(0, 0);

        *menuStateField = BATTLE_COMMAND_SUBMENU_STATE_ACTION_WAIT;

        goto update_redraw_bounds;

    case BATTLE_COMMAND_SUBMENU_STATE_ACTION_WAIT:
        RequestBattleTargetPartyPanel(0, 0);

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        }

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        goto update_redraw_bounds;

    default:
        goto update_redraw_bounds;
    }

update_redraw_bounds:
    battleUiScratch->workRect.submenu = menu->redrawRect;
    ExpandBattleUiRedrawBounds(&battleUiScratch->workRect.rect);

return_without_redraw:
    return;
}

void SetBattleSubmenuRedrawRect(const BattleSubmenuRect *redrawRect) {
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    submenu->redrawRect = *redrawRect;
}

/* The unused character pointer makes GCC share the HUD index calculation before the row limit. */
void InitializeBattleCommandSubmenuSelection(
    s32 partySlotIndex,
    s32 submenuMode,
    s32 commandId,
    s32 entryCount,
    s32 selectionCount,
    BattleSubmenuEntryProvider getEntries)
{
    BattleCharData *unusedCharacter = &g_battleChars.chars[partySlotIndex];
    BattleCommandSubmenu *menu;
    BattleHudEntry *hudEntry;
    s32 savedSelectionIndex;
    s32 savedSelectionPage;

    menu = &g_battleCommandSubmenuState.standard;
    hudEntry = g_battleHudEntries;

    menu->submenuMode = submenuMode;
    menu->entryCount = entryCount;
    menu->commandId = commandId;
    menu->selectionIndex = 0;
    menu->getEntries = getEntries;
    menu->selectionCount = selectionCount;

    if (entryCount >= BATTLE_SUBMENU_ROWS_PER_PAGE) {
        entryCount = BATTLE_SUBMENU_ROWS_PER_PAGE;
    }

    menu->visibleRowCount = entryCount;
    menu->partySlotIndex = partySlotIndex;

    hudEntry = &hudEntry[partySlotIndex];

    savedSelectionIndex = hudEntry->savedMenuCursors[submenuMode];

    menu->windowProgress = 0;
    menu->selectionIndices[0] = savedSelectionIndex;

    menu->lastPopulatedIndex = GetBattleSubmenuLastPopulatedIndex(partySlotIndex);

    {
        s32 lastPopulatedIndex;

        lastPopulatedIndex = menu->lastPopulatedIndex;

        if (lastPopulatedIndex == 0) {
            lastPopulatedIndex = 1;
        }

        lastPopulatedIndex =
            (lastPopulatedIndex + BATTLE_SUBMENU_ROWS_PER_PAGE) /
            BATTLE_SUBMENU_ROWS_PER_PAGE;

        menu->pageCount = lastPopulatedIndex;
    }

    ClearBattleSubmenuSelectedCounts();

    {
        s32 selectionIndex;

        selectionIndex =
            menu->selectionIndices[menu->selectionIndex];

        if (selectionIndex == 0) {
            selectionIndex = 1;
        }

        savedSelectionPage =
            (selectionIndex + BATTLE_SUBMENU_ROWS_PER_PAGE) /
            BATTLE_SUBMENU_ROWS_PER_PAGE;

        selectionIndex = menu->lastPopulatedIndex;

        if (selectionIndex == 0) {
            selectionIndex = 1;
        }

        selectionIndex =
            (selectionIndex + BATTLE_SUBMENU_ROWS_PER_PAGE) /
            BATTLE_SUBMENU_ROWS_PER_PAGE;

        if (selectionIndex < savedSelectionPage) {
            menu->selectionIndices[menu->selectionIndex] = 0;
        }
    }

    menu->state = BATTLE_COMMAND_SUBMENU_STATE_INIT;

    battleUiScratch->selectionIndex =
        BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

    menu->pageTransition = 0;
    menu->pageTransitionStep = 0;

    {
        u32 selectionPage;

        selectionPage =
            menu->selectionIndices[menu->selectionIndex];

        battleUiScratch->battleUiMode = BATTLE_UI_MODE_TARGET_SELECTION;

        selectionPage /= BATTLE_SUBMENU_ROWS_PER_PAGE;

        battleUiScratch->submenuPageIndex = selectionPage;
        battleUiScratch->submenuAdjacentPageIndex = selectionPage;
    }

    menu->cursorBaseX = BATTLE_SUBMENU_RECT_X;
    menu->cursorBaseY = BATTLE_SUBMENU_RECT_Y;
    menu->noticeTimer = 0;

    menu->getEntryDescription = getSpellDesc;
}

s32 GetBattleTargetListMode(void) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    return selection->listMode;
}

void AdvanceBattleTargetProjectionWriteFrame(void) {
    s32 frameIndex = (g_battleTargetProjectionWriteIndex + 1) & (BATTLE_TARGET_PROJECTION_FRAME_COUNT - 1);

    g_battleTargetProjectionWriteFrame = &g_battleTargetProjectionFrames[frameIndex];
    g_battleTargetProjectionWriteIndex = frameIndex;
}

void AdvanceBattleTargetProjectionReadFrame(void) {
    s32 frameIndex = (g_battleTargetProjectionReadIndex + 1) & (BATTLE_TARGET_PROJECTION_FRAME_COUNT - 1);

    g_battleTargetProjectionReadFrame = &g_battleTargetProjectionFrames[frameIndex];
    g_battleTargetProjectionReadIndex = frameIndex;
}

BattleTargetProjectionFrame *GetBattleTargetProjectionWriteFrame(void) {
    return g_battleTargetProjectionWriteFrame;
}

BattleTargetProjectionFrame *GetBattleTargetProjectionReadFrame(void) {
    return g_battleTargetProjectionReadFrame;
}

u32 GetBattleUiTargetMask(s32 includeKoParty) {
    if (!includeKoParty) {
        return g_battleUiTargetMaskWithKoEnemies;
    }
    return g_battleUiTargetMaskWithKoParty;
}

void SetBattleEnemyTargetListWidth(BattleTargetSelection *selection) {
    s32 targetSlot;
    u32 listWidth = 0;
    s32 availableMask = g_battleUiTargetMaskWithKoEnemies | g_battleUiTargetMaskWithKoParty;
    u32 nameWidth;

    for (targetSlot = BATTLE_PARTY_SLOT_COUNT; targetSlot < BATTLE_TARGET_SLOT_COUNT; targetSlot++) {
        if ((availableMask >> targetSlot) & 1) {
            nameWidth = getFirstLineWidth(g_battleUiEnemyNameCache[targetSlot - BATTLE_PARTY_SLOT_COUNT].text);
            if (listWidth < nameWidth) {
                listWidth = nameWidth;
            }
        }
    }

    listWidth = ((listWidth + BATTLE_TARGET_ENEMY_LIST_PADDING) / 2) * 2;
    if (listWidth < BATTLE_TARGET_ENEMY_LIST_MIN_WIDTH) {
        listWidth = BATTLE_TARGET_ENEMY_LIST_MIN_WIDTH;
    }

    listWidth = (u16)listWidth;
    selection->enemyListDimensions.size.width = listWidth;
}

s32 IsBattleTargetProjectionCameraControlClear(void) {
    s32 cameraControl = GetBattleTargetProjectionReadFrame()->projectionAndCameraFlags & BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;

    return cameraControl == 0;
}

s32 GetFirstBattleTargetSlotFromMask(u32 targetMask) {
    u32 slotBit = 1;
    s32 targetSlot;

    if (targetMask == 0) return 0;
    targetSlot = 0;
    while (1) {
        if (targetMask & slotBit) return targetSlot;
        slotBit <<= 1;
        targetSlot++;
    }
}

/* Both arrays start at the selected link pair or coordinate in the first slot. */
s32 BuildSortedBattleTargetLinks(BattleTargetLinkPair *links,
                                 const s16 *axisCoordinates,
                                 u32 targetMasks, u32 slotRange) {
    s32 anchorSlot;
    s32 currentSlot;
    s32 neighborSlot;
    s32 coordinate;
    s32 adjacentSlot;
    s32 firstSlot;
    s32 lastSlot;
    u32 noWrap;
    u16 visibleMask;
    u32 endSlot;
    s32 scanMask;
    u32 availableMask;

    visibleMask = targetMasks;
    targetMasks >>= BATTLE_TARGET_GROUP_MASK_SHIFT;
    endSlot = slotRange >> BATTLE_TARGET_RANGE_END_SHIFT;
    noWrap = slotRange >> BATTLE_TARGET_NO_WRAP_SHIFT;
    slotRange &= BATTLE_TARGET_RANGE_SLOT_MASK;
    endSlot &= BATTLE_TARGET_RANGE_SLOT_MASK;
    availableMask = visibleMask & targetMasks;
    anchorSlot = BATTLE_TARGET_NO_NEIGHBOR;

    if (availableMask) {
        for (; slotRange < endSlot; slotRange++) {
            scanMask = visibleMask;
            if ((scanMask >> slotRange) & 1) {
                goto anchorFound;
            }
        }

insertRemaining:
        for (slotRange++; slotRange < endSlot; slotRange++) {
            coordinate = axisCoordinates[slotRange * BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT];
            currentSlot = anchorSlot;
            if ((visibleMask >> slotRange) & 1) {
                if (coordinate < axisCoordinates[anchorSlot * BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT]) {
                    while (1) {
                        neighborSlot = links[currentSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot;
                        if (neighborSlot == BATTLE_TARGET_NO_NEIGHBOR ||
                            coordinate >= axisCoordinates[neighborSlot * BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT]) {
                            links[slotRange * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot = currentSlot;
                            links[slotRange * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot = neighborSlot;
                            links[currentSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot = slotRange;
                            if (neighborSlot >= 0) {
                                links[neighborSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot = slotRange;
                            }
                            break;
                        }
                        if (currentSlot == neighborSlot) {
                            break;
                        }
                        currentSlot = neighborSlot;
                    }
                } else {
                    while (1) {
                        neighborSlot = links[currentSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot;
                        if (neighborSlot == BATTLE_TARGET_NO_NEIGHBOR ||
                            coordinate < axisCoordinates[neighborSlot * BATTLE_TARGET_AXIS_COMPONENTS_PER_SLOT]) {
                            links[slotRange * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot = neighborSlot;
                            links[slotRange * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot = currentSlot;
                            links[currentSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot = slotRange;
                            if (neighborSlot >= 0) {
                                links[neighborSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot = slotRange;
                            }
                            break;
                        }
                        if (currentSlot == neighborSlot) {
                            break;
                        }
                        currentSlot = neighborSlot;
                    }
                }
            }
        }
    }
    if (noWrap) {
        return anchorSlot;
    }
    goto wrapLinks;

anchorFound:
    anchorSlot = slotRange;
    goto insertRemaining;

wrapLinks:
    if (anchorSlot >= 0) {
        firstSlot = anchorSlot;
        lastSlot = anchorSlot;
        while (1) {
            adjacentSlot = links[firstSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot;
            if (adjacentSlot >= 0) {
                firstSlot = adjacentSlot;
            } else {
                break;
            }
        }
        while (1) {
            adjacentSlot = links[lastSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot;
            if (adjacentSlot >= 0) {
                lastSlot = adjacentSlot;
            } else {
                break;
            }
        }
        links[firstSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].previousSlot = lastSlot;
        links[lastSlot * BATTLE_TARGET_LINK_PAIRS_PER_SLOT].nextSlot = firstSlot;
    }
    return anchorSlot;
}

void WriteBattleTargetProjectionFrame(DVECTOR *bottomAnchors, u8 *unusedWorkspace,
                                      u16 projectionAndCameraFlags, u16 visibleTargetMask) {
    BattleTargetProjectionFrame *frame;
    s32 targetSlot;

    if (bottomAnchors == NULL) {
        bottomAnchors = g_battleFallbackTargetBottomAnchors;
    }
    frame = GetBattleTargetProjectionWriteFrame();
    for (targetSlot = 0; targetSlot < BATTLE_TARGET_SLOT_COUNT; targetSlot++) {
        frame->bottomAnchors[targetSlot] = bottomAnchors[targetSlot];
    }
    frame->sequenceNumber = g_battleTargetProjectionSequenceNumber;
    frame->projectionAndCameraFlags = projectionAndCameraFlags;
    frame->visibleTargetMask = visibleTargetMask;
    g_battleTargetProjectionSequenceNumber++;
}

static inline s32 GetBattleTargetNavigationSortAngle(const SVECTOR *direction) {
    s32 directionZ = direction->vz;
    s32 directionX = direction->vx;
    s32 directionY = direction->vy;

    if ((double)__builtin_abs(directionZ) < BATTLE_TARGET_NAVIGATION_DEPTH_THRESHOLD) {
        return -ratan2(directionY, directionX);
    }
    return ratan2(directionZ, directionX);
}

void BuildBattleTargetNavigationLinks(u16 targetMask) {
    SVECTOR targetPositions[BATTLE_TARGET_SLOT_COUNT];
    union BattleTargetProjectionWorkspace projectedTargets;
    SVECTOR cameraRelativeDirection;
    BattleTargetProjectionFrame *navigationLayout;
    BattleTargetNavigationLinks *links;
    BattleTargetNavigationLinks *clearLink;
    const s16 *sortValues;
    u16 packedRightX;
    u32 packedCenterY;
    u32 packedXY;
    s32 packedCenterZ;
    s32 sumX;
    s32 sumY;
    s32 sumZ;
    s32 slotIndex;
    s32 projectedCount;
    s32 clearSlotIndex;
    s32 leftX;
    s32 rightX;
    s32 leftMacY;
    s32 leftMacZ;
    s32 rightMacY;
    s32 rightMacZ;
    s32 sortAngle;
    s32 modeValue;
    s32 sortMode;
    s32 node;
    s32 lastTargetSlot;

    ProjectBattleTargetBasePositions(targetMask, targetPositions, projectedTargets.bySlot);

    sumX = 0;
    sumY = sumX;
    sumZ = sumX;
    projectedCount = sumX;
    slotIndex = projectedCount;

    do {
        if (((s32)targetMask >> slotIndex) & 1) {
            if (projectedTargets.bySlot[slotIndex].negativeDepth < 0) {
                projectedCount++;
                sumX += targetPositions[slotIndex].vx;
                sumY += targetPositions[slotIndex].vy;
                sumZ += targetPositions[slotIndex].vz;
            }
        }

        slotIndex++;
    } while (slotIndex < BATTLE_TARGET_SLOT_COUNT);

    sortMode = BATTLE_TARGET_NAVIGATION_DEFAULT;

    if (projectedCount != 0) {
        sumX /= projectedCount;
        sumY /= projectedCount;
        sumZ /= projectedCount;

        leftX = sumX - BATTLE_TARGET_SORT_SAMPLE_X_OFFSET;
        rightX = sumX + BATTLE_TARGET_SORT_SAMPLE_X_OFFSET;

        LoadBattleTargetCameraMatrixToGTE();

        packedXY = (u16)leftX;
        packedCenterY = (u32)sumY << 16;
        packedXY |= packedCenterY;
        packedCenterZ = sumZ;
        gte_ldv0_register_words(packedXY, packedCenterZ);
        gte_mvmva(1, 0, 0, 0, 0);
        packedRightX = rightX;
        packedXY = packedRightX | packedCenterY;
        gte_readmac_vector(leftX, leftMacY, leftMacZ);
        gte_ldv0_register_words(packedXY, packedCenterZ);
        gte_mvmva(1, 0, 0, 0, 0);
        gte_readmac_vector(rightX, rightMacY, rightMacZ);
        cameraRelativeDirection.vx = (u32)rightX - (u32)leftX;
        cameraRelativeDirection.vy = (u32)rightMacY - (u32)leftMacY;
        cameraRelativeDirection.vz = (u32)rightMacZ - (u32)leftMacZ;

        VectorNormalSS(
            &cameraRelativeDirection,
            &cameraRelativeDirection
        );

        sortAngle = GetBattleTargetNavigationSortAngle(&cameraRelativeDirection);
        sortAngle &= BATTLE_TARGET_SORT_ANGLE_MASK;
        g_battleTargetNavigationCameraAngle = sortAngle;

        sortAngle += BATTLE_TARGET_SORT_ANGLE_BIAS;
        sortAngle &= BATTLE_TARGET_SORT_ANGLE_MASK;

        if (sortAngle < BATTLE_TARGET_SORT_ANGLE_LIMIT_0) {
            modeValue = BATTLE_TARGET_NAVIGATION_FIRST_QUADRANT;
        } else if (sortAngle < BATTLE_TARGET_SORT_ANGLE_LIMIT_1) {
            modeValue = BATTLE_TARGET_NAVIGATION_SECOND_QUADRANT;
        } else if (sortAngle < BATTLE_TARGET_SORT_ANGLE_LIMIT_2) {
            modeValue = BATTLE_TARGET_NAVIGATION_THIRD_QUADRANT;
        } else {
            modeValue = BATTLE_TARGET_NAVIGATION_DEFAULT;
        }

        sortMode = modeValue;
    }

    g_battleTargetNavigationDirectionFlags = sortMode;

    if (sortMode & BATTLE_TARGET_NAVIGATION_SORT_BY_SCREEN_X) {
        sortValues = &projectedTargets.axisCoordinates[BATTLE_TARGET_PROJECTION_SCREEN_X];
    } else {
        sortValues = &projectedTargets.axisCoordinates[BATTLE_TARGET_PROJECTION_NEGATIVE_DEPTH];
    }

    clearLink = GetBattleTargetProjectionWriteFrame()->navigation.bySlot;

    clearSlotIndex = 0;
    modeValue = BATTLE_TARGET_NO_NEIGHBOR;

    do {
        clearSlotIndex++;
        clearLink->groupPrevious = modeValue;
        clearLink->groupNext = modeValue;
        clearLink->overallPrevious = modeValue;
        clearLink->overallNext = modeValue;
        clearLink++;
    } while (clearSlotIndex < BATTLE_TARGET_SLOT_COUNT);

    navigationLayout = GetBattleTargetProjectionWriteFrame();
    links = navigationLayout->navigation.bySlot;

    BuildSortedBattleTargetLinks(
        &navigationLayout->navigation.pairs[BATTLE_TARGET_LINK_GROUP],
        sortValues,
        targetMask | (BATTLE_PARTY_TARGET_MASK << BATTLE_TARGET_GROUP_MASK_SHIFT),
        BATTLE_PARTY_SLOT_COUNT << BATTLE_TARGET_RANGE_END_SHIFT
    );

    BuildSortedBattleTargetLinks(
        &navigationLayout->navigation.pairs[BATTLE_TARGET_LINK_GROUP],
        sortValues,
        targetMask | (BATTLE_ENEMY_TARGET_MASK << BATTLE_TARGET_GROUP_MASK_SHIFT),
        (BATTLE_TARGET_SLOT_COUNT << BATTLE_TARGET_RANGE_END_SHIFT) | BATTLE_PARTY_SLOT_COUNT
    );

    node = BuildSortedBattleTargetLinks(
        &navigationLayout->navigation.pairs[BATTLE_TARGET_LINK_OVERALL],
        sortValues,
        targetMask | (BATTLE_SUBMENU_TARGET_MASK << BATTLE_TARGET_GROUP_MASK_SHIFT),
        BATTLE_TARGET_SORT_NO_WRAP | (BATTLE_TARGET_SLOT_COUNT << BATTLE_TARGET_RANGE_END_SHIFT)
    );

    lastTargetSlot = BATTLE_TARGET_NO_NEIGHBOR;

walk:
    if (node < 0) {
        goto done;
    }

    lastTargetSlot = node;
    node = links[lastTargetSlot].overallNext;

    if (lastTargetSlot != node) {
        goto walk;
    }

done:
    navigationLayout = GetBattleTargetProjectionWriteFrame();
    navigationLayout->lastTargetSlot = lastTargetSlot;
}

u32 FindBattleTargetMaskForward(u32 startingMask, u32 availableMask) {
    if (availableMask == 0) return startingMask & BATTLE_TARGET_MASK_ALL_BITS;
    if (startingMask == 0) startingMask = BATTLE_TARGET_MASK_PAST_END;
    while (1) {
        if (startingMask & availableMask) return startingMask & BATTLE_TARGET_MASK_ALL_BITS;
        startingMask <<= 1;
        if (startingMask > BATTLE_TARGET_MASK_ALL_BITS) startingMask = 1;
    }
}

u32 FindBattleTargetMaskBackward(u32 startingMask, u32 availableMask) {
    if (availableMask == 0) return startingMask & BATTLE_TARGET_MASK_ALL_BITS;
    if (startingMask == 0) startingMask = BATTLE_TARGET_MASK_PAST_END;
    while (1) {
        if (startingMask & availableMask) return startingMask & BATTLE_TARGET_MASK_ALL_BITS;
        startingMask >>= 1;
        if (startingMask == 0) startingMask = BATTLE_TARGET_MASK_HIGHEST_BIT;
    }
}

static void UpdateBattleTargetCursorEntries(BattleTargetSelection *selection, s32 availableMask) {
    BattleTargetCursorEntry *entry;
    DVECTOR *anchor;
    s32 enemyProjectionMask;
    BattleHudEntry *hudEntry;
    u16 savedAvailableMask;
    u16 projectionMask;
    BattleTargetProjectionFrame *frame;
    u16 targetMask;
    s32 enemyTargetMask;
    s32 partyCount;
    s32 targetSlot;
    s32 enemyCount;
    s32 partyMemberActive;
    s32 cursorFlags;
    s32 rowsHeight;
    s32 rowBaseY;
    s32 enemyListY;
    s32 enemyListHeight;
    s32 partyListY;
    s32 partyListHeight;

    targetMask = availableMask;
    frame = GetBattleTargetProjectionReadFrame();
    availableMask = targetMask;
    availableMask &= BATTLE_PARTY_TARGET_MASK;
    projectionMask = frame->projectionAndCameraFlags;
    entry = g_battleTargetCursorEntries;
    partyCount = 0;
    hudEntry = g_battleHudEntries;
    targetSlot = partyCount;
    savedAvailableMask = targetMask;
    anchor = frame->bottomAnchors;

    do {
        entry->hasProjectedPosition = 0;
        partyMemberActive = hudEntry->active;

        if (partyMemberActive == 1) {
            if ((projectionMask >> targetSlot) & 1) {
                entry->hasProjectedPosition = partyMemberActive;
                entry->projectedCursorX = anchor->vx;
                entry->projectedCursorY = anchor->vy - BATTLE_TARGET_CURSOR_ANCHOR_OFFSET_Y;
            }

            entry->listCursorX = selection->partyListOrigin.position.x + BATTLE_TARGET_CURSOR_LIST_INSET_X;
            entry->listCursorY = partyCount * BATTLE_TARGET_LIST_ROW_HEIGHT + BATTLE_TARGET_LIST_TEXT_INSET_Y;
            entry->name = getBattleCharName(targetSlot);
            entry->cursorFlags = BATTLE_TARGET_CURSOR_PARTY;

            if ((availableMask >> targetSlot) & 1) {
                entry->partyMemberSelectable = partyMemberActive;
            } else {
                entry->partyMemberSelectable = 0;
            }
            partyCount++;
        }

        anchor++;
        targetSlot++;
        hudEntry++;
        entry++;
    } while (targetSlot < BATTLE_PARTY_SLOT_COUNT);

    entry = g_battleTargetCursorEntries;
    entry = &entry[BATTLE_PARTY_SLOT_COUNT];
    enemyCount = 0;
    targetSlot = BATTLE_PARTY_SLOT_COUNT;
    enemyTargetMask = savedAvailableMask & BATTLE_ENEMY_TARGET_MASK;
    enemyProjectionMask = projectionMask;

    do {
        entry->hasProjectedPosition = 0;

        if ((enemyTargetMask >> targetSlot) & 1) {
            if ((enemyProjectionMask >> targetSlot) & 1) {
                u16 anchorX;
                u16 anchorY;
                s32 cursorX;
                s32 cursorY;

                entry->hasProjectedPosition = 1;
                anchorX = frame->bottomAnchors[targetSlot].vx;
                cursorX = anchorX;
                entry->projectedCursorX = cursorX;
                anchorY = frame->bottomAnchors[targetSlot].vy;
                cursorY = anchorY - BATTLE_TARGET_CURSOR_ANCHOR_OFFSET_Y;
                entry->projectedCursorY = cursorY;
            }

            entry->listCursorX = BATTLE_TARGET_ENEMY_LIST_X + BATTLE_TARGET_CURSOR_LIST_INSET_X;
            entry->listCursorY = enemyCount * BATTLE_TARGET_LIST_ROW_HEIGHT + BATTLE_TARGET_LIST_TEXT_INSET_Y;
            entry->name = g_battleUiEnemyNameCache[targetSlot - BATTLE_PARTY_SLOT_COUNT].text;

            cursorFlags = g_battleTargetSelectionIndex;
            if (cursorFlags != 0) {
                cursorFlags = BATTLE_TARGET_CURSOR_ALTERNATE_ENEMY;
            } else {
                cursorFlags = BATTLE_TARGET_CURSOR_ENEMY;
            }
            entry->cursorFlags = cursorFlags;
            enemyCount++;
        } else {
            entry->listCursorX = BATTLE_TARGET_CURSOR_OFFSCREEN;
            entry->listCursorY = BATTLE_TARGET_CURSOR_OFFSCREEN;
        }

        targetSlot++;
        entry++;
    } while (targetSlot < BATTLE_TARGET_SLOT_COUNT);

    if (selection->enemyListCount != enemyCount || selection->partyListCount != partyCount) {
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
    }
    if (selection->enemyListCount < enemyCount) {
        SetBattleEnemyTargetListWidth(selection);
    }

    selection->enemyListCount = enemyCount;
    selection->partyListCount = partyCount;

    if (enemyCount < BATTLE_TARGET_LIST_MIN_ROWS) {
        enemyCount = BATTLE_TARGET_LIST_MIN_ROWS;
    }
    if (partyCount < BATTLE_TARGET_LIST_MIN_ROWS) {
        partyCount = BATTLE_TARGET_LIST_MIN_ROWS;
    }

    rowsHeight = enemyCount * BATTLE_TARGET_LIST_ROW_HEIGHT;
    rowBaseY = BATTLE_TARGET_LIST_ROW_BASE_Y;
    enemyListY = rowBaseY - rowsHeight;
    enemyListHeight = rowsHeight + BATTLE_TARGET_LIST_ROW_HEIGHT;
    rowsHeight = partyCount * BATTLE_TARGET_LIST_ROW_HEIGHT;

    entry = g_battleTargetCursorEntries;
    targetSlot = 0;
    partyListY = rowBaseY - rowsHeight;
    partyListHeight = rowsHeight + BATTLE_TARGET_LIST_ROW_HEIGHT;

    selection->enemyListY = enemyListY;
    selection->enemyListDimensions.size.height = enemyListHeight;
    selection->partyListOrigin.position.y = partyListY;
    selection->partyListHeight = partyListHeight;

    do {
        entry->listCursorY += selection->partyListOrigin.position.y;
        targetSlot++;
        entry++;
    } while (targetSlot < BATTLE_PARTY_SLOT_COUNT);

    entry = g_battleTargetCursorEntries;
    targetSlot = BATTLE_PARTY_SLOT_COUNT;

    do {
        entry[BATTLE_PARTY_SLOT_COUNT].listCursorY += selection->enemyListY;
        targetSlot++;
        entry++;
    } while (targetSlot < BATTLE_TARGET_SLOT_COUNT);
}

void ApplyBattleTargetStatusWindowFlags(const BattleTargetSelection *selection) {
    s32 statusWindowFlags = selection->statusWindowFlags;
    s32 hidePartyBox = statusWindowFlags & STATUS_WINDOW_NO_PARTY_BOX;

    RequestBattleTargetPartyPanel(hidePartyBox == 0, statusWindowFlags & STATUS_WINDOW_STATUS_BOX);
}

u32 BuildBattleTargetSelectionMask(u32 targetInfo, u32 selectionMask, u32 availableMask, u32 sideMask) {
    if (targetInfo & TARGET_INFO_KO) {
        selectionMask |= BATTLE_TARGET_FLAG_ALLOW_KO;
    } else {
        selectionMask &= ~BATTLE_TARGET_FLAG_ALLOW_KO;
    }

    switch ((targetInfo & TARGET_INFO_COUNT_MASK) >> BATTLE_TARGET_INFO_COUNT_SHIFT) {
    case TARGET_INFO_SINGLE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        break;
    case TARGET_INFO_ONE_SIDE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        selectionMask |= availableMask & sideMask;
        selectionMask |= BATTLE_SELECTION_MULTI_TARGET;
        break;
    case TARGET_INFO_EVERYONE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        selectionMask |= availableMask;
        selectionMask |= BATTLE_SELECTION_MULTI_TARGET;
        break;
    }

    if (targetInfo & TARGET_INFO_RANDOM) {
        selectionMask |= BATTLE_TARGET_FLAG_RANDOM;
    }
    if (targetInfo & TARGET_INFO_NO_CURSOR) {
        selectionMask |= BATTLE_SELECTION_NO_CURSOR;
    }
    return selectionMask;
}

void ExpandBattleTargetListRedrawBounds(BattleTargetSelection *selection) {
    u32 partyListOrigin;
    s32 partyListWidth;
    s32 targetListGroupMask;

    targetListGroupMask = selection->targetListGroupMask;

    if (selection->transitionProgress != 0) {
        if (targetListGroupMask & BATTLE_TARGET_LIST_PARTY) {
            partyListWidth = BATTLE_TARGET_PARTY_LIST_WIDTH;
            partyListOrigin = selection->partyListOrigin.packed;
            battleUiScratch->workRect.rect.w = partyListWidth;
            battleUiScratch->workRect.packed.origin = partyListOrigin;
            battleUiScratch->workRect.rect.h = selection->partyListHeight;
            ExpandBattleUiRedrawBounds(&battleUiScratch->workRect.rect);
        }

        if (targetListGroupMask & BATTLE_TARGET_LIST_ENEMIES) {
            battleUiScratch->workRect.rect.x = BATTLE_TARGET_ENEMY_LIST_X;
            battleUiScratch->workRect.rect.y = selection->enemyListY;
            battleUiScratch->workRect.packed.dimensions = selection->enemyListDimensions.packed;
            ExpandBattleUiRedrawBounds(&((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->workRect.rect);
        }
    }
}

s32 GetBattleTargetSideMask(void) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    return selection->sideMask;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object20", UpdateBattleTargetSelection);

void SetBattleTargetListVisibility(s32 visible) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    selection->requestedListVisibility = visible;
}

u8 *RenderBattleTargetList(P_TAG *orderingTable, u8 *packetCursor) {
    BattleTargetSelection *selection;
    BattleTargetSelection *window;
    BattleTargetCursorEntry *entry;
    u32 *orderingTableWords = (u32 *)orderingTable;
    P_TAG *targetOrderingTable;
    u8 *result;
    u8 *nextPacket;
    s32 slotIndex;
    s32 textX;
    s32 textY;
    s32 transitionProgress;
    s32 targetListGroupMask;

    result = packetCursor;
    selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    window = selection;
    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        selection->listVisible = selection->requestedListVisibility;
    }

    if (battleUiScratch->selectionIndex == BATTLE_TARGET_LIST_SELECTION_ACTIVE ||
        battleUiScratch->selectionIndex == BATTLE_TARGET_LIST_SELECTION_ALTERNATE) {
        packetCursor = result;
        if (selection->listVisible != 0) {
            battleUiScratch->iconClutOffset = 0;
            transitionProgress = selection->transitionProgress;
            targetListGroupMask = selection->targetListGroupMask;
            targetOrderingTable = (P_TAG *)&orderingTableWords[BATTLE_TARGET_LIST_ORDERING_TABLE_BUCKET];

            if (selection->selectionMask == 0) {
                goto skipLists;
            }
            if (transitionProgress != 0) {
                goto drawLists;
            }

skipLists:
            nextPacket = result;
            goto finishLists;

drawLists:
            if (transitionProgress < BATTLE_TARGET_LIST_FULLY_OPEN) {
                packetCursor = AddBattleDrawAreaPacket(targetOrderingTable, packetCursor);
            }

            if (targetListGroupMask & BATTLE_TARGET_LIST_PARTY) {
                BattleHudEntry *partyEntry;

                entry = g_battleTargetCursorEntries;
                partyEntry = g_battleHudEntries;
                slotIndex = 0;
                textX = selection->partyListOrigin.position.x + BATTLE_TARGET_LIST_TEXT_INSET_X;
                textY = selection->partyListOrigin.position.y + BATTLE_TARGET_LIST_TEXT_INSET_Y;
                do {
                    if (partyEntry->active == 1) {
                        s32 paletteIndex;

                        if (entry->partyMemberSelectable != 0) {
                            paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
                        } else {
                            paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
                        }
                        packetCursor = DrawBattleGlyphText(targetOrderingTable, packetCursor, textX, textY,
                                                           entry->name, paletteIndex);
                        textY += BATTLE_TARGET_LIST_ROW_HEIGHT;
                    }
                    slotIndex++;
                    entry++;
                    partyEntry++;
                } while (slotIndex < BATTLE_PARTY_SLOT_COUNT);

                battleUiScratch->workRect.packed.origin = window->partyListOrigin.packed;
                battleUiScratch->workRect.rect.w = BATTLE_TARGET_PARTY_LIST_WIDTH;
                battleUiScratch->workRect.rect.h = window->partyListHeight;
                battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_TARGET_LIST_BACKGROUND_OFFSET;
                packetCursor = AppendAnimatedBattleUiWindow(targetOrderingTable, packetCursor, transitionProgress, ICON_NAME);
            }

            if (targetListGroupMask & BATTLE_TARGET_LIST_ENEMIES) {
                s32 paletteIndex;
                u16 availableMask;

                textX = BATTLE_TARGET_ENEMY_LIST_X + BATTLE_TARGET_LIST_TEXT_INSET_X;
                entry = g_battleTargetCursorEntries;
                entry = &entry[BATTLE_PARTY_SLOT_COUNT];
                slotIndex = BATTLE_PARTY_SLOT_COUNT;
                paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
                textY = window->enemyListY + BATTLE_TARGET_LIST_TEXT_INSET_Y;
                availableMask = window->availableMask;
                do {
                    if ((availableMask >> slotIndex) & 1) {
                        packetCursor = DrawBattleGlyphText(targetOrderingTable, packetCursor, textX, textY,
                                                           entry->name, paletteIndex);
                        textY += BATTLE_TARGET_LIST_ROW_HEIGHT;
                    }
                    slotIndex++;
                    entry++;
                } while (slotIndex < BATTLE_TARGET_SLOT_COUNT);

                battleUiScratch->workRect.rect.x = BATTLE_TARGET_ENEMY_LIST_X;
                battleUiScratch->workRect.rect.y = window->enemyListY;
                battleUiScratch->workRect.packed.dimensions = window->enemyListDimensions.packed;
                battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_TARGET_LIST_BACKGROUND_OFFSET;
                packetCursor = AppendAnimatedBattleUiWindow(targetOrderingTable, packetCursor, transitionProgress, ICON_TARGET);
            }
            nextPacket = packetCursor;
finishLists:
            result = nextPacket;
        } else {
            window->transitionProgress = 0;
        }
    }
    return result;
}

void SetBattleTargetListGroups(BattleTargetSelection *selection, u32 targetInfo) {
    u32 movementMode = (targetInfo & (TARGET_INFO_SWITCH_SIDES | TARGET_INFO_FIXED)) >> BATTLE_TARGET_MOVEMENT_SHIFT;
    s32 targetListGroupMask;

    selection->targetInfo = targetInfo;
    if (movementMode == (TARGET_INFO_SWITCH_SIDES >> BATTLE_TARGET_MOVEMENT_SHIFT)) {
        targetListGroupMask = BATTLE_TARGET_LIST_ENEMIES | BATTLE_TARGET_LIST_PARTY;
    } else if (targetInfo & TARGET_INFO_ENEMY_SIDE) {
        targetListGroupMask = BATTLE_TARGET_LIST_ENEMIES;
    } else {
        targetListGroupMask = BATTLE_TARGET_LIST_PARTY;
    }
    selection->targetListGroupMask = targetListGroupMask;
}

s32 FilterBattleTargetsByDefaultSide(s32 targetInfo, s32 availableMask) {
    s32 sideMask = availableMask & BATTLE_ENEMY_TARGET_MASK;

    if (!(targetInfo & TARGET_INFO_ENEMY_SIDE)) {
        sideMask = availableMask & BATTLE_PARTY_TARGET_MASK;
    }
    return sideMask;
}

void SetBattleTargetListMode(s32 listMode) {
    BattleTargetSelection *selection;
    BattleTargetSelection *activeSelection;

    activeSelection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    selection = activeSelection;

    battleUiScratch->selectionIndex = listMode != BATTLE_TARGET_LIST_MODE_OFF;
    if (listMode == BATTLE_TARGET_LIST_MODE_ON) {
        SetBattleEnemyTargetListWidth(activeSelection);
    }

    selection->partyListOrigin.position.x = BATTLE_TARGET_PARTY_LIST_X;
    if (selection->listMode != listMode) {
        selection->state = BATTLE_TARGET_SELECTION_STATE_INIT;
        selection->transitionProgress = 0;
        selection->listMode = listMode;
        selection->listVisible = listMode;
        selection->requestedListVisibility = listMode;
    }
}

u16 FindForwardBattleTargetOnDefaultSide(s32 targetInfo, s32 startingMask, s32 availableMask) {
    u16 sideMask;

    sideMask = FilterBattleTargetsByDefaultSide((u8)targetInfo, (u16)availableMask);
    startingMask = FindBattleTargetMaskForward((u16)startingMask, sideMask);
    KEEP_ALIVE(targetInfo);
    return startingMask;
}

void ResetBattleTargetCursorEntries(void) {
    BattleTargetCursorEntry *entry = g_battleTargetCursorEntries;
    s32 targetSlot = 0;

    do {
        targetSlot++;
        entry->name = NULL;
        entry->hasProjectedPosition = 0;
        entry->partyMemberSelectable = 0;
        entry->listCursorX = BATTLE_TARGET_CURSOR_OFFSCREEN;
        entry->listCursorY = BATTLE_TARGET_CURSOR_OFFSCREEN;
        entry->projectedCursorX = BATTLE_TARGET_CURSOR_OFFSCREEN;
        entry->projectedCursorY = BATTLE_TARGET_CURSOR_OFFSCREEN;
        entry++;
    } while (targetSlot < BATTLE_TARGET_SLOT_COUNT);
}

u8 *RenderBattleUnselectedTargetMarkers(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *unusedTask) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    BattleTargetSelection *selection;
    BattleTargetProjectionFrame *projection;
    const IconTable *icons;
    TSPRT *sprite;
    TSPRT *current;
    TSPRT *nextPacket;
    const IconCell *cell;
    u32 color;
    u32 packedWord;
    s32 texturePage;
    u32 packetWord;
    u32 eligibleMask;
    u16 renderMask;
    s32 targetCountMode;
    s32 targetSlot;
    s32 remainingCells;
    s32 anchorX;
    s32 anchorY;
    u16 visibleMask;

    if (scratch->flags.masks.ui & (BATTLE_UI_FLAG_SELECT_HIDE | BATTLE_UI_FLAG_HIDE_STANDARD_HUD)) {
        goto done;
    }
    if (g_battleTargetProjectionAndCameraFlags & BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG) {
        return packetCursor;
    }
    if (scratch->selectionIndex < 0) {
        goto done;
    }
    color = ((BattleScratchpadLayout *)BATTLE_SCRATCHPAD_BASE)->ui.spriteColorCode;
    selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    renderMask = selection->availableMask;
    renderMask &= selection->sideMask;
    icons = &g_iconTable;
    current = (TSPRT *)packetCursor;
    if (selection->targetInfo & TARGET_INFO_NO_CURSOR) {
        nextPacket = current;
        goto mergePacket;
    }
    targetCountMode = (selection->targetInfo & TARGET_INFO_COUNT_MASK) >> BATTLE_TARGET_INFO_COUNT_SHIFT;
    switch (targetCountMode) {
    case TARGET_INFO_ONE_SIDE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        nextPacket = current;
        goto mergePacket;
    case TARGET_INFO_SINGLE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        break;
    case TARGET_INFO_EVERYONE >> BATTLE_TARGET_INFO_COUNT_SHIFT:
        nextPacket = current;
        goto mergePacket;
    default:
        break;
    }

    eligibleMask = selection->selectionMask;
    eligibleMask = ~eligibleMask;
    eligibleMask &= renderMask;
    projection = GetBattleTargetProjectionWriteFrame();
    visibleMask = projection->visibleTargetMask;
    targetSlot = projection->lastTargetSlot;
    renderMask = visibleMask & eligibleMask;
    if (targetSlot < 0) {
        goto renderDone;
    }
    while (targetSlot >= 0) {
        if (targetSlot >= BATTLE_TARGET_SLOT_COUNT) {
            goto renderDone;
        }
        if ((renderMask >> targetSlot) & 1) {
            sprite = current;
            anchorX = projection->bottomAnchors[targetSlot].vx;
            anchorY = projection->bottomAnchors[targetSlot].vy;
            cell = (const IconCell *)icons;
            packedWord = icons->descriptors[ICON_TARGET_RED];
            remainingCells = packedWord >> BATTLE_MARKER_CELL_COUNT_SHIFT;
            packedWord &= BATTLE_MARKER_CELL_OFFSET_MASK;
            cell = (const IconCell *)&((const u8 *)cell)[packedWord];
            while (remainingCells > 0) {
                packedWord = cell->texInfo;
                packetWord = packedWord & ICON_UVCLUT_MASK;
                packetWord += getClut(ICON_CLUT_X, ICON_CLUT_Y) << 16;
                setIconUVClut(sprite, packetWord);
                packetWord = (packedWord >> ICON_ABR_SHIFT) & ICON_ABR_MASK;
                packetWord = (u8)getTPage(0, packetWord, 0, 0);
                texturePage = packetWord;
                texturePage |= getTPage(0, 0, ICON_TPAGE_X, ICON_TPAGE_Y);
                packetWord = packedWord >> ICON_ABE_SHIFT;
                packetWord &= SPRT_CODE_ABE;
                packetWord <<= SPRT_CODE_SHIFT;
                packetWord |= color;
                setTSprt(sprite, 1, 0, texturePage);
                setIconRGBC(sprite, packetWord);
                packedWord = cell->metrics;
                packetWord = packedWord & ICON_WH_MASK;
                setIconWH(sprite, packetWord);
                packetWord = (s8)(packedWord >> 24);
                packedWord <<= 16;
                packedWord = (s8)(packedWord >> 24);
                setXY0(sprite, anchorX + packedWord, anchorY + packetWord);
                addPrimFast(orderingTable, sprite);
                sprite++;
                cell++;
                remainingCells--;
            }
            current = sprite;
        }
        targetSlot = projection->navigation.bySlot[targetSlot].overallPrevious;
    }
renderDone:
    nextPacket = current;
mergePacket:
    packetCursor = (u8 *)nextPacket;
done:
    return packetCursor;
}

void InitializeBattleTargetProjectionFrames(void) {
    BattleTargetProjectionFrame *frame = g_battleTargetProjectionFrames;
    BattleTargetNavigationLinks *links;
    s32 frameIndex;
    s32 targetSlot;

    for (frameIndex = 0; frameIndex < BATTLE_TARGET_PROJECTION_FRAME_COUNT; frameIndex++, frame++) {
        links = frame->navigation.bySlot;
        frame->projectionAndCameraFlags = BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
        frame->visibleTargetMask = 0;
        for (targetSlot = 0; targetSlot < BATTLE_TARGET_SLOT_COUNT; targetSlot++, links++) {
            links->groupPrevious = BATTLE_TARGET_NO_NEIGHBOR;
            links->groupNext = BATTLE_TARGET_NO_NEIGHBOR;
            links->overallPrevious = BATTLE_TARGET_NO_NEIGHBOR;
            links->overallNext = BATTLE_TARGET_NO_NEIGHBOR;
        }
    }

    g_battleTargetProjectionWriteIndex = BATTLE_TARGET_PROJECTION_INITIAL_WRITE_INDEX;
    g_battleTargetProjectionReadIndex = 0;
    AdvanceBattleTargetProjectionWriteFrame();
    AdvanceBattleTargetProjectionReadFrame();
}

void ResetBattleTargetMaskHistoryAndProjections(void) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];

    selection->previousPartyMask = 0;
    selection->previousEnemyMask = 0;
    InitializeBattleTargetProjectionFrames();
}

static inline u8 BattleTargetSelectionAllowsKoParty(const BattleTargetSelection *selection) {
    return selection->targetsKnockedOutAllies;
}

void InitializeBattleTargetSelection(s32 listMode, s32 targetInfo, s32 statusWindowFlags, s32 entryFlags,
                                     s32 menuCursorX, s32 menuCursorY) {
    BattleTargetSelection *selection;
    BattleCommandMenuState *commandMenu;
    s32 availableMask;
    s32 candidateMask;
    s32 maskWithKoParty;
    s32 koOnlyMask;
    s32 targetCountMode;
    s32 targetEntryFlags;
    s32 targetInfoFlags;
    s32 initialStatusWindowFlags;
    s32 initialAvailableMask;

    targetEntryFlags = entryFlags;
    targetInfoFlags = targetInfo;
    initialStatusWindowFlags = statusWindowFlags;
    ResetBattleTargetCursorEntries();
    if (!IsBattleTargetProjectionCameraControlClear()) {
        listMode = BATTLE_TARGET_LIST_MODE_ON;
        battleUiScratch->frame.packed =
            (battleUiScratch->frame.packed & ~BATTLE_TARGET_FORCE_LIST_MASK) | BATTLE_TARGET_FORCE_LIST_ON;
    } else {
        battleUiScratch->frame.packed &= ~BATTLE_TARGET_FORCE_LIST_MASK;
    }

    selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];
    selection->battlefieldCursorBlinkPhase = 1;
    selection->listCursorBlinkPhase = 1;
    selection->menuCursorX = menuCursorX;
    selection->menuCursorY = menuCursorY;
    SetBattleTargetListGroups(selection, (u8)targetInfoFlags);
    selection->targetsKnockedOutAllies = targetEntryFlags & BATTLE_COMMAND_ARGUMENT_FLAG_TARGETS_KNOCKED_OUT_ALLIES;
    if (BattleTargetSelectionAllowsKoParty(selection)) {
        availableMask = g_battleUiTargetMaskWithKoParty;
    } else {
        availableMask = g_battleUiTargetMaskWithKoEnemies;
    }

    initialAvailableMask = availableMask & BATTLE_TARGET_MASK_ALL_BITS;
    selection->availableMask = initialAvailableMask;
    UpdateBattleTargetCursorEntries(selection, initialAvailableMask);
    selection->previousEnemyMask = BATTLE_TARGET_FIRST_ENEMY_MASK;
    commandMenu = &g_battleCommandMenuState;
    selection->previousPartyMask = 1 << commandMenu->partySlotIndex;

    if (selection->targetsKnockedOutAllies && (targetInfoFlags & TARGET_INFO_KO)) {
        goto selectKoParty;
    }
    if (targetInfoFlags & TARGET_INFO_ENEMY_SIDE) {
        goto selectDefault;
    }
    selection->selectionMask =
        FindForwardBattleTargetOnDefaultSide((u8)targetInfoFlags, 1, (u16)(1 << commandMenu->partySlotIndex));
    goto selectionDone;

selectKoParty:
    targetCountMode = (u32)(targetInfoFlags & TARGET_INFO_COUNT_MASK) >> BATTLE_TARGET_INFO_COUNT_SHIFT;
    if (targetCountMode != (TARGET_INFO_SINGLE >> BATTLE_TARGET_INFO_COUNT_SHIFT)) {
        goto selectDefault;
    }
    candidateMask = g_battleUiTargetMaskWithKoEnemies;
    maskWithKoParty = g_battleUiTargetMaskWithKoParty;
    koOnlyMask = maskWithKoParty & ~candidateMask;
    candidateMask = koOnlyMask & BATTLE_PARTY_TARGET_MASK;
    if (!candidateMask) {
        candidateMask = targetCountMode << commandMenu->partySlotIndex;
    }
    selection->selectionMask = FindForwardBattleTargetOnDefaultSide((u8)targetInfoFlags, 1, (u16)candidateMask);
    goto selectionDone;

selectDefault:
    selection->selectionMask = FindForwardBattleTargetOnDefaultSide((u8)targetInfoFlags, 1, initialAvailableMask);

selectionDone:
    selection->sideMask = FilterBattleTargetsByDefaultSide((u8)targetInfoFlags, BATTLE_TARGET_MASK_ALL_BITS);
    selection->multiTargetCursorIndex = 0;
    selection->listMode = BATTLE_TARGET_LIST_MODE_UNINITIALIZED;
    SetBattleTargetListMode(listMode);
    selection->state = BATTLE_TARGET_SELECTION_STATE_INIT;
    selection->transitionProgress = 0;
    selection->enemyListCount = 0;
    selection->partyListCount = 0;
    selection->statusWindowFlags = initialStatusWindowFlags;
    selection->suppressInitialRightInput = 0;
}

void ResetBattleUiTargetCache(void) {
    s32 enemyIndex = BATTLE_UI_ENEMY_COUNT - 1;

    g_battleUiTargetMaskWithKoEnemies = 0;
    g_battleUiTargetMaskWithKoParty = 0;
    do {
        g_battleUiEnemyNameCache[enemyIndex].text[0] = 0;
        enemyIndex--;
    } while (enemyIndex >= 0);
}

void RefreshBattleTargetMasksAndEnemyNames(void) {
    s32 targetSlot;
    s32 targetMask;
    s32 referenceId;
    u8 *name;

    EnterCriticalSection();
    g_battleUiTargetMaskWithKoEnemies = g_battleChars.targetMaskWithKoEnemies;
    g_battleUiTargetMaskWithKoParty = g_battleChars.targetMaskWithKoParty;
    targetMask = g_battleUiTargetMaskWithKoEnemies | g_battleUiTargetMaskWithKoParty;
    for (targetSlot = BATTLE_PARTY_SLOT_COUNT; targetSlot < BATTLE_TARGET_SLOT_COUNT; targetSlot++) {
        u8 *cachedName = g_battleUiEnemyNameCache[targetSlot - BATTLE_PARTY_SLOT_COUNT].text;
        if ((targetMask >> targetSlot) & 1) {
            name = GetBattleEntityData(targetSlot)->name;
            if (name[0] == BATTLE_ENEMY_NAME_REFERENCE) {
                referenceId = name[1];
                referenceId -= BATTLE_ENEMY_NAME_REFERENCE_BASE;
                if (referenceId < BATTLE_ENEMY_CHARACTER_REFERENCE_LIMIT) {
                    name = getCharName(referenceId);
                } else if (referenceId == BATTLE_ENEMY_GRIEVER_REFERENCE) {
                    name = g_gameState.mainData.party.grieverName;
                }
            }
            copyString(cachedName, name);
        } else {
            cachedName[0] = 0;
        }
    }
    ExitCriticalSection();
}

void StartBattleTargetSelection(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                s32 menuCursorX, s32 menuCursorY) {
    InitializeBattleTargetSelection(listMode, targetInfo, statusWindowFlags, entryFlags, menuCursorX, menuCursorY);
    UpdateBattleTargetSelection();
}

void StartBattleTargetSelectionWithMasks(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                         s32 menuCursorX, s32 menuCursorY, u16 selectionMask, u16 sideMask) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];

    InitializeBattleTargetSelection(listMode, targetInfo, statusWindowFlags, entryFlags, menuCursorX, menuCursorY);
    selection->selectionMask = selectionMask;
    selection->sideMask = sideMask;
    UpdateBattleTargetSelection();
}

void ResumeBattleTargetSelection(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                 s32 menuCursorX, s32 menuCursorY, u16 selectionMask, u16 sideMask) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];

    InitializeBattleTargetSelection(listMode, targetInfo, statusWindowFlags, entryFlags, menuCursorX, menuCursorY);
    selection->transitionProgress = BATTLE_TARGET_LIST_FULLY_OPEN;
    selection->selectionMask = selectionMask;
    selection->sideMask = sideMask;
    selection->state = BATTLE_TARGET_SELECTION_STATE_RESUME;
    UpdateBattleTargetSelection();
}

void StartBattleTargetSelectionIgnoringHeldRight(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                                s32 menuCursorX, s32 menuCursorY) {
    BattleTargetSelection *selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];

    InitializeBattleTargetSelection(listMode, targetInfo, statusWindowFlags, entryFlags, menuCursorX, menuCursorY);
    selection->suppressInitialRightInput = 1;
    UpdateBattleTargetSelection();
}

void LoadBattleTargetCameraMatrixToGTE(void) {
    LoadBattleCameraMatrixToGTE();
}

s32 IsBattleSlotActiveForProjection(s32 slotIndex) {
    BattleEffectSlot *slot = g_battleEntitySlots;
    s32 flags;

    slot = &slot[slotIndex];
    flags = g_battleTargetProjectionAndCameraFlags;
    if ((flags >> slotIndex) & 1) {
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            return 1;
        }
    }
    return 0;
}

static void GetBattleSlotEffectAnchorWorldPosition(s32 entitySlotIndex, SVECTOR *worldPosition, s32 bonePositionFactor) {
    BattleEffectSlot *slot = g_battleEntitySlots;

    slot = &slot[entitySlotIndex];
    CalculateBattleModelPointWorldPosition(slot, BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0, bonePositionFactor, worldPosition);
}

void ProjectBattleTargetBasePositions(u16 targetMask, SVECTOR *basePositions, BattleTargetProjection *projections) {
    BattleEffectSlot *slot;
    s32 targetIndex;
    s32 depth;
    s32 mask;

    LoadBattleCameraMatrixToGTE();

    targetIndex = 0;
    mask = targetMask;
    slot = g_battleEntitySlots;
    do {
        if ((mask >> targetIndex) & 1) {
            gte_ldv0_member(slot, basePosition);
            gte_rtps();
            *basePositions = slot->basePosition;
            gte_getir3(depth);
            gte_stsxy(&projections->screenPosition);
            projections->negativeDepth = -depth;
        }
        basePositions++;
        projections++;
        targetIndex++;
        slot++;
    } while (targetIndex < BATTLE_TARGET_SLOT_COUNT);
}

u16 ProjectBattleTargetBottomAnchors(
    BattleTargetBottomAnchorBuffer *bottomAnchors,
    u8 *unusedWorkspace,
    u16 projectionAndCameraFlags
)
{
    BattleTargetAnchorPoint anchorPoints[BATTLE_TARGET_SLOT_COUNT];
    BattleEffectSlot *slot;
    DVECTOR *screenPositions = bottomAnchors->coordinates;
    BattleTargetAnchorPoint *point;
    s32 entityIndex;
    u16 targetMask;
    u16 rejectedTargetMask;
    s32 entityBit;
    u16 onScreenTargetMask;

    slot = g_battleEntitySlots;
    point = anchorPoints;
    entityIndex = 0;
    targetMask = projectionAndCameraFlags;

    do {
        if ((targetMask >> entityIndex) & 1) {
            CalculateBattleModelPointWorldPosition(
                slot,
                BATTLE_MODEL_POINT_BOTTOM_ANCHOR,
                0,
                &point->vector
            );
        }

        entityIndex++;
        slot++;
        point++;
    } while (entityIndex < BATTLE_TARGET_SLOT_COUNT);

    LoadBattleCameraMatrixToGTE();

    point = anchorPoints;
    rejectedTargetMask = 0;
    entityBit = 1;

    for (entityIndex = 0; entityIndex < BATTLE_TARGET_SLOT_COUNT;
         entityIndex++, screenPositions++, point++, entityBit <<= 1) {
        BattleTargetScreenPosition projectedPosition;
        s32 gteFlags;
        s32 screenX;
        s32 screenY;
        s32 requested = (targetMask >> entityIndex) & 1;

        if (requested) {
            gte_ldv0_from_words(point->packed.xy, point->packed.zAndPad);
            gte_rtps();
            gte_store_sxy_and_read_flags(screenPositions, projectedPosition.packed, gteFlags);
            screenY = projectedPosition.coordinates.vy;
        }

        if (!requested) {
            rejectedTargetMask |= entityBit;
            continue;
        }

        screenX = (s32)((u32)projectedPosition.packed << BATTLE_TARGET_COORDINATE_BITS);
        screenX >>= BATTLE_TARGET_COORDINATE_BITS;

        if (screenX < BATTLE_SCREEN_MIN_X) {
            rejectedTargetMask |= entityBit;
        }

        if (screenX >= BATTLE_SCREEN_MAX_X) {
            rejectedTargetMask |= entityBit;
        }

        if (screenY < BATTLE_SCREEN_MIN_Y) {
            rejectedTargetMask |= entityBit;
        }

        if (screenY >= BATTLE_SCREEN_MAX_Y) {
            rejectedTargetMask |= entityBit;
        }

        if (gteFlags & BATTLE_GTE_CLIP_FLAG_MASK) {
            rejectedTargetMask |= entityBit;
        }
    }

    onScreenTargetMask = ~rejectedTargetMask;
    g_battleLastProjectedBottomAnchorMask = onScreenTargetMask;

    return onScreenTargetMask;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object20", RenderActiveBattlePartyMemberIndicator);

void BattleUiInitializationStub(void) {
}
