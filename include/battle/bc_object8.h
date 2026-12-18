#ifndef BC_OBJECT8_H
#define BC_OBJECT8_H

u8 EncodeBattleMessageDigit(s32 digit);

void CopyBattleText(u8 *destination, const u8 *source);

s32 CopyBattleTextWithSeparator(u8 *destination, const u8 *source, s32 writtenLength, u8 separator);

#endif /* BC_OBJECT8_H */
