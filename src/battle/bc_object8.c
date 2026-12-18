#include "common.h"
#include "battle.h"
#include "game.h"
#include "battle/bc_object8.h"

/**
 * @file bc_object8.c
 * @brief Composes encoded battle message text.
 *
 * Converts digits to text codes and copies or joins strings with optional separators.
 */

u8 EncodeBattleMessageDigit(s32 digit) {
    switch (digit) {
        case 0:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[1];

        case 1:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[2];

        case 2:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[3];

        case 3:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[4];

        case 4:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[5];

        case 5:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[6];

        case 6:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[7];

        case 7:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[8];

        case 8:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[9];

        case 9:
            return getMenuString(BATTLE_MENU_TEXT_SEPARATOR_AND_DIGITS)[10];
    }
}


/**
 * @brief Copy a null-terminated battle string.
 *
 * @param destination Destination buffer.
 * @param source Source string.
 */
void CopyBattleText(u8 *destination, const u8 *source) {
    u8 textByte;
    do {
        textByte = *source++;
        *destination++ = textByte;
    } while (textByte != 0);
}

s32 CopyBattleTextWithSeparator(u8 *destination, const u8 *source, s32 writtenLength, u8 separator) {
    while ((*destination++ = *source++) != 0) {
        writtenLength++;
    }

    if (separator == BATTLE_TEXT_NO_SEPARATOR) {
        return writtenLength;
    }

    *--destination = separator;
    return writtenLength + 1;
}

u8 *ComposeBattleMessageText(const u8 *firstPart, u8 separator, const u8 *secondPart) {
    u8 *textBuffer = g_battleMessageComposeBuffer;
    s32 firstPartLength = CopyBattleTextWithSeparator(textBuffer, firstPart, 0, separator);
    CopyBattleTextWithSeparator(&textBuffer[firstPartLength], secondPart, firstPartLength, 0);
    return textBuffer;
}