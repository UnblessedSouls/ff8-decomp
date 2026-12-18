#include "common.h"
#include "battle.h"
#include "kernel.h"
#include "ui/text.h"
#include "ui/icon.h"
#include "ui/window.h"
#include "input/gamepad.h"
#include "numstr.h"
#include "game.h"
#include "gamestate.h"
#include "battle/bc_object2.h"
#include "battle/bc_object4.h"
#include "battle_results/number.h"
#include "battle/bc_object1.h"
#include "battle/bc_object9.h"
#include "battle/bc_object15.h"
#include "battle/bc_object16.h"
#include "battle/bc_object21.h"
#include "battle/bc_object18.h"
#include "battle/bc_object17.h"
#include "battle/bc_object20.h"
#include "btl_anim.h"
#include "btl_anim_packet.h"
#include "psxsdk/libapi.h"
#include "input/vibration.h"
#include "psxsdk/libetc.h"
#include "snd_sfx.h"

/**
 * @file
 * @brief Renzokuken and Duel input and displays, plus battle pause and dialog controls.
 */

static void UpdateDuelLimitBreak(BattleUiTask *task);

enum {
    BATTLE_SUBMENU_DIVIDER_WIDTH = 8,
    BATTLE_SUBMENU_DRAW_AREA_COMMAND_COUNT = 2,
    BATTLE_SUBMENU_CURVE_SCALE = 64,
    BATTLE_SUBMENU_BACKGROUND_OFFSET = 8
};

enum {
    RENZOKUKEN_VIBRATION_QUEUE_CAPACITY = 4
};

enum RenzokukenGaugeStateId {
    RENZOKUKEN_STATE_INIT = 0,
    RENZOKUKEN_STATE_WAIT_FRAME_ADVANCE = 1,
    RENZOKUKEN_STATE_SETUP_FIRST_TRIGGER = 2,
    RENZOKUKEN_STATE_SETUP_NEXT_TRIGGER = 3,
    RENZOKUKEN_STATE_WAIT_TRIGGER = 4,
    RENZOKUKEN_STATE_BEGIN_TRIGGER = 5,
    RENZOKUKEN_STATE_PROCESS_TRIGGER = 6,
    RENZOKUKEN_STATE_ADVANCE = 7,
    RENZOKUKEN_STATE_ENTER_ADVANCE = 8,
    RENZOKUKEN_STATE_START_END_DELAY = 9,
    RENZOKUKEN_STATE_END_DELAY = 10,
    RENZOKUKEN_STATE_PREPARE_FINISH = 11,
    RENZOKUKEN_STATE_FINISH = 12,
    RENZOKUKEN_STATE_DONE = 13
};

enum {
    RENZOKUKEN_THRESHOLD_SCALE = 4,
    RENZOKUKEN_OPTION_AUTO_TRIGGER = 0x0001,
    RENZOKUKEN_OPTION_HIDE_TRIGGER_GAUGE = 0x8000,
    RENZOKUKEN_AUTO_SUCCESS_THRESHOLD = 0x2001,
    RENZOKUKEN_VIBRATION_MISS = 2,
    RENZOKUKEN_VIBRATION_HIT = 3,
    RENZOKUKEN_TRIGGER_TIMING_UNRECORDED = 0,
    RENZOKUKEN_TRIGGER_MISS = 1,
    RENZOKUKEN_MANUAL_TIMING_BONUS = 5,
    RENZOKUKEN_NOMINAL_END_TIMING = 0x20,
    RENZOKUKEN_AUTO_TIMING_OFFSET = 0x19,
    RENZOKUKEN_TRIGGER_WINDOW_END = 0x1B,
    RENZOKUKEN_END_DELAY = 0x18,
    RENZOKUKEN_FEEDBACK_DELAY = 0x1F,
    RENZOKUKEN_FADE_STEP = 0x2AA
};

enum {
    RENZOKUKEN_GAUGE_TRIGGER_NOT_HIT = 0,
    RENZOKUKEN_GAUGE_TRIGGER_HIT = 1
};

enum {
    RENZOKUKEN_GAUGE_BORDER_WIDTH = 0x126,
    RENZOKUKEN_GAUGE_BORDER_THICKNESS = 2,
    RENZOKUKEN_GAUGE_BORDER_SIDE_HEIGHT = 0x18
};

enum {
    BATTLE_BLACK_TILE_COLOR_AND_COMMAND = 0x60000000
};

enum {
    RENZOKUKEN_FEEDBACK_COLOR_STEP = 7,
    RENZOKUKEN_FEEDBACK_TILE_CODE = 0x62000000,
    RENZOKUKEN_SELECTION_ARMED = -2
};

enum {
    RENZOKUKEN_OT_BUCKET = 3,
    RENZOKUKEN_TRIGGER_PROMPT_START = 12,
    RENZOKUKEN_TRIGGER_PROMPT_X = 160,
    RENZOKUKEN_TRIGGER_HIGHLIGHT_CLUT = 0x100,
    RENZOKUKEN_TARGET_LEFT_X = 44,
    RENZOKUKEN_TARGET_RIGHT_X = 88,
    RENZOKUKEN_GAUGE_TOP = 181,
    RENZOKUKEN_GAUGE_HEIGHT = 24,
    RENZOKUKEN_MARKER_TOP = 182,
    RENZOKUKEN_MARKER_HEIGHT = 22,
    RENZOKUKEN_MARKER_WIDTH = 4,
    RENZOKUKEN_TRAIL_WIDTH = 64,
    RENZOKUKEN_PIXEL_STEP = 4,
    RENZOKUKEN_SCROLL_LEAD = 16,
    RENZOKUKEN_NEAR_DISTANCE = 8,
    RENZOKUKEN_MARKER_LEFT_MARGIN = 127,
    RENZOKUKEN_MARKER_RIGHT_LIMIT = 320,
    RENZOKUKEN_FADE_SCALE = 64,
    RENZOKUKEN_RESULT_TRAVEL = 152,
    RENZOKUKEN_DRAW_MODE_LENGTH = 1,
    RENZOKUKEN_GAUGE_CLIP_X = 16,
    RENZOKUKEN_GAUGE_CLIP_WIDTH = 288,
    RENZOKUKEN_GAUGE_BORDER_LEFT = 13,
    RENZOKUKEN_GAUGE_BORDER_TOP = 179,
    RENZOKUKEN_GAUGE_BORDER_RIGHT = 305,
    RENZOKUKEN_GAUGE_BORDER_BOTTOM = 205,
    RENZOKUKEN_GAUGE_BACKGROUND_X = 15,
    RENZOKUKEN_GAUGE_BACKGROUND_WIDTH = 290,
    RENZOKUKEN_WINDOW_X = 8,
    RENZOKUKEN_WINDOW_Y = 171,
    RENZOKUKEN_WINDOW_WIDTH = 304,
    RENZOKUKEN_WINDOW_HEIGHT = 41,
    RENZOKUKEN_TILE_LENGTH = 4,
    RENZOKUKEN_TILE_CODE = 0x60,
    RENZOKUKEN_GRADIENT_LENGTH = 9,
    RENZOKUKEN_GAUGE_DRAW_MODE = 0xE1000620,
    RENZOKUKEN_GAUGE_RESET_DRAW_MODE = 0xE1000400,
    RENZOKUKEN_GAUGE_DEFAULT_PANEL_COLOR = 0x60909090,
    RENZOKUKEN_GAUGE_ALERT_PANEL_COLOR = 0x6000EBD9,
    RENZOKUKEN_GAUGE_NEAR_PRIMARY_COLOR = 0x3A003A36,
    RENZOKUKEN_GAUGE_NEAR_SECONDARY_COLOR = 0x3800B0A2,
    RENZOKUKEN_GAUGE_FAR_PRIMARY_COLOR = 0x3A3F141A,
    RENZOKUKEN_GAUGE_FAR_SECONDARY_COLOR = 0x38BF3C4E
};

enum {
    RENZOKUKEN_FIRST_INTERVAL_BONUS = 2,
    RENZOKUKEN_FINAL_INTERVAL_MAX = 10,
    RENZOKUKEN_THRESHOLD_OFFSET = 0x1B,
    RENZOKUKEN_FADE_INITIAL = 0x1000
};

enum {
    RENZOKUKEN_VIBRATION_PRIORITY = 255
};

enum {
    DUEL_STATE_INIT = 0,
    DUEL_STATE_SETUP_SCALE = 1,
    DUEL_STATE_INCREASE_SCALE = 2,
    DUEL_STATE_SETUP_TIMER = 3,
    DUEL_STATE_PROCESS_INPUT = 4,
    DUEL_STATE_AUTO_SELECT_MOVE = 5,
    DUEL_STATE_ACCEPT_INPUT = 6,
    DUEL_STATE_TIMEOUT = 7,
    DUEL_STATE_HIDE_CHOICES = 8,
    DUEL_STATE_WAIT_FOR_NEXT_MOVE = 9,
    DUEL_STATE_BEGIN_FINISH = 10,
    DUEL_STATE_WAIT_FINISH = 11,
    DUEL_STATE_FINISH = 12
};

enum {
    DUEL_FRAME_ADVANCE_GRACE = 4,
    DUEL_TRANSITION_STEP = 0x400,
    DUEL_TRANSITION_COMPLETE = 0x1000,
    DUEL_SELECTION_TIMER_START = 120,
    DUEL_AUTO_SELECTION_THRESHOLD = 30,
    DUEL_FINISH_DELAY = 24,
    DUEL_OPTION_AUTO_INPUT = 2,
    DUEL_CONFIRM_SOUND = 4,
    DUEL_TIMEOUT_SOUND = 5
};

enum {
    DUEL_INPUT_HISTORY_INDEX_MASK = DUEL_INPUT_HISTORY_CAPACITY - 1,
    DUEL_DPAD_MASK = PADLup | PADLright | PADLdown | PADLleft,
    DUEL_BUTTON_MASK = PADL2 | PADR2 | PADL1 | PADR1 | PADRup | PADRright | PADRdown | PADRleft,
    DUEL_INPUT_SOUND = 2,
    DUEL_MOVE_FINISHER = 0x40,
    DUEL_MOVE_UNAVAILABLE = 0x80
};

enum {
    DUEL_COMMAND_UNUSED_INPUT = 0xFFFF,
    DUEL_COMMAND_FINISHER_FLAG = 0x0100,
    DUEL_PAD_BIT_COUNT = 32,
    DUEL_INPUT_PATTERN_BUTTON_MASK = DUEL_DPAD_MASK | DUEL_BUTTON_MASK,
    DUEL_NO_MATCHING_MOVE_CHOICE = -1
};

typedef union {
    const u8 *bytes;
    const IconCell *cells;
} DuelDigitIconCursor;

typedef union {
    s16 x;
    DVECTOR xy;
} DuelDigitVertex;

typedef union {
    BattleSpriteQuadPacket sprite;
    struct {
        u32 tag;
        u32 colorCode;
        DuelDigitVertex topLeft;
        u32 uvClut;
        DuelDigitVertex topRight;
    } vertices;
} DuelDigitPacket;

enum {
    DUEL_DIGIT_CELL_COUNT_SHIFT = 16,
    DUEL_DIGIT_CELL_OFFSET_MASK = 0xFFFF,
    DUEL_DIGIT_POLY_FT4_CODE = 0x2C000000,
    DUEL_DIGIT_POLY_FT4_LENGTH = 9,
    DUEL_DIGIT_TPAGE_ABR_SHIFT = 5,
    DUEL_DIGIT_SCALE_SHIFT = 1
};

enum {
    DUEL_TIMER_FRAMES_PER_SECOND = 60,
    DUEL_TIMER_HUNDREDTHS_SCALE = 100,
    DUEL_TIMER_WARNING_SECONDS = 3,
    DUEL_TIMER_FLASH_FRAME_MASK = 1,
    DUEL_TIMER_WARNING_COLOR = 0x64404040,
    DUEL_TIMER_DEFAULT_COLOR = 0x64808080,
    DUEL_TIMER_LABEL_X = 255,
    DUEL_TIMER_LABEL_Y = 175,
    DUEL_TIMER_SECONDS_TENS_X = 259,
    DUEL_TIMER_SECONDS_ONES_X = 275,
    DUEL_TIMER_SECONDS_Y = 186,
    DUEL_TIMER_HUNDREDTHS_TENS_X = 292,
    DUEL_TIMER_HUNDREDTHS_ONES_X = 300,
    DUEL_TIMER_HUNDREDTHS_Y = 196,
    DUEL_TIMER_TENS_INDEX = 3,
    DUEL_TIMER_RESTORE_STRIP_X = 36,
    DUEL_TIMER_RESTORE_STRIP_WIDTH = 60
};

enum {
    DUEL_MENU_ORDERING_TABLE_BUCKET = 3,
    DUEL_MOVE_ID_MASK = 0x3F,
    DUEL_FINISHER_TEXT_PALETTE = 15,
    DUEL_PANEL_X = 12,
    DUEL_PANEL_Y = 164,
    DUEL_PANEL_WIDTH = 242,
    DUEL_PANEL_HEIGHT = 52,
    DUEL_FIRST_CHOICE_Y = 171,
    DUEL_MOVE_NAME_X_OFFSET = 5,
    DUEL_COMMAND_X_OFFSET = 119,
    DUEL_COMMAND_X_STEP = 24,
    DUEL_CHOICE_Y_STEP = 13,
    DUEL_COMMAND_SEPARATOR_OFFSET = 8
};

enum {
    DUEL_TIMER_FRAMES_PER_UNIT = 4
};

enum {
    BATTLE_PAGE_NAV_MIN_PAGES = 2,
    BATTLE_PAGE_NAV_BLINK_SHIFT = 1,
    BATTLE_PAGE_NAV_BLINK_MASK = 1,
    BATTLE_PAGE_NAV_BLINK_CLUT_OFFSET = 0x140,
    BATTLE_PAGE_NAV_LEFT_INSET = 2,
    BATTLE_PAGE_NAV_RIGHT_INSET = 9,
    BATTLE_PAGE_NAV_BOTTOM_INSET = 10,
    BATTLE_PAGE_NAV_LABEL_OFFSET = 8,
    BATTLE_PAGE_NAV_DIGIT_OFFSET = 16
};

enum {
    BATTLE_SELECTION_NOTICE_BACKGROUND_OFFSET = 8,
    BATTLE_SELECTION_NOTICE_WINDOW_Y = 93,
    BATTLE_SELECTION_NOTICE_WINDOW_HEIGHT = 30,
    BATTLE_SELECTION_NOTICE_FULL_PROGRESS = 0x1000
};

enum {
    BATTLE_PAUSE_WINDOW_INITIAL = 0,
    BATTLE_PAUSE_WINDOW_WITH_HELP = 1,
    BATTLE_PAUSE_WINDOW_WITHOUT_HELP = 2,
    BATTLE_PAUSE_BLINK_SHIFT = 4,
    BATTLE_PAUSE_VIBRATION_UNAVAILABLE_CLUT = 0x140,
    BATTLE_PAUSE_VIBRATION_ICON_X = 6,
    BATTLE_PAUSE_VIBRATION_ICON_Y = 3,
    BATTLE_PAUSE_STANDALONE_ICON_Y_ADJUST = 3,
    BATTLE_PAUSE_STANDALONE_WINDOW_Y_ADJUST = 2,
    BATTLE_PAUSE_STANDALONE_EXTRA_HEIGHT = 6,
    BATTLE_PAUSE_VIBRATION_SETTING_X = 101,
    BATTLE_PAUSE_DIVIDER_RIGHT_X = 88,
    BATTLE_PAUSE_DIVIDER_LEFT_X = 95,
    BATTLE_PAUSE_DIVIDER_WIDTH = 8,
    BATTLE_PAUSE_BACKGROUND_OFFSET = 8
};

enum {
    BATTLE_UI_FLAGS_SHIFT = 16,
    BATTLE_PAUSE_VIBRATION_TOGGLE_BUTTONS = PADLup | PADLdown | PADLleft | PADLright | PADRup | PADRdown
};

enum {
    BATTLE_PAUSE_MENU_ORDERING_TABLE_BUCKET = 2,
    BATTLE_PAUSE_TEXT_DECODE_SCRATCH_SIZE = 0x300,
    BATTLE_PAUSE_VIBRATION_DEFAULT_Y = 100,
    BATTLE_PAUSE_HELP_MIN_WIDTH = 36,
    BATTLE_PAUSE_HELP_SCREEN_WIDTH = 320,
    BATTLE_PAUSE_HELP_CENTERING_WIDTH = 300,
    BATTLE_PAUSE_HELP_CENTERING_HEIGHT = 178,
    BATTLE_PAUSE_HELP_TEXT_OFFSET_X = -1,
    BATTLE_PAUSE_HELP_TEXT_OFFSET_Y = 8,
    BATTLE_PAUSE_HELP_WINDOW_PADDING_X = 16,
    BATTLE_PAUSE_HELP_WINDOW_PADDING_Y = 14,
    BATTLE_PAUSE_VIBRATION_Y_PADDING = 22
};

enum {
    BATTLE_PAUSE_WINDOW_X = 0x5F,
    BATTLE_PAUSE_WINDOW_WIDTH = 0x80,
    BATTLE_PAUSE_WINDOW_HEIGHT = 0x10
};

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

extern u8 g_battleLimitBreakInputUiEnabled;
extern u8 g_battleLimitBreakInputActive;

extern volatile u8 g_renzokukenVibrationQueue[RENZOKUKEN_VIBRATION_QUEUE_CAPACITY];
extern volatile u8 g_renzokukenVibrationCount;
extern u16 g_battleDrawCursorTargetMask;
extern s16 D_801031A0;
extern union BattleUiDrawArea g_battlePauseWindowRect;
extern u8 g_battlePauseBlinkCounter;
extern u8 g_battlePauseWindowState;
extern u8 g_battleDecodedPauseHelpText[];

extern u8 g_renzokukenTriggerWindowActive;

extern u8 g_battleVibrationPatternTable[];

/* Field code has a legacy wider declaration of this input function. */
u16 GetNewlyPressedButtons(s32 controllerIndex, s32 frameOffset);
static void BuildDuelMoveChoices(union BattleLimitBreakUiWorkspace *workspace, s32 duelSequenceIndex);

void QueueRenzokukenVibration(s32 patternIndex) {
    EnterCriticalSection();
    g_renzokukenVibrationQueue[g_renzokukenVibrationCount] = patternIndex;
    g_renzokukenVibrationCount++;
    ExitCriticalSection();
}

void ClearRenzokukenVibrationQueue(void) {
    EnterCriticalSection();
    g_renzokukenVibrationCount = 0;
    ExitCriticalSection();
}

s32 IsBattleLimitBreakInputUiActive(void) {
    s32 active = 0;

    if (g_battleLimitBreakInputUiEnabled != 0) {
        active = g_battleLimitBreakInputActive != 0;
    }
    return active;
}

s32 GetBattleLimitBreakInputActiveFlag(void) {
    return g_battleLimitBreakInputActive;
}

void SetBattleLimitBreakInputUiEnabled(s32 enabled) {
    g_battleLimitBreakInputUiEnabled = enabled;
}

void SetBattleLimitBreakInputActive(s32 active) {
    g_battleLimitBreakInputActive = active;
}

void UpdateRenzokukenTriggerGauge(void) {
    union BattleUiTaskUpdate updateCallback;
    BattleRenzokukenGauge *state;
    BattleRenzokukenGauge *stateCursor;
    s32 pressedButtons;
    s32 currentPosition;
    s32 timingOffset;
    s32 dispatchState;
    s32 triggerResult;
    s32 timingValue;

    g_renzokukenTriggerWindowActive = 0;

    state = &g_battleLimitBreakUiWorkspace.renzokuken;

    state->frameCounter++;

    currentPosition = state->sequencePosition + state->subframePosition;

    pressedButtons = GetBattleNewlyPressedButtons(BATTLE_CONTROLLER_INDEX);

    if (state->feedbackFramesRemaining != 0) {
        state->feedbackFramesRemaining--;
    }

    if (state->triggerIndex == state->triggerCount) {
        if (state->fadeProgress > 0) {
            state->fadeProgress = (u16)state->fadeProgress - RENZOKUKEN_FADE_STEP;
        }

        if (state->fadeProgress < 0) {
            state->fadeProgress = 0;
        }
    }

    stateCursor = state;
    dispatchState = stateCursor->state;

dispatch:
    switch ((u16)dispatchState) {
    case RENZOKUKEN_STATE_INIT:
        stateCursor->state = RENZOKUKEN_STATE_WAIT_FRAME_ADVANCE;
        goto done;

    case RENZOKUKEN_STATE_WAIT_FRAME_ADVANCE:
        if (battleUiScratch->frame.fields.frameAdvanced == 0) {
            goto done;
        }

        state->active = 1;
        dispatchState = RENZOKUKEN_STATE_SETUP_FIRST_TRIGGER;
        goto dispatch;

    case RENZOKUKEN_STATE_SETUP_FIRST_TRIGGER:
    case RENZOKUKEN_STATE_SETUP_NEXT_TRIGGER:
        state->triggerTiming = RENZOKUKEN_TRIGGER_TIMING_UNRECORDED;
        stateCursor->state = RENZOKUKEN_STATE_WAIT_TRIGGER;

    case RENZOKUKEN_STATE_WAIT_TRIGGER:
        if (state->triggerThresholds[state->triggerIndex] < currentPosition) {
            dispatchState = RENZOKUKEN_STATE_BEGIN_TRIGGER;
            goto dispatch;
        }

        if ((pressedButtons & PADR1) == 0) {
            goto advanceSequence;
        }

        if (state->triggerTiming != RENZOKUKEN_TRIGGER_TIMING_UNRECORDED) {
            goto advanceSequence;
        }

        state->triggerTiming = RENZOKUKEN_TRIGGER_MISS;
        goto advanceSequence;

    case RENZOKUKEN_STATE_BEGIN_TRIGGER:
        stateCursor->state = RENZOKUKEN_STATE_PROCESS_TRIGGER;

    case RENZOKUKEN_STATE_PROCESS_TRIGGER:
        g_renzokukenTriggerWindowActive = 1;

        timingOffset = currentPosition - state->triggerThresholds[state->triggerIndex];

        state->triggerTimingOffset = timingOffset;

        if ((g_gameState.mainData.limitBreakOptionFlags & RENZOKUKEN_OPTION_AUTO_TRIGGER) != 0) {
            if (timingOffset == RENZOKUKEN_AUTO_TIMING_OFFSET) {
                triggerResult = NextBattleUiRandom();
                g_battleRenzokukenSoundPending = 1;

                if (triggerResult >= RENZOKUKEN_AUTO_SUCCESS_THRESHOLD) {
                    state->triggerTiming = timingOffset;
                    QueueRenzokukenVibration(RENZOKUKEN_VIBRATION_HIT);
                    state->triggerHitFlags[state->triggerIndex] = RENZOKUKEN_GAUGE_TRIGGER_HIT;
                    goto testTriggerEnd;
                }
                state->triggerTiming = RENZOKUKEN_TRIGGER_MISS;
                QueueRenzokukenVibration(RENZOKUKEN_VIBRATION_MISS);
            }
        } else {
            if ((pressedButtons & PADR1) != 0) {
                if (state->triggerTiming == RENZOKUKEN_TRIGGER_TIMING_UNRECORDED) {
                    timingValue = timingOffset + RENZOKUKEN_MANUAL_TIMING_BONUS;

                    if (IsBattleGunbladeTriggerTimingSuccessful(timingValue) != 0) {
                        state->triggerTiming = timingValue;
                        QueueRenzokukenVibration(RENZOKUKEN_VIBRATION_HIT);

                        state->feedbackFramesRemaining = RENZOKUKEN_FEEDBACK_DELAY;

                        triggerResult = 1;
                        g_battleRenzokukenSoundPending = triggerResult;
                        state->triggerHitFlags[state->triggerIndex] = triggerResult;
                    } else {
                        state->triggerTiming = RENZOKUKEN_TRIGGER_MISS;
                    }
                }
            }
        }

testTriggerEnd:
        if (timingOffset < RENZOKUKEN_TRIGGER_WINDOW_END) {
            goto advanceSequence;
        }

        if (IsBattleGunbladeTriggerTimingSuccessful(state->triggerTiming) != 0) {
            state->successfulTriggerCount++;
        }

        SetBattleGunbladeTriggerResult(
            ++state->triggerIndex,
            state->triggerCount,
            state->triggerTiming,
            RENZOKUKEN_NOMINAL_END_TIMING
        );

        state->triggerTiming = RENZOKUKEN_TRIGGER_TIMING_UNRECORDED;

        if (state->triggerIndex >= state->triggerCount) {
            stateCursor->state = RENZOKUKEN_STATE_ENTER_ADVANCE;
        } else {
            stateCursor->state = RENZOKUKEN_STATE_SETUP_NEXT_TRIGGER;
        }

advanceSequence:
        dispatchState = RENZOKUKEN_STATE_ADVANCE;
        goto dispatch;

    case RENZOKUKEN_STATE_ADVANCE:
        state->subframePosition = (u16)state->subframePosition + 1;

        if (state->subframePosition >= RENZOKUKEN_THRESHOLD_SCALE) {
            state->subframePosition = RENZOKUKEN_THRESHOLD_SCALE - 1;
        }

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            state->subframePosition = 0;

            state->sequencePosition = (u16)state->sequencePosition + RENZOKUKEN_THRESHOLD_SCALE;
        }

        if (state->sequencePosition < state->sequenceLength * RENZOKUKEN_THRESHOLD_SCALE) {
            goto done;
        }
        dispatchState = RENZOKUKEN_STATE_START_END_DELAY;
        goto dispatch;

    case RENZOKUKEN_STATE_ENTER_ADVANCE:
        dispatchState = RENZOKUKEN_STATE_ADVANCE;
        stateCursor->state = dispatchState;
        goto dispatch;

    case RENZOKUKEN_STATE_START_END_DELAY:
        state->endDelay = RENZOKUKEN_END_DELAY;
        stateCursor->state = RENZOKUKEN_STATE_END_DELAY;

    case RENZOKUKEN_STATE_END_DELAY:
        if ((s16)(state->endDelay = (u16)state->endDelay - 1) > 0) {
            goto done;
        }
        dispatchState = RENZOKUKEN_STATE_PREPARE_FINISH;
        goto dispatch;

    case RENZOKUKEN_STATE_PREPARE_FINISH:
        if (g_battleLimitBreakInputUiEnabled != 0) {
            NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_SPECIAL_INPUT);
        }
        stateCursor->state = RENZOKUKEN_STATE_FINISH;
        goto done;

    case RENZOKUKEN_STATE_FINISH:
        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            if (g_battleLimitBreakInputUiEnabled != 0) {
                battleUiScratch->flags.masks.ui &= BATTLE_UI_LIMIT_BREAK_INPUT_RESTORE_MASK;
                battleUiScratch->battleUiMode = state->savedBattleUiMode;
                battleUiScratch->selectionIndex = state->savedSelectionIndex;
            }

            updateCallback.withTask = NULL;
            RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, NULL, NULL);

            SetBattleLimitBreakInputActive(0);
            dispatchState = RENZOKUKEN_STATE_DONE;
            stateCursor->state = dispatchState;
            goto dispatch;
        }
        goto waitForFinishFrame;

    case RENZOKUKEN_STATE_DONE:
    default:
        goto done;
    }

waitForFinishFrame:
    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

done:
    if (g_battleLimitBreakInputUiEnabled != 0) {
        SetBattleCursorPosition(0, 0, 0, BATTLE_UI_CURSOR_HIDE_BOTH);
    }
}

typedef union {
    TILE primitive;
    struct {
        u32 tag;
        u32 colorAndCommand;
    } words;
} BattleSolidTilePacket;

typedef struct {
    s16 left;
    s16 top;
    s16 right;
    s16 bottom;
} RenzokukenGaugeBorderBounds;

static inline BattleSolidTilePacket *GetBattleSolidTilePacket(u8 *packetCursor) {
    return (BattleSolidTilePacket *)packetCursor;
}

u8 *AppendRenzokukenGaugeBorder(P_TAG *orderingTable, u8 *packetCursor,
                                const RenzokukenGaugeBorderBounds *bounds, u32 colorAndCommand) {
    BattleSolidTilePacket *tile;

    tile = GetBattleSolidTilePacket(packetCursor);
    setTile(&tile->primitive);
    tile->words.colorAndCommand = colorAndCommand;
    tile->primitive.x0 = bounds->left;
    tile->primitive.y0 = bounds->top;
    tile->primitive.w = RENZOKUKEN_GAUGE_BORDER_WIDTH;
    tile->primitive.h = RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    addPrimFast(orderingTable, packetCursor);
    packetCursor = (u8 *)&tile[1];

    tile = GetBattleSolidTilePacket(packetCursor);
    setTile(&tile->primitive);
    tile->words.colorAndCommand = colorAndCommand;
    tile->primitive.x0 = bounds->left;
    tile->primitive.y0 = bounds->bottom;
    tile->primitive.w = RENZOKUKEN_GAUGE_BORDER_WIDTH;
    tile->primitive.h = RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    addPrimFast(orderingTable, packetCursor);
    packetCursor = (u8 *)&tile[1];

    tile = GetBattleSolidTilePacket(packetCursor);
    setTile(&tile->primitive);
    tile->words.colorAndCommand = colorAndCommand;
    tile->primitive.x0 = bounds->left;
    tile->primitive.y0 = bounds->top + RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    tile->primitive.w = RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    tile->primitive.h = RENZOKUKEN_GAUGE_BORDER_SIDE_HEIGHT;
    addPrimFast(orderingTable, packetCursor);
    packetCursor = (u8 *)&tile[1];

    tile = GetBattleSolidTilePacket(packetCursor);
    setTile(&tile->primitive);
    tile->words.colorAndCommand = colorAndCommand;
    tile->primitive.x0 = bounds->right;
    tile->primitive.y0 = bounds->top + RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    tile->primitive.w = RENZOKUKEN_GAUGE_BORDER_THICKNESS;
    tile->primitive.h = RENZOKUKEN_GAUGE_BORDER_SIDE_HEIGHT;
    addPrimFast(orderingTable, packetCursor);
    packetCursor = (u8 *)&tile[1];

    return packetCursor;
}

u8 *AppendRenzokukenGaugeBackground(P_TAG *orderingTable, u8 *packetCursor, const RECT *rect) {
    BattleSolidTilePacket *packet = (BattleSolidTilePacket *)packetCursor;

    setTile(&packet->primitive);
    packet->words.colorAndCommand = BATTLE_BLACK_TILE_COLOR_AND_COMMAND;
    packet->primitive.x0 = rect->x;
    packet->primitive.y0 = rect->y;
    packet->primitive.w = rect->w;
    packet->primitive.h = rect->h;
    addPrimFast(orderingTable, packet);
    return (u8 *)(packet + 1);
}

typedef union {
    union BattleUiDrawArea drawArea;
    RenzokukenGaugeBorderBounds border;
} RenzokukenPanelDimensions;

typedef struct {
    u32 tag;
    u32 drawMode;
    union {
        u32 colorCode;
        CVECTOR channels;
    } color;
    s16 x;
    s16 y;
    s16 w;
    s16 h;
} RenzokukenGaugeTilePacket;

typedef struct {
    u32 tag;
    u32 command;
} BattleDrawModePacket;

typedef struct {
    u32 tag;
    u32 drawMode;
    u32 color0;
    s16 x0;
    s16 y0;
    u32 color1;
    s16 x1;
    s16 y1;
    u32 color2;
    s16 x2;
    s16 y2;
    u32 color3;
    s16 x3;
    s16 y3;
} RenzokukenGaugeGradientPacket;

u8 *RenderRenzokukenTriggerGauge(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 taskState) {
    BattleRenzokukenGauge *gauge;
    RenzokukenGaugeTilePacket *tile;
    BattleDrawModePacket *resetMode;
    RenzokukenGaugeGradientPacket *quad;
    RenzokukenPanelDimensions panel;
    u32 drawMode;
    u32 panelColor;
    u32 fillColor;
    u32 markerColor;
    s32 triggerIndex;
    s32 triggerThreshold;
    s32 ticksUntilMarker;
    s32 triggerTiming;
    s32 triggerWindowActive;
    s32 scrollPosition;
    s32 triggerState;
    s32 markerX;
    s32 rightX;
    s32 bottomY;
    s32 markerY;
    s32 fadeCurveValue;
    s32 gradientPacketLength;
    u32 *orderingTableWords;

    drawMode = RENZOKUKEN_GAUGE_DRAW_MODE;
    panelColor = RENZOKUKEN_GAUGE_DEFAULT_PANEL_COLOR;
    gauge = &g_battleLimitBreakUiWorkspace.renzokuken;

    if (gauge->active == 0) {
        return packetCursor;
    }

    triggerTiming = gauge->triggerTimingOffset + RENZOKUKEN_MANUAL_TIMING_BONUS;
    triggerWindowActive = g_renzokukenTriggerWindowActive;

    orderingTableWords = (u32 *)orderingTable;
    orderingTable = (P_TAG *)&orderingTableWords[RENZOKUKEN_OT_BUCKET];

    battleUiScratch->iconClutOffset = 0;

    if (triggerWindowActive != 0) {
        if (triggerTiming >= RENZOKUKEN_TRIGGER_PROMPT_START) {
            panelColor = RENZOKUKEN_GAUGE_ALERT_PANEL_COLOR;

            battleUiScratch->iconId = ICON_TRIGGER;

            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, RENZOKUKEN_TRIGGER_PROMPT_X, RENZOKUKEN_MARKER_TOP);

            battleUiScratch->iconClutOffset = RENZOKUKEN_TRIGGER_HIGHLIGHT_CLUT;
        }
    }

    fillColor = 0;

    if (gauge->feedbackFramesRemaining != 0) {
        drawMode = RENZOKUKEN_GAUGE_DRAW_MODE;
        fillColor = gauge->feedbackColors[gauge->feedbackFramesRemaining];
    }

    battleUiScratch->iconId = ICON_VERTICAL_BAR;

    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, RENZOKUKEN_TARGET_LEFT_X, RENZOKUKEN_GAUGE_TOP);
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, RENZOKUKEN_TARGET_RIGHT_X, RENZOKUKEN_GAUGE_TOP);

    if (fillColor != 0) {
        tile = (RenzokukenGaugeTilePacket *)packetCursor;

        setlen(tile, RENZOKUKEN_TILE_LENGTH);

        tile->color.channels.cd = RENZOKUKEN_TILE_CODE;

        tile->x = RENZOKUKEN_TARGET_LEFT_X + 1;
        tile->y = RENZOKUKEN_GAUGE_TOP;
        tile->w = RENZOKUKEN_TARGET_RIGHT_X - RENZOKUKEN_TARGET_LEFT_X - 1;

        tile->drawMode = drawMode;
        tile->color.colorCode = fillColor;

        tile->h = RENZOKUKEN_GAUGE_HEIGHT;

        addPrimFast(orderingTable, tile);

        packetCursor = (u8 *)(tile + 1);
    }

    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);

    battleUiScratch->iconClutOffset = 0;

    markerY = RENZOKUKEN_MARKER_TOP;

    if (gauge->fadeProgress < ONE) {
        if (gauge->successfulTriggerCount != 0) {
            fadeCurveValue = gauge->fadeProgress / RENZOKUKEN_FADE_SCALE;
            fadeCurveValue = g_animCurveFadeOut[fadeCurveValue];

            if (gauge->successfulTriggerCount == gauge->triggerCount) {
                battleUiScratch->iconId = ICON_PERFECT;
            } else {
                battleUiScratch->iconId = gauge->successfulTriggerCount + ICON_HIT_COUNT_0;
            }

            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, ((fadeCurveValue * RENZOKUKEN_RESULT_TRAVEL) / RENZOKUKEN_FADE_SCALE) + RENZOKUKEN_TRIGGER_PROMPT_X, markerY);
        }
    }

    resetMode = (BattleDrawModePacket *)packetCursor;

    setlen(resetMode, RENZOKUKEN_DRAW_MODE_LENGTH);

    resetMode->command = RENZOKUKEN_GAUGE_RESET_DRAW_MODE;

    addPrimFast(orderingTable, resetMode);

    packetCursor = (u8 *)(resetMode + 1);

    triggerIndex = 0;

    if (gauge->triggerCount > 0) {
        drawMode = RENZOKUKEN_GAUGE_DRAW_MODE;

        gradientPacketLength = RENZOKUKEN_GRADIENT_LENGTH;

        bottomY = markerY + RENZOKUKEN_MARKER_HEIGHT;

        do {
            scrollPosition = gauge->sequencePosition + gauge->subframePosition;
            triggerThreshold = gauge->triggerThresholds[triggerIndex];
            triggerState = gauge->triggerHitFlags[triggerIndex];
            scrollPosition -= RENZOKUKEN_SCROLL_LEAD;
            ticksUntilMarker = triggerThreshold - scrollPosition;
            markerX = ticksUntilMarker * RENZOKUKEN_PIXEL_STEP + RENZOKUKEN_TARGET_RIGHT_X;
            if (ticksUntilMarker >= RENZOKUKEN_NEAR_DISTANCE) {
                fillColor = RENZOKUKEN_GAUGE_FAR_SECONDARY_COLOR;

                markerColor = RENZOKUKEN_GAUGE_FAR_PRIMARY_COLOR;
            } else {
                fillColor = RENZOKUKEN_GAUGE_NEAR_SECONDARY_COLOR;

                markerColor = RENZOKUKEN_GAUGE_NEAR_PRIMARY_COLOR;
            }

            if ((u32)(markerX + RENZOKUKEN_MARKER_LEFT_MARGIN) < RENZOKUKEN_MARKER_RIGHT_LIMIT + RENZOKUKEN_MARKER_LEFT_MARGIN) {
                if (triggerState == RENZOKUKEN_GAUGE_TRIGGER_NOT_HIT) {
                    rightX = markerX + RENZOKUKEN_MARKER_WIDTH;

                    quad = (RenzokukenGaugeGradientPacket *)packetCursor;

                    setlen(quad, gradientPacketLength);
                    quad->drawMode = drawMode;

                    quad->color0 = markerColor;
                    quad->color2 = markerColor;

                    quad->color1 = 0;
                    quad->color3 = 0;
                    quad->x0 = markerX;
                    quad->x2 = markerX;
                    quad->x1 = rightX;
                    quad->x3 = rightX;
                    quad->y0 = markerY;
                    quad->y1 = markerY;
                    quad->y2 = bottomY;
                    quad->y3 = bottomY;

                    addPrimFast(orderingTable, quad);

                    packetCursor = (u8 *)&quad[1];

                    rightX = markerX + RENZOKUKEN_TRAIL_WIDTH;

                    quad = (RenzokukenGaugeGradientPacket *)packetCursor;

                    setlen(quad, gradientPacketLength);
                    quad->drawMode = drawMode;

                    quad->color0 = fillColor;
                    quad->color2 = fillColor;

                    quad->color1 = 0;
                    quad->color3 = 0;
                    quad->x0 = markerX;
                    quad->x2 = markerX;
                    quad->x1 = rightX;
                    quad->x3 = rightX;
                    quad->y0 = markerY;
                    quad->y1 = markerY;
                    quad->y2 = bottomY;
                    quad->y3 = bottomY;

                    addPrimFast(orderingTable, quad);

                    packetCursor = (u8 *)&quad[1];
                }
            }

            triggerIndex++;
        } while (triggerIndex < gauge->triggerCount);
    }

    panel.drawArea.rect.x = RENZOKUKEN_GAUGE_CLIP_X;
    panel.drawArea.rect.y = RENZOKUKEN_GAUGE_TOP;
    panel.drawArea.rect.w = RENZOKUKEN_GAUGE_CLIP_WIDTH;
    panel.drawArea.rect.h = RENZOKUKEN_GAUGE_HEIGHT;

    packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &panel.drawArea);

    panel.border.left = RENZOKUKEN_GAUGE_BORDER_LEFT;
    panel.border.top = RENZOKUKEN_GAUGE_BORDER_TOP;
    panel.border.right = RENZOKUKEN_GAUGE_BORDER_RIGHT;
    panel.border.bottom = RENZOKUKEN_GAUGE_BORDER_BOTTOM;

    packetCursor = AppendRenzokukenGaugeBorder(orderingTable, packetCursor, &panel.border, panelColor);

    panel.drawArea.rect.x = RENZOKUKEN_GAUGE_BACKGROUND_X;
    panel.drawArea.rect.y = RENZOKUKEN_GAUGE_TOP;
    panel.drawArea.rect.w = RENZOKUKEN_GAUGE_BACKGROUND_WIDTH;
    panel.drawArea.rect.h = RENZOKUKEN_GAUGE_HEIGHT;

    packetCursor = AppendRenzokukenGaugeBackground(orderingTable, packetCursor, &panel.drawArea.rect);

    battleUiScratch->workRect.rect.x = RENZOKUKEN_WINDOW_X;
    battleUiScratch->workRect.rect.y = RENZOKUKEN_WINDOW_Y;
    battleUiScratch->workRect.rect.w = RENZOKUKEN_WINDOW_WIDTH;

    battleUiScratch->frame.fields.windowBackgroundOffset = 0;

    battleUiScratch->workRect.rect.h = RENZOKUKEN_WINDOW_HEIGHT;

    return AppendAnimatedBattleUiWindow(orderingTable, packetCursor, ONE, ICON_SPECIAL);
}

void InitializeRenzokukenTriggerSequence(const BattleRenzokukenSequence *sequence) {
    BattleRenzokukenGauge *gauge;
    s16 *triggerCursor;
    s32 cumulativeFrames;
    s32 sequenceLength;
    s32 remainingIndex;
    s32 interval;
    s32 firstInterval;
    const u8 *sequenceCursor;

    gauge = &g_battleLimitBreakUiWorkspace.renzokuken;
    triggerCursor = gauge->triggerThresholds;
    cumulativeFrames = 0;
    sequenceLength = cumulativeFrames;
    gauge->triggerIndex = 0;

    sequenceCursor = &sequence->triggerCount;
    gauge->triggerCount = *sequenceCursor;
    remainingIndex = gauge->triggerCount;
    sequenceCursor = sequence->intervalFrames;
    firstInterval = 1;

    while (remainingIndex >= 0) {
        interval = *sequenceCursor++;

        if (firstInterval != 0) {
            interval += RENZOKUKEN_FIRST_INTERVAL_BONUS;
            firstInterval = 0;
        }

        if (remainingIndex == 0 && interval > RENZOKUKEN_FINAL_INTERVAL_MAX) {
            interval = RENZOKUKEN_FINAL_INTERVAL_MAX;
        }

        cumulativeFrames += interval;
        *triggerCursor++ = cumulativeFrames * RENZOKUKEN_THRESHOLD_SCALE - RENZOKUKEN_THRESHOLD_OFFSET;
        sequenceLength += interval;
        remainingIndex--;
    }

    gauge->sequenceLength = sequenceLength;

    triggerCursor = gauge->triggerHitFlags;
    remainingIndex = RENZOKUKEN_TRIGGER_CAPACITY - 1;
    do {
        *triggerCursor = RENZOKUKEN_GAUGE_TRIGGER_NOT_HIT;
        remainingIndex--;
        triggerCursor++;
    } while (remainingIndex >= 0);

    gauge->feedbackFramesRemaining = 0;
    gauge->successfulTriggerCount = 0;
    gauge->fadeProgress = RENZOKUKEN_FADE_INITIAL;
}

void InitializeRenzokukenTriggerGauge(s32 gaugeRequested) {
    BattleRenzokukenGauge *state;
    BattleUiScratch *savedScratch;
    s32 colorIndex;
    s32 intensity;
    s32 greenAndCode;
    s32 packedColor;
    u8 savedBattleUiMode;
    u8 savedSelectionIndex;
    u16 uiFlags;
    union BattleUiTaskUpdate updateCallback;

    state = &g_battleLimitBreakUiWorkspace.renzokuken;
    state->sequencePosition = 0;
    state->subframePosition = 0;
    g_renzokukenVibrationCount = 0;
    if ((g_gameState.mainData.limitBreakOptionFlags &
         (RENZOKUKEN_OPTION_AUTO_TRIGGER | RENZOKUKEN_OPTION_HIDE_TRIGGER_GAUGE)) != 0) {
        gaugeRequested = 0;
    }
    SetBattleLimitBreakInputUiEnabled(gaugeRequested);
    state->state = RENZOKUKEN_STATE_INIT;
    SetBattleLimitBreakInputActive(1);
    EnterCriticalSection();

    BATTLE_UI_SAVE_GP(savedScratch);
    battleUiScratch = (BattleUiScratch *)BATTLE_SCRATCHPAD_BASE;
    battleUiScratch = &((BattleScratchpadLayout *)battleUiScratch)->ui;
    colorIndex = 0;
    if (gaugeRequested != 0) {
        BattleUiScratch *scratch;

        for (; colorIndex < RENZOKUKEN_FEEDBACK_COLOR_COUNT; colorIndex++) {
            intensity = colorIndex * RENZOKUKEN_FEEDBACK_COLOR_STEP;
            packedColor = intensity << 16;
            greenAndCode = (intensity << 8) | RENZOKUKEN_FEEDBACK_TILE_CODE;
            packedColor |= greenAndCode;
            intensity |= packedColor;
            state->feedbackColors[colorIndex] = intensity;
        }
        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        savedBattleUiMode = scratch->battleUiMode;
        savedSelectionIndex = scratch->selectionIndex;
        uiFlags = scratch->flags.masks.ui;
        scratch->battleUiMode = BATTLE_UI_MODE_LIMIT_BREAK_INPUT;
        scratch->selectionIndex = RENZOKUKEN_SELECTION_ARMED;
        state->active = 0;
        uiFlags |= BATTLE_UI_LIMIT_BREAK_INPUT_FLAGS;
        state->savedBattleUiMode = savedBattleUiMode;
        state->savedSelectionIndex = savedSelectionIndex;
        scratch->flags.masks.ui = uiFlags;
        updateCallback.withoutTask = UpdateRenzokukenTriggerGauge;
        RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, RenderRenzokukenTriggerGauge, NULL);
        SetBattleUiTaskState(BATTLE_UI_TASK_SPECIAL_INPUT, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
    } else {
        BattleUiScratch *scratch;

        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        scratch->flags.masks.ui &= BATTLE_UI_LIMIT_BREAK_INPUT_RESTORE_MASK;
        updateCallback.withoutTask = UpdateRenzokukenTriggerGauge;
        RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, NULL, NULL);
    }
    ExitCriticalSection();
    UpdateRenzokukenTriggerGauge();
    BATTLE_UI_RESTORE_GP(savedScratch);
}

void PlayQueuedBattleVibrations(void) {
    s32 remainingPatternCount;

    EnterCriticalSection();
    remainingPatternCount = g_renzokukenVibrationCount;
    if (remainingPatternCount != 0) {
        if (remainingPatternCount > 0) {
            do {
                s32 patternIndex = g_renzokukenVibrationQueue[remainingPatternCount - 1];

                remainingPatternCount--;
                startVibration(g_battleVibrationPatternTable, patternIndex, RENZOKUKEN_VIBRATION_PRIORITY);
                ClearRenzokukenVibrationQueue();
            } while (remainingPatternCount > 0);
        }
    }
    ExitCriticalSection();
}

void ResetBattleLimitBreakInputFlags(void) {
    SetBattleLimitBreakInputActive(0);
    g_battleLimitBreakInputUiEnabled = 0;
}

s32 func_800DDF90(void) {
    return 0x20;
}


void UpdateDuelInputHistory(union BattleLimitBreakUiWorkspace *workspace) {
    s32 pressedButtons;
    s32 pressedDirections;
    s32 duelInput;
    s32 historyIndex;

    pressedButtons = GetNewlyPressedButtons(BATTLE_CONTROLLER_INDEX, 0);
    pressedDirections = battleUiScratch->input.masks.pressed & DUEL_DPAD_MASK;
    duelInput = pressedDirections | (pressedButtons & DUEL_BUTTON_MASK);

    if (duelInput != 0) {
        historyIndex = (workspace->duel.inputHistoryIndex + 1) & DUEL_INPUT_HISTORY_INDEX_MASK;
        workspace->duel.inputHistory[historyIndex] = duelInput;
        workspace->duel.inputHistoryIndex = historyIndex;
        sendSpuCommand(DUEL_INPUT_SOUND);
    }
}

s32 FindMatchingDuelMoveChoice(union BattleLimitBreakUiWorkspace *workspace) {
    const DuelEntry *moveTable;
    const u16 *lastPatternInput;
    const u16 *history;
    s32 matchedChoice;
    s32 choiceIndex;
    s32 remainingInputs;
    s32 historyIndex;
    s32 patternTerminator;
    s32 patternValue;
    s32 inputValue;
    s32 reverseInputIndex;

    moveTable = g_kernel.duel;
    history = workspace->duel.inputHistory;
    matchedChoice = DUEL_NO_MATCHING_MOVE_CHOICE;
    choiceIndex = 0;

    do {
        remainingInputs = DUEL_COMMAND_INPUT_COUNT;
        lastPatternInput = &moveTable[workspace->duel.packedMoveChoices[choiceIndex] &
                                      ~(DUEL_MOVE_FINISHER | DUEL_MOVE_UNAVAILABLE)]
                                .buttons[DUEL_COMMAND_INPUT_COUNT - 1];

        if (*lastPatternInput == DUEL_COMMAND_UNUSED_INPUT) {
            patternTerminator = DUEL_COMMAND_UNUSED_INPUT;
            do {
                lastPatternInput--;
                remainingInputs--;
            } while (*lastPatternInput == patternTerminator);
        }
        historyIndex = workspace->duel.inputHistoryIndex;
        reverseInputIndex = 0;
        while (remainingInputs > 0) {
            patternValue = lastPatternInput[-reverseInputIndex];
            inputValue = history[historyIndex];
            patternValue &= DUEL_INPUT_PATTERN_BUTTON_MASK;
            if (inputValue != patternValue) {
                break;
            }
            historyIndex = (historyIndex - 1) & DUEL_INPUT_HISTORY_INDEX_MASK;
            remainingInputs--;
            reverseInputIndex++;
        }
        if (remainingInputs == 0) {
            matchedChoice = choiceIndex;
            break;
        }
        choiceIndex++;
    } while (choiceIndex < DUEL_MOVE_CHOICE_COUNT);
    return matchedChoice;
}

/* Preserve the retail auto-selection buckets, including their rounding at the upper end. */
static void UpdateDuelLimitBreak(BattleUiTask *task) {
    union BattleUiTaskUpdate updateCallback;
    union BattleLimitBreakUiWorkspace *workspace;
    u8 *currentState;
    s32 selectedChoice;
    s32 dispatchState;
    s32 availableCount;
    s32 choiceIndex;
    s32 selectedDescriptor;
    s32 isFinisher;
    s32 sequenceIndex;
    u8 availableChoices[DUEL_MOVE_CHOICE_COUNT];

    selectedChoice = DUEL_NO_MATCHING_MOVE_CHOICE;
    workspace = &g_battleLimitBreakUiWorkspace;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        workspace->duel.frameAdvanceGrace = DUEL_FRAME_ADVANCE_GRACE;
    } else if (workspace->duel.frameAdvanceGrace != 0) {
        workspace->duel.frameAdvanceGrace--;
    }

    workspace = &g_battleLimitBreakUiWorkspace;
    currentState = &workspace->duel.state;
    dispatchState = workspace->duel.state;

dispatch:
    switch ((u8)dispatchState) {
    case DUEL_STATE_INIT:
        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            *currentState = DUEL_STATE_SETUP_SCALE;
        }
        break;

    case DUEL_STATE_SETUP_SCALE:
        workspace->duel.transitionProgress = DUEL_TRANSITION_STEP;
        *currentState = DUEL_STATE_INCREASE_SCALE;
        break;

    case DUEL_STATE_INCREASE_SCALE:
        workspace->duel.transitionProgress += DUEL_TRANSITION_STEP;

        if (workspace->duel.transitionProgress >= DUEL_TRANSITION_COMPLETE) {
            workspace->duel.transitionProgress = DUEL_TRANSITION_COMPLETE;
            *currentState = DUEL_STATE_SETUP_TIMER;
        }
        break;

    case DUEL_STATE_SETUP_TIMER:
        workspace->duel.stateTimer = DUEL_SELECTION_TIMER_START;
        *currentState = DUEL_STATE_PROCESS_INPUT;

    case DUEL_STATE_PROCESS_INPUT:
        if (workspace->duel.frameAdvanceGrace != 0) {
            workspace->duel.remainingTime--;

            if (workspace->duel.remainingTime <= 0) {
                dispatchState = DUEL_STATE_TIMEOUT;
                goto dispatch;
            }

            workspace->duel.stateTimer--;
        }

        if (workspace->duel.stateTimer == DUEL_AUTO_SELECTION_THRESHOLD) {
            if ((g_gameState.mainData.limitBreakOptionFlags & DUEL_OPTION_AUTO_INPUT) != 0) {
                dispatchState = DUEL_STATE_AUTO_SELECT_MOVE;
                goto dispatch;
            }
        } else {
            if ((g_gameState.mainData.limitBreakOptionFlags & DUEL_OPTION_AUTO_INPUT) != 0) {
                selectedChoice = DUEL_NO_MATCHING_MOVE_CHOICE;
                goto check_move_choice;
            }
        }

        UpdateDuelInputHistory(workspace);
        selectedChoice = FindMatchingDuelMoveChoice(workspace);

check_move_choice:
        if (selectedChoice < 0) {
            break;
        }

        dispatchState = DUEL_STATE_ACCEPT_INPUT;
        goto dispatch;

    case DUEL_STATE_AUTO_SELECT_MOVE:
        availableCount = 0;
        choiceIndex = 0;

        do {
            if ((workspace->duel.packedMoveChoices[choiceIndex] & DUEL_MOVE_UNAVAILABLE) == 0) {
                availableChoices[availableCount] = choiceIndex;
                availableCount++;
            }

            choiceIndex++;
        } while (choiceIndex < DUEL_MOVE_CHOICE_COUNT);

        selectedChoice = 0;

        if (availableCount != 0) {
            selectedChoice = NextBattleUiRandom() / (BATTLE_UI_RANDOM_MODULUS / availableCount);
            selectedChoice = availableChoices[selectedChoice];
        }

        sendSpuCommand(DUEL_CONFIRM_SOUND);

        isFinisher = workspace->duel.packedMoveChoices[selectedChoice];
        sequenceIndex = workspace->duel.choiceSequenceIds[selectedChoice];
        isFinisher &= DUEL_MOVE_FINISHER;

        goto execute_move;

    case DUEL_STATE_ACCEPT_INPUT:
        sendSpuCommand(DUEL_CONFIRM_SOUND);

        if (selectedChoice == BATTLE_DUEL_INPUT_END) {
            sequenceIndex = BATTLE_DUEL_INPUT_END;
            isFinisher = 1;
            goto execute_move;
        }

        selectedDescriptor = workspace->duel.packedMoveChoices[selectedChoice];
        sequenceIndex = workspace->duel.choiceSequenceIds[selectedChoice];
        isFinisher = selectedDescriptor & DUEL_MOVE_FINISHER;

execute_move:
        SetPendingDuelSequence(sequenceIndex);

        if (isFinisher != 0) {
            dispatchState = DUEL_STATE_BEGIN_FINISH;
        } else {
            dispatchState = DUEL_STATE_HIDE_CHOICES;
        }

        goto dispatch;

    case DUEL_STATE_TIMEOUT:
        sendSpuCommand(DUEL_TIMEOUT_SOUND);
        SetPendingDuelSequence(BATTLE_DUEL_INPUT_END);

        dispatchState = DUEL_STATE_BEGIN_FINISH;
        goto dispatch;

    case DUEL_STATE_HIDE_CHOICES:
        workspace->duel.transitionProgress = 0;
        *currentState = DUEL_STATE_WAIT_FOR_NEXT_MOVE;
        break;

    case DUEL_STATE_WAIT_FOR_NEXT_MOVE:
        break;

    case DUEL_STATE_BEGIN_FINISH:
        *currentState = DUEL_STATE_WAIT_FINISH;
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        QueueBattleUiTaskDeactivation(BATTLE_UI_TASK_SPECIAL_INPUT);
        break;

    case DUEL_STATE_WAIT_FINISH:
        workspace->duel.transitionProgress = 0;

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            workspace->duel.stateTimer = DUEL_FINISH_DELAY;
            *currentState = DUEL_STATE_FINISH;
        }
        break;

    case DUEL_STATE_FINISH:
        workspace->duel.stateTimer--;

        if (workspace->duel.stateTimer >= 0) {
            break;
        }

        if (battleUiScratch->frame.fields.frameAdvanced != 0) {
            battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_HIDE_STANDARD_HUD;

            updateCallback.withTask = NULL;
            RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, NULL, NULL);
            SetBattleLimitBreakInputUiEnabled(0);
            SetBattleLimitBreakInputActive(0);
        }
        break;
    }
}

u8 *RenderDuelSecondsDigit(P_TAG *orderingTable, u8 *packetCursor, s32 originX, s32 originY) {
    DuelDigitPacket *packet = (DuelDigitPacket *)packetCursor;
    DuelDigitIconCursor cursor;
    u32 packedWord;
    u32 packetWord;
    u32 rgb;
    s32 iconIndexOrCellCount;
    u16 width;
    u16 height;
    s32 maskOrLeftX;
    s32 drawY;
    s32 rightX;
    s32 scaledHeight;
    u16 leftU;
    u16 topV;
    u8 rightU;
    u8 bottomV;

    cursor.bytes = (const u8 *)&g_iconTable;
    rgb = battleUiScratch->spriteColorCode;
    rgb &= ~COLOUR_WORD_CODE;
    iconIndexOrCellCount = battleUiScratch->iconId;
    packedWord = g_iconTable.descriptors[(u16)iconIndexOrCellCount];
    iconIndexOrCellCount = packedWord >> DUEL_DIGIT_CELL_COUNT_SHIFT;
    packedWord &= DUEL_DIGIT_CELL_OFFSET_MASK;
    cursor.cells = (const IconCell *)&cursor.bytes[packedWord];

    for (; iconIndexOrCellCount > 0; packet++, cursor.cells++, iconIndexOrCellCount--) {
        packedWord = cursor.cells->texInfo;
        maskOrLeftX = ICON_UVCLUT_MASK;
        packetWord = packedWord & maskOrLeftX;
        packetWord += getClut(ICON_CLUT_X, ICON_CLUT_Y) << 16;
        leftU = packetWord & 0xFF;
        topV = (packetWord >> 8) & 0xFF;
        packet->sprite.words.uvClut = packetWord;

        packetWord = packedWord >> ICON_ABR_SHIFT;
        packetWord <<= DUEL_DIGIT_TPAGE_ABR_SHIFT;
        KEEP_ALIVE(packetWord);

        packetWord = DUEL_DIGIT_POLY_FT4_CODE;
        packetWord |= rgb;
        setlen(packet, DUEL_DIGIT_POLY_FT4_LENGTH);
        packet->sprite.quad.tpage = getTPage(0, 0, ICON_TPAGE_X, ICON_TPAGE_Y);
        packet->sprite.words.colorCode = packetWord;

        packedWord = cursor.cells->metrics;
        packetWord = packedWord >> 16;
        width = packedWord & 0xFF;
        height = packetWord & 0xFF;
        packetWord = (s8)(packedWord >> 24);
        packedWord <<= 16;
        packedWord = (s8)(packedWord >> 24);

        maskOrLeftX = originX + (s32)packedWord;
        drawY = originY + (s32)packetWord;
        rightX = maskOrLeftX + (width << DUEL_DIGIT_SCALE_SHIFT);
        rightX -= 1;
        scaledHeight = height << DUEL_DIGIT_SCALE_SHIFT;
        rightU = leftU + width;
        bottomV = topV + height;

        packet->vertices.topLeft.x = maskOrLeftX;
        packet->sprite.quad.x2 = maskOrLeftX;
        packet->vertices.topRight = (DuelDigitVertex){ .x = rightX };
        packet->vertices.topLeft.xy.vy = drawY;
        packet->vertices.topRight.xy.vy = drawY;

        drawY += scaledHeight;
        packet->sprite.quad.y2 = drawY;
        packet->sprite.quad.x3 = rightX;
        packet->sprite.quad.y3 = drawY;

        packet->sprite.quad.u1 = rightU;
        packet->sprite.quad.v1 = topV;
        packet->sprite.quad.u2 = leftU;
        packet->sprite.quad.v2 = bottomV;
        packet->sprite.quad.u3 = rightU;
        packet->sprite.quad.v3 = bottomV;

        addPrimFast(orderingTable, packet);
    }

    packetCursor = (u8 *)packet;
    return packetCursor;
}

u8 *RenderDuelCountdownTimer(P_TAG *timerOrderingTable, P_TAG *hudOrderingTable, u8 *packetCursor, s32 remainingFrames) {
    u8 digits[16];
    u8 *visibleDigits;
    s32 fractionalFrames = remainingFrames;
    s32 seconds;
    s32 hundredths;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_TIME;
    packetCursor = RenderBattleUiIcon(timerOrderingTable, packetCursor, DUEL_TIMER_LABEL_X, DUEL_TIMER_LABEL_Y);

    seconds = fractionalFrames / DUEL_TIMER_FRAMES_PER_SECOND;
    fractionalFrames -= seconds * DUEL_TIMER_FRAMES_PER_SECOND;
    hundredths = (fractionalFrames * DUEL_TIMER_HUNDREDTHS_SCALE) / DUEL_TIMER_FRAMES_PER_SECOND;
    if (seconds < DUEL_TIMER_WARNING_SECONDS) {
        if ((battleUiScratch->frameCounter & DUEL_TIMER_FLASH_FRAME_MASK) != 0) {
            battleUiScratch->spriteColorCode = DUEL_TIMER_WARNING_COLOR;
        }
    }

    intToDecStringShort(seconds, digits, ICON_BIG_DIGIT_0);
    battleUiScratch->iconId = digits[DUEL_TIMER_TENS_INDEX];
    battleUiScratch->iconClutOffset = 0;
    packetCursor = RenderDuelSecondsDigit(timerOrderingTable, packetCursor, DUEL_TIMER_SECONDS_TENS_X, DUEL_TIMER_SECONDS_Y);
    visibleDigits = &digits[DUEL_TIMER_TENS_INDEX];
    battleUiScratch->iconId = visibleDigits[1];
    packetCursor = RenderDuelSecondsDigit(timerOrderingTable, packetCursor, DUEL_TIMER_SECONDS_ONES_X, DUEL_TIMER_SECONDS_Y);

    intToDecStringShort(hundredths, digits, ICON_BIG_DIGIT_0);
    battleUiScratch->iconId = digits[DUEL_TIMER_TENS_INDEX];
    packetCursor = RenderBattleUiIcon(timerOrderingTable, packetCursor, DUEL_TIMER_HUNDREDTHS_TENS_X, DUEL_TIMER_HUNDREDTHS_Y);
    battleUiScratch->iconId = visibleDigits[1];
    packetCursor = RenderBattleUiIcon(timerOrderingTable, packetCursor, DUEL_TIMER_HUNDREDTHS_ONES_X, DUEL_TIMER_HUNDREDTHS_Y);

    battleUiScratch->iconClutOffset = 0;
    packetCursor = RestoreBattlePartyHudRowStrips(hudOrderingTable, packetCursor, DUEL_TIMER_RESTORE_STRIP_X,
                                                   DUEL_TIMER_RESTORE_STRIP_WIDTH);
    battleUiScratch->spriteColorCode = DUEL_TIMER_DEFAULT_COLOR;
    return packetCursor;
}

u8 *RenderDuelMoveSelectionMenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    u8 *choiceDescriptor;
    P_TAG *menuOrderingTable;
    u8 *nextPacket;
    P_TAG *hudOrderingTable;
    u8 *moveName;
    union BattleLimitBreakUiWorkspace *workspace;
    s32 moveNamePalette;
    s32 commandIconX;
    s32 choiceY;
    s32 choiceIndex;
    s32 commandIndex;
    s32 panelX;
    s32 savedCommandX;
    union BattleLimitBreakUiWorkspace *menuWorkspace;
    u8 descriptor;
    u32 *orderingTableWords = (u32 *)orderingTable;

    hudOrderingTable = orderingTable;
    menuOrderingTable = (P_TAG *)&orderingTableWords[DUEL_MENU_ORDERING_TABLE_BUCKET];
    panelX = DUEL_PANEL_X;
    nextPacket = AddBattleDrawAreaPacket(menuOrderingTable, packetCursor);
    menuWorkspace = &g_battleLimitBreakUiWorkspace;
    workspace = menuWorkspace;
    if (workspace->duel.transitionProgress != 0) {
        choiceDescriptor = menuWorkspace->duel.packedMoveChoices;
        choiceY = DUEL_FIRST_CHOICE_Y;
        choiceIndex = 0;
        workspace = menuWorkspace;
        do {
            moveNamePalette = BATTLE_COMMAND_TEXT_NORMAL;
            descriptor = *choiceDescriptor++;
            if ((descriptor & DUEL_MOVE_UNAVAILABLE) == 0) {
                moveName = getDuelName(descriptor & DUEL_MOVE_ID_MASK);
                if ((descriptor & DUEL_MOVE_FINISHER) != 0) {
                    moveNamePalette = DUEL_FINISHER_TEXT_PALETTE;
                }
                nextPacket = (u8 *)drawDecodedText(menuOrderingTable, (TSPRT *)nextPacket,
                                                    panelX + DUEL_MOVE_NAME_X_OFFSET, choiceY, moveName, moveNamePalette);
                commandIconX = panelX + DUEL_COMMAND_X_OFFSET;
                commandIndex = 0;
                battleUiScratch->iconClutOffset = 0;
                do {
                    battleUiScratch->iconId = workspace->duel.choiceCommandIcons[choiceIndex][commandIndex];
                    nextPacket = RenderBattleUiIcon(menuOrderingTable, nextPacket, commandIconX, choiceY);
                    if (workspace->duel.choiceCommandIcons[choiceIndex][commandIndex] != ICON_BLANK && commandIndex > 0) {
                        battleUiScratch->iconId = ICON_DOT;
                        savedCommandX = commandIconX;
                        commandIconX -= DUEL_COMMAND_SEPARATOR_OFFSET;
                        nextPacket = RenderBattleUiIcon(menuOrderingTable, nextPacket, commandIconX, choiceY);
                        commandIconX = savedCommandX;
                    }
                    commandIndex++;
                    commandIconX += DUEL_COMMAND_X_STEP;
                } while (commandIndex < DUEL_COMMAND_INPUT_COUNT);
                choiceY += DUEL_CHOICE_Y_STEP;
            }
            choiceIndex++;
        } while (choiceIndex < DUEL_MOVE_CHOICE_COUNT);

        battleUiScratch->workRect.rect.x = DUEL_PANEL_X;
        battleUiScratch->workRect.rect.y = DUEL_PANEL_Y;
        battleUiScratch->workRect.rect.w = DUEL_PANEL_WIDTH;
        battleUiScratch->workRect.rect.h = DUEL_PANEL_HEIGHT;
        workspace = menuWorkspace;
        battleUiScratch->frame.fields.windowBackgroundOffset = 0;
        nextPacket = AppendAnimatedBattleUiWindow(menuOrderingTable, nextPacket, workspace->duel.transitionProgress, ICON_SPECIAL);
    }

    return RenderDuelCountdownTimer(menuOrderingTable, hudOrderingTable, nextPacket, menuWorkspace->duel.remainingTime);
}

static inline s32 FindNthDuelButtonBit(u32 mask, s32 ordinal) {
    s32 bitIndex;

    for (bitIndex = 0; bitIndex < DUEL_PAD_BIT_COUNT; bitIndex++) {
        if (mask & (1U << bitIndex)) {
            if (ordinal == 0) {
                return bitIndex;
            }
            ordinal--;
        }
    }
    return 0;
}

static void BuildDuelMoveChoices(union BattleLimitBreakUiWorkspace *workspace, s32 duelSequenceIndex) {
    s32 learnedMoves = g_gameState.mainData.limitBreaks.zellLimits;
    const DuelEntry *moveTable = g_kernel.duel;
    const DuelSequence *sequenceTable = g_kernel.duelParams;
    const u8 *nextSequence = sequenceTable[duelSequenceIndex].nextSequence;
    const u16 *buttons;
    s32 choiceIndex;
    s32 inputIndex;
    s32 nextSequenceId;
    s32 moveId;
    s32 descriptor;
    u16 finisher;
    u16 button;

    for (choiceIndex = 0; choiceIndex < DUEL_MOVE_CHOICE_COUNT; choiceIndex++) {
        nextSequenceId = *nextSequence++;
        moveId = sequenceTable[nextSequenceId].startMove;
        workspace->duel.choiceSequenceIds[choiceIndex] = nextSequenceId;

        buttons = moveTable[moveId].buttons;
        finisher = buttons[0] & DUEL_COMMAND_FINISHER_FLAG;

        for (inputIndex = 0; inputIndex < DUEL_COMMAND_INPUT_COUNT; inputIndex++) {
            button = *buttons++;
            if (button != DUEL_COMMAND_UNUSED_INPUT) {
                workspace->duel.choiceCommandIcons[choiceIndex][inputIndex] =
                    ICON_BUTTON_L2 +
                    FindNthDuelButtonBit(button & DUEL_INPUT_PATTERN_BUTTON_MASK, 0);
            } else {
                workspace->duel.choiceCommandIcons[choiceIndex][inputIndex] = ICON_BLANK;
            }
        }

        descriptor = moveId;
        if (finisher) {
            descriptor |= DUEL_MOVE_FINISHER;
        }
        if (((learnedMoves >> moveId) & 1) == 0) {
            descriptor |= DUEL_MOVE_UNAVAILABLE;
        }
        workspace->duel.packedMoveChoices[choiceIndex] = descriptor;
    }

    workspace->duel.inputHistoryIndex = 0;
    for (choiceIndex = DUEL_INPUT_HISTORY_CAPACITY - 1; choiceIndex >= 0; choiceIndex--) {
        workspace->duel.inputHistory[choiceIndex] = 0;
    }
    workspace->duel.state = DUEL_STATE_INIT;
    workspace->duel.sequenceIndex = duelSequenceIndex;
    workspace->duel.unk30 = 1;
}


void RefreshDuelMoveChoices(s32 duelSequenceIndex) {
    union BattleLimitBreakUiWorkspace *workspace = &g_battleLimitBreakUiWorkspace;
    EnterCriticalSection();
    BuildDuelMoveChoices(workspace, duelSequenceIndex);
    ExitCriticalSection();
}

void InitializeDuelLimitBreak(s32 sequenceIndex, s32 timerUnits) {
    union BattleUiTaskUpdate updateCallback;
    union BattleLimitBreakUiWorkspace *workspace;
    BattleUiScratch *scratch;

    workspace = &g_battleLimitBreakUiWorkspace;
    BuildDuelMoveChoices(workspace, sequenceIndex);

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    timerUnits *= DUEL_TIMER_FRAMES_PER_UNIT;
    g_battleLimitBreakUiWorkspace.duel.remainingTime = timerUnits;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_HIDE_STANDARD_HUD;
    SetBattleLimitBreakInputUiEnabled(1);
    SetBattleLimitBreakInputActive(1);

    workspace->duel.unk17 = 0;
    workspace->duel.transitionProgress = 0;
    updateCallback.withTask = UpdateDuelLimitBreak;
    RegisterBattleUiTask(BATTLE_UI_TASK_SPECIAL_INPUT, updateCallback, RenderDuelMoveSelectionMenu, NULL);
    SetBattleUiTaskState(BATTLE_UI_TASK_SPECIAL_INPUT, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);
}

u8 *RenderBattlePageNavigationIndicators(P_TAG *orderingTable, u8 *packetCursor, s32 pageNavigationOffset) {
    s32 windowWidth;
    s32 windowBottom;
    s32 windowX;
    s32 pageIndex;
    s16 windowHeight;

    if (battleUiScratch->submenuPageCount < BATTLE_PAGE_NAV_MIN_PAGES) {
        return packetCursor;
    }

    if ((battleUiScratch->frameCounter >> BATTLE_PAGE_NAV_BLINK_SHIFT) & BATTLE_PAGE_NAV_BLINK_MASK) {
        battleUiScratch->iconClutOffset = 0;
    } else {
        battleUiScratch->iconClutOffset = BATTLE_PAGE_NAV_BLINK_CLUT_OFFSET;
    }

    windowBottom = battleUiScratch->workRect.rect.y;
    battleUiScratch->iconId = ICON_ARROW_LEFT;
    windowHeight = battleUiScratch->workRect.rect.h;
    windowX = battleUiScratch->workRect.rect.x;
    pageIndex = battleUiScratch->submenuPageIndex;
    windowWidth = battleUiScratch->workRect.rect.w;
    windowBottom += windowHeight;

    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX + BATTLE_PAGE_NAV_LEFT_INSET,
                                      windowBottom - BATTLE_PAGE_NAV_BOTTOM_INSET);
    battleUiScratch->iconId = ICON_ARROW_RIGHT;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, windowX + windowWidth - BATTLE_PAGE_NAV_RIGHT_INSET,
                                      windowBottom - BATTLE_PAGE_NAV_BOTTOM_INSET);

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_PAGE;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor,
                                      windowX + pageNavigationOffset + BATTLE_PAGE_NAV_LABEL_OFFSET,
                                      battleUiScratch->workRect.rect.y);

    battleUiScratch->iconId = ICON_SMALL_DIGIT_1 + pageIndex;
    return RenderBattleUiIcon(orderingTable, packetCursor,
                              windowX + pageNavigationOffset + BATTLE_PAGE_NAV_DIGIT_OFFSET,
                              battleUiScratch->workRect.rect.y);
}

u8 *RenderBattleSelectionNotice(P_TAG *orderingTable, u8 *packetCursor, s32 windowX, s32 windowWidth) {
    RECT savedWorkRect;
    u8 *noticeText;

    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_SELECTION_NOTICE_BACKGROUND_OFFSET;
    savedWorkRect = ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->workRect.rect;
    battleUiScratch->workRect.rect.y = BATTLE_SELECTION_NOTICE_WINDOW_Y;
    battleUiScratch->workRect.rect.x = windowX;
    battleUiScratch->workRect.rect.w = windowWidth;
    battleUiScratch->workRect.rect.h = BATTLE_SELECTION_NOTICE_WINDOW_HEIGHT;

    packetCursor = (noticeText = getMenuString(BATTLE_SELECTION_NOTICE_STRING_ID),
                    DrawBattleGlyphText(orderingTable, packetCursor,
                                      windowX + BATTLE_SELECTION_NOTICE_TEXT_INSET,
                                      BATTLE_SELECTION_NOTICE_WINDOW_Y + BATTLE_SELECTION_NOTICE_TEXT_INSET,
                                      noticeText, BATTLE_COMMAND_TEXT_NORMAL));
    packetCursor = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, BATTLE_SELECTION_NOTICE_FULL_PROGRESS, ICON_NOTICE);
    battleUiScratch->workRect.rect = savedWorkRect;
    return packetCursor;
}

u8 *RenderBattleSubmenuPageTransition(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context,
                 BattleSubmenuRowRenderer renderRow, BattleSubmenuHeaderRenderer renderHeader) {
    s32 clipRight;
    BattleSubmenuHeaderRenderer headerRenderer;
    BattleSubmenuRowRenderer rowRenderer;
    RECT rect;
    s32 transitionProgress;
    s32 dividerSide;
    s32 rightClipX;
    s32 slidePosition;
    s32 slideOffset;
    s32 windowX;
    s32 pageNumber;
    s32 entryIndex;
    s32 rightEntryIndex;
    s32 rowIndex;
    u32 drawAreaTopLeft;
    u32 drawAreaBottomRight;

    slidePosition = battleUiScratch->submenuPageTransition;
    slideOffset = 0;
    dividerSide = 0;
    transitionProgress = battleUiScratch->submenuWindowProgress;
    windowX = battleUiScratch->workRect.rect.x;

    if (transitionProgress == 0) {
        return packetCursor;
    }

    if (transitionProgress < ONE) {
        packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);
    }

    headerRenderer = renderHeader;
    rowRenderer = renderRow;

    if (slidePosition != 0) {
        drawAreaTopLeft = battleUiScratch->drawAreaTopLeft;
        drawAreaBottomRight = battleUiScratch->drawAreaBottomRight;

        setlen(packetCursor, BATTLE_SUBMENU_DRAW_AREA_COMMAND_COUNT);
        ((DR_AREA *)packetCursor)->code[0] = drawAreaTopLeft;
        ((DR_AREA *)packetCursor)->code[1] = drawAreaBottomRight;

        addPrimFast(orderingTable, packetCursor);

        {
            s32 width;

            width = battleUiScratch->workRect.rect.w;
            packetCursor = (u8 *)&((DR_AREA *)packetCursor)[1];
            slideOffset = width - BATTLE_SUBMENU_DIVIDER_WIDTH;
        }

        if (slidePosition < 0) {
            s32 curveRaw;
            s32 curveValue;

            curveRaw = -slidePosition;
            curveValue = curveRaw / BATTLE_SUBMENU_CURVE_SCALE;
            curveValue = g_animCurveFadeIn[curveValue];

            slideOffset = (slideOffset * curveValue) / BATTLE_SUBMENU_CURVE_SCALE;

            dividerSide = WINDOW_FRAME_LEFT;
        } else {
            s32 curveValue;

            curveValue = slidePosition / BATTLE_SUBMENU_CURVE_SCALE;
            curveValue = g_animCurveFadeIn[curveValue];

            slideOffset = (slideOffset * (BATTLE_SUBMENU_CURVE_SCALE - curveValue)) / BATTLE_SUBMENU_CURVE_SCALE;

            dividerSide = WINDOW_FRAME_RIGHT;
        }

        clipRight = battleUiScratch->workRect.rect.x;
        clipRight += slideOffset;
        rightClipX = clipRight + BATTLE_SUBMENU_DIVIDER_WIDTH;

        if (windowX + BATTLE_SUBMENU_DIVIDER_WIDTH < clipRight) {
            if (slidePosition > 0) {
                battleUiScratch->workRect.rect.x =
                    windowX -
                    (u16)battleUiScratch->workRect.rect.w +
                    slideOffset +
                    BATTLE_SUBMENU_DIVIDER_WIDTH;

                entryIndex = battleUiScratch->submenuPageIndex;
            } else {
                entryIndex = battleUiScratch->submenuAdjacentPageIndex;
            }

            entryIndex *= BATTLE_SUBMENU_ROWS_PER_PAGE;
            rowIndex = 0;

            if (battleUiScratch->submenuVisibleRowCount != 0) {
                do {
                    packetCursor = rowRenderer(orderingTable, packetCursor, context, entryIndex);

                    rowIndex++;
                    entryIndex++;
                } while (rowIndex < battleUiScratch->submenuVisibleRowCount);
            }

            battleUiScratch->workRect.rect.x = windowX;

            rect.x =
                battleUiScratch->drawOrigin.offset.x +
                windowX +
                BATTLE_SUBMENU_DIVIDER_WIDTH;
            rect.y = battleUiScratch->drawOrigin.offset.y;
            rect.w = clipRight - windowX - BATTLE_SUBMENU_DIVIDER_WIDTH;
            rect.h = BATTLE_UI_DRAW_AREA_HEIGHT;

            SetDrawArea((DR_AREA *)packetCursor, &rect);

            addPrimFast(orderingTable, packetCursor);

            packetCursor = (u8 *)&((DR_AREA *)packetCursor)[1];
        }

        clipRight =
            windowX +
            battleUiScratch->workRect.rect.w -
            BATTLE_SUBMENU_DIVIDER_WIDTH;

        if (rightClipX < clipRight) {
            if (slidePosition > 0) {
                rightEntryIndex = battleUiScratch->submenuAdjacentPageIndex;
                rightEntryIndex *= BATTLE_SUBMENU_ROWS_PER_PAGE;
            } else {
                rightEntryIndex = battleUiScratch->submenuPageIndex;
                battleUiScratch->workRect.rect.x =
                    windowX + slideOffset;
                rightEntryIndex *= BATTLE_SUBMENU_ROWS_PER_PAGE;
            }

            rowIndex = 0;

            if (battleUiScratch->submenuVisibleRowCount != 0) {
                do {
                    packetCursor = rowRenderer(orderingTable, packetCursor, context, rightEntryIndex);

                    rowIndex++;
                    rightEntryIndex++;
                } while (rowIndex < battleUiScratch->submenuVisibleRowCount);
            }

            battleUiScratch->workRect.rect.x = windowX;

            rect.x =
                battleUiScratch->drawOrigin.offset.x +
                rightClipX;
            rect.y = battleUiScratch->drawOrigin.offset.y;
            rect.w = clipRight - rightClipX;
            rect.h = BATTLE_UI_DRAW_AREA_HEIGHT;

            SetDrawArea((DR_AREA *)packetCursor, &rect);

            addPrimFast(orderingTable, packetCursor);

            packetCursor = (u8 *)&((DR_AREA *)packetCursor)[1];
        }
    } else {
        rowIndex = 0;
        pageNumber = battleUiScratch->submenuPageIndex;
        entryIndex = pageNumber * BATTLE_SUBMENU_ROWS_PER_PAGE;

        while (rowIndex < battleUiScratch->submenuVisibleRowCount) {
            packetCursor = rowRenderer(orderingTable, packetCursor, context, entryIndex);

            rowIndex++;
            entryIndex++;
        }
    }

    packetCursor = headerRenderer(orderingTable, packetCursor, context);

    slidePosition = battleUiScratch->submenuPageTransition;

    if (slidePosition != 0) {
        battleUiScratch->clipRect.rect =
            battleUiScratch->workRect.rect;

        battleUiScratch->clipRect.rect.w = BATTLE_SUBMENU_DIVIDER_WIDTH;
        battleUiScratch->clipRect.rect.x =
            (u16)battleUiScratch->clipRect.rect.x +
            slideOffset;

        packetCursor = (u8 *)DrawWindowFrameSides(
            orderingTable,
            (DR_AREA *)packetCursor,
            &battleUiScratch->clipRect.rect,
            battleUiScratch->spriteColorCode,
            dividerSide
        );
    }

    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_SUBMENU_BACKGROUND_OFFSET;

    return AppendAnimatedBattleUiWindow(orderingTable, packetCursor, transitionProgress, 0);
}

void UpdateBattlePauseHelpAndVibrationState(void) {
    u8 *pauseWindowState;
    u8 *helpText;
    u16 pressedButtons;
    s32 vibrationMask;
    s32 vibrationAvailable;

    if (!IsBattlePaused()) {
        g_battlePauseBlinkCounter = 0;
        g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_INITIAL;
        return;
    }

    SetVibrationIntensity(BATTLE_CONTROLLER_INDEX, 0, 0);
    pauseWindowState = &g_battlePauseWindowState;
    if (*pauseWindowState == BATTLE_PAUSE_WINDOW_INITIAL) {
        EnableBattlePauseReverb(BATTLE_PAUSE_REVERB_ALL_CHANNELS);
        helpText = g_battlePauseHelpText;
        if (helpText == NULL) {
            goto suppressHelp;
        }
        if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP) {
            goto suppressHelp;
        }
        if ((u16)getTextSizeB(helpText) != 0) {
            *pauseWindowState = BATTLE_PAUSE_WINDOW_WITH_HELP;
            goto setupVibration;
        }
        *pauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;
        goto setupVibration;

    suppressHelp:
        g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;

    setupVibration:
        RequestActuatorSetup(BATTLE_CONTROLLER_INDEX);
    }

    g_battlePauseBlinkCounter++;
    if (IsBattleLimitBreakInputUiActive()) {
        g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;
    } else {
        u16 uiFlags = battleUiScratch->flags.masks.ui;

        if (uiFlags & BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP) {
            g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;
        } else if (uiFlags & BATTLE_UI_FLAG_SELECT_HIDE) {
            g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;
        } else if ((battleUiScratch->flags.packed & ((BATTLE_UI_FLAG_TASKS_ENABLED | BATTLE_UI_FLAG_HIDE_STANDARD_HUD) << BATTLE_UI_FLAGS_SHIFT)) !=
                   (BATTLE_UI_FLAG_TASKS_ENABLED << BATTLE_UI_FLAGS_SHIFT)) {
            g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_WITHOUT_HELP;
        }
    }

    pressedButtons = battleUiScratch->input.masks.pressed;
    vibrationMask = IsVibrationEnabled(BATTLE_CONTROLLER_INDEX);
    vibrationAvailable = 1;
    if (!IsFirstGamePadConnected() || !GetActuatorCountForGamePad(BATTLE_CONTROLLER_INDEX)) {
        SetVibrationEnabled(BATTLE_CONTROLLER_INDEX, GAMEPAD_VIBRATION_DISABLED_MASK);
        vibrationAvailable = 0;
    }

    if ((pressedButtons & BATTLE_PAUSE_VIBRATION_TOGGLE_BUTTONS) && vibrationAvailable) {
        if (vibrationMask == GAMEPAD_VIBRATION_ENABLED_MASK) {
            vibrationMask = GAMEPAD_VIBRATION_DISABLED_MASK;
        } else {
            vibrationMask = GAMEPAD_VIBRATION_ENABLED_MASK;
        }
        SetVibrationEnabled(BATTLE_CONTROLLER_INDEX, vibrationMask);
    }
}

u8 *RenderBattlePauseVibrationWindow(P_TAG *orderingTable, u8 *packetCursor) {
    s32 titleIcon;
    s32 iconX;
    s32 iconY;
    s32 iconId;
    u32 windowOrigin;
    u32 windowDimensions;

    titleIcon = ICON_NONE;
    if (g_battlePauseWindowState == BATTLE_PAUSE_WINDOW_WITHOUT_HELP) {
        titleIcon = ICON_PAUSE;
    }
    if ((g_battlePauseBlinkCounter >> BATTLE_PAUSE_BLINK_SHIFT) & 1) {
        titleIcon = ICON_NONE;
    }

    windowOrigin = g_battlePauseWindowRect.packed.origin;
    windowDimensions = g_battlePauseWindowRect.packed.dimensions;
    battleUiScratch->workRect.packed.origin = windowOrigin;
    iconX = battleUiScratch->workRect.rect.x;
    iconY = battleUiScratch->workRect.rect.y;
    battleUiScratch->workRect.packed.dimensions = windowDimensions;

    if (GetActuatorCountForGamePad(BATTLE_CONTROLLER_INDEX) != 0) {
        battleUiScratch->iconClutOffset = 0;
    } else {
        battleUiScratch->iconClutOffset = BATTLE_PAUSE_VIBRATION_UNAVAILABLE_CLUT;
    }

    iconX += BATTLE_PAUSE_VIBRATION_ICON_X;
    iconY += BATTLE_PAUSE_VIBRATION_ICON_Y;
    if (g_battlePauseWindowState == BATTLE_PAUSE_WINDOW_WITHOUT_HELP) {
        iconY += BATTLE_PAUSE_STANDALONE_ICON_Y_ADJUST;
        battleUiScratch->workRect.rect.y -= BATTLE_PAUSE_STANDALONE_WINDOW_Y_ADJUST;
        battleUiScratch->workRect.rect.h += BATTLE_PAUSE_STANDALONE_EXTRA_HEIGHT;
    }

    iconId = ICON_VIBRATION;
    battleUiScratch->iconId = iconId;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);
    iconId = IsVibrationEnabled(BATTLE_CONTROLLER_INDEX) ? ICON_ON : ICON_OFF;
    battleUiScratch->iconId = iconId;
    iconX = battleUiScratch->workRect.rect.x + BATTLE_PAUSE_VIBRATION_SETTING_X;
    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);

    battleUiScratch->clipRect.rect = battleUiScratch->workRect.rect;
    battleUiScratch->clipRect.rect.w = BATTLE_PAUSE_DIVIDER_WIDTH;
    battleUiScratch->clipRect.rect.x = battleUiScratch->workRect.rect.x + BATTLE_PAUSE_DIVIDER_RIGHT_X;
    packetCursor = (u8 *)DrawWindowFrameSides(orderingTable, (DR_AREA *)packetCursor, &battleUiScratch->clipRect.rect,
                                 battleUiScratch->spriteColorCode, WINDOW_FRAME_RIGHT);
    battleUiScratch->clipRect.rect.w = BATTLE_PAUSE_DIVIDER_WIDTH;
    battleUiScratch->clipRect.rect.x = battleUiScratch->workRect.rect.x + BATTLE_PAUSE_DIVIDER_LEFT_X;
    packetCursor = (u8 *)DrawWindowFrameSides(orderingTable, (DR_AREA *)packetCursor, &battleUiScratch->clipRect.rect,
                                 battleUiScratch->spriteColorCode, WINDOW_FRAME_LEFT);
    battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_PAUSE_BACKGROUND_OFFSET;
    return AppendAnimatedBattleUiWindow(orderingTable, packetCursor, ONE, titleIcon);
}

u8 *RenderBattlePauseMenu(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state) {
    u8 decodeScratch[BATTLE_PAUSE_TEXT_DECODE_SCRATCH_SIZE];
    u8 *decodeWorkspace;
    u8 *savedScratch;
    u8 *decodeScratchEnd;
    u8 *decodedHelpText;
    s32 helpWindowWidth;
    s32 textHeight;
    s32 textWidth;
    s32 textX;
    s32 helpWindowY;
    s32 helpWindowX;
    s32 helpIcon;
    u32 *orderingTableWords;
    u8 *nextPacket;

    UpdateBattlePauseHelpAndVibrationState();
    orderingTableWords = (u32 *)orderingTable;
    orderingTable = (P_TAG *)&orderingTableWords[BATTLE_PAUSE_MENU_ORDERING_TABLE_BUCKET];
    if (!IsBattlePaused()) {
        return packetCursor;
    }

    decodeWorkspace = decodeScratch;
    GP_SAVE_SET(savedScratch, decodeWorkspace);
    decodedHelpText = g_battleDecodedPauseHelpText;
    decodeMessage(g_battlePauseHelpText, decodedHelpText, -1);
    GP_RESTORE_RET(savedScratch, decodeScratchEnd);

    if (g_battlePauseWindowState == BATTLE_PAUSE_WINDOW_WITHOUT_HELP) {
        g_battlePauseWindowRect.rect.y = BATTLE_PAUSE_VIBRATION_DEFAULT_Y;
        nextPacket = packetCursor;
    } else {
        helpWindowWidth = getTextSizeB(decodedHelpText);
        textHeight = helpWindowWidth >> 16;
        helpWindowWidth &= 0xFFFF;
        helpIcon = ICON_HELP;
        if ((g_battlePauseBlinkCounter >> BATTLE_PAUSE_BLINK_SHIFT) & 1) {
            helpIcon = ICON_NONE;
        }
        helpWindowWidth = ((helpWindowWidth + 1) / 2) * 2;
        textWidth = helpWindowWidth;
        if (helpWindowWidth < BATTLE_PAUSE_HELP_MIN_WIDTH) {
            helpWindowWidth = BATTLE_PAUSE_HELP_MIN_WIDTH;
        }

        textX = (BATTLE_PAUSE_HELP_SCREEN_WIDTH - textWidth) / 2;
        helpWindowY = (BATTLE_PAUSE_HELP_CENTERING_HEIGHT - textHeight) / 2;
        helpWindowX = (BATTLE_PAUSE_HELP_CENTERING_WIDTH - helpWindowWidth) / 2;
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, textX + BATTLE_PAUSE_HELP_TEXT_OFFSET_X,
                                         helpWindowY + BATTLE_PAUSE_HELP_TEXT_OFFSET_Y, decodedHelpText,
                                         BATTLE_COMMAND_TEXT_NORMAL);
        battleUiScratch->workRect.rect.w = helpWindowWidth + BATTLE_PAUSE_HELP_WINDOW_PADDING_X;
        battleUiScratch->workRect.rect.h = textHeight + BATTLE_PAUSE_HELP_WINDOW_PADDING_Y;
        battleUiScratch->workRect.rect.y = helpWindowY;
        battleUiScratch->workRect.rect.x = helpWindowX;
        g_battlePauseWindowRect.rect.y = helpWindowY + textHeight + BATTLE_PAUSE_VIBRATION_Y_PADDING;
        battleUiScratch->frame.fields.windowBackgroundOffset = BATTLE_PAUSE_BACKGROUND_OFFSET;
        nextPacket = AppendAnimatedBattleUiWindow(orderingTable, packetCursor, ONE, helpIcon);
    }
    return RenderBattlePauseVibrationWindow(orderingTable, nextPacket);
}

void InitializeBattlePauseMenu(void) {
    union BattleUiTaskUpdate updateCallback;
    RECT *window;
    s16 windowWidth = BATTLE_PAUSE_WINDOW_WIDTH;

    updateCallback.withTask = NULL;
    RegisterBattleUiTask(BATTLE_UI_TASK_PAUSE_MENU, updateCallback, RenderBattlePauseMenu, NULL);
    SetBattleUiTaskState(BATTLE_UI_TASK_PAUSE_MENU, BATTLE_UI_TASK_STATE_REDRAW_ALWAYS);

    D_801031A0 = 0xC5;
    g_battlePauseWindowRect.rect.x = BATTLE_PAUSE_WINDOW_X;
    window = &g_battlePauseWindowRect.rect;
    window->w = windowWidth;
    window->h = BATTLE_PAUSE_WINDOW_HEIGHT;
    g_battlePauseWindowState = BATTLE_PAUSE_WINDOW_INITIAL;
}

void ResetBattleDrawCursorsOnTargetChange(BattleUiTask *task) {
    u32 currentTargetMask = GetBattleUiTargetMask(0);
    s32 changedEnemies;
    s32 enemyIndex;
    s32 partySlotsRemaining;
    BattleHudEntry *entry;

    changedEnemies = ((currentTargetMask ^ g_battleDrawCursorTargetMask) & BATTLE_ENEMY_TARGET_MASK) >> BATTLE_PARTY_SLOT_COUNT;
    g_battleDrawCursorTargetMask = currentTargetMask;
    for (enemyIndex = 0; enemyIndex < BATTLE_UI_ENEMY_COUNT; enemyIndex++) {
        if ((changedEnemies >> enemyIndex) & 1) {
            entry = g_battleHudEntries;
            for (partySlotsRemaining = BATTLE_PARTY_SLOT_COUNT - 1; partySlotsRemaining >= 0; partySlotsRemaining--, entry++) {
                entry->savedDrawCursors[enemyIndex] = 0;
            }
        }
    }
}

void InitializeBattleDrawCursorTracking(void) {
    union BattleUiTaskUpdate updateCallback;
    updateCallback.withTask = ResetBattleDrawCursorsOnTargetChange;
    RegisterBattleUiTask(BATTLE_UI_TASK_ENEMY_TARGETS, updateCallback, NULL, NULL);
    g_battleDrawCursorTargetMask = 0;
}

u8 *LinkBattleDisplayList(P_TAG *orderingTable, u8 *packetCursor) {
    storeGpuPacket(packetCursor);
    addPrimitive((s32 *)orderingTable);
    return getDisplayListHead();
}

void SetBattleDialogTextOrigin(s32 dialogIndex, s32 textX, s32 textY) {
    setDialogTextOrigin(dialogIndex, textX, textY);
}

void SetBattleDialogMessage(s32 dialogIndex, u8 *message) {
    setDialogMessage(dialogIndex, message);
}

void CloseBattleDialogInstantly(s32 dialogIndex) {
    closeDialogInstant(dialogIndex);
}

void OpenBattleDialogInstantly(s32 dialogIndex) {
    openDialogInstant(dialogIndex);
}

void SetBattleDialogRect(s32 dialogIndex, RECT *rect) {
    setDialogRect(dialogIndex, rect);
}

void SetBattleDialogTextSpeed(s32 dialogIndex, s32 textSpeed) {
    setDialogTextSpeed(dialogIndex, textSpeed);
}

void SetBattleDialogOrderingTableLayer(s32 dialogIndex, s32 layerIndex) {
    setDialogAnimSpeed(dialogIndex, layerIndex);
}

void SetBattleDialogCornerIcon(s32 dialogIndex, s32 iconId) {
    setDialogCornerIcon(dialogIndex, iconId);
}

void ResetBattleDialogs(void) {
    resetAllDialogs();
}
