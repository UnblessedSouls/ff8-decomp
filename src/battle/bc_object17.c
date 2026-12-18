#include "common.h"
#include "snd_sfx.h"
#include "psxsdk/libapi.h"
#include "game.h"
#include "gamestate.h"
#include "numstr.h"
#include "status.h"
#include "ui/icon.h"
#include "thread.h"
#include "ui/window.h"
#include "battle/bc_object17.h"
#include "battle/bc_object18.h"
#include "battle/bc_object16.h"
#include "battle/bc_object10.h"
#include "battle/bc_object9.h"
#include "btl_anim.h"
#include "btl_anim_packet.h"
#include "ui/countdown.h"
#include "battle/bc_object21.h"
#include "battle.h"
#include "battle/bc_object4.h"
#include "battle/bc_object1.h"
#include "battle/bc_object6.h"
#include "input/gamepad.h"
#include "input/vibration.h"
#include "ui/dialog.h"
#include "battle/bc_object20.h"

/**
 * @file
 * @brief Battle input, frame presentation, command queue, party HUD rendering.
 */

enum {
    BATTLE_UI_READY_LIST_NODE_COUNT = 4,
    BATTLE_UI_COMMAND_QUEUE_CAPACITY = 20,
    BATTLE_READY_PARTY_MASK_BIT_COUNT = 32
};

enum BattleUiFlags {
    BATTLE_UI_FLAG_REQUEST_PARTY_HUD = 0x0008,
    BATTLE_UI_FLAG_RESTART_VIBRATION = 0x0080,
    BATTLE_UI_FLAG_ENABLE_TASKS_REQUEST = 0x0100,
    BATTLE_UI_FLAG_DISABLE_TASKS_REQUEST = 0x0200,
    BATTLE_UI_FLAG_REFRESH_PARTY_HUD_REQUEST = 0x0400
};

enum {
    BATTLE_PAUSE_DEBOUNCE_FRAMES = 17,
    BATTLE_SOFT_RESET_HOLD_FRAMES = 2,
    BATTLE_INPUT_CURRENT_FRAME_OFFSET = 0,
    BATTLE_BUTTON_SELECT = 0x0100,
    BATTLE_BUTTON_START = 0x0800,
    BATTLE_BUTTON_ESCAPE_MASK = 0x0003,
    BATTLE_BUTTON_SOFT_RESET_MASK = 0x090F,
    BATTLE_BUTTON_DIRECTION_MASK = 0xF000,
    BATTLE_BUTTON_DIRECTION_BIT_BASE = 12,
    BATTLE_ANALOG_STICK_CENTER = 0x80,
    BATTLE_ANGLE_FULL_CIRCLE = 0x1000,
    BATTLE_ANGLE_QUARTER_CIRCLE = 0x400,
    BATTLE_ANGLE_THREE_QUARTERS = 0xC00,
    BATTLE_ANGLE_HALF_QUADRANT = 0x200,
    BATTLE_ANGLE_DIRECTION_OFFSET = 0x600,
    BATTLE_ANGLE_HALF_CIRCLE_SHIFT = 11
};

enum BattleAnalogDirectionState {
    BATTLE_ANALOG_DIRECTION_NONE = 0,
    BATTLE_ANALOG_DIRECTION_HELD = 1,
    BATTLE_ANALOG_DIRECTION_REPEATED = 2,
    BATTLE_ANALOG_DIRECTION_PRESSED = 4,
    BATTLE_ANALOG_DIRECTION_AXIS_CHANGED = 8,
    BATTLE_ANALOG_DIRECTION_INPUT_MASK = 0xF7
};

enum { BATTLE_UI_MAIN_THREAD = 0 };

enum {
    BATTLE_MIN_DISPLAY_VSYNC_INTERVAL = 1,
    BATTLE_DIALOG_FULLY_OPEN = 0x1000,
    BATTLE_UNPAUSE_VIBRATION_INDEX = 1,
    BATTLE_UNPAUSE_VIBRATION_PRIORITY = 1
};

enum {
    BATTLE_REPEAT_GROUP_NON_DIRECTIONAL = 0,
    BATTLE_REPEAT_GROUP_VERTICAL = 1,
    BATTLE_REPEAT_GROUP_HORIZONTAL = 2,
    BATTLE_REPEAT_GROUP_START_SELECT = 3
};

enum {
    BATTLE_DIALOG_SLOT_COUNT = 8,
    BATTLE_REPEAT_NON_DIRECTIONAL_BUTTONS = 0x0FFF,
    BATTLE_REPEAT_VERTICAL_BUTTONS = 0x5000,
    BATTLE_REPEAT_HORIZONTAL_BUTTONS = 0xA000,
    BATTLE_REPEAT_START_SELECT = BATTLE_BUTTON_START | BATTLE_BUTTON_SELECT,
    BATTLE_VIBRATION_STOP_ALL = -1
};

enum {
    BATTLE_UI_CURSOR_WIDTH = 24,
    BATTLE_UI_CURSOR_HEIGHT = 16,
    BATTLE_UI_CURSOR_BACKUP_X = 256,
    BATTLE_UI_CURSOR_BACKUP_Y = 240,
    BATTLE_UI_COORDINATE_SHIFT = 16,
    BATTLE_UI_CURSOR_PACKED_DIMENSIONS = (BATTLE_UI_CURSOR_HEIGHT << BATTLE_UI_COORDINATE_SHIFT) | BATTLE_UI_CURSOR_WIDTH,
    BATTLE_UI_PRIMARY_BACKUP = (BATTLE_UI_CURSOR_BACKUP_Y << BATTLE_UI_COORDINATE_SHIFT) | BATTLE_UI_CURSOR_BACKUP_X,
    BATTLE_UI_SECONDARY_BACKUP = BATTLE_UI_PRIMARY_BACKUP + BATTLE_UI_CURSOR_WIDTH,
    BATTLE_UI_INITIAL_SPRITE_COLOR_VALUE = 0x1000
};

enum {
    BATTLE_HUD_NAME_LEFT = 122,
    BATTLE_HUD_RIGHT_X = 312,
    BATTLE_HUD_TRANSITION_STEP = 0x80,
    BATTLE_HUD_TRANSITION_COMPLETE = 0x1000,
    BATTLE_HUD_DISPLAY_STATE_IDLE = 0,
    BATTLE_HUD_DISPLAY_STATE_WAITING = 1,
    BATTLE_HUD_DISPLAY_STATE_REQUESTED = 2,
    BATTLE_HUD_DISPLAY_STATE_OPENING = 3,
    BATTLE_HUD_DISPLAY_STATE_FINISH = 4,
    BATTLE_HUD_DISPLAY_STATE_OPEN = 5
};

enum {
    BATTLE_HUD_HP_FIXED_SHIFT = 12,
    BATTLE_HUD_HP_FIXED_ONE = 1 << BATTLE_HUD_HP_FIXED_SHIFT,
    BATTLE_HUD_HP_STEP_DIVISOR = 96,
    BATTLE_HUD_HP_TEXT_SIZE = 6,
    BATTLE_HUD_HP_DIGITS_OFFSET_X = 97,
    BATTLE_HUD_HP_DIGITS_OFFSET_Y = 2
};

enum {
    BATTLE_HUD_ENTRY_ACTIVE = 1,
    BATTLE_HUD_GF_TRANSITION_LIMIT = 0x40,
    BATTLE_HUD_GF_SLIDE_DISTANCE = 96,
    BATTLE_HUD_GAUGE_MAX_WIDTH = 48,
    BATTLE_HUD_GF_TRANSITION_STEP = 4
};

enum {
    BATTLE_HUD_MAX_HP_SIGN_SHIFT = 16,
    BATTLE_HUD_ZERO_HP_CLUT_OFFSET = 0xC0,
    BATTLE_HUD_CRITICAL_HP_CLUT_SHIFT = 8,
    BATTLE_HUD_CRITICAL_HP_DIVISOR_SHIFT = 2,
    BATTLE_HUD_HP_DIGIT_SPACING = 8,
    BATTLE_HUD_HP_DIGIT_ICON_LIMIT = ICON_THIN_DIGIT_9 + 1,
    BATTLE_PARTY_PANEL_MAX_HP_DIGIT_OFFSET = 10
};

enum {
    BATTLE_HUD_GF_ROW_WIDTH = 132,
    BATTLE_HUD_GF_DIVIDER_OFFSET_X = 89,
    BATTLE_HUD_GF_DIVIDER_WIDTH = 8,
    BATTLE_HUD_GF_NAME_CLUT = 7,
    BATTLE_HUD_GF_WINDOW_BACKGROUND_OFFSET_X = 56
};

enum {
    GPU_COLOR_RGB_MASK = 0x00FFFFFF,
    GPU_COLOR_CODE_MASK = 0xFF000000
};

enum {
    BATTLE_HUD_ACTIVE_COMMAND_PULSE_MASK = 0xF,
    BATTLE_HUD_ACTIVE_COMMAND_PULSE_HALF = 8,
    BATTLE_HUD_ACTIVE_COMMAND_PULSE_MAX = 15,
    BATTLE_HUD_ACTIVE_COMMAND_PULSE_BASE = 64,
    BATTLE_HUD_ACTIVE_COMMAND_PULSE_SHIFT = 4
};

enum {
    BATTLE_HUD_KO_NAME_CLUT_OFFSET = 0x140,
    BATTLE_HUD_NAME_Y_OFFSET = 2
};

enum {
    BATTLE_GRADIENT_BAR_HIGHLIGHT_WIDTH = 4,
    BATTLE_GRADIENT_BAR_HIGHLIGHT_FLAG = 0x01000000,
    BATTLE_GRADIENT_BAR_DIM_FLAG = 0x02000000,
    BATTLE_GRADIENT_BAR_HALF_COLOR_MASK = 0x007F7F7F,
    BATTLE_GRADIENT_BAR_PACKET_LENGTH = 9,
    BATTLE_GRADIENT_BAR_BLEND_POLYGON = 0x3A
};

enum {
    BATTLE_GRADIENT_BAR_DRAW_MODE = 0xE1000600,
    BATTLE_GRADIENT_BAR_BLEND_DRAW_MODE = 0xE1000620
};

enum {
    BATTLE_ATB_GAUGE_COLOR_COMMAND = 0x38000000,
    BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY = 0x80,
    BATTLE_ATB_GAUGE_INTENSITY_SHIFT = 7,
    BATTLE_ATB_GAUGE_CHANNEL_MASK = 0xFF,
    BATTLE_ATB_GAUGE_GREEN_SHIFT = 8,
    BATTLE_ATB_GAUGE_BLUE_SHIFT = 16
};

enum {
    BATTLE_HUD_GAUGE_DRAW_MODE = 0xE100041E,
    BATTLE_HUD_GAUGE_PACKET_LEN = 1,
    BATTLE_HUD_GF_GAUGE_RED = 0xF2,
    BATTLE_HUD_GF_GAUGE_GREEN = 0xF1,
    BATTLE_HUD_GF_GAUGE_BLUE = 0xEE,
    BATTLE_HUD_ACTIVE_GAUGE_PULSE_PHASE_OFFSET = 8,
    BATTLE_HUD_ACTIVE_GAUGE_PULSE_SHIFT = 5,
    BATTLE_HUD_GAUGE_X_OFFSET = 0x87,
    BATTLE_HUD_GAUGE_Y_OFFSET = 7,
    BATTLE_HUD_GAUGE_HEIGHT = 3,
    BATTLE_HUD_GAUGE_FRAME_Y_OFFSET = 6
};

enum {
    BATTLE_HUD_CLIP_NAMES = 0,
    BATTLE_HUD_CLIP_HP_AND_GAUGES = 1,
    BATTLE_HUD_CLIP_RIGHT_LIMIT = 313,
    BATTLE_HUD_TOP_BAND_Y = 165,
    BATTLE_HUD_TOP_BAND_BOTTOM_Y = 170
};

enum {
    BATTLE_HUD_RENDER_RECT_Y = BATTLE_HUD_TOP_BAND_Y,
    BATTLE_HUD_RENDER_RECT_WIDTH = 0xBE,
    BATTLE_HUD_RENDER_RECT_HEIGHT = 0x33
};

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

typedef struct BattleUiReadyPartyMemberNode {
    struct BattleUiReadyPartyMemberNode *next;
    s16 partySlotIndex;
    s16 inReadyList;
} BattleUiReadyPartyMemberNode;

extern BattleActionQueue g_battleUiCommandQueue;
extern BattleActionQueueNodePool g_battleUiCommandQueueNodePool;
extern BattleActionQueueEntry g_battleUiCommandQueueEntries[BATTLE_UI_COMMAND_QUEUE_CAPACITY];

extern u32 g_battleReadyPartyMask;
extern u8 g_battleReadyPartyMemberCount;
extern BattleUiReadyPartyMemberNode *g_battleReadyPartyListHead;
extern BattleUiReadyPartyMemberNode g_battleReadyPartyNodes[BATTLE_UI_READY_LIST_NODE_COUNT];
typedef struct {
    s32 state;
    s16 displayTransitionProgress;
    s16 topBandLeft;
    s16 topBandRightExclusive;
    u8 activePartyMemberCount;
} BattleHudDisplayState;

typedef struct {
    u32 normal;
    u32 haste;
    u32 slow;
    u32 stop;
} BattleAtbGaugeColors;

extern BattleHudDisplayState g_battleHudDisplayState;
static s32 HasBattleReadyPartyMember(void);
static void UpdateBattleReadyPartyMemberCount(void);
static void InitializeBattleUiCommandRuntime(void);

typedef struct {
    u8 initialDelay;
    u8 repeatInterval;
} BattleButtonRepeatDelays;

extern BattleButtonRepeatDelays g_battleButtonRepeatDelays;
extern s32 D_800FB418;
extern s32 g_battlePauseDebounceFrames;
extern u8 g_battleSoftResetHoldFrames;
extern u16 g_battleStickDeadZoneSquared;
extern s32 g_battleUiThreadId;
extern u32 g_battleUiVSyncCount;
extern u32 g_battleDisplayVSyncInterval;

extern RECT g_battleMessageOverlapRect;
extern BattleAtbGaugeColors g_battleAtbGaugeFillingLeftColors;
extern BattleAtbGaugeColors g_battleAtbGaugeFillingRightColors;
extern BattleAtbGaugeColors g_battleAtbGaugeFullLeftColors;
extern BattleAtbGaugeColors g_battleAtbGaugeFullRightColors;


void ResetBattleHudClipBounds(void);

s32 GetBattleHeldButtons(s32 controllerIndex) {
    return applyButtonRemapTranslation(GetPressedButtons(controllerIndex, 0));
}

s32 GetBattleRepeatedButtons(s32 controllerIndex) {
    return applyButtonRemapTranslation(GetAutoRepeatedButtons(controllerIndex, 0));
}

s32 GetBattleNewlyPressedButtons(s32 controllerIndex) {
    return applyButtonRemapTranslation(GetNewlyPressedButtons(controllerIndex, 0));
}

s32 GetBattleAnalogStickAxis(s32 controllerIndex, s32 axis) {
    return GetAnalogStickAxis(controllerIndex, axis, 0);
}

void ProcessBattleUiInputFrame(void)
{
    u16 previousPressedInputMask;
    s32 directionInputMask;
    s32 analogX;
    s32 analogY;
    s32 directionBitIndex;
    s32 previousQuadrant;
    s32 currentQuadrant;
    s32 repeatTimer;
    s32 directionFlags;
    u8 initialRepeatDelay;
    s32 analogAngle;

    previousPressedInputMask = battleUiScratch->input.masks.pressed;

    if (g_battleSoftResetHoldFrames < BATTLE_SOFT_RESET_HOLD_FRAMES) {
        D_800FB418 = 0;

        if (battleUiScratch->input.masks.held & BATTLE_BUTTON_SELECT) {
            if (battleUiScratch->frame.fields.frameAdvanced != 0) {
                SetBattleUiSelectHideActive(1);
            }
        } else if (IsBattleUiSelectHideActive() != 0) {
            if (battleUiScratch->frame.fields.frameAdvanced != 0) {
                SetBattleUiSelectHideActive(0);
            }
        }

        if (IsBattlePauseAllowed() == 0) {
            g_battlePauseDebounceFrames = 0;
        } else {
            g_battlePauseDebounceFrames++;

            if (g_battlePauseDebounceFrames >= BATTLE_PAUSE_DEBOUNCE_FRAMES + 1) {
                g_battlePauseDebounceFrames = BATTLE_PAUSE_DEBOUNCE_FRAMES;
            }
        }

        if (previousPressedInputMask & BATTLE_BUTTON_START) {
            if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_PAUSED) {
                if (IsBattlePaused() != 0) {
                    if (g_battlePauseDebounceFrames >= BATTLE_PAUSE_DEBOUNCE_FRAMES) {
                        RestoreBattleAudioAfterPause(BATTLE_PAUSE_REVERB_ALL_CHANNELS);

                        if (g_battleVibrationSuppressed == 0) {
                            battleUiScratch->flags.masks.ui |=
                                BATTLE_UI_FLAG_RESTART_VIBRATION;
                        }

                        ToggleBattleUiPause();
                        SetPlayTimePaused(0);
                        g_battlePauseDebounceFrames = 0;
                    }
                }
            } else {
                if (IsBattlePauseAllowed() != 0) {
                    if (g_battlePauseDebounceFrames >= BATTLE_PAUSE_DEBOUNCE_FRAMES) {
                        ToggleBattleUiPause();
                        SetPlayTimePaused(1);
                        g_battlePauseDebounceFrames = 0;
                    }
                }
            }
        }
    }

    if (g_battleUiDrawEnv != NULL) {
        RenderBattleUiFrame();
    }

    RecordGamePadInput();

    battleUiScratch->input.masks.held =
        GetBattleHeldButtons(BATTLE_CONTROLLER_INDEX);

    battleUiScratch->input.masks.repeated =
        GetBattleRepeatedButtons(BATTLE_CONTROLLER_INDEX);

    battleUiScratch->input.masks.pressed =
        GetBattleNewlyPressedButtons(BATTLE_CONTROLLER_INDEX);

    battleUiScratch->input.masks.heldSnapshot =
        battleUiScratch->input.masks.held;

    battleUiScratch->input.masks.repeatedSnapshot =
        battleUiScratch->input.masks.repeated;

    battleUiScratch->input.masks.pressedSnapshot =
        battleUiScratch->input.masks.pressed;

    if (GetPressedButtons(
            BATTLE_CONTROLLER_INDEX,
            BATTLE_INPUT_CURRENT_FRAME_OFFSET
        ) == BATTLE_BUTTON_SOFT_RESET_MASK) {

        g_battleSoftResetHoldFrames++;

        if (g_battleSoftResetHoldFrames >= BATTLE_SOFT_RESET_HOLD_FRAMES) {
            battleUiScratch->flags.masks.ui &=
                ~(BATTLE_UI_FLAG_PAUSED | BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP);

            RestoreBattleAudioAfterPause(BATTLE_PAUSE_REVERB_ALL_CHANNELS);
            SetPlayTimePaused(0);
            PrepareBattleSoftReset();

            g_battleSoftResetHoldFrames = BATTLE_SOFT_RESET_HOLD_FRAMES;
        }
    } else {
        g_battleSoftResetHoldFrames = 0;
    }

    if (IsBattlePaused() == 0) {
        if ((battleUiScratch->input.masks.held &
             BATTLE_BUTTON_ESCAPE_MASK) ==
             BATTLE_BUTTON_ESCAPE_MASK) {

            UpdateBattleEscapeInput();
        } else {
            ClearBattleEscapeInput();
        }
    }

    if ((battleUiScratch->input.masks.held &
         BATTLE_BUTTON_DIRECTION_MASK) == 0) {

        analogX = GetBattleAnalogStickAxis(
            BATTLE_CONTROLLER_INDEX,
            PAD_AXIS_X
        );

        if (analogX >= 0) {
            analogY = GetBattleAnalogStickAxis(
                BATTLE_CONTROLLER_INDEX,
                PAD_AXIS_Y
            );

            analogX -= BATTLE_ANALOG_STICK_CENTER;
            analogY -= BATTLE_ANALOG_STICK_CENTER;

            if (g_battleStickDeadZoneSquared <
                (analogX * analogX) + (analogY * analogY)) {

                if (analogX == 0) {
                    if (analogY > 0) {
                        analogAngle = BATTLE_ANGLE_QUARTER_CIRCLE;
                    } else {
                        analogAngle = BATTLE_ANGLE_THREE_QUARTERS;
                    }
                } else if (analogY == 0) {
                    analogAngle =
                        (analogX < 1) << BATTLE_ANGLE_HALF_CIRCLE_SHIFT;
                } else {
                    analogAngle = ratan2(analogX, analogY);
                }

                analogAngle &= BATTLE_ANGLE_FULL_CIRCLE - 1;

                previousQuadrant =
                    battleUiScratch->analogStickDirectionAngle;

                currentQuadrant =
                    analogAngle + BATTLE_ANGLE_HALF_QUADRANT;

                currentQuadrant &= BATTLE_ANGLE_FULL_CIRCLE - 1;

                previousQuadrant += BATTLE_ANGLE_HALF_QUADRANT;
                previousQuadrant &= BATTLE_ANGLE_FULL_CIRCLE - 1;

                previousQuadrant /= BATTLE_ANGLE_QUARTER_CIRCLE;
                currentQuadrant /= BATTLE_ANGLE_QUARTER_CIRCLE;

                if (battleUiScratch->analogStickDirectionFlags ==
                    BATTLE_ANALOG_DIRECTION_NONE) {

                    initialRepeatDelay = g_battleButtonRepeatDelays.initialDelay;

                    battleUiScratch->analogStickDirectionFlags =
                        BATTLE_ANALOG_DIRECTION_HELD |
                        BATTLE_ANALOG_DIRECTION_REPEATED |
                        BATTLE_ANALOG_DIRECTION_PRESSED;

                    battleUiScratch->analogStickDirectionAngle = analogAngle;
                    battleUiScratch->analogStickRepeatTimer = initialRepeatDelay;
                } else {
                    repeatTimer =
                        battleUiScratch->analogStickRepeatTimer - 1;

                    battleUiScratch->analogStickRepeatTimer = repeatTimer;

                    if ((s8)repeatTimer < 0) {
                        battleUiScratch->analogStickRepeatTimer = g_battleButtonRepeatDelays.repeatInterval;

                        battleUiScratch->analogStickDirectionFlags =
                            BATTLE_ANALOG_DIRECTION_HELD |
                            BATTLE_ANALOG_DIRECTION_REPEATED;
                    } else {
                        battleUiScratch->analogStickDirectionFlags =
                            BATTLE_ANALOG_DIRECTION_HELD;
                    }

                    if ((previousQuadrant & 1) !=
                        (currentQuadrant & 1)) {

                        battleUiScratch->analogStickDirectionFlags =
                            BATTLE_ANALOG_DIRECTION_AXIS_CHANGED;
                    }
                }
            } else {
                battleUiScratch->analogStickDirectionFlags =
                    BATTLE_ANALOG_DIRECTION_NONE;
            }
        } else {
            battleUiScratch->analogStickDirectionFlags =
                BATTLE_ANALOG_DIRECTION_NONE;

            battleUiScratch->analogStickRepeatTimer = 0;
        }
    } else {
        battleUiScratch->analogStickDirectionFlags =
            BATTLE_ANALOG_DIRECTION_NONE;
    }

    directionFlags = battleUiScratch->analogStickDirectionFlags;

    if (directionFlags & BATTLE_ANALOG_DIRECTION_INPUT_MASK) {
        directionBitIndex = battleUiScratch->analogStickDirectionAngle;
        directionBitIndex += BATTLE_ANGLE_DIRECTION_OFFSET;
        directionBitIndex = ~directionBitIndex;
        directionBitIndex &= BATTLE_ANGLE_FULL_CIRCLE - 1;
        directionBitIndex /= BATTLE_ANGLE_QUARTER_CIRCLE;
        directionBitIndex += BATTLE_BUTTON_DIRECTION_BIT_BASE;

        directionInputMask = 1;
        directionInputMask <<= directionBitIndex;
        directionInputMask &= BATTLE_BUTTON_DIRECTION_MASK;

        if (directionFlags & BATTLE_ANALOG_DIRECTION_PRESSED) {
            battleUiScratch->input.masks.pressed |= directionInputMask;
        }

        if (directionFlags & BATTLE_ANALOG_DIRECTION_REPEATED) {
            battleUiScratch->input.masks.repeated |= directionInputMask;
        }

        battleUiScratch->input.masks.held |= directionInputMask;
    }

    if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_ENABLE_TASKS_REQUEST) {
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        EnqueueBattleUiCommand(
            0,
            BATTLE_UI_COMMAND_ENABLE_TASKS,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_ENABLE_TASKS_REQUEST;
    }

    if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_DISABLE_TASKS_REQUEST) {
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        EnqueueBattleUiCommand(
            0,
            BATTLE_UI_COMMAND_DISABLE_TASKS,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_DISABLE_TASKS_REQUEST;
    }

    UpdateBattleUiAndAtbLogic();

    if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_REQUEST_PARTY_HUD) {
        EnqueueBattleUiCommand(
            0,
            BATTLE_UI_COMMAND_REQUEST_HUD_DISPLAY,
            BATTLE_UI_COMMAND_PRIORITY_DEFAULT,
            0
        );

        battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_REQUEST_PARTY_HUD;
    }

    if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_REFRESH_PARTY_HUD_REQUEST) {
        RebuildBattleHudRows();

        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

        battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_REFRESH_PARTY_HUD_REQUEST;
    }
}

void RequestBattlePartyHudRefresh(void) {
    BattleUiScratch *scratch;

    EnterCriticalSection();
    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_REFRESH_PARTY_HUD_REQUEST;
    ExitCriticalSection();
}

void RequestBattleUiTasksEnabled(s32 enabled) {
    BattleUiScratch *scratch;
    u16 uiFlags;

    EnterCriticalSection();
    if (enabled != 0) {
        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        uiFlags = scratch->flags.masks.ui;
        uiFlags |= BATTLE_UI_FLAG_ENABLE_TASKS_REQUEST;
        uiFlags &= ~BATTLE_UI_FLAG_DISABLE_TASKS_REQUEST;
    } else {
        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        uiFlags = scratch->flags.masks.ui;
        uiFlags |= BATTLE_UI_FLAG_DISABLE_TASKS_REQUEST;
        uiFlags &= ~BATTLE_UI_FLAG_ENABLE_TASKS_REQUEST;
    }
    scratch->flags.masks.ui = uiFlags;
    ExitCriticalSection();
}

void BattleUiThreadMain(void) {
    battleUiScratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    while (1) {
        ProcessBattleUiInputFrame();
        switchThread(BATTLE_UI_MAIN_THREAD);
    }
}

void UpdateBattleVSyncFrame(void) {
    DRAWENV *drawEnv;
    u32 previousDisplayVSync;
    u32 currentVSync;

    battleUiScratch = (BattleUiScratch *)BATTLE_SCRATCHPAD_BASE;
    g_battleUiVSyncCount++;
    battleUiScratch = &((BattleScratchpadLayout *)battleUiScratch)->ui;
    battleUiScratch->frame.fields.frameAdvanced = 0;

    if (GetBattlePendingDisplayEnv() != NULL) {
        previousDisplayVSync = GetBattleLastDisplayVSync();
        currentVSync = g_battleUiVSyncCount;
        if (currentVSync - previousDisplayVSync >= g_battleDisplayVSyncInterval) {
            battleUiScratch->frame.fields.packetReady = 0;

            drawEnv = g_battleUiDrawEnv;
            if (drawEnv != NULL) {
                battleUiScratch->drawOrigin.offset.x = drawEnv->ofs[0];
                battleUiScratch->drawOrigin.offset.y = drawEnv->ofs[1];
            }

            g_battleLastDisplayVSync = currentVSync;
            PutDispEnv(GetBattlePendingDisplayEnv());
            battleUiScratch->frame.fields.frameAdvanced = 1;
            battleUiScratch->frameCounter++;
            SetBattlePendingDisplayEnv(NULL);

            if (g_battleUiDrawEnv != NULL) {
                AdvanceBattleTargetProjectionReadFrame();
                ResetBattleHudClipBounds();
                SetBattleUiSpriteColorCode(g_battleScreenFadeBrightness);
            }
        }
    }

    switchThread(g_battleUiThreadId);
}

void WaitForBattleDisplaySwap(u32 vsyncInterval, DISPENV *displayEnv, DRAWENV *drawEnv) {
    g_battleDisplayVSyncInterval = vsyncInterval;
    SetBattlePendingDisplayEnv(displayEnv);
    SetBattleUiDrawEnv(drawEnv);
    do {
    } while (GetBattlePendingDisplayEnv() != NULL);
}

void SetBattleCursorPosition(s32 x, s32 y, s32 visible, s32 cursorFlags) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    BattleUiCursor *cursors = scratch->cursors;

    if (cursorFlags < 0) {
        cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].visible = 0;
        cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].x = 0;
        cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].y = 0;
        cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].visible = 0;
        cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].x = 0;
        cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].y = 0;
    } else {
        if (cursorFlags & BATTLE_UI_CURSOR_CENTERED) {
            x -= BATTLE_UI_CURSOR_HALF_SIZE;
            y -= BATTLE_UI_CURSOR_HALF_SIZE;
        } else if (!(cursorFlags & BATTLE_UI_CURSOR_ICON_MASK)) {
            x -= BATTLE_UI_CURSOR_TIP_X;
        }
        if (cursorFlags & BATTLE_UI_CURSOR_SECONDARY) {
            if (visible) {
                cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].x = x;
                cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].y = y;
            } else {
                cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].x = 0;
                cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].y = 0;
            }
            cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].visible = visible;
            cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].iconId = cursorFlags & BATTLE_UI_CURSOR_ICON_MASK;
        } else {
            if (visible) {
                cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].x = x;
                cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].y = y;
            } else {
                cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].x = 0;
                cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].y = 0;
            }
            cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].visible = visible;
            cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].iconId = cursorFlags & BATTLE_UI_CURSOR_ICON_MASK;
        }
    }
}

void SetBattleCursorSelectionCount(s32 cursorSelector, s32 remainingSelections) {
    if ((cursorSelector & BATTLE_UI_CURSOR_SELECTOR_MASK) >= BATTLE_UI_CURSOR_SECONDARY) {
        ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY].remainingSelections = remainingSelections;
    } else {
        ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY].remainingSelections = remainingSelections;
    }
}


void SetBattleCursorLayer(s32 cursorSelector, s32 layer) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    if (cursorSelector < 0) {
        BattleUiCursor *secondary = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY];
        BattleUiCursor *primary = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY];

        secondary->layer = layer;
        primary->layer = layer;
    } else if ((cursorSelector & BATTLE_UI_CURSOR_SELECTOR_MASK) >= BATTLE_UI_CURSOR_SECONDARY) {
        BattleUiCursor *cursor = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY];
        cursor->layer = layer;
    } else {
        BattleUiCursor *cursor = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY];
        cursor->layer = layer;
    }
}

void SetBattleFocusedDialog(s32 dialogIndex) {
    setFocusedDialog(dialogIndex);
}

void RenderBattleAnimationFrames(s32 frameCount) {
    renderDisplay(frameCount);
}

static void RenderBattleUiOverlayPackets(P_TAG *orderingTable) {
    u8 *packetCursor;

    packetCursor = getDisplayListHead();
    packetCursor = LinkBattleDisplayList(orderingTable, packetCursor);
    packetCursor = drawBattleCountdown(orderingTable, packetCursor);
    storeGpuPacket(packetCursor);

    battleUiScratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    KEEP_ALIVE(battleUiScratch);

    packetCursor = getDisplayListHead();
    packetCursor = RunBattleUiTaskPacketCallbacks(orderingTable, packetCursor);
    storeGpuPacket(packetCursor);
}

void RenderBattleHudAndUpdateTargetProjections(u32 *orderingTable, DRAWENV *drawEnv, s32 frameCount) {
    BattleTargetBottomAnchorBuffer bottomAnchors;
    u8 unusedProjectionWorkspace[sizeof(bottomAnchors)];
    u16 visibleTargetMask;

    g_activeDrawEnv = drawEnv;
    RenderBattleAnimationFrames(frameCount);
    RenderBattleUiOverlayPackets((P_TAG *)orderingTable);
    AdvanceBattleTargetProjectionWriteFrame();
    visibleTargetMask = ProjectBattleTargetBottomAnchors(
        &bottomAnchors, unusedProjectionWorkspace, g_battleTargetProjectionAndCameraFlags
    );
    WriteBattleTargetProjectionFrame(
        bottomAnchors.coordinates, unusedProjectionWorkspace, g_battleTargetProjectionAndCameraFlags, visibleTargetMask
    );
    BuildBattleTargetNavigationLinks(g_battleTargetProjectionAndCameraFlags);
}


void PresentBattleFrameAndUpdateVibration(u32 vsyncInterval, DISPENV *displayEnv, DRAWENV *drawEnv,
                                          DRAWENV *previousDrawEnv) {
    u16 *uiFlags;
    u16 flags;

    g_activeDrawEnv = drawEnv;
    vsyncInterval = vsyncInterval != 0 ? vsyncInterval : BATTLE_MIN_DISPLAY_VSYNC_INTERVAL;
    WaitForBattleDisplaySwap(vsyncInterval, displayEnv, previousDrawEnv);

    if (getOpenDialogScale(BATTLE_MESSAGE_WINDOW_ID) == BATTLE_DIALOG_FULLY_OPEN) {
        getDialogRect(BATTLE_MESSAGE_WINDOW_ID, &g_battleMessageOverlapRect);
        ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->checkCursorOverlap = 1;
    } else {
        ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->checkCursorOverlap = 0;
    }

    PlayQueuedBattleVibrations();

    if (((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->flags.masks.ui & BATTLE_UI_FLAG_RESTART_VIBRATION) {
        startVibration(g_unpauseVibrationPattern, BATTLE_UNPAUSE_VIBRATION_INDEX, BATTLE_UNPAUSE_VIBRATION_PRIORITY);
        flags = ((BattleScratchpadLayout *)BATTLE_SCRATCHPAD_BASE)->ui.flags.masks.ui;
        flags &= ~BATTLE_UI_FLAG_RESTART_VIBRATION;
        uiFlags = &((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->flags.masks.ui;
        *uiFlags = flags;
    }

    if (g_battleVibrationSuppressed == 0) {
        stepVibrations();
    } else {
        EnterCriticalSection();
        SetVibrationIntensity(BATTLE_CONTROLLER_INDEX, 0, 0);
        ExitCriticalSection();
    }

    PutDrawEnv(drawEnv);
    swapDisplayList();
}

static void ResetBattleUiSelectionMode(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    battleUiScratch->frame.fields.packetReady = 0;
    scratch->battleUiMode = BATTLE_UI_MODE_INACTIVE;
}

void CleanupBattleSubsystems(void) {
    const BattleUiScratch *scratch;
    s32 dialogIndex;

    SetPlayTimePaused(0);
    battleUiScratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    KEEP_ALIVE(battleUiScratch);

    EnterCriticalSection();
    resetAllDialogs();
    stopVibration(BATTLE_VIBRATION_STOP_ALL);
    closeThreadSafe(g_battleUiThreadId);
    setCountdownVisible(0);
    ExitCriticalSection();

    SetAutoRepeatButtonMask(0, BATTLE_REPEAT_GROUP_NON_DIRECTIONAL, BATTLE_REPEAT_NON_DIRECTIONAL_BUTTONS);
    SetAutoRepeatButtonMask(0, BATTLE_REPEAT_GROUP_VERTICAL, BATTLE_REPEAT_VERTICAL_BUTTONS);
    SetAutoRepeatButtonMask(0, BATTLE_REPEAT_GROUP_HORIZONTAL, BATTLE_REPEAT_HORIZONTAL_BUTTONS);
    SetAutoRepeatButtonMask(0, BATTLE_REPEAT_GROUP_START_SELECT, BATTLE_REPEAT_START_SELECT);
    SetVibrationIntensity(BATTLE_CONTROLLER_INDEX, 0, 0);

    for (dialogIndex = 0; dialogIndex < BATTLE_DIALOG_SLOT_COUNT; dialogIndex++) {
        SetBattleDialogTextOrigin(dialogIndex, 0, 0);
    }

    scratch = (const BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    if (scratch->frame.fields.targetListMode) {
        g_gameState.config.flags |= CONFIG_TARGET_LIST;
    } else {
        g_gameState.config.flags &= ~CONFIG_TARGET_LIST;
    }

    WaitForGamePadDetection();
}

void InitializeBattleUiScratch(void) {
    BattleUiCursor *cursor = &((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->cursors[BATTLE_UI_CURSOR_INDEX_SECONDARY];
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    GameState *gameState;

    cursor->backupSource = BATTLE_UI_SECONDARY_BACKUP;
    cursor->boundsOrigin = BATTLE_UI_SECONDARY_BACKUP;
    cursor->packedDimensions = BATTLE_UI_CURSOR_PACKED_DIMENSIONS;
    cursor->overlapFlags = 0;
    cursor->remainingSelections = 0;

    cursor = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY];
    cursor->backupSource = BATTLE_UI_PRIMARY_BACKUP;
    cursor->boundsOrigin = BATTLE_UI_PRIMARY_BACKUP;
    cursor->packedDimensions = BATTLE_UI_CURSOR_PACKED_DIMENSIONS;
    cursor->overlapFlags = 0;
    cursor->remainingSelections = 0;

    scratch->flags.masks.window = 0;
    scratch->checkCursorOverlap = 0;
    scratch->battleUiMode = BATTLE_UI_MODE_NORMAL;
    SetBattleUiSpriteColorCode(BATTLE_UI_INITIAL_SPRITE_COLOR_VALUE);
    if (g_gameState.config.flags & CONFIG_TARGET_LIST) {
        scratch->frame.fields.targetListMode = 1;
    } else {
        scratch->frame.fields.targetListMode = 0;
    }
    gameState = &g_gameState;
    scratch->drawOrigin.packed = 0;
    scratch->input.packed[0] = 0;
    scratch->input.packed[1] = 0;
    scratch->input.packed[2] = 0;
    scratch->flags.masks.ui = 0;
    scratch->frame.fields.forceTargetList = 0;
    SeedBattleUiRandom(gameState->mainData.playTimeSeconds & BATTLE_UI_RANDOM_MASK);
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object17", DrawBattleIconString);

s32 CanAdvanceBattleAtb(void) {
    BattleUiScratch *scratch;
    s32 battleUiMode;
    s32 canAdvance;

    if (!(g_gameState.config.flags & CONFIG_ATB)) {
        return 1;
    }

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    battleUiMode = scratch->battleUiMode;
    if (battleUiMode == BATTLE_UI_MODE_NORMAL || battleUiMode < 0) {
        return 1;
    }

    if (!(scratch->flags.masks.ui & BATTLE_UI_FLAG_ATB_WAIT_REQUEST)) {
        canAdvance = 1;
    } else {
        canAdvance = HasBattleReadyPartyMember();
        if (canAdvance != 0) {
            canAdvance = 0;
        } else {
            canAdvance = 1;
        }
    }
    return canAdvance;
}

void QueueBattleHudDisplayRequest(void) {
    BattleUiScratch *scratch;

    EnterCriticalSection();
    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_REQUEST_PARTY_HUD;
    ExitCriticalSection();
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object17", InitializeBattleUi);

void PlayBattleUiSoundIfUnpaused(s32 soundIndex) {
    EnterCriticalSection();
    if (IsBattleUiPaused() == 0) {
        sendSpuCommand(soundIndex);
    }
    ExitCriticalSection();
}

/** Return the next ready party slot, wrapping to the head of the list. */
s32 GetNextBattleReadyPartyMember(s32 partySlotIndex) {
    BattleUiReadyPartyMemberNode *currentNode;
    BattleUiReadyPartyMemberNode *listHead;

    currentNode = g_battleReadyPartyListHead;
    listHead = currentNode;

findNode:
    if (currentNode != 0) {
        goto checkNode;
    }

returnFirst:
    partySlotIndex = BATTLE_UI_NO_SELECTED_PARTY_MEMBER;

    if (listHead != 0) {
        partySlotIndex = listHead->partySlotIndex;
    }

    goto done;

checkNode:
    if (currentNode->partySlotIndex == partySlotIndex) {
        currentNode = currentNode->next;

        if (currentNode != 0) {
            partySlotIndex = currentNode->partySlotIndex;
            goto done;
        }
    }

    if (currentNode == 0) {
        goto returnFirst;
    }

    currentNode = currentNode->next;
    goto findNode;

done:
    return partySlotIndex;
}

void RemoveBattleReadyPartyMember(s32 partySlotIndex) {
    BattleUiReadyPartyMemberNode **link = &g_battleReadyPartyListHead;
    BattleUiReadyPartyMemberNode *node = *link;
    BattleUiReadyPartyMemberNode *nextNode;

    if (node == 0) {
        return;
    }
findNode:
    if (node == 0) {
        return;
    }
    if (node->partySlotIndex == partySlotIndex) {
        nextNode = node->next;
        node->inReadyList = 0;
        node->next = 0;
        *link = nextNode;
        return;
    }
    link = &node->next;
    node = *link;
    goto findNode;
}

void AddBattleReadyPartyMember(s32 partySlotIndex) {
    BattleUiReadyPartyMemberNode *node = &g_battleReadyPartyNodes[partySlotIndex];
    BattleUiReadyPartyMemberNode **link = &g_battleReadyPartyListHead;
    BattleUiReadyPartyMemberNode *nextNode;

    if (node->inReadyList == 0) {
findTail:
        nextNode = *link;
        if (nextNode != 0) {
            link = &nextNode->next;
            goto findTail;
        }
        node->inReadyList = 1;
        node->next = 0;
        *link = node;
    }
}

s32 GetBattleReadyPartyMemberCount(void) {
    return g_battleReadyPartyMemberCount;
}

s32 CanSwitchBattleCommandPartyMember(void) {
    return 1;
}

static s32 HasBattleReadyPartyMember(void) {
    return g_battleReadyPartyMask != 0;
}

s32 IsBattlePartyMemberReady(s32 partySlotIndex) {
    u32 partySlotMask;
    u32 readySlotBit;

    if (partySlotIndex < 0) {
        return 0;
    }
    partySlotMask = 1U << partySlotIndex;
    readySlotBit = g_battleReadyPartyMask & partySlotMask;
    return readySlotBit != 0;
}

static void UpdateBattleReadyPartyMemberCount(void) {
    s32 readyPartyMemberCount;
    s32 bitIndex;
    u32 readyBit;
    u32 readyPartyMask;

    readyPartyMemberCount = 0;
    bitIndex = readyPartyMemberCount;
    readyBit = 1;
    readyPartyMask = g_battleReadyPartyMask;

    for (; bitIndex < BATTLE_READY_PARTY_MASK_BIT_COUNT; bitIndex++) {
        if (readyPartyMask & (readyBit << bitIndex)) {
            readyPartyMemberCount++;
        }
    }
    g_battleReadyPartyMemberCount = readyPartyMemberCount;
}

void ProcessBattleUiCommandQueue(void) {
    BattleActionQueueEntry *entry;
    BattleActionQueueEntry *commandEntry;
    s32 remainingCommands;
    s16 commandId;
    u32 partyMemberMask;
    s32 nextPartySlotIndex;
    s32 selectedPartySlotIndex;

    remainingCommands = GetBattleActionQueueCount(&g_battleUiCommandQueue);

    if (remainingCommands > 0) {
        do {
            entry = PeekBattleActionQueueEntry(&g_battleUiCommandQueue);

            if (entry != 0) {
                commandEntry = entry;
                partyMemberMask = entry->identifier.partySlotIndex;
                commandId = entry->commandId;
                partyMemberMask = 1U << partyMemberMask;

                switch (commandId) {
                case BATTLE_UI_COMMAND_ENABLE_TASKS:
                    if ((battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_TASKS_ENABLED) == 0) {
                        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                    }

                    battleUiScratch->flags.masks.ui |= BATTLE_UI_FLAG_TASKS_ENABLED;
                    break;

                case BATTLE_UI_COMMAND_DISABLE_TASKS:
                    battleUiScratch->flags.masks.ui &= ~BATTLE_UI_FLAG_TASKS_ENABLED;
                    break;

                case BATTLE_UI_COMMAND_PARTY_MEMBER_READY:
                    AddBattleReadyPartyMember(commandEntry->identifier.partySlotIndex);

                    if (g_battleReadyPartyMask == 0) {
                        SelectBattlePartyMember(commandEntry->identifier.partySlotIndex);
                    }

                    g_battleReadyPartyMask |= partyMemberMask;

                    UpdateBattleReadyPartyMemberCount();
                    break;

                case BATTLE_UI_COMMAND_PARTY_MEMBER_NOT_READY:
                    nextPartySlotIndex = GetNextBattleReadyPartyMember(commandEntry->identifier.partySlotIndex);

                    RemoveBattleReadyPartyMember(commandEntry->identifier.partySlotIndex);

                    selectedPartySlotIndex = GetSelectedBattlePartyMember();

                    g_battleReadyPartyMask &= ~partyMemberMask;

                    UpdateBattleReadyPartyMemberCount();

                    if (g_battleReadyPartyMask == 0) {
                        SelectBattlePartyMember(BATTLE_UI_NO_SELECTED_PARTY_MEMBER);
                    } else if (selectedPartySlotIndex == commandEntry->identifier.partySlotIndex) {
                        SelectBattlePartyMember(nextPartySlotIndex);
                    }
                    break;

                case BATTLE_UI_COMMAND_REQUEST_HUD_DISPLAY:
                    RequestBattleHudDisplay();
                    break;
                }
            }

            DiscardFirstBattleActionQueueEntry(&g_battleUiCommandQueue);
            remainingCommands--;
        } while (remainingCommands > 0);
    }
}

/* The original PS1 return is 8 if the allocator returns NULL; no caller uses it. */
BattleActionQueueArguments *EnqueueBattleUiCommand(s32 partySlotIndex, s32 commandId, s32 priority, u32 commandData) {
    BattleActionQueueEntry *entry;

    if (partySlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        return NULL;
    }

    EnterCriticalSection();
    entry = AllocateBattleActionQueueEntry(&g_battleUiCommandQueue, priority & BATTLE_ACTION_QUEUE_PRIORITY_MASK);

    if (entry != NULL) {
        entry->identifier.partySlotIndex = partySlotIndex;
        entry->commandId = commandId;
        entry->commandData.rawData = commandData;
    }

    ExitCriticalSection();
    return &entry->arguments;
}

void ClearBattleReadyPartyMask(void) {
    g_battleReadyPartyMask = 0;
}

static void InitializeBattleUiCommandRuntime(void) {
    BattleUiScratch *scratch;
    s32 readyListNodeIndex;

    InitializeBattleActionQueue(&g_battleUiCommandQueue, &g_battleUiCommandQueueNodePool,
                                g_battleUiCommandQueueEntries, BATTLE_UI_COMMAND_QUEUE_CAPACITY);
    ClearBattleReadyPartyMask();

    scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    readyListNodeIndex = 0;
    scratch->flags.masks.ui |= BATTLE_UI_FLAG_TASKS_ENABLED;

    do {
        g_battleReadyPartyNodes[readyListNodeIndex].partySlotIndex = readyListNodeIndex;
        g_battleReadyPartyNodes[readyListNodeIndex].inReadyList = 0;
        g_battleReadyPartyNodes[readyListNodeIndex].next = 0;
        readyListNodeIndex++;
    } while (readyListNodeIndex < BATTLE_UI_READY_LIST_NODE_COUNT);

    g_battleReadyPartyListHead = 0;
    g_battleReadyPartyMemberCount = 0;
}

void RequestBattleHudDisplay(void) {
    if (g_battleHudDisplayState.state < BATTLE_HUD_DISPLAY_STATE_REQUESTED) {
        g_battleHudDisplayState.state = BATTLE_HUD_DISPLAY_STATE_REQUESTED;
    }
}

void UpdateBattleHudTransitionAndRedrawBounds(void) {
    BattleHudDisplayState *display;
    BattleHudDisplayState *transition;
    s32 state;
    s32 progress;

    state = g_battleHudDisplayState.state;
    display = &g_battleHudDisplayState;
    transition = display;

dispatch:
    switch (state) {
    case BATTLE_HUD_DISPLAY_STATE_IDLE:
        display->state = BATTLE_HUD_DISPLAY_STATE_WAITING;
        break;
    case BATTLE_HUD_DISPLAY_STATE_WAITING:
        break;
    case BATTLE_HUD_DISPLAY_STATE_REQUESTED:
        display->state = BATTLE_HUD_DISPLAY_STATE_OPENING;
    case BATTLE_HUD_DISPLAY_STATE_OPENING:
        progress = transition->displayTransitionProgress;
        NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
        progress += BATTLE_HUD_TRANSITION_STEP;
        if (progress >= BATTLE_HUD_TRANSITION_COMPLETE) {
            transition->displayTransitionProgress = BATTLE_HUD_TRANSITION_COMPLETE;
            state = BATTLE_HUD_DISPLAY_STATE_FINISH;
            goto dispatch;
        }
        transition->displayTransitionProgress = progress;
        break;
    case BATTLE_HUD_DISPLAY_STATE_FINISH:
        display->state = BATTLE_HUD_DISPLAY_STATE_OPEN;
        break;
    case BATTLE_HUD_DISPLAY_STATE_OPEN:
        break;
    }

    battleUiScratch->workRect.rect.x = BATTLE_HUD_NAME_LEFT;
    battleUiScratch->workRect.rect.y = BATTLE_HUD_ROW_BASE_Y;
    battleUiScratch->workRect.rect.w = BATTLE_HUD_RIGHT_X - BATTLE_HUD_NAME_LEFT;
    battleUiScratch->workRect.rect.h = BATTLE_PARTY_SLOT_COUNT * BATTLE_HUD_ROW_HEIGHT;
    ExpandBattleUiRedrawBounds(&battleUiScratch->workRect.rect);
}

static s32 ClipBattleHudWorkRect(void) {
    s32 workTop;
    s32 clipLeft;
    s32 clipTop;
    s32 clippedLeft;
    s32 workLeft;
    s32 clippedTop;
    s32 clippedRight;
    s32 clippedBottom;
    s32 workRight;
    s32 workBottom;
    s32 clipBottom;
    s32 clipRight;

    if (g_battleHudDisplayState.displayTransitionProgress == BATTLE_HUD_TRANSITION_COMPLETE) {
        return 1;
    }

    workLeft = battleUiScratch->workRect.rect.x;
    clipLeft = battleUiScratch->clipRect.rect.x;
    workRight = workLeft + battleUiScratch->workRect.rect.w - 1;
    workTop = battleUiScratch->workRect.rect.y;
    clipTop = battleUiScratch->clipRect.rect.y;
    workBottom = workTop + battleUiScratch->workRect.rect.h - 1;
    clipRight = clipLeft + battleUiScratch->clipRect.rect.w - 1;
    clipBottom = clipTop + battleUiScratch->clipRect.rect.h - 1;
    clippedLeft = clipLeft;

    if (workLeft >= clippedLeft) {
        clippedLeft = workLeft;
    }

    clippedRight = clipRight;
    clippedTop = clipTop;

    if (workTop >= clippedTop) {
        clippedTop = workTop;
    }

    if (clippedRight >= workRight) {
        clippedRight = workRight;
    }

    clippedBottom = clipBottom;

    if (clippedBottom >= workBottom) {
        clippedBottom = workBottom;
    }

    if (clippedLeft < clippedRight && clippedTop < clippedBottom) {
        battleUiScratch->workRect.rect.w = clippedRight - clippedLeft + 1;
        battleUiScratch->workRect.rect.x = clippedLeft;
        battleUiScratch->workRect.rect.y = clippedTop;
        battleUiScratch->workRect.rect.h = clippedBottom - clippedTop + 1;
        return 1;
    }
    return 0;
}

void ResetBattleHudTransition(void) {
    BattleHudDisplayState *display = &g_battleHudDisplayState;
    display->state = BATTLE_HUD_DISPLAY_STATE_IDLE;
    display->displayTransitionProgress = 0;
}

void FormatBattleHudCurrentHp(s32 displayHpFixed, u8 *currentHpDigits) {
    u8 digitBuffer[BATTLE_HUD_HP_TEXT_SIZE];
    u8 *visibleDigits;
    u8 firstDigit;
    u8 secondDigit;

    intToDecStringShort(displayHpFixed / BATTLE_HUD_HP_FIXED_ONE, digitBuffer, ICON_THIN_DIGIT_0);
    visibleDigits = &digitBuffer[1];
    replaceLeadingZeros(visibleDigits, BATTLE_HUD_HP_DIGIT_COUNT - 1, ICON_THIN_DIGIT_0, ICON_THIN_SLASH);
    firstDigit = digitBuffer[1];
    secondDigit = visibleDigits[1];
    currentHpDigits[0] = firstDigit;
    currentHpDigits[1] = secondDigit;
    firstDigit = visibleDigits[2];
    secondDigit = visibleDigits[3];
    currentHpDigits[2] = firstDigit;
    currentHpDigits[3] = secondDigit;
}

void SetBattleHudHpValues(s32 hpIndex, BattleHudEntry *entry, s32 currentHp, s32 maxHp) {
    BattleHudHpValue *hpValue = &entry->hp[hpIndex];
    u8 digitBuffer[BATTLE_HUD_HP_TEXT_SIZE];
    u8 *sourceDigit;
    u8 *maxHpDigit;

    hpValue->targetHp = currentHp;
    hpValue->maxHp = maxHp;
    if (hpIndex == BATTLE_HUD_HP_GF) {
        hpValue->displayHpFixed = currentHp * BATTLE_HUD_HP_FIXED_ONE;
    }
    FormatBattleHudCurrentHp(hpValue->displayHpFixed, hpValue->currentHpDigits);
    hpValue->hpAnimationStepFixed = (maxHp * BATTLE_HUD_HP_FIXED_ONE) / BATTLE_HUD_HP_STEP_DIVISOR;
    if (hpValue->hpAnimationStepFixed == 0) {
        hpValue->hpAnimationStepFixed = BATTLE_HUD_HP_FIXED_ONE;
    }
    intToDecStringShort(maxHp, digitBuffer, ICON_THIN_DIGIT_0);
    sourceDigit = &digitBuffer[1];
    maxHpDigit = hpValue->maxHpDigits;
    for (hpIndex = 0; hpIndex < BATTLE_HUD_HP_DIGIT_COUNT; hpIndex++) {
        *maxHpDigit++ = *sourceDigit++;
    }
    replaceLeadingZeros(hpValue->maxHpDigits, BATTLE_HUD_HP_DIGIT_COUNT - 1, ICON_THIN_DIGIT_0, ICON_THIN_SLASH);
}

/* The original gauge calculations assume initialized ATB and active summon timers. */
void UpdateBattlePartyHudEntries(void) {
    BattleHudEntry *entry;
    BattleCharData *character;
    BattleHudHpValue *value;
    s32 hudRowIndex;
    s32 hpIndex;
    s32 displayedHpFixed;
    s32 targetHpFixed;
    s32 hpAnimationStepFixed;
    s32 gfGaugeWidth;
    s32 previousGfGaugeWidth;
    s32 clampedGfGaugeWidth;
    s32 atbGaugeWidth;
    s32 previousAtbGaugeWidth;
    s32 clampedAtbGaugeWidth;
    s32 gfTransitionProgress;
    s32 gfNameWidth;
    u8 gfDisplayFlags;
    u8 latchedGfDisplayFlags;

    entry = g_battleHudEntries;
    hudRowIndex = 0;

    do {
        if (entry->active == BATTLE_HUD_ENTRY_ACTIVE) {
            character = &g_battleChars.chars[entry->partySlotIndex];

            entry->battleStatusMask = character->battleStatus;
            entry->persistentStatusMask = character->persistentStatus;

            if ((entry->gfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) == 0) {
                if ((character->summoningCountDownInProgress & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) != 0) {
                    entry->gfName = getMagicNamePtr(character->summoningGfId);

                    gfNameWidth = getFirstLineWidth(entry->gfName);
                    entry->gfNameWidth = gfNameWidth;
                    entry->gfNameOffsetX = ((BATTLE_HUD_GF_SLIDE_DISTANCE - gfNameWidth) / 2) + 1;

                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);

                    SetBattleHudHpValues(
                        BATTLE_HUD_HP_GF,
                        entry,
                        character->summoningCurrentHp,
                        (s16)character->summoningMaxHp
                    );
                }
            } else {
                if ((character->summoningCountDownInProgress & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) == 0) {
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                }
            }

            SetBattleHudHpValues(
                BATTLE_HUD_HP_CHARACTER,
                entry,
                character->currentHp,
                character->maxHp
            );

            gfDisplayFlags = character->summoningCountDownInProgress;
            latchedGfDisplayFlags = entry->latchedGfDisplayFlags | gfDisplayFlags;
            entry->gfDisplayFlags = gfDisplayFlags;
            entry->latchedGfDisplayFlags = latchedGfDisplayFlags;

            if ((gfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) != 0) {
                gfTransitionProgress = entry->gfTransitionProgress;
                gfTransitionProgress += BATTLE_HUD_GF_TRANSITION_STEP;

                if (gfTransitionProgress > BATTLE_HUD_GF_TRANSITION_LIMIT) {
                    gfTransitionProgress = BATTLE_HUD_GF_TRANSITION_LIMIT;
                } else {
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_COMMAND_MENU);
                }

                entry->gfTransitionProgress = gfTransitionProgress;

                gfGaugeWidth = (character->summoningTimeLeft * BATTLE_HUD_GAUGE_MAX_WIDTH) / character->summoningTime;
                previousGfGaugeWidth = entry->gfSummonGaugeWidth;

                if (gfGaugeWidth >= 0) {
                    if (gfGaugeWidth <= BATTLE_HUD_GAUGE_MAX_WIDTH) {
                        clampedGfGaugeWidth = gfGaugeWidth;
                    } else {
                        clampedGfGaugeWidth = BATTLE_HUD_GAUGE_MAX_WIDTH;
                    }
                } else {
                    clampedGfGaugeWidth = 0;
                }

                gfGaugeWidth = clampedGfGaugeWidth;
                entry->gfSummonGaugeWidth = gfGaugeWidth;

                if (previousGfGaugeWidth != gfGaugeWidth) {
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                }
            } else {
                if ((latchedGfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) == 0) {
                    entry->gfTransitionProgress = 0;
                }
            }

            entry->hp[BATTLE_HUD_HP_CHARACTER].targetHp = character->currentHp;
            entry->hp[BATTLE_HUD_HP_GF].targetHp = character->summoningCurrentHp;

            value = entry->hp;

            for (hpIndex = 0; hpIndex < BATTLE_HUD_HP_VALUE_COUNT; hpIndex++, value++) {
                if ((entry->gfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) == 0) {
                    if (hpIndex == BATTLE_HUD_HP_GF) {
                        break;
                    }
                }

                targetHpFixed = value->targetHp;
                targetHpFixed <<= BATTLE_HUD_HP_FIXED_SHIFT;
                displayedHpFixed = value->displayHpFixed;
                hpAnimationStepFixed = value->hpAnimationStepFixed;

                if (displayedHpFixed < targetHpFixed) {
                    displayedHpFixed += hpAnimationStepFixed;

                    if (targetHpFixed < displayedHpFixed) {
                        displayedHpFixed = targetHpFixed;
                    }

                    FormatBattleHudCurrentHp(displayedHpFixed, value->currentHpDigits);
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                } else if (targetHpFixed < displayedHpFixed) {
                    displayedHpFixed -= hpAnimationStepFixed;

                    if (displayedHpFixed < targetHpFixed) {
                        displayedHpFixed = targetHpFixed;
                    }

                    if (displayedHpFixed < 0) {
                        displayedHpFixed = 0;
                    }

                    FormatBattleHudCurrentHp(displayedHpFixed, value->currentHpDigits);
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                }

                value->displayHpFixed = displayedHpFixed;
            }

            atbGaugeWidth = ((s32)character->currentAtb * BATTLE_HUD_GAUGE_MAX_WIDTH) / (s32)character->maxAtb;
            previousAtbGaugeWidth = entry->atbGaugeWidth;

            if (atbGaugeWidth >= 0) {
                if (atbGaugeWidth <= BATTLE_HUD_GAUGE_MAX_WIDTH) {
                    clampedAtbGaugeWidth = atbGaugeWidth;
                } else {
                    clampedAtbGaugeWidth = BATTLE_HUD_GAUGE_MAX_WIDTH;
                }
            } else {
                clampedAtbGaugeWidth = 0;
            }

            atbGaugeWidth = clampedAtbGaugeWidth;

            if (previousAtbGaugeWidth != atbGaugeWidth) {
                NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
            }

            entry->atbGaugeWidth = atbGaugeWidth;

            if ((entry->latchedGfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) != 0) {
                if ((u32)(entry->gfTransitionProgress - 1) < BATTLE_HUD_GF_TRANSITION_LIMIT - 1) {
                    NormalizeBattleUiTaskStates(BATTLE_UI_TASK_PARTY_HUD);
                }
            }
        }

        hudRowIndex++;
        entry++;
    } while (hudRowIndex < BATTLE_PARTY_SLOT_COUNT);

    UpdateBattleHudTransitionAndRedrawBounds();
}

u8 *RenderBattleHudGfHpDigits(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY) {
    const BattleHudHpValue *gfHp;
    const u8 *currentHpDigit;
    u32 displayHpFixed;
    s32 shiftedMaxHp;
    s32 targetHp;
    s32 savedDrawY;
    s32 digitIconId;
    s32 iconClutOffset;
    s32 digitIndex;

    gfHp = &entry->hp[BATTLE_HUD_HP_GF];

    shiftedMaxHp = (u32)(u16)gfHp->maxHp << BATTLE_HUD_MAX_HP_SIGN_SHIFT;
    displayHpFixed = gfHp->displayHpFixed;
    savedDrawY = drawY;
    targetHp = gfHp->targetHp;

    if ((displayHpFixed >> BATTLE_HUD_HP_FIXED_SHIFT) == 0) {
        iconClutOffset = BATTLE_HUD_ZERO_HP_CLUT_OFFSET;
    } else {
        iconClutOffset = (targetHp < (shiftedMaxHp >> (BATTLE_HUD_MAX_HP_SIGN_SHIFT +
            BATTLE_HUD_CRITICAL_HP_DIVISOR_SHIFT))) << BATTLE_HUD_CRITICAL_HP_CLUT_SHIFT;
    }

    battleUiScratch->iconClutOffset = iconClutOffset;

    currentHpDigit = gfHp->currentHpDigits;
    digitIndex = 0;

    do {
        digitIconId = *currentHpDigit++;

        if (digitIconId < BATTLE_HUD_HP_DIGIT_ICON_LIMIT) {
            battleUiScratch->iconId = digitIconId;

            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, drawX, savedDrawY);
        }

        digitIndex++;
        drawX += BATTLE_HUD_HP_DIGIT_SPACING;
    } while (digitIndex < BATTLE_HUD_HP_DIGIT_COUNT);

    return packetCursor;
}

u8 *RenderBattleHudCharacterHpDigits(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY) {
    const BattleHudHpValue *characterHp;
    const u8 *currentHpDigit;
    u32 persistentStatusMask;
    s32 maxHp;
    s32 targetHp;
    s32 criticalHp;
    s32 digitIconId;
    s32 iconClutOffset;
    s32 digitIndex;

    iconClutOffset = -1;

    if ((entry->latchedGfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) != 0) {
        if (entry->gfTransitionProgress == BATTLE_HUD_GF_TRANSITION_LIMIT) {
            return packetCursor;
        }
    }

    persistentStatusMask = entry->persistentStatusMask;
    characterHp = &entry->hp[BATTLE_HUD_HP_CHARACTER];

    targetHp = characterHp->targetHp;
    maxHp = characterHp->maxHp;

    if ((persistentStatusMask & STATUS_KO) != 0) {
        if (((u32)characterHp->displayHpFixed >> BATTLE_HUD_HP_FIXED_SHIFT) == 0) {
            iconClutOffset = BATTLE_HUD_ZERO_HP_CLUT_OFFSET;
        }
    }

    criticalHp = maxHp >> BATTLE_HUD_CRITICAL_HP_DIVISOR_SHIFT;

    if (iconClutOffset < 0) {
        iconClutOffset = (targetHp < criticalHp) << BATTLE_HUD_CRITICAL_HP_CLUT_SHIFT;
    }

    battleUiScratch->iconClutOffset = iconClutOffset;

    currentHpDigit = characterHp->currentHpDigits;
    digitIndex = 0;

    do {
        digitIconId = *currentHpDigit++;

        if (digitIconId < BATTLE_HUD_HP_DIGIT_ICON_LIMIT) {
            battleUiScratch->iconId = digitIconId;

            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, drawX, drawY);
        }

        digitIndex++;
        drawX += BATTLE_HUD_HP_DIGIT_SPACING;
    } while (digitIndex < BATTLE_HUD_HP_DIGIT_COUNT);

    return packetCursor;
}

u8 *RenderBattlePartyPanelCurrentHp(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY) {
    const u8 *currentHpDigit;
    u32 persistentStatusMask;
    s32 maxHp;
    s32 targetHp;
    s32 digitIconId;
    s32 clutOffset;
    s32 digitIndex;
    const BattleHudHpValue *characterHp;

    persistentStatusMask = entry->persistentStatusMask;
    characterHp = &entry->hp[BATTLE_HUD_HP_CHARACTER];

    targetHp = characterHp->targetHp;
    maxHp = characterHp->maxHp;

    if ((persistentStatusMask & STATUS_KO) != 0 && characterHp->displayHpFixed == 0) {
        clutOffset = BATTLE_HUD_ZERO_HP_CLUT_OFFSET;
    } else {
        clutOffset = (targetHp < (maxHp >> BATTLE_HUD_CRITICAL_HP_DIVISOR_SHIFT)) << BATTLE_HUD_CRITICAL_HP_CLUT_SHIFT;
    }

    battleUiScratch->iconClutOffset = clutOffset;

    currentHpDigit = characterHp->currentHpDigits;
    digitIndex = 0;

    do {
        digitIconId = *currentHpDigit++;

        if (digitIconId < BATTLE_HUD_HP_DIGIT_ICON_LIMIT) {
            battleUiScratch->iconId = digitIconId;
            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, drawX, drawY);
        }

        digitIndex++;
        drawX += BATTLE_HUD_HP_DIGIT_SPACING;
    } while (digitIndex < BATTLE_HUD_HP_DIGIT_COUNT);

    return packetCursor;
}

u8 *RenderBattlePartyPanelMaxHp(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY) {
    const BattleHudHpValue *characterHp;
    const u8 *maxHpDigits;
    s32 hpDigitClutOffset;
    s32 digitIconId;
    s32 digitIndex;

    maxHpDigits = entry->hp[BATTLE_HUD_HP_CHARACTER].maxHpDigits;
    hpDigitClutOffset = 0;
    characterHp = &entry->hp[BATTLE_HUD_HP_CHARACTER];

    if (entry->persistentStatusMask & STATUS_KO) {
        if (characterHp->displayHpFixed == 0) {
            hpDigitClutOffset = BATTLE_HUD_ZERO_HP_CLUT_OFFSET;
        }
    }

    drawX++;

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_THIN_SLASH;

    packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, drawX, drawY);

    drawX += BATTLE_PARTY_PANEL_MAX_HP_DIGIT_OFFSET;
    digitIndex = 0;
    battleUiScratch->iconClutOffset = hpDigitClutOffset;

    do {
        digitIconId = *maxHpDigits++;
        if (digitIconId < BATTLE_HUD_HP_DIGIT_ICON_LIMIT) {
            battleUiScratch->iconId = digitIconId;
            packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, drawX, drawY);
        }

        digitIndex++;
        drawX += BATTLE_HUD_HP_DIGIT_SPACING;
    } while (digitIndex < BATTLE_HUD_HP_DIGIT_COUNT);

    return packetCursor;
}

u8 *RenderBattleHudGfRowTransition(const BattleHudEntry *entry, P_TAG *orderingTable, u8 *packetCursor) {
    union BattleUiDrawArea renderArea;
    s32 gfRowX;
    s32 rowX;
    s32 textY;
    s32 gfNameOffsetX;
    s32 gfHpX;

    renderArea.rect.x = 0;
    renderArea.rect.y = 0;
    renderArea.rect.w = BATTLE_HUD_RIGHT_X;
    renderArea.rect.h = BATTLE_UI_DRAW_AREA_HEIGHT;

    if (entry->gfTransitionProgress != 0) {
        gfRowX = g_animCurveFadeIn[entry->gfTransitionProgress];
        textY = entry->rowY;
        gfRowX = BATTLE_HUD_GF_TRANSITION_LIMIT - gfRowX;
        gfRowX = (gfRowX * BATTLE_HUD_GF_SLIDE_DISTANCE) / BATTLE_HUD_GF_TRANSITION_LIMIT;
        rowX = entry->rowX;
        gfRowX = BATTLE_HUD_GF_SLIDE_DISTANCE - gfRowX;

        battleUiScratch->workRect.rect.y = textY;
        textY += BATTLE_HUD_HP_DIGITS_OFFSET_Y;
        battleUiScratch->workRect.rect.w = BATTLE_HUD_GF_ROW_WIDTH;
        battleUiScratch->workRect.rect.h = BATTLE_HUD_ROW_HEIGHT;
        gfRowX += rowX;
        battleUiScratch->workRect.rect.x = gfRowX;

        gfRowX += entry->gfNameOffsetX;
        packetCursor = DrawBattleGlyphText(orderingTable, packetCursor, gfRowX, textY,
                                           entry->gfName, BATTLE_HUD_GF_NAME_CLUT);
        gfNameOffsetX = entry->gfNameOffsetX;
        gfHpX = gfRowX + BATTLE_HUD_HP_DIGITS_OFFSET_X;
        packetCursor = RenderBattleHudGfHpDigits(orderingTable, packetCursor, entry, gfHpX - gfNameOffsetX, textY);

        battleUiScratch->clipRect.rect = battleUiScratch->workRect.rect;
        battleUiScratch->clipRect.rect.x += BATTLE_HUD_GF_DIVIDER_OFFSET_X;
        battleUiScratch->clipRect.rect.w = BATTLE_HUD_GF_DIVIDER_WIDTH;

        packetCursor = (u8 *)DrawWindowFrameSides(orderingTable, (DR_AREA *)packetCursor, &battleUiScratch->clipRect.rect,
                                          battleUiScratch->spriteColorCode, WINDOW_FRAME_RIGHT);
        packetCursor = AppendBattleUiWindow(orderingTable, packetCursor, &battleUiScratch->workRect.rect,
                                             BATTLE_HUD_GF_WINDOW_BACKGROUND_OFFSET_X);
        packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &renderArea);
    }
    return packetCursor;
}

u8 *RenderBattleHudCharacterName(BattleHudEntry *entry, P_TAG *orderingTable, u8 *packetCursor, RECT *unusedClipRect) {
    BattleHudHpValue *characterHp;
    u8 *nextPacket;
    u32 savedSpriteColorCode;
    s32 drawY;
    s32 drawX;
    s32 nameClutOffset;
    u32 pulseFrameCounter;
    u32 activeCommandPulse;
    u32 activeCommandPulseLevel;

    nextPacket = packetCursor;
    nameClutOffset = 0;
    characterHp = &entry->hp[BATTLE_HUD_HP_CHARACTER];

    drawY = entry->rowY;
    drawX = entry->rowX;
    drawY += BATTLE_HUD_NAME_Y_OFFSET;

    if (entry->persistentStatusMask & STATUS_KO) {
        if (characterHp->displayHpFixed == 0) {
            nameClutOffset = BATTLE_HUD_KO_NAME_CLUT_OFFSET;
        }
    }

    nextPacket = AddBattleDrawAreaPacket(orderingTable, nextPacket);

    if (entry->gfTransitionProgress < BATTLE_HUD_GF_TRANSITION_LIMIT) {
        savedSpriteColorCode = ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->spriteColorCode;

        if (GetActiveBattlePartyMember() == entry->partySlotIndex) {
            pulseFrameCounter = battleUiScratch->frameCounter;
            activeCommandPulse = pulseFrameCounter & BATTLE_HUD_ACTIVE_COMMAND_PULSE_MASK;

            if (activeCommandPulse < BATTLE_HUD_ACTIVE_COMMAND_PULSE_HALF) {
                activeCommandPulseLevel = activeCommandPulse;
            } else {
                activeCommandPulseLevel = BATTLE_HUD_ACTIVE_COMMAND_PULSE_MAX - activeCommandPulse;
            }

            activeCommandPulse = activeCommandPulseLevel << BATTLE_HUD_ACTIVE_COMMAND_PULSE_SHIFT;

            activeCommandPulse += BATTLE_HUD_ACTIVE_COMMAND_PULSE_BASE;

            activeCommandPulse |= (activeCommandPulse << 8) | (activeCommandPulse << 16);

            activeCommandPulse &= GPU_COLOR_RGB_MASK;
            activeCommandPulse |= savedSpriteColorCode & GPU_COLOR_CODE_MASK;

            battleUiScratch->spriteColorCode = activeCommandPulse;
        }

        battleUiScratch->iconClutOffset = nameClutOffset;
        battleUiScratch->iconId = entry->partySlotIndex + ICON_PARTY_NAME_0;

        nextPacket = RenderBattleUiIcon(orderingTable, nextPacket, drawX, drawY);

        battleUiScratch->spriteColorCode = savedSpriteColorCode;
    }

    return nextPacket;
}

u8 *AppendBattleHudCurrentHp(BattleHudEntry *entry, P_TAG *orderingTable, u8 *packetCursor) {
    u16 rowX = entry->rowX;
    u16 rowY = entry->rowY;
    return RenderBattleHudCharacterHpDigits(orderingTable, packetCursor, entry,
                         rowX + BATTLE_HUD_HP_DIGITS_OFFSET_X, rowY + BATTLE_HUD_HP_DIGITS_OFFSET_Y);
}

typedef struct {
    u32 tag;
    u32 drawMode;
    union {
        u32 colorCode;
        CVECTOR channels;
    } color;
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
} BattleUiGradientBarPacket;

u8 *AppendBattleUiGradientBar(P_TAG *orderingTable, u8 *packetCursor, u32 leftColor, u32 rightColor) {
    BattleUiGradientBarPacket *packet = (BattleUiGradientBarPacket *)packetCursor;
    s32 leftX = battleUiScratch->workRect.bounds.leftX;
    s32 rightX = battleUiScratch->workRect.bounds.rightX;
    s32 topY = battleUiScratch->workRect.bounds.topY;
    s32 bottomY = battleUiScratch->workRect.bounds.bottomY;
    s32 fillWidth = rightX - leftX;
    s32 highlightLeftX;
    u32 shade;

    if (fillWidth != 0 && fillWidth < BATTLE_HUD_GAUGE_MAX_WIDTH) {
        if (leftColor & BATTLE_GRADIENT_BAR_HIGHLIGHT_FLAG) {
            shade = leftColor >> 1;
            shade &= BATTLE_GRADIENT_BAR_HALF_COLOR_MASK;
            setlen(packet, BATTLE_GRADIENT_BAR_PACKET_LENGTH);
            packet->color.colorCode = 0;
            packet->color.channels.cd = BATTLE_GRADIENT_BAR_BLEND_POLYGON;
            packet->drawMode = BATTLE_GRADIENT_BAR_BLEND_DRAW_MODE;
            packet->color2 = 0;
            packet->color1 = shade;
            packet->color3 = shade;

            if (fillWidth > BATTLE_GRADIENT_BAR_HIGHLIGHT_WIDTH) {
                fillWidth = BATTLE_GRADIENT_BAR_HIGHLIGHT_WIDTH;
            }

            highlightLeftX = rightX - fillWidth;
            packet->x0 = highlightLeftX;
            packet->x2 = highlightLeftX;
            packet->x1 = rightX;
            packet->x3 = rightX;
            packet->y0 = topY;
            packet->y1 = topY;
            packet->y2 = bottomY;
            packet->y3 = bottomY;

            addPrimFast(orderingTable, packet);
            packet++;
        }

        leftColor &= ~BATTLE_GRADIENT_BAR_HIGHLIGHT_FLAG;
        rightColor &= ~BATTLE_GRADIENT_BAR_HIGHLIGHT_FLAG;

        setlen(packet, BATTLE_GRADIENT_BAR_PACKET_LENGTH);
        packet->drawMode = BATTLE_GRADIENT_BAR_DRAW_MODE;
        packet->color.colorCode = leftColor;
        packet->color2 = leftColor;
        packet->color1 = rightColor;
        packet->color3 = rightColor;
        packet->x0 = leftX;
        packet->x2 = leftX;
        packet->x1 = rightX;
        packet->x3 = rightX;
        packet->y0 = topY;
        packet->y1 = topY;
        packet->y2 = bottomY;
        packet->y3 = bottomY;

        addPrimFast(orderingTable, packet);
        packet++;
    } else if (fillWidth == BATTLE_HUD_GAUGE_MAX_WIDTH) {
        if (leftColor & BATTLE_GRADIENT_BAR_DIM_FLAG) {
            leftColor >>= 1;
            leftColor &= BATTLE_GRADIENT_BAR_HALF_COLOR_MASK;
            rightColor >>= 1;
            rightColor &= BATTLE_GRADIENT_BAR_HALF_COLOR_MASK;
        }

        packet->color.colorCode = leftColor;
        setlen(packet, BATTLE_GRADIENT_BAR_PACKET_LENGTH);
        packet->drawMode = BATTLE_GRADIENT_BAR_BLEND_DRAW_MODE;
        packet->color.channels.cd = BATTLE_GRADIENT_BAR_BLEND_POLYGON;
        packet->color2 = leftColor;
        packet->color1 = rightColor;
        packet->color3 = rightColor;
        packet->x0 = leftX;
        packet->x2 = leftX;
        packet->x1 = rightX;
        packet->x3 = rightX;
        packet->y0 = topY;
        packet->y1 = topY;
        packet->y2 = bottomY;
        packet->y3 = bottomY;

        addPrimFast(orderingTable, packet);
        packet++;
    }

    return (u8 *)packet;
}

u32 GetBattleAtbGaugeColor(const BattleAtbGaugeColors *colors, u32 battleStatus, u32 intensity) {
    u32 color;
    u32 red;
    u32 green;
    u32 blue;

    if (battleStatus & BATTLE_STATUS_HASTE) {
        color = colors->haste;
    } else if (battleStatus & BATTLE_STATUS_SLOW) {
        color = colors->slow;
    } else if (battleStatus & BATTLE_STATUS_STOP) {
        color = colors->stop;
    } else {
        color = colors->normal;
    }
    if (intensity != BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY) {
        red = color & BATTLE_ATB_GAUGE_CHANNEL_MASK;
        green = (color >> BATTLE_ATB_GAUGE_GREEN_SHIFT) & BATTLE_ATB_GAUGE_CHANNEL_MASK;
        blue = (color >> BATTLE_ATB_GAUGE_BLUE_SHIFT) & BATTLE_ATB_GAUGE_CHANNEL_MASK;
        red = (intensity * red) >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;
        green = (intensity * green) >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;
        blue = (intensity * blue) >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;
        color = BATTLE_ATB_GAUGE_COLOR_COMMAND | (blue << BATTLE_ATB_GAUGE_BLUE_SHIFT) |
                (green << BATTLE_ATB_GAUGE_GREEN_SHIFT) | red;
    }
    return color;
}

u8 *RenderBattleHudGauge(BattleHudEntry *entry, P_TAG *orderingTable, u8 *packetCursor) {
    DR_TPAGE *drawModePacket;
    u32 gaugeLeftColor;
    u32 gaugeRightColor;
    s32 spriteBrightness;
    s32 gaugeWidth;
    s32 rowX;
    s32 rowY;
    s32 scaledIntensity;
    s32 channelValue;
    s32 colorIntensity;
    s32 green;
    s32 red;

    spriteBrightness = battleUiScratch->spriteColorCode & BATTLE_ATB_GAUGE_CHANNEL_MASK;
    rowX = entry->rowX;
    rowY = entry->rowY;

    drawModePacket = (DR_TPAGE *)packetCursor;
    setlen(drawModePacket, BATTLE_HUD_GAUGE_PACKET_LEN);
    drawModePacket->code[0] = BATTLE_HUD_GAUGE_DRAW_MODE;
    addPrimFast(orderingTable, drawModePacket);
    packetCursor = (u8 *)(drawModePacket + 1);

    if (entry->latchedGfDisplayFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) {
        red = 0;
        green = red;
        colorIntensity = BATTLE_ATB_GAUGE_CHANNEL_MASK;

        if (spriteBrightness != BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY) {
            scaledIntensity = spriteBrightness * colorIntensity;

            if (scaledIntensity < 0) {
                scaledIntensity += BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY - 1;
            }

            colorIntensity = scaledIntensity >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;
        }

        gaugeLeftColor = BATTLE_ATB_GAUGE_COLOR_COMMAND |
            (colorIntensity << BATTLE_ATB_GAUGE_BLUE_SHIFT) | (green << BATTLE_ATB_GAUGE_GREEN_SHIFT) | red;

        red = BATTLE_HUD_GF_GAUGE_RED;
        green = BATTLE_HUD_GF_GAUGE_GREEN;
        colorIntensity = BATTLE_HUD_GF_GAUGE_BLUE;

        if (spriteBrightness != BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY) {
            channelValue = spriteBrightness * red;

            if (channelValue < 0) {
                channelValue += BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY - 1;
            }

            green *= spriteBrightness;
            red = channelValue >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;

            if (green < 0) {
                green += BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY - 1;
            }

            scaledIntensity = spriteBrightness * colorIntensity;
            green >>= BATTLE_ATB_GAUGE_INTENSITY_SHIFT;

            if (scaledIntensity < 0) {
                scaledIntensity += BATTLE_ATB_GAUGE_NEUTRAL_INTENSITY - 1;
            }

            colorIntensity = scaledIntensity >> BATTLE_ATB_GAUGE_INTENSITY_SHIFT;
        }

        gaugeRightColor = BATTLE_ATB_GAUGE_COLOR_COMMAND |
            (colorIntensity << BATTLE_ATB_GAUGE_BLUE_SHIFT) | (green << BATTLE_ATB_GAUGE_GREEN_SHIFT) | red;

        gaugeWidth = entry->gfSummonGaugeWidth;
    } else {
        gaugeWidth = entry->atbGaugeWidth;
        gaugeWidth = CLAMP(gaugeWidth, 0, BATTLE_HUD_GAUGE_MAX_WIDTH);

        if (gaugeWidth == BATTLE_HUD_GAUGE_MAX_WIDTH) {
            u32 statusColorFlags = entry->battleStatusMask;

            gaugeLeftColor = GetBattleAtbGaugeColor(
                &g_battleAtbGaugeFullLeftColors, statusColorFlags, spriteBrightness);

            gaugeRightColor = GetBattleAtbGaugeColor(
                &g_battleAtbGaugeFullRightColors, statusColorFlags, spriteBrightness);
        } else {
            u32 statusColorFlags = entry->battleStatusMask;

            gaugeLeftColor = GetBattleAtbGaugeColor(
                &g_battleAtbGaugeFillingLeftColors, statusColorFlags, spriteBrightness);

            gaugeRightColor = GetBattleAtbGaugeColor(
                &g_battleAtbGaugeFillingRightColors, statusColorFlags, spriteBrightness);
        }

        if (GetActiveBattlePartyMember() == entry->partySlotIndex) {
            colorIntensity = battleUiScratch->frameCounter & BATTLE_HUD_ACTIVE_COMMAND_PULSE_MASK;

            colorIntensity += BATTLE_HUD_ACTIVE_GAUGE_PULSE_PHASE_OFFSET;
            colorIntensity &= BATTLE_HUD_ACTIVE_COMMAND_PULSE_MASK;

            if (colorIntensity < BATTLE_HUD_ACTIVE_COMMAND_PULSE_HALF) {
                scaledIntensity = colorIntensity;
            } else {
                scaledIntensity = BATTLE_HUD_ACTIVE_COMMAND_PULSE_MAX - colorIntensity;
            }

            colorIntensity = scaledIntensity << BATTLE_HUD_ACTIVE_GAUGE_PULSE_SHIFT;

            red = gaugeLeftColor & BATTLE_ATB_GAUGE_CHANNEL_MASK;
            green = (gaugeLeftColor >> BATTLE_ATB_GAUGE_GREEN_SHIFT) & BATTLE_ATB_GAUGE_CHANNEL_MASK;
            channelValue = (gaugeLeftColor >> BATTLE_ATB_GAUGE_BLUE_SHIFT) & BATTLE_ATB_GAUGE_CHANNEL_MASK;

            red += colorIntensity;
            green += colorIntensity;
            channelValue += colorIntensity;

            colorIntensity = CLAMP(red, 0, BATTLE_ATB_GAUGE_CHANNEL_MASK);

            red = colorIntensity;

            colorIntensity = CLAMP(green, 0, BATTLE_ATB_GAUGE_CHANNEL_MASK);

            green = colorIntensity;

            colorIntensity = CLAMP(channelValue, 0, BATTLE_ATB_GAUGE_CHANNEL_MASK);

            channelValue = colorIntensity;

            gaugeRightColor = BATTLE_ATB_GAUGE_COLOR_COMMAND |
                (channelValue << BATTLE_ATB_GAUGE_BLUE_SHIFT) | (green << BATTLE_ATB_GAUGE_GREEN_SHIFT) | red;

            gaugeLeftColor = gaugeRightColor;
        }
    }

    battleUiScratch->workRect.bounds.leftX = rowX + BATTLE_HUD_GAUGE_X_OFFSET;

    battleUiScratch->workRect.bounds.topY = rowY + BATTLE_HUD_GAUGE_Y_OFFSET;

    battleUiScratch->workRect.bounds.rightX = battleUiScratch->workRect.bounds.leftX + gaugeWidth;

    battleUiScratch->workRect.bounds.bottomY = battleUiScratch->workRect.bounds.topY + BATTLE_HUD_GAUGE_HEIGHT;

    packetCursor = AppendBattleUiGradientBar(orderingTable, packetCursor, gaugeLeftColor, gaugeRightColor);

    battleUiScratch->iconClutOffset = 0;
    battleUiScratch->iconId = ICON_LONG_FRAME;

    return RenderBattleUiIcon(orderingTable, packetCursor, rowX + BATTLE_HUD_GAUGE_X_OFFSET,
                              rowY + BATTLE_HUD_GAUGE_FRAME_Y_OFFSET);
}

void ResetBattleHudClipBounds(void) {
    BattleHudDisplayState *display = &g_battleHudDisplayState;
    BattleHudEntry *entry = g_battleHudEntries;
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++, entry++) {
        if (entry->active == 1) {
            entry->hpAndGaugeClipX = BATTLE_HUD_HP_AND_GAUGE_LEFT;
            entry->nameClipX = BATTLE_HUD_NAME_LEFT;
        }
    }
    display->topBandLeft = BATTLE_HUD_HP_AND_GAUGE_LEFT - 1;
    display->topBandRightExclusive = BATTLE_HUD_NAME_LEFT;
}

static u8 *RenderBattlePartyHudRow(
    BattleHudEntry *entry,
    P_TAG *orderingTable,
    u8 *packetCursor,
    s32 taskState
) {
    union BattleUiDrawArea clipArea;
    RECT *cacheCopyRect;
    DR_MOVE *topStripPacket;
    DR_MOVE *bottomStripPacket;
    u32 *orderingTableWords;
    u32 *cacheCopyBucket;
    u8 *packetResult;
    u32 movePacketSize;
    u32 savedSpriteColorCode;
    u32 activeCommandPulse;
    u32 activeCommandPulseLevel;
    u32 packetWord;
    u32 moveCommand;
    u32 sourceY;
    u32 packedCopyWidth;
    u32 packedDestination;
    s32 drawOffsetX;
    s32 drawOffsetY;
    s32 copyWidth;
    s32 moveWordCount;
    s32 clipX;
    s32 clipWidth;
    s32 sourceX;
    s32 destX;
    s32 destY;
    u8 currentGfFlags;
    u32 packedClipX;
    u32 highHalfword;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        currentGfFlags = entry->gfDisplayFlags;
        entry->latchedGfDisplayFlags = currentGfFlags;

        if ((currentGfFlags & BATTLE_GF_SUMMON_COUNTDOWN_ACTIVE) == 0) {
            entry->gfTransitionProgress = 0;
        }
    }

    packetCursor = AddBattleDrawAreaPacket(orderingTable, packetCursor);

    clipX = entry->nameClipX;

    if (clipX < BATTLE_HUD_NAME_LEFT) {
        clipX = BATTLE_HUD_NAME_LEFT;
    }

    clipWidth = BATTLE_HUD_HP_AND_GAUGE_LEFT - clipX;

    packetCursor = RenderBattleHudGfRowTransition(entry, orderingTable, packetCursor);

    if (clipWidth > 0) {
        clipArea.rect.x = clipX;
        clipArea.rect.y = entry->rowY;
        clipArea.rect.w = clipWidth;
        clipArea.rect.h = BATTLE_HUD_ROW_HEIGHT;

        if (ClipBattleHudWorkRect() != 0) {
            packetCursor = RenderBattleHudCharacterName(entry, orderingTable, packetCursor, &clipArea.rect);
            packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, &clipArea);
        }
    }

    clipX = entry->hpAndGaugeClipX;

    if (clipX < BATTLE_HUD_HP_AND_GAUGE_LEFT) {
        clipX = BATTLE_HUD_HP_AND_GAUGE_LEFT;
    }

    clipWidth = BATTLE_HUD_RIGHT_X - clipX;

    if (clipWidth > 0) {
        battleUiScratch->workRect.rect.x = clipX;
        battleUiScratch->workRect.rect.y = entry->rowY;
        battleUiScratch->workRect.rect.w = clipWidth;
        battleUiScratch->workRect.rect.h = BATTLE_HUD_ROW_HEIGHT;

        if (ClipBattleHudWorkRect() != 0 && battleUiScratch->workRect.rect.h > 0) {
            clipArea.rect = battleUiScratch->workRect.rect;
            savedSpriteColorCode = battleUiScratch->spriteColorCode;

            if (GetActiveBattlePartyMember() == entry->partySlotIndex) {
                activeCommandPulse = battleUiScratch->frameCounter & BATTLE_HUD_ACTIVE_COMMAND_PULSE_MASK;

                if (activeCommandPulse < BATTLE_HUD_ACTIVE_COMMAND_PULSE_HALF) {
                    activeCommandPulseLevel = activeCommandPulse;
                } else {
                    activeCommandPulseLevel = BATTLE_HUD_ACTIVE_COMMAND_PULSE_MAX -
                        activeCommandPulse;
                }

                activeCommandPulse = activeCommandPulseLevel << BATTLE_HUD_ACTIVE_COMMAND_PULSE_SHIFT;

                activeCommandPulse += BATTLE_HUD_ACTIVE_COMMAND_PULSE_BASE;

                activeCommandPulse = activeCommandPulse | ((activeCommandPulse << 8) | (activeCommandPulse << 16));

                activeCommandPulse &= GPU_COLOR_RGB_MASK;
                activeCommandPulse |= savedSpriteColorCode & GPU_COLOR_CODE_MASK;

                battleUiScratch->spriteColorCode = activeCommandPulse;
            }

            if (clipX < BATTLE_HUD_HP_RIGHT_X) {
                packetCursor = AppendBattleHudCurrentHp(entry, orderingTable, packetCursor);
            }

            battleUiScratch->spriteColorCode = savedSpriteColorCode;

            if (clipX < BATTLE_HUD_RIGHT_X) {
                packetCursor = RenderBattleHudGauge(entry, orderingTable, packetCursor);
            }

            battleUiScratch->workRect.rect.x = clipX;
            battleUiScratch->workRect.rect.y = entry->rowY;
            battleUiScratch->workRect.rect.w = clipWidth;
            battleUiScratch->workRect.rect.h = BATTLE_HUD_ROW_HEIGHT;

            cacheCopyRect = &battleUiScratch->workRect.rect;
            orderingTableWords = (u32 *)orderingTable;
            cacheCopyBucket = &orderingTableWords[-1];

            if (battleUiScratch->frame.fields.frameAdvanced == 0) {
                packedClipX = (u32)(u16)battleUiScratch->workRect.rect.x << BATTLE_UI_COORDINATE_SHIFT;

                sourceX = (s16)(packedClipX >> BATTLE_UI_COORDINATE_SHIFT);
                sourceX -= BATTLE_HUD_HP_AND_GAUGE_LEFT;

                sourceX += entry->rowIndex * BATTLE_HUD_CACHE_SLOT_STRIDE;

                destX = (s32)packedClipX >> BATTLE_UI_COORDINATE_SHIFT;
                copyWidth = BATTLE_HUD_RIGHT_X - destX;

                if (copyWidth > 0) {
                    sourceY = BATTLE_HUD_CACHE_SOURCE_Y;
                    movePacketSize = sizeof(DR_MOVE);
                    moveCommand = GPU_COMMAND_VRAM_TO_VRAM;
                    goto copyCachedStrips;
                }
            }
            packetResult = packetCursor;
            goto applyDrawArea;

copyCachedStrips:
            do {
                moveWordCount = GPU_MOVE_PACKET_WORDS;
                drawOffsetX = battleUiScratch->drawOrigin.offset.x;
                destY = cacheCopyRect->y;
                drawOffsetY = battleUiScratch->drawOrigin.offset.y;
            } while (0);

            topStripPacket = (DR_MOVE *)packetCursor;

            packetWord = GPU_COMMAND_CLEAR_TEXTURE_CACHE;
            topStripPacket->code[0] = packetWord;
            packetWord = GPU_COMMAND_VRAM_TO_VRAM;
            topStripPacket->code[1] = packetWord;

            {
                u32 packetWord;
                packetWord = (sourceX & 0xFFFF) | ((u32)BATTLE_HUD_CACHE_SOURCE_Y << 16);

                topStripPacket->code[2] = packetWord;
            }

            do {
                u32 packetWord;
                packetWord = copyWidth & 0xFFFF;

                highHalfword = (u32)BATTLE_HUD_CACHE_TOP_HEIGHT << 16;
                packetWord |= highHalfword;
                setlen(topStripPacket, moveWordCount);
                topStripPacket->code[4] = packetWord;
            } while (0);

            destY += drawOffsetY;
            destX += drawOffsetX;
            drawOffsetX = destX;

            {
                u32 packetWord;
                packetWord = drawOffsetX & 0xFFFF;
                highHalfword = (u32)(u16)destY << 16;
                packetWord |= highHalfword;
                topStripPacket->code[3] = packetWord;
            }

            addPrimFast(cacheCopyBucket, topStripPacket);

            sourceX += BATTLE_HUD_CACHE_STRIP_STRIDE;
            destY += BATTLE_HUD_CACHE_TOP_HEIGHT;
            bottomStripPacket = topStripPacket + 1;

            {
                u32 packetWord;
                packetWord = GPU_COMMAND_CLEAR_TEXTURE_CACHE;
                bottomStripPacket->code[0] = packetWord;
            }

            packetWord = moveCommand;
            bottomStripPacket->code[1] = packetWord;
            bottomStripPacket->code[2] = (sourceX & 0xFFFF) | ((u32)(u16)sourceY << 16);

            packedDestination = (u16)drawOffsetX | ((u32)(u16)destY << 16);

            packedCopyWidth = copyWidth & 0xFFFF;
            do {
                u32 packetWord;
                packetWord = packedCopyWidth;
                highHalfword = (u32)BATTLE_HUD_CACHE_BOTTOM_HEIGHT << 16;
                packetWord |= highHalfword;
                setlen(bottomStripPacket, moveWordCount);
                bottomStripPacket->code[3] = packedDestination;
                bottomStripPacket->code[4] = packetWord;
            } while (0);

            addPrimFast(cacheCopyBucket, bottomStripPacket);

            packetResult = (u8 *)bottomStripPacket + movePacketSize;

applyDrawArea:
            packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetResult, &battleUiScratch->workRect);
        }
    }

    return AddBattleDrawAreaPacket(orderingTable, packetCursor);
}

static void ExpandBattleHudClipBounds(const RECT *rect, s32 clipArea) {
    BattleHudEntry *entry;
    s32 partySlotIndex;
    s32 left = rect->x;
    s32 top = rect->y;
    s32 right;
    s32 bottom;
    s32 bandBottom;

    if (left < BATTLE_HUD_CLIP_RIGHT_LIMIT) {
        right = rect->w;
        bottom = rect->h;
        right += left - 1;
        bottom += top - 1;
        entry = g_battleHudEntries;
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++, entry++) {
            if (entry->active && entry->rowY + (BATTLE_HUD_ROW_HEIGHT - 1) >= top && bottom >= entry->rowY) {
                s32 rightExclusive;

                if (clipArea != BATTLE_HUD_CLIP_NAMES) {
                    rightExclusive = right + 1;
                    if (entry->hpAndGaugeClipX < rightExclusive) {
                        entry->hpAndGaugeClipX = rightExclusive;
                    }
                } else {
                    rightExclusive = right + 1;
                    if (entry->nameClipX < rightExclusive) {
                        entry->nameClipX = rightExclusive;
                    }
                }
            }
        }

        bandBottom = BATTLE_HUD_TOP_BAND_BOTTOM_Y;
        if (top <= bandBottom && bottom >= BATTLE_HUD_TOP_BAND_Y) {
            BattleHudDisplayState *display = &g_battleHudDisplayState;
            s32 rightExclusive = right + 1;
            s32 bandLeft = display->topBandLeft;
            s32 bandRightExclusive = display->topBandRightExclusive;

            if (left < bandLeft) {
                display->topBandLeft = left;
            }
            if (bandRightExclusive < rightExclusive) {
                display->topBandRightExclusive = rightExclusive;
            }
        }
    }
}

void ExpandBattleHudNameClipBounds(const RECT *rect) {
    ExpandBattleHudClipBounds(rect, BATTLE_HUD_CLIP_NAMES);
}

void ExpandBattleHudHpAndGaugeClipBounds(const RECT *rect) {
    ExpandBattleHudClipBounds(rect, BATTLE_HUD_CLIP_HP_AND_GAUGES);
}

u8 *RenderBattlePartyHudEntries(
    P_TAG *orderingTable,
    u8 *packetCursor,
    BattleUiTask *task,
    s32 taskState) {
    s32 hudLeftX;
    BattleHudEntry *entry;
    BattleHudDisplayState *displayState;
    s32 partySlotIndex;

    entry = g_battleHudEntries;
    displayState = &g_battleHudDisplayState;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        partySlotIndex = 0;

        do {
            entry->renderEnabled = entry->pendingRenderEnabled;
            partySlotIndex++;
            entry++;
        } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);
    }

    entry = g_battleHudEntries;
    hudLeftX = BATTLE_HUD_NAME_LEFT;

    if (displayState->displayTransitionProgress < BATTLE_HUD_TRANSITION_COMPLETE) {
        return packetCursor;
    }

    battleUiScratch->clipRect.rect.x = hudLeftX;
    battleUiScratch->clipRect.rect.y = BATTLE_HUD_RENDER_RECT_Y;
    battleUiScratch->clipRect.rect.w = BATTLE_HUD_RENDER_RECT_WIDTH;
    battleUiScratch->clipRect.rect.h = BATTLE_HUD_RENDER_RECT_HEIGHT;

    if (displayState->displayTransitionProgress == 0) {
        return packetCursor;
    }

    partySlotIndex = 0;

    do {
        if (entry->active == BATTLE_HUD_ENTRY_ACTIVE && entry->renderEnabled != 0) {
            packetCursor = RenderBattlePartyHudRow(entry, orderingTable, packetCursor, taskState);
        }

        partySlotIndex++;
        entry++;
    } while (partySlotIndex < BATTLE_PARTY_SLOT_COUNT);

    return packetCursor;
}

void ResetBattleHudEntry(BattleHudEntry *entry, s32 partySlotIndex) {
    entry->partySlotIndex = partySlotIndex;
    entry->rowIndex = 0;
    entry->renderEnabled = 0;
    entry->pendingRenderEnabled = 1;
    entry->atbGaugeWidth = 0;
    entry->gfSummonGaugeWidth = 0;
    entry->gfTransitionProgress = 0;
    entry->gfDisplayFlags = 0;
    entry->latchedGfDisplayFlags = 0;
    entry->gfSummonGaugeWidth = 0;
    entry->active = 0;
    ResetBattleHudSavedCursors(entry);
}

void SetBattleHudRenderRequest(s32 partySlotIndex, s32 renderEnabled) {
    BattleHudEntry *entries = g_battleHudEntries;

    entries = &entries[partySlotIndex];
    entries->pendingRenderEnabled = renderEnabled;
}

void InitializeBattleHudCharacterRow(BattleHudEntry *entry, s32 rowIndex) {
    BattleCharData *character;
    s32 currentHp;

    entry->characterName = getBattleCharName(entry->partySlotIndex);
    entry->displayedStatusIndex = 0;
    character = &g_battleChars.chars[entry->partySlotIndex];
    SetBattleHudHpValues(BATTLE_HUD_HP_CHARACTER, entry, character->currentHp, character->maxHp);

    currentHp = character->currentHp;
    entry->rowX = BATTLE_HUD_NAME_LEFT;
    entry->rowY = rowIndex * BATTLE_HUD_ROW_HEIGHT + BATTLE_HUD_ROW_BASE_Y;
    entry->hp[BATTLE_HUD_HP_CHARACTER].displayHpFixed = currentHp * BATTLE_HUD_HP_FIXED_ONE;
    ResetBattleHudSavedCursors(entry);
}

void RebuildBattleHudRows(void) {
    BattleHudEntry *entry = g_battleHudEntries;
    BattleHudDisplayState *display = &g_battleHudDisplayState;
    s32 activeRowCount = 0;
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++, entry++) {
        entry->active = g_battleChars.chars[entry->partySlotIndex].characterId != PARTY_SLOT_EMPTY;
        if (entry->active == 1) {
            entry->renderEnabled = 0;
            entry->pendingRenderEnabled = 1;
            entry->atbGaugeWidth = 0;
            entry->gfSummonGaugeWidth = 0;
            entry->gfTransitionProgress = 0;
            entry->gfDisplayFlags = 0;
            entry->latchedGfDisplayFlags = 0;
            entry->gfSummonGaugeWidth = 0;
            InitializeBattleHudCharacterRow(entry, activeRowCount);
            entry->rowIndex = activeRowCount++;
        }
    }
    display->activePartyMemberCount = activeRowCount;
}
