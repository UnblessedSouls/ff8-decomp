/**
 * @file sprite.c
 * @brief One sprite through the battle sprite packet.
 */
#include "common.h"
#include "effect.h"
#include "effect/lib/common.h"
#include "effect/lib/sprite.h"

/** @brief Build this effect's primitive and link it into the battle display list. */
void effectDrawSprite(EffectEntity *entity) {
    s16 count;
    BattleSpritePrim *prim;

    if (entity->flags & EFFECT_FLAG_DONE) {
        return;
    }
    prim = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    SetupBattleEffectSpriteTransform(&entity->pos, ONE, entity->unk054);
    prim->anim = entity->unk04C;
    count = entity->unk050;
    prim->flags = 0;
    prim->frame = count;
    g_effectPrimCursor = RenderBattleSpriteAnimationFrame(prim, GetBattleGraphics()->ot, 2, g_effectPrimCursor);
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));
}
