#ifndef BATTLE_BC_OBJECT15_H
#define BATTLE_BC_OBJECT15_H

#include "common.h"
#include "psxsdk/libgte.h"
#include "battle/bc_object9.h"

enum {
    BATTLE_SPRITE_ANCHOR_GROUND_LEVEL = -0x8000
};

enum {
    BATTLE_MODEL_STATUS_INDEX_POISON = 5,
    BATTLE_MODEL_STATUS_INDEX_DARKNESS = 6,
    BATTLE_MODEL_STATUS_INDEX_SILENCE = 7,
    BATTLE_MODEL_STATUS_INDEX_BERSERK = 8,
    BATTLE_MODEL_STATUS_INDEX_SLEEP = 12
};

enum {
    BATTLE_PARTICLE_PATH_SPRITE_ANIM_INDEX = 6,
    BATTLE_PARTICLE_PATH_SPRITE_CLUT_ROW = 4,
    BATTLE_SPRITE_OT_DEPTH_SHIFT = 2,
    BATTLE_MODEL_EFFECT_TASK_CAPACITY = 100
};

enum {
    BATTLE_ATTACHMENT_CONTROL_POINT_COUNT = 5,
    BATTLE_ATTACHMENT_PATH_POINT_COUNT = 64,
    BATTLE_ATTACHMENT_FLIGHT_FIRST_SLOT = 50
};

struct BattleEffectSlot;

typedef struct {
    u8 spriteEffectId;
    u8 rotation;
    u8 scaleAndMirror;
    u8 clutOverride;
} BattleSpriteEffectParams;

typedef union {
    u32 packedValue;
    BattleSpriteEffectParams fields;
} BattleSpritePackedParameters;

void SpawnBattleSpriteAnimAtLocalOffset(
    struct BattleEffectSlot *source,
    const SVECTOR *localOffset,
    const BattleSpritePackedParameters *parameters
);
void SpawnBattleSpriteAnimAtBone(
    struct BattleEffectSlot *source,
    s16 boneSelector,
    s16 bonePositionFactorAndFlags,
    const BattleSpritePackedParameters *parameters
);
void SpawnBattleSpriteAnimAtPosition(
    const SVECTOR *worldPosition,
    const BattleSpritePackedParameters *parameters
);
void SpawnBattleSpriteAnimAtEntityMidpoint(
    struct BattleEffectSlot *source,
    const BattleSpritePackedParameters *parameters
);
void SpawnScaledBattleSpriteAnimAtBone(
    struct BattleEffectSlot *source,
    s16 boneSelector,
    s16 bonePositionFactorAndFlags,
    u32 fixedScale,
    s32 spriteEffectId
);
void SpawnScaledBattleSpriteAnimAtPosition(
    const SVECTOR *worldPosition,
    u32 fixedScale,
    s32 spriteEffectId
);
void SpawnDefaultBattleSpriteAnimAtEntityMidpoint(
    struct BattleEffectSlot *source,
    s32 spriteEffectId
);

s32 UpdateBattleModelStatusSprite(struct BattleEffectSlot *slot, s32 modelFlagIndex, s32 currentFrame);

typedef struct BattleParticleEmitterTask {
    BattleTaskHeader header;
    u16 frameIndex;
    u16 state;
    SVECTOR anchorMidpoint;
    u32 unk18;
    u16 particleClut;
    u16 unk1E;
    struct BattleEffectSlot *source;
} BattleParticleEmitterTask;

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    s16 segmentIndex;
    SVECTOR positionAndFrame;
    SVECTOR previousPositionAndFrame;
    s16 sourceTaskIndex;
} BattleSpriteTrailTask;

typedef struct {
    BattleTaskHeader header;
    s16 frameIndex;
    s16 animationTick;
    s16 centerOrVelocityX;
    s16 centerOrVelocityY;
    s16 centerOrVelocityZ;
    s16 verticalStep;
    SVECTOR previousPositionAndFrame;
    s16 orbitAngle;
    s16 orbitRadius;
} BattleSpriteTrailHeadTask;

union BattleModelEffectTaskSlot {
    BattleTaskHeader header;
    BattleParticleEmitterTask emitter;
    BattleSpriteTrailTask trail;
    BattleSpriteTrailHeadTask trailHead;
};

typedef struct {
    s32 targetSlotIndex;
    s32 actorSlotIndex;
    SVECTOR targetMidpoint;
    SVECTOR actorAnchor;
    SVECTOR controlPoints[BATTLE_ATTACHMENT_CONTROL_POINT_COUNT];
    SVECTOR pathPoints[BATTLE_ATTACHMENT_PATH_POINT_COUNT];
} BattleAttachmentFlight;

/* The attachment flight workspace reuses model-effect task slots 50 through 65. */
union BattleModelEffectTaskStorage {
    union BattleModelEffectTaskSlot slots[BATTLE_MODEL_EFFECT_TASK_CAPACITY];
    struct {
        union BattleModelEffectTaskSlot precedingSlots[BATTLE_ATTACHMENT_FLIGHT_FIRST_SLOT];
        BattleAttachmentFlight flight;
    } attachment;
};

extern union BattleModelEffectTaskStorage g_battleModelEffectTaskStorage;

extern struct BattleTaskPool g_battleModelEffectTaskPool;
struct BattleTaskPool *InitializeBattleModelEffectTaskPool(void);
void StartBattleModelParticleEmitter(struct BattleEffectSlot *slot, s32 emitterIndex);

/**
 * @file
 * @brief Battle sprite primitives: animated sprite sets drawn from a table.
 */

typedef struct {
    u8 data[3];
    s8 callbackIndex;
} BattleSpriteEffectHeader;

/**
 * @brief A sprite animation: a CLUT row table, then the frames as byte offsets
 *        from the start of the animation resource. Each frame is a sprite count followed by the
 *        sprites; bit 31 of the count is a flag the renderer carries into
 *        @ref BattleSpritePrim::flags.
 */
typedef struct {
    /* 0x00 */ BattleSpriteEffectHeader header;
    /* 0x04 */ u8 clutRow[4];      /**< Default for @ref BattleSpritePrim::clutRow. */
    /* 0x08 */ u16 frameCount;
    /* 0x0A */ u16 offsets[1];     /**< Byte offsets from this resource base, one per frame plus a terminator. */
} BattleSpriteAnim;

/**
 * @brief One sprite of a frame. The first two words are laid out exactly as a
 *        POLY_FT4's colour word and first texture word, and are copied as such.
 */
typedef struct {
    union {
        u32 packed;
        struct {
            u8 width;
            u8 shade;
            u8 height;
            u8 code;
        } fields;
    } sizeShadeAndCode;
    union {
        u32 packed;
        struct {
            u8 u, v;
            u16 clut;
        } fields;
    } texture;
    /* 0x08 */ s16 x;              /**< Top-left corner in pixels, in the set's frame. */
    /* 0x0A */ s16 y;
    /* 0x0C */ s16 angle;
    /* 0x0E */ s16 flags;          /**< Texture page, transform enable, CLUT row select. */
    /* 0x10 */ s16 scaleX;         /**< ONE is unscaled. */
    /* 0x12 */ s16 scaleY;
} BattleSprite; /* 0x14 */

typedef union {
    POLY_FT4 quad;
    struct {
        u32 tag;
        u32 colorCode;
        u32 firstPosition;
        u32 uvClut;
    } words;
} BattleSpriteQuadPacket;

typedef union {
    SPRT sprite;
    struct {
        u32 tag;
        u32 colorCode;
        u32 position;
        u32 uvClut;
    } words;
} BattleSpriteRectanglePacket;

typedef struct {
    s32 spriteCount;
    BattleSprite sprites[1];
} BattleSpriteFrame;

static inline BattleSpriteFrame *GetBattleSpriteAnimationFrame(BattleSpriteAnim *animation, u16 frameOffset) {
    u8 *resourceData = (u8 *)animation;

    return (BattleSpriteFrame *)&resourceData[frameOffset];
}

/* Retail uses the same cursor for the frame header, then its first sprite. */
typedef union {
    BattleSpriteFrame *frame;
    BattleSprite *sprites;
} BattleSpriteFrameCursor;

/** @brief @ref BattleSprite::sizeShadeAndCode -- the sprite is drawn semi-transparent. */
#define BATTLE_SPRITE_CODE_BLEND 0x2

/** @brief @ref BattleSprite::flags bits 0-8: the texture page. */
#define BATTLE_SPRITE_TPAGE_MASK 0x1FF
/** @brief @ref BattleSprite::flags bits 10-11: the sprite carries its own angle and scale. */
#define BATTLE_SPRITE_TRANSFORMED 0xC00
/** @brief @ref BattleSprite::flags bits 12-15: which @ref BattleSpritePrim::clutRow it uses. */
#define BATTLE_SPRITE_CLUT_ROW_SHIFT 12

/** @brief Bit 31 of a frame's sprite count: draw the set additively. */
#define BATTLE_SPRITE_COUNT_FLAG 0x80000000
/** @brief Colour a packet is reset to unless it keeps its own: mid grey, code clear. */
#define BATTLE_SPRITE_COLOUR_DEFAULT 0x808080

/** @brief @ref BattleSpritePrim::flags -- roll the sprites by @c angle. */
#define BATTLE_SPRITE_FLAG_ROTATE 0x1
/** @brief @ref BattleSpritePrim::flags -- scale the sprites by @c scale. */
#define BATTLE_SPRITE_FLAG_SCALE 0x2
/** @brief @ref BattleSpritePrim::flags -- keep @c colour; otherwise it is reset to mid grey. */
#define BATTLE_SPRITE_FLAG_COLOUR 0x4
/** @brief @ref BattleSpritePrim::flags -- keep the right and bottom texture edges one texel in. */
#define BATTLE_SPRITE_FLAG_UV_INSET 0x8
/** @brief @ref BattleSpritePrim::flags -- keep @c clutRow[0..3]; otherwise each comes from the animation. */
#define BATTLE_SPRITE_FLAG_KEEP_CLUT0 0x10
#define BATTLE_SPRITE_FLAG_KEEP_CLUT1 0x20
#define BATTLE_SPRITE_FLAG_KEEP_CLUT2 0x40
#define BATTLE_SPRITE_FLAG_KEEP_CLUT3 0x80
/** @brief @ref BattleSpritePrim::flags -- the frame's count word carried @ref BATTLE_SPRITE_COUNT_FLAG. */
#define BATTLE_SPRITE_FLAG_ADDITIVE 0x100
/** @brief @ref BattleSpritePrim::flags -- skip the default roll by @ref g_battleCameraRoll. */
#define BATTLE_SPRITE_FLAG_NO_ROLL 0x200

/**
 * @brief The packet an animated sprite set is drawn from; taken from the battle
 *        scratch stack for the call.
 *
 * The caller fills @c anim, @c frame, @c flags and, when it keeps them,
 * @c colour and @c clutRow, and loads the GTE matrices the sprites are placed
 * through; @ref RenderBattleSpriteAnimationFrame fills the rest.
 */
typedef struct {
    /* 0x00 */ BattleSpriteAnim *anim;
    /* 0x04 */ u16 frame;
    /* 0x06 */ u8 pad006[0x8 - 0x6];
    /* 0x08 */ s32 angle;
    /* 0x0C */ VECTOR scale;       /**< @c vz is forced to ONE. */
    /* 0x1C */ union {
        u32 packed;
        CVECTOR channels;
    } colour;
    /* 0x20 */ u8 clutRow[4];      /**< CLUT row offset for each sprite CLUT row select. */
    /* 0x24 */ u16 flags;          /**< See @c BATTLE_SPRITE_FLAG_*. */
    /* 0x26 */ u16 frameCount;
    /* 0x28 */ u16 nextOffset;     /**< Offset of the frame after the one drawn. */
    /* 0x2A */ u8 pad02A[0x2C - 0x2A];
    /* 0x2C */ BattleSpriteFrameCursor frameCursor;
    /* 0x30 */ s32 spriteCount;
    /* 0x34 */ u8 pad034[0x3C - 0x34];
    /* 0x3C */ s32 otz;            /**< Depth of the set; -1 until its first sprite is projected. */
    /* 0x40 */ u32 gteFlag;
    /* 0x44 */ SVECTOR corners[4]; /**< The sprite being placed, before its matrix. */
    /* 0x64 */ MATRIX m;           /**< The sprite's own rotation, scale and position, composed onto @c mtx. */
    /* 0x84 */ MATRIX mtx;         /**< The GTE's rotation and translation on entry, rolled and scaled. */
    /* 0xA4 */ s32 cos;            /**< rcos/rsin of @c lastAngle, so a run of equal angles costs one pair. */
    /* 0xA8 */ s32 sin;
    /* 0xAC */ s32 lastAngle;
    /* 0xB0 */ s32 uvInset;        /**< 1 to keep the right and bottom texture edges one texel in. */
} BattleSpritePrim; /* 0xB4 */

/**
 * @brief The animation at @p spriteEffectId of the battle's table.
 * @return That animation if its callback index is zero, otherwise the first entry.
 */
BattleSpriteAnim *GetBattleSpriteAnimationOrDefault(s32 spriteEffectId);

/** Load the GTE matrices and return the sprite transform matrix. */
MATRIX *SetupBattleEffectSpriteTransform(SVECTOR *position, s32 scale, s32 viewOffset);

/**
 * @brief Draw one frame of a sprite animation into @p orderingTable.
 * @param depthShift Shift from the set's averaged depth to its ordering-table index.
 * @return The prim buffer cursor past the sprites emitted.
 */
u8 *RenderBattleSpriteAnimationFrame(BattleSpritePrim *primitive, u32 *orderingTable, s32 depthShift, u8 *packetCursor);

#endif /* BATTLE_BC_OBJECT15_H */
