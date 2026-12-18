#ifndef BC_OBJECT21_H
#define BC_OBJECT21_H

#include "common.h"
#include "battle/bc_object20.h"
#include "psxsdk/libgpu.h"

enum { BATTLE_SUBMENU_NUMBER_SPRITE_COLOR = 0x64808080 };

enum {
    BATTLE_SELECTION_NOTICE_STRING_ID = 20,
    BATTLE_SELECTION_NOTICE_TEXT_INSET = 10
};

enum {
    BATTLE_RENZOKUKEN_INTERVAL_CAPACITY = 9
};

enum {
    RENZOKUKEN_TRIGGER_CAPACITY = 16,
    RENZOKUKEN_FEEDBACK_COLOR_COUNT = 32
};

enum {
    DUEL_INPUT_HISTORY_CAPACITY = 8,
    DUEL_MOVE_CHOICE_COUNT = 3,
    DUEL_COMMAND_INPUT_COUNT = 5
};

s32 IsBattleLimitBreakInputUiActive(void);
s32 GetBattleLimitBreakInputActiveFlag(void);
void SetBattleLimitBreakInputUiEnabled(s32 enabled);
void SetBattleLimitBreakInputActive(s32 active);
void PlayQueuedBattleVibrations(void);
void ResetBattleLimitBreakInputFlags(void);
extern void RefreshDuelMoveChoices(s32 duelSequenceIndex);
void InitializeDuelLimitBreak(s32 sequenceIndex, s32 timerUnits);
extern void InitializeBattleDrawCursorTracking(void);
u8 *RenderBattlePageNavigationIndicators(P_TAG *orderingTable, u8 *packetCursor, s32 pageNavigationOffset);

void InitializeBattlePauseMenu(void);
u8 *RenderBattleSelectionNotice(P_TAG *orderingTable, u8 *packetCursor, s32 windowX, s32 windowWidth);

union BattleSubmenuRenderContext {
    BattleCommandSubmenu *standard;
    BattleCommand *drawChoices;
    BattleEnemyDrawSlot *drawOptions;
    BattleSelphieSlotsSubmenu *slots;
};

typedef u8 *(*BattleSubmenuRowRenderer)(P_TAG *orderingTable, u8 *packetCursor,
                                        union BattleSubmenuRenderContext context, s32 entryIndex);
typedef u8 *(*BattleSubmenuHeaderRenderer)(P_TAG *orderingTable, u8 *packetCursor,
                                           union BattleSubmenuRenderContext context);

u8 *RenderBattleSubmenuPageTransition(P_TAG *orderingTable, u8 *packetCursor, union BattleSubmenuRenderContext context,
                 BattleSubmenuRowRenderer renderRow, BattleSubmenuHeaderRenderer renderHeader);

u8 *LinkBattleDisplayList(P_TAG *orderingTable, u8 *packetCursor);

/*
 * Wrappers of dialog functions
*/

extern void SetBattleDialogTextOrigin(s32 dialogIndex, s32 textX, s32 textY);
extern void SetBattleDialogMessage(s32 dialogIndex, u8 *message);
extern void CloseBattleDialogInstantly(s32 dialogIndex);
extern void OpenBattleDialogInstantly(s32 dialogIndex);
extern void SetBattleDialogRect(s32 dialogIndex, RECT *rect);
extern void SetBattleDialogTextSpeed(s32 dialogIndex, s32 textSpeed);
extern void SetBattleDialogOrderingTableLayer(s32 dialogIndex, s32 layerIndex);
extern void SetBattleDialogCornerIcon(s32 dialogIndex, s32 iconId);
extern void ResetBattleDialogs(void);

typedef struct {
    u8 triggerCount;
    u8 intervalFrames[BATTLE_RENZOKUKEN_INTERVAL_CAPACITY];
} BattleRenzokukenSequence;

typedef struct {
    u16 state;
    s16 triggerThresholds[RENZOKUKEN_TRIGGER_CAPACITY];
    s16 triggerHitFlags[RENZOKUKEN_TRIGGER_CAPACITY];
    s16 triggerCount;
    s16 triggerIndex;
    s16 sequenceLength;
    s16 sequencePosition;
    s16 subframePosition;
    s16 triggerTiming;
    s16 triggerTimingOffset;
    u16 endDelay;
    s8 savedBattleUiMode;
    s8 savedSelectionIndex;
    u8 active;
    u8 frameCounter;
    u8 feedbackFramesRemaining;
    u8 successfulTriggerCount;
    s16 fadeProgress;
    u32 feedbackColors[RENZOKUKEN_FEEDBACK_COLOR_COUNT];
} BattleRenzokukenGauge;

union BattleLimitBreakUiWorkspace {
    BattleRenzokukenGauge renzokuken;
    struct {
        s16 duration;
        s16 remainingTime;
        u8 reserved04[2];
        u16 initialTargetMask;
        u8 reserved08[2];
        u8 state;
        u8 cancelRequested;
        u8 readyToFire;
        u8 allowsMultipleTargets;
        s8 savedSelectionIndex;
        u8 targetInfo;
        u8 statusWindowFlags;
        u8 entryFlags;
        u8 timerPollsRemaining;
        u8 finishDelayPollCount;
        s8 savedBattleUiMode;
    } shot;
    struct {
        s16 remainingTime;
        u16 transitionProgress;
        u16 inputHistory[DUEL_INPUT_HISTORY_CAPACITY];
        s16 stateTimer;
        u8 sequenceIndex;
        u8 unk17;
        u8 inputHistoryIndex;
        u8 state;
        u8 packedMoveChoices[DUEL_MOVE_CHOICE_COUNT];
        u8 choiceSequenceIds[DUEL_MOVE_CHOICE_COUNT];
        u8 choiceCommandIcons[DUEL_MOVE_CHOICE_COUNT][DUEL_COMMAND_INPUT_COUNT];
        u8 frameAdvanceGrace;
        u8 unk30;
    } duel;
};

extern union BattleLimitBreakUiWorkspace g_battleLimitBreakUiWorkspace;
extern u8 g_battleRenzokukenSoundPending;

void InitializeRenzokukenTriggerSequence(const BattleRenzokukenSequence *sequence);
void InitializeRenzokukenTriggerGauge(s32 gaugeRequested);
#endif /* BC_OBJECT21_H */
