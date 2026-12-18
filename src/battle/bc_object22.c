#include "common.h"
#include "battle.h"
#include "kernel.h"
#include "numstr.h"
#include "ui/icon.h"
#include "input/button_remap.h"
#include "battle/bc_object4.h"
#include "battle/bc_object16.h"
#include "battle/bc_object17.h"
#include "battle/bc_object18.h"
#include "battle/bc_object21.h"
#include "btl_anim.h"
#include "psxsdk/libetc.h"
#include "ui/text.h"
#include "game.h"
#include "battle_results/number.h"
#include "battle/bc_object9.h"
#include "battle/bc_object20.h"
#include "btl_anim_packet.h"
#include "psxsdk/libapi.h"
#include "snd_sfx.h"
#include "gamestate.h"
#include "battle/bc_object22.h"

/**
 * @file
 * @brief GF Boost, Limit Break submenus, Selphie Slots and Irvine Shot displays.
 */

enum {
    BATTLE_GF_BOOST_MIN_INTERVAL_UNITS = 1,
    BATTLE_GF_BOOST_MAX_INTERVAL_UNITS = 3,
    BATTLE_GF_BOOST_INTERVAL_BUCKET_SIZE = BATTLE_UI_RANDOM_MODULUS / BATTLE_GF_BOOST_MAX_INTERVAL_UNITS
};

enum {
    BATTLE_GF_BOOST_FRAMES_PER_UNIT = 15,
    BATTLE_GF_BOOST_INPUT_HIDDEN = -1,
    BATTLE_GF_BOOST_INPUT_BLOCKED = 0,
    BATTLE_GF_BOOST_INPUT_ALLOWED = 1,
    BATTLE_GF_BOOST_INPUT_GRACE_UPDATES = 4,
    BATTLE_GF_BOOST_NO_INPUT_PERCENT = 0,
    BATTLE_GF_BOOST_INITIAL_PERCENT = 75,
    BATTLE_GF_BOOST_DEFAULT_PERCENT = 100,
    BATTLE_GF_BOOST_MAX_PERCENT = 250,
    BATTLE_GF_BOOST_DISPLAY_STEP = 3,
    BATTLE_GF_BOOST_DECIMAL_DIGITS = 5
};

enum {
    BATTLE_GF_BOOST_STATE_INIT = 0,
    BATTLE_GF_BOOST_STATE_PREPARE_DELAY,
    BATTLE_GF_BOOST_STATE_WAIT_DELAY,
    BATTLE_GF_BOOST_STATE_OPEN_WINDOW,
    BATTLE_GF_BOOST_STATE_ACTIVE,
    BATTLE_GF_BOOST_STATE_FINISH,
    BATTLE_GF_BOOST_STATE_CLEANUP
};

enum {
    GF_BOOST_BUTTON_INDEX = ICON_BUTTON_SQUARE - ICON_BUTTON_L2,
    GF_BOOST_DIGIT_COUNT = 3,
    GF_BOOST_DIGIT_SPACING = 8,
    GF_BOOST_FLASH_VISIBLE_BIT = 1,
    GF_BOOST_WARNING_FLASH_FRAMES = 6,
    GF_BOOST_END_FLASH_FRAMES = 8,
    GF_BOOST_DISPLAY_X = 248,
    GF_BOOST_DISPLAY_Y = 180,
    GF_BOOST_DIGITS_X_OFFSET = 24,
    GF_BOOST_DIGITS_Y_OFFSET = 8,
    GF_BOOST_BUTTON_X_OFFSET = 12,
    GF_BOOST_BUTTON_Y_OFFSET = 9,
    GF_BOOST_STRIP_OFFSET_X = 30,
    GF_BOOST_STRIP_WIDTH = 66
};

enum BattleLimitBreakMenuLayout {
    BATTLE_LIMIT_BREAK_MENU_SELECTION_COUNT = 1,
    BATTLE_LIMIT_BREAK_MENU_NAME_X = 10,
    BATTLE_LIMIT_BREAK_MENU_UNAVAILABLE_PALETTE = 1,
    BATTLE_LIMIT_BREAK_MENU_HEIGHT_BASE = 0x0C,
    BATTLE_LIMIT_BREAK_SHOT_MENU_WIDTH = 0x98,
    BATTLE_SHOT_AMMO_QUANTITY_RIGHT_EDGE = 0x8E
};

enum { BATTLE_SPECIAL_PAGE_NAVIGATION_X_OFFSET = 36 };

enum {
    BATTLE_LIMIT_BREAK_HORIZONTAL_PADDING = 20
};

enum {
    SELPHIE_SLOTS_CHOICE_HELP_OFFSET = 2,
    SELPHIE_SLOTS_FIRST_CHOICE_ENTRY_INDEX = 1,
    SELPHIE_SLOTS_CHOICE_ROW_SPACING = 13,
    SELPHIE_SLOTS_CHOICE_TEXT_X_OFFSET = 23,
    SELPHIE_SLOTS_CHOICE_TEXT_Y_OFFSET = 33
};

enum {
    SELPHIE_SLOTS_SPELL_X_OFFSET = 10,
    SELPHIE_SLOTS_SPELL_Y_OFFSET = 7,
    SELPHIE_SLOTS_CAST_COUNT_RIGHT_EDGE = 78,
    SELPHIE_SLOTS_CAST_LABEL_GAP = 1,
    SELPHIE_SLOTS_CLIP_INSET = 8,
    SELPHIE_SLOTS_CURVE_SHIFT = 6,
    SELPHIE_SLOTS_CURVE_SCALE = 1 << SELPHIE_SLOTS_CURVE_SHIFT
};

enum {
    SELPHIE_SLOTS_MENU_X = 32,
    SELPHIE_SLOTS_MENU_Y = 152,
    SELPHIE_SLOTS_MENU_WIDTH = 134,
    SELPHIE_SLOTS_MENU_HEIGHT = 64,
    SELPHIE_SLOTS_PAGE_COUNT = 1,
    SELPHIE_SLOTS_CHOICE_COUNT = 2
};

enum {
    SELPHIE_SLOTS_STATE_INIT = 0,
    SELPHIE_SLOTS_CURSOR_SLOT = 4
};

enum {
    IRVINE_SHOT_STATE_INITIALIZE = 0,
    IRVINE_SHOT_STATE_WAIT_START = 1,
    IRVINE_SHOT_STATE_START_TARGET_SELECTION = 2,
    IRVINE_SHOT_STATE_UPDATE_TARGET_SELECTION = 3,
    IRVINE_SHOT_STATE_ADVANCE_TO_FIRE_INPUT = 4,
    IRVINE_SHOT_STATE_WAIT_FIRE_INPUT = 5,
    IRVINE_SHOT_STATE_REARM = 6,
    IRVINE_SHOT_STATE_WAIT_REARM = 7,
    IRVINE_SHOT_STATE_CLOSE = 8,
    IRVINE_SHOT_STATE_WAIT_CLOSE = 9,
    IRVINE_SHOT_STATE_FINALIZE = 10,
    IRVINE_SHOT_STATE_FINISH_DELAY = 11
};

enum {
    IRVINE_SHOT_INPUT_FIRE = PADR1,
    IRVINE_SHOT_INPUT_CANCEL = PADRup
};

enum {
    IRVINE_SHOT_TIMER_POLL_WINDOW = 4,
    IRVINE_SHOT_TIMER_UNIT_SCALE = 4,
    IRVINE_SHOT_NON_PARTY_TARGET_MASK = 0xF8,
    IRVINE_SHOT_TIMER_STOPPED = -1,
    IRVINE_SHOT_FINISH_DELAY_POLLS = 0x19,
    IRVINE_SHOT_FINISH_COUNTER_END = 0x30
};

enum {
    IRVINE_SHOT_TARGET_CONTEXT = 1,
    IRVINE_SHOT_FIRE_SOUND = 2,
    IRVINE_SHOT_CANCEL_SOUND = 3
};

enum {
    IRVINE_SHOT_LABEL_X = 0xFC,
    IRVINE_SHOT_AMMO_LABEL_Y = 0xB0,
    IRVINE_SHOT_AMMO_HUNDREDS_X = 0x11A,
    IRVINE_SHOT_AMMO_TENS_X = 0x122,
    IRVINE_SHOT_AMMO_UNITS_X = 0x12A,
    IRVINE_SHOT_AMMO_DIGIT_Y = 0xB7,
    IRVINE_SHOT_PANEL_SOURCE_X = 0x26,
    IRVINE_SHOT_PANEL_WIDTH = 0x3A,
    IRVINE_SHOT_DIGIT_BUFFER_SIZE = 16,
    IRVINE_SHOT_FIRST_VISIBLE_DIGIT = 2,
    IRVINE_SHOT_LEADING_ZERO_COUNT = 2,
    IRVINE_SHOT_TIME_GAUGE_X = 0x101,
    IRVINE_SHOT_TIME_GAUGE_Y = 0xCF,
    IRVINE_SHOT_TIME_GAUGE_HEIGHT = 3,
    IRVINE_SHOT_TIME_GAUGE_WIDTH = 48,
    IRVINE_SHOT_TIME_FRAME_Y = 0xCE,
    IRVINE_SHOT_TIME_LABEL_Y = 0xC8,
    IRVINE_SHOT_TIME_GAUGE_COLOR_START = 0x38FF0000,
    IRVINE_SHOT_TIME_GAUGE_COLOR_END = 0x38FFF2F1
};

typedef struct {
    u16 boostPercent;
    u16 displayedBoostPercent;
    s16 remainingBoostFrames;
    s16 inputWindowTransitionFramesRemaining;
    u8 boostEnabled;
    s8 inputWindowState;
    u8 flashUpdateCounter;
    u8 state;
    u8 boostButtonHeld;
    s8 inputGraceUpdatesRemaining;
    u8 boostDigitIcons[GF_BOOST_DIGIT_COUNT + 1];
} BattleGfBoostState;

extern BattleGfBoostState g_battleGfBoostState;

void UpdateSelphieSlotsSubmenu(void);

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

s32 RollBattleGfBoostIntervalUnits(void) {
    s32 intervalUnits = NextBattleUiRandom() / BATTLE_GF_BOOST_INTERVAL_BUCKET_SIZE;
    s32 clampedUnits;

    intervalUnits %= BATTLE_GF_BOOST_MAX_INTERVAL_UNITS;
    intervalUnits += BATTLE_GF_BOOST_MIN_INTERVAL_UNITS;
    if (intervalUnits < BATTLE_GF_BOOST_MIN_INTERVAL_UNITS) {
        clampedUnits = BATTLE_GF_BOOST_MIN_INTERVAL_UNITS;
    } else if (intervalUnits <= BATTLE_GF_BOOST_MAX_INTERVAL_UNITS) {
        clampedUnits = intervalUnits;
    } else {
        clampedUnits = BATTLE_GF_BOOST_MAX_INTERVAL_UNITS;
    }
    return clampedUnits;
}

void UpdateBattleGfBoost(BattleUiTask *task) {
    union BattleUiTaskUpdate updateCallback;
    BattleGfBoostState *boost;
    u8 numberBuffer[BATTLE_GF_BOOST_DECIMAL_DIGITS + 1];
    u8 *boostStateField;
    s32 frameAdvanced;
    s32 pressedButtons;
    s32 heldButtons;
    s32 currentState;
    s32 intervalUnits;
    s32 nextInputWindowState;

    boost = &g_battleGfBoostState;

    boost->flashUpdateCounter++;

    frameAdvanced = battleUiScratch->frame.fields.frameAdvanced;

    pressedButtons = GetBattleNewlyPressedButtons(BATTLE_CONTROLLER_INDEX);
    heldButtons = GetBattleHeldButtons(BATTLE_CONTROLLER_INDEX);

    if ((battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_SELECT_HIDE) == 0) {
        heldButtons = 0;
        pressedButtons = 0;
    }

    boost->inputGraceUpdatesRemaining--;

    if (boost->inputGraceUpdatesRemaining < 0) {
        boost->inputGraceUpdatesRemaining = 0;
    }

    boostStateField = &boost->state;
    currentState = *boostStateField;

dispatch:
    switch (currentState & 0xFF) {
    case BATTLE_GF_BOOST_STATE_INIT:
        *boostStateField = BATTLE_GF_BOOST_STATE_PREPARE_DELAY;

    case BATTLE_GF_BOOST_STATE_PREPARE_DELAY:
        *boostStateField = BATTLE_GF_BOOST_STATE_WAIT_DELAY;

    case BATTLE_GF_BOOST_STATE_WAIT_DELAY:
        if (frameAdvanced == 0) {
            break;
        }

        boost->inputWindowTransitionFramesRemaining--;

        if (boost->inputWindowTransitionFramesRemaining <= 0) {
            *boostStateField = BATTLE_GF_BOOST_STATE_OPEN_WINDOW;
        }

        boost->inputGraceUpdatesRemaining = BATTLE_GF_BOOST_INPUT_GRACE_UPDATES;
        break;

    case BATTLE_GF_BOOST_STATE_OPEN_WINDOW:
        intervalUnits = RollBattleGfBoostIntervalUnits();
        intervalUnits += RollBattleGfBoostIntervalUnits();

        boost->inputWindowTransitionFramesRemaining = intervalUnits * BATTLE_GF_BOOST_FRAMES_PER_UNIT;
        boost->inputWindowState = BATTLE_GF_BOOST_INPUT_ALLOWED;
        *boostStateField = BATTLE_GF_BOOST_STATE_ACTIVE;
        break;

    case BATTLE_GF_BOOST_STATE_ACTIVE:
        if (frameAdvanced != 0) {
            boost->inputGraceUpdatesRemaining = BATTLE_GF_BOOST_INPUT_GRACE_UPDATES;
            boost->remainingBoostFrames--;
            boost->inputWindowTransitionFramesRemaining--;
        }

        if (boost->remainingBoostFrames <= 0) {
            boost->inputWindowState = BATTLE_GF_BOOST_INPUT_BLOCKED;
            currentState = BATTLE_GF_BOOST_STATE_FINISH;
            goto dispatch;
        }

        if (boost->boostEnabled == 0) {
            break;
        }

        if (boost->inputGraceUpdatesRemaining == 0) {
            break;
        }

        if ((heldButtons & PADRleft) != 0) {
            boost->boostButtonHeld = 1;
        } else {
            boost->boostButtonHeld = 0;
        }

        if ((pressedButtons & PADRleft) != 0) {
            if (boost->boostPercent == BATTLE_GF_BOOST_NO_INPUT_PERCENT) {
                boost->boostPercent = BATTLE_GF_BOOST_INITIAL_PERCENT;
            }

            if (boost->inputWindowState != BATTLE_GF_BOOST_INPUT_BLOCKED) {
                boost->boostPercent++;

                if (boost->boostPercent >= BATTLE_GF_BOOST_MAX_PERCENT + 1) {
                    boost->boostPercent = BATTLE_GF_BOOST_MAX_PERCENT;
                }

                boost->displayedBoostPercent = boost->boostPercent;
            } else {
                boost->boostPercent = BATTLE_GF_BOOST_INITIAL_PERCENT;
            }
        }

        if (boost->inputWindowTransitionFramesRemaining > 0) {
            break;
        }

        nextInputWindowState = (boost->inputWindowState == BATTLE_GF_BOOST_INPUT_BLOCKED);
        boost->inputWindowState = nextInputWindowState;

        if (nextInputWindowState == BATTLE_GF_BOOST_INPUT_ALLOWED) {
            intervalUnits = RollBattleGfBoostIntervalUnits();
            intervalUnits += RollBattleGfBoostIntervalUnits();
            boost->inputWindowTransitionFramesRemaining = intervalUnits * BATTLE_GF_BOOST_FRAMES_PER_UNIT;
        } else {
            intervalUnits = RollBattleGfBoostIntervalUnits();
            boost->inputWindowTransitionFramesRemaining = intervalUnits * BATTLE_GF_BOOST_FRAMES_PER_UNIT;
        }
        break;

    case BATTLE_GF_BOOST_STATE_FINISH: {
        u16 finalBoostPercent;

        finalBoostPercent = boost->boostPercent;
        boost->inputWindowState = BATTLE_GF_BOOST_INPUT_BLOCKED;
        boost->boostEnabled = 0;

        if (finalBoostPercent == BATTLE_GF_BOOST_NO_INPUT_PERCENT) {
            finalBoostPercent = BATTLE_GF_BOOST_DEFAULT_PERCENT;
        }

        FinalizeBattleGfSummonResults(finalBoostPercent);

        *boostStateField = BATTLE_GF_BOOST_STATE_CLEANUP;
        break;
    }

    case BATTLE_GF_BOOST_STATE_CLEANUP:
        updateCallback.withTask = NULL;
        RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, NULL, NULL);
        break;
    }

    if (boost->boostPercent < boost->displayedBoostPercent) {
        boost->displayedBoostPercent -= BATTLE_GF_BOOST_DISPLAY_STEP;

        if (boost->displayedBoostPercent < boost->boostPercent) {
            boost->displayedBoostPercent = boost->boostPercent;
        }
    }

    intToDecStringShort(boost->displayedBoostPercent, numberBuffer, ICON_THIN_DIGIT_0);
    copyString(boost->boostDigitIcons, &numberBuffer[BATTLE_GF_BOOST_DECIMAL_DIGITS - GF_BOOST_DIGIT_COUNT]);
    replaceLeadingZeros(boost->boostDigitIcons, GF_BOOST_DIGIT_COUNT - 1, ICON_THIN_DIGIT_0, ICON_BLANK);
}

u8 *RenderBattleGfBoost(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    BattleGfBoostState *boostState;
    u8 *digitCursor;
    s32 iconX;
    s32 iconY;
    s32 handIcon;
    s32 iconIndex;

    if ((battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_SELECT_HIDE) == 0) {
        return packetCursor;
    }

    boostState = &g_battleGfBoostState;

    if (boostState->boostEnabled == 0) {
        return packetCursor;
    }

    if (boostState->inputWindowState <= BATTLE_GF_BOOST_INPUT_HIDDEN) {
        return packetCursor;
    }

    iconX = GF_BOOST_DISPLAY_X;
    iconY = GF_BOOST_DISPLAY_Y;

    battleUiScratch->iconClutOffset = 0;

    if (boostState->inputWindowState != BATTLE_GF_BOOST_INPUT_BLOCKED) {
        if (boostState->inputWindowTransitionFramesRemaining < GF_BOOST_WARNING_FLASH_FRAMES) {
            if ((boostState->flashUpdateCounter & GF_BOOST_FLASH_VISIBLE_BIT) != 0) {
                battleUiScratch->iconId = ICON_RED_CROSS;
                packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);
            }
        }

        if (boostState->boostButtonHeld != 0) {
            handIcon = ICON_CHOICE_CURSOR_DOWN;
        } else {
            handIcon = ICON_CHOICE_CURSOR_DOWN_2;
        }
    } else {
        battleUiScratch->iconId = ICON_RED_CROSS;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, GF_BOOST_DISPLAY_X, GF_BOOST_DISPLAY_Y);
        handIcon = ICON_CHOICE_CURSOR_DOWN_2;
    }

    if (boostState->remainingBoostFrames >= GF_BOOST_END_FLASH_FRAMES ||
        (boostState->flashUpdateCounter & GF_BOOST_FLASH_VISIBLE_BIT) != 0) {
        battleUiScratch->iconId = handIcon;

        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);

        iconIndex = reverseButtonRemap(GF_BOOST_BUTTON_INDEX);
        battleUiScratch->iconId = iconIndex + ICON_BUTTON_L2;

        packetCursor = RenderBattleUiIcon(
            orderingTable, packetCursor,
            iconX + GF_BOOST_BUTTON_X_OFFSET,
            iconY + GF_BOOST_BUTTON_Y_OFFSET
        );
    }

    iconX += GF_BOOST_DIGITS_X_OFFSET;
    iconY += GF_BOOST_DIGITS_Y_OFFSET;

    if (boostState->displayedBoostPercent != BATTLE_GF_BOOST_NO_INPUT_PERCENT) {
        digitCursor = boostState->boostDigitIcons;
        iconIndex = 0;

        do {
            s32 digitIcon = *digitCursor++;

            if (digitIcon != ICON_BLANK) {
                battleUiScratch->iconId = digitIcon;
                packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);
            }

            iconIndex++;
            iconX += GF_BOOST_DIGIT_SPACING;
        } while (iconIndex < GF_BOOST_DIGIT_COUNT);
    }

    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    packetCursor = RestoreBattlePartyHudRowStrips(orderingTable, packetCursor, GF_BOOST_STRIP_OFFSET_X, GF_BOOST_STRIP_WIDTH);

    return packetCursor;
}

void StartBattleGfBoost(s32 boostEnabled, s32 abilityId) {
    union BattleUiTaskUpdate updateCallback;
    JunctionableGfEntry *gf = g_kernel.junctionableGfs;
    BattleGfBoostState *boost;

    abilityId -= BATTLE_GF_ID_BASE;
    gf = &gf[abilityId];
    boost = &g_battleGfBoostState;

    boost->remainingBoostFrames = gf->boostDurationUnits * BATTLE_GF_BOOST_FRAMES_PER_UNIT;
    boost->inputWindowTransitionFramesRemaining = gf->boostStartDelayUnits * BATTLE_GF_BOOST_FRAMES_PER_UNIT;
    boost->boostEnabled = boostEnabled;
    boost->boostPercent = BATTLE_GF_BOOST_NO_INPUT_PERCENT;
    boost->displayedBoostPercent = BATTLE_GF_BOOST_NO_INPUT_PERCENT;
    boost->inputWindowState = BATTLE_GF_BOOST_INPUT_HIDDEN;
    boost->state = BATTLE_GF_BOOST_STATE_INIT;
    boost->inputGraceUpdatesRemaining = 0;
    updateCallback.withTask = UpdateBattleGfBoost;
    RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, RenderBattleGfBoost, NULL);
    SetBattleUiTaskState(BATTLE_UI_TASK_SPECIAL_INPUT, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
}

u8 *RenderBattleLimitBreakEntryName(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context,
                                     s32 entryIndex) {
    BattleCommandSubmenu *submenu = context.standard;
    BattleCommandArgument *entry;
    s32 textX;
    s32 textY;
    u8 *entryName;
    s32 paletteIndex;

    textY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    textX = battleUiScratch->workRect.rect.x + BATTLE_LIMIT_BREAK_MENU_NAME_X;
    textY += (entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;
    entry = submenu->getEntries(submenu->partySlotIndex);
    entry = &entry[entryIndex];
    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;

    if (entry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_LIMIT_BREAK_MENU_UNAVAILABLE_PALETTE;
    }
    if (entry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY) {
        return packetCursor;
    }

    entryName = submenu->getEntryName(entry->id);
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, entryName, paletteIndex);
    return packetCursor;
}

u8 *RenderBattleShotAmmoEntry(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context,
                              s32 entryIndex) {
    BattleCommandSubmenu *submenu = context.standard;
    BattleCommandArgument *ammoEntry;
    s32 windowX;
    s32 textX;
    s32 textY;
    s32 paletteIndex;
    u8 *ammoName;
    u32 quantityPosition;

    windowX = battleUiScratch->workRect.rect.x;
    textX = windowX + BATTLE_LIMIT_BREAK_MENU_NAME_X;
    textY = battleUiScratch->workRect.rect.y + BATTLE_SUBMENU_TEXT_INSET_Y;
    textY += (entryIndex % BATTLE_SUBMENU_ROWS_PER_PAGE) * BATTLE_SUBMENU_ROW_HEIGHT;
    ammoEntry = submenu->getEntries(submenu->partySlotIndex);
    ammoEntry = &ammoEntry[entryIndex];
    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;

    if (ammoEntry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_UNAVAILABLE) {
        paletteIndex = BATTLE_LIMIT_BREAK_MENU_UNAVAILABLE_PALETTE;
    }
    if (ammoEntry->flags & BATTLE_COMMAND_ARGUMENT_FLAG_EMPTY) {
        return packetCursor;
    }

    ammoName = submenu->getEntryName(ammoEntry->id);
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, ammoName, paletteIndex);
    textX = windowX + BATTLE_SHOT_AMMO_QUANTITY_RIGHT_EDGE;
    quantityPosition = ((u32)textY << 16) | (u16)textX;
    packetCursor = drawNumber(orderingTable, (SPRT *)packetCursor, quantityPosition,
                              ammoEntry->count, BATTLE_SUBMENU_NUMBER_SPRITE_COLOR, paletteIndex);
    return packetCursor;
}

u8 *RenderBattleLimitBreakSubmenuIcons(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context) {
    s32 x = battleUiScratch->workRect.rect.x;
    s32 y = battleUiScratch->workRect.rect.y;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_SPECIAL;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, x, y);
    return RenderBattlePageNavigationIndicators(orderingTable, packetCursor, BATTLE_SPECIAL_PAGE_NAVIGATION_X_OFFSET);
}

u8 *RenderBattleLimitBreakSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    union BattleSubmenuRenderContext renderContext;
    BattleCommandSubmenu *submenu = &g_battleCommandSubmenuState.standard;
    BattleSubmenuRowRenderer renderEntry;
    s32 windowProgress;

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
    battleUiScratch->workRect.rect.h = submenu->windowHeight;
    windowProgress = submenu->windowProgress;
    battleUiScratch->submenuWindowProgress = windowProgress >= 0 ? windowProgress : -windowProgress;
    battleUiScratch->submenuPageTransition = submenu->pageTransition;
    battleUiScratch->submenuPageCount = submenu->pageCount;
    battleUiScratch->submenuVisibleRowCount = submenu->visibleRowCount;

    if (submenu->noticeTimer != 0) {
        packetCursor = RenderBattleSelectionNotice(orderingTable, packetCursor, g_battleCommandMenuState.noticeWindowX,
                                                   g_battleCommandMenuState.noticeWindowWidth);
    }

    if (submenu->limitBreakListMode < BATTLE_LIMIT_BREAK_LIST_MODE_SHOT) {
        renderEntry = RenderBattleLimitBreakEntryName;
    } else {
        renderEntry = RenderBattleShotAmmoEntry;
    }

    renderContext.standard = submenu;
    packetCursor = RenderBattleSubmenuPageTransition(orderingTable, packetCursor, renderContext, renderEntry, RenderBattleLimitBreakSubmenuIcons);
    return packetCursor;
}

BattleCommandArgument *GetBattleLimitBreakEntries(s32 partySlotIndex) {
    return g_battleChars.chars[partySlotIndex].limitBreakArgs;
}

u32 MeasureBattleLimitBreakSubmenuWidth(const BattleCommandSubmenu *submenu, s32 partySlotIndex, s32 entryCount) {
    BattleCommandArgument *entry = g_battleChars.chars[partySlotIndex].limitBreakArgs;
    s32 entryIndex = 0;
    u32 widestName = 0;
    BattleCommandMenuState *commandMenu = &g_battleCommandMenuState;

    for (; entryIndex < entryCount; entryIndex++, entry++) {
        u32 nameWidth = getFirstLineWidth(submenu->getEntryName(entry->id));

        if (widestName < nameWidth) {
            widestName = nameWidth;
        }
    }
    if (widestName < commandMenu->commandMenuWidth) {
        widestName = commandMenu->commandMenuWidth;
    }
    widestName += BATTLE_LIMIT_BREAK_HORIZONTAL_PADDING;
    return ((widestName + 1) >> 1) << 1;
}

void UpdateBattleLimitBreakSubmenu(void) {
    UpdateBattleCommandSubmenu();
}

void InitializeBattleLimitBreakSubmenu(
    BattleLimitBreakListMode limitBreakListMode,
    s32 partySlotIndex,
    s32 commandId,
    s32 submenuMode,
    s32 entryCount,
    BattleSubmenuEntryProvider getEntries) {
    union BattleUiTaskUpdate updateCallback;
    BattleCommandSubmenu *menu = &g_battleCommandSubmenuState.standard;
    s32 visibleEntryCount;

    InitializeBattleCommandSubmenuSelection(partySlotIndex, submenuMode, commandId, entryCount,
                   BATTLE_LIMIT_BREAK_MENU_SELECTION_COUNT, getEntries);

    menu->limitBreakListMode = limitBreakListMode;

    if (limitBreakListMode == BATTLE_LIMIT_BREAK_LIST_MODE_TEMPORARY) {
        menu->getEntryName = getTempLimitBreakName;
        menu->getEntryDescription = getTempLimitBreakDesc;
        menu->windowWidth = MeasureBattleLimitBreakSubmenuWidth(menu, partySlotIndex, entryCount);
    } else if (limitBreakListMode == BATTLE_LIMIT_BREAK_LIST_MODE_BLUE_MAGIC) {
        menu->getEntryName = getBlueMagicName;
        menu->getEntryDescription = getBlueMagicDesc;
        menu->windowWidth = MeasureBattleLimitBreakSubmenuWidth(menu, partySlotIndex, entryCount);
    } else if (limitBreakListMode == BATTLE_LIMIT_BREAK_LIST_MODE_COMBINE) {
        menu->getEntryName = getRinoaLimitBreak1Name;
        menu->getEntryDescription = GetBattleCombineEntryDescription;
        menu->windowWidth = MeasureBattleLimitBreakSubmenuWidth(menu, partySlotIndex, entryCount);
    } else {
        menu->getEntryName = getItemName;
        menu->getEntryDescription = getItemDesc;
        menu->windowWidth = BATTLE_LIMIT_BREAK_SHOT_MENU_WIDTH;
    }

    visibleEntryCount = entryCount;

    if (visibleEntryCount >= BATTLE_SUBMENU_ROWS_PER_PAGE + 1) {
        visibleEntryCount = BATTLE_SUBMENU_ROWS_PER_PAGE;
    }

    menu->windowHeight = visibleEntryCount * BATTLE_SUBMENU_ROW_HEIGHT +
                         BATTLE_LIMIT_BREAK_MENU_HEIGHT_BASE;

    updateCallback.withoutTask = UpdateBattleLimitBreakSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback,
                         RenderBattleLimitBreakSubmenu, RenderBattleUnselectedTargetMarkers);

    menu->cursorBaseX = BATTLE_SUBMENU_RECT_X;
    menu->cursorBaseY = BATTLE_SUBMENU_RECT_Y;

    UpdateBattleLimitBreakSubmenu();
}

void OpenBattleTemporaryLimitBreakSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                                          s32 entryCount, BattleSubmenuEntryProvider getEntries) {
    InitializeBattleLimitBreakSubmenu(BATTLE_LIMIT_BREAK_LIST_MODE_TEMPORARY, partySlotIndex, commandId,
                                      submenuMode, entryCount, getEntries);
}

void OpenBattleBlueMagicSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                                s32 entryCount, BattleSubmenuEntryProvider getEntries) {
    InitializeBattleLimitBreakSubmenu(BATTLE_LIMIT_BREAK_LIST_MODE_BLUE_MAGIC, partySlotIndex, commandId,
                                      submenuMode, entryCount, getEntries);
}

void OpenBattleCombineSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                              s32 entryCount, BattleSubmenuEntryProvider getEntries) {
    InitializeBattleLimitBreakSubmenu(BATTLE_LIMIT_BREAK_LIST_MODE_COMBINE, partySlotIndex, commandId,
                                      submenuMode, entryCount, getEntries);
}

void OpenBattleShotSubmenu(s32 partySlotIndex, s32 commandId, s32 submenuMode,
                           s32 entryCount, BattleSubmenuEntryProvider getEntries) {
    InitializeBattleLimitBreakSubmenu(BATTLE_LIMIT_BREAK_LIST_MODE_SHOT, partySlotIndex, commandId,
                                      submenuMode, entryCount, getEntries);
}

u8 *GetSelphieSlotsChoiceHelpText(s32 choiceTextId) {
    return getMenuString(choiceTextId + SELPHIE_SLOTS_CHOICE_HELP_OFFSET);
}

u8 *GetSelphieSlotsMenuText(s32 stringId) {
    return getMenuString(stringId);
}

u8 *RenderSelphieSlotsChoiceText(P_TAG *orderingTable, u8 *packetCursor,
                                 union BattleSubmenuRenderContext context, s32 choiceIndex) {
    const BattleSelphieSlotsSubmenu *slotsMenu = context.slots;
    const BattleCommandArgument *slotEntries;
    s32 textX;
    s32 textY;
    u8 *choiceText;
    s32 choiceRowOffsetY;

    choiceRowOffsetY = choiceIndex * SELPHIE_SLOTS_CHOICE_ROW_SPACING;
    textY = battleUiScratch->workRect.rect.y;
    slotEntries = slotsMenu->limitBreakArgs;
    KEEP_ALIVE(packetCursor);
    textX = battleUiScratch->workRect.rect.x;

    textY += SELPHIE_SLOTS_CHOICE_TEXT_Y_OFFSET;
    textY += choiceRowOffsetY;
    textX += SELPHIE_SLOTS_CHOICE_TEXT_X_OFFSET;
    slotEntries = &slotEntries[choiceIndex];
    choiceText = GetSelphieSlotsMenuText(slotEntries[SELPHIE_SLOTS_FIRST_CHOICE_ENTRY_INDEX].id);

    return DrawBattleGlyphText(orderingTable, packetCursor, textX, textY, choiceText, BATTLE_COMMAND_TEXT_NORMAL);
}

typedef struct {
    union BattleUiDrawArea clipArea;
    s32 textY;
} SelphieSlotsSpellDrawWorkspace;

u8 *RenderSelphieSlotsSpellDisplay(P_TAG *orderingTable, u8 *packetCursor, const BattleSelphieSlotsSubmenu *slotsMenu) {
    u32 packedSlideProgress;
    s32 slideOffset;
    s32 roundedSlideProgress;
    s32 textY;
    s32 baseX;
    s32 renderY;
    s32 slidingRowOriginX;
    s32 textX;
    s32 outgoingCountRightInset;
    s32 paletteIndex;
    u32 countPosition;
    u8 *displayText;
    SelphieSlotsSpellDrawWorkspace workspace;

    paletteIndex = BATTLE_COMMAND_TEXT_NORMAL;
    packedSlideProgress = (u32)(u16)slotsMenu->spellRowSlideProgress << 16;
    slideOffset = (s32)packedSlideProgress >> 16;
    roundedSlideProgress = slideOffset;
    textY = battleUiScratch->workRect.rect.y;
    textY += SELPHIE_SLOTS_SPELL_Y_OFFSET;
    baseX = battleUiScratch->workRect.rect.x + SELPHIE_SLOTS_SPELL_X_OFFSET;
    workspace.textY = textY;

    if (slideOffset < 0) {
        roundedSlideProgress = slideOffset + SELPHIE_SLOTS_CURVE_SCALE - 1;
    }

    slideOffset = g_animCurveFadeOut[roundedSlideProgress >> SELPHIE_SLOTS_CURVE_SHIFT];
    slideOffset = (battleUiScratch->workRect.rect.w * slideOffset) / SELPHIE_SLOTS_CURVE_SCALE;

    if (packedSlideProgress != 0) {
        packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);

        slidingRowOriginX = baseX + slideOffset;
        renderY = workspace.textY;
        textX = slidingRowOriginX - battleUiScratch->workRect.rect.w;
        displayText = getMagicNamePtr(slotsMenu->outgoingSpellId);
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, renderY, displayText, paletteIndex);
        outgoingCountRightInset = battleUiScratch->workRect.rect.w - SELPHIE_SLOTS_CAST_COUNT_RIGHT_EDGE;
        textX = slidingRowOriginX - outgoingCountRightInset;
        countPosition = ((u32)renderY << 16) | (u16)textX;
        packetCursor = drawNumber(orderingTable, (SPRT *)packetCursor, countPosition, slotsMenu->outgoingSpellCastCount,
                                  BATTLE_SUBMENU_NUMBER_SPRITE_COLOR, paletteIndex);
        displayText = GetSelphieSlotsMenuText(slotsMenu->limitBreakArgs[0].id);
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX + SELPHIE_SLOTS_CAST_LABEL_GAP,
                                           renderY, displayText, paletteIndex);
    }

    renderY = workspace.textY;
    displayText = getMagicNamePtr(slotsMenu->displayedSpellId);
    textX = baseX + slideOffset;
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX, renderY, displayText, paletteIndex);
    textX += SELPHIE_SLOTS_CAST_COUNT_RIGHT_EDGE;
    countPosition = ((u32)renderY << 16) | (u16)textX;
    packetCursor = drawNumber(orderingTable, (SPRT *)packetCursor, countPosition, slotsMenu->displayedSpellCastCount,
                              BATTLE_SUBMENU_NUMBER_SPRITE_COLOR, paletteIndex);
    displayText = GetSelphieSlotsMenuText(slotsMenu->limitBreakArgs[0].id);
    packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX + SELPHIE_SLOTS_CAST_LABEL_GAP,
                                       renderY, displayText, paletteIndex);

    if (slotsMenu->spellRowSlideProgress != 0) {
        workspace.clipArea.rect.x = battleUiScratch->workRect.rect.x + SELPHIE_SLOTS_CLIP_INSET;
        workspace.clipArea.rect.y = battleUiScratch->workRect.rect.y;
        workspace.clipArea.rect.w = battleUiScratch->workRect.rect.w - 2 * SELPHIE_SLOTS_CLIP_INSET;
        workspace.clipArea.rect.h = battleUiScratch->workRect.rect.h;
        packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &workspace.clipArea);
    }

    return packetCursor;
}

u8 *RenderSelphieSlotsSpecialIconAndSpellInfo(P_TAG *orderingTable, u8 *packetCursor,
                                              union BattleSubmenuRenderContext context) {
    BattleSelphieSlotsSubmenu *slotsMenu = context.slots;
    s32 panelX;
    s32 panelY;

    panelX = battleUiScratch->workRect.rect.x;
    panelY = battleUiScratch->workRect.rect.y;
    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    packetCursor = RenderSelphieSlotsSpellDisplay(orderingTable, packetCursor, slotsMenu);
    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_SPECIAL;
    return RenderBattleUiIcon(orderingTable, packetCursor, panelX, panelY);
}

u8 *RenderSelphieSlotsSubmenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    union BattleSubmenuRenderContext renderContext;
    BattleSelphieSlotsSubmenu *slotsMenu;
    BattleSubmenuRowRenderer renderChoice;
    BattleSubmenuHeaderRenderer renderPanel;
    s32 windowProgress;
    u8 *nextPacket;

    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    slotsMenu = &g_battleCommandSubmenuState.slots;

    if (battleUiScratch->frame.fields.frameAdvanced && slotsMenu->windowProgress < 0) {
        slotsMenu->windowProgress = 0;
    }

    if (slotsMenu->windowProgress != 0) {
        battleUiScratch->workRect.rect.x = SELPHIE_SLOTS_MENU_X;
        battleUiScratch->workRect.rect.y = SELPHIE_SLOTS_MENU_Y;
        battleUiScratch->workRect.rect.w = SELPHIE_SLOTS_MENU_WIDTH;
        battleUiScratch->workRect.rect.h = SELPHIE_SLOTS_MENU_HEIGHT;
        windowProgress = slotsMenu->windowProgress;
        battleUiScratch->submenuPageCount = SELPHIE_SLOTS_PAGE_COUNT;
        battleUiScratch->submenuVisibleRowCount = SELPHIE_SLOTS_CHOICE_COUNT;
        renderPanel = RenderSelphieSlotsSpecialIconAndSpellInfo;
        renderChoice = RenderSelphieSlotsChoiceText;
        battleUiScratch->submenuPageTransition = 0;
        battleUiScratch->submenuPageIndex = 0;
        battleUiScratch->submenuAdjacentPageIndex = 0;
        battleUiScratch->submenuWindowProgress = windowProgress >= 0 ? windowProgress : -windowProgress;
        renderContext.slots = slotsMenu;
        nextPacket = RenderBattleSubmenuPageTransition(orderingTable, packetCursor, renderContext, renderChoice, renderPanel);
    } else {
        nextPacket = packetCursor;
    }

    return nextPacket;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object22", UpdateSelphieSlotsSubmenu);


void InitializeSelphieSlotsSubmenu(s32 partySlotIndex, s32 commandId) {
    union BattleUiTaskUpdate updateCallback;
    BattleSelphieSlotsSubmenu *slotsMenu;
    BattleHudEntry *hudEntry;

    slotsMenu = &g_battleCommandSubmenuState.slots;
    hudEntry = g_battleHudEntries;
    hudEntry = &hudEntry[partySlotIndex];
    slotsMenu->commandId = commandId;
    slotsMenu->limitBreakArgs = g_battleChars.chars[partySlotIndex].limitBreakArgs;
    slotsMenu->partySlotIndex = partySlotIndex;
    slotsMenu->state = SELPHIE_SLOTS_STATE_INIT;
    slotsMenu->spellRowSlideProgress = 0;
    slotsMenu->selectedChoice = hudEntry->savedMenuCursors[SELPHIE_SLOTS_CURSOR_SLOT];

    SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
    updateCallback.withoutTask = UpdateSelphieSlotsSubmenu;
    RegisterBattleUiTask(BATTLE_UI_TASK_COMMAND_SUBMENU, updateCallback, RenderSelphieSlotsSubmenu, NULL);
    UpdateSelphieSlotsSubmenu();
}

void OpenSelphieSlotsSubmenu(s32 partySlotIndex, s32 commandId) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    g_battlePauseHelpText = NULL;
    SetBattleAtbWaitRequest(0);
    scratch->battleUiMode = BATTLE_UI_MODE_TARGET_SELECTION;
    InitializeSelphieSlotsSubmenu(partySlotIndex, commandId);
}

void UpdateIrvineShotLimitBreak(void) {
    union BattleUiTaskUpdate updateCallback;
    union BattleLimitBreakUiWorkspace *workspace;
    BattleTargetSelection *selection;
    u8 *stateId;
    s32 pressedButtons;
    s32 currentState;
    u16 targetMask;
    u32 packedUiFrame;
    s32 targetContextIndex;

    pressedButtons = GetBattleNewlyPressedButtons(BATTLE_CONTROLLER_INDEX);
    workspace = &g_battleLimitBreakUiWorkspace;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        workspace->shot.timerPollsRemaining = IRVINE_SHOT_TIMER_POLL_WINDOW;
    } else {
        if (workspace->shot.timerPollsRemaining == 0) {
            goto processState;
        }

        workspace->shot.timerPollsRemaining--;
    }

    if (workspace->shot.timerPollsRemaining != 0) {
        workspace->shot.remainingTime--;

        if (workspace->shot.remainingTime == 0) {
            if (workspace->shot.state < IRVINE_SHOT_STATE_CLOSE) {
                workspace->shot.state = IRVINE_SHOT_STATE_CLOSE;
            }

            workspace->shot.remainingTime = IRVINE_SHOT_TIMER_STOPPED;
        }
    }

processState:
    if (workspace->shot.cancelRequested != 0) {
        if (workspace->shot.remainingTime > 0) {
            if (workspace->shot.state < IRVINE_SHOT_STATE_CLOSE) {
                workspace->shot.state = IRVINE_SHOT_STATE_CLOSE;
            }

            workspace->shot.remainingTime = IRVINE_SHOT_TIMER_STOPPED;
            workspace->shot.cancelRequested = 0;
        }
    }

    stateId = &workspace->shot.state;
    currentState = *stateId;

dispatch:
    switch ((u8)currentState) {
    case IRVINE_SHOT_STATE_INITIALIZE:
        *stateId = IRVINE_SHOT_STATE_WAIT_START;
        return;

    case IRVINE_SHOT_STATE_WAIT_START:
        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            return;
        }

        currentState = IRVINE_SHOT_STATE_START_TARGET_SELECTION;
        goto dispatch;

    case IRVINE_SHOT_STATE_START_TARGET_SELECTION:
        targetContextIndex = IRVINE_SHOT_TARGET_CONTEXT;
        g_battleTargetSelectionIndex = targetContextIndex;

        StartBattleTargetSelection(
            battleUiScratch->frame.targetListFlags & BATTLE_SUBMENU_LIST_MODE_MASK,
            workspace->shot.targetInfo,
            workspace->shot.statusWindowFlags,
            workspace->shot.entryFlags,
            0,
            0
        );

        workspace->shot.savedBattleUiMode = battleUiScratch->battleUiMode;
        battleUiScratch->battleUiMode = BATTLE_UI_MODE_LIMIT_BREAK_INPUT;

        *stateId = IRVINE_SHOT_STATE_UPDATE_TARGET_SELECTION;
        return;

    case IRVINE_SHOT_STATE_UPDATE_TARGET_SELECTION:
        UpdateBattleTargetSelection();

        *stateId = IRVINE_SHOT_STATE_ADVANCE_TO_FIRE_INPUT;
        return;

    case IRVINE_SHOT_STATE_ADVANCE_TO_FIRE_INPUT:
        *stateId = IRVINE_SHOT_STATE_WAIT_FIRE_INPUT;
        return;

    case IRVINE_SHOT_STATE_WAIT_FIRE_INPUT:
        targetMask = UpdateBattleTargetSelection();

        if (pressedButtons & IRVINE_SHOT_INPUT_FIRE) {
            sendSpuCommand(IRVINE_SHOT_FIRE_SOUND);
            QueueIrvineShotAction(
                IRVINE_SHOT_ACTION_FIRE,
                targetMask
            );

            g_battleShotAmmoCount--;
            workspace->shot.readyToFire = 0;

            if (g_battleShotAmmoCount == 0) {
                *stateId = IRVINE_SHOT_STATE_CLOSE;
            } else {
                *stateId = IRVINE_SHOT_STATE_REARM;
            }
            return;
        }

        if (pressedButtons & IRVINE_SHOT_INPUT_CANCEL) {
            sendSpuCommand(IRVINE_SHOT_CANCEL_SOUND);
            workspace->shot.cancelRequested = 1;
        }
        return;

    case IRVINE_SHOT_STATE_REARM:
        *stateId = IRVINE_SHOT_STATE_WAIT_REARM;

    case IRVINE_SHOT_STATE_WAIT_REARM:
        UpdateBattleTargetSelection();

        if (workspace->shot.readyToFire == 1) {
            currentState = IRVINE_SHOT_STATE_WAIT_FIRE_INPUT;
            *stateId = currentState;
            goto dispatch;
        }

        if (pressedButtons & IRVINE_SHOT_INPUT_CANCEL) {
            sendSpuCommand(IRVINE_SHOT_CANCEL_SOUND);
            workspace->shot.cancelRequested = 1;
        }
        return;

    case IRVINE_SHOT_STATE_CLOSE:
        battleUiScratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_SPECIAL_INPUT);

        *stateId = IRVINE_SHOT_STATE_WAIT_CLOSE;
        return;

    case IRVINE_SHOT_STATE_WAIT_CLOSE:
        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            return;
        }

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        currentState = IRVINE_SHOT_STATE_FINALIZE;
        *stateId = currentState;
        goto dispatch;

    case IRVINE_SHOT_STATE_FINALIZE:
        QueueIrvineShotAction(IRVINE_SHOT_ACTION_FINISH, 0);

        workspace->shot.finishDelayPollCount = 0;
        *stateId = IRVINE_SHOT_STATE_FINISH_DELAY;

    case IRVINE_SHOT_STATE_FINISH_DELAY:
        workspace->shot.finishDelayPollCount++;

        if (workspace->shot.finishDelayPollCount < IRVINE_SHOT_FINISH_DELAY_POLLS) {
            return;
        }

        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            return;
        }

        workspace->shot.finishDelayPollCount = IRVINE_SHOT_FINISH_COUNTER_END;
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        g_battleTargetSelectionIndex = 0;

        battleUiScratch->selectionIndex = workspace->shot.savedSelectionIndex;
        battleUiScratch->flags.masks.ui &= BATTLE_UI_LIMIT_BREAK_INPUT_RESTORE_MASK;
        battleUiScratch->battleUiMode = workspace->shot.savedBattleUiMode;

        selection = &g_battleTargetSelections[g_battleTargetSelectionIndex];

        packedUiFrame = battleUiScratch->frame.packed;
        if ((packedUiFrame & BATTLE_SUBMENU_LIST_MODE_MASK) == 0) {
            if ((packedUiFrame & BATTLE_TARGET_FORCE_LIST_MASK) == 0) {
                selection->transitionProgress = 0;
            }
        }

        SetBattleLimitBreakInputUiEnabled(0);
        SetBattleLimitBreakInputActive(0);
        updateCallback.withTask = NULL;
        RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, NULL, NULL);
        return;

    default:
        return;
    }
}


u8 *RenderIrvineShotAmmoDisplay(P_TAG *orderingTable, P_TAG *panelOrderingTable, u8 *packetCursor,
                                u32 remainingAmmo) {
    u8 ammoDigits[IRVINE_SHOT_DIGIT_BUFFER_SIZE];
    u8 *visibleDigits;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_BULLET;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_LABEL_X, IRVINE_SHOT_AMMO_LABEL_Y);

    intToDecStringShort(remainingAmmo, ammoDigits, ICON_BIG_DIGIT_0);
    visibleDigits = &ammoDigits[IRVINE_SHOT_FIRST_VISIBLE_DIGIT];
    replaceLeadingZeros(visibleDigits, IRVINE_SHOT_LEADING_ZERO_COUNT, ICON_BIG_DIGIT_0, ICON_BLANK);

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = visibleDigits[0];
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_AMMO_HUNDREDS_X, IRVINE_SHOT_AMMO_DIGIT_Y);

    battleUiScratch->iconId = visibleDigits[1];
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_AMMO_TENS_X, IRVINE_SHOT_AMMO_DIGIT_Y);

    battleUiScratch->iconId = visibleDigits[2];
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_AMMO_UNITS_X, IRVINE_SHOT_AMMO_DIGIT_Y);

    battleUiScratch->iconClutOffset = 0;
    return RestoreBattlePartyHudRowStrips(panelOrderingTable, packetCursor, IRVINE_SHOT_PANEL_SOURCE_X,
                                          IRVINE_SHOT_PANEL_WIDTH);
}

u8 *RenderIrvineShotTimeGauge(P_TAG *orderingTable, u8 *packetCursor, s32 remainingTime, s32 duration) {
    s32 gaugeWidth;
    s32 gaugeX;

    if (remainingTime < 0) {
        remainingTime = 0;
    }

    gaugeWidth = remainingTime * IRVINE_SHOT_TIME_GAUGE_WIDTH / duration;
    battleUiScratch->workRect.bounds.leftX = IRVINE_SHOT_TIME_GAUGE_X;
    gaugeX = (u16)battleUiScratch->workRect.bounds.leftX;
    battleUiScratch->workRect.bounds.topY = IRVINE_SHOT_TIME_GAUGE_Y;
    battleUiScratch->workRect.bounds.bottomY = battleUiScratch->workRect.bounds.topY + IRVINE_SHOT_TIME_GAUGE_HEIGHT;
    battleUiScratch->workRect.bounds.rightX = gaugeX + gaugeWidth;
    packetCursor = AppendBattleUiGradientBar(orderingTable, packetCursor, IRVINE_SHOT_TIME_GAUGE_COLOR_START,
                                             IRVINE_SHOT_TIME_GAUGE_COLOR_END);

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_LONG_FRAME;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_TIME_GAUGE_X, IRVINE_SHOT_TIME_FRAME_Y);

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_TIME;
    return RenderBattleUiIcon(orderingTable, packetCursor, IRVINE_SHOT_LABEL_X, IRVINE_SHOT_TIME_LABEL_Y);
}

u8 *RenderIrvineShotHud(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 taskState) {
    union BattleLimitBreakUiWorkspace *workspace;

    packetCursor = RenderBattleTargetList(orderingTable, packetCursor);
    workspace = &g_battleLimitBreakUiWorkspace;
    packetCursor = RenderIrvineShotTimeGauge(orderingTable, packetCursor, workspace->shot.remainingTime, workspace->shot.duration);
    return RenderIrvineShotAmmoDisplay(orderingTable, orderingTable, packetCursor, g_battleShotAmmoCount);
}

void MarkIrvineShotReadyToFire(void) {
    EnterCriticalSection();
    g_battleLimitBreakUiWorkspace.shot.readyToFire = 1;
    ExitCriticalSection();
}

void InitializeIrvineShotLimitBreak(s32 allowsMultipleTargets, s32 timerUnits) {
    union BattleUiTaskUpdate updateCallback;
    union BattleLimitBreakUiWorkspace *workspace;
    BattleUiScratch *scratch;
    BattleUiScratch *savedScratch;
    s8 savedSelectionIndex;
    u16 availableMask;
    u16 multiTargetAllowed = allowsMultipleTargets;

    EnterCriticalSection();
    availableMask = g_battleUiTargetMaskWithKoEnemies;
    availableMask &= IRVINE_SHOT_NON_PARTY_TARGET_MASK;
    workspace = &g_battleLimitBreakUiWorkspace;
    timerUnits *= IRVINE_SHOT_TIMER_UNIT_SCALE;
    workspace->shot.duration = timerUnits;
    workspace->shot.remainingTime = timerUnits;
    workspace->shot.state = IRVINE_SHOT_STATE_INITIALIZE;
    workspace->shot.cancelRequested = 0;
    workspace->shot.readyToFire = 1;
    workspace->shot.allowsMultipleTargets = multiTargetAllowed;
    workspace->shot.initialTargetMask = FindForwardBattleTargetOnDefaultSide(
        TARGET_INFO_ENEMY_SIDE, 1, availableMask);

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    savedSelectionIndex = scratch->selectionIndex;
    scratch->selectionIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;
    workspace->shot.targetInfo = TARGET_INFO_ENEMY_SIDE;
    workspace->shot.savedSelectionIndex = savedSelectionIndex;
    workspace->shot.targetInfo = multiTargetAllowed ? TARGET_INFO_ENEMY_SIDE
                                                    : (workspace->shot.targetInfo | TARGET_INFO_SINGLE);
    workspace->shot.statusWindowFlags = STATUS_WINDOW_NO_PARTY_BOX;
    workspace->shot.entryFlags = 0;
    workspace->shot.timerPollsRemaining = IRVINE_SHOT_TIMER_POLL_WINDOW;
    ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->flags.masks.ui |= BATTLE_UI_LIMIT_BREAK_INPUT_FLAGS;
    SetBattleLimitBreakInputUiEnabled(1);
    SetBattleLimitBreakInputActive(1);

    BATTLE_UI_SAVE_GP(savedScratch);
    updateCallback.withoutTask = UpdateIrvineShotLimitBreak;
    RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, RenderIrvineShotHud,
                         RenderBattleUnselectedTargetMarkers);
    SetBattleUiTaskState(BATTLE_UI_TASK_SPECIAL_INPUT, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
    BATTLE_UI_BIND_SCRATCH_GP();
    UpdateIrvineShotLimitBreak();
    BATTLE_UI_RESTORE_GP(savedScratch);
    ExitCriticalSection();
}
