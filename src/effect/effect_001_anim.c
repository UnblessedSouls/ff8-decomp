/**
 * @file effect_001_anim.c
 * @brief Cure: draw an animation frame at the entity.
 */
#include "common.h"
#include "effect.h"
#include "effect/lib/common.h"
#include "effect/effect_001_anim.h"

/** @brief Draw @p anim at the entity's position in @p colour and link it into the OT. */
void func_801A172C(EffectEntity *entity, BattleSpriteAnim *anim,
                   CVECTOR *colour) {
    MATRIX m;
    void **head;
    BattleSpritePrim *prim;

    if (entity->flags & EFFECT_FLAG_DONE) {
        return;
    }
    effectMatrixIdentity(&m);
    effectMatrixRotX(&m, 0x400);
    m.t[0] = entity->pos.vx;
    m.t[1] = 0;
    m.t[2] = entity->pos.vz;
    CompMatrix(&g_battleCameraMatrix, &m, &m);
    SetRotMatrix(&m);
    SetTransMatrix(&m);
    prim = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    head = &g_effectPrimCursor;
    prim->anim = anim;
    prim->frame = 0;
    prim->flags = BATTLE_SPRITE_FLAG_COLOUR;
    prim->colour.channels = *colour;
    *head = RenderBattleSpriteAnimationFrame(prim, GetBattleGraphics()->ot, 2, *head);
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));
}
