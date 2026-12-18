#include "common.h"
#include "sound.h"
#include "battle/bc_object9.h"
#include "game.h"
#include "main.h"
#include "cd.h"
#include "cdrom.h"
#include "battle.h"
#include "gf.h"
#include "gamestate.h"
#include "psxsdk/libetc.h"
#include "battle/bc_object10.h"
#include "battle/bc_object12.h"
#include "battle/bc_object1.h"
#include "battle/bc_object2.h"
#include "status.h"
#include "battle/bc_object7.h"
#include "battle/bc_object16.h"
#include "battle/bc_object17.h"
#include "battle/bc_object20.h"
#include "ui/dialog.h"

/**
 * @file bc_object1.c
 * @brief Runs the battle loop, from setup through the end transition.
 *
 * Schedules battle tasks and display commands, loads formation and resource data, and supplies battle RNG.
 */

enum {
    BATTLE_ATTACK_FLAG_BREAK_DAMAGE_LIMIT = 0x08,
    BATTLE_EXTENDED_DAMAGE_CAP = 60000
};

enum {
    BATTLE_END_TIMER_INACTIVE = 0xFF
};

enum {
    BATTLE_VSYNC_COUNTER_QUERY = -1,
    BATTLE_FORMATION_ENCOUNTER_TYPE_MASK = 0xE0
};

enum {
    BATTLE_END_MUSIC_FADE_DURATION = 60,
    BATTLE_LOGIC_TASK_DONE = 1
};

enum {
    BATTLE_END_DURATION_VICTORY = 60,
    BATTLE_END_DURATION_VICTORY_WITHOUT_SEQUENCE = 30,
    BATTLE_END_DURATION_ESCAPE = 40,
    BATTLE_END_DURATION_DEFEAT = 60,
    BATTLE_END_TRANSITION_LEAD_FRAMES = 15
};

enum {
    BATTLE_TASK_LINK_INVALID_INDEX = 0xFF
};

enum {
    BATTLE_FORMATION_SECTOR_BYTES = 0x800,
    BATTLE_FORMATION_SECTOR_BUFFER = 0x801C0000
};

static void QueueBattleCannotEscapeNotice(void);
static void ProcessBattleAiTriggerBySequence(s32 triggerSequence);
static void ProcessPendingBattleAiTriggers(void);
static void ScheduleBattleEndTransition(s32 delayFrames);
static void CheckBattleEndConditions(void);
static void ResetBattleActionQueueCallback(void);
static void FinishBattleAction(void);
static void CompleteBattleActorTurn(void);
static void ProcessBattleTurnEndDamage(void);
static void MarkBattleReadyToBeginUpdate(void);
static void MarkBattleReadyForEntitySetup(void);
static u8 FindFreeBattleTaskLinkIndex(TaskLink *links, s32 linkCount);

extern CdFileDesc g_battleFormationFileDesc;
extern CdFileDesc g_battleFileDescs[];

void RunBattleLoop(void) {
    s32 partySlotIndex;

    InitializeBattle();
    while (g_battleSystem.header.endTimer != 0) {
        switch (g_battleSystem.header.battlePhase) {
            case BATTLE_PHASE_SET_UP_ENTITIES:
                QueueBattleInitialEntitySetup();
                break;

            case BATTLE_PHASE_WAIT_FOR_INITIAL_SETUP:
            case BATTLE_PHASE_WAIT_FOR_BATTLE_UPDATE:
                WaitForBattleUnpauseAndUpdateFrame();
                break;

            case BATTLE_PHASE_BEGIN_BATTLE_UPDATE:
                BeginBattleUpdatePhase();
                break;

            case BATTLE_PHASE_UPDATE:
                RefreshBattleTargetMasksAndEnemyNames();
                g_battleSystem.battleLogicBusy = 1;
                CheckBattleEndConditions();
                QueueBattleEscapeStanceChange();
                for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
                    QueuePendingBattlePartyActions(g_battleSystem.pendingPartyActions[partySlotIndex].actions);
                }

                QueuePendingBattleEnemyAiTurnScripts();
                if (g_battleSystem.clearActionQueuesOnBattleEnd != 0) {
                    ClearBattleActionQueue(1);
                    ClearBattleActionQueue(2);
                    ClearBattleActionQueue(0);
                }

                if (g_battleSystem.actionUpdatesSuspended == 0) {
                    ProcessNextBattleActionQueueSlot();
                    ResolvePendingBattleGunbladeTriggerHit();
                }

                if ((g_battleSystem.atbUpdateActive != 0) && (g_battleSystem.actionUpdatesSuspended == 0) && (g_battleSystem.header.actionProcessingLocked == 0) && (g_battleConfig.result == BATTLE_RESULT_UNDETERMINED)) {
                    UpdateBattleStatusTimers();
                    UpdateBattleAutoSummonTimer();
                }

                RunBattleLogicTasks();
                ReleaseCompletedBattleLogicTasks();
                g_battleSystem.battleLogicBusy = 0;
                WaitForBattleUnpauseAndUpdateFrame();
                UpdateBattleEndTimer();
                QueueBattleCannotEscapeNotice();
                break;
        }
    }

    FinalizeBattleAndSelectReturnMode();
}

void UpdateBattleEndTimer(void) {
    if ((g_battleSystem.header.endTimer != BATTLE_END_TIMER_INACTIVE) && (g_battleSystem.header.endTimer != 0)) {
        g_battleSystem.header.endTimer--;
    }
}

static void QueueBattleCannotEscapeNotice(void) {
    if (g_battleSystem.header.cannotEscapeNoticePending != 0) {
        QueueBattleMessageCommand(getMenuString(4), 1, BATTLE_MESSAGE_PRIORITY_CANNOT_ESCAPE_NOTICE, 240, 86);
    }
}

void InitializeBattleDisplayAndUi(void) {
    while (g_renderMode != RENDER_IDLE);
   
    g_renderMode = RENDER_BATTLE;
    InitializeBattleUi();
}

void InitializeBattle(void) {
    s32 partySlotIndex;

    WaitForGamePadDetection();
    ResetBattleLogicTasks();

    g_battleSystem.battleLogicBusy = 1;
    g_battleSystem.header.battlePhase = BATTLE_PHASE_WAIT_FOR_INITIAL_SETUP;
    g_battleSystem.unk12EC = 255;
    g_battleSystem.header.endTimer = BATTLE_END_TIMER_INACTIVE;
    g_battleConfig.result = BATTLE_RESULT_UNDETERMINED;
    g_battleSystem.coveredTargetSlotIndex = BATTLE_INVALID_ENTITY_SLOT;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        g_battleConfig.obtainedGf[partySlotIndex] = GF_NONE;
    }

    SeedBattleRandomCursors(VSync(BATTLE_VSYNC_COUNTER_QUERY));
    InitializeBattleFrameSystems();
    ReadBattleFormationRecord(g_battleConfig.battleSceneId, &g_battleSystem.formation);
    
    if (!(g_battleSystem.formation.flags & BATTLE_FORMATION_ENCOUNTER_TYPE_MASK)) {
        g_battleConfig.battleFlags |= g_battleSystem.formation.flags & ~BATTLE_FORMATION_SKIP_RESULTS;
    } 
    
    else {
        g_battleConfig.battleFlags &= ~BATTLE_FORMATION_ENCOUNTER_TYPE_MASK;
        g_battleConfig.battleFlags |= g_battleSystem.formation.flags & ~BATTLE_FORMATION_SKIP_RESULTS;
    }
    
    ClearBattleRewards();
    ClearBattleActionQueue(1);
    ClearBattleActionQueue(2);
    ClearBattleActionQueue(0);
    RefreshBattleFormationSlotActivity();
    ClearAllBattleEntitySlots();
    InitializeBattleParty();
    PopulateBattleItemMenu();
    ResetBattleActionQueueIndices();
    QueueBattleStageOverlayLoad();
    QueueBattleDisplayAndStageFadeIn();
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_LOAD_COMMON_RESOURCES, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    QueueBattleEnemyModelLoads();
    QueueBattleActionCallback(MarkBattleReadyForEntitySetup);
}

void QueueBattleInitialEntitySetup(void) {
    InitializeBattleFormationEnemies();
    InitializeBattleOpeningFormation();
    QueueBattleInitialEnemyFormation();
    QueueBattlePartyModelLoads();
    QueueBattlePartyPlacement();
    QueueBattleActionCallback(QueueBattleHudDisplayRequest);
    QueueBattleOpeningFormationNotice();
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    QueueBattleActionCallback(MarkBattleReadyToBeginUpdate);
    g_battleSystem.header.battlePhase = BATTLE_PHASE_WAIT_FOR_BATTLE_UPDATE;
}

void BeginBattleUpdatePhase(void) {
    g_battleSystem.pauseAllowed = 1;
    RefreshBattleTargetMasksIncludingKo();
    ClearSharedBattleAiVariables();
    QueueBattleEnemyInitializationAiScripts();
    g_battleSystem.atbUpdatesEnabled = 1;
    TryQueueBattleOpeningOdinSummon();
    TryQueueBattleOpeningGilgameshSummon();
    ResetBattleAutoSummonTimer();
    g_battleSystem.header.battlePhase = BATTLE_PHASE_UPDATE;
}

void QueueBattleEnemyInitializationAiScripts(void) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if ((g_battleSystem.entities[entitySlotIndex].controlFlags & CTRL_ACTIVE)
            && (g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_AI_ENTITY_ENEMY)
            && !(g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_AI_ENTITY_ACTION_DISABLED)) {
            QueueBattleAiScriptEvent(entitySlotIndex, BATTLE_AI_SCRIPT_INITIALIZATION, BATTLE_AI_QUEUE_DEFAULT_PATH);
        }
    }
}

u32 IsBattlePaused(void) {
    return g_battleSystem.paused;
}

u32 IsBattlePauseAllowed(void) {
    return g_battleSystem.pauseAllowed;
}

void WaitForBattleUnpauseAndUpdateFrame(void) {
    if (g_battleSystem.pauseAllowed != 0) {
        while (IsBattleUiPaused() != 0) {
            g_battleSystem.paused = 1;
            UpdateBattleLoopCdRead();
        }
    }

    g_battleSystem.paused = 0;
    UpdateBattleLoopCdRead();
    UpdateAndRenderBattleFrame();
}

void QueueBattleStageOverlayLoad(void) {
    BattleActionQueueArguments *arguments =
        QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_LOAD_STAGE_OVERLAY, BATTLE_QUEUE_PRIORITY_NORMAL, 0);

    arguments->stageResourceId = g_battleSystem.formation.stageId;
}

void QueueBattleDisplayAndStageFadeIn(void) {
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_ENABLE_DISPLAY, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_INITIALIZE_STAGE_AND_FADE_IN, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
}

/**
 * @brief Show the countdown timer in battle if the field was showing it.
 *
 * If bit 2 of g_battleConfig.battleFlags is set (DISPTIMER sets it), calls
 * setHudBrightness(0x1000) and setCountdownVisible(1).
 */
void ShowBattleCountdownIfEnabled(void) {
    if (g_battleConfig.battleFlags & BATTLE_FLAG_COUNTDOWN) {
        setHudBrightness(BRIGHTNESS_NORMAL);
        setCountdownVisible(1);
    }
}

void QueueBattleEnemyModelLoad(s32 entitySlotIndex, s32 formationSlotIndex) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    commandData.entity = &g_battleSystem.entities[entitySlotIndex];
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_LOAD_ENTITY_MODEL, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    arguments->modelLoad.slotIndex = entitySlotIndex;
    arguments->modelLoad.modelId = g_battleSystem.formation.modelIds[formationSlotIndex];
}

void QueueBattleEnemyModelLoads(void) {
    s32 entitySlotIndex = BATTLE_PARTY_SLOT_COUNT;
    s32 formationSlotIndex;

    for (formationSlotIndex = 0; formationSlotIndex < BATTLE_FORMATION_SLOT_COUNT; formationSlotIndex++) {
        if (g_battleSystem.formationSlotActive[formationSlotIndex]) {
            QueueBattleEnemyModelLoad(entitySlotIndex, formationSlotIndex);
            entitySlotIndex++;
        }
    }
}

s32 TestBattleFormationMaskBit(s32 formationMask, s32 slotBitIndex) {
    s32 maskedBit = formationMask & (1 << slotBitIndex);

    return maskedBit != 0 ? 1 : 0;
}

void QueueBattleFormationEnemyInitialization(s32 entitySlotIndex, s32 formationSlotIndex) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    SnapshotBattleEntityModelStatuses(entitySlotIndex);
    ClearBattleSlotIfKoOrEjected(entitySlotIndex);
    commandData.entity = &g_battleSystem.entities[entitySlotIndex];
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_INITIALIZE_ENTITY, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    arguments->modelSetup.slotIndex = entitySlotIndex;
    arguments->modelSetup.defaultScriptId = BATTLE_ANIMATION_SCRIPT_IDLE;
    
    if (g_battleSystem.entities[entitySlotIndex].controlFlags & BATTLE_ENTITY_CONTROL_INITIALLY_HIDDEN) {
        arguments->modelSetup.flags = BATTLE_MODEL_SETUP_START_HIDDEN;
    } 
    
    else {
        arguments->modelSetup.flags = 0;
    }

    g_battleSystem.entities[entitySlotIndex].comFileId = g_battleSystem.formation.modelIds[formationSlotIndex];
    g_battleSystem.entities[entitySlotIndex].modelPosition.x = g_battleSystem.formation.positions[formationSlotIndex].x;
    g_battleSystem.entities[entitySlotIndex].modelPosition.y = g_battleSystem.formation.positions[formationSlotIndex].y;
    g_battleSystem.entities[entitySlotIndex].modelPosition.z = g_battleSystem.formation.positions[formationSlotIndex].z;
}

void QueueBattleInitialEnemyFormation(void) {
    s32 entitySlotIndex = BATTLE_PARTY_SLOT_COUNT;
    s32 formationSlotIndex;

    for (formationSlotIndex = 0; formationSlotIndex < BATTLE_FORMATION_SLOT_COUNT; formationSlotIndex++) {
        if (g_battleSystem.formationSlotActive[formationSlotIndex]) {
            QueueBattleFormationEnemyInitialization(entitySlotIndex, formationSlotIndex);
            entitySlotIndex++;
        }
    }
}

void QueueBattleEntityInitialization(s32 entitySlotIndex) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    RefreshBattleHpThresholdFlags(entitySlotIndex, g_battleSystem.entities[entitySlotIndex].currentHp, &g_battleSystem.entities[entitySlotIndex].status);
    SnapshotBattleEntityModelStatuses(entitySlotIndex);
    ApplyBattlePartyMemberStatusChanges(entitySlotIndex, g_battleSystem.entities[entitySlotIndex].status, g_battleSystem.entities[entitySlotIndex].flags);
    commandData.entity = &g_battleSystem.entities[entitySlotIndex];
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_INITIALIZE_ENTITY, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    arguments->modelSetup.slotIndex = entitySlotIndex;
    arguments->modelSetup.defaultScriptId = 0;
    arguments->modelSetup.flags = 0;
}

void QueueBattlePartyPlacement(void) {
    s32 activePartyMemberCount;
    s32 positionIndex;
    s32 partySlotIndex;

    activePartyMemberCount = 0;
    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId != BATTLE_INVALID_ENTITY_SLOT) {
            activePartyMemberCount++;
        }
    }

    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_EXPAND_ANIMATION_PACKET_BUFFER, BATTLE_QUEUE_PRIORITY_NORMAL, 0);
    positionIndex = 0;
    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId != BATTLE_INVALID_ENTITY_SLOT) {
            QueueBattleEntityInitialization(partySlotIndex);
            g_battleSystem.entities[partySlotIndex].modelPosition.y = 0;
            
            switch (activePartyMemberCount) {
                case 1:
                    g_battleSystem.entities[partySlotIndex].modelPosition.x = g_battleSinglePartyStartPosition.x;
                    g_battleSystem.entities[partySlotIndex].modelPosition.z = g_battleSinglePartyStartPosition.z;
                    break;

                case 2:
                    g_battleSystem.entities[partySlotIndex].modelPosition.x = g_battleDuoPartyStartPositions[positionIndex].x;
                    g_battleSystem.entities[partySlotIndex].modelPosition.z = g_battleDuoPartyStartPositions[positionIndex].z;
                    positionIndex++;
                    break;
                    
                case 3:
                    g_battleSystem.entities[partySlotIndex].modelPosition.x = g_battleTrioPartyStartPositions[positionIndex].x;
                    g_battleSystem.entities[partySlotIndex].modelPosition.z = g_battleTrioPartyStartPositions[positionIndex].z;
                    positionIndex++;
                    break;
            }
        }
    }
}

void QueueBattlePartyMemberModelLoad(s32 partySlotIndex) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    commandData.entity = &g_battleSystem.entities[partySlotIndex];
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_LOAD_ENTITY_MODEL, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    arguments->modelLoad.slotIndex = partySlotIndex;
    arguments->modelLoad.modelId = g_battleSystem.entities[partySlotIndex].comFileId;
}

void QueueBattlePartyModelLoads(void) {
    s32 partySlotIndex;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        if (g_battleSystem.entities[partySlotIndex].comFileId != PARTY_SLOT_EMPTY) {
            QueueBattlePartyMemberModelLoad(partySlotIndex);
        }
    }
}

static void ProcessBattleAiTriggerBySequence(s32 triggerSequence) {
    s32 entitySlotIndex;

    for (entitySlotIndex = 0; entitySlotIndex < BATTLE_AI_ENTITY_SLOT_COUNT; entitySlotIndex++) {
        if (g_battleSystem.entities[entitySlotIndex].aiTriggerSequence == triggerSequence) {
            if (g_battleSystem.entities[entitySlotIndex].pendingAiScriptType != 0) {
                if (g_battleSystem.entities[entitySlotIndex].pendingAiScriptType == BATTLE_AI_SCRIPT_COUNTER) {
                    if (!(g_battleSystem.entities[entitySlotIndex].status & STATUS_KO)) {
                        QueueBattleAiScriptEvent(entitySlotIndex, g_battleSystem.entities[entitySlotIndex].pendingAiScriptType,
                                                 BATTLE_AI_QUEUE_DEFAULT_PATH);
                    }
                } else {
                    QueueBattleAiScriptEvent(entitySlotIndex, g_battleSystem.entities[entitySlotIndex].pendingAiScriptType,
                                             BATTLE_AI_QUEUE_DEFAULT_PATH);
                }

                g_battleSystem.entities[entitySlotIndex].aiTriggerSequence = 0;
                g_battleSystem.entities[entitySlotIndex].pendingAiScriptType = 0;
                return;
            }
        }
    }
}

static void ProcessPendingBattleAiTriggers(void) {
    s32 triggerSequence;

    if (g_battleConfig.result == BATTLE_RESULT_UNDETERMINED &&
        (g_battleSystem.battleEndCheckDeferred == 1 ||
         (FindFirstUndefeatedBattlePartySlot() != BATTLE_INVALID_ENTITY_SLOT && FindFirstUndefeatedBattleEnemySlot() != BATTLE_INVALID_ENTITY_SLOT))) {
        for (triggerSequence = 0; triggerSequence < g_battleSystem.aiTriggerCount; triggerSequence++) {
            ProcessBattleAiTriggerBySequence(triggerSequence);
        }
    }
}

void UpdateBattleEndTransitionTask(s32 taskIndex) {
    TaskEntry *taskEntry = &g_battleSystem.taskData[taskIndex];

    if (taskEntry->timer == 0) {
        QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_FADE_OUT_SCREEN, BATTLE_QUEUE_PRIORITY_HIGH, 0);

        if (g_battleSystem.endOrReplacement.battleEndMode == BATTLE_END_MODE_DEFEAT) {
            sndCmdC1(g_musicSequenceHandle, BATTLE_END_MUSIC_FADE_DURATION, BATTLE_MUSIC_VOLUME_SILENT);
        }

        taskEntry->done = BATTLE_LOGIC_TASK_DONE;
    }

    taskEntry->timer--;
}

static void ScheduleBattleEndTransition(s32 delayFrames) {
    TaskEntry *taskEntry = &g_battleSystem.taskData[AllocateBattleLogicTask(&UpdateBattleEndTransitionTask)];
    taskEntry->timer = delayFrames;
}

static void CheckBattleEndConditions(void) {
    if (g_battleSystem.header.actionProcessingLocked == 0) {
        TryQueueBattleAiGameOver();
        TryQueueBattlePartyDefeat();
        TryQueueBattleTimeUp();
        TryQueueBattleVictory();
        TryQueueBattleEscapeSequence();
    }
}

static void MarkBattleReadyToBeginUpdate(void) {
    g_battleSystem.header.battlePhase = BATTLE_PHASE_BEGIN_BATTLE_UPDATE;
}

static void MarkBattleReadyForEntitySetup(void) {
    g_battleSystem.header.battlePhase = BATTLE_PHASE_SET_UP_ENTITIES;
}

static void ResetBattleActionQueueCallback(void) {
    ResetBattleActionQueueIndices();
}

static void FinishBattleAction(void) {
    g_battleSystem.header.actionProcessingLocked = 0;
    ProcessPendingBattleAiTriggers();
    ResetBattleActionQueueIndices();
    RefreshBattlePartyAndDrawOptions();
}

static void CompleteBattleActorTurn(void) {
    g_battleSystem.header.actionProcessingLocked = 0;
    ProcessPendingBattleAiTriggers();
    ResetBattleActionQueueIndices();
    RefreshBattlePartyAndDrawOptions();
    ResetBattleEntityAtbAndTurnRequests(g_battleSystem.header.activeActorSlotIndex);
}

static void ProcessBattleTurnEndDamage(void) {
    if (QueueBattleTurnEndDamage(g_battleSystem.header.activeActorSlotIndex) == 0) {
        CompleteBattleActorTurn();
    }
}

void LockBattleActionsAndDisableUi(void) {
    s32 partySlotIndex;

    g_battleSystem.escapeState = BATTLE_ESCAPE_LOCKED;
    g_battleSystem.header.cannotEscapeNoticePending = 0;
    g_battleSystem.actionUpdatesSuspended = 1;
    g_battleSystem.pauseAllowed = 0;
    g_battleSystem.atbUpdatesEnabled = 0;

    for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
        QueueBattlePartyMemberNotReady(partySlotIndex);
        g_battleSystem.entities[partySlotIndex].flags &= ~BATTLE_STATUS_GF_SUMMONING;
    }

    QueueBattleUiTaskDisable();
}

void StartBattleEndTimer(void) {
    s32 durationFrames;

    switch (g_battleSystem.endOrReplacement.battleEndMode) {
        case BATTLE_END_MODE_VICTORY:
            durationFrames = BATTLE_END_DURATION_VICTORY;
            break;

        case BATTLE_END_MODE_VICTORY_WITHOUT_SEQUENCE:
            durationFrames = BATTLE_END_DURATION_VICTORY_WITHOUT_SEQUENCE;
            break;

        case BATTLE_END_MODE_ESCAPE:
            durationFrames = BATTLE_END_DURATION_ESCAPE;
            break;

        case BATTLE_END_MODE_DEFEAT:
            durationFrames = BATTLE_END_DURATION_DEFEAT;
            break;
    }

    ScheduleBattleEndTransition(durationFrames - BATTLE_END_TRANSITION_LEAD_FRAMES);
    g_battleSystem.header.endTimer = durationFrames;
}

void DispatchBattleActionTransition(s32 transition) {
    switch (transition) {
        case BATTLE_TRANSITION_PREPARE_ACTION:
            g_battleSystem.header.actionProcessingLocked = 1;
            break;

        case BATTLE_TRANSITION_WAIT_FOR_ACTION:
            QueueBattleActionCallback(ResetBattleActionQueueCallback);
            break;

        case BATTLE_TRANSITION_FINISH_ACTION:
            QueueBattleActionCallback(FinishBattleAction);
            break;

        case BATTLE_TRANSITION_FINISH_TURN:
            QueueBattleActionCallback(ProcessBattleTurnEndDamage);
            break;

        case BATTLE_TRANSITION_COMPLETE_ACTOR_TURN:
            QueueBattleActionCallback(CompleteBattleActorTurn);
            break;

        case BATTLE_TRANSITION_LOCK_ACTIONS_AND_DISABLE_UI:
            QueueBattleActionCallback(LockBattleActionsAndDisableUi);
            break;
    }
}

void QueueBattleEscapeStanceChange(void) {
    if (g_battleSystem.escapeState != BATTLE_ESCAPE_LOCKED && g_battleSystem.escapeInputActive != g_battleSystem.previousEscapeInputActive) {
        if (g_battleSystem.escapeInputActive == 1) {
            QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_BEGIN_ESCAPE_STANCE, BATTLE_QUEUE_PRIORITY_HIGH, 0);
        } else {
            QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_END_ESCAPE_STANCE, BATTLE_QUEUE_PRIORITY_HIGH, 0);
        }
    }

    g_battleSystem.previousEscapeInputActive = g_battleSystem.escapeInputActive;
}

void QueueBattleActionCallback(void (*callback)(void)) {
    BattleActionQueueCommandData commandData;

    commandData.actionCallback = callback;
    QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_EXECUTE_CALLBACK, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
}

void QueueBattleMessageCommand(u8 *text, s32 displayFrames, s32 displayPriority, s32 queuePriority, s32 windowIconId) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    commandData.message = text;
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_DISPLAY_MESSAGE, queuePriority, commandData.rawData);
    arguments->message.displayDuration = displayFrames;
    arguments->message.displayPriority = displayPriority;
    arguments->message.cornerIcon = windowIconId;
}

void QueueBattleStatusModelRefresh(s32 slotIndex) {
    BattleActionQueueArguments *arguments;
    BattleActionQueueCommandData commandData;

    SnapshotBattleEntityModelStatuses(slotIndex);
    commandData.entity = &g_battleSystem.entities[slotIndex];
    arguments = QueueBattleActionCommand(BATTLE_QUEUE_COMMAND_REFRESH_STATUS_MODEL_FLAGS, BATTLE_QUEUE_PRIORITY_NORMAL, commandData.rawData);
    arguments->entity.slotIndex = slotIndex;
}

void SnapshotBattleEntityModelStatuses(s32 entitySlotIndex) {
    BattleEntityData* enemyData;

    g_battleSystem.entities[entitySlotIndex].modelPersistentStatus = g_battleSystem.entities[entitySlotIndex].status;
    g_battleSystem.entities[entitySlotIndex].modelBattleStatus = g_battleSystem.entities[entitySlotIndex].flags;

    if (entitySlotIndex >= BATTLE_PARTY_SLOT_COUNT) {
        enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;

        if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_ZOMBIE) {
            g_battleSystem.entities[entitySlotIndex].modelPersistentStatus &= ~STATUS_ZOMBIE;
        }

        if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_FLYING) {
            g_battleSystem.entities[entitySlotIndex].modelBattleStatus &= ~BATTLE_STATUS_FLOAT;
        }
    }
}

void QueueBattleStatusModelFlagChange(s32 slotIndex, s32 isBattleStatus, s32 statusIndex, s32 enabled) {
    s32 commandId;
    BattleActionQueueArguments *arguments;

    SnapshotBattleEntityModelStatuses(slotIndex);
    commandId = BATTLE_QUEUE_COMMAND_UPDATE_BATTLE_STATUS;
    if (isBattleStatus == 0) {
        commandId = BATTLE_QUEUE_COMMAND_UPDATE_PERSISTENT_STATUS;
    }

    arguments = QueueBattleActionCommand(commandId, BATTLE_QUEUE_PRIORITY_HIGH, 0);
    arguments->status.slotIndex = slotIndex;
    arguments->status.statusIndex = statusIndex;
    arguments->status.enabled = enabled;
}

void FadeBattleMusicOutIfAllowed(s32 fadeDuration) {
    if (!(g_battleConfig.battleFlags & BATTLE_CONFIG_FLAG_SKIP_VICTORY_SEQUENCE)) {
        sndCmdC1(g_musicSequenceHandle, fadeDuration, BATTLE_MUSIC_VOLUME_SILENT);
    }
}

BattleActionQueueArguments *QueueBattleActionCommand(s32 commandId, s32 priority, u32 commandDataWord) {
    return EnqueueBattleActionCommand(commandId, priority, commandDataWord);
}

s32 NextBattleRandomByte(void) {
    u8 tableIndex;

    tableIndex = g_battleRandomCursors[g_battleRandomCursorIndex]++;
    return g_battleRandomByteTable[tableIndex];
}

void SeedBattleRandomCursors(s32 seed) {
    s32 cursorIndex;

    g_battleRandomCursorIndex = 0;
    for (cursorIndex = 0; cursorIndex < BATTLE_RANDOM_CURSOR_COUNT; cursorIndex++) {
        g_battleRandomCursors[cursorIndex] = seed;
        seed = NextBattleRandomByte() & BATTLE_RANDOM_BYTE_MAX;
    }

    g_battleRandomCursorIndex = NextBattleRandomByte() & (BATTLE_RANDOM_CURSOR_COUNT - 1);
}

/**
 * @brief Reset a task-link table and its head index.
 *
 * Zeros @c fwd / @c bwd / @c unk2 in each of @p count link nodes, then
 * stores @c 0xFF into @p head as the end-of-list sentinel.
 *
 * @param links Pointer to the @c TaskLink array (typically
 *              @c g_battleSystem.taskLinks).
 * @param head  Pointer to the head-index byte (typically
 *              @c &g_battleSystem.taskHead).
 * @param count Number of link nodes to clear.
 */


void ResetBattleTaskLinks(TaskLink *links, u8 *headIndex, s32 linkCount) {
    s32 linkIndex;

    for (linkIndex = 0; linkIndex < linkCount; linkIndex++) {
        links[linkIndex].unk2 = 0;
        links[linkIndex].bwd = 0;
        links[linkIndex].fwd = 0;
    }

    *headIndex = BATTLE_TASK_LINK_INVALID_INDEX;
}

u8 FindBattleTaskTailLinkIndex(TaskLink *links, s32 linkCount) {
    s32 linkIndex;

    for (linkIndex = 0; linkIndex < linkCount; linkIndex++) {
        if (links[linkIndex].fwd == BATTLE_TASK_LINK_INVALID_INDEX) {
            return linkIndex;
        }
    }

    return 0;
}

/* The search requires a head entry. */
s32 FindBattleTaskHeadLinkIndex(TaskLink *links, s32 linkCount) {
    s32 linkIndex;

    for (linkIndex = 0; linkIndex < linkCount; linkIndex++) {
        if (links[linkIndex].bwd == BATTLE_TASK_LINK_INVALID_INDEX) {
            return linkIndex;
        }
    }
}

u32 AllocateBattleTaskLink(TaskLink *links, u8 *headIndex, s32 linkCount) {
    s32 allocatedLinkIndex;

    allocatedLinkIndex = FindFreeBattleTaskLinkIndex(links, linkCount);
    links[allocatedLinkIndex].fwd = *headIndex;
    links[allocatedLinkIndex].bwd = BATTLE_TASK_LINK_INVALID_INDEX;
    links[allocatedLinkIndex].unk2 = 0;

    if (*headIndex != BATTLE_TASK_LINK_INVALID_INDEX) {
        links[*headIndex].bwd = allocatedLinkIndex;
    }

    *headIndex = allocatedLinkIndex;
    return allocatedLinkIndex;
}

/**
 * @brief Remove a task entry and relink neighbors.
 *
 * Given slot index a0, updates forward/backward links of adjacent
 * entries. Clears the removed entry. If the removed entry's forward
 * link is not 0xFF, updates that entry's backward link. Stores
 * new head if needed.
 * @param a0 Slot index to remove (masked to u8).
 * @param a1 Pointer to task entry array.
 * @param a2 Pointer to head index storage.
 */
void ReleaseBattleTaskLink(u8 slotIndex, TaskLink *links, u8 *headIndex) {
    if (links[slotIndex].fwd != BATTLE_TASK_LINK_INVALID_INDEX) {
        links[links[slotIndex].fwd].bwd = links[slotIndex].bwd;
    }

    if (links[slotIndex].bwd != BATTLE_TASK_LINK_INVALID_INDEX) {
        links[links[slotIndex].bwd].fwd = links[slotIndex].fwd;
    } else {
        *headIndex = links[slotIndex].fwd;
    }

    links[slotIndex].unk2 = 0;
    links[slotIndex].bwd = 0;
    links[slotIndex].fwd = 0;
}

/* The task link allocator requires a free entry. */
static u8 FindFreeBattleTaskLinkIndex(TaskLink *links, s32 linkCount) {
    s32 linkIndex;

    for (linkIndex = 0; linkIndex < linkCount; linkIndex++) {
        if (links[linkIndex].fwd == 0 && links[linkIndex].bwd == 0) {
            return linkIndex;
        }
    }
}

s32 AllocateBattleLogicTask(BattleLogicTaskCallback callback) {
    s32 taskSlotIndex;

    taskSlotIndex = AllocateBattleTaskLink(g_battleSystem.taskLinks, &g_battleSystem.taskHead, BATTLE_LOGIC_TASK_CAPACITY);
    g_battleSystem.taskData[taskSlotIndex].callback = callback;
    return (s16)taskSlotIndex;
}


void ResetBattleLogicTasks(void) {
    s32 taskSlotIndex;

    ResetBattleTaskLinks(g_battleSystem.taskLinks, &g_battleSystem.taskHead, BATTLE_LOGIC_TASK_CAPACITY);
    for (taskSlotIndex = 0; taskSlotIndex < BATTLE_LOGIC_TASK_CAPACITY; taskSlotIndex++) {
        g_battleSystem.taskData[taskSlotIndex].done = 0;
    }
}

void RunBattleLogicTasks(void) {
    s32 taskSlotIndex;

    for (taskSlotIndex = 0; taskSlotIndex < BATTLE_LOGIC_TASK_CAPACITY; taskSlotIndex++) {
        if (g_battleSystem.taskLinks[taskSlotIndex].fwd == BATTLE_TASK_LINK_INVALID_INDEX) {
            goto found;
        }
    }
    return;

    do {
        taskSlotIndex = g_battleSystem.taskLinks[taskSlotIndex].bwd;

        found:
        (g_battleSystem.taskData[taskSlotIndex].callback)(taskSlotIndex);
        if (g_battleSystem.taskLinks[taskSlotIndex].bwd == BATTLE_TASK_LINK_INVALID_INDEX) {
            return;
        }
    } while (g_battleSystem.taskHead != BATTLE_TASK_LINK_INVALID_INDEX);
}

void ReleaseCompletedBattleLogicTasks(void) {
    s32 taskSlotIndex;

    for (taskSlotIndex = 0; taskSlotIndex < BATTLE_LOGIC_TASK_CAPACITY; taskSlotIndex++) {
        if (g_battleSystem.taskData[taskSlotIndex].done == 1) {
            g_battleSystem.taskData[taskSlotIndex].done = 0;
            ReleaseBattleTaskLink(taskSlotIndex, g_battleSystem.taskLinks, &g_battleSystem.taskHead);
        }
    }
}

void GetBattleResourceDiscLocation(s32 resourceIndex, u32 *sector, u32 *fileSize) {
    const u32 *sizeField;

    *sector = g_battleFileDescs[resourceIndex].sector;
    sizeField = &g_battleFileDescs[resourceIndex].size;
    *fileSize = *sizeField;
}

void StartBattleResourceRead(s32 resourceIndex, u8 *destination, s32 compressed, BattleResourceReadCallback completion) {
    s32 sector = g_battleFileDescs[resourceIndex].sector;
    const u32 *sizeField = &g_battleFileDescs[resourceIndex].size;
    u32 fileSize = *sizeField;

    if (compressed == BATTLE_CD_READ_UNCOMPRESSED) {
        LoadDataFromDisc(sector, fileSize, destination, CompleteBattleResourceRead);
    } else {
        LoadCompressedDataFromDisc(sector, fileSize, destination, CompleteBattleResourceRead);
    }

    g_battleSystem.resourceReadCallback = completion;
    g_battleSystem.resourceFileSize = fileSize;
}

void CompleteBattleResourceRead(void) {
    if (g_battleSystem.resourceReadCallback != NULL) {
        g_battleSystem.resourceReadCallback(g_battleSystem.resourceFileSize);
    }
}

void UpdateBattleLoopCdRead(void) {
    UpdateCdRead();
}

void UpdateBattleCdRead(void) {
    UpdateCdRead();
}

void ReadBattleFormationRecord(u16 encounterId, BattleFormationRecord *formation) {
    s32 recordOffset;
    u8 *sectorBuffer = (u8 *)BATTLE_FORMATION_SECTOR_BUFFER;

    recordOffset = encounterId * (s32)sizeof(*formation);
    cdReadSync(g_battleFormationFileDesc.sector + (recordOffset / BATTLE_FORMATION_SECTOR_BYTES),
               BATTLE_FORMATION_SECTOR_BYTES, sectorBuffer, NULL);
    memcopy(&sectorBuffer[recordOffset & (BATTLE_FORMATION_SECTOR_BYTES - 1)],
            (u8 *)formation, sizeof(*formation));
}

s32 RollBattleScaledChance(s32 chance, s32 chanceScale) {
    u32 threshold = (chance * BATTLE_RANDOM_BYTE_MAX) / chanceScale;
    u32 randomValue = NextBattleRandomByte();

    if (threshold != 0 && threshold >= randomValue) {
        return 1;
    }
    return 0;
}

s32 RollBattleChance(s32 chance, s32 chanceScale) {
    return RollBattleScaledChance(chance, chanceScale);
}

/** Draw from 1 through maximum, inclusive. */
s32 GetBattleRandomInclusive(s32 maximum) {
    return NextBattleRandomByte() % maximum + 1;
}

s32 ClampBattleTargetHpAmount(s32 hpAmount, s32 targetSlotIndex) {
    s32 maximumAmount;

    if (g_battleCommandBuffer.commandId == BATTLE_COMMAND_TYPE_SHOT_FIRE &&
        g_battleSystem.entities[targetSlotIndex].currentHp == 0) {
        return 0;
    }

    maximumAmount = (g_battleSystem.attackFlags & BATTLE_ATTACK_FLAG_BREAK_DAMAGE_LIMIT)
        ? BATTLE_EXTENDED_DAMAGE_CAP : BATTLE_DAMAGE_CAP;
    if (hpAmount > maximumAmount) {
        return maximumAmount;
    }

    if (hpAmount < 0) {
        return 0;
    }

    return hpAmount;
}

void AdjustInnateBattleEnemyStatusMasks(s32 entitySlotIndex, u16* statusMask, s32* battleFlagsMask, s32 keepInnateFlags) {
    BattleEntityData* enemyData;

    if (entitySlotIndex < BATTLE_PARTY_SLOT_COUNT) {
        return;
    }

    enemyData = *g_battleSystem.entities[entitySlotIndex].entityData;

    if (*statusMask & STATUS_ZOMBIE) {
        if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_ZOMBIE) {
            if (keepInnateFlags == 0) {
                *statusMask &= ~STATUS_ZOMBIE;
            } else {
                *statusMask |= STATUS_ZOMBIE;
            }
        }
    }

    if (*battleFlagsMask & BATTLE_STATUS_FLOAT) {
        if (enemyData->traitsAndStartingStatusFlags & BATTLE_ENEMY_INNATE_FLYING) {
            if (keepInnateFlags == 0) {
                *battleFlagsMask &= ~BATTLE_STATUS_FLOAT;
            } else {
                *battleFlagsMask |= BATTLE_STATUS_FLOAT;
            }
        }
    }
}

void RemoveBattleEntityStatuses(s32 entitySlotIndex, s32 persistentStatusRemovalMask, s32 temporaryStatusRemovalMask) {
    s32 temporaryStatusBit;
    s32 statusBitIndex;

    g_battleSystem.entities[entitySlotIndex].status &= ~persistentStatusRemovalMask;

    for (temporaryStatusBit = 1, statusBitIndex = 0; statusBitIndex < BATTLE_TIMED_STATUS_COUNT; statusBitIndex++, temporaryStatusBit <<= 1) {
        if (temporaryStatusRemovalMask & temporaryStatusBit) {
            if (IsBattleEntityStatusTimerInactive(entitySlotIndex, temporaryStatusBit)) {
                temporaryStatusRemovalMask &= ~temporaryStatusBit;
            }
        }
    }

    g_battleSystem.entities[entitySlotIndex].flags &= ~temporaryStatusRemovalMask;

    for (temporaryStatusBit = 1, statusBitIndex = 0; statusBitIndex < BATTLE_TIMED_STATUS_COUNT; statusBitIndex++, temporaryStatusBit <<= 1) {
        if (temporaryStatusRemovalMask & temporaryStatusBit) {
            StopBattleEntityStatusTimer(entitySlotIndex, temporaryStatusBit);
        }
    }

    AdjustInnateBattleEnemyStatusMasks(entitySlotIndex, &g_battleSystem.entities[entitySlotIndex].status, &g_battleSystem.entities[entitySlotIndex].flags, 1);
}

u16 ResolveBattleDuelFinisherTargetMask(s32 moveId, u16 selectedTargetMask) {
    u16 moveTargetMask;

    moveTargetMask = SelectBattleTargetMaskFromPartyPerspective(g_kernel.duel[moveId].targetInfo) |
        BuildBattleActionTargetModifierFlags(g_kernel.duel[moveId].targetInfo);

    return (moveTargetMask & BATTLE_TARGET_FLAG_GROUP) ? moveTargetMask : selectedTargetMask;
}
