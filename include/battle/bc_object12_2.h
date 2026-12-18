#ifndef BATTLE_BC_OBJECT12_2_H
#define BATTLE_BC_OBJECT12_2_H

#include "common.h"

struct BattleEffectSlot;

void StartBattleAnimationScript(struct BattleEffectSlot *slot, s32 scriptId);
u8 *ProcessBattleAnimationScriptSound(u8 *script, s32 soundMode);
s32 ReadBattleAnimationScriptVariable(s16 variableId);
void WriteBattleAnimationScriptVariable(s16 variableId, s32 value);
s32 ProcessBattleAnimationScriptOpcode(s32 opcode, u8 **scriptCursor);
void UpdateBattleEntityAnimationScripts(struct BattleEffectSlot *slot);

#endif /* BATTLE_BC_OBJECT12_2_H */
