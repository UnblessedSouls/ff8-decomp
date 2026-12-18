#ifndef BC_OBJECT17_H
#define BC_OBJECT17_H

#include "common.h"
#include "psxsdk/libgpu.h"

enum {
    BATTLE_CONTROLLER_INDEX = 0,
    BATTLE_UI_CURSOR_HIDE_BOTH = -1,
    BATTLE_UI_CURSOR_PRIMARY = 0,
    BATTLE_UI_CURSOR_SECONDARY = 2,
    BATTLE_UI_CURSOR_SELECTOR_MASK = 3,
    BATTLE_UI_CURSOR_CENTERED = 4,
    BATTLE_UI_CURSOR_ICON_MASK = 5,
    BATTLE_UI_CURSOR_HALF_SIZE = 8,
    BATTLE_UI_CURSOR_TIP_X = 23,
    BATTLE_UI_SCRATCH_ADDRESS = 0x1F800390,
    BATTLE_UI_FLAG_SELECT_HIDE = 0x0001,
    BATTLE_UI_FLAG_PAUSED = 0x0002,
    BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP = 0x0004,
    BATTLE_UI_FLAG_ATB_WAIT_REQUEST = 0x0010,
    BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME = 0x0020,
    BATTLE_UI_FLAG_TASKS_ENABLED = 0x0040,
    BATTLE_UI_FLAG_HIDE_STANDARD_HUD = 0x0800,
    BATTLE_UI_LIMIT_BREAK_INPUT_FLAGS = 0x1800,
    BATTLE_UI_LIMIT_BREAK_INPUT_RESTORE_MASK = 0xFFFF ^ BATTLE_UI_LIMIT_BREAK_INPUT_FLAGS,
    BATTLE_UI_MODE_INACTIVE = -1,
    BATTLE_UI_MODE_TARGET_SELECTION = 2,
    BATTLE_UI_MODE_NORMAL = 4,
    BATTLE_UI_MODE_LIMIT_BREAK_INPUT = 6
};

enum BattleUiCursorIndex {
    BATTLE_UI_CURSOR_INDEX_SECONDARY,
    BATTLE_UI_CURSOR_INDEX_PRIMARY,
    BATTLE_UI_CURSOR_COUNT
};

enum {
    BATTLE_SCRATCHPAD_BASE = 0x1F800000
};

enum {
    BATTLE_HUD_HP_CHARACTER,
    BATTLE_HUD_HP_GF,
    BATTLE_HUD_HP_VALUE_COUNT,
    BATTLE_HUD_HP_DIGIT_COUNT = 4,
    BATTLE_UI_ENEMY_COUNT = 4,
    BATTLE_HUD_SAVED_MENU_CURSOR_COUNT = 16
};

#define SCRATCH_GP_REGISTER(type, name) register type *name asm("$28")

#define BATTLE_UI_SAVE_GP(saved) \
    asm volatile("or %0, %1, $0" : "=r"(saved) : "r"(battleUiScratch))

#define BATTLE_UI_BIND_SCRATCH_GP() \
    asm volatile("li %0, %1" : "=r"(battleUiScratch) : "i"(BATTLE_UI_SCRATCH_ADDRESS))

#define BATTLE_UI_RESTORE_GP(saved) \
    asm volatile("or %0, %1, $0" : "=r"(battleUiScratch) : "r"(saved))

typedef struct {
    u32 packedDimensions;
    u32 boundsOrigin;
    u32 backupSource;
    s16 x;
    s16 y;
    unsigned layer : 4;
    unsigned overlapFlags : 4;
    u8 iconId;
    u8 visible;
    u8 remainingSelections;
} BattleUiCursor;

typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} __attribute__((packed)) BattleSubmenuRect;

union BattleUiDrawArea {
    BattleSubmenuRect submenu;
    RECT rect;
    struct {
        s16 leftX;
        s16 topY;
        s16 rightX;
        s16 bottomY;
    } bounds;
    struct {
        u32 origin;
        u32 dimensions;
    } packed;
};

typedef struct {
    u32 spriteColorCode;
    union {
        u32 packed;
        struct {
            u16 x;
            u16 y;
        } offset;
    } drawOrigin;
    u32 drawAreaTopLeft;
    u32 drawAreaBottomRight;
    union {
        u32 packed[3];
        struct {
            u16 held;
            u16 repeated;
            u16 pressed;
            u16 repeatedSnapshot;
            u16 heldSnapshot;
            u16 pressedSnapshot;
        } masks;
    } input;
    union {
        u32 packed;
        struct {
            u16 window;
            u16 ui;
        } masks;
    } flags;
    union {
        u32 packed;
        u8 targetListFlags;
        struct {
            unsigned targetListMode : 4;
            unsigned forceTargetList : 4;
            u8 frameAdvanced;
            u8 packetReady;
            u8 windowBackgroundOffset;
        } fields;
    } frame;
    u16 analogStickDirectionAngle;
    u8 analogStickDirectionFlags;
    u8 analogStickRepeatTimer;
    u8 submenuPageIndex;
    u8 submenuAdjacentPageIndex;
    u8 submenuPageCount;
    s8 selectionIndex;
    u8 frameCounter;
    s8 battleUiMode;
    u8 checkCursorOverlap;
    u8 submenuVisibleRowCount;
    u16 submenuWindowProgress;
    s16 submenuPageTransition;
    union BattleUiDrawArea workRect;
    union BattleUiDrawArea clipRect;
    u16 iconId;
    u16 iconClutOffset;
    BattleUiCursor cursors[BATTLE_UI_CURSOR_COUNT];
} BattleUiScratch;

typedef struct {
    u8 workspace[0x390];
    BattleUiScratch ui;
} BattleScratchpadLayout;

typedef struct {
    s32 hpAnimationStepFixed;
    s32 displayHpFixed;
    s16 maxHp;
    s16 targetHp;
    u8 maxHpDigits[BATTLE_HUD_HP_DIGIT_COUNT];
    u8 currentHpDigits[BATTLE_HUD_HP_DIGIT_COUNT];
} BattleHudHpValue;

typedef struct {
    u8 *characterName;
    u8 *gfName;
    u16 rowX;
    u16 rowY;
    u32 persistentStatusMask;
    u32 battleStatusMask;
    BattleHudHpValue hp[BATTLE_HUD_HP_VALUE_COUNT];
    u8 gfTransitionProgress;
    u8 gfDisplayFlags;
    u8 latchedGfDisplayFlags;
    u8 rowIndex;
    s16 atbGaugeWidth;
    s16 gfSummonGaugeWidth;
    s16 hpAndGaugeClipX;
    s16 nameClipX;
    s8 partySlotIndex;
    u8 active;
    u8 unk4A[2];
    u16 gfNameWidth;
    u16 gfNameOffsetX;
    u8 renderEnabled;
    u8 pendingRenderEnabled;
    u8 displayedStatusIndex;
    u8 previousDisplayedStatusIndex;
    u8 savedMenuCursors[BATTLE_HUD_SAVED_MENU_CURSOR_COUNT];
    u8 savedDrawCursors[BATTLE_UI_ENEMY_COUNT];
    u8 savedDrawEnemyIndex;
    u8 unk69[3];
} BattleHudEntry;

extern BattleHudEntry g_battleHudEntries[];
u8 *RenderBattlePartyPanelCurrentHp(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY);
u8 *RenderBattlePartyPanelMaxHp(P_TAG *orderingTable, u8 *packetCursor, const BattleHudEntry *entry, s32 drawX, s32 drawY);

void ExpandBattleHudNameClipBounds(const RECT *rect);
void ExpandBattleHudHpAndGaugeClipBounds(const RECT *rect);
void ResetBattleHudTransition(void);
void ResetBattleHudEntry(BattleHudEntry *entry, s32 partySlotIndex);
void ResetBattleHudSavedCursors(BattleHudEntry *entry);
void RebuildBattleHudRows(void);
void SetBattleHudRenderRequest(s32 partySlotIndex, s32 renderEnabled);
void SetBattleCursorSelectionCount(s32 cursorSelector, s32 remainingSelections);
void SetBattleCursorPosition(s32 x, s32 y, s32 visible, s32 cursorFlags);
void SetBattleCursorLayer(s32 cursorSelector, s32 layer);

void PresentBattleFrameAndUpdateVibration(u32 vsyncInterval, DISPENV *displayEnv, DRAWENV *drawEnv,
                                          DRAWENV *previousDrawEnv);
void DrawBattleIconString(u32 *orderingTable, u32 screenPosition, u8 *icons, u32 colorAndFlags);
void CleanupBattleSubsystems(void);
void SetBattleFocusedDialog(s32 dialogIndex);
void RenderBattleAnimationFrames(s32 frameCount);
void RenderBattleHudAndUpdateTargetProjections(u32 *orderingTable, DRAWENV *drawEnv, s32 frameCount);
s32 GetBattleHeldButtons(s32 controllerIndex);
s32 GetBattleNewlyPressedButtons(s32 controllerIndex);
s32 CanAdvanceBattleAtb(void);
s32 GetBattleReadyPartyMemberCount(void);
s32 CanSwitchBattleCommandPartyMember(void);
s32 IsBattlePartyMemberReady(s32 partySlotIndex);
void ClearBattleReadyPartyMask(void);
void QueueBattleHudDisplayRequest(void);
void RequestBattlePartyHudRefresh(void);
void RequestBattleUiTasksEnabled(s32 enabled);

struct BattleUiTask;
u8 *RenderBattlePartyHudEntries(P_TAG *orderingTable, u8 *packetCursor, struct BattleUiTask *task, s32 taskState);

void ProcessBattleUiCommandQueue(void);
void RequestBattleHudDisplay(void);
void UpdateBattlePartyHudEntries(void);
void PlayBattleUiSoundIfUnpaused(s32 soundIndex);
s32 GetNextBattleReadyPartyMember(s32 partySlotIndex);
void RemoveBattleReadyPartyMember(s32 partySlotIndex);
void AddBattleReadyPartyMember(s32 partySlotIndex);

u8 *AppendBattleUiGradientBar(P_TAG *orderingTable, u8 *packetCursor, u32 leftColor, u32 rightColor);
void InitializeBattleUi(void);

#endif /* BC_OBJECT17_H */
