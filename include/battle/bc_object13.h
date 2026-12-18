#ifndef BATTLE_BC_OBJECT13_H
#define BATTLE_BC_OBJECT13_H

#include "common.h"
#include "sound.h"
#include "psxsdk/libgte.h"

enum {
    BATTLE_SFX_NO_KEY_ON_MASK = 0,
    BATTLE_SFX_CENTER_PAN = 0x80
};

struct BattleEffectSlot;

u8 *StartBattleFootstepEffectScript(struct BattleEffectSlot *slot, s32 footstepFlags, s32 modelPointId, u8 *footstepScript);

typedef s32 (*BattleScriptOpcodeCallback)(s32 opcode, u8 **scriptCursor);
typedef s32 (*BattleScriptReadCallback)(s16 variableId);
typedef void (*BattleScriptWriteCallback)(s16 variableId, s32 value);

void RequestBattleAnimationScript(struct BattleEffectSlot *slot, s32 scriptId);
void UpdateBattleCameraScript(void);
void ClearBattleCameraScriptCursor(void);
void RequestBattleCameraRestore(void);
u8 *RunBattleScript(u8 *scriptCursor, BattleScriptOpcodeCallback processOpcode,
                    BattleScriptReadCallback readVariable, BattleScriptWriteCallback writeVariable);
void QueueBattleSharedSoundEffectAtPosition(s32 soundEffectId, s32 keyOnMask, SVECTOR *worldPosition);
void QueueBattleBankSoundEffectAtPosition(u8 *soundData, s32 keyOnMask, SVECTOR *worldPosition);
void QueueBattleEntitySoundEffectAtPosition(struct BattleEffectSlot *slot, s32 soundEffectId,
                                           s32 keyOnMask, SVECTOR *worldPosition);

extern s32 g_battleSoundActiveMaskAndFlags;
#define BATTLE_SOUND_REVERB_ACTIVE_FLAG 0x80000000

extern u8 g_battleSampleBankSlot;
s32 GetBattleSoundActiveMaskAndFlags(void);
void InitializeBattleSoundQueue(void);
void StartBattleCommonSampleBankUpload(SndBankDesc *sampleBank, u8 *uploadComplete);
void ProcessBattleSoundCommandQueue(void);
void QueueBattleEntitySoundEffect(struct BattleEffectSlot *slot, s32 soundEffectId, s32 keyOnMask, s32 pan);
void QueueBattleSharedSoundEffect(s32 soundEffectId, s32 keyOnMask, s32 pan);
s32 CalculateBattlePositionalSoundPan(SVECTOR *worldPosition);
/**
 * @file
 * @brief Battle sound sequences.
 */

/** @brief Publish the two tables inside @p base for the sequencer to read. */
void BindBattleCameraScriptData(u8 *scriptData);

void QueueBattleBankSoundEffect(u8 *soundData, s32 keyOnMask, s32 pan);
void QueueBattleSoundStream(s32 streamBankAddress, s32 pan, s32 streamReverb, s32 streamVolume);
void QueueBattleSoundStreamAtPosition(s32 streamBankAddress, SVECTOR *worldPosition, s32 streamReverb, s32 streamVolume);
void QueueBattlePreloadedSoundStream(s32 pan, s32 streamReverb, s32 streamVolume);
void QueueBattlePreloadedSoundStreamAtPosition(SVECTOR *worldPosition, s32 streamReverb, s32 streamVolume);
void StartBattleSampleBankUpload(u8 *sampleBank, u8 *uploadComplete);

s32 TryStartBattleAnimationScript(struct BattleEffectSlot *slot, s32 scriptId);

s32 ReadBattleScriptSignedHalfword(u8 *script);
void StartBattleModelPartFadeOut(struct BattleEffectSlot *slot, s32 modelPartId);
void StartBattleModelPartDetachment(struct BattleEffectSlot *slot, u8 modelPartId, SVECTOR *initialVelocity, s32 rotationStepX);
void StartBattleTargetAlignmentToModelPoint(struct BattleEffectSlot *actor, struct BattleEffectSlot *target,
    s32 firstModelPointId, s32 modelPointFactor, s32 durationFrames);
void StartBattleTargetAlignmentToModelPointMidpoint(struct BattleEffectSlot *actor, struct BattleEffectSlot *target,
    s32 firstModelPointId, s32 secondModelPointId, s32 modelPointFactor, s32 durationFrames);
/* Camera opcodes 0x96 and 0x9E supply a positive duration for interpolation. */
void StartBattleVerticalCameraShake(s32 startAmplitude, s32 endAmplitude, s32 durationFrames);
void StartBattleEntityApproachXZ(struct BattleEffectSlot *actor, struct BattleEffectSlot *target, s32 durationFrames);

#endif /* BATTLE_BC_OBJECT13_H */
