#ifndef BATTLE_BC_OBJECT20_H
#define BATTLE_BC_OBJECT20_H

#include "common.h"
#include "battle.h"
#include "battle/bc_object18.h"
#include "battle/bc_object17.h"
#include "psxsdk/libgte.h"

/**
 * @file
 * @brief Battle command submenus, target selection, cursor navigation and projection.
 */

enum {
    BATTLE_TARGET_SELECTION_CONTEXT_COUNT = 2,
    BATTLE_TARGET_SLOT_COUNT = 7,
    BATTLE_ENEMY_TARGET_MASK = 0x78,
    BATTLE_SELECTION_NO_CURSOR = 0x0080,
    BATTLE_TARGET_PROJECTION_FRAME_COUNT = 4,
    BATTLE_TARGET_PROJECTION_INITIAL_WRITE_INDEX = 2,
    BATTLE_TARGET_NO_NEIGHBOR = -1,
    BATTLE_TARGET_FORCE_LIST_MASK = 0xF0,
    BATTLE_SUBMENU_LIST_MODE_MASK = 0xF,
    BATTLE_SUBMENU_CLOSED_SLOT = -2,
    BATTLE_SUBMENU_TARGET_MASK = BATTLE_PARTY_TARGET_MASK | BATTLE_ENEMY_TARGET_MASK
};

enum {
    BATTLE_SUBMENU_RECT_X = 0x1A,
    BATTLE_SUBMENU_RECT_Y = 0x98,
    BATTLE_SUBMENU_RECT_HEIGHT = 0x40,
    BATTLE_SUBMENU_ROWS_PER_PAGE = 4,
    BATTLE_SUBMENU_ROW_HEIGHT = 13,
    BATTLE_SUBMENU_NAME_INSET_X = 12,
    BATTLE_SUBMENU_TEXT_INSET_Y = 7
};

void RefreshBattleTargetMasksAndEnemyNames(void);
void SetBattleTargetListVisibility(s32 visible);
u16 FindForwardBattleTargetOnDefaultSide(s32 targetInfo, s32 startingMask, s32 availableMask);

typedef struct {
    u16 state;
    u16 availableMask;
    u8 targetInfo;
    u8 battlefieldCursorBlinkPhase;
    u8 listCursorBlinkPhase;
    u8 multiTargetCursorIndex;
    u8 enemyListCount;
    u8 partyListCount;
    u8 targetsKnockedOutAllies;
    u8 targetListGroupMask;
    u16 selectionMask;
    u16 sideMask;
    union {
        u32 packed;
        struct {
            u16 width;
            u16 height;
        } size;
    } enemyListDimensions;
    s16 enemyListY;
    u16 partyListHeight;
    union {
        u32 packed;
        struct {
            s16 x;
            s16 y;
        } position;
    } partyListOrigin;
    s16 menuCursorX;
    s16 menuCursorY;
    u16 previousEnemyMask;
    u16 previousPartyMask;
    u8 statusWindowFlags;
    u8 requestedListVisibility;
    u8 listVisible;
    u8 listMode;
    u8 suppressInitialRightInput;
    u8 reserved29;
    s16 transitionProgress;
} BattleTargetSelection;

extern u8 g_battleTargetSelectionIndex;
extern u16 g_battleUiTargetMaskWithKoEnemies;
extern BattleTargetSelection g_battleTargetSelections[BATTLE_TARGET_SELECTION_CONTEXT_COUNT];

s32 UpdateBattleTargetSelection(void);
void StartBattleTargetSelection(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                s32 menuCursorX, s32 menuCursorY);
void StartBattleTargetSelectionIgnoringHeldRight(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                                s32 menuCursorX, s32 menuCursorY);

enum {
    BATTLE_TARGET_LINK_PAIRS_PER_SLOT = 2
};

typedef struct {
    s8 previousSlot;
    s8 nextSlot;
} BattleTargetLinkPair;

typedef struct {
    s8 groupPrevious;
    s8 groupNext;
    s8 overallPrevious;
    s8 overallNext;
} BattleTargetNavigationLinks;

typedef struct {
    DVECTOR bottomAnchors[BATTLE_TARGET_SLOT_COUNT];
    u16 projectionAndCameraFlags;
    u16 visibleTargetMask;
    u8 unk20[2];
    u8 sequenceNumber;
    s8 lastTargetSlot;
    union {
        BattleTargetNavigationLinks bySlot[BATTLE_TARGET_SLOT_COUNT];
        BattleTargetLinkPair pairs[BATTLE_TARGET_SLOT_COUNT * BATTLE_TARGET_LINK_PAIRS_PER_SLOT];
    } navigation;
} BattleTargetProjectionFrame;

u32 GetBattleUiTargetMask(s32 includeKoParty);
void AdvanceBattleTargetProjectionWriteFrame(void);
void AdvanceBattleTargetProjectionReadFrame(void);
BattleTargetProjectionFrame *GetBattleTargetProjectionWriteFrame(void);
BattleTargetProjectionFrame *GetBattleTargetProjectionReadFrame(void);
s32 IsBattleTargetProjectionCameraControlClear(void);
void InitializeBattleTargetProjectionFrames(void);
void RenderActiveBattlePartyMemberIndicator(void);
typedef union {
    DVECTOR coordinates[BATTLE_TARGET_SLOT_COUNT];
    u32 wordAlignment;
} BattleTargetBottomAnchorBuffer;

extern u16 g_battleLastProjectedBottomAnchorMask;
u16 ProjectBattleTargetBottomAnchors(BattleTargetBottomAnchorBuffer *bottomAnchors, u8 *unusedWorkspace, u16 projectionAndCameraFlags);
void WriteBattleTargetProjectionFrame(DVECTOR *bottomAnchors, u8 *unusedWorkspace, u16 projectionAndCameraFlags, u16 visibleTargetMask);
void BuildBattleTargetNavigationLinks(u16 targetMask);

typedef struct {
    DVECTOR screenPosition;
    s16 negativeDepth;
    s16 pad;
} BattleTargetProjection;

void ProjectBattleTargetBasePositions(u16 targetMask, SVECTOR *basePositions, BattleTargetProjection *projections);

enum {
    BATTLE_TARGET_MASK_ALL_BITS = 0xFFFF
};

typedef enum {
    BATTLE_COMMAND_SUBMENU_MODE_MAGIC = 1,
    BATTLE_COMMAND_SUBMENU_MODE_ITEM = 2,
    BATTLE_COMMAND_SUBMENU_MODE_GF = 3,
    BATTLE_COMMAND_SUBMENU_MODE_LIMIT_BREAK = 4
} BattleCommandSubmenuMode;

typedef BattleCommandArgument *(*BattleSubmenuEntryProvider)(s32 partySlotIndex);

typedef struct {
    BattleSubmenuEntryProvider getEntries;
    u8 *(*getEntryName)(s32 entryId);
    u8 *(*getEntryDescription)(s32 entryId);
    BattleSubmenuRect redrawRect;
    u8 state;
    u8 visibleRowCount;
    u8 limitBreakListMode;
    u8 suppressInitialRightInput;
    s16 windowProgress;
    u8 castCount;
    s8 partySlotIndex;
    u8 selectionIndices[4];
    u8 lastPopulatedIndex;
    u8 pageCount;
    u8 submenuMode;
    u8 windowWidth;
    u8 entryCount;
    u8 commandId;
    u8 selectionIndex;
    u8 selectionCount;
    s16 pageTransition;
    s16 pageTransitionStep;
    s16 cursorBaseX;
    u8 cursorBaseY;
    u8 windowHeight;
    s16 noticeTimer;
    u8 reserved32[2];
    s8 selectedCounts[BATTLE_SUBMENU_ENTRY_CAPACITY];
} BattleCommandSubmenu;

typedef struct {
    BattleCommandArgument *limitBreakArgs;
    s16 windowProgress;
    s16 spellRowSlideProgress;
    s8 selectedChoice;
    u8 partySlotIndex;
    u8 unk0A;
    u8 state;
    u8 displayedSpellId;
    u8 displayedSpellCastCount;
    u8 outgoingSpellId;
    u8 outgoingSpellCastCount;
    u8 commandId;
} BattleSelphieSlotsSubmenu;

typedef struct {
    s32 state;
    s8 partySlotIndex;
    u8 commandId;
    u8 subMenuFlags;
    u8 ignoreHeldRight;
} BattleCommandTargetSubmenu;

typedef struct {
    s32 state;
    u8 partySlotIndex;
    u8 reserved05;
    u8 targetInfo;
    u8 commandFlags;
    u8 optionIndex;
    u8 choiceIndex;
    u8 commandId;
    u8 sourceSlotIndex;
    u8 selectedMagicOrGfId;
    u8 reserved0D[3];
    u8 optionWindowX;
    u8 optionWindowY;
    u8 optionWindowHeight;
    u8 optionWindowWidth;
    u8 choiceWindowX;
    u8 choiceWindowY;
    u8 choiceWindowWidth;
    u8 choiceWindowHeight;
    u8 optionRowCount : 4;
    u8 choiceRowCount : 4;
    u8 cursorVisible;
    u8 noticeType;
    u8 noticeTimer;
    s8 optionInputDelayUpdates;
    u8 optionsRefreshed;
    u8 suppressAutoCancel;
    u8 reserved1F;
    s16 optionWindowProgress;
    s16 choiceWindowProgress;
    BattleEnemyDrawSlot *options;
    BattleCommand *choices;
    u8 reserved2C[4];
    u16 reserved30;
} BattleDrawMenu;

union BattleCommandSubmenuWorkspace {
    BattleDrawMenu draw;
    BattleCommandTargetSubmenu targeting;
    BattleCommandSubmenu standard;
    BattleSelphieSlotsSubmenu slots;
};

extern union BattleCommandSubmenuWorkspace g_battleCommandSubmenuState;

u8 *RenderBattleTargetList(P_TAG *orderingTable, u8 *packetCursor);
s32 GetBattleTargetListMode(void);
s32 GetBattleTargetSideMask(void);
u32 BuildBattleTargetSelectionMask(u32 targetInfo, u32 selectionMask, u32 availableMask, u32 sideMask);
s32 FilterBattleTargetsByDefaultSide(s32 targetInfo, s32 availableMask);
void ResumeBattleTargetSelection(s32 listMode, u8 targetInfo, u8 statusWindowFlags, s32 entryFlags,
                                 s32 menuCursorX, s32 menuCursorY, u16 selectionMask, u16 sideMask);
void ClearBattleSubmenuSelectedCounts(void);
void UpdateBattleCommandSubmenu(void);
void SetBattleSubmenuRedrawRect(const BattleSubmenuRect *redrawRect);

/** @brief Restore the saved submenu cursor and select its initial page. */
void InitializeBattleCommandSubmenuSelection(s32 partySlotIndex, s32 submenuMode, s32 commandId, s32 entryCount,
                   s32 selectionCount, BattleSubmenuEntryProvider getEntries);

u8 *RenderBattleUnselectedTargetMarkers(P_TAG *orderingTable, u8 *packetCursor, BattleUiTask *unusedTask);

#endif /* BATTLE_BC_OBJECT20_H */
