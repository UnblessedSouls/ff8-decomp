#include "common.h"
#include "btl_anim.h"
#include "ui/icon.h"
#include "ui/dialog.h"
#include "ui/text.h"
#include "ui/font.h"
#include "ui/window.h"
#include "battle/bc_object9.h"
#include "battle.h"
#include "battle/bc_object1.h"
#include "battle/bc_object3.h"
#include "effect.h"
#include "battle/bc_object16.h"
#include "battle/bc_object15.h"
#include "battle/bc_object17.h"
#include "battle/bc_object18.h"
#include "psxsdk/libgte.h"
#include "psxsdk/inline_c.h"
#include "effect/lib/emit_mode.h"
#include "psxsdk/libc.h"
#include "battle/bc_object8.h"
#include "battle/bc_object14.h"
#include "battle/bc_object13.h"

/**
 * @file
 * @brief Battle effect primitive and particle rendering, with shared HUD drawing helpers.
 */

enum {
    EFFECT_CLIP_X0 = 0x1,
    EFFECT_CLIP_X1 = 0x2,
    EFFECT_CLIP_X2 = 0x4,
    EFFECT_CLIP_X3 = 0x8,

    EFFECT_CLIP_Y0 = 0x10,
    EFFECT_CLIP_Y1 = 0x20,
    EFFECT_CLIP_Y2 = 0x40,
    EFFECT_CLIP_Y3 = 0x80,

    EFFECT_CLIP_TRI_X = EFFECT_CLIP_X0 | EFFECT_CLIP_X1 | EFFECT_CLIP_X2,
    EFFECT_CLIP_TRI_Y = EFFECT_CLIP_Y0 | EFFECT_CLIP_Y1 | EFFECT_CLIP_Y2,

    EFFECT_CLIP_QUAD_X =
        EFFECT_CLIP_X0 | EFFECT_CLIP_X1 | EFFECT_CLIP_X2 | EFFECT_CLIP_X3,

    EFFECT_CLIP_QUAD_Y =
        EFFECT_CLIP_Y0 | EFFECT_CLIP_Y1 | EFFECT_CLIP_Y2 | EFFECT_CLIP_Y3,

    EFFECT_EMIT_CLIP_X = 0x141,
    EFFECT_EMIT_CLIP_Y = 0xD9,

    EFFECT_GTE_FLAG_DEPTH_SATURATION = 1 << 18,
    EFFECT_GTE_FLAG_DIVIDE_OVERFLOW = 1 << 17,
    EFFECT_GTE_PROJECTION_ERROR_MASK = EFFECT_GTE_FLAG_DEPTH_SATURATION | EFFECT_GTE_FLAG_DIVIDE_OVERFLOW,

    EFFECT_FLAT_QUAD_PACKET_LENGTH = 5,
    EFFECT_PACKET_SEMITRANS = 2 << 24
};

enum {
    EFFECT_FLAT_TEXTURED_QUAD_PACKET_LENGTH = 9,
    EFFECT_GOURAUD_TRIANGLE_PACKET_LENGTH = 6,
    EFFECT_GOURAUD_QUAD_PACKET_LENGTH = 8,
    EFFECT_GOURAUD_TEXTURED_TRIANGLE_PACKET_LENGTH = 9,
    EFFECT_GOURAUD_TEXTURED_QUAD_PACKET_LENGTH = 12,
    EFFECT_UV_PAIR_SHIFT = 16
};

enum {
    BATTLE_BURST_SPARK_ANIMATION_INDEX = 5,
    BATTLE_BURST_SPARK_ANIMATION_FRAME_BASE = 9,
    BATTLE_BURST_SPARK_VIEW_OFFSET_SHIFT = 3,
    BATTLE_BURST_SPARK_VERTICAL_ACCELERATION_SHIFT = 4,
    BATTLE_BURST_SPARK_SCALE_DECAY = 0x40,
    BATTLE_BURST_SPARK_EXPIRED_SHIFT = 14,
    BATTLE_SPRITE_PRIM_DEFAULT_FLAGS = 0
};

enum {
    BATTLE_SPARK_ORBIT_CHILD_FIRST_FRAME = 1,
    BATTLE_SPARK_ORBIT_CHILD_FRAME_COUNT = 12,
    BATTLE_SPARK_ORBIT_CHILDREN_PER_FRAME = 3,
    BATTLE_SPARK_ORBIT_CHILD_COUNTDOWN_BASE = 4,
    BATTLE_SPARK_ORBIT_CHILD_COUNTDOWN_RANGE = 3,
    BATTLE_SPARK_ORBIT_CHILD_POSITION_OFFSET = 0x1E,
    BATTLE_SPARK_ORBIT_CHILD_POSITION_RANGE = 60,
    BATTLE_SPARK_ORBIT_CHILD_VELOCITY_SHIFT = 2,
    BATTLE_SPARK_ORBIT_CHILD_SCALE_BASE = 0x840,
    BATTLE_SPARK_ORBIT_CHILD_SCALE_RANGE = 800,
    BATTLE_SPARK_ORBIT_VERTICAL_ACCELERATION_SHIFT = 5,
    BATTLE_SPARK_ORBIT_RADIUS_GROWTH_SHIFT = 6,
    BATTLE_SPARK_ORBIT_ANIM_START_FRAME = 12,
    BATTLE_SPARK_ORBIT_ANIM_FRAME_COUNT = 10,
    BATTLE_SPARK_ORBIT_LAST_FRAME = 18
};

enum {
    BATTLE_GROUND_RING_MESH = 7,
    BATTLE_GROUND_RING_LAST_FRAME = 14,
    BATTLE_GROUND_RING_FADE_STEP = ONE / BATTLE_GROUND_RING_LAST_FRAME,
    BATTLE_GROUND_RING_DAMPING_DIVISOR = 8
};

enum {
    BATTLE_GROWING_CYLINDER_MESH = 1,
    BATTLE_GROWING_CYLINDER_FADE_START = 5,
    BATTLE_GROWING_CYLINDER_LAST_FRAME = 15,
    BATTLE_GROWING_CYLINDER_HEIGHT_ACCELERATION_SHIFT = 5,
    BATTLE_FLARED_CYLINDER_MESH = 2,
    BATTLE_FLARED_CYLINDER_FADE_START = 10,
    BATTLE_FLARED_CYLINDER_LAST_FRAME = 26,
    BATTLE_FLARED_CYLINDER_ROTATION_DECELERATION = 5,
    BATTLE_FLARED_CYLINDER_MIN_ROTATION_STEP = 1,
    BATTLE_FLARED_CYLINDER_RADIAL_DAMPING_DIVISOR = 5,
    BATTLE_FLARED_CYLINDER_HEIGHT_DAMPING_SHIFT = 6,
    BATTLE_CYLINDER_CLUT = getClut(624, 225),
    BATTLE_FLARED_CYLINDER_CLUT = getClut(624, 235)
};

enum {
    BATTLE_CYLINDER_EMITTER_FIRST_SOUND = 5,
    BATTLE_CYLINDER_EMITTER_SECOND_SOUND = 6,
    BATTLE_CYLINDER_EMITTER_BASE_SCALE = 0x2333,
    BATTLE_CYLINDER_EMITTER_SCATTER_SCALE = 0x271C,
    BATTLE_CYLINDER_EMITTER_MAX_SCALE = 0x7FFF,
    BATTLE_CYLINDER_EMITTER_FIXED_SHIFT = 12,
    BATTLE_CYLINDER_EMITTER_ANGLE_RANGE = 0x800,
    BATTLE_CYLINDER_EMITTER_CYLINDER_COUNT = 5,
    BATTLE_CYLINDER_EMITTER_FIRST_SCALE_DIVISOR = 8,
    BATTLE_CYLINDER_EMITTER_SCALE_DIVISOR_STEP = 2,
    BATTLE_CYLINDER_EMITTER_SCALE_INCREMENT_DIVISOR = 5,
    BATTLE_CYLINDER_EMITTER_DELAY_STEP = 3,
    BATTLE_CYLINDER_EMITTER_SIZE_REDUCTION = 8,
    BATTLE_CYLINDER_EMITTER_SCATTER_SCALE_FACTOR = 900,
    BATTLE_CYLINDER_EMITTER_SCATTER_COUNT = 6,
    BATTLE_CYLINDER_EMITTER_SCATTER_DELAY_RANGE = 6,
    BATTLE_CYLINDER_EMITTER_SCATTER_HEIGHT = 0x190,
    BATTLE_CYLINDER_EMITTER_SCATTER_HEIGHT_RANGE = 150,
    BATTLE_CYLINDER_EMITTER_VELOCITY_BASE = 0x28,
    BATTLE_CYLINDER_EMITTER_VELOCITY_RANGE = 40,
    BATTLE_CYLINDER_EMITTER_VELOCITY_INDEX_SHIFT = 2,
    BATTLE_CYLINDER_EMITTER_ANGLE_BASE = 0x190,
    BATTLE_CYLINDER_EMITTER_ANGLE_RANDOM_RANGE = 400,
    BATTLE_CYLINDER_EMITTER_ANGULAR_VELOCITY_BASE = 0x50,
    BATTLE_CYLINDER_EMITTER_ANGULAR_VELOCITY_RANGE = 200,
    BATTLE_CYLINDER_EMITTER_LAST_FRAME = 30
};

enum {
    BATTLE_SPRITE_TRAIL_ANIMATION_INDEX = 4,
    BATTLE_SPRITE_TRAIL_SCALE = 0x560,
    BATTLE_SPRITE_TRAIL_VIEW_OFFSET = -0xAC,
    BATTLE_SPRITE_TRAIL_SEGMENT_COUNT = 3,
    BATTLE_SPRITE_TRAIL_BRIGHTNESS_STEP = 24,
    BATTLE_SPRITE_TRAIL_LAST_FRAME = 30
};

enum {
    BATTLE_TRAIL_RELEASE_FRAME = 22,
    BATTLE_TRAIL_ANGLE_STEP = 120,
    BATTLE_TRAIL_UPWARD_COMPONENT_BASE = 100,
    BATTLE_TRAIL_UPWARD_COMPONENT_RANGE = 300,
    BATTLE_TRAIL_RELEASE_SPEED_BASE = 350,
    BATTLE_TRAIL_RELEASE_SPEED_RANGE = 350,
    BATTLE_TRAIL_DIRECTION_SHIFT = 12,
    BATTLE_TRAIL_ACCELERATION_SHIFT = 3,
    BATTLE_TRAIL_FADE_IN_FRAMES = 8,
    BATTLE_TRAIL_BRIGHTNESS_STEP = 16,
    BATTLE_TRAIL_BRIGHTNESS_MAX = 128,
    BATTLE_TRAIL_MAX_ANIMATION_FRAME = 7,
    BATTLE_TRAIL_ANIMATION_PERIOD = 7
};

enum {
    BATTLE_ROTATING_FLARED_RING_MESH = 4,
    BATTLE_ROTATING_FLARED_RING_RISE_FRAMES = 5,
    BATTLE_ROTATING_FLARED_RING_FADE_START = 8,
    BATTLE_ROTATING_FLARED_RING_LAST_FRAME = 20,
    BATTLE_ROTATING_FLARED_RING_ROTATION_DAMPING_SHIFT = 4,
    BATTLE_ROTATING_FLARED_RING_HEIGHT_DAMPING_SHIFT = 3,
    BATTLE_ROTATING_FLARED_RING_FALL_DIVISOR = 2
};

enum {
    BATTLE_ROTATING_PARTICLE_FIRST_SOUND = 7,
    BATTLE_ROTATING_PARTICLE_SECOND_SOUND = 8,
    BATTLE_ROTATING_PARTICLE_FIRST_FRAME = 1,
    BATTLE_ROTATING_PARTICLE_SPAWN_WINDOW = 20,
    BATTLE_ROTATING_PARTICLE_FRAME_MASK = 3,
    BATTLE_ROTATING_RING_SCALE_FACTOR = 0x1D94,
    BATTLE_ROTATING_TRAIL_RADIUS_FACTOR = 0x52D,
    BATTLE_ROTATING_TRAIL_RADIUS_SHIFT = 11,
    BATTLE_ROTATING_PARTICLE_ANGULAR_SPEED_RANGE = 10,
    BATTLE_ROTATING_PARTICLE_ANGULAR_SPEED_BASE = 0x50,
    BATTLE_ROTATING_TRAIL_COUNT = 5,
    BATTLE_ROTATING_TRAIL_INITIAL_TICK_RANGE = 6,
    BATTLE_ROTATING_PARTICLE_PHASE_STEP = 0x333,
    BATTLE_ROTATING_PARTICLE_PHASE_SHIFT = 11,
    BATTLE_ROTATING_PARTICLE_PHASE_ROUNDING = 0x7FF,
    BATTLE_ROTATING_PARTICLE_HEIGHT_OFFSET = 0x1F4,
    BATTLE_ROTATING_PARTICLE_INITIAL_VERTICAL_SPEED = -0x26,
    BATTLE_ROTATING_PARTICLE_EMITTER_LAST_FRAME = 30
};

enum {
    BATTLE_DELAYED_CYLINDER_MESH = 3,
    BATTLE_DELAYED_CYLINDER_FADE_START = 4,
    BATTLE_DELAYED_CYLINDER_LAST_FRAME = 14,
    BATTLE_DELAYED_CYLINDER_HEIGHT_DAMPING_DIVISOR = 3
};

enum {
    BATTLE_PARTICLE_CLUT_ROW_236 = getClut(624, 236),
    BATTLE_PARTICLE_CLUT_ROW_241 = getClut(624, 241)
};

enum {
    BATTLE_MODEL_POINT_SPARK_CLUT_ROW = 17
};

enum {
    BATTLE_POINT_SPARK_START_SOUND_A = 0x13,
    BATTLE_POINT_SPARK_START_SOUND_B = 0x14,
    BATTLE_POINT_SPARK_EMISSION_FIRST_FRAME = 1,
    BATTLE_POINT_SPARK_EMISSION_FRAME_COUNT = 25,
    BATTLE_POINT_SPARK_EMITTER_LAST_FRAME = 26,
    BATTLE_POINT_SPARK_ANGLE_RANGE = 0x1000,
    BATTLE_POINT_SPARK_SCALE_RANGE = 0x480,
    BATTLE_POINT_SPARK_SCALE_BASE = 0xA00,
    BATTLE_POINT_SPARK_LARGE_SCALE_MULTIPLIER = 2
};

enum {
    BATTLE_UI_RANDOM_MULTIPLIER = 125,
    BATTLE_UI_RANDOM_INCREMENT = 14
};

enum {
    BATTLE_GLYPH_PACKET_LENGTH = 5,
    BATTLE_GLYPH_WIDTH_MASK = 0xF,
    BATTLE_GLYPH_HIGH_WIDTH_NIBBLE_SHIFT = 4,
    BATTLE_GLYPH_Y_COORD_SHIFT = 16,
    BATTLE_GLYPH_X_COORD_MASK = 0xFFFF,
    BATTLE_GLYPH_V_COORD_SHIFT = 8,
    BATTLE_GLYPH_CLUT_ROW_SHIFT = 6,
    BATTLE_GLYPH_TPAGE = 0xE100041F,
    BATTLE_GLYPH_EXTENDED_START = 0x19,
    BATTLE_GLYPH_EXTENDED_END = 0x1C,
    BATTLE_GLYPH_FIRST = 0x20,
    BATTLE_GLYPH_BANK_SIZE = 0xE0,
    BATTLE_GLYPH_BANK_BIAS = 0x1520
};

enum {
    BATTLE_UI_DRAW_AREA_SHRINK = 2,
    BATTLE_DRAW_AREA_MIN_DIMENSION = 2,
    BATTLE_DRAW_AREA_HEIGHT_SHIFT = 16
};

enum { BATTLE_WINDOW_TRANSITION_COMPLETE = 0x1000 };

enum {
    BATTLE_WINDOW_ANIMATION_CURVE_SHIFT = 6,
    BATTLE_WINDOW_ANIMATION_SCALE = 64
};

enum {
    BATTLE_DRAW_AREA_PACKET_LENGTH = 2
};

enum {
    BATTLE_DRAW_AREA_Y_SHIFT = 10,
    BATTLE_UPPER_DRAW_AREA_ROWS_REMOVED = 45,
    BATTLE_UPPER_DRAW_AREA_BOTTOM_OFFSET = -(BATTLE_UPPER_DRAW_AREA_ROWS_REMOVED << BATTLE_DRAW_AREA_Y_SHIFT)
};

enum {
    BATTLE_UI_DRAW_OFFSET_COMMAND = 0xE5000000,
    BATTLE_UI_DRAW_AREA_TOP_LEFT = 0xE3000000,
    BATTLE_UI_DRAW_AREA_BOTTOM_RIGHT = 0xE4000000,
    BATTLE_UI_DRAW_OFFSET_Y_SHIFT = 11,
    BATTLE_UI_DRAW_OFFSET_MASK = (1 << BATTLE_UI_DRAW_OFFSET_Y_SHIFT) - 1,
    BATTLE_UI_DRAW_AREA_MASK = (1 << BATTLE_DRAW_AREA_Y_SHIFT) - 1
};

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    u32 color1;
    u16 x1;
    u16 y1;
    u32 color2;
    u16 x2;
    u16 y2;
} BattleEffectGouraudTrianglePacket;

typedef struct {
    u32 colorCode;
    u16 vertexWordIndex0;
    u16 vertexWordIndex1;
    u16 vertexWordIndex2;
    u16 pad;
    u32 color1;
    u32 color2;
} BattleEffectGouraudTriangleData;

SCRATCH_GP_REGISTER(BattleUiScratch, battleUiScratch);

extern s32 g_battleUiRandomState;
extern DISPENV *g_battlePendingDisplayEnv;
extern volatile u8 g_battleEscapeInputHeld;
extern volatile s32 g_battleEscapeInputHoldUpdateCount;

u8 *EmitBattleEffectFlatTriangles(BattleEffectPrim *, u32 *, s32, u8 *);
u8 *EmitBattleEffectFlatTexturedTriangles(BattleEffectPrim *, u32 *, s32, u8 *);
static u8 *EmitBattleEffectGouraudTriangles(BattleEffectPrim *, u32 *, s32, u8 *);
static u8 *EmitBattleEffectGouraudTexturedTriangles(BattleEffectPrim *, u32 *, s32, u8 *);

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object16", EmitBattleEffectFlatTriangles);

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    u16 x1;
    u16 y1;
    u16 x2;
    u16 y2;
    u16 x3;
    u16 y3;
} BattleEffectFlatQuadPacket;

typedef struct {
    u32 colorCode;
    u16 vertexWordIndex0;
    u16 vertexWordIndex1;
    u16 vertexWordIndex2;
    u16 vertexWordIndex3;
} BattleEffectFlatQuadData;

u8 *EmitBattleEffectFlatQuads(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleEffectFlatQuadData *quadData;
    BattleEffectFlatQuadPacket *quadPacket;
    s32 *streamCursor;
    s32 *quadStreamStart;
    u32 *vertexWords;
    u32 quadColorCode;
    s32 quadCount;
    s32 rejectMask;
    s32 quadIndex;

    quadIndex = 0;
    quadPacket = (BattleEffectFlatQuadPacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    quadCount = streamCursor[0];
    quadStreamStart = &streamCursor[1];
    primitive->primitiveCursor = quadStreamStart;
    quadData = (BattleEffectFlatQuadData *)quadStreamStart;

    while (quadIndex < quadCount) {
        gte_ldv3(
            &vertexWords[quadData->vertexWordIndex0],
            &vertexWords[quadData->vertexWordIndex1],
            &vertexWords[quadData->vertexWordIndex2]
        );

        gte_rtpt();

        setlen(quadPacket, EFFECT_FLAT_QUAD_PACKET_LENGTH);

        quadColorCode = quadData->colorCode;
        quadPacket->colorCode = quadColorCode;

        if (primitive->flags & EFFECT_EMIT_SEMITRANS) {
            quadPacket->colorCode = quadColorCode | EFFECT_PACKET_SEMITRANS;
        }

        if (primitive->flags & EFFECT_EMIT_OPAQUE) {
            quadPacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
        }

        gte_stflg(&primitive->gteFlags);

        if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
            gte_nclip();
            rejectMask = 0;
            gte_stopz(&primitive->nclipResult);

            if (primitive->nclipResult >= 0 ||
                (primitive->flags & EFFECT_EMIT_TWO_SIDED)) {
                gte_stsxy3(
                    &quadPacket->x0,
                    &quadPacket->x1,
                    &quadPacket->x2
                );

                gte_ldv0(&vertexWords[quadData->vertexWordIndex3]);
                gte_rtps();

                if (quadPacket->x0 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask = EFFECT_CLIP_X0;
                }

                if (quadPacket->x1 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X1;
                }

                if (quadPacket->x2 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X2;
                }

                if (quadPacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y0;
                }

                if (quadPacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y1;
                }

                if (quadPacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y2;
                }

                gte_stsxy(&quadPacket->x3);
                gte_avsz4();

                if (quadPacket->x3 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X3;
                }

                if (quadPacket->y3 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y3;
                }

                if ((rejectMask & EFFECT_CLIP_QUAD_X) != EFFECT_CLIP_QUAD_X &&
                    (rejectMask & EFFECT_CLIP_QUAD_Y) != EFFECT_CLIP_QUAD_Y) {
                    gte_stotz(&primitive->orderingTableDepth);

                    if (primitive->flags & EFFECT_EMIT_DEPTH_CUE) {
                        gte_ldrgb(&quadPacket->colorCode);
                        gte_lddp(primitive->depthCue);
                        gte_dpcs();
                        gte_strgb(&quadPacket->colorCode);
                    }

                    addPrim(&orderingTable[primitive->orderingTableDepth >> depthShift], quadPacket);
                    quadPacket++;
                }
            }
        }

        quadIndex++;
        quadData++;
    }

    primitive->primitiveCursor = (s32 *)quadData;

    return (u8 *)quadPacket;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object16", EmitBattleEffectFlatTexturedTriangles);

typedef union {
    u32 word;
    struct {
        u16 uv;
        u16 clutOrTexturePage;
    } halves;
} BattleEffectUvWord;

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    BattleEffectUvWord uv0;
    u32 color1;
    u16 x1;
    u16 y1;
    BattleEffectUvWord uv1;
    u32 color2;
    u16 x2;
    u16 y2;
    BattleEffectUvWord uv2;
} BattleEffectGouraudTexturedTrianglePacket;

typedef struct {
    u32 colorCode;
    u16 vertexIndex0;
    u16 vertexIndex1;
    u32 vertexIndex2AndUv;
    u32 uv0;
    u32 uv1;
    u32 color1;
    u32 color2;
} BattleEffectGouraudTexturedTriangleData;

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    BattleEffectUvWord uv0;
    u16 x1;
    u16 y1;
    BattleEffectUvWord uv1;
    u16 x2;
    u16 y2;
    BattleEffectUvWord uv2;
    u16 x3;
    u16 y3;
    BattleEffectUvWord uv3;
} BattleEffectFlatTexturedQuadPacket;

typedef struct {
    u32 colorCode;
    u16 vertexWordIndex0;
    u16 vertexWordIndex1;
    u16 vertexWordIndex2;
    u16 vertexWordIndex3;
    u32 uv0;
    u32 uv1;
    u32 uv23;
} BattleEffectFlatTexturedQuadData;

u8 *EmitBattleEffectFlatTexturedQuads(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleEffectFlatTexturedQuadData *quadData;
    BattleEffectFlatTexturedQuadPacket *quadPacket;
    s32 *streamCursor;
    s32 *quadStreamStart;
    u32 *vertexWords;
    u32 quadColorCode;
    u32 packedUv23;
    s32 quadCount;
    s32 rejectMask;
    s32 quadIndex;

    quadIndex = 0;
    quadPacket = (BattleEffectFlatTexturedQuadPacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    quadCount = streamCursor[0];
    quadStreamStart = &streamCursor[1];
    primitive->primitiveCursor = quadStreamStart;
    quadData = (BattleEffectFlatTexturedQuadData *)quadStreamStart;

    while (quadIndex < quadCount) {
        gte_ldv3(
            &vertexWords[quadData->vertexWordIndex0],
            &vertexWords[quadData->vertexWordIndex1],
            &vertexWords[quadData->vertexWordIndex2]
        );
        gte_rtpt();
        setlen(quadPacket, EFFECT_FLAT_TEXTURED_QUAD_PACKET_LENGTH);
        quadColorCode = quadData->colorCode;
        quadPacket->colorCode = quadColorCode;
        if (primitive->flags & EFFECT_EMIT_SEMITRANS) {
            quadPacket->colorCode = quadColorCode | EFFECT_PACKET_SEMITRANS;
        }
        if (primitive->flags & EFFECT_EMIT_OPAQUE) {
            quadPacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
        }
        quadPacket->uv0.word = quadData->uv0 + primitive->textureUvOffset;
        quadPacket->uv1.word = quadData->uv1 + primitive->textureUvOffset;
        packedUv23 = quadData->uv23 +
            (primitive->textureUvOffset + (primitive->textureUvOffset << EFFECT_UV_PAIR_SHIFT));
        quadPacket->uv2.word = packedUv23;
        quadPacket->uv3.word = packedUv23 >> EFFECT_UV_PAIR_SHIFT;
        gte_stflg(&primitive->gteFlags);
        if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
            gte_nclip();
            if (primitive->flags & EFFECT_EMIT_TPAGE_ADD) {
                quadPacket->uv1.halves.clutOrTexturePage = quadPacket->uv1.halves.clutOrTexturePage + primitive->texturePage;
            } else if (primitive->flags & EFFECT_EMIT_TPAGE_SET) {
                quadPacket->uv1.halves.clutOrTexturePage = primitive->texturePage;
            }
            if (primitive->flags & EFFECT_EMIT_CLUT_ADD) {
                quadPacket->uv0.halves.clutOrTexturePage = quadPacket->uv0.halves.clutOrTexturePage + (u16)primitive->clutOverride;
            } else if (primitive->flags & EFFECT_EMIT_CLUT_SET) {
                quadPacket->uv0.halves.clutOrTexturePage = primitive->clutOverride;
            }
            rejectMask = 0;
            gte_stopz(&primitive->nclipResult);
            if (primitive->nclipResult >= 0 || (primitive->flags & EFFECT_EMIT_TWO_SIDED)) {
                gte_stsxy3(&quadPacket->x0, &quadPacket->x1, &quadPacket->x2);
                gte_ldv0(&vertexWords[quadData->vertexWordIndex3]);
                gte_rtps();
                if (quadPacket->x0 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask = EFFECT_CLIP_X0;
                }
                if (quadPacket->x1 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X1;
                }
                if (quadPacket->x2 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X2;
                }
                if (quadPacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y0;
                }
                if (quadPacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y1;
                }
                if (quadPacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y2;
                }
                gte_stsxy(&quadPacket->x3);
                gte_avsz4();
                if (quadPacket->x3 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X3;
                }
                if (quadPacket->y3 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y3;
                }
                if ((rejectMask & EFFECT_CLIP_QUAD_X) != EFFECT_CLIP_QUAD_X &&
                    (rejectMask & EFFECT_CLIP_QUAD_Y) != EFFECT_CLIP_QUAD_Y) {
                    gte_stotz(&primitive->orderingTableDepth);
                    if (primitive->flags & EFFECT_EMIT_DEPTH_CUE) {
                        gte_ldrgb(&quadPacket->colorCode);
                        gte_lddp(primitive->depthCue);
                        gte_dpcs();
                        gte_strgb(&quadPacket->colorCode);
                    }
                    addPrim(&orderingTable[primitive->orderingTableDepth >> depthShift], quadPacket);
                    quadPacket++;
                }
            }
        }
        quadIndex++;

        quadData++;
    }

    primitive->primitiveCursor = (s32 *)quadData;

    return (u8 *)quadPacket;
}

static u8 *EmitBattleEffectGouraudTriangles(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleEffectGouraudTriangleData *triangleData;
    BattleEffectGouraudTrianglePacket *trianglePacket;
    s32 *streamCursor;
    s32 *triangleStreamStart;
    u32 *vertexWords;
    u32 triangleColorCode;
    s32 triangleCount;
    s32 rejectMask;
    s32 triangleIndex;

    triangleIndex = 0;
    trianglePacket = (BattleEffectGouraudTrianglePacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    triangleCount = streamCursor[0];
    triangleStreamStart = &streamCursor[1];
    primitive->primitiveCursor = triangleStreamStart;
    triangleData = (BattleEffectGouraudTriangleData *)triangleStreamStart;

    if (triangleCount > 0) {
        do {
            gte_ldv3(
                &vertexWords[triangleData->vertexWordIndex0],
                &vertexWords[triangleData->vertexWordIndex1],
                &vertexWords[triangleData->vertexWordIndex2]
            );

            gte_rtpt();
            setlen(trianglePacket, EFFECT_GOURAUD_TRIANGLE_PACKET_LENGTH);
            triangleColorCode = triangleData->colorCode;
            trianglePacket->colorCode = triangleColorCode;
            if (primitive->flags & EFFECT_EMIT_G_SEMITRANS) {
                trianglePacket->colorCode = triangleColorCode | EFFECT_PACKET_SEMITRANS;
            }
            if (primitive->flags & EFFECT_EMIT_G_OPAQUE) {
                trianglePacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
            }
            gte_stflg(&primitive->gteFlags);
            if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
                gte_nclip();
                rejectMask = 0;
                gte_stopz(&primitive->nclipResult);
                if (primitive->nclipResult >= 0 || (primitive->flags & EFFECT_EMIT_G_TWO_SIDED)) {
                    gte_stsxy3(&trianglePacket->x0, &trianglePacket->x1, &trianglePacket->x2);
                    gte_avsz3();
                    if (trianglePacket->x0 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask = EFFECT_CLIP_X0;
                    }
                    if (trianglePacket->x1 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask |= EFFECT_CLIP_X1;
                    }
                    if (trianglePacket->x2 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask |= EFFECT_CLIP_X2;
                    }
                    if (trianglePacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y0;
                    }
                    if (trianglePacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y1;
                    }
                    if (trianglePacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y2;
                    }
                    if ((rejectMask & EFFECT_CLIP_TRI_X) != EFFECT_CLIP_TRI_X &&
                        (rejectMask & EFFECT_CLIP_TRI_Y) != EFFECT_CLIP_TRI_Y) {
                        gte_stotz(&primitive->orderingTableDepth);
                        if (primitive->flags & EFFECT_EMIT_G_DEPTH_CUE) {
                            gte_ldrgb3(
                                &triangleData->color1,
                                &triangleData->color2,
                                &trianglePacket->colorCode
                            );
                            gte_lddp(primitive->depthCue);
                            gte_dpct();
                            gte_strgb3(&trianglePacket->color1, &trianglePacket->color2, &trianglePacket->colorCode);
                        } else {
                            trianglePacket->color1 = triangleData->color1;
                            trianglePacket->color2 = triangleData->color2;
                        }
                        setaddr(trianglePacket, orderingTable[primitive->orderingTableDepth >> depthShift]);
                        setaddr(&orderingTable[primitive->orderingTableDepth >> depthShift], trianglePacket);
                        trianglePacket++;
                    }
                }
            }
            triangleIndex++;
            triangleData++;
        } while (triangleIndex < triangleCount);
    }

    primitive->primitiveCursor = (s32 *)triangleData;

    return (u8 *)trianglePacket;
}

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    u32 color1;
    u16 x1;
    u16 y1;
    u32 color2;
    u16 x2;
    u16 y2;
    u32 color3;
    u16 x3;
    u16 y3;
} BattleEffectGouraudQuadPacket;


typedef struct {
    u32 colorCode;
    u16 vertexWordIndex0;
    u16 vertexWordIndex1;
    u16 vertexWordIndex2;
    u16 vertexWordIndex3;
    u32 color1;
    u32 color2;
    u32 color3;
} BattleEffectGouraudQuadData;

u8 *EmitBattleEffectGouraudQuads(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleEffectGouraudQuadData *quadData;
    BattleEffectGouraudQuadPacket *quadPacket;
    s32 *streamCursor;
    s32 *quadStreamStart;
    u32 *vertexWords;
    u32 quadColorCode;
    s32 quadCount;
    s32 rejectMask;
    s32 quadIndex;

    quadIndex = 0;
    quadPacket = (BattleEffectGouraudQuadPacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    quadCount = streamCursor[0];
    quadStreamStart = &streamCursor[1];
    primitive->primitiveCursor = quadStreamStart;
    quadData = (BattleEffectGouraudQuadData *)quadStreamStart;

    while (quadIndex < quadCount) {
        gte_ldv3(
            &vertexWords[quadData->vertexWordIndex0],
            &vertexWords[quadData->vertexWordIndex1],
            &vertexWords[quadData->vertexWordIndex2]
        );

        gte_rtpt();
        setlen(quadPacket, EFFECT_GOURAUD_QUAD_PACKET_LENGTH);
        quadColorCode = quadData->colorCode;
        quadPacket->colorCode = quadColorCode;
        if (primitive->flags & EFFECT_EMIT_G_SEMITRANS) {
            quadPacket->colorCode = quadColorCode | EFFECT_PACKET_SEMITRANS;
        }
        if (primitive->flags & EFFECT_EMIT_G_OPAQUE) {
            quadPacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
        }
        gte_stflg(&primitive->gteFlags);
        if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
            gte_nclip();
            rejectMask = 0;
            gte_stopz(&primitive->nclipResult);
            if (primitive->nclipResult >= 0 || (primitive->flags & EFFECT_EMIT_G_TWO_SIDED)) {
                gte_stsxy3(&quadPacket->x0, &quadPacket->x1, &quadPacket->x2);
                gte_ldv0(&vertexWords[quadData->vertexWordIndex3]);
                gte_rtps();
                if (quadPacket->x0 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask = EFFECT_CLIP_X0;
                }
                if (quadPacket->x1 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X1;
                }
                if (quadPacket->x2 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X2;
                }
                if (quadPacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y0;
                }
                if (quadPacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y1;
                }
                if (quadPacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y2;
                }
                gte_stsxy(&quadPacket->x3);
                gte_avsz4();
                if (quadPacket->x3 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X3;
                }
                if (quadPacket->y3 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y3;
                }
                if ((rejectMask & EFFECT_CLIP_QUAD_X) != EFFECT_CLIP_QUAD_X &&
                    (rejectMask & EFFECT_CLIP_QUAD_Y) != EFFECT_CLIP_QUAD_Y) {
                    gte_stotz(&primitive->orderingTableDepth);
                    if (primitive->flags & EFFECT_EMIT_G_DEPTH_CUE) {
                        gte_ldrgb3(
                            &quadData->color1,
                            &quadData->color2,
                            &quadData->color3
                        );
                        gte_lddp(primitive->depthCue);
                        gte_dpct();
                        gte_strgb3(&quadPacket->color1, &quadPacket->color2, &quadPacket->color3);
                        gte_ldrgb(&quadPacket->colorCode);
                        gte_dpcs();
                        gte_strgb(&quadPacket->colorCode);
                    } else {
                        quadPacket->color1 = quadData->color1;
                        quadPacket->color2 = quadData->color2;
                        quadPacket->color3 = quadData->color3;
                    }
                    addPrim(&orderingTable[primitive->orderingTableDepth >> depthShift], quadPacket);
                    quadPacket++;
                }
            }
        }
        quadIndex++;

        quadData++;
    }

    primitive->primitiveCursor = (s32 *)quadData;

    return (u8 *)quadPacket;
}

static u8 *EmitBattleEffectGouraudTexturedTriangles(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    BattleEffectGouraudTexturedTriangleData *triangleData;
    BattleEffectGouraudTexturedTrianglePacket *trianglePacket;
    s32 *streamCursor;
    s32 *triangleStreamStart;
    u32 *vertexWords;
    u32 triangleColorCode;
    s32 triangleCount;
    s32 rejectMask;
    s32 triangleIndex;

    triangleIndex = 0;
    trianglePacket = (BattleEffectGouraudTexturedTrianglePacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    triangleCount = streamCursor[0];
    triangleStreamStart = &streamCursor[1];
    primitive->primitiveCursor = triangleStreamStart;
    triangleData = (BattleEffectGouraudTexturedTriangleData *)triangleStreamStart;
    if (triangleCount > 0) {
        do {
            gte_ldv3(
                &vertexWords[triangleData->vertexIndex0],
                &vertexWords[triangleData->vertexIndex1],
                &vertexWords[(u16)triangleData->vertexIndex2AndUv]
            );
            gte_rtpt();
            setlen(trianglePacket, EFFECT_GOURAUD_TEXTURED_TRIANGLE_PACKET_LENGTH);
            triangleColorCode = triangleData->colorCode;
            trianglePacket->colorCode = triangleColorCode;
            if (primitive->flags & EFFECT_EMIT_G_SEMITRANS) {
                trianglePacket->colorCode = triangleColorCode | EFFECT_PACKET_SEMITRANS;
            }
            if (primitive->flags & EFFECT_EMIT_G_OPAQUE) {
                trianglePacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
            }
            trianglePacket->uv0.word = triangleData->uv0 + primitive->textureUvOffset;
            trianglePacket->uv1.word = triangleData->uv1 + primitive->textureUvOffset;
            trianglePacket->uv2.word = (triangleData->vertexIndex2AndUv >> EFFECT_UV_PAIR_SHIFT) + primitive->textureUvOffset;
            gte_stflg(&primitive->gteFlags);
            if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
                gte_nclip();
                if (primitive->flags & EFFECT_EMIT_TPAGE_ADD) {
                    trianglePacket->uv1.halves.clutOrTexturePage = trianglePacket->uv1.halves.clutOrTexturePage + primitive->texturePage;
                } else if (primitive->flags & EFFECT_EMIT_TPAGE_SET) {
                    trianglePacket->uv1.halves.clutOrTexturePage = primitive->texturePage;
                }
                if (primitive->flags & EFFECT_EMIT_CLUT_ADD) {
                    trianglePacket->uv0.halves.clutOrTexturePage = trianglePacket->uv0.halves.clutOrTexturePage + primitive->clutOverride;
                } else if (primitive->flags & EFFECT_EMIT_CLUT_SET) {
                    trianglePacket->uv0.halves.clutOrTexturePage = primitive->clutOverride;
                }
                rejectMask = 0;
                gte_stopz(&primitive->nclipResult);
                if (primitive->nclipResult >= 0 || (primitive->flags & EFFECT_EMIT_G_TWO_SIDED)) {
                    gte_stsxy3(&trianglePacket->x0, &trianglePacket->x1, &trianglePacket->x2);
                    gte_avsz3();
                    if (trianglePacket->x0 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask = EFFECT_CLIP_X0;
                    }
                    if (trianglePacket->x1 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask |= EFFECT_CLIP_X1;
                    }
                    if (trianglePacket->x2 >= EFFECT_EMIT_CLIP_X) {
                        rejectMask |= EFFECT_CLIP_X2;
                    }
                    if (trianglePacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y0;
                    }
                    if (trianglePacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y1;
                    }
                    if (trianglePacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                        rejectMask |= EFFECT_CLIP_Y2;
                    }
                    if ((rejectMask & EFFECT_CLIP_TRI_X) != EFFECT_CLIP_TRI_X &&
                        (rejectMask & EFFECT_CLIP_TRI_Y) != EFFECT_CLIP_TRI_Y) {
                        gte_stotz(&primitive->orderingTableDepth);
                        if (primitive->flags & EFFECT_EMIT_G_DEPTH_CUE) {
                            gte_ldrgb3(&triangleData->color1, &triangleData->color2,
                                       &trianglePacket->colorCode);
                            gte_lddp(primitive->depthCue);
                            gte_dpct();
                            gte_strgb3(&trianglePacket->color1, &trianglePacket->color2, &trianglePacket->colorCode);
                        } else {
                            trianglePacket->color1 = triangleData->color1;
                            trianglePacket->color2 = triangleData->color2;
                        }
                        setaddr(trianglePacket, orderingTable[primitive->orderingTableDepth >> depthShift]);
                        setaddr(&orderingTable[primitive->orderingTableDepth >> depthShift], trianglePacket);
                        trianglePacket++;
                    }
                }
            }
            triangleIndex++;
            triangleData++;
        } while (triangleIndex < triangleCount);
    }
    primitive->primitiveCursor = (s32 *)triangleData;
    return (u8 *)trianglePacket;
}

typedef struct {
    u32 tag;
    u32 colorCode;
    u16 x0;
    u16 y0;
    BattleEffectUvWord uv0;
    u32 color1;
    u16 x1;
    u16 y1;
    BattleEffectUvWord uv1;
    u32 color2;
    u16 x2;
    u16 y2;
    BattleEffectUvWord uv2;
    u32 color3;
    u16 x3;
    u16 y3;
    BattleEffectUvWord uv3;
} BattleEffectGouraudTexturedQuadPacket;

u8 *EmitBattleEffectGouraudTexturedQuads(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    EffectEmitGouraudTexQuad *quadData;
    BattleEffectGouraudTexturedQuadPacket *quadPacket;
    s32 *streamCursor;
    s32 *quadStreamStart;
    u32 *vertexWords;
    u32 quadColorCode;
    u32 packedUv23;
    s32 quadCount;
    s32 rejectMask;
    s32 quadIndex;

    quadIndex = 0;
    quadPacket = (BattleEffectGouraudTexturedQuadPacket *)packetCursor;
    streamCursor = primitive->primitiveCursor;
    vertexWords = (u32 *)primitive->vertices;
    quadCount = streamCursor[0];
    quadStreamStart = &streamCursor[1];
    primitive->primitiveCursor = quadStreamStart;
    quadData = (EffectEmitGouraudTexQuad *)quadStreamStart;

    while (quadIndex < quadCount) {
        gte_ldv3(
            &vertexWords[quadData->idx0],
            &vertexWords[quadData->idx1],
            &vertexWords[quadData->idx2]
        );
        gte_rtpt();
        setlen(quadPacket, EFFECT_GOURAUD_TEXTURED_QUAD_PACKET_LENGTH);
        quadColorCode = quadData->colour0;
        quadPacket->colorCode = quadColorCode;
        if (primitive->flags & EFFECT_EMIT_G_SEMITRANS) {
            quadPacket->colorCode = quadColorCode | EFFECT_PACKET_SEMITRANS;
        }
        if (primitive->flags & EFFECT_EMIT_G_OPAQUE) {
            quadPacket->colorCode &= ~EFFECT_PACKET_SEMITRANS;
        }
        quadPacket->uv0.word = quadData->uv0 + primitive->textureUvOffset;
        quadPacket->uv1.word = quadData->uv1 + primitive->textureUvOffset;
        packedUv23 = quadData->uv23 +
            (primitive->textureUvOffset + (primitive->textureUvOffset << EFFECT_UV_PAIR_SHIFT));
        quadPacket->uv2.word = packedUv23;
        quadPacket->uv3.word = packedUv23 >> EFFECT_UV_PAIR_SHIFT;
        gte_stflg(&primitive->gteFlags);
        if (!(primitive->gteFlags & EFFECT_GTE_PROJECTION_ERROR_MASK)) {
            gte_nclip();
            if (primitive->flags & EFFECT_EMIT_TPAGE_ADD) {
                quadPacket->uv1.halves.clutOrTexturePage = quadPacket->uv1.halves.clutOrTexturePage + primitive->texturePage;
            } else if (primitive->flags & EFFECT_EMIT_TPAGE_SET) {
                quadPacket->uv1.halves.clutOrTexturePage = primitive->texturePage;
            }
            if (primitive->flags & EFFECT_EMIT_CLUT_ADD) {
                quadPacket->uv0.halves.clutOrTexturePage = quadPacket->uv0.halves.clutOrTexturePage + (u16)primitive->clutOverride;
            } else if (primitive->flags & EFFECT_EMIT_CLUT_SET) {
                quadPacket->uv0.halves.clutOrTexturePage = primitive->clutOverride;
            }
            rejectMask = 0;
            gte_stopz(&primitive->nclipResult);
            if (primitive->nclipResult >= 0 || (primitive->flags & EFFECT_EMIT_G_TWO_SIDED)) {
                gte_stsxy3(&quadPacket->x0, &quadPacket->x1, &quadPacket->x2);
                gte_ldv0(&vertexWords[quadData->idx3]);
                gte_rtps();
                if (quadPacket->x0 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask = EFFECT_CLIP_X0;
                }
                if (quadPacket->x1 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X1;
                }
                if (quadPacket->x2 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X2;
                }
                if (quadPacket->y0 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y0;
                }
                if (quadPacket->y1 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y1;
                }
                if (quadPacket->y2 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y2;
                }
                gte_stsxy(&quadPacket->x3);
                gte_avsz4();
                if (quadPacket->x3 >= EFFECT_EMIT_CLIP_X) {
                    rejectMask |= EFFECT_CLIP_X3;
                }
                if (quadPacket->y3 >= EFFECT_EMIT_CLIP_Y) {
                    rejectMask |= EFFECT_CLIP_Y3;
                }
                if ((rejectMask & EFFECT_CLIP_QUAD_X) != EFFECT_CLIP_QUAD_X &&
                    (rejectMask & EFFECT_CLIP_QUAD_Y) != EFFECT_CLIP_QUAD_Y) {
                    gte_stotz(&primitive->orderingTableDepth);
                    if (primitive->flags & EFFECT_EMIT_G_DEPTH_CUE) {
                        gte_ldrgb3(
                            &quadData->colour1,
                            &quadData->colour2,
                            &quadData->colour3
                        );
                        gte_lddp(primitive->depthCue);
                        gte_dpct();
                        gte_strgb3(&quadPacket->color1, &quadPacket->color2, &quadPacket->color3);
                        gte_ldrgb(&quadPacket->colorCode);
                        gte_dpcs();
                        gte_strgb(&quadPacket->colorCode);
                    } else {
                        quadPacket->color1 = quadData->colour1;
                        quadPacket->color2 = quadData->colour2;
                        quadPacket->color3 = quadData->colour3;
                    }
                    addPrim(&orderingTable[primitive->orderingTableDepth >> depthShift], quadPacket);
                    quadPacket++;
                }
            }
        }
        quadIndex++;

        quadData++;
    }

    primitive->primitiveCursor = (s32 *)quadData;

    return (u8 *)quadPacket;
}

u8 *EmitBattleEffectPrimitiveStream(BattleEffectPrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor) {
    if (!(primitive->flags & BATTLE_MESH_EXTERNAL_VERTICES)) {
        primitive->vertices = primitive->mesh->vertices;
    }

    primitive->primitiveCursor =
        (s32 *)((u8 *)primitive->mesh + primitive->mesh->primitiveDataOffset);

    if (!(primitive->flags & BATTLE_MESH_PRESERVE_UV_OFFSET)) {
        primitive->textureUvOffset = 0;
    }

    gte_SetFarColor(
        primitive->farColor.channels.r,
        primitive->farColor.channels.g,
        primitive->farColor.channels.b
    );

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectFlatTriangles(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectFlatQuads(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectFlatTexturedTriangles(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectFlatTexturedQuads(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectGouraudTriangles(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectGouraudQuads(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectGouraudTexturedTriangles(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    if (*primitive->primitiveCursor != 0) {
        packetCursor = EmitBattleEffectGouraudTexturedQuads(primitive, orderingTable, depthShift, packetCursor);
    } else {
        primitive->primitiveCursor++;
    }

    return packetCursor;
}

typedef struct {
    BattleTaskHeader header;
    u16 framesRemaining;
    s16 unk0E;
    SVECTOR positionAndVerticalVelocity;
    u8 unk18[4];
    s16 scale;
    u8 unk1E[6];
} BattleBurstSparkTask;

static s32 RenderAndUpdateBattleBurstSpark(BattleTaskHeader *taskHeader);

static s32 RenderAndUpdateBattleBurstSpark(BattleTaskHeader *taskHeader) {
    BattleBurstSparkTask *spark = (BattleBurstSparkTask *)taskHeader;
    u16 nextFramesRemaining;
    BattleSpritePrim *spritePrimitive;

    SetupBattleEffectSpriteTransform(&spark->positionAndVerticalVelocity, spark->scale,
                                    -(spark->scale >> BATTLE_BURST_SPARK_VIEW_OFFSET_SHIFT));

    spritePrimitive = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    spritePrimitive->anim = GetBattleSpriteAnimationOrDefault(BATTLE_BURST_SPARK_ANIMATION_INDEX);
    spritePrimitive->frame = BATTLE_BURST_SPARK_ANIMATION_FRAME_BASE - spark->framesRemaining;
    spritePrimitive->flags = BATTLE_SPRITE_PRIM_DEFAULT_FLAGS;
    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(spritePrimitive, GetBattleGraphics()->ot,
                                       BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor);
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    nextFramesRemaining = spark->framesRemaining - 1;
    spark->positionAndVerticalVelocity.vy += spark->positionAndVerticalVelocity.pad;
    spark->positionAndVerticalVelocity.pad +=
        spark->positionAndVerticalVelocity.pad >> BATTLE_BURST_SPARK_VERTICAL_ACCELERATION_SHIFT;
    spark->framesRemaining = nextFramesRemaining;
    spark->scale -= BATTLE_BURST_SPARK_SCALE_DECAY;

    return (nextFramesRemaining >> BATTLE_BURST_SPARK_EXPIRED_SHIFT) & BATTLE_TASK_FINISHED;
}

typedef struct {
    BattleTaskHeader header;
    u16 frameIndex;
    s16 delayFrames;
    SVECTOR positionAndVerticalVelocity;
    u16 orbitAngle;
    u16 angularVelocity;
    s16 scale;
    u8 pad1E[2];
    s16 orbitRadius;
    s16 spriteFrame;
} BattleOrbitingSparkEmitterTask;

s32 RenderAndUpdateBattleOrbitingSparkEmitter(BattleTaskHeader *taskHeader) {
    BattleOrbitingSparkEmitterTask *emitter = (BattleOrbitingSparkEmitterTask *)taskHeader;
    SVECTOR orbitPosition;
    SVECTOR orbitRotation;
    MATRIX orbitMatrix;
    BattleBurstSparkTask *spark;
    BattleSpritePrim *spritePrimitive;
    s32 nextFrame;
    s32 sparkIndex;

    if (emitter->delayFrames > 0) {
        if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
            return BATTLE_TASK_RUNNING;
        }

        emitter->delayFrames--;
        return BATTLE_TASK_RUNNING;
    }

    orbitPosition.vx = 0;
    orbitPosition.vy = 0;
    orbitPosition.vz = -emitter->orbitRadius;

    orbitRotation.vx = 0;
    orbitRotation.vy = emitter->orbitAngle;
    orbitRotation.vz = 0;

    RotMatrix(&orbitRotation, &orbitMatrix);
    ApplyMatrixSV(&orbitMatrix, &orbitPosition, &orbitPosition);

    orbitPosition.vx += emitter->positionAndVerticalVelocity.vx;
    orbitPosition.vy += emitter->positionAndVerticalVelocity.vy;
    orbitPosition.vz += emitter->positionAndVerticalVelocity.vz;

    SetupBattleEffectSpriteTransform(
        &orbitPosition,
        emitter->scale,
        -(emitter->scale >> BATTLE_BURST_SPARK_VIEW_OFFSET_SHIFT)
    );

    spritePrimitive = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    spritePrimitive->anim = GetBattleSpriteAnimationOrDefault(BATTLE_BURST_SPARK_ANIMATION_INDEX);
    spritePrimitive->frame = emitter->spriteFrame;
    spritePrimitive->flags = BATTLE_SPRITE_PRIM_DEFAULT_FLAGS;

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        spritePrimitive,
        GetBattleGraphics()->ot,
        BATTLE_SPRITE_OT_DEPTH_SHIFT,
        g_battlePacketCursor
    );

    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    if ((u16)(emitter->frameIndex - BATTLE_SPARK_ORBIT_CHILD_FIRST_FRAME) <
        BATTLE_SPARK_ORBIT_CHILD_FRAME_COUNT) {
        for (sparkIndex = 0; sparkIndex < BATTLE_SPARK_ORBIT_CHILDREN_PER_FRAME; sparkIndex++) {
            spark = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleBurstSpark);

            if (spark != NULL) {
                spark->framesRemaining =
                    (rand() % BATTLE_SPARK_ORBIT_CHILD_COUNTDOWN_RANGE) +
                    BATTLE_SPARK_ORBIT_CHILD_COUNTDOWN_BASE;

                spark->positionAndVerticalVelocity = orbitPosition;

                spark->positionAndVerticalVelocity.vx +=
                    BATTLE_SPARK_ORBIT_CHILD_POSITION_OFFSET -
                    (rand() % BATTLE_SPARK_ORBIT_CHILD_POSITION_RANGE);

                spark->positionAndVerticalVelocity.vy +=
                    BATTLE_SPARK_ORBIT_CHILD_POSITION_OFFSET -
                    (rand() % BATTLE_SPARK_ORBIT_CHILD_POSITION_RANGE);

                spark->positionAndVerticalVelocity.vz +=
                    BATTLE_SPARK_ORBIT_CHILD_POSITION_OFFSET -
                    (rand() % BATTLE_SPARK_ORBIT_CHILD_POSITION_RANGE);

                spark->positionAndVerticalVelocity.pad =
                    emitter->positionAndVerticalVelocity.pad >>
                    BATTLE_SPARK_ORBIT_CHILD_VELOCITY_SHIFT;

                spark->scale =
                    (rand() % BATTLE_SPARK_ORBIT_CHILD_SCALE_RANGE) +
                    BATTLE_SPARK_ORBIT_CHILD_SCALE_BASE;
            }
        }
    }

    emitter->positionAndVerticalVelocity.vy += emitter->positionAndVerticalVelocity.pad;

    emitter->positionAndVerticalVelocity.pad +=
        emitter->positionAndVerticalVelocity.pad >>
        BATTLE_SPARK_ORBIT_VERTICAL_ACCELERATION_SHIFT;

    emitter->orbitAngle += emitter->angularVelocity;

    emitter->orbitRadius +=
        emitter->orbitRadius >> BATTLE_SPARK_ORBIT_RADIUS_GROWTH_SHIFT;

    if ((s16)emitter->frameIndex >= BATTLE_SPARK_ORBIT_ANIM_START_FRAME) {
        emitter->spriteFrame++;
    }

    if (emitter->spriteFrame >= BATTLE_SPARK_ORBIT_ANIM_FRAME_COUNT) {
        emitter->spriteFrame = 0;
    }

    nextFrame = emitter->frameIndex + 1;
    emitter->frameIndex = nextFrame;

    return ((s16)nextFrame > BATTLE_SPARK_ORBIT_LAST_FRAME) * BATTLE_TASK_FINISHED;
}

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    u16 unk0E;
    SVECTOR position;
    u8 unk18[4];
    s16 radialScale;
    s16 radialScaleStep;
    u8 unk20[4];
} BattleGroundRingTask;

static inline BattleGroundRingTask *GetBattleGroundRingTask(BattleTaskHeader *taskHeader) {
    return (BattleGroundRingTask *)taskHeader;
}

static inline void RenderBattleGroundRing(const BattleGroundRingTask *ring) {
    BattleEffectPrim *primitive;

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(BATTLE_GROUND_RING_MESH);
    primitive->flags = BATTLE_MESH_BLEND | BATTLE_MESH_DOUBLE_SIDED;

    if (ring->frameIndex >= 0) {
        primitive->farColor.channels.b = 0;
        primitive->farColor.channels.g = 0;
        primitive->farColor.channels.r = 0;
        primitive->depthCue = ring->frameIndex * BATTLE_GROUND_RING_FADE_STEP;
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(
        primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));
}

s32 RenderAndUpdateBattleCylinderEmitterGroundRing(BattleTaskHeader *taskHeader) {
    BattleGroundRingTask *ring = GetBattleGroundRingTask(taskHeader);
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);

    transform.t[0] = ring->position.vx;
    transform.t[1] = ring->position.vy;
    transform.t[2] = ring->position.vz;
    scale.vx = ring->radialScale;
    scale.vy = ONE;
    scale.vz = ring->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    RenderBattleGroundRing(ring);

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    ring->radialScale += ring->radialScaleStep;
    ring->radialScaleStep -= ring->radialScaleStep / BATTLE_GROUND_RING_DAMPING_DIVISOR;
    return ++GetBattleGroundRingTask(taskHeader)->frameIndex > BATTLE_GROUND_RING_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

static inline BattleMeshParticleTask *GetBattleMeshParticleTask(BattleTaskHeader *taskHeader) {
    return (BattleMeshParticleTask *)taskHeader;
}

s32 RenderAndUpdateBattleGrowingCylinder(BattleTaskHeader *taskHeader) {
    BattleMeshParticleTask *particle = (BattleMeshParticleTask *)taskHeader;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;
    BattleEffectPrim *primitive;

    if (particle->delayFrames > 0) {
        if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
            return BATTLE_TASK_RUNNING;
        }
        particle->delayFrames--;
        return BATTLE_TASK_RUNNING;
    }

    rotation.vx = 0;
    rotation.vy = particle->rotationY;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);
    transform.t[0] = particle->positionX;
    transform.t[1] = particle->positionY;
    transform.t[2] = particle->positionZ;
    scale.vx = particle->radialScale;
    scale.vy = particle->verticalScale;
    scale.vz = particle->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(BATTLE_GROWING_CYLINDER_MESH);
    primitive->clutOverride = BATTLE_CYLINDER_CLUT;
    primitive->flags = BATTLE_MESH_DOUBLE_SIDED | BATTLE_MESH_OVERRIDE_CLUT;
    if ((s16)particle->frameIndex >= BATTLE_GROWING_CYLINDER_FADE_START) {
        primitive->farColor.channels.b = 0;
        primitive->farColor.channels.g = 0;
        primitive->farColor.channels.r = 0;
        primitive->depthCue = ((s16)particle->frameIndex - BATTLE_GROWING_CYLINDER_FADE_START) *
            (ONE / (BATTLE_GROWING_CYLINDER_LAST_FRAME - BATTLE_GROWING_CYLINDER_FADE_START));
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(
        primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));

    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        particle->verticalScale += particle->verticalScaleStep;
        particle->verticalScaleStep += particle->verticalScaleStep >> BATTLE_GROWING_CYLINDER_HEIGHT_ACCELERATION_SHIFT;
        return (s16)++GetBattleMeshParticleTask(taskHeader)->frameIndex > BATTLE_GROWING_CYLINDER_LAST_FRAME ?
            BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
    }
    return BATTLE_TASK_RUNNING;
}

typedef struct {
    BattleTaskHeader header;
    u16 frameIndex;
    s16 delayFrames;
    SVECTOR position;
    u16 rotationY;
    s16 rotationStep;
    s16 radialScale;
    s16 radialScaleStep;
    s16 verticalScale;
    s16 verticalScaleStep;
} BattleCylinderMeshSpawnTask;

static inline BattleParticleEmitterTask *GetBattleParticleEmitter(BattleTaskHeader *taskHeader) {
    return (BattleParticleEmitterTask *)taskHeader;
}

/* The emitter requires twelve free model-effect task slots on its first frame. */
s32 UpdateBattleStaggeredParticleEmitter(BattleTaskHeader *taskHeader) {
    BattleEffectSlot *effectSlot;
    BattleCylinderMeshSpawnTask *meshParticle;
    BattleOrbitingSparkEmitterTask *orbit;
    s32 baseScale;
    s32 particleScale;
    s32 scaleIncrement;
    s32 maxScale;
    s32 scaleDivisor;
    s32 doubledScale;
    s32 spawnDelay;
    s32 velocityOffset;
    s32 verticalVelocity;
    s32 spawnIndex;
    s32 nextFrame;

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    effectSlot = GetBattleParticleEmitter(taskHeader)->source;

    if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == 0) {
        GetBattleEntityAnchorMidpoint(effectSlot, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_CYLINDER_EMITTER_FIRST_SOUND, 0, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_CYLINDER_EMITTER_SECOND_SOUND, 0, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);
    }

    if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == 0) {
        baseScale = BATTLE_CYLINDER_EMITTER_BASE_SCALE;
        baseScale = (effectSlot->effectSizeFactor * baseScale) >> BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        if (baseScale > BATTLE_CYLINDER_EMITTER_MAX_SCALE) {
            baseScale = BATTLE_CYLINDER_EMITTER_MAX_SCALE;
        }

        spawnIndex = 0;
        scaleDivisor = BATTLE_CYLINDER_EMITTER_FIRST_SCALE_DIVISOR;
        particleScale = baseScale;
        spawnDelay = spawnIndex;
        scaleIncrement = baseScale / BATTLE_CYLINDER_EMITTER_SCALE_INCREMENT_DIVISOR;

        do {
            meshParticle = AllocateAndAppendBattleTask(
                &g_battleModelEffectTaskPool,
                RenderAndUpdateBattleGrowingCylinder
            );

            meshParticle->frameIndex = 0;
            meshParticle->delayFrames = spawnDelay;
            meshParticle->position = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

            meshParticle->position.vy = effectSlot->shadowPlaneY;

            meshParticle->rotationY =
                rand() % BATTLE_CYLINDER_EMITTER_ANGLE_RANGE;

            meshParticle->radialScale = particleScale;
            meshParticle->verticalScale = 0;
            meshParticle->verticalScaleStep =
                baseScale / scaleDivisor -
                spawnIndex * BATTLE_CYLINDER_EMITTER_SIZE_REDUCTION;

            scaleDivisor += BATTLE_CYLINDER_EMITTER_SCALE_DIVISOR_STEP;
            spawnDelay += BATTLE_CYLINDER_EMITTER_DELAY_STEP;
            particleScale += scaleIncrement;
            spawnIndex++;
        } while (spawnIndex < BATTLE_CYLINDER_EMITTER_CYLINDER_COUNT);
    }

    if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == 0) {
        baseScale = BATTLE_CYLINDER_EMITTER_BASE_SCALE;
        baseScale = (effectSlot->effectSizeFactor * baseScale) >> BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        maxScale = BATTLE_CYLINDER_EMITTER_MAX_SCALE;
        if (baseScale > maxScale) {
            baseScale = maxScale;
        }

        meshParticle = AllocateAndAppendBattleTask(
            &g_battleModelEffectTaskPool,
            RenderAndUpdateBattleCylinderEmitterGroundRing
        );

        meshParticle->frameIndex = 0;
        meshParticle->position = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

        doubledScale = (s16)(baseScale * 2);

        meshParticle->position.vy = effectSlot->shadowPlaneY;
        meshParticle->radialScale = baseScale * 2;
        meshParticle->radialScaleStep = doubledScale / 4;
    }

    if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == 0) {
        baseScale = BATTLE_CYLINDER_EMITTER_SCATTER_SCALE;
        baseScale = (effectSlot->effectSizeFactor * baseScale) >> BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        if (baseScale > maxScale) {
            baseScale = maxScale;
        }

        baseScale = (baseScale * BATTLE_CYLINDER_EMITTER_SCATTER_SCALE_FACTOR) >>
                    BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        spawnIndex = 0;

        do {
            orbit = AllocateAndAppendBattleTask(
                &g_battleModelEffectTaskPool,
                RenderAndUpdateBattleOrbitingSparkEmitter
            );

            orbit->frameIndex = 0;

            orbit->delayFrames =
                spawnIndex + rand() % BATTLE_CYLINDER_EMITTER_SCATTER_DELAY_RANGE;

            orbit->positionAndVerticalVelocity = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

            orbit->positionAndVerticalVelocity.vy = effectSlot->shadowPlaneY;
            orbit->positionAndVerticalVelocity.vy -=
                BATTLE_CYLINDER_EMITTER_SCATTER_HEIGHT +
                rand() % BATTLE_CYLINDER_EMITTER_SCATTER_HEIGHT_RANGE;

            velocityOffset =
                rand() % BATTLE_CYLINDER_EMITTER_VELOCITY_RANGE +
                BATTLE_CYLINDER_EMITTER_VELOCITY_BASE;

            verticalVelocity = spawnIndex << BATTLE_CYLINDER_EMITTER_VELOCITY_INDEX_SHIFT;
            verticalVelocity += velocityOffset;

            orbit->positionAndVerticalVelocity.pad = -verticalVelocity;

            orbit->orbitAngle =
                spawnIndex * (rand() % BATTLE_CYLINDER_EMITTER_ANGLE_RANDOM_RANGE +
                     BATTLE_CYLINDER_EMITTER_ANGLE_BASE);

            orbit->angularVelocity =
                rand() % BATTLE_CYLINDER_EMITTER_ANGULAR_VELOCITY_RANGE +
                BATTLE_CYLINDER_EMITTER_ANGULAR_VELOCITY_BASE;

            orbit->scale = ONE;
            orbit->orbitRadius = baseScale;
            orbit->spriteFrame = 0;

            spawnIndex++;
        } while (spawnIndex < BATTLE_CYLINDER_EMITTER_SCATTER_COUNT);
    }

    nextFrame = GetBattleParticleEmitter(taskHeader)->frameIndex + 1;
    GetBattleParticleEmitter(taskHeader)->frameIndex = nextFrame;

    return (s16)nextFrame > BATTLE_CYLINDER_EMITTER_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

static s32 RenderAndUpdateBattleSpriteTrailSegment(BattleTaskHeader *taskHeader) {
    BattleSpriteTrailTask *segment = (BattleSpriteTrailTask *)taskHeader;
    const BattleSpriteTrailTask *source = &g_battleModelEffectTaskStorage.slots[segment->sourceTaskIndex].trail;
    BattleSpritePrim *sprite;

    if (source->previousPositionAndFrame.pad >= 0) {
        segment->previousPositionAndFrame = segment->positionAndFrame;
        segment->positionAndFrame = source->previousPositionAndFrame;
        SetupBattleEffectSpriteTransform(&segment->positionAndFrame, BATTLE_SPRITE_TRAIL_SCALE,
                                         BATTLE_SPRITE_TRAIL_VIEW_OFFSET);

        sprite = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
        sprite->anim = GetBattleSpriteAnimationOrDefault(BATTLE_SPRITE_TRAIL_ANIMATION_INDEX);
        sprite->frame = segment->positionAndFrame.pad;
        sprite->colour.channels.r = sprite->colour.channels.g = sprite->colour.channels.b =
            (BATTLE_SPRITE_TRAIL_SEGMENT_COUNT - segment->segmentIndex) * BATTLE_SPRITE_TRAIL_BRIGHTNESS_STEP;
        sprite->flags = BATTLE_SPRITE_FLAG_COLOUR;
        g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
            sprite, GetBattleGraphics()->ot, BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor
        );
        ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            return ++segment->frameIndex > BATTLE_SPRITE_TRAIL_LAST_FRAME - segment->segmentIndex ?
                   BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
        }
    }
    return BATTLE_TASK_RUNNING;
}

static s32 RenderAndUpdateBattleSpriteTrailHead(BattleTaskHeader *taskHeader) {
    BattleSpriteTrailHeadTask *head = (BattleSpriteTrailHeadTask *)taskHeader;
    SVECTOR drawPosition;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR releaseDirection;
    s32 releaseSpeed;
    BattleSpritePrim *sprite;

    if (head->frameIndex < BATTLE_TRAIL_RELEASE_FRAME) {
        drawPosition.vx = 0;
        drawPosition.vy = 0;
        drawPosition.vz = -head->orbitRadius;
        rotation.vx = 0;
        rotation.vy = head->orbitAngle;
        rotation.vz = 0;
        RotMatrix(&rotation, &transform);
        ApplyMatrixSV(&transform, &drawPosition, &drawPosition);
        drawPosition.vx += head->centerOrVelocityX;
        drawPosition.vy += head->centerOrVelocityY;
        drawPosition.vz += head->centerOrVelocityZ;
        head->previousPositionAndFrame = drawPosition;

        drawPosition.vx = 0;
        drawPosition.vy = 0;
        drawPosition.vz = -head->orbitRadius;
        rotation.vx = 0;
        rotation.vy = head->orbitAngle + BATTLE_TRAIL_ANGLE_STEP;
        rotation.vz = 0;
        RotMatrix(&rotation, &transform);
        ApplyMatrixSV(&transform, &drawPosition, &drawPosition);
        drawPosition.vx += head->centerOrVelocityX;
        drawPosition.vy += head->centerOrVelocityY + head->verticalStep;
        drawPosition.vz += head->centerOrVelocityZ;
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            head->centerOrVelocityY += head->verticalStep;
            if (head->verticalStep < 0) {
                head->verticalStep++;
            }
            head->orbitAngle += BATTLE_TRAIL_ANGLE_STEP;
        }
    } else {
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            if (head->frameIndex == BATTLE_TRAIL_RELEASE_FRAME) {
                releaseDirection.vx = head->previousPositionAndFrame.vx - head->centerOrVelocityX;
                releaseDirection.vy = -(rand() % BATTLE_TRAIL_UPWARD_COMPONENT_RANGE + BATTLE_TRAIL_UPWARD_COMPONENT_BASE);
                releaseDirection.vz = head->previousPositionAndFrame.vz - head->centerOrVelocityZ;
                VectorNormal(&releaseDirection, &releaseDirection);
                releaseSpeed = rand() % BATTLE_TRAIL_RELEASE_SPEED_RANGE + BATTLE_TRAIL_RELEASE_SPEED_BASE;
                head->centerOrVelocityX = (releaseSpeed * releaseDirection.vx) >> BATTLE_TRAIL_DIRECTION_SHIFT;
                head->centerOrVelocityY = (releaseSpeed * releaseDirection.vy) >> BATTLE_TRAIL_DIRECTION_SHIFT;
                head->centerOrVelocityZ = (releaseSpeed * releaseDirection.vz) >> BATTLE_TRAIL_DIRECTION_SHIFT;
            }
            head->previousPositionAndFrame.vx += head->centerOrVelocityX;
            head->previousPositionAndFrame.vy += head->centerOrVelocityY;
            head->previousPositionAndFrame.vz += head->centerOrVelocityZ;
        }
        drawPosition = head->previousPositionAndFrame;
        drawPosition.vx += head->centerOrVelocityX;
        drawPosition.vy += head->centerOrVelocityY;
        drawPosition.vz += head->centerOrVelocityZ;
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            head->centerOrVelocityX += head->centerOrVelocityX >> BATTLE_TRAIL_ACCELERATION_SHIFT;
            head->centerOrVelocityY += head->centerOrVelocityY >> BATTLE_TRAIL_ACCELERATION_SHIFT;
            head->centerOrVelocityZ += head->centerOrVelocityZ >> BATTLE_TRAIL_ACCELERATION_SHIFT;
        }
    }

    SetupBattleEffectSpriteTransform(&drawPosition, BATTLE_SPRITE_TRAIL_SCALE, BATTLE_SPRITE_TRAIL_VIEW_OFFSET);
    sprite = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    sprite->anim = GetBattleSpriteAnimationOrDefault(BATTLE_SPRITE_TRAIL_ANIMATION_INDEX);
    sprite->frame = BATTLE_TRAIL_MAX_ANIMATION_FRAME - head->animationTick % BATTLE_TRAIL_ANIMATION_PERIOD;
    sprite->flags = BATTLE_SPRITE_PRIM_DEFAULT_FLAGS;

    if (head->frameIndex < BATTLE_TRAIL_FADE_IN_FRAMES) {
        sprite->colour.channels.r = sprite->colour.channels.g = sprite->colour.channels.b =
            head->frameIndex * BATTLE_TRAIL_BRIGHTNESS_STEP;
        sprite->flags |= BATTLE_SPRITE_FLAG_COLOUR;
    } else if (head->frameIndex >= BATTLE_TRAIL_RELEASE_FRAME) {
        sprite->colour.channels.r = sprite->colour.channels.g = sprite->colour.channels.b =
            BATTLE_TRAIL_BRIGHTNESS_MAX - (head->frameIndex - BATTLE_TRAIL_RELEASE_FRAME) * BATTLE_TRAIL_BRIGHTNESS_STEP;
        sprite->flags |= BATTLE_SPRITE_FLAG_COLOUR;
    }

    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(sprite, GetBattleGraphics()->ot, BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor);
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));
    head->previousPositionAndFrame.pad = sprite->frame - 1;
    if (head->previousPositionAndFrame.pad < 0) {
        head->previousPositionAndFrame.pad = BATTLE_TRAIL_MAX_ANIMATION_FRAME;
    }
    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        head->animationTick++;
        return ++head->frameIndex > BATTLE_SPRITE_TRAIL_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
    }
    return BATTLE_TASK_RUNNING;
}

s32 RenderAndUpdateBattleRotatingEmitterGroundRing(BattleTaskHeader *taskHeader) {
    BattleGroundRingTask *ring = GetBattleGroundRingTask(taskHeader);
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);

    transform.t[0] = ring->position.vx;
    transform.t[1] = ring->position.vy;
    transform.t[2] = ring->position.vz;
    scale.vx = ring->radialScale;
    scale.vy = ONE;
    scale.vz = ring->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    RenderBattleGroundRing(ring);

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    ring->radialScale += ring->radialScaleStep;
    ring->radialScaleStep -= ring->radialScaleStep / BATTLE_GROUND_RING_DAMPING_DIVISOR;
    return ++GetBattleGroundRingTask(taskHeader)->frameIndex > BATTLE_GROUND_RING_LAST_FRAME ?
            BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

s32 RenderAndUpdateBattleRotatingFlaredRing(BattleTaskHeader *taskHeader) {
    BattleMeshParticleTask *particle = (BattleMeshParticleTask *)taskHeader;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;
    BattleEffectPrim *primitive;
    s32 nextFrame;

    rotation.vx = 0;
    rotation.vy = particle->rotationY;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);

    transform.t[0] = particle->positionX;
    transform.t[1] = particle->positionY;
    transform.t[2] = particle->positionZ;
    scale.vx = particle->radialScale;
    scale.vy = particle->verticalScale;
    scale.vz = particle->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(BATTLE_ROTATING_FLARED_RING_MESH);
    primitive->clutOverride = BATTLE_CYLINDER_CLUT;
    primitive->flags = BATTLE_MESH_DOUBLE_SIDED | BATTLE_MESH_OVERRIDE_CLUT;

    if ((s16)particle->frameIndex >= BATTLE_ROTATING_FLARED_RING_FADE_START) {
        primitive->farColor.channels.b = 0;
        primitive->farColor.channels.g = 0;
        primitive->farColor.channels.r = 0;
        primitive->depthCue = ((s16)particle->frameIndex - BATTLE_ROTATING_FLARED_RING_FADE_START) *
            (ONE / (BATTLE_ROTATING_FLARED_RING_LAST_FRAME - BATTLE_ROTATING_FLARED_RING_FADE_START));
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor);
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    particle->rotationY += particle->rotationStep;
    particle->rotationStep -= particle->rotationStep >> BATTLE_ROTATING_FLARED_RING_ROTATION_DAMPING_SHIFT;
    particle->radialScale += particle->radialScaleStep;
    if ((s16)particle->frameIndex < BATTLE_ROTATING_FLARED_RING_RISE_FRAMES) {
        particle->verticalScale += particle->verticalScaleStep;
        particle->verticalScaleStep -= particle->verticalScaleStep >> BATTLE_ROTATING_FLARED_RING_HEIGHT_DAMPING_SHIFT;
    } else {
        particle->verticalScale -= particle->verticalScaleStep / BATTLE_ROTATING_FLARED_RING_FALL_DIVISOR;
        particle->verticalScaleStep -= particle->verticalScaleStep >> BATTLE_ROTATING_FLARED_RING_HEIGHT_DAMPING_SHIFT;
    }
    nextFrame = particle->frameIndex + 1;
    particle->frameIndex = nextFrame;
    return ((s16)nextFrame > BATTLE_ROTATING_FLARED_RING_LAST_FRAME) ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

union BattleRotatingEmitterChild {
    BattleCylinderMeshSpawnTask groundRing;
    union BattleModelEffectTaskSlot slot;
};

/* Requires 22 free model-effect slots at frame 1 and one at frames 5, 9, 13 and 17. */
s32 UpdateBattleRotatingRingAndSpriteTrailEmitter(BattleTaskHeader *taskHeader) {
    BattleEffectSlot *effectSlot;
    s32 scale;
    s32 soundEffectId;
    s32 trailIndex;
    s32 segmentIndex;
    s32 emitterFrame;
    s32 sourceTaskIndex;
    s32 ringFrame;
    s32 randomPhase;
    s32 roundedPhase;
    s16 doubledScale;
    s16 uninitializedSpriteFrame;
    u32 nextFrame;

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    effectSlot = GetBattleParticleEmitter(taskHeader)->source;

    if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == 0) {
        GetBattleEntityAnchorMidpoint(effectSlot, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);

        soundEffectId = BATTLE_ROTATING_PARTICLE_FIRST_SOUND;
        QueueBattleSharedSoundEffectAtPosition(soundEffectId, 0, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);

        soundEffectId = BATTLE_ROTATING_PARTICLE_SECOND_SOUND;
        QueueBattleSharedSoundEffectAtPosition(soundEffectId, 0, &GetBattleParticleEmitter(taskHeader)->anchorMidpoint);
    }

    ringFrame = GetBattleParticleEmitter(taskHeader)->frameIndex;

    if ((u32)(ringFrame - BATTLE_ROTATING_PARTICLE_FIRST_FRAME) <
        BATTLE_ROTATING_PARTICLE_SPAWN_WINDOW &&
        ((ringFrame & BATTLE_ROTATING_PARTICLE_FRAME_MASK) ==
         BATTLE_ROTATING_PARTICLE_FIRST_FRAME)) {
        BattleCylinderMeshSpawnTask *ring;

        scale = BATTLE_ROTATING_RING_SCALE_FACTOR;
        scale = (effectSlot->effectSizeFactor * scale) >>
                BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        if (scale > BATTLE_CYLINDER_EMITTER_MAX_SCALE) {
            scale = BATTLE_CYLINDER_EMITTER_MAX_SCALE;
        }

        ring = AllocateAndAppendBattleTask(
            &g_battleModelEffectTaskPool,
            RenderAndUpdateBattleRotatingFlaredRing
        );

        ring->frameIndex = 0;
        ring->position = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

        ring->position.vy = effectSlot->shadowPlaneY;
        ring->rotationY =
            rand() % BATTLE_CYLINDER_EMITTER_ANGLE_RANGE;
        ring->rotationStep =
            rand() % BATTLE_ROTATING_PARTICLE_ANGULAR_SPEED_RANGE +
            BATTLE_ROTATING_PARTICLE_ANGULAR_SPEED_BASE;

        if (GetBattleParticleEmitter(taskHeader)->state & 1) {
            ring->rotationStep = -ring->rotationStep;
        }

        ring->radialScale = scale;
        ring->verticalScale = 0;
        ring->verticalScaleStep = scale / 2;
        ring->radialScaleStep = scale / 5;

        GetBattleParticleEmitter(taskHeader)->state++;
    }

    emitterFrame = (s16)GetBattleParticleEmitter(taskHeader)->frameIndex;

    if (emitterFrame == BATTLE_ROTATING_PARTICLE_FIRST_FRAME) {
        union BattleRotatingEmitterChild *child;

        scale = BATTLE_CYLINDER_EMITTER_BASE_SCALE;
        scale = (effectSlot->effectSizeFactor * scale) >>
                BATTLE_CYLINDER_EMITTER_FIXED_SHIFT;

        if (scale > BATTLE_CYLINDER_EMITTER_MAX_SCALE) {
            scale = BATTLE_CYLINDER_EMITTER_MAX_SCALE;
        }

        child = AllocateAndAppendBattleTask(
            &g_battleModelEffectTaskPool,
            RenderAndUpdateBattleRotatingEmitterGroundRing
        );

        child->groundRing.frameIndex = 0;
        child->groundRing.position = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

        doubledScale = (s16)(scale * 2);

        child->groundRing.position.vy = effectSlot->shadowPlaneY;
        child->groundRing.radialScale = scale * 2;
        child->groundRing.radialScaleStep = doubledScale / 4;

        if ((s16)GetBattleParticleEmitter(taskHeader)->frameIndex == emitterFrame) {
            scale =
                (effectSlot->effectSizeFactor *
                 BATTLE_ROTATING_TRAIL_RADIUS_FACTOR) >>
                BATTLE_ROTATING_TRAIL_RADIUS_SHIFT;

            randomPhase = rand();

            roundedPhase = randomPhase;

            if (randomPhase < 0) {
                roundedPhase = randomPhase +
                    BATTLE_ROTATING_PARTICLE_PHASE_ROUNDING;
            }

            trailIndex = 0;

            do {
                child = AllocateAndAppendBattleTask(
                    &g_battleModelEffectTaskPool,
                    RenderAndUpdateBattleSpriteTrailHead
                );

                child->slot.trailHead.frameIndex = 0;

                segmentIndex = 0;

                child->slot.trailHead.animationTick =
                    rand() %
                    BATTLE_ROTATING_TRAIL_INITIAL_TICK_RANGE;

                child->slot.trail.positionAndFrame = GetBattleParticleEmitter(taskHeader)->anchorMidpoint;

                child->slot.trailHead.centerOrVelocityY =
                    effectSlot->shadowPlaneY -
                    BATTLE_ROTATING_PARTICLE_HEIGHT_OFFSET;

                child->slot.trailHead.verticalStep =
                    BATTLE_ROTATING_PARTICLE_INITIAL_VERTICAL_SPEED;

                child->slot.trailHead.orbitAngle =
                    randomPhase -
                    ((roundedPhase >> BATTLE_ROTATING_PARTICLE_PHASE_SHIFT) <<
                     BATTLE_ROTATING_PARTICLE_PHASE_SHIFT) +
                    trailIndex * BATTLE_ROTATING_PARTICLE_PHASE_STEP;

                child->slot.trailHead.orbitRadius = scale;

                do {
                    sourceTaskIndex = 0;

                    while (sourceTaskIndex < BATTLE_MODEL_EFFECT_TASK_CAPACITY) {
                        if (&child->slot == &g_battleModelEffectTaskStorage.slots[sourceTaskIndex]) {
                            break;
                        }

                        sourceTaskIndex++;
                    }

                    child = AllocateAndAppendBattleTask(
                        &g_battleModelEffectTaskPool,
                        RenderAndUpdateBattleSpriteTrailSegment
                    );

                    child->slot.trail.segmentIndex = segmentIndex;
                    segmentIndex++;

                    uninitializedSpriteFrame = -1;
                    child->slot.trail.positionAndFrame.pad = uninitializedSpriteFrame;
                    child->slot.trail.previousPositionAndFrame.pad = uninitializedSpriteFrame;

                    child->slot.trail.frameIndex = 0;
                    child->slot.trail.sourceTaskIndex = sourceTaskIndex;
                } while (segmentIndex < BATTLE_SPRITE_TRAIL_SEGMENT_COUNT);

                trailIndex++;
            } while (trailIndex < BATTLE_ROTATING_TRAIL_COUNT);
        }
    }

    nextFrame = GetBattleParticleEmitter(taskHeader)->frameIndex + 1;
    GetBattleParticleEmitter(taskHeader)->frameIndex = nextFrame;

    return (s16)nextFrame > BATTLE_ROTATING_PARTICLE_EMITTER_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

typedef struct {
    BattleTaskHeader header;
    u16 framesRemaining;
    s16 delayFrames;
    s16 positionX;
    s16 positionY;
    s16 positionZ;
    s16 animationFrame;
    s16 velocityX;
    s16 velocityY;
    s16 velocityZ;
    s16 lastAnimationFrame;
    s16 scaleY;
    s16 scaleX;
} BattleBurstStreakTask;

static s32 RenderAndUpdateBattleBurstStreak(BattleTaskHeader *taskHeader) {
    BattleBurstStreakTask *streak = (BattleBurstStreakTask *)taskHeader;
    MATRIX transform;
    VECTOR scale;
    VECTOR spriteDirection;
    VECTOR movementDirection;
    VECTOR rotationAxis;
    BattleSpritePrim *sprite;
    s32 rotationAngle;
    s32 nextFramesRemaining;
    BattleBurstStreakTask *movingStreak;

    if (streak->delayFrames > 0) {
        if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
            streak->delayFrames--;
            return BATTLE_TASK_RUNNING;
        }
        return BATTLE_TASK_RUNNING;
    }

    spriteDirection.vx = 0;
    spriteDirection.vy = -ONE;
    spriteDirection.vz = 0;
    movementDirection.vx = streak->velocityX;
    movementDirection.vy = streak->velocityY;
    movementDirection.vz = streak->velocityZ;
    VectorNormal(&movementDirection, &movementDirection);
    rotationAngle = CalculateBattleRotationAxisAndAngle(&spriteDirection, &movementDirection, &rotationAxis);
    BuildBattleAxisAngleRotationMatrix(rotationAngle, &transform, &rotationAxis);

    transform.t[0] = streak->positionX;
    transform.t[1] = streak->positionY;
    transform.t[2] = streak->positionZ;
    scale.vx = streak->scaleX;
    scale.vy = streak->scaleY;
    scale.vz = ONE;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    sprite = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    sprite->anim = GetBattleSpriteAnimationOrDefault(BATTLE_PARTICLE_PATH_SPRITE_ANIM_INDEX);
    sprite->frame = streak->animationFrame;
    sprite->clutRow[0] = BATTLE_PARTICLE_PATH_SPRITE_CLUT_ROW;
    sprite->flags = BATTLE_SPRITE_FLAG_KEEP_CLUT0 | BATTLE_SPRITE_FLAG_NO_ROLL;
    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(
        sprite, GetBattleGraphics()->ot, BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    movingStreak = (BattleBurstStreakTask *)taskHeader;
    movingStreak->positionX += movingStreak->velocityX;
    movingStreak->positionY += movingStreak->velocityY;
    movingStreak->positionZ += movingStreak->velocityZ;
    if (++movingStreak->animationFrame > movingStreak->lastAnimationFrame) {
        movingStreak->animationFrame = 0;
    }
    nextFramesRemaining = movingStreak->framesRemaining - 1;
    movingStreak->framesRemaining = nextFramesRemaining;
    return (s16)nextFramesRemaining <= 0 ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

s32 RenderAndUpdateBattleBurstEmitterGroundRing(BattleTaskHeader *taskHeader) {
    BattleGroundRingTask *ring = GetBattleGroundRingTask(taskHeader);
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;

    rotation.vx = 0;
    rotation.vy = 0;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);

    transform.t[0] = ring->position.vx;
    transform.t[1] = ring->position.vy;
    transform.t[2] = ring->position.vz;
    scale.vx = ring->radialScale;
    scale.vy = ONE;
    scale.vz = ring->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    RenderBattleGroundRing(ring);

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    ring->radialScale += ring->radialScaleStep;
    ring->radialScaleStep -= ring->radialScaleStep / BATTLE_GROUND_RING_DAMPING_DIVISOR;
    return ++GetBattleGroundRingTask(taskHeader)->frameIndex > BATTLE_GROUND_RING_LAST_FRAME ?
            BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

s32 RenderAndUpdateBattleRotatingFlaredCylinder(BattleTaskHeader *taskHeader) {
    BattleMeshParticleTask *particle = (BattleMeshParticleTask *)taskHeader;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;
    BattleEffectPrim *primitive;

    rotation.vx = 0;
    rotation.vy = particle->rotationY;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);
    transform.t[0] = particle->positionX;
    transform.t[1] = particle->positionY;
    transform.t[2] = particle->positionZ;
    scale.vx = particle->radialScale;
    scale.vy = particle->verticalScale;
    scale.vz = particle->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(BATTLE_FLARED_CYLINDER_MESH);
    primitive->clutOverride = BATTLE_FLARED_CYLINDER_CLUT;
    primitive->flags = BATTLE_MESH_DOUBLE_SIDED | BATTLE_MESH_OVERRIDE_CLUT;
    if ((s16)particle->frameIndex >= BATTLE_FLARED_CYLINDER_FADE_START) {
        primitive->farColor.channels.b = 0;
        primitive->farColor.channels.g = 0;
        primitive->farColor.channels.r = 0;
        primitive->depthCue = ((s16)particle->frameIndex - BATTLE_FLARED_CYLINDER_FADE_START) *
            (ONE / (BATTLE_FLARED_CYLINDER_LAST_FRAME - BATTLE_FLARED_CYLINDER_FADE_START));
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(
        primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor
    );
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    particle->rotationY += particle->rotationStep;
    particle->rotationStep -= BATTLE_FLARED_CYLINDER_ROTATION_DECELERATION;
    if (particle->rotationStep <= 0) {
        particle->rotationStep = BATTLE_FLARED_CYLINDER_MIN_ROTATION_STEP;
    }
    particle->radialScale += particle->radialScaleStep;
    particle->radialScaleStep -= particle->radialScaleStep / BATTLE_FLARED_CYLINDER_RADIAL_DAMPING_DIVISOR;
    particle->verticalScale += particle->verticalScaleStep;
    particle->verticalScaleStep -= particle->verticalScaleStep >> BATTLE_FLARED_CYLINDER_HEIGHT_DAMPING_SHIFT;
    return (s16)++GetBattleMeshParticleTask(taskHeader)->frameIndex > BATTLE_FLARED_CYLINDER_LAST_FRAME ?
            BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
}

s32 RenderAndUpdateBattleDelayedFlaredCylinder(BattleTaskHeader *taskHeader) {
    BattleMeshParticleTask *particle = (BattleMeshParticleTask *)taskHeader;
    SVECTOR rotation;
    MATRIX transform;
    VECTOR scale;
    BattleEffectPrim *primitive;
    u32 nextFrame;

    if (particle->delayFrames > 0) {
        if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
            return BATTLE_TASK_RUNNING;
        }
        particle->delayFrames -= 1;
        return BATTLE_TASK_RUNNING;
    }

    rotation.vx = 0;
    rotation.vy = particle->rotationY;
    rotation.vz = 0;
    RotMatrix(&rotation, &transform);

    transform.t[0] = particle->positionX;
    transform.t[1] = particle->positionY;
    transform.t[2] = particle->positionZ;
    scale.vx = particle->radialScale;
    scale.vy = particle->verticalScale;
    scale.vz = particle->radialScale;
    ScaleMatrix(&transform, &scale);
    CompMatrix(&g_battleCameraMatrix, &transform, &transform);
    SetRotMatrix(&transform);
    SetTransMatrix(&transform);

    primitive = AllocateBattleScratchpad(sizeof(BattleEffectPrim));
    primitive->mesh = GetBattleEffectMeshData(BATTLE_DELAYED_CYLINDER_MESH);
    primitive->clutOverride = particle->clut;
    primitive->flags = BATTLE_MESH_BLEND | BATTLE_MESH_DOUBLE_SIDED | BATTLE_MESH_OVERRIDE_CLUT;

    if ((s16)particle->frameIndex >= BATTLE_DELAYED_CYLINDER_FADE_START) {
        primitive->farColor.channels.b = 0;
        primitive->farColor.channels.g = 0;
        primitive->farColor.channels.r = 0;
        primitive->depthCue = ((s16)particle->frameIndex - BATTLE_DELAYED_CYLINDER_FADE_START) *
            (ONE / (BATTLE_DELAYED_CYLINDER_LAST_FRAME - BATTLE_DELAYED_CYLINDER_FADE_START));
        primitive->flags |= BATTLE_MESH_DEPTH_CUE;
    }

    g_battlePacketCursor = EmitBattleEffectPrimitiveStream(primitive, GetBattleGraphics()->ot, BATTLE_MESH_OT_DEPTH_SHIFT, g_battlePacketCursor);
    ReleaseBattleScratchpad(sizeof(BattleEffectPrim));

    if (!(g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED)) {
        particle->radialScale += particle->radialScaleStep;
        particle->verticalScale += particle->verticalScaleStep;
        particle->verticalScaleStep -= particle->verticalScaleStep / BATTLE_DELAYED_CYLINDER_HEIGHT_DAMPING_DIVISOR;
        nextFrame = GetBattleMeshParticleTask(taskHeader)->frameIndex + 1;
        GetBattleMeshParticleTask(taskHeader)->frameIndex = nextFrame;
        return (s16)nextFrame > BATTLE_DELAYED_CYLINDER_LAST_FRAME ? BATTLE_TASK_FINISHED : BATTLE_TASK_RUNNING;
    }
    return BATTLE_TASK_RUNNING;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object16", UpdateBattleFlaredCylinderBurstEmitter);

s32 StartBattleParticleBurstClutRow236(BattleTaskHeader *taskHeader) {
    BattleParticleEmitterTask *emitter = GetBattleParticleEmitter(taskHeader);
    BattleParticleEmitterTask *burst = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, UpdateBattleFlaredCylinderBurstEmitter);

    burst->frameIndex = 0;
    burst->state = 0;
    burst->particleClut = BATTLE_PARTICLE_CLUT_ROW_236;
    burst->source = emitter->source;
    return BATTLE_TASK_FINISHED;
}

s32 StartBattleParticleBurstClutRow241(BattleTaskHeader *taskHeader) {
    BattleParticleEmitterTask *emitter = GetBattleParticleEmitter(taskHeader);
    BattleParticleEmitterTask *burst = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, UpdateBattleFlaredCylinderBurstEmitter);

    burst->frameIndex = 0;
    burst->state = 0;
    burst->particleClut = BATTLE_PARTICLE_CLUT_ROW_241;
    burst->source = emitter->source;
    return BATTLE_TASK_FINISHED;
}

typedef struct {
    BattleTaskHeader header;
    u16 frameIndex;
    u16 unk0E;
    SVECTOR position;
    u32 unk18;
    s16 scale;
    u8 unk1E[6];
} BattleModelPointSparkTask;

static s32 RenderAndUpdateBattleModelPointSpark(BattleTaskHeader *taskHeader) {
    BattleModelPointSparkTask *spark = (BattleModelPointSparkTask *)taskHeader;
    BattleSpritePrim *spritePrimitive;

    SetupBattleEffectSpriteTransform(&spark->position, spark->scale,
                                     -(spark->scale >> BATTLE_BURST_SPARK_VIEW_OFFSET_SHIFT));

    spritePrimitive = AllocateBattleScratchpad(sizeof(BattleSpritePrim));
    spritePrimitive->anim = GetBattleSpriteAnimationOrDefault(BATTLE_BURST_SPARK_ANIMATION_INDEX);
    spritePrimitive->frame = spark->frameIndex;
    spritePrimitive->clutRow[0] = BATTLE_MODEL_POINT_SPARK_CLUT_ROW;
    spritePrimitive->flags = BATTLE_SPRITE_FLAG_KEEP_CLUT0;
    g_battlePacketCursor = RenderBattleSpriteAnimationFrame(spritePrimitive, GetBattleGraphics()->ot,
                                       BATTLE_SPRITE_OT_DEPTH_SHIFT, g_battlePacketCursor);
    ReleaseBattleScratchpad(sizeof(BattleSpritePrim));

    if (g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) {
        return BATTLE_TASK_RUNNING;
    }

    spark->frameIndex++;
    return (spritePrimitive->nextOffset >> BATTLE_BURST_SPARK_EXPIRED_SHIFT) & BATTLE_TASK_FINISHED;
}

/* Both emitters require a loaded, nonempty source skeleton and room for a spark task. */
s32 UpdateStandardBattleModelPointParticleEmitter(BattleTaskHeader *taskHeader) {
    BattleParticleEmitterTask *emitter = (BattleParticleEmitterTask *)taskHeader;
    BattleModelPointSparkTask *spark;
    BattleEffectSlot *source;
    s32 jointCount;
    s32 jointIndex;
    s32 pointAngle;
    s32 nextFrame;

    if ((g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) != 0) {
        return BATTLE_TASK_RUNNING;
    }

    source = emitter->source;
    if ((s16)emitter->frameIndex == 0) {
        GetBattleEntityAnchorMidpoint(source, &emitter->anchorMidpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_POINT_SPARK_START_SOUND_A, 0, &emitter->anchorMidpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_POINT_SPARK_START_SOUND_B, 0, &emitter->anchorMidpoint);
    }

    if ((u32)(emitter->frameIndex - BATTLE_POINT_SPARK_EMISSION_FIRST_FRAME) <
        BATTLE_POINT_SPARK_EMISSION_FRAME_COUNT) {
        jointCount = source->modelAnimation.object.mesh->skeleton->control.fields.jointCount;
        spark = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleModelPointSpark);
        spark->frameIndex = 0;

        jointIndex = rand() % jointCount;
        pointAngle = rand() % BATTLE_POINT_SPARK_ANGLE_RANGE;
        CalculateBattleModelPointWorldPosition(source, jointIndex, pointAngle, &spark->position);
        spark->scale = rand() % BATTLE_POINT_SPARK_SCALE_RANGE + BATTLE_POINT_SPARK_SCALE_BASE;
    }

    nextFrame = emitter->frameIndex + 1;
    emitter->frameIndex = nextFrame;
    return ((s16)nextFrame > BATTLE_POINT_SPARK_EMITTER_LAST_FRAME) * BATTLE_TASK_FINISHED;
}

s32 UpdateLargeBattleModelPointParticleEmitter(BattleTaskHeader *taskHeader) {
    BattleParticleEmitterTask *emitter = (BattleParticleEmitterTask *)taskHeader;
    BattleModelPointSparkTask *spark;
    BattleEffectSlot *source;
    s32 jointCount;
    s32 jointIndex;
    SVECTOR *midpoint;
    s32 nextFrame;

    if ((g_battleStateFlags & BATTLE_STATE_ANIMATION_PAUSED) != 0) {
        return BATTLE_TASK_RUNNING;
    }

    source = emitter->source;
    if ((s16)emitter->frameIndex == 0) {
        midpoint = &emitter->anchorMidpoint;
        GetBattleEntityAnchorMidpoint(source, midpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_POINT_SPARK_START_SOUND_A, 0, midpoint);
        QueueBattleSharedSoundEffectAtPosition(BATTLE_POINT_SPARK_START_SOUND_B, 0, midpoint);
    }

    if ((u32)(emitter->frameIndex - BATTLE_POINT_SPARK_EMISSION_FIRST_FRAME) <
        BATTLE_POINT_SPARK_EMISSION_FRAME_COUNT) {
        jointCount = source->modelAnimation.object.mesh->skeleton->control.fields.jointCount;
        spark = AllocateAndAppendBattleTask(&g_battleModelEffectTaskPool, RenderAndUpdateBattleModelPointSpark);
        spark->frameIndex = 0;

        jointIndex = rand() % jointCount;
        CalculateBattleModelPointWorldPosition(source, jointIndex, rand() % BATTLE_POINT_SPARK_ANGLE_RANGE, &spark->position);
        spark->scale = (rand() % BATTLE_POINT_SPARK_SCALE_RANGE + BATTLE_POINT_SPARK_SCALE_BASE) *
            BATTLE_POINT_SPARK_LARGE_SCALE_MULTIPLIER;
    }

    nextFrame = emitter->frameIndex + 1;
    emitter->frameIndex = nextFrame;
    return ((s16)nextFrame > BATTLE_POINT_SPARK_EMITTER_LAST_FRAME) * BATTLE_TASK_FINISHED;
}

void func_800CEBE4(void) {
}

void SetBattleVibrationSuppressed(s32 suppressed) {
    g_battleVibrationSuppressed = suppressed;
}

s32 NextBattleUiRandom(void) {
    s32 nextState = g_battleUiRandomState * BATTLE_UI_RANDOM_MULTIPLIER + BATTLE_UI_RANDOM_INCREMENT;

    g_battleUiRandomState = nextState % BATTLE_UI_RANDOM_MODULUS;
    return g_battleUiRandomState;
}

s32 NextBattleEffectRandom(void) {
    return NextBattleUiRandom();
}

void SeedBattleUiRandom(s32 seed) {
    g_battleUiRandomState = seed;
}

void EnableBattlePauseReverb(s32 reverbChannelMask) {
    g_battleSoundActiveMaskAndFlags |= BATTLE_SOUND_REVERB_ACTIVE_FLAG;
    enableSoundReverb(reverbChannelMask);
}

void RestoreBattleAudioAfterPause(s32 unusedReverbChannelMask) {
    RestoreBattleSoundGroupsAndVolume();
    g_battleSoundActiveMaskAndFlags &= ~BATTLE_SOUND_REVERB_ACTIVE_FLAG;
}

s32 GetBattleTargetSelectionNumber(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    if (scratch->battleUiMode != BATTLE_UI_MODE_TARGET_SELECTION) {
        return 0;
    }
    if (scratch->selectionIndex >= 0) {
        return scratch->selectionIndex + 1;
    }
    return 0;
}

void SetBattleAtbWaitRequest(s32 requested) {
    BattleUiScratch *scratch;
    u16 flags;

    if (requested) {
        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        flags = scratch->flags.masks.ui | BATTLE_UI_FLAG_ATB_WAIT_REQUEST;
    } else {
        scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
        flags = scratch->flags.masks.ui & ~BATTLE_UI_FLAG_ATB_WAIT_REQUEST;
    }
    scratch->flags.masks.ui = flags;
}

s32 GetBattleEscapeInputCounter(void) {
    return g_battleEscapeInputHoldUpdateCount;
}

s32 IsBattleEscapeInputActive(void) {
    return g_battleEscapeInputHeld;
}

void UpdateBattleEscapeInput(void) {
    s32 escapeInputCounter = g_battleEscapeInputHoldUpdateCount;
    escapeInputCounter += 1;
    g_battleEscapeInputHoldUpdateCount = escapeInputCounter;
    g_battleEscapeInputHeld = 1;
}

void ClearBattleEscapeInput(void) {
    g_battleEscapeInputHoldUpdateCount = 0;
    g_battleEscapeInputHeld = 0;
}

void ClearBattleUiPacketReadyFlag(void) {
    battleUiScratch->frame.fields.packetReady = 0;
}

s32 IsBattleUiPaused(void) {
    const BattleUiScratch *scratch = (const BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    return (scratch->flags.masks.ui & BATTLE_UI_FLAG_PAUSED) != 0;
}

s32 IsBattlePauseHelpSuppressed(void) {
    const BattleUiScratch *scratch = (const BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    return (scratch->flags.masks.ui & BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP) != 0;
}

void ToggleBattleUiPause(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;

    scratch->flags.masks.ui = (scratch->flags.masks.ui ^ BATTLE_UI_FLAG_PAUSED) & ~BATTLE_UI_FLAG_SUPPRESS_PAUSE_HELP;
    battleUiScratch->frame.fields.packetReady = 0;
}

u8 *RenderBattleUiIcon(P_TAG *orderingTable, u8 *packetCursor, s32 x, s32 y) {
    u32 spriteColorCode = battleUiScratch->spriteColorCode;
    u16 iconId = ((const volatile BattleUiScratch *)battleUiScratch)->iconId;
    u16 iconClutOffset = battleUiScratch->iconClutOffset;

    return drawIconClut(orderingTable, (TSPRT *)packetCursor, iconId, x, y, spriteColorCode, iconClutOffset);
}

typedef struct {
    u32 tag;
    u32 drawMode;
    u32 spriteColorCode;
    u32 xy;
    u16 uv;
    u16 clut;
    u32 wh;
} BattleGlyphPacket;

static inline u32 AppendBattleTextGlyph(u32 orderingTableHead, BattleGlyphPacket *packet, s32 glyphIndex, u32 paletteIndex, u32 packedScreenPosition) {
    u32 newOrderingTableHead;

    setlen(packet, BATTLE_GLYPH_PACKET_LENGTH);
    addOtTagFast(packet, orderingTableHead, newOrderingTableHead);
    packet->clut = (paletteIndex << BATTLE_GLYPH_CLUT_ROW_SHIFT) + getClut(TEXT_CLUT_X, TEXT_CLUT_Y);
    packet->drawMode = BATTLE_GLYPH_TPAGE;
    packet->spriteColorCode = ((BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS)->spriteColorCode;
    packet->wh = (TEXT_GLYPH_SIZE << 16) | TEXT_GLYPH_SIZE;
    packet->xy = packedScreenPosition;
    packet->uv = (glyphIndex % TEXT_GLYPHS_PER_ROW | (glyphIndex / TEXT_GLYPHS_PER_ROW) << BATTLE_GLYPH_V_COORD_SHIFT) * TEXT_GLYPH_SIZE;
    return newOrderingTableHead;
}

u8 *DrawBattleGlyphText(P_TAG *orderingTable, u8 *packetCursor, s32 glyphX, s32 glyphY, const u8 *encodedText, s32 paletteIndex) {
    u32 orderingTableHead;
    s32 lineStartX;
    s32 glyphIndex;
    s32 glyphWidth;
    u8 *packedGlyphWidths;
    BattleGlyphPacket *packet = (BattleGlyphPacket *)packetCursor;

    if (encodedText == NULL) {
        return packetCursor;
    }
    packedGlyphWidths = g_fontPackedGlyphWidths;
    getAddrNewFast(orderingTable, orderingTableHead);
    lineStartX = glyphX;
    while (1) {
        glyphIndex = *encodedText;
        encodedText++;
        if (glyphIndex == MSG_NEWLINE) {
            glyphX = lineStartX;
            glyphY += DIALOG_LINE_HEIGHT;
            continue;
        }
        if (glyphIndex < BATTLE_GLYPH_EXTENDED_START) {
            break;
        }
        if (glyphIndex >= BATTLE_GLYPH_FIRST) {
            glyphIndex -= BATTLE_GLYPH_FIRST;
        } else if (glyphIndex < BATTLE_GLYPH_EXTENDED_END) {
            glyphIndex *= BATTLE_GLYPH_BANK_SIZE;
            glyphIndex += *encodedText;
            encodedText++;
            glyphIndex -= BATTLE_GLYPH_BANK_BIAS;
        }
        orderingTableHead = AppendBattleTextGlyph(orderingTableHead, packet, glyphIndex, paletteIndex, ((u32)glyphY << BATTLE_GLYPH_Y_COORD_SHIFT) | (glyphX & BATTLE_GLYPH_X_COORD_MASK));
        packet++;
        glyphWidth = packedGlyphWidths[glyphIndex >> 1];
        if (glyphIndex & 1) {
            glyphWidth >>= BATTLE_GLYPH_HIGH_WIDTH_NIBBLE_SHIFT;
        }
        glyphWidth &= BATTLE_GLYPH_WIDTH_MASK;
        glyphX += glyphWidth;
    }
    setAddrFast(orderingTable, orderingTableHead);
    return (u8 *)packet;
}

u8 *AppendBattleUiDrawAreaRect(P_TAG *orderingTable, u8 *packetCursor, union BattleUiDrawArea *drawArea) {
    DR_AREA *packet = (DR_AREA *)packetCursor;
    u32 savedOrigin;
    u32 savedDimensions;
    u32 drawOrigin;
    s32 width = drawArea->rect.w;
    s32 height = drawArea->rect.h;
    DR_AREA *nextPacket;

    if ((u32)width < BATTLE_DRAW_AREA_MIN_DIMENSION) {
        width = BATTLE_DRAW_AREA_MIN_DIMENSION;
    }
    if ((u32)height < BATTLE_DRAW_AREA_MIN_DIMENSION) {
        height = BATTLE_DRAW_AREA_MIN_DIMENSION;
    }

    drawOrigin = battleUiScratch->drawOrigin.packed;
    savedOrigin = drawArea->packed.origin;
    savedDimensions = drawArea->packed.dimensions;
    drawArea->packed.dimensions = width | ((u32)height << BATTLE_DRAW_AREA_HEIGHT_SHIFT);
    drawOrigin += savedOrigin;
    drawArea->packed.origin = drawOrigin;

    SetDrawArea(packet, &drawArea->rect);
    addPrimFast(orderingTable, packet);
    nextPacket = packet + 1;
    drawArea->packed.origin = savedOrigin;
    drawArea->packed.dimensions = savedDimensions;
    return (u8 *)nextPacket;
}

u8 *AppendBattleUiReducedDrawArea(P_TAG *orderingTable, u8 *packetCursor, union BattleUiDrawArea *drawArea) {
    u32 savedDimensions = drawArea->packed.dimensions;

    drawArea->rect.w -= BATTLE_UI_DRAW_AREA_SHRINK;
    drawArea->rect.h -= BATTLE_UI_DRAW_AREA_SHRINK;
    packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, drawArea);
    drawArea->packed.dimensions = savedDimensions;
    return packetCursor;
}

void ScaleBattleWindowRectForTransition(s32 transitionProgress, const union BattleUiDrawArea *windowRect,
                                        union BattleUiDrawArea *animatedRect) {
    s32 absoluteProgress;
    s32 width;
    s32 height;
    s32 scaleFactor;
    u32 origin;

    absoluteProgress = __builtin_abs(transitionProgress);
    if (absoluteProgress == BATTLE_WINDOW_TRANSITION_COMPLETE) {
        origin = windowRect->packed.origin;
        width = windowRect->packed.dimensions;
        animatedRect->packed.origin = origin;
        animatedRect->packed.dimensions = width;
        return;
    }

    origin = windowRect->packed.origin;
    width = windowRect->rect.w;
    height = windowRect->rect.h;
    if (transitionProgress > 0) {
        scaleFactor = g_animCurveFadeIn[transitionProgress >> BATTLE_WINDOW_ANIMATION_CURVE_SHIFT];
        scaleFactor = BATTLE_WINDOW_ANIMATION_SCALE - scaleFactor;
    } else {
        scaleFactor = g_animCurveFadeOut[absoluteProgress / BATTLE_WINDOW_ANIMATION_SCALE];
    }

    width = (u32)(scaleFactor * width) >> BATTLE_WINDOW_ANIMATION_CURVE_SHIFT;
    height = (u32)(scaleFactor * height) >> BATTLE_WINDOW_ANIMATION_CURVE_SHIFT;
    animatedRect->packed.origin = origin;
    animatedRect->rect.w = width;
    animatedRect->rect.h = height;
}

u8 *AppendBattleUiWindow(P_TAG *orderingTable, u8 *packetCursor, RECT *rect, s32 backgroundOffset) {
    DR_AREA *nextPacket;

    nextPacket = DrawWindowFrame(orderingTable, (DR_AREA *)packetCursor, rect, battleUiScratch->spriteColorCode);
    return (u8 *)DrawWindowTexturedBackground(orderingTable, nextPacket, rect, battleUiScratch->spriteColorCode, backgroundOffset);
}

u8 *AppendAnimatedBattleUiWindow(P_TAG *orderingTable, u8 *packetCursor, s32 transitionProgress, s32 windowIconId) {
    union BattleUiDrawArea *window;
    union BattleUiDrawArea *animatedWindow;
    s32 needsClipping;
    u8 backgroundOffset;
    DR_AREA *backgroundPacket;

    window = &battleUiScratch->workRect;
    animatedWindow = &battleUiScratch->clipRect;
    backgroundOffset = battleUiScratch->frame.fields.windowBackgroundOffset;
    ScaleBattleWindowRectForTransition(transitionProgress, window, animatedWindow);
    needsClipping = transitionProgress < BATTLE_WINDOW_TRANSITION_COMPLETE;
    transitionProgress = needsClipping;

    if (transitionProgress) {
        packetCursor = AppendBattleUiReducedDrawArea(orderingTable, packetCursor, animatedWindow);
    }

    if (windowIconId != 0) {
        s32 iconX = window->rect.x;
        s32 iconY = window->rect.y;

        battleUiScratch->iconClutOffset = 0;
        battleUiScratch->iconId = windowIconId;
        packetCursor = RenderBattleUiIcon(orderingTable, packetCursor, iconX, iconY);
    }

    backgroundPacket = DrawWindowFrame(orderingTable, (DR_AREA *)packetCursor, &animatedWindow->rect,
                                     battleUiScratch->spriteColorCode);
    packetCursor = (u8 *)DrawWindowTexturedBackground(orderingTable, backgroundPacket, &window->rect,
                                      battleUiScratch->spriteColorCode, backgroundOffset);
    if (transitionProgress) {
        packetCursor = AppendBattleUiDrawAreaRect(orderingTable, packetCursor, animatedWindow);
    }

    ExpandBattleHudNameClipBounds(&battleUiScratch->clipRect.rect);
    return packetCursor;
}

u8 *AddBattleDrawAreaPacket(P_TAG *orderingTable, u8 *packetCursor) {
    DR_AREA *drawAreaPacket = (DR_AREA *)packetCursor;
    u32 drawAreaTopLeft = battleUiScratch->drawAreaTopLeft;
    u32 drawAreaBottomRight = battleUiScratch->drawAreaBottomRight;

    setlen(drawAreaPacket, BATTLE_DRAW_AREA_PACKET_LENGTH);
    drawAreaPacket->code[0] = drawAreaTopLeft;
    drawAreaPacket->code[1] = drawAreaBottomRight;
    addPrimFast(orderingTable, drawAreaPacket);
    return (u8 *)(drawAreaPacket + 1);
}

u8 *AppendBattleUiUpperDrawAreaPacket(P_TAG *orderingTable, u8 *packetCursor) {
    DR_AREA *drawAreaPacket = (DR_AREA *)packetCursor;
    s32 bottomOffset = BATTLE_UPPER_DRAW_AREA_BOTTOM_OFFSET;
    u32 drawAreaBottomRight = battleUiScratch->drawAreaBottomRight;
    u32 drawAreaTopLeft = battleUiScratch->drawAreaTopLeft;

    setlen(drawAreaPacket, BATTLE_DRAW_AREA_PACKET_LENGTH);
    drawAreaBottomRight += bottomOffset;
    drawAreaPacket->code[0] = drawAreaTopLeft;
    drawAreaPacket->code[1] = drawAreaBottomRight;
    addPrimFast(orderingTable, drawAreaPacket);
    return (u8 *)(drawAreaPacket + 1);
}

void ClearBattleCursorOverlapFlags(void) {
    BattleUiScratch *scratch = (BattleUiScratch *)BATTLE_UI_SCRATCH_ADDRESS;
    BattleUiCursor *cursor;
    s32 remainingCursors;

    if (battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_REDRAW_PREVIOUS_FRAME) {
        KEEP_ALIVE(battleUiScratch);
        remainingCursors = BATTLE_UI_CURSOR_COUNT;
        cursor = &scratch->cursors[BATTLE_UI_CURSOR_INDEX_PRIMARY];
        for (;;) {
            if (cursor->layer == 0) {
                cursor->overlapFlags = 0;
            }
            if (--remainingCursors <= 0) {
                break;
            }
            cursor--;
        }
    }
}

void UpdateBattleUiAndAtbLogic(void) {
    s32 updateUiTasks;

    if (IsBattlePaused() == 0) {
        ProcessBattleUiCommandQueue();

        updateUiTasks = battleUiScratch->flags.masks.ui & BATTLE_UI_FLAG_TASKS_ENABLED;

        battleUiScratch->flags.masks.window = 0;

        if (updateUiTasks) {
            RunBattleUiTaskUpdateCallbacks();
        }

        UpdateBattleAtbLogic();
    }
}

u32 GetBattleLastDisplayVSync(void) {
    return g_battleLastDisplayVSync;
}

void SetBattlePendingDisplayEnv(DISPENV *displayEnv) {
    g_battlePendingDisplayEnv = displayEnv;
}

DISPENV *GetBattlePendingDisplayEnv(void) {
    return g_battlePendingDisplayEnv;
}

void SetBattleUiDrawEnv(DRAWENV *drawEnv) {
    g_battleUiDrawEnv = drawEnv;
}

u8 *AppendBattleUiDrawEnvironmentPackets(P_TAG *orderingTable, u8 *packetCursor, u32 drawX, u32 drawY) {
    DR_TWIN *textureWindowPacket = (DR_TWIN *)packetCursor;
    DR_OFFSET *drawOffsetPacket;
    DR_AREA *drawAreaPacket;

    setTexWindowOff(textureWindowPacket);
    addPrimFast(orderingTable, textureWindowPacket);
    packetCursor = (u8 *)&textureWindowPacket[1];

    drawOffsetPacket = (DR_OFFSET *)packetCursor;
    setlen(drawOffsetPacket, BATTLE_DRAW_AREA_PACKET_LENGTH);
    drawOffsetPacket->code[0] = ((drawY & BATTLE_UI_DRAW_OFFSET_MASK) << BATTLE_UI_DRAW_OFFSET_Y_SHIFT) |
                                BATTLE_UI_DRAW_OFFSET_COMMAND | (drawX & BATTLE_UI_DRAW_OFFSET_MASK);
    drawOffsetPacket->code[1] = 0;
    addPrimFast(orderingTable, drawOffsetPacket);
    packetCursor = (u8 *)&drawOffsetPacket[1];

    drawAreaPacket = (DR_AREA *)packetCursor;
    setlen(drawAreaPacket, BATTLE_DRAW_AREA_PACKET_LENGTH);
    drawAreaPacket->code[0] = ((drawY & BATTLE_UI_DRAW_AREA_MASK) << BATTLE_DRAW_AREA_Y_SHIFT) |
                              BATTLE_UI_DRAW_AREA_TOP_LEFT | (drawX & BATTLE_UI_DRAW_AREA_MASK);
    drawAreaPacket->code[1] =
        (((drawY + BATTLE_UI_DRAW_AREA_HEIGHT - 1) & BATTLE_UI_DRAW_AREA_MASK) << BATTLE_DRAW_AREA_Y_SHIFT) |
        BATTLE_UI_DRAW_AREA_BOTTOM_RIGHT | ((drawX + BATTLE_UI_DRAW_AREA_WIDTH - 1) & BATTLE_UI_DRAW_AREA_MASK);
    addPrimFast(orderingTable, drawAreaPacket);
    return (u8 *)&drawAreaPacket[1];
}

void SetBattleUiSpriteColorCode(u32 colorValue) {
    u32 packedColorCode;
    u32 shiftedColorAndCommand;

    packedColorCode = colorValue << 16;
    shiftedColorAndCommand = colorValue << 8;
    shiftedColorAndCommand |= SPRT_CODE;
    packedColorCode |= shiftedColorAndCommand;
    packedColorCode |= colorValue;

    battleUiScratch->spriteColorCode = packedColorCode;
}

u8 *RestoreBattlePartyHudRowStrips(P_TAG *orderingTable, u8 *packetCursor, s32 stripOffsetX, s32 copyWidth) {
    DR_MOVE *packet = (DR_MOVE *)packetCursor;
    u32 *orderingTableWords = (u32 *)orderingTable;
    s32 rowBaseY;
    s32 partyRowIndex;
    s32 stripY;
    u32 topStripSize;
    u32 bottomStripSize;
    u16 destinationX;

    if (battleUiScratch->frame.fields.frameAdvanced != 0) {
        return packetCursor;
    }

    orderingTableWords--;

    rowBaseY = BATTLE_HUD_ROW_BASE_Y;
    partyRowIndex = 0;

    destinationX = battleUiScratch->drawOrigin.offset.x + (stripOffsetX + BATTLE_HUD_HP_AND_GAUGE_LEFT);

    do {
        stripY = (partyRowIndex * BATTLE_HUD_ROW_HEIGHT) + rowBaseY;

        if (copyWidth <= 0) {
            setlen(packet, 0);
        } else {
            setlen(packet, GPU_MOVE_PACKET_WORDS);
        }

        packet->code[0] = GPU_COMMAND_CLEAR_TEXTURE_CACHE;
        packet->code[1] = GPU_COMMAND_VRAM_TO_VRAM;
        packet->code[2] = (u16)stripOffsetX | (BATTLE_HUD_CACHE_SOURCE_Y << 16);

        topStripSize = (u16)copyWidth | (BATTLE_HUD_CACHE_TOP_HEIGHT << 16);

        packet->code[3] = destinationX | (stripY << 16);
        packet->code[4] = topStripSize;

        addPrimFast(orderingTableWords, packet);

        packet++;
        stripOffsetX += BATTLE_HUD_CACHE_STRIP_STRIDE;
        stripY += BATTLE_HUD_CACHE_TOP_HEIGHT;

        if (copyWidth <= 0) {
            setlen(packet, 0);
        } else {
            setlen(packet, GPU_MOVE_PACKET_WORDS);
        }

        packet->code[0] = GPU_COMMAND_CLEAR_TEXTURE_CACHE;
        packet->code[1] = GPU_COMMAND_VRAM_TO_VRAM;
        packet->code[2] = (u16)stripOffsetX | (BATTLE_HUD_CACHE_SOURCE_Y << 16);

        bottomStripSize = (u16)copyWidth | (BATTLE_HUD_CACHE_BOTTOM_HEIGHT << 16);

        packet->code[3] = destinationX | (stripY << 16);
        packet->code[4] = bottomStripSize;

        addPrimFast(orderingTableWords, packet);

        packet++;
        stripOffsetX += BATTLE_HUD_CACHE_STRIP_STRIDE;

        partyRowIndex++;
    } while (partyRowIndex < BATTLE_PARTY_SLOT_COUNT);

    return (u8 *)packet;
}

INCLUDE_ASM("asm/ovl/battle/nonmatchings/bc_object16", RenderBattleUiFrame);
