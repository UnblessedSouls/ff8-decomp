#ifndef BATTLE_BC_OBJECT18_H
#define BATTLE_BC_OBJECT18_H

#include "common.h"
#include "battle.h"
#include "psxsdk/libgpu.h"

enum {
    BATTLE_UI_TASK_ENEMY_TARGETS = 1,
    BATTLE_UI_TASK_COMMAND_SUBMENU = 2,
    BATTLE_UI_TASK_CAST_CHOICES = 3,
    BATTLE_UI_TASK_COMMAND_MENU = 4,
    BATTLE_UI_TASK_TARGET_PARTY_PANEL = 5,
    BATTLE_UI_TASK_SPECIAL_INPUT = 6,
    BATTLE_UI_TASK_PARTY_HUD = 7,
    BATTLE_UI_TASK_PAUSE_MENU = 8,
    BATTLE_UI_TASK_COUNT = 9
};

enum {
    BATTLE_COMMAND_ROW_HEIGHT = 13,
    BATTLE_COMMAND_LIMIT_SLIDE_SCALE = 64,
    BATTLE_INPUT_MENU_CLOSE = 0x0010,
    BATTLE_INPUT_SWITCH_PARTY_MEMBER = 0x0020,
    BATTLE_INPUT_CONFIRM = 0x0040,
    BATTLE_COMMAND_CURSOR_X = 29,
    BATTLE_COMMAND_CURSOR_Y = 161
};

enum {
    BATTLE_COMMAND_TEXT_DISABLED = 0,
    BATTLE_COMMAND_TEXT_FLASH = 1,
    BATTLE_COMMAND_TEXT_NORMAL = 7
};

enum {
    BATTLE_UI_TASK_STATE_INACTIVE = -1,
    BATTLE_UI_TASK_STATE_REDRAW_ONCE = 1,
    BATTLE_UI_TASK_STATE_REDRAW_ON_DEMAND = 2,
    BATTLE_UI_TASK_STATE_REDRAW_ALWAYS = 3
};

enum {
    BATTLE_WINDOW_FLAG_STANDARD_SUBMENU_OPEN = 0x0004,
    BATTLE_COMMAND_MENU_TRANSITION_COMPLETE = 0x1000,
    BATTLE_MENU_TRANSITION_STEP = 0x199,
    BATTLE_MENU_RETURN_WAIT_FRAMES = 0xB4,
    BATTLE_INPUT_WAIT_EXIT_MASK = 0xF050,
    BATTLE_COMMAND_SOUND_MOVE = 1,
    BATTLE_COMMAND_SOUND_CONFIRM = 2,
    BATTLE_COMMAND_SOUND_BACK = 3,
    BATTLE_COMMAND_SOUND_CYCLE = 7,
    BATTLE_COMMAND_SOUND_ERROR = 5,
    BATTLE_COMMAND_SOUND_PAGE = 6
};

typedef struct {
    u32 multicastStatusSnapshot;
    BattleCommand *abilityCommands;
    BattleCommand *limitBreakCommand;
    BattleCommand *castChoices;
    s16 transitionProgress;
    u8 frameCounter;
    u8 selectedCommandIndex;
    s8 partySlotIndex;
    s8 previousPartySlotIndex;
    u8 unk16;
    u8 openDelayCounter;
    s16 listTransitionProgress;
    u8 limitBreakTransitionProgress;
    u8 castChoiceCount;
    u8 castCursorSlot;
    u8 castWindowX;
    u8 castWindowWidth;
    u8 castWindowHeight;
    u8 castWindowId;
    u8 commandMenuWidth;
    u8 menuInnerWidth;
    u8 resumeState;
    s16 noticeTimer;
    s16 noticeWindowWidth;
    s16 noticeWindowX;
    u8 limitBreakChoiceCount;
    u8 state;
    u8 partySwitchInputDelay;
    u8 reserved2D[3];
} BattleCommandMenuState;

extern BattleCommandMenuState g_battleCommandMenuState;
extern u8 *g_battlePauseHelpText;

BattleCommand *GetSelectedBattleCommand(void);
s32 GetBattleCommandSelectionEntryIndex(s32 selectionIndex);
s32 GetBattleCommandSelectionTargetMask(s32 selectionIndex);
s32 GetBattleCommandSelectionSideMask(s32 selectionIndex);
void ClearBattleCommandSelections(void);
void UndoLastBattleCommandSelection(void);
s32 GetBattleCommandSelectionCount(void);
void DispatchBattleSelectionsToSeparateActionSlots(s32 partySlotIndex);
void AppendBattleCommandSelection(s32 commandId, s32 commandArgument, s32 targetMask, s32 submenuEntryIndex,
                                  s32 resumeSideMask);
void PrepareBattleCommandPartyMemberSwitch(void);
void BattleCommandSubmenuCloseStub(void);
void ReturnToBattleCommandMenuFromSubmenu(void);

typedef struct BattleUiTask BattleUiTask;
/* The dispatcher supplies the task in a0. Parameterless updates also run directly at menu setup. */
union BattleUiTaskUpdate {
    void (*withTask)(BattleUiTask *task);
    void (*withoutTask)(void);
};

typedef u8 *(*BattleUiTaskRender)(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task, s32 state);
typedef u8 *(*BattleUiTaskPacketCallback)(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *task);

typedef struct {
    s8 state;
    s8 nextState;
    s8 stateChangePending;
    s8 stateAfterOneTimeRedraw;
} BattleUiTaskStatus;

struct BattleUiTask {
    union BattleUiTaskUpdate updateCallback;
    s32 unk04;
    BattleUiTaskRender renderCallback;
    BattleUiTaskPacketCallback packetCallback;
    BattleUiTaskStatus status;
};

BattleUiTask *GetBattleUiTasks(void);
BattleUiTask *GetBattleUiTask(s32 taskIndex);
void RegisterBattleUiTask(s32 taskIndex, union BattleUiTaskUpdate updateCallback,
                          BattleUiTaskRender renderCallback, BattleUiTaskPacketCallback packetCallback);
void ExpandBattleUiRedrawBounds(const RECT *rect);
s32 GetBattleUiTaskState(s32 taskIndex);
void SetBattleUiTaskState(s32 taskIndex, s32 state);
void SetCurrentBattleUiTaskState(s32 taskIndex, s32 state);
void QueueBattleUiTaskDeactivation(s32 taskIndex);
void QueueBattleUiTaskState(s32 taskIndex, s32 nextState);
void NormalizeBattleUiTaskStates(s32 lastTaskIndex);
s32 IsBattleUiSelectHideActive(void);
void SetBattleUiSelectHideActive(s32 enabled);
void RunBattleUiTaskUpdateCallbacks(void);
u8 *RunBattleUiTaskRenderCallbacks(P_TAG *orderingTable, u8 *packetCursor);
u8 *RunBattleUiTaskPacketCallbacks(P_TAG *orderingTable, u8 *packetCursor);
void ResetBattleUiTasks(void);

void SelectBattlePartyMember(s32 partySlotIndex);
s32 GetSelectedBattlePartyMember(void);
s32 GetActiveBattlePartyMember(void);

void RequestBattleTargetPartyPanel(s32 displayRequested, s32 showStatus);

#include "battle/bc_object18_2.h"

#endif
