#include "common.h"
#include "snd_sfx.h"
#include "status.h"
#include "game.h"
#include "gamestate.h"
#include "battle.h"
#include "battle/bc_object1.h"
#include "battle/bc_object3.h"
#include "battle/bc_object4.h"
#include "ui/text.h"
#include "ui/icon.h"
#include "ui/window.h"
#include "battle/bc_object18.h"
#include "kernel.h"
#include "battle/bc_object19.h"
#include "battle/bc_object22.h"
#include "battle/bc_object17.h"
#include "battle/bc_object16.h"
#include "battle/bc_object21.h"
#include "battle_results/number.h"
#include "btl_anim.h"

/**
 * @file
 * @brief Battle UI task scheduling, the command menu, party status panels.
 */

enum {
    BATTLE_PREVIOUS_PARTY_SLOT_UNINITIALIZED = -2,
    BATTLE_COMMAND_SELECTION_CAPACITY = 4
};

enum {
    BATTLE_HUD_STATUS_BITS_PER_WORD = 32,
    BATTLE_HUD_STATUS_BIT_MASK = BATTLE_HUD_STATUS_BITS_PER_WORD - 1,
    BATTLE_HUD_STATUS_INDEX_MASK = BATTLE_HUD_STATUS_BITS_PER_WORD * 2 - 1,
    BATTLE_HUD_STATUS_MENU_TEXT_BASE = 0x39,
    BATTLE_HUD_STATUS_MENU_TEXT_SKIPPED_SLOTS = 0x10,
    BATTLE_HUD_STATUS_TEXT_CLUT = 7
};

enum {
    BATTLE_PARTY_PANEL_X = 218,
    BATTLE_PARTY_PANEL_Y = 164,
    BATTLE_PARTY_PANEL_WIDTH = 94,
    BATTLE_PARTY_PANEL_HEIGHT = 52,
    BATTLE_PARTY_PANEL_STATUS_ICON = 0x52,
    BATTLE_PARTY_PANEL_HP_ICON = 0x5B,
    BATTLE_PARTY_PANEL_BACKGROUND_OFFSET = 8,
    BATTLE_PARTY_PANEL_PROGRESS_MAX = 0x1000,
    BATTLE_PARTY_PANEL_TRANSITION_STEP = 0x199,
    BATTLE_PARTY_PANEL_STATUS_TIMER_STEP = 0x155,
    BATTLE_INPUT_STATUS_CYCLE = 0x80
};

enum {
    BATTLE_PARTY_PANEL_CURRENT_HP_X = 227,
    BATTLE_PARTY_PANEL_MAX_HP_SEPARATOR_X = 259,
    BATTLE_PARTY_PANEL_FIRST_HP_Y = 172,
    BATTLE_PARTY_PANEL_ROW_SPACING = 13
};

enum {
    BATTLE_PARTY_PANEL_STATUS_ANIMATION_DIVISOR = 64,
    BATTLE_PARTY_PANEL_STATUS_ANIMATION_SCALE = 86,
    BATTLE_PARTY_PANEL_STATUS_RIGHT_EDGE = 224,
    BATTLE_PARTY_PANEL_STATUS_MIN_ANIMATION_WIDTH = 6,
    BATTLE_PARTY_PANEL_FIRST_STATUS_Y = 173,
    BATTLE_PARTY_PANEL_STATUS_CLIP_WIDTH = 88,
    BATTLE_PARTY_PANEL_STATUS_EDGE_WIDTH = 8
};

enum {
    BATTLE_COMMAND_MENU_SLOT_COUNT = 4,
    BATTLE_COMMAND_MENU_HORIZONTAL_PADDING = 26
};

enum {
    BATTLE_MULTICAST_CURSOR_SLOT = 6,
    BATTLE_SINGLE_OR_DOUBLE_CURSOR_SLOT = 7,
    BATTLE_MULTICAST_WINDOW_ID = 0x4A,
    BATTLE_SINGLE_OR_DOUBLE_WINDOW_ID = 0x4C
};

enum {
    BATTLE_COMMAND_FLASH_SHIFT = 1,
    BATTLE_COMMAND_LIMIT_ARROW_ICON = 6,
    BATTLE_COMMAND_LIMIT_ARROW_ALT_CLUT = 0x140,
    BATTLE_COMMAND_LIMIT_ARROW_RIGHT_OFFSET = 22,
    BATTLE_COMMAND_TEXT_INSET_X = 10,
    BATTLE_COMMAND_TEXT_INSET_Y = 7,
    BATTLE_COMMAND_BACKGROUND_OFFSET = 8,
    BATTLE_COMMAND_MENU_WINDOW_X = 22,
    BATTLE_COMMAND_MENU_WINDOW_HEIGHT = 64,
    BATTLE_COMMAND_MENU_WINDOW_Y = BATTLE_UI_DRAW_AREA_HEIGHT - BATTLE_COMMAND_MENU_WINDOW_HEIGHT,
    BATTLE_COMMAND_MENU_RENDER_THRESHOLD = 0x19A,
    BATTLE_COMMAND_MENU_WINDOW_ICON = 0x48,
    BATTLE_COMMAND_LIMIT_CLIP_INSET = 8,
    BATTLE_COMMAND_LIMIT_CLIP_PADDING = BATTLE_COMMAND_TEXT_INSET_X + BATTLE_COMMAND_LIMIT_CLIP_INSET
};

enum {
    BATTLE_COMMAND_MENU_STATE_INIT = 0,
    BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP = 1,
    BATTLE_COMMAND_MENU_STATE_OPEN_DELAY = 2,
    BATTLE_COMMAND_MENU_STATE_OPEN_BEGIN = 3,
    BATTLE_COMMAND_MENU_STATE_OPEN_TRANSITION = 4,
    BATTLE_COMMAND_MENU_STATE_MAIN_SETUP = 5,
    BATTLE_COMMAND_MENU_STATE_MAIN_ENTER = 6,
    BATTLE_COMMAND_MENU_STATE_MAIN_INPUT = 7,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_INIT = 8,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_OPEN = 9,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_CLAMP_SELECTION = 10,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT = 11,
    BATTLE_COMMAND_MENU_STATE_ACTION_TRANSITION = 12,
    BATTLE_COMMAND_MENU_STATE_ACTION_SETUP = 13,
    BATTLE_COMMAND_MENU_STATE_ACTION_WAIT = 14,
    BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT_SETUP = 15,
    BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT = 16,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT_SETUP = 17,
    BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT = 18,
    BATTLE_COMMAND_MENU_STATE_SWITCH_PARTY_MEMBER = 19,
    BATTLE_COMMAND_MENU_STATE_SAVE_PREVIOUS_CURSOR = 20,
    BATTLE_COMMAND_MENU_STATE_DEFERRED_BEGIN = 21,
    BATTLE_COMMAND_MENU_STATE_DEFERRED_WAIT = 22,
    BATTLE_COMMAND_MENU_STATE_RESTORE_COMMAND_SELECTION = 23,
    BATTLE_COMMAND_MENU_STATE_RESUME = 24
};

enum {
    BATTLE_INPUT_UP = 0x1000,
    BATTLE_INPUT_RIGHT = 0x2000,
    BATTLE_INPUT_DOWN = 0x4000,
    BATTLE_INPUT_HORIZONTAL_MASK = 0xA000,
    BATTLE_INPUT_CLEAR_VERTICAL_MASK = 0xAFFF,
    BATTLE_INPUT_LIMIT_BREAK_DIRECTION_MASK = 0x7000,
};

enum {
    BATTLE_MENU_OPEN_DELAY_FRAMES = 6,
    BATTLE_MENU_CANCEL_INPUT_DELAY = 0x10,
    BATTLE_MENU_LIMIT_SLIDE_STEP = 8,
    BATTLE_MENU_CURSOR_BASE_Y = 0xE1,
    BATTLE_COMMAND_PRIMARY_SELECTION = 0,
    BATTLE_COMMAND_CAST_WIDTH_PADDING = 18,
    BATTLE_COMMAND_CAST_RIGHT_EDGE = 122,
    BATTLE_COMMAND_CAST_STATUS_MASK = BATTLE_STATUS_DOUBLE | BATTLE_STATUS_TRIPLE,
    BATTLE_COMMAND_CAST_CURSOR_INSET = 7,
    BATTLE_COMMAND_INNER_WIDTH_PADDING = 16,
    BATTLE_COMMAND_CLEAR_FORCED_TARGET_LIST = 0xFFFFFF0F,
    BATTLE_COMMAND_SELECTION_INVALID = 0,
    BATTLE_COMMAND_SELECTION_SUBMENU = 1,
    BATTLE_COMMAND_SELECTION_READY_TO_DISPATCH = 2,
    BATTLE_COMMAND_REOPEN_CURRENT_MEMBER = -3,
    BATTLE_COMMAND_SOUND_OPEN = 4,
    BATTLE_COMMAND_SOUND_LIMIT_READY = 0x15
};

enum {
    BATTLE_COMMAND_MENU_INITIAL_WINDOW_WIDTH = 64,
    BATTLE_COMMAND_MENU_INITIAL_INNER_WIDTH = 56
};

enum {
    BATTLE_UI_BOUND_COORDINATE_MASK = 0xFFFF,
    BATTLE_UI_BOUND_Y_SHIFT = 16
};

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

typedef struct {
    u8 commandId;
    u8 commandArgument;
    u16 targetMask;
    s32 submenuEntryIndex;
    u16 resumeSideMask;
    u16 reserved;
} BattleCommandSelection;

extern BattleCommandSelection g_battleCommandSelections[BATTLE_COMMAND_SELECTION_CAPACITY];
extern s32 g_battleCommandSelectionCount;
extern BattleUiTask g_battleUiTasks[BATTLE_UI_TASK_COUNT];

typedef struct {
    s16 transitionProgress;
    s16 displayedProgress;
    s16 statusChangeTimer;
    u8 showStatus;
    u8 displayRequested;
} BattleTargetPartyPanel;

extern BattleTargetPartyPanel g_battleTargetPartyPanel;

typedef union {
    struct {
        u16 minX, minY, maxX, maxY;
    } coordinates;
    struct {
        u32 minXY, maxXY;
    } packed;
} BattleUiRedrawBounds;

extern BattleUiRedrawBounds g_battleUiRedrawBounds;

void UpdateBattleTargetPartyPanel(void);
u8 *RenderBattleTargetPartyPanel(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state);

void InitializeBattlePartyHud(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleHudEntry *entry = g_battleHudEntries;
    s32 partySlotIndex;

    ResetBattleHudTransition();
    partySlotIndex = 0;
    do {
        ResetBattleHudEntry(entry, partySlotIndex);
        partySlotIndex++;
        entry++;
    } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);
    RebuildBattleHudRows();
    updateCallback.withoutTask = UpdateBattlePartyHudEntries;
    RegisterBattleUiTask(BATTLE_UI_TASK_PARTY_HUD, updateCallback, RenderBattlePartyHudEntries, NULL);
    SetBattleUiTaskState(BATTLE_UI_TASK_PARTY_HUD, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
    UpdateBattlePartyHudEntries();
}

void RequestBattleTargetPartyPanel(s32 displayRequested, s32 showStatus) {
    BattleTargetPartyPanel *panel = &g_battleTargetPartyPanel;

    panel->displayRequested = displayRequested;
    if (displayRequested == 0) {
        panel->transitionProgress = 0;
    } else {
        panel->showStatus = showStatus;
    }
}

s32 IsBattleHudStatusSet(const BattleHudEntry *entry, s32 statusIndex) {
    u32 statusMask;

    statusIndex &= BATTLE_HUD_STATUS_INDEX_MASK;
    if (statusIndex >= BATTLE_HUD_STATUS_BITS_PER_WORD) {
        statusMask = entry->battleStatusMask;
        statusIndex &= BATTLE_HUD_STATUS_BIT_MASK;
    } else {
        statusMask = entry->persistentStatusMask;
        statusIndex &= BATTLE_HUD_STATUS_BIT_MASK;
    }
    return (statusMask & (1U << statusIndex)) != 0;
}

s32 FindNextBattleHudStatus(const BattleHudEntry *entry) {
    s32 firstIndex;
    s32 scanIndex = 0;
    s32 statusIndex;

    firstIndex = entry->displayedStatusIndex;
    firstIndex++;
    do {
        s32 enabled;
        statusIndex = (firstIndex + scanIndex) & BATTLE_HUD_STATUS_INDEX_MASK;
        enabled = IsBattleHudStatusSet(entry, statusIndex);
        scanIndex++;
        if (!enabled) {
            if (scanIndex < BATTLE_HUD_STATUS_INDEX_MASK) {
                continue;
            }
            return entry->displayedStatusIndex;
        }
        return statusIndex;
    } while (1);
}

s32 CountBattleHudStatusBits(u32 statusMask) {
    s32 count = 0;
    s32 bitIndex = 0;
    u32 bit = 1;

    do {
        if (statusMask & (bit << bitIndex)) {
            count++;
        }
        bitIndex++;
    } while (bitIndex < BATTLE_HUD_STATUS_BITS_PER_WORD);
    return count;
}

void UpdateBattleTargetPartyPanel(void) {
    BattleTargetPartyPanel *panel;
    BattleHudEntry *entry;
    s32 transitionProgress;
    s32 cumulativeBitCount;
    s32 partySlotIndex;
    s32 shouldCycleStatus;
    u32 combinedStatusMask;
    u16 pressedButtons;

    panel = &g_battleTargetPartyPanel;
    pressedButtons = battleUiScratch->input.masks.pressed;

    if (panel->displayRequested != 0) {
        transitionProgress = panel->transitionProgress;
        transitionProgress += BATTLE_PARTY_PANEL_TRANSITION_STEP;

        if (transitionProgress >= BATTLE_PARTY_PANEL_PROGRESS_MAX) {
            transitionProgress = BATTLE_PARTY_PANEL_PROGRESS_MAX;
            SetBattleUiTaskState(BATTLE_UI_TASK_TARGET_PARTY_PANEL, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        } else {
            SetBattleUiTaskState(BATTLE_UI_TASK_TARGET_PARTY_PANEL, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        }

        panel->transitionProgress = transitionProgress;
        panel->displayedProgress = transitionProgress;
    } else {
        panel->transitionProgress = 0;
        panel->statusChangeTimer = 0;
    }

    if (panel->statusChangeTimer != 0) {
        panel->statusChangeTimer -= BATTLE_PARTY_PANEL_STATUS_TIMER_STEP;
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        if (panel->statusChangeTimer < 0) {
            panel->statusChangeTimer = 0;
        }
    }

    panel->displayRequested = 0;

    if (panel->transitionProgress != 0) {
        battleUiScratch->workRect.rect.x = BATTLE_PARTY_PANEL_X;
        battleUiScratch->workRect.rect.y = BATTLE_PARTY_PANEL_Y;
        battleUiScratch->workRect.rect.w = BATTLE_PARTY_PANEL_WIDTH;
        battleUiScratch->workRect.rect.h = BATTLE_PARTY_PANEL_HEIGHT;
        ExpandBattleUiRedrawBounds(&battleUiScratch->workRect.rect);
    }

    if (pressedButtons & BATTLE_INPUT_STATUS_CYCLE) {
        entry = g_battleHudEntries;
        combinedStatusMask = 0;
        shouldCycleStatus = 0;
        partySlotIndex = 0;

        do {
            cumulativeBitCount = 0;

            if (entry->active != 0) {
                combinedStatusMask |= entry->persistentStatusMask;
                cumulativeBitCount = CountBattleHudStatusBits(combinedStatusMask);

                combinedStatusMask |= entry->battleStatusMask;
                cumulativeBitCount += CountBattleHudStatusBits(combinedStatusMask);
            }

            if (cumulativeBitCount >= 2) {
                shouldCycleStatus = 1;
            }

            partySlotIndex++;
            entry++;
        } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

        if (panel->transitionProgress == BATTLE_PARTY_PANEL_PROGRESS_MAX && shouldCycleStatus != 0) {
            entry = g_battleHudEntries;
            partySlotIndex = 0;

            do {
                if (entry->active != 0) {
                    entry->previousDisplayedStatusIndex = entry->displayedStatusIndex;
                    entry->displayedStatusIndex = FindNextBattleHudStatus(entry);
                }

                partySlotIndex++;
                entry++;
            } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

            panel->statusChangeTimer = BATTLE_PARTY_PANEL_PROGRESS_MAX;
        }
    } else if (panel->transitionProgress != 0) {
        entry = g_battleHudEntries;
        partySlotIndex = 0;

        do {
            if (entry->active != 0) {
                if ((entry->persistentStatusMask | entry->battleStatusMask) != 0) {
                    if (IsBattleHudStatusSet(entry, entry->displayedStatusIndex) == 0) {
                        entry->displayedStatusIndex = FindNextBattleHudStatus(entry);
                    }
                }
            }

            partySlotIndex++;
            entry++;
        } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);
    }
}

u8 *AppendBattlePartyPanelHp(P_TAG *orderingTable, u8 *packetCursor) {
    BattleHudEntry *entry = g_battleHudEntries;
    s32 partySlotIndex = 0;
    s32 rowOffset = 0;

    for (; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++, entry++) {
        if (entry->active) {
            s32 rowY = rowOffset + BATTLE_PARTY_PANEL_FIRST_HP_Y;
            packetCursor = RenderBattlePartyPanelCurrentHp(orderingTable, packetCursor, entry, BATTLE_PARTY_PANEL_CURRENT_HP_X, rowY);
            packetCursor = RenderBattlePartyPanelMaxHp(orderingTable, packetCursor, entry, BATTLE_PARTY_PANEL_MAX_HP_SEPARATOR_X, rowY);
            rowOffset += BATTLE_PARTY_PANEL_ROW_SPACING;
        }
    }
    return packetCursor;
}

u8 *GetBattleHudStatusName(s32 statusIndex) {
    if (statusIndex >= BATTLE_HUD_STATUS_BITS_PER_WORD) {
        statusIndex -= BATTLE_HUD_STATUS_MENU_TEXT_SKIPPED_SLOTS;
    }
    return getMenuString(statusIndex + BATTLE_HUD_STATUS_MENU_TEXT_BASE);
}

u8 *AppendBattleHudStatusName(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry,
                 s32 x, s32 y, s32 statusIndex) {
    u32 statusMask;
    s32 statusBitIndex = statusIndex;

    if (statusIndex >= BATTLE_HUD_STATUS_BITS_PER_WORD) {
        statusMask = entry->battleStatusMask;
    } else {
        statusMask = entry->persistentStatusMask;
    }
    statusBitIndex &= BATTLE_HUD_STATUS_BIT_MASK;
    if (statusMask & (1U << statusBitIndex)) {
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, x, y,
                                     GetBattleHudStatusName(statusIndex), BATTLE_HUD_STATUS_TEXT_CLUT);
    }
    return packetCursor;
}

u8 *AppendBattlePartyPanelStatuses(P_TAG *orderingTable, u8 *packetCursor, BattleTargetPartyPanel *panel) {
    BattleHudEntry *entry;
    s32 rightEdgeX;
    s32 partySlotIndex;
    s32 activeRowIndex;

    entry = g_battleHudEntries;

    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);

    rightEdgeX = BATTLE_PARTY_PANEL_STATUS_RIGHT_EDGE;

    if (panel->statusChangeTimer != 0) {
        s32 previousRightEdgeX;
        s32 curveSample;
        s32 scaled;
        s32 transitionWidth;

        curveSample = panel->statusChangeTimer;
        previousRightEdgeX = rightEdgeX;

        curveSample = g_animCurveFadeOut[curveSample / BATTLE_PARTY_PANEL_STATUS_ANIMATION_DIVISOR];
        scaled = (curveSample * BATTLE_PARTY_PANEL_STATUS_ANIMATION_SCALE) / BATTLE_PARTY_PANEL_STATUS_ANIMATION_DIVISOR;

        rightEdgeX = scaled + BATTLE_PARTY_PANEL_STATUS_RIGHT_EDGE;
        transitionWidth = scaled;

        if (transitionWidth >= BATTLE_PARTY_PANEL_STATUS_MIN_ANIMATION_WIDTH) {
            partySlotIndex = 0;
            activeRowIndex = 0;

            do {
                s32 rowY = BATTLE_PARTY_PANEL_FIRST_STATUS_Y;

                if (entry->active != 0) {
                    s32 statusIndex;

                    rowY += activeRowIndex * BATTLE_PARTY_PANEL_ROW_SPACING;
                    statusIndex = entry->previousDisplayedStatusIndex;

                    packetCursor = AppendBattleHudStatusName(
                        orderingTable,
                        packetCursor,
                        entry,
                        previousRightEdgeX,
                        rowY,
                        statusIndex
                    );
                    activeRowIndex++;
                }

                partySlotIndex++;
                entry++;
            } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

            battleUiScratch->clipRect.rect.x = BATTLE_PARTY_PANEL_X;
            battleUiScratch->clipRect.rect.y = BATTLE_PARTY_PANEL_Y;
            battleUiScratch->clipRect.rect.w = transitionWidth;
            battleUiScratch->clipRect.rect.h = BATTLE_PARTY_PANEL_HEIGHT;

            packetCursor = AppendBattleUiDrawAreaRect(
                orderingTable,
                packetCursor,
                &battleUiScratch->clipRect
            );
        }

        battleUiScratch->clipRect.rect.x =
            rightEdgeX - BATTLE_PARTY_PANEL_STATUS_MIN_ANIMATION_WIDTH;
        battleUiScratch->clipRect.rect.w = BATTLE_PARTY_PANEL_STATUS_EDGE_WIDTH;
        battleUiScratch->clipRect.rect.y = BATTLE_PARTY_PANEL_Y;
        battleUiScratch->clipRect.rect.h = BATTLE_PARTY_PANEL_HEIGHT;

        packetCursor = (u8 *)DrawWindowFrameSides(
            orderingTable,
            (DR_AREA *)packetCursor,
            &battleUiScratch->clipRect.rect,
            battleUiScratch->spriteColorCode,
            WINDOW_FRAME_LEFT
        );
    }

    entry = g_battleHudEntries;
    partySlotIndex = 0;
    activeRowIndex = 0;

    do {
        s32 rowY = BATTLE_PARTY_PANEL_FIRST_STATUS_Y;

        if (entry->active != 0) {
            s32 statusIndex;

            rowY += activeRowIndex * BATTLE_PARTY_PANEL_ROW_SPACING;
            statusIndex = entry->displayedStatusIndex;

            packetCursor = AppendBattleHudStatusName(
                orderingTable,
                packetCursor,
                entry,
                rightEdgeX,
                rowY,
                statusIndex
            );
            activeRowIndex++;
        }

        partySlotIndex++;
        entry++;
    } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

    battleUiScratch->clipRect.rect.x = BATTLE_PARTY_PANEL_X;
    battleUiScratch->clipRect.rect.y = BATTLE_PARTY_PANEL_Y;
    battleUiScratch->clipRect.rect.w = BATTLE_PARTY_PANEL_STATUS_CLIP_WIDTH;
    battleUiScratch->clipRect.rect.h = BATTLE_PARTY_PANEL_HEIGHT;

    return AppendBattleUiDrawAreaRect(
        orderingTable,
        packetCursor,
        &battleUiScratch->clipRect
    );
}


u8 *RenderBattleTargetPartyPanel(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    BattleHudEntry *entry = g_battleHudEntries;
    BattleTargetPartyPanel *panel = &g_battleTargetPartyPanel;
    s16 savedNameClipX[BATTLE_PARTY_SLOT_COUNT];
    s32 progress;
    s32 windowProgress;
    s32 partySlotIndex;
    s16 *clipPosition;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        panel->displayedProgress = panel->transitionProgress;
    }

    progress = panel->displayedProgress;
    if (progress == 0) {
        entry[0].displayedStatusIndex = 0;
        entry[1].displayedStatusIndex = 0;
        entry[2].displayedStatusIndex = 0;
        return packetCursor;
    }

    battleUiScratch->iconClutOffset = 0;
    orderingTable++;
    if (panel->showStatus != 0) {
        battleUiScratch->iconId = BATTLE_PARTY_PANEL_STATUS_ICON;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, BATTLE_PARTY_PANEL_X, BATTLE_PARTY_PANEL_Y);
        packetCursor = AppendBattlePartyPanelStatuses(orderingTable, packetCursor, panel);
    } else {
        battleUiScratch->iconId = BATTLE_PARTY_PANEL_HP_ICON;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, BATTLE_PARTY_PANEL_X, BATTLE_PARTY_PANEL_Y);
        packetCursor = AppendBattlePartyPanelHp(orderingTable, packetCursor);
    }

    battleUiScratch->workRect.rect.x = BATTLE_PARTY_PANEL_X;
    battleUiScratch->workRect.rect.y = BATTLE_PARTY_PANEL_Y;
    battleUiScratch->workRect.rect.w = BATTLE_PARTY_PANEL_WIDTH;
    battleUiScratch->workRect.rect.h = BATTLE_PARTY_PANEL_HEIGHT;
    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_PARTY_PANEL_BACKGROUND_OFFSET;

    entry = g_battleHudEntries;
    partySlotIndex = 0;
    clipPosition = savedNameClipX;
    do {
        partySlotIndex++;
        *clipPosition = entry->nameClipX;
        entry++;
        clipPosition++;
    } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

    if (progress >= 0) {
        windowProgress = BATTLE_PARTY_PANEL_PROGRESS_MAX;
        if (progress <= BATTLE_PARTY_PANEL_PROGRESS_MAX) {
            windowProgress = progress;
        }
    } else {
        windowProgress = 0;
    }
    packetCursor = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, windowProgress, 0);

    entry = g_battleHudEntries;
    partySlotIndex = 0;
    do {
        entry->nameClipX = savedNameClipX[partySlotIndex];
        partySlotIndex++;
        entry++;
    } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

    ExpandBattleHudHpAndGaugeClipBounds(&battleUiScratch->clipRect.rect);
    return packetCursor;
}

void InitializeBattleTargetPartyPanel(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleTargetPartyPanel *panel = &g_battleTargetPartyPanel;

    panel->displayRequested = 0;
    panel->showStatus = 0;
    panel->transitionProgress = 0;
    panel->displayedProgress = 0;
    panel->showStatus = 0;
    panel->statusChangeTimer = 0;
    updateCallback.withoutTask = UpdateBattleTargetPartyPanel;
    RegisterBattleUiTask(BATTLE_UI_TASK_TARGET_PARTY_PANEL, updateCallback, RenderBattleTargetPartyPanel, NULL);
    UpdateBattleTargetPartyPanel();
}

BattleCommand *GetSelectedBattleCommand(void) {
    BattleCommandMenuState *menuState = &g_battleCommandMenuState;
    return &g_battleChars.chars[menuState->partySlotIndex].abilityCommands[menuState->selectedCommandIndex];
}

BattleCommandSelection *GetBattleCommandSelections(void) {
    return g_battleCommandSelections;
}

s32 GetBattleCommandSelectionEntryIndex(s32 selectionIndex) {
    BattleCommandSelection *selections = GetBattleCommandSelections();
    return selections[selectionIndex].submenuEntryIndex;
}

s32 GetBattleCommandSelectionTargetMask(s32 selectionIndex) {
    BattleCommandSelection *selections = GetBattleCommandSelections();
    return selections[selectionIndex].targetMask;
}

s32 GetBattleCommandSelectionSideMask(s32 selectionIndex) {
    BattleCommandSelection *selections = GetBattleCommandSelections();
    return selections[selectionIndex].resumeSideMask;
}

void ClearBattleCommandSelections(void) {
    g_battleCommandSelectionCount = 0;
}

void UndoLastBattleCommandSelection(void) {
    s32 selectionCount = g_battleCommandSelectionCount;
    if (selectionCount > 0) {
        g_battleCommandSelectionCount = selectionCount - 1;
    }
}

s32 GetBattleCommandSelectionCount(void) {
    return g_battleCommandSelectionCount;
}

void DispatchBattleCommandSelections(s32 partySlotIndex, s32 useSeparateActionSlots) {
    BattleCommandSelection *selection = GetBattleCommandSelections();
    s32 selectionIndex = 0;
    s32 actionSlotIndex;
    s32 targetMaskFilter;
    u16 targetMask;

    if (g_battleCommandSelectionCount > 0) {
        targetMaskFilter = ~BATTLE_SELECTION_NO_CURSOR;
        do {
            actionSlotIndex = BATTLE_PENDING_ACTION_PRIMARY_ENTRY;
            if (useSeparateActionSlots != 0) {
                actionSlotIndex = selectionIndex;
            }
            selectionIndex++;
            targetMask = selection->targetMask;
            PrepareBattleCommandPendingActions(actionSlotIndex, partySlotIndex, selection->commandId, selection->commandArgument,
                          targetMask & targetMaskFilter);
            selection++;
        } while (selectionIndex < g_battleCommandSelectionCount);
    }
    ClearBattleCommandSelections();
}

void DispatchBattleSelectionsToSeparateActionSlots(s32 partySlotIndex) {
    DispatchBattleCommandSelections(partySlotIndex, 1);
}

void DispatchBattleSelectionsToPrimaryActionSlot(s32 partySlotIndex) {
    DispatchBattleCommandSelections(partySlotIndex, 0);
}

/* Only resumable selections use the fifth argument. Immediate dispatch can leave it unspecified. */
void AppendBattleCommandSelection(s32 commandId, s32 commandArgument, s32 targetMask, s32 submenuEntryIndex,
                                  s32 resumeSideMask) {
    BattleCommandSelection *selections = GetBattleCommandSelections();
    s32 selectionIndex = g_battleCommandSelectionCount;
    BattleCommandSelection *selection;

    g_battleCommandSelectionCount = selectionIndex + 1;
    selection = &selections[selectionIndex];
    selection->commandId = commandId;
    selection->commandArgument = commandArgument;
    selection->targetMask = targetMask;
    selection->submenuEntryIndex = submenuEntryIndex;
    selection->resumeSideMask = resumeSideMask;
}

void PrepareBattleCommandPartyMemberSwitch(void) {
    BattleCommandMenuState *menu = &g_battleCommandMenuState;
    s32 partySlotIndex;

    menu->state = BATTLE_COMMAND_MENU_STATE_SWITCH_PARTY_MEMBER;
    battleUiScratch->battleUiMode = BATTLE_UI_MODE_NORMAL;
    g_battlePauseHelpText = NULL;
    SetBattleAtbWaitRequest(0);

    partySlotIndex = menu->partySlotIndex;
    menu->noticeTimer = 0;
    menu->listTransitionProgress = 0;

    if (partySlotIndex >= 0) {
        menu->abilityCommands = g_battleChars.chars[partySlotIndex].abilityCommands;
        menu->limitBreakCommand = &g_battleChars.chars[partySlotIndex].limitBreakCommand;
    }
}

void BattleCommandSubmenuCloseStub(void) {
}

void ReturnToBattleCommandMenuFromSubmenu(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandMenuState *menu = &g_battleCommandMenuState;
    s32 partySlotIndex;

    menu->state = BATTLE_COMMAND_MENU_STATE_RESTORE_COMMAND_SELECTION;
    menu->noticeTimer = 0;
    g_battlePauseHelpText = NULL;
    battleUiScratch->battleUiMode = BATTLE_UI_MODE_NORMAL;
    g_battlePauseHelpText = NULL;
    battleUiScratch->flags.masks.window &= ~BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN;

    SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
    updateCallback.withTask = NULL;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, NULL, NULL);
    SetBattleAtbWaitRequest(0);

    partySlotIndex = menu->partySlotIndex;
    if (partySlotIndex >= 0) {
        menu->abilityCommands = g_battleChars.chars[partySlotIndex].abilityCommands;
        menu->limitBreakCommand = &g_battleChars.chars[partySlotIndex].limitBreakCommand;
    }
}

void SelectBattlePartyMember(s32 partySlotIndex) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandMenuState *menuState = &g_battleCommandMenuState;

    menuState->partySlotIndex = partySlotIndex;
    battleUiScratch->battleUiMode = BATTLE_UI_MODE_NORMAL;
    g_battlePauseHelpText = NULL;

    SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);

    g_battlePauseHelpText = NULL;
    menuState->previousPartySlotIndex = BATTLE_PREVIOUS_PARTY_SLOT_UNINITIALIZED;
    menuState->transitionProgress = 0;
    menuState->state = BATTLE_COMMAND_MENU_STATE_INIT;
    menuState->noticeTimer = 0;
    menuState->limitBreakTransitionProgress = 0;
    menuState->listTransitionProgress = 0;

    if (partySlotIndex < 0) {
        ClearBattleCursorOverlapFlags();
    }

    QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
    QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
    updateCallback.withTask = NULL;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, NULL, NULL);
}

/** Return the selected party slot only when its command menu is fully open. */
s32 GetSelectedBattlePartyMember(void) {
    const BattleCommandMenuState *menuState = &g_battleCommandMenuState;

    if (menuState->transitionProgress == BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
        return menuState->partySlotIndex;
    }
    return BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
}

/** Return the command menu's party slot even while the menu is transitioning. */
s32 GetActiveBattlePartyMember(void) {
    const BattleCommandMenuState *menuState = &g_battleCommandMenuState;

    if (menuState->transitionProgress != 0) {
        return menuState->partySlotIndex;
    }
    return BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
}

u32 PrepareBattleCommandMenuAndMeasureWidth(BattleCommandMenuState *menu, s32 partySlotIndex) {
    u32 widestName = 0;
    s32 commandIndex;
    u32 nameWidth;

    RefreshBattlePartyLimitBreakAvailability(partySlotIndex);
    menu->limitBreakChoiceCount = BuildBattleLimitBreakMenuEntries(partySlotIndex);

    for (commandIndex = 0; commandIndex < BATTLE_COMMAND_MENU_SLOT_COUNT; commandIndex++) {
        nameWidth = getFirstLineWidth(getBattleCommandName(menu->abilityCommands[commandIndex].commandId));
        if (widestName < nameWidth) {
            widestName = nameWidth;
        }
        if (menu->abilityCommands[commandIndex].flags & BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) {
            nameWidth = getFirstLineWidth(getBattleCommandName(menu->limitBreakCommand->commandId));
            if (widestName < nameWidth) {
                widestName = nameWidth;
            }
        }
    }
    widestName += BATTLE_COMMAND_MENU_HORIZONTAL_PADDING;
    return ((widestName + 1) >> 1) << 1;
}

void ResetBattleHudSavedCursors(BattleHudEntry *entry) {
    s32 cursorIndex;

    for (cursorIndex = 0; cursorIndex < BATTLE_HUD_SAVED_MENU_CURSOR_COUNT; cursorIndex++) {
        entry->savedMenuCursors[cursorIndex] = 0;
    }
    for (cursorIndex = 0; cursorIndex < BATTLE_UI_ENEMY_COUNT; cursorIndex++) {
        entry->savedDrawCursors[cursorIndex] = 0;
    }
    entry->savedDrawEnemyIndex = 0;
}

void ResetBattleHudCursorsIfMemoryDisabled(BattleHudEntry *entry) {
    if ((g_gameState.config.flags & CONFIG_CURSOR) == 0) {
        ResetBattleHudSavedCursors(entry);
    }
}

s32 ConfirmBattleCommandMenuSelection(BattleCommandMenuState *menu, BattleCommand *command) {
    u32 result;
    u32 availableTargetMask;
    u32 targetInfoFlags;
    s32 submenuIndex;
    s32 alternateCommandSelected;
    s32 initialTargetMask;
    s32 enemyTargetIndex;
    s32 commandParameter;
    s32 commandFlags;

    result = BATTLE_COMMAND_SELECTION_INVALID;

    if (menu->limitBreakTransitionProgress != 0) {
        if ((command->flags & BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) != 0) {
            command = menu->limitBreakCommand;
            menu->limitBreakTransitionProgress = BATTLE_COMMAND_LIMIT_SLIDE_SCALE;
        } else {
            menu->limitBreakTransitionProgress = 0;
        }
    } else {
        menu->limitBreakTransitionProgress = 0;
    }

    SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
    SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);

    if ((command->flags & BATTLE_COMMAND_FLAG_UNAVAILABLE) != 0) {
        goto invalid;
    }

    if (command->commandId == BATTLE_COMMAND_NONE) {
        goto invalid;
    }

    submenuIndex = command->subMenuFlags & SUB_MENU_MASK;
    targetInfoFlags = command->targetInfo;

    if ((command->subMenuFlags & SUB_MENU_NONE) != 0) {
        alternateCommandSelected = menu->limitBreakTransitionProgress != 0;
        commandFlags = command->flags;

        if ((targetInfoFlags & TARGET_INFO_NO_CURSOR) != 0) {
            availableTargetMask = GetBattleUiTargetMask(
                commandFlags & BATTLE_COMMAND_FLAG_TARGETS_KNOCKED_OUT_ALLIES
            );

            if ((targetInfoFlags & TARGET_INFO_ENEMY_SIDE) != 0) {
                initialTargetMask = (1 << BATTLE_PARTY_SLOT_COUNT);

                for (enemyTargetIndex = BATTLE_PARTY_SLOT_COUNT; enemyTargetIndex < BATTLE_TARGET_SLOT_COUNT; enemyTargetIndex++) {
                    if ((availableTargetMask & (1U << enemyTargetIndex)) != 0) {
                        initialTargetMask = enemyTargetIndex << enemyTargetIndex;
                        break;
                    }
                }
            } else {
                initialTargetMask = 1 << menu->partySlotIndex;
            }

            initialTargetMask = BuildBattleTargetSelectionMask(
                targetInfoFlags,
                initialTargetMask,
                availableTargetMask,
                FilterBattleTargetsByDefaultSide(targetInfoFlags, BATTLE_TARGET_MASK_ALL_BITS)
            );

            commandParameter = GetBattleTargetSideMask();

            AppendBattleCommandSelection(
                command->commandId,
                0,
                (u16)initialTargetMask,
                0,
                (u16)commandParameter
            );

            result = BATTLE_COMMAND_SELECTION_READY_TO_DISPATCH;

            goto success;
        }

        InitializeBattleCommandTargetSubmenu(
            menu->partySlotIndex,
            command->commandId,
            command->subMenuFlags,
            alternateCommandSelected
        );

        goto success;
    }

    switch (submenuIndex) {
    case SUB_MENU_MAGIC:
    {
        s32 requiredCastCount;

        requiredCastCount = BATTLE_CAST_COUNT_SINGLE;

        switch (command->commandId) {
        case BATTLE_COMMAND_DOUBLE:
            requiredCastCount = BATTLE_CAST_COUNT_DOUBLE;
            break;

        case BATTLE_COMMAND_TRIPLE:
            requiredCastCount = BATTLE_CAST_COUNT_TRIPLE;
            break;
        }

        OpenBattleMagicSubmenu(
            menu->partySlotIndex,
            BATTLE_COMMAND_SUBMENU_MODE_MAGIC,
            BATTLE_SUBMENU_ENTRY_CAPACITY,
            requiredCastCount,
            GetBattlePartyMagicList
        );
        goto success;
    }

    case SUB_MENU_ITEM:
        if (command->commandId == BATTLE_COMMAND_DOUBLE) {
            InitializeBattleDoubleItemSubmenu(
                menu->partySlotIndex,
                BATTLE_COMMAND_SUBMENU_MODE_ITEM,
                BATTLE_SUBMENU_ENTRY_CAPACITY,
                GetBattleItemList
            );
        } else {
            OpenBattleItemSubmenu(
                menu->partySlotIndex,
                BATTLE_COMMAND_SUBMENU_MODE_ITEM,
                BATTLE_SUBMENU_ENTRY_CAPACITY,
                GetBattleItemList
            );
        }
        goto success;

    case SUB_MENU_GF:
        InitializeBattleGfSubmenu(
            menu->partySlotIndex,
            BATTLE_COMMAND_SUBMENU_MODE_GF,
            GF_COUNT,
            GetBattleGfList
        );
        goto success;

    case SUB_MENU_DRAW:
        InitializeBattleDrawMenu(
            menu->partySlotIndex,
            command->commandId,
            command->targetInfo,
            command->flags
        );
        goto success;

    case SUB_MENU_BLUE_MAGIC:
        OpenBattleBlueMagicSubmenu(
            menu->partySlotIndex,
            command->commandId,
            BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK,
            menu->limitBreakChoiceCount,
            GetBattleLimitBreakEntries
        );
        goto success;

    case SUB_MENU_COMBINE:
        OpenBattleCombineSubmenu(
            menu->partySlotIndex,
            command->commandId,
            BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK,
            menu->limitBreakChoiceCount,
            GetBattleLimitBreakEntries
        );
        goto success;

    case SUB_MENU_SHOT:
        OpenBattleShotSubmenu(
            menu->partySlotIndex,
            command->commandId,
            BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK,
            menu->limitBreakChoiceCount,
            GetBattleLimitBreakEntries
        );
        goto success;

    case SUB_MENU_LIMIT:
        OpenBattleTemporaryLimitBreakSubmenu(
            menu->partySlotIndex,
            command->commandId,
            BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK,
            menu->limitBreakChoiceCount,
            GetBattleLimitBreakEntries
        );
        goto success;

    case SUB_MENU_SLOT:
        OpenSelphieSlotsSubmenu(
            menu->partySlotIndex,
            command->commandId
        );
        goto success;

    default:
        InitializeBattleCommandTargetSubmenu(
            menu->partySlotIndex,
            command->commandId,
            command->subMenuFlags
        );
        goto success;
    }

success:
    PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CONFIRM);

    if (result != BATTLE_COMMAND_SELECTION_INVALID) {
        return result;
    }

    result = BATTLE_COMMAND_SELECTION_SUBMENU;
    goto returnResult;

invalid:
    PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_ERROR);
    result = BATTLE_COMMAND_SELECTION_INVALID;

returnResult:
    return result;
}

s32 PrepareBattleCastCountMenu(BattleCommandMenuState *menu, const BattleCommand *command, BattleHudEntry *entry) {
    s32 hasChoices = 0;
    s32 choiceCount;

    if (!(command->flags & BATTLE_COMMAND_FLAG_UNAVAILABLE)) {
        if (command->flags & BATTLE_COMMAND_FLAG_SINGLE_OR_DOUBLE) {
            choiceCount = BuildBattleSingleOrDoubleCastChoices(menu->partySlotIndex);
            if (choiceCount != menu->castChoiceCount) {
                entry->savedMenuCursors[BATTLE_SINGLE_OR_DOUBLE_CURSOR_SLOT] = 0;
            }
            if (entry->savedMenuCursors[BATTLE_SINGLE_OR_DOUBLE_CURSOR_SLOT] >= choiceCount) {
                entry->savedMenuCursors[BATTLE_SINGLE_OR_DOUBLE_CURSOR_SLOT] = choiceCount - 1;
            }
            menu->castChoiceCount = choiceCount;
            menu->castCursorSlot = BATTLE_SINGLE_OR_DOUBLE_CURSOR_SLOT;
            menu->castWindowId = BATTLE_SINGLE_OR_DOUBLE_WINDOW_ID;
            if (menu->castChoiceCount != 0) {
                hasChoices = 1;
            }
        }
        if (command->flags & BATTLE_COMMAND_FLAG_MULTICAST) {
            choiceCount = BuildBattleMulticastStatusChoices(menu->partySlotIndex);
            if (choiceCount != menu->castChoiceCount) {
                entry->savedMenuCursors[BATTLE_MULTICAST_CURSOR_SLOT] = 0;
            }
            if (entry->savedMenuCursors[BATTLE_MULTICAST_CURSOR_SLOT] >= choiceCount) {
                entry->savedMenuCursors[BATTLE_MULTICAST_CURSOR_SLOT] = choiceCount - 1;
            }
            menu->castChoiceCount = choiceCount;
            menu->castCursorSlot = BATTLE_MULTICAST_CURSOR_SLOT;
            menu->castWindowId = BATTLE_MULTICAST_WINDOW_ID;
            if (menu->castChoiceCount != 0) {
                hasChoices = 1;
            }
        }
    }
    return hasChoices;
}


void UpdateBattleCommandMenu(void) {
    BattleCommandMenuState *menu;
    BattleHudEntry *hudEntry;
    BattleCharData *character;
    u8 *menuStateField;
    s32 menuState;
    u16 heldInput;
    u16 repeatedInput;
    u16 pressedInput;

    menu = &g_battleCommandMenuState;

    if (IsBattleLimitBreakInputUiActive() != 0) {
        return;
    }

    if (battleUiScratch->battleUiMode == BATTLE_UI_MODE_NORMAL) {
        heldInput = battleUiScratch->input.masks.held;
        repeatedInput = battleUiScratch->input.masks.repeated;
        pressedInput = battleUiScratch->input.masks.pressed;
    } else {
        heldInput = 0;
        repeatedInput = 0;
        pressedInput = repeatedInput;
    }

    if ((heldInput & BATTLE_INPUT_HORIZONTAL_MASK) != 0) {
        repeatedInput &= BATTLE_INPUT_CLEAR_VERTICAL_MASK;
        pressedInput &= BATTLE_INPUT_CLEAR_VERTICAL_MASK;
    }

    hudEntry = g_battleHudEntries;

    if (IsBattlePartyMemberReady(menu->partySlotIndex) == 0) {
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        g_battlePauseHelpText = NULL;
        menu->partySlotIndex = GetNextBattleReadyPartyMember(menu->partySlotIndex);
        menu->previousPartySlotIndex = -1;
        menu->transitionProgress = 0;
        menu->state = BATTLE_COMMAND_MENU_STATE_INIT;
        menu->noticeTimer = 0;
        menu->limitBreakTransitionProgress = 0;
        menu->listTransitionProgress = 0;
        return;
    }

    hudEntry = &hudEntry[menu->partySlotIndex];
    character = &g_battleChars.chars[menu->partySlotIndex];

    if (hudEntry->active == 0) {
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        g_battlePauseHelpText = NULL;
        menu->limitBreakTransitionProgress = 0;
        menu->partySlotIndex = GetNextBattleReadyPartyMember(menu->partySlotIndex);
        menu->previousPartySlotIndex = -1;
        menu->transitionProgress = 0;
        menu->state = BATTLE_COMMAND_MENU_STATE_INIT;
        menu->noticeTimer = 0;
        menu->listTransitionProgress = 0;
        return;
    }

    if (menu->previousPartySlotIndex != menu->partySlotIndex) {
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        menu->state = BATTLE_COMMAND_MENU_STATE_INIT;
        menu->transitionProgress = BATTLE_MENU_TRANSITION_STEP;
        menu->noticeTimer = 0;
        menu->listTransitionProgress = 0;
        menu->limitBreakTransitionProgress = 0;
        menu->selectedCommandIndex =
            hudEntry->savedMenuCursors[BATTLE_COMMAND_PRIMARY_SELECTION];
    }

    menu->previousPartySlotIndex = menu->partySlotIndex;

    if (menu->transitionProgress == 0) {
        return;
    }

    menuStateField = &menu->state;
    menuState = *menuStateField;

dispatch:
    switch ((u8)menuState) {
    case BATTLE_COMMAND_MENU_STATE_INIT:
        g_battlePauseHelpText = NULL;
        ClearBattleCommandSelections();
        ResetBattleHudCursorsIfMemoryDisabled(hudEntry);

        menu->selectedCommandIndex =
            hudEntry->savedMenuCursors[BATTLE_COMMAND_PRIMARY_SELECTION];
        menu->noticeTimer = 0;
        menu->listTransitionProgress = 0;
        menu->limitBreakTransitionProgress = 0;
        menu->transitionProgress = BATTLE_MENU_TRANSITION_STEP;

        menu->abilityCommands =
            g_battleChars.chars[menu->partySlotIndex].abilityCommands;
        menu->limitBreakCommand =
            &g_battleChars.chars[menu->partySlotIndex].limitBreakCommand;

        menu->commandMenuWidth =
            PrepareBattleCommandMenuAndMeasureWidth(
                menu,
                menu->partySlotIndex
            );

        menu->menuInnerWidth = menu->commandMenuWidth - BATTLE_COMMAND_INNER_WIDTH_PADDING;

        battleUiScratch->selectionIndex =
            BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        battleUiScratch->frame.packed &= BATTLE_COMMAND_CLEAR_FORCED_TARGET_LIST;

        *menuStateField = BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP;

    case BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP:
        menu->openDelayCounter = 0;
        g_battlePauseHelpText = NULL;
        *menuStateField = BATTLE_COMMAND_MENU_STATE_OPEN_DELAY;

    case BATTLE_COMMAND_MENU_STATE_OPEN_DELAY:
        menu->openDelayCounter++;

        if (menu->openDelayCounter >= BATTLE_MENU_OPEN_DELAY_FRAMES) {
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
            SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

            battleUiScratch->selectionIndex =
                BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

            if (menu->transitionProgress ==
                BATTLE_MENU_TRANSITION_STEP) {
                s32 soundId;

                if ((menu->abilityCommands[0].flags &
                     BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) != 0) {
                    soundId = BATTLE_COMMAND_SOUND_LIMIT_READY;
                    menu->partySwitchInputDelay =
                        BATTLE_MENU_CANCEL_INPUT_DELAY;
                } else {
                    soundId = BATTLE_COMMAND_SOUND_OPEN;
                    menu->partySwitchInputDelay = 0;
                }

                PlayBattleUiSoundIfUnpaused(soundId);
            }

            menuState = BATTLE_COMMAND_MENU_STATE_OPEN_BEGIN;
            goto dispatch;
        }

        if (menu->partySwitchInputDelay == 0) {
            if ((pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) != 0) {
                if (CanSwitchBattleCommandPartyMember() == 0) {
                    goto render;
                }

                goto cycle_party_member;
            }
        } else {
            menu->partySwitchInputDelay--;
        }

        goto render;

    case BATTLE_COMMAND_MENU_STATE_OPEN_BEGIN:
        *menuStateField = BATTLE_COMMAND_MENU_STATE_OPEN_TRANSITION;

    case BATTLE_COMMAND_MENU_STATE_OPEN_TRANSITION:
    {
        s32 transitionProgress;

        transitionProgress = menu->transitionProgress;
        transitionProgress += BATTLE_MENU_TRANSITION_STEP;

        if (transitionProgress >= BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
            transitionProgress = BATTLE_COMMAND_MENU_TRANSITION_COMPLETE;
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_SETUP;
        }

        if (menu->partySwitchInputDelay == 0) {
            if ((pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) != 0) {
                if (CanSwitchBattleCommandPartyMember() == 0) {
                    goto store_transition;
                }

                goto cycle_party_member;
            }
        } else {
            menu->partySwitchInputDelay--;
        }

store_transition:
        menu->transitionProgress = transitionProgress;
        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_MAIN_SETUP:
        ClearBattleCommandSelections();
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_MENU);
        *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_ENTER;

    case BATTLE_COMMAND_MENU_STATE_MAIN_ENTER:
        *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_INPUT;

    case BATTLE_COMMAND_MENU_STATE_MAIN_INPUT:
    {
        BattleCommand *commandEntries;
        BattleCommand *command;
        s32 selectedCommandIndex;
        s32 limitBreakSlide;

        battleUiScratch->battleUiMode =
            BATTLE_UI_MODE_NORMAL;

        selectedCommandIndex = menu->selectedCommandIndex;
        command = menu->abilityCommands;
        menu->resumeState = BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP;
        commandEntries = command;
        command = &command[selectedCommandIndex];

        if ((repeatedInput & BATTLE_INPUT_CONFIRM) != 0) {
            s32 selectionResult;

            hudEntry->savedMenuCursors[BATTLE_COMMAND_PRIMARY_SELECTION] =
                selectedCommandIndex;
            menu->listTransitionProgress = 0;

            if (PrepareBattleCastCountMenu(menu, command, hudEntry) != 0) {
                sendSpuCommand(BATTLE_COMMAND_SOUND_CONFIRM);
                menuState = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INIT;
                goto dispatch;
            }

            selectionResult = ConfirmBattleCommandMenuSelection(menu, command);

            if (selectionResult != BATTLE_COMMAND_SELECTION_SUBMENU) {
                if (selectionResult < BATTLE_COMMAND_SELECTION_READY_TO_DISPATCH) {
                    menuState =
                        BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT_SETUP;

                    if (selectionResult == BATTLE_COMMAND_SELECTION_INVALID) {
                        goto dispatch;
                    }
                } else if (selectionResult == BATTLE_COMMAND_SELECTION_READY_TO_DISPATCH) {
                    menu->resumeState =
                        BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP;
                    menuState =
                        BATTLE_COMMAND_MENU_STATE_ACTION_TRANSITION;
                    goto dispatch;
                }
            } else {
                menu->resumeState = selectionResult;
                menuState = BATTLE_COMMAND_MENU_STATE_DEFERRED_BEGIN;
                goto dispatch;
            }
        }

        if (menu->partySwitchInputDelay == 0) {
            if ((pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) != 0) {
                if (CanSwitchBattleCommandPartyMember() == 0) {
                    goto navigate_commands;
                }

                goto cycle_party_member;
            }
        } else {
            menu->partySwitchInputDelay--;
        }

navigate_commands:
        if ((repeatedInput & BATTLE_INPUT_UP) != 0) {
            s32 originalCommandIndex;
            s32 nextCommandIndex;

            originalCommandIndex = selectedCommandIndex;
            nextCommandIndex = selectedCommandIndex - 1;

            if (nextCommandIndex >= 0) {
                do {
                    if (commandEntries[nextCommandIndex].commandId != 0) {
                        selectedCommandIndex = nextCommandIndex;
                        goto up_done;
                    }

                    nextCommandIndex--;
                } while (nextCommandIndex >= 0);
            }

            if (originalCommandIndex < BATTLE_COMMAND_MENU_SLOT_COUNT - 1) {
                nextCommandIndex = BATTLE_COMMAND_MENU_SLOT_COUNT - 1;

                do {
                    if (commandEntries[nextCommandIndex].commandId != 0) {
                        selectedCommandIndex = nextCommandIndex;
                        goto up_done;
                    }

                    nextCommandIndex--;
                } while (originalCommandIndex < nextCommandIndex);
            }

            selectedCommandIndex = originalCommandIndex;

up_done:
            menu->selectedCommandIndex = selectedCommandIndex;
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);
        }

        if ((repeatedInput & BATTLE_INPUT_DOWN) != 0) {
            s32 originalCommandIndex;
            s32 nextCommandIndex;

            originalCommandIndex = selectedCommandIndex;
            nextCommandIndex = selectedCommandIndex + 1;

            if (nextCommandIndex < BATTLE_COMMAND_MENU_SLOT_COUNT) {
                do {
                    if (commandEntries[nextCommandIndex].commandId != 0) {
                        selectedCommandIndex = nextCommandIndex;
                        goto down_done;
                    }

                    nextCommandIndex++;
                } while (nextCommandIndex < BATTLE_COMMAND_MENU_SLOT_COUNT);
            }

            if (originalCommandIndex > 0) {
                nextCommandIndex = 0;

                do {
                    if (commandEntries[nextCommandIndex].commandId != 0) {
                        selectedCommandIndex = nextCommandIndex;
                        goto down_done;
                    }

                    nextCommandIndex++;
                } while (nextCommandIndex < originalCommandIndex);
            }

            selectedCommandIndex = originalCommandIndex;

down_done:
            menu->selectedCommandIndex = selectedCommandIndex;
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);
        }

        if (((heldInput & BATTLE_INPUT_LIMIT_BREAK_DIRECTION_MASK) ==
             BATTLE_INPUT_RIGHT) &&
            ((command->flags &
              BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) != 0)) {
            limitBreakSlide = menu->limitBreakTransitionProgress;
            limitBreakSlide += BATTLE_MENU_LIMIT_SLIDE_STEP;

            if (limitBreakSlide >= BATTLE_COMMAND_LIMIT_SLIDE_SCALE + 1) {
                limitBreakSlide = BATTLE_COMMAND_LIMIT_SLIDE_SCALE;
            } else {
                NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_MENU);
            }
        } else {
            limitBreakSlide = menu->limitBreakTransitionProgress;
            limitBreakSlide -= BATTLE_MENU_LIMIT_SLIDE_STEP;

            if (limitBreakSlide < 0) {
                limitBreakSlide = 0;
            } else {
                NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_MENU);
            }
        }

        menu->limitBreakTransitionProgress = limitBreakSlide;

        if (battleUiScratch->battleUiMode ==
            BATTLE_UI_MODE_NORMAL) {
            SetBattleCursorPosition(
                BATTLE_COMMAND_CURSOR_X,
                menu->selectedCommandIndex * BATTLE_COMMAND_ROW_HEIGHT + BATTLE_COMMAND_CURSOR_Y,
                1,
                0
            );

            SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_SECONDARY);
        }

        if ((menu->limitBreakTransitionProgress != 0) &&
            ((command->flags &
              BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) != 0)) {
            g_battlePauseHelpText =
                getBattleCommandDesc(
                    menu->limitBreakCommand->commandId
                );
        } else {
            g_battlePauseHelpText =
                getBattleCommandDesc(command->commandId);
        }

        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_INIT:
    {
        BattleCommand *command;
        s32 castChoiceIndex;
        s32 maxCastNameWidth;

        castChoiceIndex = 0;
        maxCastNameWidth = 0;

        g_battlePauseHelpText = NULL;

        command =
            g_battleChars.chars[menu->partySlotIndex].multicastChoices;

        menu->castChoices = command;

        if (menu->castChoiceCount != 0) {
            do {
                s32 castNameWidth;

                castNameWidth =
                    getFirstLineWidth(
                        getBattleCommandName(command->commandId)
                    );

                if (maxCastNameWidth < castNameWidth) {
                    maxCastNameWidth = castNameWidth;
                }

                castChoiceIndex++;
                command++;
            } while (castChoiceIndex < menu->castChoiceCount);
        }

        maxCastNameWidth += BATTLE_COMMAND_CAST_WIDTH_PADDING;

        menu->castWindowWidth = maxCastNameWidth;
        menu->castWindowX = BATTLE_COMMAND_CAST_RIGHT_EDGE - maxCastNameWidth;
        menu->castWindowHeight =
            menu->castChoiceCount *
                BATTLE_COMMAND_ROW_HEIGHT +
            BATTLE_COMMAND_ROW_HEIGHT;

        SetBattleCursorLayer(-1, 1);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);

        menu->multicastStatusSnapshot =
            character->battleStatus & BATTLE_COMMAND_CAST_STATUS_MASK;

        *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_OPEN;
    }

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_OPEN:
    {
        s32 castStatus;

        menu->listTransitionProgress +=
            BATTLE_MENU_TRANSITION_STEP;

        if (menu->listTransitionProgress >=
            BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
            menu->listTransitionProgress =
                BATTLE_COMMAND_MENU_TRANSITION_COMPLETE;
            SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
            *menuStateField =
                BATTLE_COMMAND_MENU_STATE_CAST_MENU_CLAMP_SELECTION;
        }

        castStatus = character->battleStatus;
        castStatus &= BATTLE_COMMAND_CAST_STATUS_MASK;

        if ((pressedInput & BATTLE_INPUT_MENU_CLOSE) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_BACK);
            menuState = BATTLE_COMMAND_MENU_STATE_RESTORE_COMMAND_SELECTION;
            goto close_submenu;
        }

        if (menu->castCursorSlot == BATTLE_MULTICAST_CURSOR_SLOT) {
            if (castStatus !=
                (s32)menu->multicastStatusSnapshot) {
                menuState = BATTLE_COMMAND_MENU_STATE_MAIN_SETUP;
                goto close_submenu;
            }

            if ((character->persistentStatus & STATUS_SILENCE) != 0) {
                menuState = BATTLE_COMMAND_MENU_STATE_MAIN_SETUP;
                goto close_submenu;
            }
        }

        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_CLAMP_SELECTION:
    {
        s32 selectedIndex;

        selectedIndex =
            hudEntry->savedMenuCursors[menu->castCursorSlot];

        if (selectedIndex < menu->castChoiceCount) {
            *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT;
            goto render;
        }

        hudEntry->savedMenuCursors[menu->castCursorSlot] =
            menu->castChoiceCount - 1;

        *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT;
        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT:
    {
        BattleCommand *command;
        s32 castStatus;
        s32 castChoiceIndex;
        s32 castCursorY;

        castStatus = character->battleStatus;
        castStatus &= BATTLE_COMMAND_CAST_STATUS_MASK;

        castChoiceIndex =
            hudEntry->savedMenuCursors[menu->castCursorSlot];

        if (menu->castCursorSlot == BATTLE_MULTICAST_CURSOR_SLOT) {
            if ((character->persistentStatus & STATUS_SILENCE) != 0) {
                goto clear_submenu;
            }

            if (menu->castChoiceCount !=
                BuildBattleMulticastStatusChoices(menu->partySlotIndex)) {
                goto clear_submenu;
            }

            if (menu->castChoiceCount == 0) {
                goto clear_submenu;
            }
        }

        if ((repeatedInput & BATTLE_INPUT_UP) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);

            castChoiceIndex--;

            if (castChoiceIndex < 0) {
                castChoiceIndex =
                    menu->castChoiceCount - 1;
            }
        }

        if ((repeatedInput & BATTLE_INPUT_DOWN) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_MOVE);

            castChoiceIndex++;

            if (castChoiceIndex >= menu->castChoiceCount) {
                castChoiceIndex = 0;
            }
        }

        hudEntry->savedMenuCursors[menu->castCursorSlot] =
            castChoiceIndex;

        command = &menu->castChoices[castChoiceIndex];

        g_battlePauseHelpText =
            getBattleCommandDesc(command->commandId);

        if ((repeatedInput & BATTLE_INPUT_CONFIRM) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CONFIRM);

            if (ConfirmBattleCommandMenuSelection(menu, command) != 0) {
                menu->resumeState = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INIT;
                menuState = BATTLE_COMMAND_MENU_STATE_DEFERRED_BEGIN;
                goto dispatch;
            }

            menuState =
                BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT_SETUP;
            goto dispatch;
        }

        if (menu->castCursorSlot == BATTLE_MULTICAST_CURSOR_SLOT) {
            if (castStatus !=
                (s32)menu->multicastStatusSnapshot) {
                goto clear_submenu;
            }
        }

        if ((pressedInput & BATTLE_INPUT_MENU_CLOSE) != 0) {
            PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_BACK);

clear_submenu:
            SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
            menuState = BATTLE_COMMAND_MENU_STATE_RESTORE_COMMAND_SELECTION;

close_submenu:
            {
                s32 transitionProgress;

                transitionProgress =
                    menu->listTransitionProgress;

                menu->resumeState =
                    BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP;
                menu->listTransitionProgress =
                    -transitionProgress;
            }

            goto dispatch;
        }

        if ((pressedInput & BATTLE_INPUT_SWITCH_PARTY_MEMBER) != 0) {
            if (CanSwitchBattleCommandPartyMember() != 0) {
cycle_party_member:
                PlayBattleUiSoundIfUnpaused(BATTLE_COMMAND_SOUND_CYCLE);
                menuState = BATTLE_COMMAND_MENU_STATE_SWITCH_PARTY_MEMBER;
                goto dispatch;
            }
        }

        castCursorY = BATTLE_MENU_CURSOR_BASE_Y;
        castCursorY -= menu->castWindowHeight;
        castCursorY +=
            castChoiceIndex * BATTLE_COMMAND_ROW_HEIGHT;

        SetBattleCursorPosition(
            menu->castWindowX + BATTLE_COMMAND_CAST_CURSOR_INSET,
            castCursorY,
            1,
            0
        );

        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_ACTION_TRANSITION:
        DispatchBattleSelectionsToSeparateActionSlots(menu->partySlotIndex);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_SUBMENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_COMMAND_MENU, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        SetBattleUiTaskState(BATTLE_UI_TASK_CAST_CHOICES, BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_MENU);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_CAST_CHOICES);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_COMMAND_SUBMENU);
        SetBattleTargetListVisibility(0);
        RequestBattleTargetPartyPanel(0, 0);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        *menuStateField = BATTLE_COMMAND_MENU_STATE_ACTION_SETUP;
        goto render;

    case BATTLE_COMMAND_MENU_STATE_ACTION_SETUP:
        EnqueueBattleUiCommand(
            menu->partySlotIndex,
            BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        *menuStateField = BATTLE_COMMAND_MENU_STATE_ACTION_WAIT;
        goto render;

    case BATTLE_COMMAND_MENU_STATE_ACTION_WAIT:
        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            battleUiScratch->selectionIndex =
                BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        }

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        goto render;

    case BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT_SETUP:
        menu->noticeTimer = BATTLE_MENU_RETURN_WAIT_FRAMES;
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT;
        goto render;

    case BATTLE_COMMAND_MENU_STATE_MAIN_RETURN_WAIT:
        menu->noticeTimer--;

        if ((pressedInput & BATTLE_INPUT_WAIT_EXIT_MASK) != 0) {
            menu->noticeTimer = 0;
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            menu->partySwitchInputDelay = 0;
            *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_INPUT;
        }

        if (menu->noticeTimer < 2) {
            menu->noticeTimer = 0;
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            menu->partySwitchInputDelay = 0;
            *menuStateField = BATTLE_COMMAND_MENU_STATE_MAIN_INPUT;
        }

        goto render;

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT_SETUP:
        menu->noticeTimer = BATTLE_MENU_RETURN_WAIT_FRAMES;
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT;
        goto render;

    case BATTLE_COMMAND_MENU_STATE_CAST_MENU_RETURN_WAIT:
        menu->noticeTimer--;

        if ((pressedInput & BATTLE_INPUT_WAIT_EXIT_MASK) != 0) {
            menu->noticeTimer = 0;
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT;
        }

        if (menu->noticeTimer < 2) {
            menu->noticeTimer = 0;
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            *menuStateField = BATTLE_COMMAND_MENU_STATE_CAST_MENU_INPUT;
        }

        goto render;

    case BATTLE_COMMAND_MENU_STATE_SWITCH_PARTY_MEMBER:
    {
        s32 currentPartySlot;
        s32 nextPartySlot;

        currentPartySlot = menu->partySlotIndex;
        nextPartySlot = GetNextBattleReadyPartyMember(currentPartySlot);

        if ((nextPartySlot >= 0) &&
            (currentPartySlot != nextPartySlot)) {
            menu->partySlotIndex = nextPartySlot;
            menuState = BATTLE_COMMAND_MENU_STATE_SAVE_PREVIOUS_CURSOR;
            goto dispatch;
        }

        menu->previousPartySlotIndex = BATTLE_COMMAND_REOPEN_CURRENT_MEMBER;
        goto render;
    }

    case BATTLE_COMMAND_MENU_STATE_SAVE_PREVIOUS_CURSOR:
        hudEntry->savedMenuCursors[BATTLE_COMMAND_PRIMARY_SELECTION] =
            menu->selectedCommandIndex;
        ResetBattleHudCursorsIfMemoryDisabled(hudEntry);

        menu->selectedCommandIndex =
            hudEntry->savedMenuCursors[
                BATTLE_COMMAND_PRIMARY_SELECTION
            ];

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        menu->transitionProgress =
            BATTLE_MENU_TRANSITION_STEP;
        menu->previousPartySlotIndex = -1;
        g_battlePauseHelpText = NULL;

        goto render;

    case BATTLE_COMMAND_MENU_STATE_DEFERRED_BEGIN:
        *menuStateField = BATTLE_COMMAND_MENU_STATE_DEFERRED_WAIT;
        goto render;

    case BATTLE_COMMAND_MENU_STATE_DEFERRED_WAIT:
        goto render;

    case BATTLE_COMMAND_MENU_STATE_RESTORE_COMMAND_SELECTION:
    {
        BattleCommand *command;

        command = menu->abilityCommands;
        command = &command[menu->selectedCommandIndex];

        PrepareBattleCastCountMenu(
            menu,
            command,
            hudEntry
        );

        g_battlePauseHelpText = NULL;

        menu->selectedCommandIndex =
            hudEntry->savedMenuCursors[
                BATTLE_COMMAND_PRIMARY_SELECTION
            ];

        *menuStateField = BATTLE_COMMAND_MENU_STATE_RESUME;
    }

    case BATTLE_COMMAND_MENU_STATE_RESUME:
    {
        s32 nextState;

        nextState = menu->resumeState;

        battleUiScratch->selectionIndex =
            BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
        menu->resumeState =
            BATTLE_COMMAND_MENU_STATE_OPEN_DELAY_SETUP;

        menuState = nextState;
        goto dispatch;
    }

    default:
        goto render;
    }

render:
    battleUiScratch->workRect.rect.x = BATTLE_COMMAND_MENU_WINDOW_X;
    battleUiScratch->workRect.rect.y = BATTLE_COMMAND_MENU_WINDOW_Y;
    battleUiScratch->workRect.rect.w = menu->commandMenuWidth;
    battleUiScratch->workRect.rect.h = BATTLE_COMMAND_MENU_WINDOW_HEIGHT;

    ExpandBattleUiRedrawBounds(&battleUiScratch->workRect.rect);

    menu->frameCounter++;
}

u8 *RenderBattleCommandMenuEntry(P_TAG *orderingTable, u8 *packetCursor, const BattleCommand *command, const u8 *commandName) {
    const BattleCommandMenuState *menu;
    s32 commandFlags;
    s32 textX;
    s32 textY;
    s32 paletteIndex;

    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    menu = &g_battleCommandMenuState;

    battleUiScratch->iconClutOffset = 0;
    commandFlags = command->flags;
    textX = battleUiScratch->workRect.rect.x;
    textY = battleUiScratch->workRect.rect.y;

    if (commandFlags & BATTLE_COMMAND_FLAG_FLASH) {
        paletteIndex = BATTLE_COMMAND_TEXT_FLASH;
        if ((battleUiScratch->frameCounter >> BATTLE_COMMAND_FLASH_SHIFT) & 1) {
            paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
        }
    }
    if (commandFlags & BATTLE_COMMAND_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_COMMAND_TEXT_DISABLED;
    }

    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, commandName, paletteIndex);
    if (commandFlags & BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY) {
        if ((battleUiScratch->frameCounter >> BATTLE_COMMAND_FLASH_SHIFT) & 1) {
            battleUiScratch->iconClutOffset = 0;
        } else {
            battleUiScratch->iconClutOffset = BATTLE_COMMAND_LIMIT_ARROW_ALT_CLUT;
        }
        battleUiScratch->iconId = BATTLE_COMMAND_LIMIT_ARROW_ICON;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor,
                                         textX + menu->commandMenuWidth - BATTLE_COMMAND_LIMIT_ARROW_RIGHT_OFFSET, textY);
        battleUiScratch->iconClutOffset = 0;
    }
    return packetCursor;
}

u8 *RenderBattleCastChoiceWindow(P_TAG *orderingTable, u8 *packetCursor, BattleCommandMenuState *menu) {
    const BattleCommand *castChoice;
    s32 transitionProgress;
    s32 choiceIndex;
    s32 textX;
    s32 textY;
    s32 windowX;
    s32 windowY;

    if (menu->castChoiceCount == 0) {
        return packetCursor;
    }

    transitionProgress = menu->listTransitionProgress;
    if (transitionProgress < 0) {
        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            menu->listTransitionProgress = 0;
            transitionProgress = 0;
        } else {
            transitionProgress = __builtin_abs(transitionProgress);
        }
    }

    if (transitionProgress == 0) {
        return packetCursor;
    }

    windowY = BATTLE_UI_DRAW_AREA_HEIGHT - menu->castWindowHeight;
    windowX = menu->castWindowX;
    if (transitionProgress < BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
        packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    }

    textX = windowX + BATTLE_COMMAND_TEXT_INSET_X;
    castChoice = menu->castChoices;
    textY = windowY + BATTLE_COMMAND_TEXT_INSET_Y;
    choiceIndex = 0;
    while (choiceIndex < menu->castChoiceCount) {
        choiceIndex++;
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY,
                                           getBattleCommandName(castChoice->commandId), BATTLE_COMMAND_TEXT_NORMAL);
        castChoice++;
        textY += BATTLE_COMMAND_ROW_HEIGHT;
    }

    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_COMMAND_BACKGROUND_OFFSET;
    battleUiScratch->workRect.rect.x = windowX;
    battleUiScratch->workRect.rect.y = windowY;
    battleUiScratch->workRect.rect.w = menu->castWindowWidth;
    battleUiScratch->workRect.rect.h = menu->castWindowHeight;

    packetCursor = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, transitionProgress, menu->castWindowId);
    return packetCursor;
}

u8 *RenderBattleCastCountTask(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    return RenderBattleCastChoiceWindow(orderingTable, packetCursor, &g_battleCommandMenuState);
}

u8 *RenderBattleCommandMenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    BattleCommandMenuState *menu;
    BattleCommand *command;
    s32 transitionProgress;
    s32 commandIndex;
    s32 rowY;
    s32 commandWidth;
    s32 limitBreakWidth;
    s32 showLimitBreak;
    s32 limitReadyFlag;
    s32 textX;

    menu = &g_battleCommandMenuState;
    transitionProgress = menu->transitionProgress;
    if (transitionProgress < BATTLE_COMMAND_MENU_RENDER_THRESHOLD) {
        return packetCursor;
    }

    battleUiScratch->workRect.rect.x = BATTLE_COMMAND_MENU_WINDOW_X;
    battleUiScratch->workRect.rect.y = BATTLE_COMMAND_MENU_WINDOW_Y;
    if (transitionProgress < BATTLE_COMMAND_MENU_TRANSITION_COMPLETE) {
        packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    }

    rowY = BATTLE_COMMAND_MENU_WINDOW_Y + BATTLE_COMMAND_TEXT_INSET_Y;
    textX = BATTLE_COMMAND_MENU_WINDOW_X + BATTLE_COMMAND_TEXT_INSET_X;
    commandIndex = 0;

    do {
        showLimitBreak = 0;
        command = &menu->abilityCommands[commandIndex];
        if (menu->limitBreakTransitionProgress != 0) {
            limitReadyFlag = command->flags & BATTLE_COMMAND_FLAG_LIMIT_BREAK_READY;
            showLimitBreak = limitReadyFlag != 0;
        }
        if (showLimitBreak) {
            commandWidth = (g_animCurveFadeIn[menu->limitBreakTransitionProgress] *
                            menu->commandMenuWidth) / BATTLE_COMMAND_LIMIT_SLIDE_SCALE;
            limitBreakWidth = menu->commandMenuWidth - commandWidth - BATTLE_COMMAND_LIMIT_CLIP_PADDING;
            packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
            if (limitBreakWidth > 0) {
                command = menu->limitBreakCommand;
                battleUiScratch->workRect.rect.x = textX + commandWidth;
                battleUiScratch->workRect.rect.y = rowY;
                packetCursor = RenderBattleCommandMenuEntry(orderingTable, packetCursor, command,
                                                            getBattleCommandName(command->commandId));
                battleUiScratch->workRect.rect.w = limitBreakWidth;
                battleUiScratch->workRect.rect.h = BATTLE_COMMAND_MENU_WINDOW_HEIGHT;
                packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &battleUiScratch->workRect);
            }
            if (commandWidth > 0) {
                command = &menu->abilityCommands[commandIndex];
                battleUiScratch->workRect.rect.x = textX;
                battleUiScratch->workRect.rect.y = rowY;
                packetCursor = RenderBattleCommandMenuEntry(orderingTable, packetCursor, command,
                                                            getBattleCommandName(command->commandId));
                battleUiScratch->workRect.rect.x = textX - BATTLE_COMMAND_LIMIT_CLIP_INSET;
                battleUiScratch->workRect.rect.y = rowY;
                battleUiScratch->workRect.rect.w = commandWidth;
                battleUiScratch->workRect.rect.h = BATTLE_COMMAND_MENU_WINDOW_HEIGHT;
                packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &battleUiScratch->workRect);
            }
        } else {
            battleUiScratch->workRect.rect.x = textX;
            battleUiScratch->workRect.rect.y = rowY;
            packetCursor = RenderBattleCommandMenuEntry(orderingTable, packetCursor, command,
                                                        getBattleCommandName(command->commandId));
        }
        commandIndex++;
        rowY += BATTLE_COMMAND_ROW_HEIGHT;
    } while (commandIndex < BATTLE_COMMAND_MENU_SLOT_COUNT);

    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_COMMAND_BACKGROUND_OFFSET;
    battleUiScratch->workRect.rect.x = BATTLE_COMMAND_MENU_WINDOW_X;
    battleUiScratch->workRect.rect.y = BATTLE_COMMAND_MENU_WINDOW_Y;
    battleUiScratch->workRect.rect.w = menu->commandMenuWidth;
    battleUiScratch->workRect.rect.h = BATTLE_COMMAND_MENU_WINDOW_HEIGHT;
    packetCursor = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, transitionProgress, BATTLE_COMMAND_MENU_WINDOW_ICON);

    if (menu->noticeTimer != 0) {
        packetCursor = RenderBattleSelectionNotice(orderingTable, packetCursor, menu->noticeWindowX, menu->noticeWindowWidth);
    }
    return packetCursor;
}

void ResetBattleCommandMenuState(void) {
    BattleCommandMenuState *menuState = &g_battleCommandMenuState;

    menuState->commandMenuWidth = BATTLE_COMMAND_MENU_INITIAL_WINDOW_WIDTH;
    menuState->menuInnerWidth = BATTLE_COMMAND_MENU_INITIAL_INNER_WIDTH;
    menuState->noticeWindowWidth = BATTLE_COMMAND_MENU_INITIAL_WINDOW_WIDTH;
    menuState->transitionProgress = 0;
    menuState->frameCounter = 0;
    menuState->selectedCommandIndex = 0;
    menuState->unk16 = 0;
    menuState->openDelayCounter = 0;
    menuState->limitBreakTransitionProgress = 0;
    menuState->noticeTimer = 0;
    menuState->noticeWindowX = 0;
    menuState->listTransitionProgress = 0;
    menuState->castChoiceCount = 0;
    menuState->partySlotIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
    menuState->previousPartySlotIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
    menuState->transitionProgress = 0;
    menuState->state = BATTLE_COMMAND_MENU_STATE_INIT;
}

void InitializeBattleCommandMenu(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandMenuState *menu = &g_battleCommandMenuState;

    ResetBattleCommandMenuState();
    updateCallback.withoutTask = UpdateBattleCommandMenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_MENU, updateCallback, RenderBattleCommandMenu, NULL);
    updateCallback.withTask = NULL;
    RegisterBattleUiTask(BATTLE_UI_TASK_CAST_CHOICES, updateCallback, RenderBattleCastCountTask, NULL);
    InitializeBattlePauseMenu();
    ClearBattleCommandSelections();
    g_battlePauseHelpText = NULL;
    battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
    menu->noticeTimer = 0;
    menu->noticeWindowWidth = getFirstLineWidth(getMenuString(BATTLE_SELECTION_NOTICE_STRING_ID));
    menu->noticeWindowX = (BATTLE_UI_DRAW_AREA_WIDTH - BATTLE_SELECTION_NOTICE_TEXT_INSET * 2 - menu->noticeWindowWidth) / 2;
    menu->noticeWindowWidth += BATTLE_SELECTION_NOTICE_TEXT_INSET * 2;
    UpdateBattleCommandMenu();
}

BattleUiTask *GetBattleUiTasks(void) {
    return g_battleUiTasks;
}

BattleUiTask *GetBattleUiTask(s32 taskIndex) {
    return &g_battleUiTasks[taskIndex];
}

void RegisterBattleUiTask(s32 taskIndex, union BattleUiTaskUpdate updateCallback,
                          BattleUiTaskRender renderCallback, BattleUiTaskPacketCallback packetCallback) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];
    task->status.state = BATTLE_UI_TASK_STATE_INACTIVE;
    task->status.nextState = BATTLE_UI_TASK_STATE_INACTIVE;
    task->status.stateChangePending = 0;
    task->updateCallback = updateCallback;
    task->renderCallback = renderCallback;
    task->packetCallback = packetCallback;
}

void ExpandBattleUiRedrawBounds(const RECT *rect) {
    BattleUiRedrawBounds *bounds = &g_battleUiRedrawBounds;
    u32 minX = bounds->packed.minXY;
    u32 maxX = bounds->packed.maxXY;
    u32 rectX = rect->x;
    u32 rectY = rect->y;
    u32 minY = minX >> BATTLE_UI_BOUND_Y_SHIFT;
    u32 maxY;

    minX &= BATTLE_UI_BOUND_COORDINATE_MASK;
    maxY = maxX >> BATTLE_UI_BOUND_Y_SHIFT;
    maxX &= BATTLE_UI_BOUND_COORDINATE_MASK;

    if (rectX < minX) {
        minX = rectX;
    }
    if (rectY < minY) {
        minY = rectY;
    }

    rectX += rect->w;
    rectY += rect->h;
    if (rectX > maxX) {
        maxX = rectX;
    }
    if (rectY > maxY) {
        maxY = rectY;
    }

    bounds->coordinates.minX = minX;
    bounds->coordinates.minY = minY;
    bounds->coordinates.maxX = maxX;
    bounds->coordinates.maxY = maxY;
}

s32 GetBattleUiTaskState(s32 taskIndex) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];
    return task->status.state;
}

void SetBattleUiTaskState(s32 taskIndex, s32 state) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];

    if (state > 0) {
        if (task->status.state == BATTLE_UI_TASK_STATE_REDRAW_ONCE) {
            task->status.stateAfterOneTimeRedraw = state;
        } else {
            task->status.state = state;
        }
        task->status.nextState = state;
        task->status.stateChangePending = 1;
    } else {
        task->status.state = BATTLE_UI_TASK_STATE_INACTIVE;
        task->status.nextState = BATTLE_UI_TASK_STATE_INACTIVE;
        task->status.stateChangePending = 1;
    }
}

void SetCurrentBattleUiTaskState(s32 taskIndex, s32 state) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];
    task->status.state = state;
}

void QueueBattleUiTaskDeactivation(s32 taskIndex) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];
    task->status.nextState = BATTLE_UI_TASK_STATE_INACTIVE;
    task->status.stateChangePending = 1;
}

void QueueBattleUiTaskState(s32 taskIndex, s32 nextState) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[taskIndex];
    task->status.nextState = nextState;
    task->status.stateChangePending = 1;
}

void NormalizeBattleUiTaskStates(s32 lastTaskIndex) {
    BattleUiTask *task = g_battleUiTasks;
    task = &task[lastTaskIndex];
    while (lastTaskIndex >= 0) {
        if (task->status.state != BATTLE_UI_TASK_STATE_REDRAW_ONCE) {
            task->status.stateAfterOneTimeRedraw = task->status.state;
        }
        if (task->status.state > 0) {
            task->status.state = BATTLE_UI_TASK_STATE_REDRAW_ONCE;
        } else {
            task->status.stateAfterOneTimeRedraw = BATTLE_UI_TASK_STATE_INACTIVE;
            task->status.state = BATTLE_UI_TASK_STATE_INACTIVE;
        }
        if (--lastTaskIndex >= 0) {
            task--;
        }
    }
}

typedef struct {
    u16 held;
    u16 repeated;
    u16 pressed;
    u16 heldSnapshot;
    u16 repeatedSnapshot;
    u16 pressedSnapshot;
} BattleUiStandardTaskInputBackup;

/* PS1 ABI: parameterless update callbacks ignore the task in a0. */
void RunBattleUiTaskUpdateCallbacks(void) {
    BattleUiTask *task = g_battleUiTasks;
    BattleUiRedrawBounds *bounds = &g_battleUiRedrawBounds;
    BattleUiStandardTaskInputBackup inputBackup;
    s32 taskIndex;
    s32 suppressStandardTaskInput;

    bounds->packed.minXY = (BATTLE_UI_DRAW_AREA_HEIGHT << BATTLE_UI_BOUND_Y_SHIFT) | BATTLE_UI_DRAW_AREA_WIDTH;
    suppressStandardTaskInput = battleUiScratch->flags.masks.ui & (BATTLE_UI_FLAG_SELECT_HIDE | BATTLE_UI_FLAG_HIDE_STANDARD_HUD);
    bounds->packed.maxXY = 0;
    if (suppressStandardTaskInput) {
        inputBackup.held = battleUiScratch->input.masks.held;
        inputBackup.repeated = battleUiScratch->input.masks.repeated;
        inputBackup.pressed = battleUiScratch->input.masks.pressed;
        inputBackup.heldSnapshot = battleUiScratch->input.masks.heldSnapshot;
        inputBackup.repeatedSnapshot = battleUiScratch->input.masks.repeatedSnapshot;
        inputBackup.pressedSnapshot = battleUiScratch->input.masks.pressedSnapshot;

        battleUiScratch->input.masks.held = 0;
        battleUiScratch->input.masks.repeated = 0;
        battleUiScratch->input.masks.pressed = 0;
        battleUiScratch->input.masks.heldSnapshot = 0;
        battleUiScratch->input.masks.repeatedSnapshot = 0;
        battleUiScratch->input.masks.pressedSnapshot = 0;
    }

    taskIndex = 0;
    do {
        if ((battleUiScratch->flags.masks.ui & (BATTLE_UI_FLAG_SELECT_HIDE | BATTLE_UI_FLAG_HIDE_STANDARD_HUD)) &&
            taskIndex == BATTLE_UI_TASK_SPECIAL_INPUT) {
            battleUiScratch->input.masks.held = inputBackup.held;
            battleUiScratch->input.masks.repeated = inputBackup.repeated;
            battleUiScratch->input.masks.pressed = inputBackup.pressed;
            battleUiScratch->input.masks.heldSnapshot = inputBackup.heldSnapshot;
            battleUiScratch->input.masks.repeatedSnapshot = inputBackup.repeatedSnapshot;
            battleUiScratch->input.masks.pressedSnapshot = inputBackup.pressedSnapshot;
        }

        if (task->updateCallback.withTask != NULL) {
            task->updateCallback.withTask(task);
        }
        taskIndex++;
        task++;
    } while (taskIndex < BATTLE_UI_TASK_COUNT);
}

s32 CheckBattleCursorRedrawOverlap(void) {
    BattleUiCursor *cursorRecord;
    u32 redrawMinX;
    u32 redrawMinY;
    u32 redrawMaxX;
    u32 redrawMaxY;
    u32 cursorExtentX;
    u32 cursorExtentY;
    s32 cursorX;
    s32 cursorY;
    s32 remainingCursors;
    s32 overlapsRedrawBounds;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        return 1;
    }

    overlapsRedrawBounds = 0;
    cursorRecord = ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->cursors;
    remainingCursors = BATTLE_UI_CURSOR_COUNT;

    redrawMinX = g_battleUiRedrawBounds.packed.minXY;
    redrawMaxX = g_battleUiRedrawBounds.packed.maxXY;

    redrawMinY = redrawMinX >> BATTLE_UI_BOUND_Y_SHIFT;
    redrawMinX &= BATTLE_UI_BOUND_COORDINATE_MASK;
    redrawMaxY = redrawMaxX >> BATTLE_UI_BOUND_Y_SHIFT;
    redrawMaxX &= BATTLE_UI_BOUND_COORDINATE_MASK;

    do {
        if (cursorRecord->layer == 0) {
            cursorX = cursorRecord->x;
            cursorExtentX = cursorRecord->packedDimensions;
            cursorY = cursorRecord->y;

            cursorExtentY = cursorExtentX >> BATTLE_UI_BOUND_Y_SHIFT;
            cursorExtentX &= BATTLE_UI_BOUND_COORDINATE_MASK;

            if ((BATTLE_UI_DRAW_AREA_WIDTH - cursorExtentX) < cursorX) {
                cursorX = BATTLE_UI_DRAW_AREA_WIDTH - cursorExtentX;
            }

            if ((BATTLE_UI_DRAW_AREA_HEIGHT - cursorExtentY) < cursorY) {
                cursorY = BATTLE_UI_DRAW_AREA_HEIGHT - cursorExtentY;
            }

            cursorExtentX += cursorX;

            if (cursorExtentX >= redrawMinX) {
                cursorExtentY += cursorY;

                if (cursorExtentY >= redrawMinY &&
                    cursorX <= redrawMaxX &&
                    cursorY <= redrawMaxY) {
                    overlapsRedrawBounds = 1;
                    break;
                }
            }
        }

        remainingCursors--;
        cursorRecord++;
    } while (remainingCursors > 0);

    return overlapsRedrawBounds;
}

s32 IsBattleUiSelectHideActive(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    return scratch->flags.masks.ui & BATTLE_UI_FLAG_SELECT_HIDE;
}

void SetBattleUiSelectHideActive(s32 enabled) {
    if (IsBattlePaused() == 0) {
        if (enabled != 0) {
            battleUiScratch->flags.masks.ui |= BATTLE_UI_FLAG_SELECT_HIDE;
        } else {
            battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_SELECT_HIDE;
        }
    }
}

u8 *RunBattleUiTaskRenderCallbacks(P_TAG *orderingTable, u8 *packetCursor) {
    BattleUiTask *task;
    s32 cursorOverlapsRedrawBounds;
    s32 taskIndex;
    s32 taskState;
    u16 flags;

    cursorOverlapsRedrawBounds = CheckBattleCursorRedrawOverlap();
    task = g_battleUiTasks;

    for (taskIndex = 0; taskIndex < BATTLE_UI_TASK_COUNT; taskIndex++, task++) {
        flags = battleUiScratch->flags.masks.ui;

        if ((flags & (BATTLE_UI_FLAG_SELECT_HIDE | BATTLE_UI_FLAG_HIDE_STANDARD_HUD)) &&
            (taskIndex < BATTLE_UI_TASK_SPECIAL_INPUT || taskIndex == BATTLE_UI_TASK_PARTY_HUD)) {
            continue;
        }
        if ((flags & BATTLE_UI_FLAG_HIDE_STANDARD_HUD) && taskIndex == BATTLE_UI_TASK_PARTY_HUD) {
            continue;
        }
        if (!(flags & BATTLE_UI_FLAG_TASKS_ENABLED) && taskIndex != BATTLE_UI_TASK_PAUSE_MENU) {
            continue;
        }

        taskState = task->status.state;

        if (task->status.stateChangePending && battleUiScratch->frame.fields.frameAdvanced) {
            taskState = task->status.nextState;
            task->status.stateChangePending = 0;
            task->status.stateAfterOneTimeRedraw = taskState;
        }

        if (taskState == BATTLE_UI_TASK_STATE_REDRAW_ALWAYS || taskState == BATTLE_UI_TASK_STATE_REDRAW_ONCE ||
            (taskState == BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND &&
             (cursorOverlapsRedrawBounds | (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME)))) {
            if (task->renderCallback != NULL) {
                packetCursor = task->renderCallback(orderingTable, packetCursor, task, taskState);
            }
            if (taskState == BATTLE_UI_TASK_STATE_REDRAW_ONCE) {
                taskState = task->status.stateAfterOneTimeRedraw;
            }
        }

        task->status.state = taskState;
    }

    if (cursorOverlapsRedrawBounds != 0) {
        battleUiScratch->flags.masks.ui |= BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME;
    } else {
        battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME;
    }

    return packetCursor;
}

u8 *RunBattleUiTaskPacketCallbacks(P_TAG *orderingTable, u8 *packetCursor) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    BattleUiTask *task = g_battleUiTasks;
    s32 remainingTasks;

    if (scratch->flags.masks.ui & BATTLE_UI_FLAG_TASKS_ENABLED) {
        remainingTasks = BATTLE_UI_TASK_COUNT;
        do {
            if (task->packetCallback != NULL) {
                packetCursor = task->packetCallback(orderingTable, packetCursor, task);
            }
            task++;
            remainingTasks--;
        } while (remainingTasks > 0);
    }

    return packetCursor;
}

void ResetBattleUiTasks(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleUiScratch *scratch;
    s32 taskIndex;

    for (taskIndex = BATTLE_UI_TASK_COUNT - 1; taskIndex >= 0; taskIndex--) {
        updateCallback.withTask = NULL;
        RegisterBattleUiTask(taskIndex, updateCallback, NULL, NULL);
    }

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    scratch->flags.masks.ui &= ~BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME;
}
