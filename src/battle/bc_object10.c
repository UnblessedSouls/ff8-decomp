#include "common.h"
#include "snd_init.h"
#include "tim.h"
#include "battle/bc_object9.h"
#include "character.h"
#include "cpu.h"
#include "battle.h"
#include "ui/icon.h"
#include "battle/bc_object10.h"
#include "battle/bc_object14.h"
#include "battle/bc_object1.h"
#include "battle/bc_object11.h"
#include "battle/bc_object13.h"
#include "battle/bc_object16.h"
#include "battle/bc_object17.h"
#include "battle/bc_object12.h"
#include "psxsdk/libapi.h"
#include "psxsdk/libetc.h"

/**
 * @file bc_object10.c
 * @brief Battle stage and camera tasks, action queues, screen fades, model resources.
 */

enum {
    BATTLE_ACTION_QUEUE_ENTRY_FREE = 0,
    BATTLE_ACTION_QUEUE_NODE_FREE = 0,
    BATTLE_ACTION_QUEUE_SENTINEL_RESERVED = 1
};

enum {
    BATTLE_ACTION_QUEUE_CAPACITY = 30,
    BATTLE_ACTION_QUEUE_TASK_CAPACITY = 4
};

enum {
    BATTLE_SCREEN_FADE_NEUTRAL_BRIGHTNESS = 128,
    BATTLE_SCREEN_FADE_MAX_BRIGHTNESS = 255
};

enum {
    BATTLE_ESCAPE_WAIT_FOR_ANIMATIONS,
    BATTLE_ESCAPE_EXPAND_PACKET_BUFFER,
    BATTLE_ESCAPE_START_SCRIPTS
};

enum {
    BATTLE_ESCAPE_EXCLUDED_MODEL_FLAGS = BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK | BATTLE_MODEL_FLAG_SLEEP,
    BATTLE_SFX_ID_ESCAPE = 0x15,
    BATTLE_ANIMATION_SCRIPT_ESCAPE = 0x11
};

enum {
    BATTLE_VICTORY_REQUEST_ARCHIVE,
    BATTLE_VICTORY_WAIT_FOR_ARCHIVE,
    BATTLE_VICTORY_START_MUSIC_LOAD,
    BATTLE_VICTORY_WAIT_FOR_MUSIC
};

enum {
    BATTLE_VICTORY_MUSIC_SECTION = 0,
    BATTLE_VICTORY_CAMERA_SECTION = 1,
    BATTLE_VICTORY_CHARACTER_COUNT = 6,
    BATTLE_VICTORY_SECTION_COUNT = BATTLE_VICTORY_CHARACTER_COUNT + 2,
    BATTLE_VICTORY_RESOURCE_INDEX = 0x2FE,
    BATTLE_ARCHIVE_LOAD_BUFFER_SIZE = 0x60000,
    BATTLE_VICTORY_MODEL_SCRIPT_ID = 0x12,
    BATTLE_VICTORY_MUSIC_FADE_DURATION = 3,
    BATTLE_VICTORY_MUSIC_IMMEDIATE = 0,
    BATTLE_VICTORY_MUSIC_VOLUME = 0x7F
};

enum {
    BATTLE_C0M127_ENTITY_DATA,
    BATTLE_C0M127_ENEMY_AI,
    BATTLE_C0M127_END,
    BATTLE_C0M127_OFFSET_COUNT
};

enum BattleModelSoundTextureSection {
    BATTLE_MODEL_SECTION_SOUND_BANK = 0,
    BATTLE_MODEL_SECTION_TEXTURES = 1,
    BATTLE_MODEL_SOUND_TEXTURE_SECTION_COUNT = 2
};

enum {
    BATTLE_PARTY_WEAPON_MESH_INDEX = 1
};

enum {
    BATTLE_QUEUE_ENTITY_COMMAND_MIN_ID = 0x65,
    BATTLE_QUEUE_ENTITY_COMMAND_MAX_ID = BATTLE_QUEUE_COMMAND_UPDATE_BATTLE_STATUS,
    BATTLE_MODEL_ACTION_READY_FLAG_INDEX = 0x17,
    BATTLE_MODEL_ESCAPE_STANCE_FLAG_INDEX = 0x18,
    BATTLE_MODEL_FLAG_ESCAPE_STANCE = 1 << BATTLE_MODEL_ESCAPE_STANCE_FLAG_INDEX,
    BATTLE_ANIMATION_SCRIPT_KO = 3
};

enum {
    BATTLE_DIRECTION_NORMALIZATION_LIMIT = 10000
};

enum {
    BATTLE_TEMPORARY_STATUS_BIT_COUNT = 32,
    BATTLE_STATUS_MODEL_FLAG_UNMAPPED = 0xFF
};

enum {
    BATTLE_PARTY_MODEL_TEXTURE_SLOTS = 2,
    BATTLE_MODEL_PALETTE_BACKUP_COUNT = BATTLE_PARTY_SLOT_COUNT * BATTLE_PARTY_MODEL_TEXTURE_SLOTS,
    BATTLE_MODEL_PALETTE_ROW_COLORS = 256,
    BATTLE_MODEL_PALETTE_SIZE = BATTLE_MODEL_PALETTE_ROW_COLORS * sizeof(u16),
    BATTLE_MODEL_CLUT_BASE_Y = 0xE0,
    BATTLE_PARTY_PALETTE_COLORS = BATTLE_PARTY_MODEL_TEXTURE_SLOTS * BATTLE_MODEL_PALETTE_ROW_COLORS,
    BATTLE_PALETTE_CHANNEL_MASK = 0x1F,
    BATTLE_PALETTE_GREEN_SHIFT = 5,
    BATTLE_PALETTE_BLUE_SHIFT = 10,
    BATTLE_PALETTE_DOUBLE_GREEN_MASK = BATTLE_PALETTE_CHANNEL_MASK << 1,
    BATTLE_PALETTE_STP = 0x8000,
    BATTLE_PETRIFY_GRAY_DIVISOR = 5,
    BATTLE_PETRIFY_GRAY_BIAS = 5,
    BATTLE_ZOMBIE_INTENSITY_SHIFT = 12,
    BATTLE_ZOMBIE_INTENSITY_MAX = 4 * BATTLE_PALETTE_CHANNEL_MASK,
    BATTLE_ZOMBIE_GREEN_SCALE = 25,
    BATTLE_ZOMBIE_BLUE_SCALE = 10
};

enum {
    BATTLE_LINKED_MODEL_FLAGS_PRESERVE_DEFAULT = 0x021E35F0,
    BATTLE_LINKED_MODEL_FLAGS_PRESERVE_EXTENDED_SYNC = 0x000831E0,
};

enum {
    BATTLE_EXISTING_MODEL_FLAGS_PRESERVE_MASK = 0x01800000
};

enum {
    BATTLE_STATE_FLAG_SUPPRESS_STATUS_OVERLAYS = 0x400
};

enum {
    BATTLE_MODEL_STATUS_INDEX_FLOAT = 9,
    BATTLE_MODEL_STATUS_INDEX_ZOMBIE = 10,
    BATTLE_MODEL_STATUS_INDEX_CONFUSE = 11,
    BATTLE_MODEL_STATUS_INDEX_AURA = 17,
    BATTLE_MODEL_STATUS_INDEX_CURSE = 18,
    BATTLE_MODEL_STATUS_INDEX_VIT_ZERO = 25,
    BATTLE_MODEL_FLAG_BACK_ATTACK = 0x00000004,
    BATTLE_MODEL_FLAG_DARKNESS = 1 << BATTLE_MODEL_STATUS_INDEX_DARKNESS,
    BATTLE_MODEL_FLAG_SILENCE = 1 << BATTLE_MODEL_STATUS_INDEX_SILENCE,
    BATTLE_MODEL_FLAG_BERSERK = 1 << BATTLE_MODEL_STATUS_INDEX_BERSERK,
    BATTLE_MODEL_FLAG_FLOAT = 1 << BATTLE_MODEL_STATUS_INDEX_FLOAT,
    BATTLE_MODEL_FLAG_CONFUSE = 1 << BATTLE_MODEL_STATUS_INDEX_CONFUSE,
    BATTLE_MODEL_FLAG_PETRIFYING = 0x00002000,
    BATTLE_MODEL_FLAG_AURA = 1 << BATTLE_MODEL_STATUS_INDEX_AURA,
    BATTLE_MODEL_FLAG_DOOM = 0x00080000,
    BATTLE_MODEL_FLAG_VIT_ZERO = 1 << BATTLE_MODEL_STATUS_INDEX_VIT_ZERO,
    BATTLE_MODEL_STATUS_COLOR_PULSE_MASK = BATTLE_MODEL_FLAG_BERSERK | BATTLE_MODEL_FLAG_ZOMBIE |
        BATTLE_MODEL_FLAG_AURA | BATTLE_MODEL_FLAG_CURSE | BATTLE_MODEL_FLAG_VIT_ZERO,
    BATTLE_MODEL_STATUS_COLOR_MASK = BATTLE_MODEL_FLAG_PETRIFY | BATTLE_MODEL_FLAG_INVINCIBLE |
        BATTLE_MODEL_STATUS_COLOR_PULSE_MASK,
    BATTLE_MODEL_STATUS_SPRITE_MASK = BATTLE_MODEL_FLAG_POISON | BATTLE_MODEL_FLAG_DARKNESS |
        BATTLE_MODEL_FLAG_SILENCE | BATTLE_MODEL_FLAG_BERSERK | BATTLE_MODEL_FLAG_SLEEP
};

enum {
    BATTLE_ANIMATION_SCRIPT_WEAK_IDLE = 2,
    BATTLE_ANIMATION_SCRIPT_DEFEND = 0x1D,
    BATTLE_MODEL_WEAK_IDLE_MASK = BATTLE_MODEL_FLAG_HP_CRITICAL | BATTLE_MODEL_FLAG_POISON |
        BATTLE_MODEL_FLAG_SLEEP | BATTLE_MODEL_FLAG_CURSE,
    BATTLE_ANIMATION_SCRIPT_RUN = 0x10,
    BATTLE_ANIMATION_SCRIPT_ACTION_READY = 0x13,
    BATTLE_STATUS_PHASE_SHIFT = 8,
    BATTLE_FLOAT_FIXED_POINT_SHIFT = 12,
    BATTLE_FLOAT_BOB_HEIGHT_RANGE = 100,
    BATTLE_FLOAT_BASE_HEIGHT = 200
};

enum {
    BATTLE_STATUS_COLOR_PHASE_SHIFT = 7,
    BATTLE_STATUS_COLOR_PHASE_OFFSET = BATTLE_ANGLE_HALF_TURN / 2,
    BATTLE_STATUS_COLOR_PHASE_MASK = BATTLE_ANGLE_HALF_TURN * 2 - 1,
    BATTLE_STATUS_COLOR_BLEND_DIVISOR = 4,
    BATTLE_STATUS_COLOR_BLEND_BASE = ONE / 2
};

enum {
    BATTLE_STATUS_COUNTDOWN_TICK_BIAS = 10,
    BATTLE_STATUS_COUNTDOWN_TICKS_PER_UNIT = 30,
    BATTLE_STATUS_COUNTDOWN_DIGIT_WIDTH = 8,
    BATTLE_STATUS_COUNTDOWN_DECIMAL_RADIX = 10,
    BATTLE_STATUS_COUNTDOWN_BUFFER_SIZE = 3,
    BATTLE_STATUS_COUNTDOWN_X_MASK = 0xFFFF,
    BATTLE_STATUS_COUNTDOWN_BUCKET_BASE = 9,
    BATTLE_STATUS_COUNTDOWN_DEPTH_SHIFT = 2,
    BATTLE_STATUS_COUNTDOWN_SEMITRANSPARENT = 0x04000000
};

enum {
    BATTLE_STATUS_TIMER_INDEX_DOOM = 10,
    BATTLE_STATUS_TIMER_INDEX_PETRIFYING = 12,
    BATTLE_STATUS_COUNTDOWN_ROW_HEIGHT = 8,
    BATTLE_STATUS_COUNTDOWN_DIVIDE_OVERFLOW = 0x20000,
    BATTLE_STATUS_COUNTDOWN_DEPTH_SATURATED = 0x40000
};

enum {
    BATTLE_MODEL_LOAD_TASK_CAPACITY = 1,
    BATTLE_MODEL_LOAD_STATE_REQUEST = 0,
    BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE = 1,
    BATTLE_PARTY_MODEL_LOAD_STATE_INSTALL = 2,
    BATTLE_MODEL_LOAD_STATE_LOAD_SOUND = 2,
    BATTLE_MODEL_LOAD_STATE_WAIT_SOUND = 3,
    BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED = 1,
    BATTLE_MODEL_RESOURCE_STATE_ATTACHMENT_LOADED = 2,
    BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT = 12,
    BATTLE_PARTY_MODEL_TEXTURE_MASK = 3,
    BATTLE_ENEMY_MODEL_RESOURCE_BASE = 0x96,
    BATTLE_MODEL_SAMPLE_BANK_SLOT_NONE = 0xFF,
    BATTLE_MODEL_TEXTURE_SLOT_MASK_NONE = 0
};

enum {
    BATTLE_STAGE_MODEL_FLAG_0100 = 0x100,
    BATTLE_STAGE_MODEL_FLAG_0200 = 0x200,
    BATTLE_STAGE_MODEL_FLAG_0400 = 0x400
};

enum {
    BATTLE_STAGE_LOAD_REQUEST = 0,
    BATTLE_STAGE_LOAD_WAIT_FOR_DATA = 1,
    BATTLE_STAGE_LOAD_UPLOAD_DELAY = 2,
    BATTLE_STAGE_LOAD_COMPLETE = 3
};

enum {
    BATTLE_STAGE_OVERLAY_INITIALIZE_MODELS = 0,
    BATTLE_STAGE_OVERLAY_QUEUE_TEXTURE_UPLOAD = 1,
    BATTLE_STAGE_OVERLAY_INITIALIZE_TASKS = 2,
    BATTLE_STAGE_FADE_IN_DURATION = 15,
    BATTLE_STAGE_PALETTE_COLOR_COUNT = 256,
    BATTLE_STAGE_PALETTE_TRANSPARENT = 0,
    BATTLE_STAGE_PALETTE_SEMITRANSPARENT_GRAY = 0xC210
};

enum {
    BATTLE_CAMERA_KEY_CAPACITY = 32,
    BATTLE_CAMERA_SPLINE_MIN_KEYS = 3,
    BATTLE_CAMERA_TICKS_PER_FRAME = 16,
    BATTLE_CAMERA_ANIMATION_END = -1,
    BATTLE_CAMERA_PROJECTION_DEFAULT = 512,
    BATTLE_CAMERA_SAVE_STATE_EASING = 15,
    BATTLE_CAMERA_TRANSFORM_ON_SAMPLE = 0,
    BATTLE_CAMERA_TRANSFORM_ON_LOAD = 1
};

enum {
    BATTLE_CAMERA_KEY_POSITION_REFERENCE,
    BATTLE_CAMERA_KEY_POSITION_X,
    BATTLE_CAMERA_KEY_POSITION_Y,
    BATTLE_CAMERA_KEY_POSITION_Z,
    BATTLE_CAMERA_KEY_TARGET_REFERENCE,
    BATTLE_CAMERA_KEY_TARGET_X,
    BATTLE_CAMERA_KEY_TARGET_Y,
    BATTLE_CAMERA_KEY_TARGET_Z,
    BATTLE_CAMERA_KEY_POINT_WORDS
};

typedef enum {
    BATTLE_CAMERA_SEGMENT_RETAIN = 0,
    BATTLE_CAMERA_SEGMENT_RESET = 1,
    BATTLE_CAMERA_SEGMENT_CONSTANT = 2,
    BATTLE_CAMERA_SEGMENT_INTERPOLATE = 3
} BattleCameraSegmentMode;

enum {
    BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT = 2,
    BATTLE_CAMERA_ANIMATION_WORK_SLOT_FREE = -1,
    BATTLE_CAMERA_POSITION_UPDATE_MASK = 0xDFFF
};

enum {
    BATTLE_CAMERA_REFERENCE_UNTRANSFORMED = 0xFB,
    BATTLE_STATE_MIRROR_CAMERA_COORDINATES = 0x20
};

enum {
    BATTLE_CAMERA_ARGUMENT_VARIABLE_FLAG = 0x1000,
    BATTLE_CAMERA_ARGUMENT_INDEX_MASK = 0xFFF
};

enum {
    BATTLE_CAMERA_QUARTER_TURN_DIVISOR = 4
};

enum {
    BATTLE_CAMERA_ANIMATION_SET_SHIFT = 4,
    BATTLE_CAMERA_ANIMATION_SET_MASK = 0xF,
    BATTLE_CAMERA_ANIMATION_INDEX_MASK = 7,
    BATTLE_CAMERA_ANIMATION_CONTROL_MASK = 0xFF00
};

enum {
    BATTLE_QUEUE_SYSTEM_COMMAND_MIN_ID = BATTLE_QUEUE_COMMAND_ENABLE_DISPLAY,
    BATTLE_QUEUE_SYSTEM_COMMAND_MAX_ID = 0x0E,
    BATTLE_QUEUE_STAGE_COMMAND_MIN_ID = 1001,
    BATTLE_QUEUE_STAGE_COMMAND_MAX_ID = BATTLE_QUEUE_COMMAND_INITIALIZE_STAGE_AND_FADE_IN
};

enum {
    BATTLE_ACTION_QUEUE_ERROR_ALLOCATION_FAILED = 2
};

enum { BATTLE_ACTION_QUEUE_FIRST_ENTRY_INDEX = 1 };

enum {
    BATTLE_SCREEN_FADE_FIXED_SHIFT = 12,
    BATTLE_SCREEN_FADE_STRIP_COUNT = 10,
    BATTLE_SCREEN_FADE_STRIP_WIDTH = 32,
    BATTLE_SCREEN_FADE_HEIGHT = 216,
    BATTLE_SCREEN_FADE_ODD_STRIP_U_END = 64,
    BATTLE_SCREEN_FADE_TEXTURED_QUAD_CODE = 0x2C000000,
    BATTLE_SCREEN_FADE_PACKET_TAG = 0x09000000,
    BATTLE_SCREEN_FADE_TEXTURE_DEPTH_16_BIT = 2,
    BATTLE_SCREEN_FADE_TEXTURE_BLEND_MODE = 0,
    BATTLE_SCREEN_FADE_ORDERING_TABLE_INDEX = 1,
    BATTLE_SCREEN_FADE_STRIP_PARITY_MASK = 1,
    BATTLE_FADE_IN_COUNTDOWN_FRAME = 5
};

enum {
    BATTLE_EFFECT_OVERLAY_TILE_TAG = 0x03000000,
    BATTLE_EFFECT_OVERLAY_TILE_CODE = 0x62000000,
    BATTLE_EFFECT_OVERLAY_OT_INDEX = 3,
    BATTLE_SCREEN_FADE_WIDTH = BATTLE_SCREEN_FADE_STRIP_COUNT * BATTLE_SCREEN_FADE_STRIP_WIDTH
};

enum {
    BATTLE_SCREEN_TILE_FADE_FIRST_FRAME = 1
};

enum {
    BATTLE_SCREEN_TINT_FADE_FIXED_ONE = 0x1000,
    BATTLE_SCREEN_TINT_FADE_ANGLE_DIVISOR = 4
};

enum {
    BATTLE_MODEL_HEAP_ALIGNMENT = sizeof(u32)
};

enum {
    BATTLE_MODEL_TEXTURE_SLOT_COUNT = 15,
    BATTLE_MODEL_TEXTURE_SLOT_MAP_SIZE = 8,

    BATTLE_MODEL_CLUT_SOURCE_X_LIMIT = 0x100,
    BATTLE_MODEL_CLUT_Y_LIMIT = 0xF0,

    BATTLE_MODEL_TEXTURE_VRAM_BASE_X = 0x280,
    BATTLE_MODEL_TEXTURE_VRAM_COLUMN_WIDTH = 0x40,
    BATTLE_MODEL_TEXTURE_VRAM_ROW_HEIGHT = 0x80,

    BATTLE_MODEL_TEXTURE_LOCAL_X_MASK = 0x3F,
    BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK = 0x7F
};

enum {
    BATTLE_MODEL_SOURCE_TEXTURE_COUNT = 6,

    BATTLE_MODEL_CLUT_X_MASK = 0x3F,
    BATTLE_MODEL_CLUT_X_SHIFT = 4,
    BATTLE_MODEL_CLUT_Y_SHIFT = 6,
    BATTLE_MODEL_CLUT_PRESERVE_MASK = 0x803F,

    BATTLE_MODEL_TEXTURE_PAGE_BASE = BATTLE_MODEL_TEXTURE_VRAM_BASE_X / BATTLE_MODEL_TEXTURE_VRAM_COLUMN_WIDTH,
    BATTLE_MODEL_TEXTURE_EXTRA_PAGE_BIAS = (u16)(BATTLE_MODEL_TEXTURE_PAGE_BASE - BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT),
    BATTLE_MODEL_TEXTURE_PAGE_PRESERVE_MASK = 0xFFE0,

};

enum {
    BATTLE_ENEMY_MODEL_SAMPLE_BANK_SLOT_COUNT = 3,
    BATTLE_ENEMY_MODEL_WAIT_SOUND = 2
};

enum {
    BATTLE_PARTY_RESERVED_MODEL_TEXTURE_SLOT_COUNT = 6,
    BATTLE_PARTY_RESERVED_MODEL_TEXTURE_MASK = (1 << BATTLE_PARTY_RESERVED_MODEL_TEXTURE_SLOT_COUNT) - 1
};

static BattleActionQueueEntry *FindFreeBattleActionQueueEntry(BattleActionQueue *queue);
static void MoveFirstBattleActionQueueNodeToEnd(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead);
static BattleActionQueueEntry *AppendBattleActionQueueEntry(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead, BattleActionQueueEntry *entry);
static BattleActionQueueNode *FindFreeBattleActionQueueNode(BattleActionQueueNodePool *nodePool);
static struct BattleModelResource *CreateBattleModelResourceInstance(
    const struct BattleModelResource *sourceResource,
    BattleAnimationObjectRef *animationObject
);
s32 CountBattleActionQueueEntries(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead);

typedef struct {
    u8 entityId;
    u8 animationSectionIndex;
} BattleVictoryCharacter;

typedef union {
    u16 rows[BATTLE_MODEL_PALETTE_BACKUP_COUNT][BATTLE_MODEL_PALETTE_ROW_COLORS];
    u16 partyColors[BATTLE_PARTY_SLOT_COUNT][BATTLE_PARTY_PALETTE_COLORS];
    u32 partyUploadWords[BATTLE_PARTY_SLOT_COUNT][BATTLE_PARTY_PALETTE_COLORS * sizeof(u16) / sizeof(u32)];
} BattlePartyModelPaletteBackup;

typedef struct {
    BattleTaskHeader header;
    u8 modelId;
    u8 loadState;
    u8 reserved;
    u8 slotIndex;
    BattleEntity *entity;
} BattleModelLoadTask;

typedef union {
    u16 colors[BATTLE_STAGE_PALETTE_COLOR_COUNT];
    u32 uploadWords[BATTLE_STAGE_PALETTE_COLOR_COUNT / 2];
} BattleStagePalette;

typedef struct {
    u16 transformKeyframes : 1;
    s16 easingPasses : 5;
    u16 projectionMode : 2;
    u16 rollMode : 2;
    u16 : 6;
} BattleCameraSegmentFlags;

typedef struct {
    s8 animationIndex;
    u8 keyCount;
    union {
        u16 value;
        BattleCameraSegmentFlags fields;
    } segmentFlags;
    s16 startProjectionDistance;
    s16 endProjectionDistance;
    s16 startRollAngle;
    s16 endRollAngle;
    s16 segmentElapsedTime;
    s16 segmentDuration;
    s16 *scriptCursor;
    SVECTOR cameraPosition;
    SVECTOR cameraTargetPosition;
    s16 keyTimes[BATTLE_CAMERA_KEY_CAPACITY];
    s16 positionX[BATTLE_CAMERA_KEY_CAPACITY];
    s16 positionY[BATTLE_CAMERA_KEY_CAPACITY];
    s16 positionZ[BATTLE_CAMERA_KEY_CAPACITY];
    u8 positionReferenceIds[BATTLE_CAMERA_KEY_CAPACITY];
    s16 targetX[BATTLE_CAMERA_KEY_CAPACITY];
    s16 targetY[BATTLE_CAMERA_KEY_CAPACITY];
    s16 targetZ[BATTLE_CAMERA_KEY_CAPACITY];
    u8 targetReferenceIds[BATTLE_CAMERA_KEY_CAPACITY];
    float positionCoefficientsX[BATTLE_CAMERA_KEY_CAPACITY];
    float positionCoefficientsY[BATTLE_CAMERA_KEY_CAPACITY];
    float positionCoefficientsZ[BATTLE_CAMERA_KEY_CAPACITY];
    float targetCoefficientsX[BATTLE_CAMERA_KEY_CAPACITY];
    float targetCoefficientsY[BATTLE_CAMERA_KEY_CAPACITY];
    float targetCoefficientsZ[BATTLE_CAMERA_KEY_CAPACITY];
} BattleCameraAnimationWork;

typedef struct {
    BattleTaskHeader header;
    BattleCameraAnimationWork *work;
} BattleCameraAnimationTask;

typedef struct {
    u32 sectionOffsets[BATTLE_VICTORY_SECTION_COUNT];
} BattleVictorySections;

typedef struct {
    u32 sectionCount;
    BattleVictorySections sections;
    u32 archiveEndOffset;
} BattleVictoryArchiveHeader;

typedef struct {
    u32 byteOffset;
} BattleModelSectionOffset;

typedef struct {
    u32 unk00;
    BattleModelSectionOffset sectionOffsets[BATTLE_C0M127_OFFSET_COUNT];
} BattleC0M127ArchiveHeader;

typedef struct {
    u32 sectionCount;
    BattleModelSectionOffset skeleton;
    u32 meshPartsOffset;
    u32 animationBankOffset;
    u32 dynamicTextureOffset;
    u32 cameraAnimationOffset;
    u32 scriptBankOffset;
    u32 soundEffectTableOffset;
    BattleModelSectionOffset soundAndTextureOffsets[
        BATTLE_MODEL_SOUND_TEXTURE_SECTION_COUNT
    ];
    u32 overrideStreamOffset;
    u32 overrideStreamEndOffset;
} BattleEdeaModelFile;

typedef struct BattleModelTexturePackage BattleModelTexturePackage;
typedef struct BattleModelMeshTable BattleModelMeshTable;


typedef struct {
    u32 sectionCount;
    BattleModelSectionOffset skeleton;
    u32 meshPartsOffset;
    u32 animationBankOffset;
    u32 dynamicTextureOffset;
    u32 scriptBankOffset;
    u32 cameraAnimationOffset;
    u32 entityDataOffset;
    u32 enemyAiOffset;
    u32 soundEffectTableOffset;
    BattleModelSectionOffset soundBank;
    BattleModelSectionOffset textures;
} BattleEnemyModelFile;

typedef struct {
    u32 sectionCount;
    BattleModelSectionOffset skeleton;
    u32 meshPartsOffset;
    u32 animationBankOffset;
    u32 dynamicTextureOffset;
    u32 cameraAnimationOffset;
    BattleModelSectionOffset textures;
    u32 overrideStreamOffset;
    u32 overrideStreamEndOffset;
} BattlePartyModelFile;

typedef struct {
    u32 sectionCount;
    BattleModelSectionOffset skeleton;
    u32 meshPartsOffset;
    u32 animationBankOffset;
    u32 scriptBankOffset;
    u32 soundEffectTableOffset;
    BattleModelSectionOffset soundAndTextureOffsets[BATTLE_MODEL_SOUND_TEXTURE_SECTION_COUNT];
    u32 overrideStreamOffset;
    u32 overrideStreamEndOffset;
} BattlePartyAttachmentFile;

typedef struct {
    u32 sectionCount;
    BattleModelSectionOffset meshParts;
    u32 scriptBankOffset;
    u32 soundEffectTableOffset;
    BattleModelSectionOffset soundAndTextureOffsets[BATTLE_MODEL_SOUND_TEXTURE_SECTION_COUNT];
} BattlePartyIntegratedWeaponFile;

typedef struct {
    u32 partCount;
    u32 partOffsets[2];
} BattlePartyBodyMeshTable;

typedef struct {
    u32 partCount;
    u32 firstPartOffset;
    u8 partData[0];
} BattleIntegratedWeaponMeshHeader;

typedef union {
    BattlePartyIntegratedWeaponFile integratedWeapon;
    BattlePartyModelFile party;
    BattlePartyAttachmentFile attachment;
    BattleEnemyModelFile enemy;
    BattleEdeaModelFile edea;
    BattleVictoryArchiveHeader header;
    BattleC0M127ArchiveHeader c0m127;
    u8 bytes[BATTLE_ARCHIVE_LOAD_BUFFER_SIZE];
} BattleArchiveBuffer;

/* Resource loading uses the overlay load address as an archive buffer. */
extern BattleArchiveBuffer func_801A0000;

extern BattleVictoryCharacter g_battleVictoryCharacters[BATTLE_VICTORY_CHARACTER_COUNT];
extern u8 g_battlePersistentStatusModelFlagIndices[BATTLE_PERSISTENT_STATUS_BIT_COUNT];
extern u8 g_battleTemporaryStatusModelFlagIndices[BATTLE_TEMPORARY_STATUS_BIT_COUNT];
extern BattlePartyModelPaletteBackup g_battlePartyModelPalettes;
extern struct BattleTaskPool g_battleModelLoadTaskPool;
extern BattleModelLoadTask g_battleModelLoadTask;
extern BattleStagePalette *g_battleStagePalette;
extern struct BattleTaskPool g_battleCameraAnimationTaskPool;
extern BattleCameraAnimationTask g_battleCameraAnimationTasks[BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT];
extern BattleCameraAnimationWork g_battleCameraAnimationWorkSlots[BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT];
extern BattleCameraAnimationWork *g_battleCurrentCameraAnimation;
extern const s16 *const g_battlePartyModelResourceIdLists[CHAR_WARD + 1];
extern const s16 *const g_battleWeaponResourceIdLists[CHAR_WARD + 1];
extern struct BattleTaskPool *g_battleStageTaskPoolPtr;
extern RECT g_battlePartyModelPaletteVramRect;
extern u16 g_battleModelTextureSlotMask;
extern u8 g_battleModelSampleBankSlotMask;
extern u32 D_800EF734;
extern u32 D_800EF7E8;
extern RECT g_battleStagePaletteVramRect;
extern SVECTOR g_battleSavedCameraPosition;
extern SVECTOR g_battleSavedCameraTargetPosition;
extern s16 g_battleSavedProjectionDistance;
extern s16 g_battleSavedCameraRoll;
extern u8 *g_battleActionQueuePriorityTop;
extern u8 g_battleActionQueueCurrentCommandLowByte;
extern u8 g_battleActionQueueCurrentSequence;
extern struct BattleModelResource *g_battleLoadingEnemyModelResource;
extern struct BattleModelResource *g_battleC0M127Resource;
extern struct BattleModelResource *g_battleC0M126Resource;
extern u32 g_battleEmptyMeshParts;
extern struct BattleTaskPool g_battleActionQueueTaskPool;
extern BattleActionQueue g_battleActionQueue;
extern u8 g_battleActionQueueSequenceNumber;

static void RotateBattleActionQueue(BattleActionQueue *queue);
extern BattleActionQueueNodePool g_battleActionQueueNodePool;
extern BattleActionQueueEntry g_battleActionQueueEntryStorage[];
void InitializeBattleActionQueueNodePool(BattleActionQueueNodePool *nodePool, s32 capacity);
BattleActionQueueEntry *GetBattleActionQueueEntryAtIndex(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead, s32 entryIndex);
static BattleActionQueueEntry *RemoveBattleActionQueueEntryAtIndex(BattleActionQueueNodePool *nodePool,
                                                           BattleActionQueueNode **queueHead, s32 entryIndex);


extern BattleEffectHandlerState g_battleActionQueueTasks[BATTLE_ACTION_QUEUE_TASK_CAPACITY];


typedef struct {
    BattleTaskHeader header;
    s16 currentFrame;
    s16 frameDuration;
    u8 startBrightness;
    u8 endBrightness;
    u8 reserved[0x1A];
} BattleScreenFadeTask;

extern BattleScreenFadeTask *g_battleScreenTileFadeTask;

s32 LoadBattleEdeaModelResources(BattleTaskHeader *taskHeader);
s32 LoadBattleEnemyModelResources(BattleTaskHeader *taskHeader);
void BuildBattleCameraPointSpline(const s16 *keyTimes, const s16 *keyX, const s16 *keyY, const s16 *keyZ,
                                  s32 keyCount, float *coefficientsX, float *coefficientsY, float *coefficientsZ);
SVECTOR *EvaluateBattleCameraPointSpline(s16 sampleTime, const s16 *keyTimes, const s16 *keyX,
                                         const s16 *keyY, const s16 *keyZ, s32 keyCount,
                                         const float *coefficientsX, const float *coefficientsY,
                                         const float *coefficientsZ, SVECTOR *position);

static s32 ProcessBattleActionQueue(BattleTaskHeader *taskHeader);

s32 UpdateBattleEntityAnimationWaitCommand(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *entry = task->queueEntry;
    BattleEffectSlot *slot = &g_battleEntitySlots[entry->arguments.entity.slotIndex];

    if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
        IsBattleEntityAnimationPending(slot, BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED)) {
        return BATTLE_TASK_RUNNING;
    }

    if (entry->commandData.entitySlotCallback != NULL) {
        entry->commandData.entitySlotCallback(entry->arguments.entity.slotIndex);
    }

    entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
    return BATTLE_TASK_FINISHED;
}

s32 UpdateBattleEscapeSequence(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleEffectSlot *slot;
    s32 partySlotIndex;

    switch (task->state) {
    case BATTLE_ESCAPE_WAIT_FOR_ANIMATIONS:
        if (IsAnyBattleEntityAnimationPending(BATTLE_ESCAPE_EXCLUDED_MODEL_FLAGS, BATTLE_SCRIPT_FLAG_SEQUENCE_FINISHED)) {
            return BATTLE_TASK_RUNNING;
        }
        task->state++;

    case BATTLE_ESCAPE_EXPAND_PACKET_BUFFER:
        g_battleStateFlags |= BATTLE_RENDER_FLAG_EXPANDED_PACKET_BUFFER;
        task->state++;
        break;

    case BATTLE_ESCAPE_START_SCRIPTS:
        QueueBattleSharedSoundEffect(BATTLE_SFX_ID_ESCAPE, BATTLE_SFX_NO_KEY_ON_MASK, BATTLE_SFX_CENTER_PAN);
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
            slot = &g_battleEntitySlots[partySlotIndex];
            if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
                !(slot->modelFlags & BATTLE_ESCAPE_EXCLUDED_MODEL_FLAGS)) {
                ApplyBattleEntityModelFlags(slot, slot->modelFlags & BATTLE_MODEL_FLAG_ZOMBIE);
                StartBattleAnimationScript(slot, BATTLE_ANIMATION_SCRIPT_ESCAPE);
            }
        }
        task->queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

static inline BattleVictoryCharacter *GetBattleVictoryCharacter(BattleVictoryCharacter *characters, s32 characterIndex) {
    return &characters[characterIndex];
}

static inline EffectMesh *InstallBattleVictoryAnimation(BattleEffectSlot *slot, EffectMesh *meshCursor,
                                                        u8 *animationData) {
    return InstallBattleExternalAnimation(slot, meshCursor, animationData);
}

s32 LoadAndStartBattleVictoryAnimations(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    s32 characterIndex;
    s32 partySlotIndex;
    BattleEffectSlot *currentSlot;
    BattleEffectSlot *slot;
    EffectMesh *meshCursor;
    BattleEffectSlot *partySlots;
    BattleVictorySections *sections;
    BattleVictoryCharacter *character;
    u32 *archiveEndOffset;

    switch (task->state) {
    case BATTLE_VICTORY_REQUEST_ARCHIVE:
        RequestUncompressedBattleResourceLoad(BATTLE_VICTORY_RESOURCE_INDEX, func_801A0000.bytes);
        task->state++;
        break;

    case BATTLE_VICTORY_WAIT_FOR_ARCHIVE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        QueueBattleMusicFadeOut(BATTLE_VICTORY_MUSIC_FADE_DURATION);
        task->state++;
        break;

    case BATTLE_VICTORY_START_MUSIC_LOAD: {
        u32 *sectionOffset = &func_801A0000.header.sections.sectionOffsets[BATTLE_VICTORY_MUSIC_SECTION];
        StartBattleMusicLoad(&func_801A0000.bytes[*sectionOffset], &task->resourceTransferComplete);
        task->state++;
        break;
    }

    case BATTLE_VICTORY_WAIT_FOR_MUSIC:
        if (task->resourceTransferComplete == 0) {
            break;
        }

        QueueBattleMusicVolumeTransition(BATTLE_VICTORY_MUSIC_IMMEDIATE, BATTLE_VICTORY_MUSIC_VOLUME);

        archiveEndOffset = &func_801A0000.header.archiveEndOffset;
        sections = &func_801A0000.header.sections;
        meshCursor = (EffectMesh *)&func_801A0000.bytes[*archiveEndOffset];
        partySlots = g_battleEntitySlots;
        partySlotIndex = 0;
        slot = partySlots;

        do {
            if ((slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) &&
                !(slot->modelFlags & BATTLE_MODEL_FLAG_DEAD_OR_FROZEN_MASK)) {
                ApplyBattleEntityModelFlags(slot, slot->modelFlags & BATTLE_MODEL_FLAG_ZOMBIE);

                characterIndex = 0;
                currentSlot = slot;
                do {
                    character = g_battleVictoryCharacters;
                    character = GetBattleVictoryCharacter(character, characterIndex);
                    if (currentSlot->entityId == character->entityId) {
                        u32 animationOffset = sections->sectionOffsets[character->animationSectionIndex];
                        u8 *animationData = &func_801A0000.bytes[animationOffset];

                        meshCursor = InstallBattleVictoryAnimation(currentSlot, meshCursor, animationData);
                        StartBattleAnimationScript(currentSlot, BATTLE_EXTERNAL_ANIMATION_DEFAULT_SCRIPT_ID);
                        break;
                    }
                    characterIndex++;
                } while (characterIndex < BATTLE_VICTORY_CHARACTER_COUNT);

                if (characterIndex == BATTLE_VICTORY_CHARACTER_COUNT) {
                    StartBattleAnimationScript(&partySlots[partySlotIndex], BATTLE_VICTORY_MODEL_SCRIPT_ID);
                }
            }

            partySlotIndex++;
            slot = &partySlots[partySlotIndex];
        } while ((s32)slot < (s32)&partySlots[BATTLE_PARTY_SLOT_COUNT]);

        {
            u32 *sectionOffset = &func_801A0000.header.sections.sectionOffsets[BATTLE_VICTORY_CAMERA_SECTION];
            StartBattleVictoryCamera(&func_801A0000.bytes[*sectionOffset]);
        }
        task->queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

void UpdateBattleEntityModelFlag(s32 slotIndex, s32 flagIndex, s32 enabled) {
    BattleEffectSlot *slot = &g_battleEntitySlots[slotIndex];
    u32 flagMask = 1U << flagIndex;
    s32 modelFlags = slot->modelFlags & ~flagMask;

    if (enabled != 0) {
        modelFlags |= flagMask;
    }

    ApplyBattleEntityModelFlags(slot, modelFlags);
    RefreshBattlePartyModelAnimationScript(slot);
}

static u32 ConvertBattleStatusesToModelFlags(u16 persistentStatus, u32 battleStatus);

s32 DispatchBattleEntityActionQueueCommand(BattleActionQueueEntry *entry) {
    BattleEffectSlot *slot;
    s32 partySlotIndex;
    s32 modelFlags;
    u32 modelFlagMask;
    BattleEffectHandlerState *handler;

    switch (entry->commandId) {
    case BATTLE_QUEUE_COMMAND_LOAD_ENTITY_MODEL:
        handler = AllocateBattleActionQueueHandlerTask(UpdateBattleEntityModelLoadCommand);
        handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
        handler->queueEntry = entry;
        return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

    case BATTLE_QUEUE_COMMAND_INITIALIZE_ENTITY:
        InitializeBattleEntityModel(entry);
        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_DISPATCH_EFFECT:
        return DispatchBattleEffectHandler(entry);

    case BATTLE_QUEUE_COMMAND_REMOVE_ENTITY:
        slot = &g_battleEntitySlots[entry->arguments.entity.slotIndex];

        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_PENDING_REMOVAL;

            handler = AllocateBattleActionQueueHandlerTask(UpdateBattleEntityRemovalCommand);
            handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
            handler->queueEntry = entry;
            return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;
        }

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_PLAY_KO_SCRIPT:
        ApplyBattleEntityModelFlags(&g_battleEntitySlots[entry->arguments.entity.slotIndex], 0);

        StartBattleAnimationScript(
            &g_battleEntitySlots[entry->arguments.entity.slotIndex],
            BATTLE_ANIMATION_SCRIPT_KO
        );

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_SET_ACTION_READY:
        UpdateBattleEntityModelFlag(entry->arguments.entity.slotIndex, BATTLE_MODEL_ACTION_READY_FLAG_INDEX, 1);

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_CLEAR_ACTION_READY:
        UpdateBattleEntityModelFlag(entry->arguments.entity.slotIndex, BATTLE_MODEL_ACTION_READY_FLAG_INDEX, 0);

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_PLAY_ANIMATION_SCRIPT:
        StartBattleAnimationScript(
            &g_battleEntitySlots[entry->arguments.entity.slotIndex],
            entry->arguments.entity.scriptId
        );

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_WAIT_FOR_ACTION_ANIMATION:
        return StartBattleActionAnimationWait(entry);

    case BATTLE_QUEUE_COMMAND_BEGIN_ESCAPE_STANCE:
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
            slot = &g_battleEntitySlots[partySlotIndex];

            if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                UpdateBattleEntityModelFlag(partySlotIndex, BATTLE_MODEL_ESCAPE_STANCE_FLAG_INDEX, 1);
            } else {
                slot->modelFlags |= BATTLE_MODEL_FLAG_ESCAPE_STANCE;
            }
        }

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_END_ESCAPE_STANCE:
        for (partySlotIndex = 0; partySlotIndex < BATTLE_PARTY_SLOT_COUNT; partySlotIndex++) {
            slot = &g_battleEntitySlots[partySlotIndex];

            if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
                UpdateBattleEntityModelFlag(partySlotIndex, BATTLE_MODEL_ESCAPE_STANCE_FLAG_INDEX, 0);
            } else {
                slot->modelFlags &= ~BATTLE_MODEL_FLAG_ESCAPE_STANCE;
            }
        }

        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;

    case BATTLE_QUEUE_COMMAND_ESCAPE_SEQUENCE:
        handler = AllocateBattleActionQueueHandlerTask(UpdateBattleEscapeSequence);
        handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
        handler->queueEntry = entry;
        return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

    case BATTLE_QUEUE_COMMAND_WAIT_FOR_ENTITY_ANIMATION:
        AllocateBattleActionQueueHandlerTask(UpdateBattleEntityAnimationWaitCommand)->queueEntry = entry;
        return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

    case BATTLE_QUEUE_COMMAND_VICTORY_SEQUENCE:
        AllocateBattleActionQueueHandlerTask(LoadAndStartBattleVictoryAnimations)->queueEntry = entry;
        return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;

    case BATTLE_QUEUE_COMMAND_REFRESH_STATUS_MODEL_FLAGS:
        slot = &g_battleEntitySlots[entry->arguments.entity.slotIndex];

        ApplyBattleStatusModelFlags(slot, entry->commandData.entity->modelPersistentStatus, entry->commandData.entity->modelBattleStatus);

        goto updateStatusModelAnimation;

    case BATTLE_QUEUE_COMMAND_UPDATE_PERSISTENT_STATUS:
    case BATTLE_QUEUE_COMMAND_UPDATE_BATTLE_STATUS:
        slot = &g_battleEntitySlots[entry->arguments.status.slotIndex];
        modelFlags = slot->modelFlags;

        if (entry->commandId == BATTLE_QUEUE_COMMAND_UPDATE_PERSISTENT_STATUS) {
            modelFlagMask = ConvertBattleStatusesToModelFlags(1U << entry->arguments.status.statusIndex, 0);
        } else {
            modelFlagMask = ConvertBattleStatusesToModelFlags(0, 1U << entry->arguments.status.statusIndex);
        }

        modelFlags &= ~modelFlagMask;

        if (entry->arguments.status.enabled != 0) {
            modelFlags |= modelFlagMask;
        }

        ApplyBattleEntityModelFlags(slot, modelFlags);

updateStatusModelAnimation:
        RefreshBattlePartyModelAnimationScript(slot);

    case BATTLE_QUEUE_ENTITY_COMMAND_MIN_ID:
    case BATTLE_QUEUE_COMMAND_CANCEL_PENDING_ENTITY_COMMANDS:
    default:
        return BATTLE_ACTION_QUEUE_STATE_COMPLETE;
    }
}

s32 BuildBattleDirectionMatrix(VECTOR *direction, MATRIX *matrix) {
    VECTOR rightAxis;
    VECTOR verticalAxis;
    VECTOR forwardAxis;
    s32 distanceScale = 1;
    s32 distance;

    forwardAxis.vx = direction->vx;
    forwardAxis.vy = direction->vy;
    forwardAxis.vz = direction->vz;

    while (ABS(forwardAxis.vx) > BATTLE_DIRECTION_NORMALIZATION_LIMIT ||
           ABS(forwardAxis.vy) > BATTLE_DIRECTION_NORMALIZATION_LIMIT ||
           ABS(forwardAxis.vz) > BATTLE_DIRECTION_NORMALIZATION_LIMIT) {
        distanceScale *= 2;
        forwardAxis.vx = (forwardAxis.vx & 1) + forwardAxis.vx / 2;
        forwardAxis.vy = (forwardAxis.vy & 1) + forwardAxis.vy / 2;
        forwardAxis.vz = (forwardAxis.vz & 1) + forwardAxis.vz / 2;
    }

    distance = distanceScale * SquareRoot0(VectorNormal(&forwardAxis, &forwardAxis));

    rightAxis.vx = forwardAxis.vz;
    rightAxis.vy = 0;
    rightAxis.vz = -forwardAxis.vx;
    VectorNormal(&rightAxis, &rightAxis);
    OuterProduct12(&forwardAxis, &rightAxis, &verticalAxis);
    VectorNormal(&verticalAxis, &verticalAxis);

    matrix->m[0][0] = rightAxis.vx;
    matrix->m[0][1] = rightAxis.vy;
    matrix->m[0][2] = rightAxis.vz;
    matrix->m[1][0] = verticalAxis.vx;
    matrix->m[1][1] = verticalAxis.vy;
    matrix->m[1][2] = verticalAxis.vz;
    matrix->m[2][0] = forwardAxis.vx;
    matrix->m[2][1] = forwardAxis.vy;
    matrix->m[2][2] = forwardAxis.vz;
    return distance;
}

s32 BuildBattleCameraLookAtMatrix(SVECTOR *cameraPosition, SVECTOR *lookAtPosition, MATRIX *viewMatrix) {
    VECTOR cameraVector;
    s32 targetDistance;

    cameraVector.vx = lookAtPosition->vx - cameraPosition->vx;
    cameraVector.vy = lookAtPosition->vy - cameraPosition->vy;
    cameraVector.vz = lookAtPosition->vz - cameraPosition->vz;
    targetDistance = BuildBattleDirectionMatrix(&cameraVector, viewMatrix);

    cameraVector.vx = -cameraPosition->vx;
    cameraVector.vy = -cameraPosition->vy;
    cameraVector.vz = -cameraPosition->vz;
    ApplyMatrixLV(viewMatrix, &cameraVector, (VECTOR *)viewMatrix->t);
    return targetDistance;
}

void BuildBattleRelativeTransform(MATRIX *referenceMatrix, MATRIX *targetMatrix, MATRIX *relativeMatrix) {
    VECTOR *translation;

    relativeMatrix->t[0] = targetMatrix->t[0] - referenceMatrix->t[0];
    relativeMatrix->t[1] = targetMatrix->t[1] - referenceMatrix->t[1];
    relativeMatrix->t[2] = targetMatrix->t[2] - referenceMatrix->t[2];

    TransposeMatrix(referenceMatrix, relativeMatrix);
    translation = (VECTOR *)relativeMatrix->t;
    ApplyMatrixLV(relativeMatrix, translation, translation);
    MulMatrix(relativeMatrix, targetMatrix);
}

s32 CalculateBattleFacingYaw(const SVECTOR *origin, const SVECTOR *target) {
    s32 deltaX = origin->vx - target->vx;
    s32 deltaZ = origin->vz - target->vz;

    return ratan2(deltaX, deltaZ);
}


static u32 ConvertBattleStatusesToModelFlags(u16 persistentStatus, u32 battleStatus) {
    u32 modelFlags = 0;
    s32 statusBitIndex;

    for (statusBitIndex = 0; statusBitIndex < BATTLE_PERSISTENT_STATUS_BIT_COUNT; statusBitIndex++) {
        if ((persistentStatus >> statusBitIndex) & 1) {
            if (g_battlePersistentStatusModelFlagIndices[statusBitIndex] != BATTLE_STATUS_MODEL_FLAG_UNMAPPED) {
                modelFlags |= 1U << g_battlePersistentStatusModelFlagIndices[statusBitIndex];
            }
        }
    }

    for (statusBitIndex = 0; statusBitIndex < BATTLE_TEMPORARY_STATUS_BIT_COUNT; statusBitIndex++) {
        if (battleStatus & (1U << statusBitIndex)) {
            if (g_battleTemporaryStatusModelFlagIndices[statusBitIndex] != BATTLE_STATUS_MODEL_FLAG_UNMAPPED) {
                modelFlags |= 1U << g_battleTemporaryStatusModelFlagIndices[statusBitIndex];
            }
        }
    }

    return modelFlags;
}

s32 GetDefaultBattleAnimationScriptId(BattleEffectSlot *slot) {
    s32 modelFlags;
    s32 defaultScriptId;

    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        modelFlags = slot->modelFlags;
        defaultScriptId = BATTLE_ANIMATION_SCRIPT_IDLE;

        if (modelFlags & BATTLE_MODEL_FLAG_DEATH) {
            defaultScriptId = BATTLE_ANIMATION_SCRIPT_KO;
        } else if (!(modelFlags & BATTLE_MODEL_FLAG_SLEEP)) {
            if (modelFlags & BATTLE_MODEL_FLAG_ESCAPE_STANCE) {
                defaultScriptId = BATTLE_ANIMATION_SCRIPT_RUN;
            } else if (modelFlags & BATTLE_MODEL_FLAG_ACTION_READY) {
                defaultScriptId = BATTLE_ANIMATION_SCRIPT_ACTION_READY;
            } else if (modelFlags & BATTLE_MODEL_FLAG_DEFEND) {
                defaultScriptId = BATTLE_ANIMATION_SCRIPT_DEFEND;
            } else if (modelFlags & BATTLE_MODEL_WEAK_IDLE_MASK) {
                defaultScriptId = BATTLE_ANIMATION_SCRIPT_WEAK_IDLE;
            }
        } else {
            defaultScriptId = BATTLE_ANIMATION_SCRIPT_WEAK_IDLE;
        }
    } else {
        defaultScriptId = slot->scriptState->defaultScriptId;
    }

    return defaultScriptId;
}

void RefreshBattlePartyModelAnimationScript(BattleEffectSlot *slot) {
    BattleScriptState *scriptState;
    s32 defaultScriptId;

    if (slot->entityId >= BATTLE_PARTY_MODEL_ID_LIMIT) {
        return;
    }
    defaultScriptId = GetDefaultBattleAnimationScriptId(slot);
    scriptState = slot->scriptState;
    if (scriptState->pendingScriptId != 0) {
        if (scriptState->scriptId == defaultScriptId) {
            scriptState->pendingScriptId = 0;
        } else {
            scriptState->pendingScriptId = defaultScriptId;
        }
    } else {
        if (scriptState->scriptId != defaultScriptId) {
            RequestBattleAnimationScript(slot, defaultScriptId);
        }
    }
}

/* The unused RECT preserves the original 48-byte stack frame. */
static void QueueBattlePartyModelStatusPalette(BattleEffectSlot *slot, s32 modelFlags) {
    u16 *destination = (u16 *)g_battlePacketCursor;
    u16 *source;
    u16 color;
    RECT unusedRect;
    s32 green;
    s32 red;
    s32 blue;
    s32 gray;
    s32 intensity;
    s32 colorIndex;

    (void)&unusedRect;
    if (modelFlags & BATTLE_MODEL_FLAG_PETRIFY) {
        source = g_battlePartyModelPalettes.partyColors[slot - g_battleEntitySlots];
        for (colorIndex = 0; colorIndex < BATTLE_PARTY_PALETTE_COLORS; colorIndex++) {
            color = *source++;
            red = color & BATTLE_PALETTE_CHANNEL_MASK;
            green = color >> (BATTLE_PALETTE_GREEN_SHIFT - 1);
            blue = (color >> BATTLE_PALETTE_BLUE_SHIFT) & BATTLE_PALETTE_CHANNEL_MASK;
            gray = (blue + red + (green & BATTLE_PALETTE_DOUBLE_GREEN_MASK)) /
                   BATTLE_PETRIFY_GRAY_DIVISOR + BATTLE_PETRIFY_GRAY_BIAS;
            *destination++ = (gray << BATTLE_PALETTE_BLUE_SHIFT) |
                             ((gray << BATTLE_PALETTE_GREEN_SHIFT) | BATTLE_PALETTE_STP) | gray;
        }
    } else if (modelFlags & BATTLE_MODEL_FLAG_ZOMBIE) {
        source = g_battlePartyModelPalettes.partyColors[slot - g_battleEntitySlots];
        for (colorIndex = 0; colorIndex < BATTLE_PARTY_PALETTE_COLORS; colorIndex++) {
            color = *source++;
            red = color & BATTLE_PALETTE_CHANNEL_MASK;
            green = color >> (BATTLE_PALETTE_GREEN_SHIFT - 1);
            blue = (color >> BATTLE_PALETTE_BLUE_SHIFT) & BATTLE_PALETTE_CHANNEL_MASK;
            intensity = ((blue + red + (green & BATTLE_PALETTE_DOUBLE_GREEN_MASK))
                         << BATTLE_ZOMBIE_INTENSITY_SHIFT) / BATTLE_ZOMBIE_INTENSITY_MAX;
            green = (intensity * BATTLE_ZOMBIE_GREEN_SCALE) >> BATTLE_ZOMBIE_INTENSITY_SHIFT;
            blue = (rsin(intensity / 2) * BATTLE_ZOMBIE_BLUE_SCALE) >> BATTLE_ZOMBIE_INTENSITY_SHIFT;
            *destination++ = (blue << BATTLE_PALETTE_BLUE_SHIFT) |
                             ((green << BATTLE_PALETTE_GREEN_SHIFT) | BATTLE_PALETTE_STP);
        }
    } else {
        goto restore;
    }

    g_battlePartyModelPaletteVramRect.y =
        (slot - g_battleEntitySlots) * BATTLE_PARTY_MODEL_TEXTURE_SLOTS + BATTLE_MODEL_CLUT_BASE_Y;
    ((u16 *)g_battlePacketCursor)[0] = 0;
    ((u16 *)g_battlePacketCursor)[BATTLE_MODEL_PALETTE_ROW_COLORS] = 0;
    QueueBattleVramImageUpload(&g_battlePartyModelPaletteVramRect, (u32 *)g_battlePacketCursor);
    g_battlePacketCursor = (u8 *)destination;
    return;

restore:
    g_battlePartyModelPaletteVramRect.y =
        (slot - g_battleEntitySlots) * BATTLE_PARTY_MODEL_TEXTURE_SLOTS + BATTLE_MODEL_CLUT_BASE_Y;
    QueueBattleVramImageUpload(&g_battlePartyModelPaletteVramRect,
                               g_battlePartyModelPalettes.partyUploadWords[slot - g_battleEntitySlots]);
}

static void ApplyBattleEffectSlotModelFlags(BattleEffectSlot *slot, s32 modelFlags);

static void ApplyBattleEffectSlotModelFlags(BattleEffectSlot *slot, s32 modelFlags) {
    s32 changedFlags;
    s32 newlySetFlags;
    s32 clearedFlags;
    s32 flagBitIndex;
    u32 flagBitMask;

    changedFlags = slot->modelFlags ^ modelFlags;
    newlySetFlags = changedFlags & modelFlags;
    clearedFlags = changedFlags & ~modelFlags;

    for (flagBitIndex = 0; flagBitIndex < BATTLE_MODEL_FLAG_BIT_COUNT; flagBitIndex++) {
        flagBitMask = 1U << flagBitIndex;
        if (newlySetFlags & flagBitMask) {
            slot->statusState->modelFlagCounters[flagBitIndex] = 0;
        }
    }

    if (newlySetFlags & (BATTLE_MODEL_FLAG_DEATH | BATTLE_MODEL_FLAG_STOP)) {
        modelFlags &= ~BATTLE_MODEL_FLAG_ACTION_READY;
    }

    if (newlySetFlags & BATTLE_MODEL_FLAG_EJECT) {
        if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
            slot->stateFlags.fields.flags &= ~BATTLE_SLOT_FLAG_ACTIVE;
        } else {
            slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_PENDING_REMOVAL;
            StartBattleEntityEffect(slot, BATTLE_SLOT_EFFECT_STATE_REMOVE_ENTITY);
            modelFlags &= ~BATTLE_MODEL_FLAG_EJECT;
        }
    }

    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        if ((newlySetFlags | clearedFlags) & (BATTLE_MODEL_FLAG_PETRIFY | BATTLE_MODEL_FLAG_ZOMBIE)) {
            QueueBattlePartyModelStatusPalette(slot, modelFlags);
        }

        if (clearedFlags & BATTLE_MODEL_FLAG_DEATH) {
            CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_OPEN);
            slot->stateFlags.fields.flags |= BATTLE_SLOT_FLAG_EYE_BLINK_ENABLED;
        }

        if (newlySetFlags & BATTLE_MODEL_FLAG_SLEEP) {
            CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_CLOSED);
        } else if (clearedFlags & BATTLE_MODEL_FLAG_SLEEP) {
            CopyBattleModelDynamicTextureSprite(slot, BATTLE_EYE_TEXTURE_GROUP, BATTLE_EYE_TEXTURE_FRAME_OPEN);
        }
    }

    slot->modelFlags = modelFlags;
}

typedef struct {
    BattleTaskHeader header;
    BattleEffectSlot *slot;
    s32 modelFlags;
} BattleModelFlagUpdateTask;


s32 UpdateLinkedBattleEffectSlotModelFlagsTask(BattleTaskHeader *taskHeader) {
    BattleModelFlagUpdateTask *task;
    BattleEffectSlot *slot;
    BattleEffectSlot *firstSlot;
    s32 preservedModelFlags =
        BATTLE_LINKED_MODEL_FLAGS_PRESERVE_DEFAULT;
    s32 inheritedModelFlags;

    task = (BattleModelFlagUpdateTask *)taskHeader;
    slot = task->slot;

    ApplyBattleEffectSlotModelFlags(slot, task->modelFlags);

    if (slot->stateFlags.fields.secondaryFlags &
        BATTLE_SLOT_FLAG2_EXTENDED_LINKED_STATUS_SYNC) {
        preservedModelFlags =
            BATTLE_LINKED_MODEL_FLAGS_PRESERVE_EXTENDED_SYNC;
    }

    inheritedModelFlags = task->modelFlags & ~preservedModelFlags;

    firstSlot = slot;
    slot = task->slot->linkedSlot;

    do {
        if (slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_ACTIVE) {
            ApplyBattleEffectSlotModelFlags(
                slot,
                (slot->modelFlags & preservedModelFlags) |
                    inheritedModelFlags
            );
        }

        slot = slot->linkedSlot;
    } while (slot != firstSlot && slot != 0);

    return BATTLE_TASK_FINISHED;
}

void ApplyBattleEntityModelFlags(BattleEffectSlot *slot, s32 modelFlags) {
    BattleModelFlagUpdateTask *task;

    if (slot->linkedSlot == 0) {
        ApplyBattleEffectSlotModelFlags(slot, modelFlags);
    } else {
        task = AllocateBattleSharedTask(UpdateLinkedBattleEffectSlotModelFlagsTask);
        task->slot = slot;
        task->modelFlags = modelFlags;
    }
}

void ApplyBattleStatusModelFlags(BattleEffectSlot *slot, s32 persistentStatus, u32 battleStatus) {
    s32 modelFlags = ConvertBattleStatusesToModelFlags(persistentStatus, battleStatus);
    s32 preservedFlags = slot->modelFlags & BATTLE_EXISTING_MODEL_FLAGS_PRESERVE_MASK;
    ApplyBattleEntityModelFlags(slot, preservedFlags | modelFlags);
}

static void UpdateBattleEntityStatusColor(BattleEffectSlot *slot) {
    u32 pulsePhase;
    s32 blendFactor;

    if (slot->modelFlags & BATTLE_MODEL_FLAG_PETRIFY) {
        if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
            slot->modelColorCode.channels = g_battleDefaultModelColorCode;
        } else {
            slot->modelColorCode.channels.r = 0xFF;
            slot->modelColorCode.channels.g = 0xFF;
            slot->modelColorCode.channels.b = 0xFF;
        }
    } else if (slot->modelFlags & BATTLE_MODEL_FLAG_INVINCIBLE) {
        slot->modelColorCode.channels.r = g_battleDefaultModelColorCode.r;
        slot->modelColorCode.channels.g = g_battleDefaultModelColorCode.g;
        slot->modelColorCode.channels.b = g_battleDefaultModelColorCode.b;
        slot->modelColorCode.channels.cd = BATTLE_MODEL_COLOR_SEMITRANSPARENT;
        slot->fadeOverlayIntensity = 0;
    } else if (slot->modelFlags & BATTLE_MODEL_STATUS_COLOR_PULSE_MASK) {
        if (slot->modelFlags & BATTLE_MODEL_FLAG_ZOMBIE) {
            if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
                slot->modelColorCode.channels = g_battleDefaultModelColorCode;
                return;
            }
            pulsePhase = slot->statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_ZOMBIE]++;
            SetFarColor(0, 0x40, 0);
        } else if (slot->modelFlags & BATTLE_MODEL_FLAG_BERSERK) {
            pulsePhase = slot->statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_CURSE]++;
            SetFarColor(0xC0, 0x20, 0x20);
        } else if (slot->modelFlags & BATTLE_MODEL_FLAG_AURA) {
            pulsePhase = slot->statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_AURA]++;
            SetFarColor(0xFF, 0xC0, 0);
        } else if (slot->modelFlags & BATTLE_MODEL_FLAG_CURSE) {
            pulsePhase = slot->statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_CURSE]++;
            SetFarColor(0x20, 0x20, 0x20);
        } else if (slot->modelFlags & BATTLE_MODEL_FLAG_VIT_ZERO) {
            pulsePhase = slot->statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_VIT_ZERO]++;
            SetFarColor(0xA0, 0x60, 0xC0);
        }

        pulsePhase = ((pulsePhase << BATTLE_STATUS_COLOR_PHASE_SHIFT) - BATTLE_STATUS_COLOR_PHASE_OFFSET) &
                     BATTLE_STATUS_COLOR_PHASE_MASK;
        blendFactor = (rsin(pulsePhase) + ONE) / BATTLE_STATUS_COLOR_BLEND_DIVISOR + BATTLE_STATUS_COLOR_BLEND_BASE;
        DpqColor(&g_battleDefaultModelColorCode, blendFactor, &slot->modelColorCode.channels);
        slot->modelColorCode.channels.cd = 0;
    }
}

static void UpdateBattleEntityStatusRotation(BattleEffectSlot *slot) {
    BattleScriptState *partyScriptState;
    BattleEntityStatusState *statusState;
    u8 scriptId;
    s32 nonDefaultScript;
    s32 modelFlags;
    s32 rotationAngle;

    if (slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE) {
        return;
    }

    if (slot->entityId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        partyScriptState = slot->scriptState;
        scriptId = partyScriptState->scriptId;

        if (scriptId == BATTLE_ANIMATION_SCRIPT_ACTION_READY) {
            return;
        }

        nonDefaultScript = scriptId != partyScriptState->defaultScriptId;
        if (scriptId == BATTLE_ANIMATION_SCRIPT_RUN) {
            if ((nonDefaultScript ^ 1) == 0) {
                goto updateRotation;
            }
            return;
        }
        if (!nonDefaultScript) {
            goto updateRotation;
        }
        return;
    } else {
        BattleScriptState *enemyScriptState = slot->scriptState;
        if (enemyScriptState->scriptId != enemyScriptState->defaultScriptId &&
            enemyScriptState->scriptId != BATTLE_ANIMATION_SCRIPT_BATTLE_ENTRY) {
            return;
        }
    }

updateRotation:
    modelFlags = slot->modelFlags;
    if (modelFlags & BATTLE_MODEL_FLAG_CONFUSE) {
        statusState = slot->statusState;
        rotationAngle = statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_CONFUSE]++
            << BATTLE_STATUS_PHASE_SHIFT;
        RotMatrixY(rotationAngle, &slot->mtx);
    } else if (modelFlags & BATTLE_MODEL_FLAG_BACK_ATTACK) {
        RotMatrixY(BATTLE_ANGLE_HALF_TURN, &slot->mtx);
    }
}

typedef struct {
    s16 x;
    s16 y;
    u16 depth;
    u16 reserved;
} BattleStatusCountdownPoint;

union BattleStatusOrderingTable {
    BattleGfx graphics;
    u32 buckets[sizeof(BattleGfx) / sizeof(u32)];
};

void DrawBattleStatusCountdown(const BattleStatusCountdownPoint *point, s32 timer, u32 color) {
    u8 digits[BATTLE_STATUS_COUNTDOWN_BUFFER_SIZE];
    u8 *nextDigit;
    u32 screenPosition;
    union BattleStatusOrderingTable *orderingTable;

    if (timer == BATTLE_STATUS_TIMER_INACTIVE) {
        return;
    }

    if (timer < 0) {
        timer = 0;
    }

    timer = (timer + BATTLE_STATUS_COUNTDOWN_TICK_BIAS) / BATTLE_STATUS_COUNTDOWN_TICKS_PER_UNIT;
    nextDigit = digits;
    if (timer >= BATTLE_STATUS_COUNTDOWN_DECIMAL_RADIX) {
        s32 tens = timer / BATTLE_STATUS_COUNTDOWN_DECIMAL_RADIX;
        screenPosition = ((u32)point->y << 16) |
                         ((point->x - BATTLE_STATUS_COUNTDOWN_DIGIT_WIDTH) & BATTLE_STATUS_COUNTDOWN_X_MASK);
        timer -= tens * BATTLE_STATUS_COUNTDOWN_DECIMAL_RADIX;
        *nextDigit++ = ICON_DIGIT_0 + tens;
    } else {
        screenPosition = ((u32)point->y << 16) |
                         ((point->x - BATTLE_STATUS_COUNTDOWN_DIGIT_WIDTH / 2) & BATTLE_STATUS_COUNTDOWN_X_MASK);
    }

    *nextDigit++ = ICON_DIGIT_0 + timer;
    *nextDigit = 0;

    orderingTable = (union BattleStatusOrderingTable *)GetBattleGraphics();
    DrawBattleIconString(
        &orderingTable->buckets[BATTLE_STATUS_COUNTDOWN_BUCKET_BASE + (point->depth >> BATTLE_STATUS_COUNTDOWN_DEPTH_SHIFT)],
        screenPosition, digits, color);
    DrawBattleIconString(GetBattleGraphics()->leadingOT, screenPosition, digits, color | BATTLE_STATUS_COUNTDOWN_SEMITRANSPARENT);
}

typedef struct {
    SVECTOR worldPosition;
    union {
        BattleStatusCountdownPoint point;
        s32 packed;
    } projected;
    s32 depthCue;
    s32 projectionFlags;
} BattleStatusCountdownProjection;

/* The original tests the GTE mask against the depth cue output, not projectionFlags. */
static void RenderBattleEntityStatusCountdowns(BattleEffectSlot *slot) {
    const union BattleModelColorCode petrifyingColor = { 0xFFFFFF };
    const union BattleModelColorCode doomColor = { 0x0000FF };
    BattleStatusCountdownProjection *projection;

    projection = AllocateBattleScratchpad(sizeof(BattleStatusCountdownProjection));
    CalculateBattleModelPointWorldPosition(slot, BATTLE_MODEL_POINT_EFFECT_ANCHOR_F0, ONE, &projection->worldPosition);
    LoadBattleCameraMatrixToGTE();

    projection->projected.point.depth = RotTransPers(
        &projection->worldPosition, &projection->projected.packed,
        &projection->depthCue, &projection->projectionFlags
    );
    projection->projected.point.y -= BATTLE_STATUS_COUNTDOWN_ROW_HEIGHT;
    if (!(projection->depthCue & (BATTLE_STATUS_COUNTDOWN_DIVIDE_OVERFLOW | BATTLE_STATUS_COUNTDOWN_DEPTH_SATURATED))) {
        if (slot->modelFlags & BATTLE_MODEL_FLAG_PETRIFYING) {
            DrawBattleStatusCountdown(
                &projection->projected.point,
                g_battleSystem.entities[slot - g_battleEntitySlots].statusTimers[BATTLE_STATUS_TIMER_INDEX_PETRIFYING],
                petrifyingColor.packed
            );
            projection->projected.point.y -= BATTLE_STATUS_COUNTDOWN_ROW_HEIGHT;
        }
        if (slot->modelFlags & BATTLE_MODEL_FLAG_DOOM) {
            DrawBattleStatusCountdown(
                &projection->projected.point,
                g_battleSystem.entities[slot - g_battleEntitySlots].statusTimers[BATTLE_STATUS_TIMER_INDEX_DOOM],
                doomColor.packed
            );
        }
    }

    ReleaseBattleScratchpad(sizeof(BattleStatusCountdownProjection));
}

static void UpdateBattleEntityFloatHeight(BattleEffectSlot *slot) {
    BattleScriptState *scriptState;
    BattleEntityStatusState *statusState;
    s32 heightFactorFixed;

    if (slot->stateFlags.fields.secondaryFlags & BATTLE_SLOT_FLAG2_EXTERNAL_ANIMATION_ACTIVE) {
        return;
    }

    scriptState = slot->scriptState;
    if (scriptState->scriptId != scriptState->defaultScriptId &&
        scriptState->scriptId != BATTLE_ANIMATION_SCRIPT_BATTLE_ENTRY) {
        return;
    }
    if (!(slot->modelFlags & BATTLE_MODEL_FLAG_FLOAT)) {
        return;
    }

    statusState = slot->statusState;
    heightFactorFixed = (rsin(statusState->modelFlagCounters[BATTLE_MODEL_STATUS_INDEX_FLOAT]++
                              << BATTLE_STATUS_PHASE_SHIFT) + ONE) / 2;
    slot->pos.pad = (-(heightFactorFixed * BATTLE_FLOAT_BOB_HEIGHT_RANGE) >> BATTLE_FLOAT_FIXED_POINT_SHIFT)
        - BATTLE_FLOAT_BASE_HEIGHT;
}

void UpdateBattleEntityStatusEffects(BattleEffectSlot *slot) {
    s32 modelFlagIndex;

    slot->pos.pad = 0;
    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COLOR)) {
        if (slot->modelFlags & BATTLE_MODEL_STATUS_COLOR_MASK) {
            UpdateBattleEntityStatusColor(slot);
        } else {
            slot->modelColorCode.channels = g_battleDefaultModelColorCode;
        }
    }

    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_SUPPRESS_STATUS_ROTATION) &&
        (slot->modelFlags & (BATTLE_MODEL_FLAG_BACK_ATTACK | BATTLE_MODEL_FLAG_CONFUSE))) {
        UpdateBattleEntityStatusRotation(slot);
    }

    if (!(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_SUPPRESS_FLOAT_HEIGHT) &&
        (slot->modelFlags & BATTLE_MODEL_FLAG_FLOAT)) {
        UpdateBattleEntityFloatHeight(slot);
    }

    if (!(g_battleStateFlags & (BATTLE_STATE_FLAG_ACTION_EFFECT_ACTIVE | BATTLE_STATE_FLAG_SUPPRESS_STATUS_OVERLAYS))) {
        if (!(slot->stateFlags.packed & (BATTLE_SLOT_FLAG_HIDDEN | BATTLE_SLOT_FLAG_SUPPRESS_STATUS_COUNTDOWN)) &&
            (slot->modelFlags & (BATTLE_MODEL_FLAG_PETRIFYING | BATTLE_MODEL_FLAG_DOOM))) {
            RenderBattleEntityStatusCountdowns(slot);
        }

        if ((slot->modelFlags & BATTLE_MODEL_STATUS_SPRITE_MASK) &&
            !(slot->stateFlags.fields.flags & BATTLE_SLOT_FLAG_HIDDEN)) {
            for (modelFlagIndex = 0; modelFlagIndex < BATTLE_MODEL_FLAG_BIT_COUNT; modelFlagIndex++) {
                u32 spriteFlagMask = (1U << modelFlagIndex) & BATTLE_MODEL_STATUS_SPRITE_MASK;

                if (slot->modelFlags & spriteFlagMask) {
                    slot->statusState->modelFlagCounters[modelFlagIndex] =
                        UpdateBattleModelStatusSprite(slot, modelFlagIndex, slot->statusState->modelFlagCounters[modelFlagIndex]);
                }
            }
        }
    }
}

static s32 LoadBattlePartyModelResources(BattleTaskHeader *taskHeader);
static s32 LoadBattlePartyWeaponResources(BattleTaskHeader *taskHeader);
static s32 LoadBattlePartyIntegratedWeaponResources(BattleTaskHeader *taskHeader);

void ProcessBattleStageTasks(void) {
    struct BattleTaskPool *pool = g_battleStageTaskPoolPtr;
    if (pool != NULL) {
        ProcessBattleTaskPool(pool);
    }
}

void ResetBattleStageTasksAndScreenTints(void) {
    BattleTint *model = g_battleStageModelTints;
    EffectMesh *mesh = &model->mesh;
    u8 *animationFlags = &model->animationFlags;
    s32 modelIndex = 0;

    g_battleStageTaskPoolPtr = NULL;
    D_800EF734 = 0;

    do {
        model->animationObject.mesh = mesh;
        model->control.packed &= ~BATTLE_STAGE_MODEL_FLAG_0100;
        model->control.packed &= ~BATTLE_STAGE_MODEL_FLAG_0200;
        model->control.packed &= ~BATTLE_STAGE_MODEL_FLAG_0400;
        model->control.fields.level = 0;
        *animationFlags = 0;
        modelIndex++;
    } while (modelIndex < BATTLE_SCREEN_TINT_COUNT &&
             (model = &g_battleStageModelTints[modelIndex],
              mesh = &g_battleStageModelTints[modelIndex].mesh,
              animationFlags = &g_battleStageModelTints[modelIndex].animationFlags, 1));

    D_800EF7E8 = 0;
}

s32 LoadBattleStageOverlay(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;
    s32 colorIndex;
    u16 *paletteColor;

    switch (task->state) {
    case BATTLE_STAGE_LOAD_REQUEST:
        FlushInstructionCache();
        RequestCompressedBattleResourceLoad(queueEntry->arguments.stageResourceId, (u8 *)EnterBattleStageOverlay);
        g_battleStageModelTints[0].control.fields.stageOverlayId = queueEntry->arguments.stageResourceId;
        task->state++;
        break;

    case BATTLE_STAGE_LOAD_WAIT_FOR_DATA:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        EnterBattleStageOverlay(BATTLE_STAGE_OVERLAY_INITIALIZE_MODELS);
        InitializeBattleDisplayAndUi();
        g_battleStateFlags |= BATTLE_RENDER_FLAG_VRAM_TRANSFER_PASS;
        EnterBattleStageOverlay(BATTLE_STAGE_OVERLAY_QUEUE_TEXTURE_UPLOAD);

        g_battleStagePalette = (BattleStagePalette *)g_battlePacketCursor;
        paletteColor = g_battleStagePalette->colors;
        *paletteColor = BATTLE_STAGE_PALETTE_TRANSPARENT;
        paletteColor = &g_battleStagePalette->colors[1];
        for (colorIndex = 1; colorIndex < BATTLE_STAGE_PALETTE_COLOR_COUNT; colorIndex++) {
            *paletteColor++ = BATTLE_STAGE_PALETTE_SEMITRANSPARENT_GRAY;
        }
        g_battlePacketCursor = (u8 *)&((BattleStagePalette *)g_battlePacketCursor)[1];
        QueueBattleVramImageUpload(&g_battleStagePaletteVramRect, g_battleStagePalette->uploadWords);
        task->state++;
        break;

    case BATTLE_STAGE_LOAD_UPLOAD_DELAY:
        task->state++;
        break;

    case BATTLE_STAGE_LOAD_COMPLETE:
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

s32 InitializeBattleStageTasksAndStartFadeIn(BattleTaskHeader *taskHeader) {
    BattleEffectHandlerState *task = (BattleEffectHandlerState *)taskHeader;
    BattleActionQueueEntry *queueEntry = task->queueEntry;

    switch (task->state) {
    case BATTLE_EFFECT_HANDLER_STATE_INIT:
        g_battleStageTaskPoolPtr = EnterBattleStageOverlay(BATTLE_STAGE_OVERLAY_INITIALIZE_TASKS);
        task->state++;

    case BATTLE_EFFECT_HANDLER_STATE_READY:
        queueEntry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FINISHED;
        StartBattleScreenFadeIn(BATTLE_STAGE_FADE_IN_DURATION);
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

/* The stage queue only produces load and initialize commands; 1001 has no producer. */
s32 DispatchBattleStageCommand(BattleActionQueueEntry *queueEntry) {
    BattleEffectHandlerState *handler;

    switch (queueEntry->commandId) {
    case BATTLE_QUEUE_COMMAND_LOAD_STAGE_OVERLAY:
        handler = AllocateBattleActionQueueHandlerTask(LoadBattleStageOverlay);
        break;

    case BATTLE_QUEUE_COMMAND_INITIALIZE_STAGE_AND_FADE_IN:
        handler = AllocateBattleActionQueueHandlerTask(InitializeBattleStageTasksAndStartFadeIn);
        break;
    }

    handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
    handler->queueEntry = queueEntry;
    return BATTLE_ACTION_QUEUE_STATE_WAITING_FOR_HANDLER;
}

void SaveBattleCameraState(void) {
    g_battleSavedCameraPosition = g_battleCameraPosition;
    g_battleSavedCameraTargetPosition = g_battleCameraTargetPosition;
    g_battleSavedProjectionDistance = g_battleProjectionDistance;
    g_battleSavedCameraRoll = g_battleCameraRoll;
}

void OffsetBattleCameraAlongViewAxis(s32 distance) {
    VECTOR *outwardDirection = AllocateBattleScratchpad(sizeof(VECTOR));

    outwardDirection->vx = g_battleCameraPosition.vx - g_battleCameraTargetPosition.vx;
    outwardDirection->vy = g_battleCameraPosition.vy - g_battleCameraTargetPosition.vy;
    outwardDirection->vz = g_battleCameraPosition.vz - g_battleCameraTargetPosition.vz;
    VectorNormal(outwardDirection, outwardDirection);
    g_battleCameraPosition.vx += (s32)((u32)outwardDirection->vx * distance) >> BATTLE_CAMERA_BLEND_SHIFT;
    g_battleCameraPosition.vy += (s32)((u32)outwardDirection->vy * distance) >> BATTLE_CAMERA_BLEND_SHIFT;
    g_battleCameraPosition.vz += (s32)((u32)outwardDirection->vz * distance) >> BATTLE_CAMERA_BLEND_SHIFT;
    ReleaseBattleScratchpad(sizeof(VECTOR));
}

typedef struct {
    SVECTOR rollRotation;
    SVECTOR rotatedCameraPosition;
    SVECTOR rotatedCameraTargetPosition;
    MATRIX rollMatrix;
} BattleCameraMatrixWork;

void UpdateBattleCameraMatrix(void) {
    BattleCameraMatrixWork *cameraWork;
    MATRIX *cameraMatrix;
    s32 cameraTranslationX;
    s32 translationOffsetX;
    s32 translationOffsetY;
    s32 translationOffsetZ;

    if (g_battleCameraRoll != 0) {
        cameraWork = AllocateBattleScratchpad(sizeof(BattleCameraMatrixWork));

        cameraWork->rollRotation.vx = cameraWork->rollRotation.vy = 0;
        cameraWork->rollRotation.vz = g_battleCameraRoll;

        RotMatrixYXZ(
            &cameraWork->rollRotation,
            &cameraWork->rollMatrix
        );

        ApplyMatrixSV(
            &cameraWork->rollMatrix,
            &g_battleCameraPosition,
            &cameraWork->rotatedCameraPosition
        );

        ApplyMatrixSV(
            &cameraWork->rollMatrix,
            &g_battleCameraTargetPosition,
            &cameraWork->rotatedCameraTargetPosition
        );

        g_battleCameraTargetDistance = BuildBattleCameraLookAtMatrix(
            &cameraWork->rotatedCameraPosition,
            &cameraWork->rotatedCameraTargetPosition,
            &g_battleCameraMatrix
        );

        MulMatrix0(
            &g_battleCameraMatrix,
            &cameraWork->rollMatrix,
            &g_battleCameraMatrix
        );

        ReleaseBattleScratchpad(sizeof(BattleCameraMatrixWork));
    } else {
        g_battleCameraTargetDistance = BuildBattleCameraLookAtMatrix(
            &g_battleCameraPosition,
            &g_battleCameraTargetPosition,
            &g_battleCameraMatrix
        );
    }

    cameraMatrix = &g_battleCameraMatrix;

    translationOffsetX = g_battleCameraTranslationOffset.vx;
    cameraTranslationX = cameraMatrix->t[0];
    translationOffsetY = g_battleCameraTranslationOffset.vy;
    translationOffsetZ = g_battleCameraTranslationOffset.vz;

    g_battleCameraTranslationOffset.vx = g_battleCameraTranslationOffset.vy = g_battleCameraTranslationOffset.vz = 0;

    cameraMatrix->t[0] = cameraTranslationX + translationOffsetX;
    cameraMatrix->t[1] += translationOffsetY;
    cameraMatrix->t[2] += translationOffsetZ;
}

void LoadBattleCameraMatrixToGTE(void) {
    LoadBattleTransformMatrixToGTE(&g_battleCameraMatrix);
}

static void ComposeAndLoadBattleCameraMatrixToGTE(MATRIX *localMatrix) {
    MATRIX composedMatrix;

    CompMatrix(&g_battleCameraMatrix, localMatrix, &composedMatrix);
    LoadBattleTransformMatrixToGTE(&composedMatrix);
}

typedef struct {
    SVECTOR position;
    MATRIX transform;
} BattleCameraReferenceWork;

void TransformBattleCameraPoint(const s16 *inputX, const s16 *inputY, const s16 *inputZ,
                                u8 referenceId, s16 *outputX, s16 *outputY, s16 *outputZ) {
    BattleCameraReferenceWork *work;
    MATRIX *transform;

    if (referenceId == BATTLE_CAMERA_REFERENCE_UNTRANSFORMED) {
        *outputX = *inputX;
        *outputY = *inputY;
        *outputZ = *inputZ;
        return;
    }

    work = AllocateBattleScratchpad(sizeof(BattleCameraReferenceWork));
    transform = BuildBattleCameraReferenceTransform(referenceId, &work->transform);
    if (transform != NULL) {
        if (!(g_battleStateFlags & BATTLE_STATE_MIRROR_CAMERA_COORDINATES)) {
            work->position.vx = *inputX;
        } else {
            work->position.vx = -*inputX;
        }
        work->position.vy = *inputY;
        work->position.vz = *inputZ;
        ApplyMatrixSV(transform, &work->position, &work->position);
        *outputX = work->position.vx + (s16)transform->t[0];
        *outputY = work->position.vy + (s16)transform->t[1];
        *outputZ = work->position.vz + (s16)transform->t[2];
    } else {
        *outputX = *inputX;
        *outputY = *inputY;
        if (!(g_battleStateFlags & BATTLE_STATE_MIRROR_CAMERA_COORDINATES)) {
            *outputZ = *inputZ;
        } else {
            *outputZ = -*inputZ;
        }
    }
    ReleaseBattleScratchpad(sizeof(BattleCameraReferenceWork));
}

typedef struct {
    SVECTOR start;
    SVECTOR end;
} BattleCameraPointBlendWork;

void BlendBattleCameraReferencePoints(const SVECTOR *position, u8 startReferenceId, u8 endReferenceId,
                                      s32 blendFactor, SVECTOR *blendedPosition) {
    BattleCameraPointBlendWork *work = AllocateBattleScratchpad(sizeof(BattleCameraPointBlendWork));

    TransformBattleCameraPoint(&position->vx, &position->vy, &position->vz, startReferenceId,
                               &work->start.vx, &work->start.vy, &work->start.vz);
    TransformBattleCameraPoint(&position->vx, &position->vy, &position->vz, endReferenceId,
                               &work->end.vx, &work->end.vy, &work->end.vz);
    LoadAverageShort12(&work->start, &work->end, BATTLE_CAMERA_BLEND_COMPLETE - blendFactor,
                       blendFactor, blendedPosition);
    ReleaseBattleScratchpad(sizeof(BattleCameraPointBlendWork));
}

s16 ResolveBattleCameraArgument(s32 cameraArgument) {
    if (cameraArgument & BATTLE_CAMERA_ARGUMENT_VARIABLE_FLAG) {
        return g_battleCameraScriptLocalVariables[cameraArgument & BATTLE_CAMERA_ARGUMENT_INDEX_MASK];
    }
    return (s16)cameraArgument;
}


s16 *ReadBattleCameraAnimationSegment(s16 *scriptCursor, BattleCameraAnimationWork *work) {
    s16 keyIndex;
    s16 segmentDuration;

    if (*scriptCursor == BATTLE_CAMERA_ANIMATION_END) {
        return NULL;
    }
    keyIndex = segmentDuration = 0;
    work->segmentFlags.value = *scriptCursor++;

    switch (work->segmentFlags.fields.projectionMode) {
    case BATTLE_CAMERA_SEGMENT_RESET:
        work->startProjectionDistance = work->endProjectionDistance = BATTLE_CAMERA_PROJECTION_DEFAULT;
        break;
    case BATTLE_CAMERA_SEGMENT_CONSTANT:
        work->startProjectionDistance = work->endProjectionDistance = *scriptCursor++;
        break;
    case BATTLE_CAMERA_SEGMENT_INTERPOLATE:
        work->startProjectionDistance = *scriptCursor++;
        work->endProjectionDistance = *scriptCursor++;
        break;
    }

    switch (work->segmentFlags.fields.rollMode) {
    case BATTLE_CAMERA_SEGMENT_RETAIN:
        work->startRollAngle = work->endRollAngle = g_battleCameraRoll;
        break;
    case BATTLE_CAMERA_SEGMENT_RESET:
        work->startRollAngle = work->endRollAngle = 0;
        break;
    case BATTLE_CAMERA_SEGMENT_CONSTANT:
        work->startRollAngle = work->endRollAngle = *scriptCursor++;
        break;
    case BATTLE_CAMERA_SEGMENT_INTERPOLATE:
        work->startRollAngle = *scriptCursor++;
        work->endRollAngle = *scriptCursor++;
        break;
    }

    switch (work->segmentFlags.fields.transformKeyframes) {
    case BATTLE_CAMERA_TRANSFORM_ON_SAMPLE:
        while (*scriptCursor >= 0) {
            work->keyTimes[keyIndex] = segmentDuration;
            segmentDuration += (u16)*scriptCursor++ * BATTLE_CAMERA_TICKS_PER_FRAME;
            work->positionReferenceIds[keyIndex] = *scriptCursor++;
            work->positionX[keyIndex] = *scriptCursor++;
            work->positionY[keyIndex] = *scriptCursor++;
            work->positionZ[keyIndex] = *scriptCursor++;
            work->targetReferenceIds[keyIndex] = *scriptCursor++;
            work->targetX[keyIndex] = *scriptCursor++;
            work->targetY[keyIndex] = *scriptCursor++;
            work->targetZ[keyIndex] = *scriptCursor++;
            keyIndex++;
        }
        break;
    case BATTLE_CAMERA_TRANSFORM_ON_LOAD:
        while (*scriptCursor >= 0) {
            work->keyTimes[keyIndex] = segmentDuration;
            segmentDuration += (u16)*scriptCursor++ * BATTLE_CAMERA_TICKS_PER_FRAME;
            TransformBattleCameraPoint(
                &scriptCursor[BATTLE_CAMERA_KEY_POSITION_X], &scriptCursor[BATTLE_CAMERA_KEY_POSITION_Y],
                &scriptCursor[BATTLE_CAMERA_KEY_POSITION_Z], scriptCursor[BATTLE_CAMERA_KEY_POSITION_REFERENCE],
                &work->positionX[keyIndex], &work->positionY[keyIndex], &work->positionZ[keyIndex]);
            TransformBattleCameraPoint(
                &scriptCursor[BATTLE_CAMERA_KEY_TARGET_X], &scriptCursor[BATTLE_CAMERA_KEY_TARGET_Y],
                &scriptCursor[BATTLE_CAMERA_KEY_TARGET_Z], scriptCursor[BATTLE_CAMERA_KEY_TARGET_REFERENCE],
                &work->targetX[keyIndex], &work->targetY[keyIndex], &work->targetZ[keyIndex]);
            scriptCursor += BATTLE_CAMERA_KEY_POINT_WORDS;
            work->positionReferenceIds[keyIndex] = work->targetReferenceIds[keyIndex] =
                BATTLE_CAMERA_REFERENCE_UNTRANSFORMED;
            keyIndex++;
        }
        break;
    }

    if (keyIndex >= BATTLE_CAMERA_SPLINE_MIN_KEYS) {
        BuildBattleCameraPointSpline(work->keyTimes, work->positionX, work->positionY, work->positionZ,
                                     keyIndex, work->positionCoefficientsX, work->positionCoefficientsY,
                                     work->positionCoefficientsZ);
        BuildBattleCameraPointSpline(work->keyTimes, work->targetX, work->targetY, work->targetZ,
                                     keyIndex, work->targetCoefficientsX, work->targetCoefficientsY,
                                     work->targetCoefficientsZ);
    }
    if (work->segmentFlags.fields.easingPasses == BATTLE_CAMERA_SAVE_STATE_EASING) {
        SaveBattleCameraState();
    }
    work->keyCount = keyIndex;
    work->segmentDuration = segmentDuration;
    work->segmentElapsedTime = 0;
    return scriptCursor + 1;
}

s32 EaseBattleCameraProgress(s32 progress, BattleCameraSegmentFlags segmentFlags) {
    s32 passIndex;

    if (segmentFlags.easingPasses > 0) {
        for (passIndex = 0; passIndex < segmentFlags.easingPasses; passIndex++) {
            progress = rsin(progress / BATTLE_CAMERA_QUARTER_TURN_DIVISOR);
        }
    } else if (segmentFlags.easingPasses < 0) {
        for (passIndex = 0; passIndex > segmentFlags.easingPasses; passIndex--) {
            progress = ONE - rcos(progress / BATTLE_CAMERA_QUARTER_TURN_DIVISOR);
        }
    }
    return progress;
}


typedef struct {
    SVECTOR point;
    SVECTOR targetPoint;
} BattleCameraSample;

s32 UpdateBattleCameraAnimationTask(BattleTaskHeader *taskHeader) {
    BattleCameraAnimationTask *task = (BattleCameraAnimationTask *)taskHeader;
    BattleCameraAnimationWork *work = task->work;
    BattleCameraSample *sample;
    s32 blendFactor;
    s32 sampleTime;
    s32 keyIndex;
    s32 lastKeyIndex;

    while (work->segmentElapsedTime >= work->segmentDuration) {
        work->scriptCursor = ReadBattleCameraAnimationSegment(work->scriptCursor, work);
        if (work->scriptCursor == NULL) {
            g_battleCameraAnimationFlags.value &= ~(1 << work->animationIndex);
            work->animationIndex = BATTLE_CAMERA_ANIMATION_WORK_SLOT_FREE;
            return BATTLE_TASK_FINISHED;
        }
    }

    sample = AllocateBattleScratchpad(sizeof(BattleCameraSample));
    switch (work->keyCount) {
    case 1:
        if (!work->segmentFlags.fields.transformKeyframes || work->segmentElapsedTime == 0) {
            TransformBattleCameraPoint(
                &work->positionX[0], &work->positionY[0], &work->positionZ[0], work->positionReferenceIds[0],
                &work->cameraPosition.vx, &work->cameraPosition.vy, &work->cameraPosition.vz);
            TransformBattleCameraPoint(
                &work->targetX[0], &work->targetY[0], &work->targetZ[0], work->targetReferenceIds[0],
                &work->cameraTargetPosition.vx, &work->cameraTargetPosition.vy, &work->cameraTargetPosition.vz);
        }
        break;
    case 2:
        if (work->segmentElapsedTime < work->keyTimes[1]) {
            blendFactor = EaseBattleCameraProgress(
                (work->segmentElapsedTime << BATTLE_CAMERA_BLEND_SHIFT) / work->keyTimes[1],
                work->segmentFlags.fields);
            sample->point.vx = work->positionX[0] +
                (((work->positionX[1] - work->positionX[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            sample->point.vy = work->positionY[0] +
                (((work->positionY[1] - work->positionY[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            sample->point.vz = work->positionZ[0] +
                (((work->positionZ[1] - work->positionZ[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            if (work->positionReferenceIds[0] != work->positionReferenceIds[1]) {
                BlendBattleCameraReferencePoints(&sample->point, work->positionReferenceIds[0],
                                                 work->positionReferenceIds[1], blendFactor, &work->cameraPosition);
            } else {
                TransformBattleCameraPoint(&sample->point.vx, &sample->point.vy, &sample->point.vz,
                                           work->positionReferenceIds[0], &work->cameraPosition.vx,
                                           &work->cameraPosition.vy, &work->cameraPosition.vz);
            }
            sample->point.vx = work->targetX[0] +
                (((work->targetX[1] - work->targetX[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            sample->point.vy = work->targetY[0] +
                (((work->targetY[1] - work->targetY[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            sample->point.vz = work->targetZ[0] +
                (((work->targetZ[1] - work->targetZ[0]) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
            if (work->targetReferenceIds[0] != work->targetReferenceIds[1]) {
                BlendBattleCameraReferencePoints(&sample->point, work->targetReferenceIds[0],
                                                 work->targetReferenceIds[1], blendFactor, &work->cameraTargetPosition);
            } else {
                TransformBattleCameraPoint(&sample->point.vx, &sample->point.vy, &sample->point.vz,
                                           work->targetReferenceIds[0], &work->cameraTargetPosition.vx,
                                           &work->cameraTargetPosition.vy, &work->cameraTargetPosition.vz);
            }
        } else {
            sample->point.vx = work->positionX[1];
            sample->point.vy = work->positionY[1];
            sample->point.vz = work->positionZ[1];
            TransformBattleCameraPoint(&sample->point.vx, &sample->point.vy, &sample->point.vz,
                                       work->positionReferenceIds[1], &work->cameraPosition.vx,
                                       &work->cameraPosition.vy, &work->cameraPosition.vz);
            sample->point.vx = work->targetX[1];
            sample->point.vy = work->targetY[1];
            sample->point.vz = work->targetZ[1];
            TransformBattleCameraPoint(&sample->point.vx, &sample->point.vy, &sample->point.vz,
                                       work->targetReferenceIds[1], &work->cameraTargetPosition.vx,
                                       &work->cameraTargetPosition.vy, &work->cameraTargetPosition.vz);
        }
        break;
    default:
        blendFactor = EaseBattleCameraProgress(
            (work->segmentElapsedTime << BATTLE_CAMERA_BLEND_SHIFT) / work->segmentDuration,
            work->segmentFlags.fields);
        sampleTime = (work->segmentDuration * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT;
        lastKeyIndex = work->keyCount - 1;
        if (sampleTime < work->keyTimes[lastKeyIndex]) {
            EvaluateBattleCameraPointSpline(sampleTime, work->keyTimes, work->positionX, work->positionY,
                                            work->positionZ, work->keyCount, work->positionCoefficientsX,
                                            work->positionCoefficientsY, work->positionCoefficientsZ, &sample->point);
            EvaluateBattleCameraPointSpline(sampleTime, work->keyTimes, work->targetX, work->targetY,
                                            work->targetZ, work->keyCount, work->targetCoefficientsX,
                                            work->targetCoefficientsY, work->targetCoefficientsZ, &sample->targetPoint);
            keyIndex = 0;
            while (sampleTime >= work->keyTimes[keyIndex]) {
                keyIndex++;
            }
            blendFactor = sampleTime - work->keyTimes[keyIndex - 1];
            blendFactor = (blendFactor << BATTLE_CAMERA_BLEND_SHIFT) /
                          (work->keyTimes[keyIndex] - work->keyTimes[keyIndex - 1]);
            if (work->positionReferenceIds[keyIndex] != work->positionReferenceIds[keyIndex - 1]) {
                BlendBattleCameraReferencePoints(&sample->point, work->positionReferenceIds[keyIndex - 1],
                                                 work->positionReferenceIds[keyIndex], blendFactor, &work->cameraPosition);
            } else {
                TransformBattleCameraPoint(&sample->point.vx, &sample->point.vy, &sample->point.vz,
                                           work->positionReferenceIds[keyIndex], &work->cameraPosition.vx,
                                           &work->cameraPosition.vy, &work->cameraPosition.vz);
            }
            if (work->targetReferenceIds[keyIndex] != work->targetReferenceIds[keyIndex - 1]) {
                BlendBattleCameraReferencePoints(&sample->targetPoint, work->targetReferenceIds[keyIndex - 1],
                                                 work->targetReferenceIds[keyIndex], blendFactor, &work->cameraTargetPosition);
            } else {
                TransformBattleCameraPoint(&sample->targetPoint.vx, &sample->targetPoint.vy, &sample->targetPoint.vz,
                                           work->targetReferenceIds[keyIndex], &work->cameraTargetPosition.vx,
                                           &work->cameraTargetPosition.vy, &work->cameraTargetPosition.vz);
            }
        } else {
            TransformBattleCameraPoint(
                &work->positionX[lastKeyIndex], &work->positionY[lastKeyIndex], &work->positionZ[lastKeyIndex],
                work->positionReferenceIds[lastKeyIndex], &work->cameraPosition.vx,
                &work->cameraPosition.vy, &work->cameraPosition.vz);
            TransformBattleCameraPoint(
                &work->targetX[lastKeyIndex], &work->targetY[lastKeyIndex], &work->targetZ[lastKeyIndex],
                work->targetReferenceIds[lastKeyIndex], &work->cameraTargetPosition.vx,
                &work->cameraTargetPosition.vy, &work->cameraTargetPosition.vz);
        }
        break;
    }

    if (!(g_battleStateFlags & (BATTLE_STATE_ANIMATION_PAUSED | BATTLE_STATE_CAMERA_SCRIPT_PAUSED))) {
        work->segmentElapsedTime += BATTLE_CAMERA_TICKS_PER_FRAME;
    }
    blendFactor = (work->segmentElapsedTime << BATTLE_CAMERA_BLEND_SHIFT) / work->segmentDuration;
    g_battleProjectionDistance = work->startProjectionDistance +
        (((work->endProjectionDistance - work->startProjectionDistance) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
    g_battleCameraRoll = work->startRollAngle +
        (((work->endRollAngle - work->startRollAngle) * blendFactor) >> BATTLE_CAMERA_BLEND_SHIFT);
    ReleaseBattleScratchpad(sizeof(BattleCameraSample));
    return BATTLE_TASK_RUNNING;
}

struct BattleCameraAnimationCollection {
    u16 setCount;
    u16 setOffsets[0];
};

void StartBattleCameraAnimation(struct BattleCameraAnimationCollection *collection, s32 animationId) {
    s32 setIndex;
    s16 *animationSet;
    BattleCameraAnimationTask *task;
    BattleCameraAnimationWork *work;
    s32 workSlotIndex;

    if (collection == NULL) {
        return;
    }
    setIndex = (animationId >> BATTLE_CAMERA_ANIMATION_SET_SHIFT) & BATTLE_CAMERA_ANIMATION_SET_MASK;
    animationId &= BATTLE_CAMERA_ANIMATION_INDEX_MASK;
    if (setIndex >= collection->setCount) {
        return;
    }
    animationSet = (s16 *)((u8 *)collection + collection->setOffsets[setIndex]);
    if (!(g_battleCameraAnimationFlags.value & BATTLE_CAMERA_ANIMATION_CONTROL_MASK)) {
        g_battleTargetProjectionAndCameraFlags |= BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG;
    }
    task = AllocateAndAppendBattleTask(&g_battleCameraAnimationTaskPool, UpdateBattleCameraAnimationTask);
    if (task == NULL) {
        return;
    }

    work = g_battleCameraAnimationWorkSlots;
    for (workSlotIndex = 0; workSlotIndex < BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT; workSlotIndex++) {
        if (work->animationIndex == BATTLE_CAMERA_ANIMATION_WORK_SLOT_FREE) {
            break;
        }
        work++;
    }
    task->work = work;
    work->animationIndex = animationId;
    g_battleCurrentCameraAnimation = work;
    work->segmentElapsedTime = work->segmentDuration = 0;
    work->scriptCursor = &animationSet[animationSet[animationId]];
    g_battleCameraReturnBlend = 0;
    g_battleCameraAnimationFlags.value |= 1 << animationId;
}

void UpdateBattleCameraAnimation(void) {
    if (!(g_battleStateFlags & (BATTLE_STATE_ANIMATION_PAUSED | BATTLE_STATE_CAMERA_SCRIPT_PAUSED))) {
        UpdateBattleCameraScript();
    }

    ProcessBattleTaskPool(&g_battleCameraAnimationTaskPool);

    if (g_battleCameraAnimationFlags.value != 0 &&
        !(g_battleTargetProjectionAndCameraFlags & BATTLE_CAMERA_SEQUENCE_CONTROL_FLAG) &&
        GetBattleTargetSelectionNumber() == BATTLE_CAMERA_RESET_TARGET_SELECTION) {
        g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
    }

    if (g_battleCameraReturnBlend == 0) {
        if (g_battleCameraAnimationFlags.value & BATTLE_CAMERA_POSITION_UPDATE_MASK) {
            g_battleCameraPosition = g_battleAnimatedCameraPosition = g_battleCurrentCameraAnimation->cameraPosition;
            g_battleCameraTargetPosition = g_battleAnimatedCameraTargetPosition =
                g_battleCurrentCameraAnimation->cameraTargetPosition;
        }
    } else if (g_battleCameraReturnBlend < BATTLE_CAMERA_BLEND_COMPLETE) {
        LoadAverageShort12(
            &g_battleCurrentCameraAnimation->cameraPosition,
            &g_battleSavedCameraPosition,
            BATTLE_CAMERA_BLEND_COMPLETE - g_battleCameraReturnBlend,
            g_battleCameraReturnBlend,
            &g_battleCameraPosition
        );
        LoadAverageShort12(
            &g_battleCurrentCameraAnimation->cameraTargetPosition,
            &g_battleSavedCameraTargetPosition,
            BATTLE_CAMERA_BLEND_COMPLETE - g_battleCameraReturnBlend,
            g_battleCameraReturnBlend,
            &g_battleCameraTargetPosition
        );
        g_battleProjectionDistance = g_battleCurrentCameraAnimation->endProjectionDistance +
            (((g_battleSavedProjectionDistance - g_battleCurrentCameraAnimation->endProjectionDistance) *
              g_battleCameraReturnBlend) >> BATTLE_CAMERA_BLEND_SHIFT);
    } else {
        g_battleCameraPosition = g_battleSavedCameraPosition;
        g_battleCameraTargetPosition = g_battleSavedCameraTargetPosition;
        g_battleCameraReturnBlend = 0;
        g_battleProjectionDistance = g_battleSavedProjectionDistance;
        g_battleCameraRoll = g_battleSavedCameraRoll;
    }
}

void InitializeBattleCameraAnimation(void) {
    s32 workSlotIndex;
    s8 freeAnimationIndex;
    s32 variableIndex;

    ClearBattleCameraScriptCursor();
    InitializeBattleTaskPool(&g_battleCameraAnimationTaskPool, g_battleCameraAnimationTasks,
                             sizeof(BattleCameraAnimationTask), BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT);
    freeAnimationIndex = BATTLE_CAMERA_ANIMATION_WORK_SLOT_FREE;
    for (workSlotIndex = BATTLE_CAMERA_ANIMATION_WORK_SLOT_COUNT - 1; workSlotIndex >= 0; workSlotIndex--) {
        g_battleCameraAnimationWorkSlots[workSlotIndex].animationIndex = freeAnimationIndex;
    }
    for (variableIndex = BATTLE_SCRIPT_VARIABLE_BANK_SIZE - 1; variableIndex >= 0; variableIndex--) {
        g_battleCameraScriptLocalVariables[variableIndex] = 0;
    }
    g_battleCameraAnimationFlags.value = 0;
    g_battleCurrentCameraAnimation = NULL;
    g_battleCameraReturnBlend = BATTLE_CAMERA_BLEND_COMPLETE;
    g_battleActionTargetMask = 0;
    g_battleActionTargetSlotIndex = 0;
    g_battleActionActorSlotIndex = 0;
    g_battleCameraTranslationOffset.vx = g_battleCameraTranslationOffset.vy = g_battleCameraTranslationOffset.vz = 0;
    g_battleCameraRoll = 0;
    g_battleActionCameraMode = BATTLE_CAMERA_MODE_FREQUENCY_BASED;
}

void SetBattleCameraScriptPaused(s32 paused) {
    if (paused != 0) {
        g_battleStateFlags |= BATTLE_STATE_CAMERA_SCRIPT_PAUSED;
    } else {
        g_battleStateFlags &= ~BATTLE_STATE_CAMERA_SCRIPT_PAUSED;
    }
}

void BuildBattleCameraAxisSpline(const s16 *keyTimes, const s16 *coordinates, float *coefficients, s32 keyCount) {
    float intervals[BATTLE_CAMERA_KEY_CAPACITY];
    float slopesAndPivots[BATTLE_CAMERA_KEY_CAPACITY];
    s32 keyIndex;
    float multiplier;

    coefficients[0] = 0.0f;
    coefficients[keyCount - 1] = 0.0f;
    for (keyIndex = 0; keyIndex < keyCount - 1; keyIndex++) {
        intervals[keyIndex] = keyTimes[keyIndex + 1] - keyTimes[keyIndex];
        slopesAndPivots[keyIndex + 1] = (coordinates[keyIndex + 1] - coordinates[keyIndex]) / intervals[keyIndex];
    }
    coefficients[1] = slopesAndPivots[2] - slopesAndPivots[1] - intervals[0] * coefficients[0];
    slopesAndPivots[1] = 2 * (keyTimes[2] - keyTimes[0]);
    for (keyIndex = 1; keyIndex < keyCount - 2; keyIndex++) {
        multiplier = intervals[keyIndex] / slopesAndPivots[keyIndex];
        coefficients[keyIndex + 1] = slopesAndPivots[keyIndex + 2] - slopesAndPivots[keyIndex + 1] - coefficients[keyIndex] * multiplier;
        slopesAndPivots[keyIndex + 1] = 2 * (keyTimes[keyIndex + 2] - keyTimes[keyIndex]) - intervals[keyIndex] * multiplier;
    }
    coefficients[keyCount - 2] -= intervals[keyCount - 2] * coefficients[keyCount - 1];
    for (keyIndex = keyCount - 2; keyIndex > 0; keyIndex--) {
        coefficients[keyIndex] =
            (coefficients[keyIndex] - intervals[keyIndex] * coefficients[keyIndex + 1]) / slopesAndPivots[keyIndex];
    }
}

s32 EvaluateBattleCameraAxisSpline(s16 sampleTime, const s16 *keyTimes, const s16 *coordinates,
                                   const float *coefficients, s32 keyCount) {
    s32 intervalIndex = 0;
    s32 upperIndex = keyCount - 1;
    s32 middleIndex;
    float duration;
    float elapsed;
    float value;

    while (intervalIndex < upperIndex) {
        middleIndex = (intervalIndex + upperIndex) / 2;
        if (keyTimes[middleIndex] < sampleTime) {
            intervalIndex = middleIndex + 1;
        } else {
            upperIndex = middleIndex;
        }
    }
    if (intervalIndex > 0) {
        intervalIndex--;
    }
    duration = keyTimes[intervalIndex + 1] - keyTimes[intervalIndex];
    elapsed = sampleTime - keyTimes[intervalIndex];
    value = (coefficients[intervalIndex + 1] - coefficients[intervalIndex]) * elapsed / duration;
    value = (value + coefficients[intervalIndex] * 3.0f) * elapsed;
    value += (coordinates[intervalIndex + 1] - coordinates[intervalIndex]) / duration -
             (coefficients[intervalIndex] + coefficients[intervalIndex] + coefficients[intervalIndex + 1]) * duration;
    return value * elapsed + coordinates[intervalIndex];
}

void BuildBattleCameraPointSpline(const s16 *keyTimes, const s16 *keyX, const s16 *keyY, const s16 *keyZ,
                                  s32 keyCount, float *coefficientsX, float *coefficientsY, float *coefficientsZ) {
    BuildBattleCameraAxisSpline(keyTimes, keyX, coefficientsX, keyCount);
    BuildBattleCameraAxisSpline(keyTimes, keyY, coefficientsY, keyCount);
    BuildBattleCameraAxisSpline(keyTimes, keyZ, coefficientsZ, keyCount);
}

SVECTOR *EvaluateBattleCameraPointSpline(s16 sampleTime, const s16 *keyTimes, const s16 *keyX,
                                         const s16 *keyY, const s16 *keyZ, s32 keyCount,
                                         const float *coefficientsX, const float *coefficientsY,
                                         const float *coefficientsZ, SVECTOR *position) {
    position->vx = EvaluateBattleCameraAxisSpline(sampleTime, keyTimes, keyX, coefficientsX, keyCount);
    position->vy = EvaluateBattleCameraAxisSpline(sampleTime, keyTimes, keyY, coefficientsY, keyCount);
    position->vz = EvaluateBattleCameraAxisSpline(sampleTime, keyTimes, keyZ, coefficientsZ, keyCount);
    return position;
}

static s32 ProcessBattleActionQueue(BattleTaskHeader *taskHeader) {
    BattleActionQueueEntry *queueEntry;
    s32 queueEntryIndex;
    s32 queueEntryCount;
    u8 queueEntryState;

    queueEntryCount = GetBattleActionQueueCount(&g_battleActionQueue);

    for (queueEntryIndex = 0; queueEntryIndex < queueEntryCount; queueEntryIndex++) {
        queueEntry = PeekBattleActionQueueEntry(&g_battleActionQueue);
        queueEntryState = queueEntry->priorityAndState & BATTLE_ACTION_QUEUE_STATE_MASK;

        if (*g_battleActionQueuePriorityTop < queueEntry->priorityAndState) {
            if (queueEntryState == BATTLE_ACTION_QUEUE_STATE_PENDING) {
                if ((u16)queueEntry->commandId >= BATTLE_QUEUE_SYSTEM_COMMAND_MIN_ID &&
                    (u16)queueEntry->commandId <= BATTLE_QUEUE_SYSTEM_COMMAND_MAX_ID) {
                    queueEntryState = DispatchBattleSystemCommand(queueEntry);
                } else if ((u16)queueEntry->commandId >= BATTLE_QUEUE_ENTITY_COMMAND_MIN_ID &&
                           (u16)queueEntry->commandId <= BATTLE_QUEUE_ENTITY_COMMAND_MAX_ID) {
                    queueEntryState = DispatchBattleEntityActionQueueCommand(queueEntry);
                } else if ((u16)queueEntry->commandId >= BATTLE_QUEUE_STAGE_COMMAND_MIN_ID &&
                           (u16)queueEntry->commandId <= BATTLE_QUEUE_STAGE_COMMAND_MAX_ID) {
                    queueEntryState = DispatchBattleStageCommand(queueEntry);
                }

                g_battleActionQueuePriorityTop++;
            }

            if (queueEntryState == BATTLE_ACTION_QUEUE_STATE_COMPLETE) {
                DiscardFirstBattleActionQueueEntry(&g_battleActionQueue);
                g_battleActionQueueCurrentCommandLowByte = 0;
                g_battleActionQueueCurrentSequence = 0;
                g_battleActionQueuePriorityTop--;
            } else {
                *g_battleActionQueuePriorityTop =
                    queueEntry->priorityAndState & BATTLE_ACTION_QUEUE_PRIORITY_MASK;

                queueEntry->priorityAndState =
                    (queueEntry->priorityAndState & BATTLE_ACTION_QUEUE_PRIORITY_MASK) |
                    (queueEntryState & BATTLE_ACTION_QUEUE_STATE_MASK);

                g_battleActionQueueCurrentCommandLowByte = queueEntry->commandId;
                g_battleActionQueueCurrentSequence = queueEntry->identifier.sequenceNumber;
            }
        }

        if (queueEntryState != BATTLE_ACTION_QUEUE_STATE_COMPLETE) {
            RotateBattleActionQueue(&g_battleActionQueue);
        }
    }

    return 0;
}

struct BattleTaskPool *InitializeBattleActionQueueTaskPool(void) {
    struct BattleTaskPool *taskPool;
    InitializeBattleActionQueue(&g_battleActionQueue, &g_battleActionQueueNodePool,
                                g_battleActionQueueEntryStorage, BATTLE_ACTION_QUEUE_CAPACITY);
    taskPool = &g_battleActionQueueTaskPool;
    InitializeBattleTaskPool(taskPool, g_battleActionQueueTasks, sizeof(BattleEffectHandlerState),
                             BATTLE_ACTION_QUEUE_TASK_CAPACITY);
    AllocateAndAppendBattleTask(taskPool, ProcessBattleActionQueue);
    return taskPool;
}

BattleEffectHandlerState *AllocateBattleActionQueueHandlerTask(BattleTaskCallback callback) {
    BattleEffectHandlerState *handler = AllocateAndAppendBattleTask(&g_battleActionQueueTaskPool, callback);
    handler->state = BATTLE_EFFECT_HANDLER_STATE_INIT;
    return handler;
}

BattleActionQueueArguments *EnqueueBattleActionCommand(s16 commandId, u8 priority, u32 commandDataWord) {
    BattleActionQueueEntry *entry;
    s32 queueEntryCount;
    s32 queueEntryIndex;

    if (commandId == BATTLE_QUEUE_COMMAND_CANCEL_PENDING_ENTITY_COMMANDS) {
        queueEntryCount = GetBattleActionQueueCount(&g_battleActionQueue);

        for (queueEntryIndex = 0; queueEntryIndex < queueEntryCount; queueEntryIndex++) {
            entry = PeekBattleActionQueueEntry(&g_battleActionQueue);

            if ((u16)entry->commandId >= BATTLE_QUEUE_ENTITY_COMMAND_MIN_ID &&
                (u16)entry->commandId <= BATTLE_QUEUE_ENTITY_COMMAND_MAX_ID &&
                (entry->priorityAndState & BATTLE_ACTION_QUEUE_STATE_MASK) == BATTLE_ACTION_QUEUE_STATE_PENDING &&
                entry->priorityAndState <= priority) {
                DiscardFirstBattleActionQueueEntry(&g_battleActionQueue);
            } else {
                RotateBattleActionQueue(&g_battleActionQueue);
            }
        }

        return NULL;
    }

    entry = AllocateBattleActionQueueEntry(&g_battleActionQueue, priority & BATTLE_ACTION_QUEUE_PRIORITY_MASK);

    if (entry != NULL) {
        entry->identifier.sequenceNumber = g_battleActionQueueSequenceNumber++;
        entry->commandId = commandId;
        entry->commandData.rawData = commandDataWord;
    } else {
        StopCallback();
        ResetGraph(0);
        SetDispMask(1);
        SystemError('Y', BATTLE_ACTION_QUEUE_ERROR_ALLOCATION_FAILED);
    }

    return &entry->arguments;
}

void InitializeBattleActionQueue(BattleActionQueue *queue, BattleActionQueueNodePool *nodePool,
                    BattleActionQueueEntry *entries, s32 capacity) {
    queue->nodePool = nodePool;
    queue->head = NULL;
    queue->entries = entries;
    queue->capacity = capacity;
    InitializeBattleActionQueueNodePool(nodePool, capacity);
    if (capacity > 0) {
        s32 entryIndex = 0;
        do {
            entries[entryIndex].priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FREE;
            entryIndex++;
        } while (entryIndex < capacity);
    }
}

s32 GetBattleActionQueueCount(BattleActionQueue *queue) {
    return CountBattleActionQueueEntries(queue->nodePool, &queue->head);
}


static BattleActionQueueEntry *FindFreeBattleActionQueueEntry(BattleActionQueue *queue) {
    s32 entryIndex;
    s32 capacity;
    BattleActionQueueEntry *entry;

    capacity = queue->capacity;

    for (entryIndex = 0; entryIndex < capacity; entryIndex++) {
        entry = &queue->entries[entryIndex];

        if (entry->priorityAndState == BATTLE_ACTION_QUEUE_ENTRY_FREE) {
            return entry;
        }
    }

    return 0;
}

BattleActionQueueEntry *AllocateBattleActionQueueEntry(BattleActionQueue *queue, s32 priorityAndState) {
    BattleActionQueueEntry *entry = FindFreeBattleActionQueueEntry(queue);

    if (entry != NULL) {
        entry = AppendBattleActionQueueEntry(queue->nodePool, &queue->head, entry);
        entry->priorityAndState = priorityAndState;
    }

    return entry;
}

BattleActionQueueEntry *PeekBattleActionQueueEntry(BattleActionQueue *queue) {
    return GetBattleActionQueueEntryAtIndex(queue->nodePool, &queue->head, BATTLE_ACTION_QUEUE_FIRST_ENTRY_INDEX);
}

static void RotateBattleActionQueue(BattleActionQueue *queue) {
    MoveFirstBattleActionQueueNodeToEnd(queue->nodePool, &queue->head);
}

void DiscardFirstBattleActionQueueEntry(BattleActionQueue *queue) {
    BattleActionQueueEntry *entry = RemoveBattleActionQueueEntryAtIndex(queue->nodePool, &queue->head, BATTLE_ACTION_QUEUE_FIRST_ENTRY_INDEX);
    if (entry != NULL) {
        entry->priorityAndState = BATTLE_ACTION_QUEUE_ENTRY_FREE;
    }
}

void InitializeBattleActionQueueNodePool(BattleActionQueueNodePool *nodePool, s32 capacity) {
    s32 nodeIndex = 1;
    BattleActionQueueNode *node;

    nodePool->unk0 = 0;
    nodePool->capacity = capacity;

    if (capacity > 0) {
        node = nodePool->nodes;
        do {
            node->slot.inUse = BATTLE_ACTION_QUEUE_NODE_FREE;
            nodeIndex++;
            node++;
        } while (nodeIndex <= capacity);
    }
}

static BattleActionQueueNode *FindFreeBattleActionQueueNode(BattleActionQueueNodePool *nodePool) {
    BattleActionQueueNode *node;
    s32 nodeNumber = 1;
    s32 nodeCapacity = nodePool->capacity;

    if (nodeCapacity > 0) {
        do {
            node = &nodePool->nodes[nodeNumber - 1];
            if (node->slot.inUse == BATTLE_ACTION_QUEUE_NODE_FREE) {
                return node;
            }
            nodeNumber++;
        } while (nodeNumber <= nodeCapacity);
    }

    return NULL;
}

static BattleActionQueueNode *WalkBattleActionQueueNodes(BattleActionQueueNode *node, s32 linkCount) {
    s32 linkIndex;

    for (linkIndex = 0; linkIndex < linkCount; linkIndex++) {
        if (node == NULL) {
            break;
        }

        node = node->next;
    }

    return node;
}

static BattleActionQueueNode *AllocateBattleActionQueueSentinel(BattleActionQueueNodePool *nodePool) {
    BattleActionQueueNode *node = FindFreeBattleActionQueueNode(nodePool);

    if (node != NULL) {
        node->next = NULL;
        node->slot.inUse = BATTLE_ACTION_QUEUE_SENTINEL_RESERVED;
    }

    return node;
}

static BattleActionQueueEntry *AppendBattleActionQueueEntry(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead, BattleActionQueueEntry *entry) {
    BattleActionQueueNode *newNode;
    BattleActionQueueNode *tail;

    if (*queueHead == 0) {
        *queueHead = AllocateBattleActionQueueSentinel(nodePool);

        if (*queueHead == 0) {
            return 0;
        }
    }

    newNode = FindFreeBattleActionQueueNode(nodePool);

    if (newNode != 0) {
        tail = *queueHead;

        while (tail->next != 0) {
            tail = tail->next;
        }

        newNode->next = 0;
        newNode->slot.entry = entry;
        tail->next = newNode;

        return entry;
    }

    return 0;
}

/* Requires a non-null entry and a valid one-based insertion index after the sentinel. */
BattleActionQueueEntry *InsertBattleActionQueueEntryAtIndex(
    BattleActionQueueNodePool *nodePool,
    BattleActionQueueNode **queueHead,
    s32 entryIndex,
    BattleActionQueueEntry *entry
) {
    BattleActionQueueNode *newNode;
    BattleActionQueueNode *previousNode;

    if (*queueHead == NULL) {
        *queueHead = AllocateBattleActionQueueSentinel(nodePool);

        if (*queueHead == NULL) {
            return NULL;
        }
    }

    newNode = FindFreeBattleActionQueueNode(nodePool);
    if (newNode != NULL) {
        previousNode = WalkBattleActionQueueNodes(*queueHead, entryIndex - 1);
        newNode->next = previousNode->next;
        newNode->slot.entry = entry;
        previousNode->next = newNode;

        return entry;
    }

    return NULL;
}

/* Original matching behavior: callers require a successor when the preceding node exists. */
static BattleActionQueueEntry *RemoveBattleActionQueueEntryAtIndex(
    BattleActionQueueNodePool *nodePool,
    BattleActionQueueNode **queueHead,
    s32 entryIndex
) {
    BattleActionQueueNode *previousNode;
    BattleActionQueueNode *removedNode;
    BattleActionQueueEntry *removedEntry;

    previousNode = WalkBattleActionQueueNodes(*queueHead, entryIndex - 1);

    if (previousNode != NULL) {
        removedNode = previousNode->next;

        if (removedNode != NULL) {
            previousNode->next = removedNode->next;
            removedEntry = removedNode->slot.entry;
            removedNode->slot.entry = NULL;
        }
    } else {
        removedEntry = NULL;
    }

    if ((*queueHead)->next == NULL) {
        (*queueHead)->slot.entry = NULL;
        *queueHead = NULL;
    }

    return removedEntry;
}

BattleActionQueueEntry *GetBattleActionQueueEntryAtIndex(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead, s32 entryIndex) {
    BattleActionQueueNode *node = WalkBattleActionQueueNodes(*queueHead, entryIndex);

    if (node != NULL) {
        return node->slot.entry;
    }
    return NULL;
}

s32 CountBattleActionQueueEntries(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead) {
    BattleActionQueueNode *node;
    s32 entryCount = 0;

    node = *queueHead;
    if (node == NULL) {
        return entryCount;
    }
    node = node->next;
    if (node == NULL) {
        return entryCount;
    }
    do {
        node = node->next;
        entryCount++;
    } while (node != NULL);
    return entryCount;
}

static void MoveFirstBattleActionQueueNodeToEnd(BattleActionQueueNodePool *nodePool, BattleActionQueueNode **queueHead) {
    BattleActionQueueNode *head;
    BattleActionQueueNode *firstNode;

    head = *queueHead;

    if (head != 0) {
        firstNode = head->next;

        if (firstNode != 0) {
            head->next = firstNode->next;
            firstNode->next = 0;

            do {
                queueHead = &(*queueHead)->next;
            } while (*queueHead != 0);

            *queueHead = firstNode;
        }
    }
}

typedef struct {
    u32 tag;
    u32 colorCode;
    s16 x0;
    s16 y0;
    u8 u0;
    u8 v0;
    u16 clut;
    s16 x1;
    s16 y1;
    u8 u1;
    u8 v1;
    u16 tpage;
    s16 x2;
    s16 y2;
    u8 u2;
    u8 v2;
    u16 pad2;
    s16 x3;
    s16 y3;
    u8 u3;
    u8 v3;
    u16 pad3;
} BattleScreenFadePacket;

static inline BattleScreenFadeTask *GetBattleScreenFadeTask(BattleTaskHeader *taskHeader) {
    return (BattleScreenFadeTask *)taskHeader;
}

static s32 RenderAndUpdateBattleScreenFade(BattleTaskHeader *taskHeader) {
    BattleScreenFadeTask *task = GetBattleScreenFadeTask(taskHeader);
    s32 fadeProgressFixed;
    s32 fadeColor;
    s32 stripIndex;
    BattleScreenFadePacket *packet;

    fadeProgressFixed =
        (task->currentFrame << BATTLE_SCREEN_FADE_FIXED_SHIFT) /
        task->frameDuration;

    fadeColor = task->startBrightness +
        (((task->endBrightness - task->startBrightness) * fadeProgressFixed) >>
         BATTLE_SCREEN_FADE_FIXED_SHIFT);

    packet = (BattleScreenFadePacket *)g_battlePacketCursor;

    g_battleScreenFadeBrightness = fadeColor;

    fadeColor = BATTLE_SCREEN_FADE_TEXTURED_QUAD_CODE | fadeColor |
        (fadeColor << 8) | (fadeColor << 16);

    for (stripIndex = 0; stripIndex < BATTLE_SCREEN_FADE_STRIP_COUNT; stripIndex++) {
        packet->tag = BATTLE_SCREEN_FADE_PACKET_TAG;
        packet->colorCode = fadeColor;

        packet->x0 = packet->x2 = stripIndex * BATTLE_SCREEN_FADE_STRIP_WIDTH;
        packet->y0 = packet->y1 = 0;
        packet->x1 = packet->x3 = (stripIndex + 1) * BATTLE_SCREEN_FADE_STRIP_WIDTH;
        packet->y2 = packet->y3 = BATTLE_SCREEN_FADE_HEIGHT;

        if (stripIndex & BATTLE_SCREEN_FADE_STRIP_PARITY_MASK) {
            packet->u2 = BATTLE_SCREEN_FADE_STRIP_WIDTH;
        } else {
            packet->u2 = 0;
        }

        packet->v0 = packet->v1 = 0;
        packet->u0 = packet->u2;

        if (!(stripIndex & BATTLE_SCREEN_FADE_STRIP_PARITY_MASK)) {
            packet->u3 = BATTLE_SCREEN_FADE_STRIP_WIDTH;
        } else {
            packet->u3 = BATTLE_SCREEN_FADE_ODD_STRIP_U_END;
        }

        packet->v2 = packet->v3 = BATTLE_SCREEN_FADE_HEIGHT;
        packet->u1 = packet->u3;

        packet->tpage = GetTPage(
            BATTLE_SCREEN_FADE_TEXTURE_DEPTH_16_BIT,
            BATTLE_SCREEN_FADE_TEXTURE_BLEND_MODE,
            g_battleDrawEnvironments[g_battleFrameBufferIndex ^ BATTLE_FRAME_BUFFER_SWAP_MASK].clip.x +
                stripIndex * BATTLE_SCREEN_FADE_STRIP_WIDTH,
            0
        );

        AddPrim(&GetBattleGraphics()->leadingOT[BATTLE_SCREEN_FADE_ORDERING_TABLE_INDEX], packet);

        packet++;
    }

    g_battlePacketCursor = (u8 *)packet;

    if (GetBattleScreenFadeTask(taskHeader)->endBrightness != 0 &&
        GetBattleScreenFadeTask(taskHeader)->currentFrame == BATTLE_FADE_IN_COUNTDOWN_FRAME) {
        ShowBattleCountdownIfEnabled();
    }

    if (GetBattleScreenFadeTask(taskHeader)->currentFrame++ >= GetBattleScreenFadeTask(taskHeader)->frameDuration) {
        if (GetBattleScreenFadeTask(taskHeader)->endBrightness == 0) {
            RequestBattleDisplayDisable(NULL);
        }

        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}

typedef struct {
    u32 tag;
    u32 colorCode;
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} BattleEffectScreenOverlayTile;

static s32 RenderAndUpdateBattleEffectScreenOverlayFade(BattleTaskHeader *taskHeader) {
    BattleScreenFadeTask *task = GetBattleScreenFadeTask(taskHeader);
    BattleEffectScreenOverlayTile *tile;
    BattleGfx *graphics;
    u32 *tileColorCode;
    s32 fadeProgressFixed;
    s32 brightness;

    fadeProgressFixed = (task->currentFrame << BATTLE_SCREEN_FADE_FIXED_SHIFT) / task->frameDuration;
    brightness = task->startBrightness +
        (((task->endBrightness - task->startBrightness) * fadeProgressFixed) >>
         BATTLE_SCREEN_FADE_FIXED_SHIFT);

    tile = (BattleEffectScreenOverlayTile *)g_battlePacketCursor;
    tile->x = 0;
    tile->y = 0;
    tile->tag = BATTLE_EFFECT_OVERLAY_TILE_TAG;
    tile->width = BATTLE_SCREEN_FADE_WIDTH;
    brightness = brightness | (brightness << 8) | (brightness << 16) | BATTLE_EFFECT_OVERLAY_TILE_CODE;
    tileColorCode = &tile->colorCode;
    *tileColorCode = brightness;
    graphics = GetBattleGraphics();
    tile->height = BATTLE_SCREEN_FADE_HEIGHT;
    AddPrim(&graphics->leadingOT[BATTLE_EFFECT_OVERLAY_OT_INDEX], tile);
    g_battlePacketCursor = (u8 *)(tile + 1);

    if (task->currentFrame < task->frameDuration) {
        task->currentFrame++;
        if (task->currentFrame >= task->frameDuration && task->endBrightness == 0) {
            g_battleScreenTileFadeTask = NULL;
            return BATTLE_TASK_FINISHED;
        }
    }

    return BATTLE_TASK_RUNNING;
}

void StartBattleScreenFadeIn(s32 frameDuration) {
    BattleScreenFadeTask *task = AllocateBattleSharedTask(RenderAndUpdateBattleScreenFade);

    if (task != NULL) {
        task->currentFrame = 0;
        task->frameDuration = frameDuration;
        task->startBrightness = 0;
        task->endBrightness = BATTLE_SCREEN_FADE_NEUTRAL_BRIGHTNESS;
    }
}

void StartBattleScreenFadeOut(s32 frameDuration) {
    BattleScreenFadeTask *task = AllocateBattleSharedTask(RenderAndUpdateBattleScreenFade);

    if (task != NULL) {
        task->currentFrame = 0;
        task->frameDuration = frameDuration;
        task->startBrightness = BATTLE_SCREEN_FADE_NEUTRAL_BRIGHTNESS;
        task->endBrightness = 0;
    }
}

/* Starting a tile fade requires a positive duration and a free shared task slot. */
void FadeInBattleEffectScreenOverlay(s32 frameDuration) {
    BattleScreenFadeTask *task;

    if (g_battleScreenTileFadeTask == NULL) {
        task = AllocateBattleSharedTask(RenderAndUpdateBattleEffectScreenOverlayFade);
        g_battleScreenTileFadeTask = task;
        task->currentFrame = BATTLE_SCREEN_TILE_FADE_FIRST_FRAME;
        task->startBrightness = 0;
        task->frameDuration = frameDuration;
        g_battleScreenTileFadeTask->endBrightness = BATTLE_SCREEN_FADE_MAX_BRIGHTNESS;
    }
}

void FadeOutBattleEffectScreenOverlay(s32 frameDuration) {
    BattleScreenFadeTask *task = g_battleScreenTileFadeTask;

    if (task != NULL) {
        task->currentFrame = 0;
        task->frameDuration = frameDuration;
        task->startBrightness = BATTLE_SCREEN_FADE_MAX_BRIGHTNESS;
        g_battleScreenTileFadeTask->endBrightness = 0;
    }
}

typedef struct {
    BattleTaskHeader header;
    s16 currentFrame;
    s16 frameDuration;
} BattleScreenTintFadeTask;

static s32 UpdateBattleScreenTintFadeOut(BattleTaskHeader *taskHeader) {
    BattleScreenTintFadeTask *fadeTask = (BattleScreenTintFadeTask *)taskHeader;
    s32 tintLevel;
    s32 tintIndex;
    s32 taskFinished;

    tintLevel = (fadeTask->currentFrame * BATTLE_SCREEN_TINT_FADE_FIXED_ONE) / fadeTask->frameDuration;
    tintLevel = (BATTLE_SCREEN_TINT_FADE_FIXED_ONE - tintLevel) / BATTLE_SCREEN_TINT_FADE_ANGLE_DIVISOR;
    tintLevel = rsin(tintLevel);

    for (tintIndex = BATTLE_SCREEN_TINT_COUNT - 1; tintIndex >= 0; tintIndex--) {
        g_battleStageModelTints[tintIndex].control.fields.level = tintLevel;
    }

    taskFinished = fadeTask->currentFrame++ >= fadeTask->frameDuration;

    return taskFinished * BATTLE_TASK_FINISHED;
}

/* Volatile channel writes keep the original three byte stores. */
void StartBattleScreenTintFadeOut(s32 frameDuration) {
    volatile BattleTint *tint;
    s32 tintIndex = 0;
    tint = g_battleStageModelTints;
    for (; tintIndex < BATTLE_SCREEN_TINT_COUNT; tintIndex++) {
        tint->color.channels.r = 0;
        tint->color.channels.g = 0;
        tint->color.channels.b = 0;
        tint++;
    }
    {
        BattleScreenTintFadeTask *fadeTask = AllocateBattleSharedTask(UpdateBattleScreenTintFadeOut);
        fadeTask->currentFrame = 0;
        fadeTask->frameDuration = frameDuration;
    }
}

typedef struct {
    s32 maxProjectedVertexCount;
} BattleMeshSectionTrailer;

void ReserveBattleProjectedVertexBuffer(const BattleMeshSectionTrailer *meshSectionEnd) {
    s32 requiredVertexCount = meshSectionEnd[-1].maxProjectedVertexCount;

    if (g_battleProjectedVertexCapacity < requiredVertexCount) {
        g_battleProjectedVertexCapacity = requiredVertexCount;
        g_battleProjectedVertexBuffer = (BattleProjectedMeshVertex *)(
            (u32)g_battlePartyModelBuffers - g_battleProjectedVertexCapacity * sizeof(BattleProjectedMeshVertex)
        );
    }
}

inline void SetBattleModelHeapCursor(u8 *allocationEnd) {
    g_battleModelHeapCursor = (u8 *)(((u32)allocationEnd + BATTLE_MODEL_HEAP_ALIGNMENT - 1) &
                                    ~(BATTLE_MODEL_HEAP_ALIGNMENT - 1));
}

s32 GetBattleModelHeapFreeSize(void) {
    return (u32)g_battleProjectedVertexBuffer - (u32)g_battleModelHeapCursor;
}

struct BattleModelResource *FindFreeBattleModelResource(void) {
    s32 resourceIndex;

    for (resourceIndex = 0; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT; resourceIndex++) {
        if (g_battleModelResources[resourceIndex].state == BATTLE_MODEL_RESOURCE_FREE) {
            return &g_battleModelResources[resourceIndex];
        }
    }

    return NULL;
}

struct BattleModelTexturePackage {
    s32 textureCount;
    u32 firstTextureOffset;
};

typedef struct {
    s16 vx;
    s16 vy;
    s16 vz;
} BattleModelVertex;

typedef struct {
    u8 u;
    u8 v;
} BattleTextureCoord;

typedef struct {
    u16 vertex0AndFlags;
    u16 vertex1;
    u16 vertex2;
    BattleTextureCoord uv2;
    BattleTextureCoord uv0;
    u16 clut;
    BattleTextureCoord uv1;
    u16 texturePage;
} BattleModelTexturedTriangle;

typedef struct {
    u16 vertex0AndFlags;
    u16 vertex1;
    u16 vertex2;
    u16 vertex3;
    BattleTextureCoord uv0;
    u16 clut;
    BattleTextureCoord uv1;
    u16 texturePage;
    BattleTextureCoord uv2;
    BattleTextureCoord uv3;
} BattleModelTexturedQuad;

struct BattleModelMeshTable {
    s32 meshPartCount;
    u32 meshPartOffsets[0];
};

typedef struct {
    u16 texturedQuadCount;
    u16 coloredTexturedTriangleCount;
    u16 coloredTexturedQuadCount;
    u16 reserved[2];
    BattleModelTexturedTriangle triangles[0];
} BattleModelPolygonList;

typedef struct {
    u16 texturedTriangleCount;
    BattleModelPolygonList polygons;
} BattleModelPolygonSection;

/* Retail meshes reference the first six source CLUT rows, despite the wider Y test. */
static void RemapBattleModelMeshTextures(BattleModelMeshTable *meshTable, const u8 *textureSlotMap) {
    u16 clutYBitsTable[BATTLE_MODEL_TEXTURE_SLOT_MAP_SIZE];
    u16 texturePageBitsTable[BATTLE_MODEL_TEXTURE_SLOT_MAP_SIZE];
    u8 textureVOffsetTable[BATTLE_MODEL_TEXTURE_SLOT_MAP_SIZE];
    u32 *meshPartOffsets;
    u8 *meshBase;
    const u8 *slotMap;
    u16 *meshStream;
    BattleModelTexturedTriangle *triangle;
    BattleModelTexturedQuad *quad;
    s32 meshPartCount;
    s32 rowOrPartIndex;
    u16 jointGroupCount;
    u16 vertexCount;
    u16 triangleCount;
    u16 quadCount;
    s32 meshRecordIndex;
    u16 clut;
    u32 clutX;
    s16 clutY;
    u8 *textureVOffsets;

    meshPartOffsets = (u32 *)meshTable;
    slotMap = textureSlotMap;

    for (rowOrPartIndex = 0; rowOrPartIndex < BATTLE_MODEL_SOURCE_TEXTURE_COUNT; rowOrPartIndex++) {
        clutYBitsTable[rowOrPartIndex] =
            (*slotMap + BATTLE_MODEL_CLUT_BASE_Y) <<
            BATTLE_MODEL_CLUT_Y_SHIFT;

        if (*slotMap < BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT) {
            texturePageBitsTable[rowOrPartIndex] =
                (*slotMap / 2) +
                BATTLE_MODEL_TEXTURE_PAGE_BASE;

            textureVOffsetTable[rowOrPartIndex] =
                (*slotMap & 1) *
                BATTLE_MODEL_TEXTURE_VRAM_ROW_HEIGHT;
        } else {
            texturePageBitsTable[rowOrPartIndex] =
                *slotMap + BATTLE_MODEL_TEXTURE_EXTRA_PAGE_BIAS;

            textureVOffsetTable[rowOrPartIndex] =
                BATTLE_MODEL_TEXTURE_VRAM_ROW_HEIGHT;
        }

        slotMap++;
    }

    meshBase = (u8 *)meshPartOffsets;
    meshPartCount = ((BattleModelMeshTable *)meshPartOffsets)->meshPartCount;
    meshPartOffsets = ((BattleModelMeshTable *)meshPartOffsets)->meshPartOffsets;

    rowOrPartIndex = 0;

    if (meshPartCount > 0) {
        textureVOffsets = textureVOffsetTable;

        do {
            meshStream = (u16 *)(meshBase + *meshPartOffsets++);
            meshRecordIndex = 0;
            jointGroupCount = ((BattleModelMeshPart *)meshStream)->jointGroupCount;
            meshStream = ((BattleModelMeshPart *)meshStream)->jointGroups;

            if ((s16)jointGroupCount > 0) {
                do {
                    meshStream = ((BattleModelJointGroup *)meshStream)->vertexData;
                    vertexCount = ((BattleJointVertexStream *)meshStream)->vertexCount;
                    meshStream = (u16 *)((BattleJointVertexStream *)meshStream)->coordinates;
                    meshStream = (u16 *)&((BattleModelVertex *)meshStream)[(s16)vertexCount];
                } while (++meshRecordIndex < (s16)jointGroupCount);
            }

            meshStream = (u16 *)(
                ((u32)meshStream + BATTLE_MODEL_POLYGON_ALIGNMENT - 1) &
                ~(BATTLE_MODEL_POLYGON_ALIGNMENT - 1)
            );
            triangleCount = ((BattleModelPolygonSection *)meshStream)->texturedTriangleCount;
            meshStream = (u16 *)&((BattleModelPolygonSection *)meshStream)->polygons;
            quadCount = ((BattleModelPolygonList *)meshStream)->texturedQuadCount;
            meshStream = (u16 *)((BattleModelPolygonList *)meshStream)->triangles;
            triangle = (BattleModelTexturedTriangle *)meshStream;

            for (meshRecordIndex = 0; meshRecordIndex < (s16)triangleCount; meshRecordIndex++) {
                clut = triangle->clut;
                clutY = clut >> BATTLE_MODEL_CLUT_Y_SHIFT;
                clutX =
                    (clut & BATTLE_MODEL_CLUT_X_MASK) <<
                    BATTLE_MODEL_CLUT_X_SHIFT;

                if (clutX < BATTLE_MODEL_CLUT_SOURCE_X_LIMIT &&
                    (u16)clutY >= BATTLE_MODEL_CLUT_BASE_Y &&
                    (u16)clutY < BATTLE_MODEL_CLUT_Y_LIMIT) {

                    clutY -= BATTLE_MODEL_CLUT_BASE_Y;

                    triangle->clut =
                        clutYBitsTable[clutY] |
                        (clut & BATTLE_MODEL_CLUT_PRESERVE_MASK);

                    triangle->texturePage =
                        texturePageBitsTable[clutY] |
                        (triangle->texturePage &
                         BATTLE_MODEL_TEXTURE_PAGE_PRESERVE_MASK);

                    triangle->uv0.v =
                        textureVOffsets[clutY] |
                        (triangle->uv0.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);

                    triangle->uv1.v =
                        textureVOffsets[clutY] |
                        (triangle->uv1.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);

                    triangle->uv2.v =
                        textureVOffsets[clutY] |
                        (triangle->uv2.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);
                }

                triangle++;
            }

            quad = (BattleModelTexturedQuad *)triangle;

            for (meshRecordIndex = 0; meshRecordIndex < (s16)quadCount; meshRecordIndex++) {
                clut = quad->clut;
                clutY = clut >> BATTLE_MODEL_CLUT_Y_SHIFT;
                clutX =
                    (clut & BATTLE_MODEL_CLUT_X_MASK) <<
                    BATTLE_MODEL_CLUT_X_SHIFT;

                if (clutX < BATTLE_MODEL_CLUT_SOURCE_X_LIMIT &&
                    (u16)clutY >= BATTLE_MODEL_CLUT_BASE_Y &&
                    (u16)clutY < BATTLE_MODEL_CLUT_Y_LIMIT) {

                    clutY -= BATTLE_MODEL_CLUT_BASE_Y;

                    quad->clut =
                        clutYBitsTable[clutY] |
                        (clut & BATTLE_MODEL_CLUT_PRESERVE_MASK);

                    quad->texturePage =
                        texturePageBitsTable[clutY] |
                        (quad->texturePage &
                         BATTLE_MODEL_TEXTURE_PAGE_PRESERVE_MASK);

                    quad->uv0.v =
                        textureVOffsets[clutY] |
                        (quad->uv0.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);

                    quad->uv1.v =
                        textureVOffsets[clutY] |
                        (quad->uv1.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);

                    quad->uv2.v =
                        textureVOffsets[clutY] |
                        (quad->uv2.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);

                    quad->uv3.v =
                        textureVOffsets[clutY] |
                        (quad->uv3.v &
                         BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK);
                }

                quad++;
            }

        } while (++rowOrPartIndex < meshPartCount);
    }
}

/* Retail TIM rows must fit the map; meshes use its first six entries. Texture slots and queue space are assumed. */
static u16 AllocateAndQueueBattleModelTextures(
    BattleModelTexturePackage *texturePackage,
    BattleModelMeshTable *meshTable,
    u16 occupiedSlotMask
) {
    s32 textureSlotIndex;
    TimSection *section;
    s32 textureIndex;
    u16 allocatedSlotMask;
    u8 *texture;
    s32 textureCount;
    s32 unavailableSlotMask;
    u8 textureSlotMap[BATTLE_MODEL_TEXTURE_SLOT_MAP_SIZE];

    allocatedSlotMask = BATTLE_MODEL_TEXTURE_SLOT_MASK_NONE;
    textureIndex = 0;
    texture = (u8 *)texturePackage + texturePackage->firstTextureOffset;
    textureCount = texturePackage->textureCount;

    for (; textureIndex < textureCount; textureIndex++) {
        section = &((Tim *)texture)->clut;
        if (section->rect.x < BATTLE_MODEL_CLUT_SOURCE_X_LIMIT &&
            section->rect.y >= BATTLE_MODEL_CLUT_BASE_Y &&
            section->rect.y < BATTLE_MODEL_CLUT_Y_LIMIT) {
            textureSlotIndex = 0;
            unavailableSlotMask = (u16)(occupiedSlotMask | allocatedSlotMask);
            for (; textureSlotIndex < BATTLE_MODEL_TEXTURE_SLOT_COUNT; textureSlotIndex++) {
                if (!((unavailableSlotMask >> textureSlotIndex) & 1)) {
                    allocatedSlotMask |= 1 << textureSlotIndex;
                    break;
                }
            }

            textureSlotMap[section->rect.y - BATTLE_MODEL_CLUT_BASE_Y] = textureSlotIndex;
            section->rect.y = textureSlotIndex + BATTLE_MODEL_CLUT_BASE_Y;
            if (textureSlotIndex < BATTLE_MODEL_PALETTE_BACKUP_COUNT) {
                MoveBattleBuffer((u8 *)g_battlePartyModelPalettes.rows[textureSlotIndex], (const u8 *)section->data,
                                 BATTLE_MODEL_PALETTE_SIZE);
            }

            section = GetNextTimSection(section);
            if (textureSlotIndex < BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT) {
                section->rect.x = (section->rect.x & BATTLE_MODEL_TEXTURE_LOCAL_X_MASK) +
                                  (textureSlotIndex / 2) * BATTLE_MODEL_TEXTURE_VRAM_COLUMN_WIDTH +
                                  BATTLE_MODEL_TEXTURE_VRAM_BASE_X;
                section->rect.y = (section->rect.y & BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK) +
                                  (textureSlotIndex & 1) * BATTLE_MODEL_TEXTURE_VRAM_ROW_HEIGHT;
            } else {
                section->rect.x = (section->rect.x & BATTLE_MODEL_TEXTURE_LOCAL_X_MASK) +
                                  (textureSlotIndex - BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT) *
                                      BATTLE_MODEL_TEXTURE_VRAM_COLUMN_WIDTH +
                                  BATTLE_MODEL_TEXTURE_VRAM_BASE_X;
                section->rect.y = (section->rect.y & BATTLE_MODEL_TEXTURE_LOCAL_Y_MASK) +
                                  BATTLE_MODEL_TEXTURE_VRAM_ROW_HEIGHT;
            }
        }
        texture = QueueBattleVramTimUpload(texture);
    }

    RemapBattleModelMeshTextures(meshTable, textureSlotMap);
    return allocatedSlotMask;
}

static struct BattleModelResource *CreateBattleModelResourceInstance(
    const struct BattleModelResource *sourceResource,
    BattleAnimationObjectRef *animationObject
) {
    struct BattleModelResource *resourceInstance = FindFreeBattleModelResource();
    const u8 *skeletonData;

    *resourceInstance = *sourceResource;
    resourceInstance->state = BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED;

    skeletonData = (const u8 *)sourceResource->mesh.skeleton;
    MoveBattleBuffer(g_battleModelHeapCursor, skeletonData, sourceResource->skeletonSize);
    resourceInstance->mesh.skeleton = (EffectSkeleton *)g_battleModelHeapCursor;
    SetBattleModelHeapCursor(&g_battleModelHeapCursor[sourceResource->skeletonSize]);

    animationObject->modelId = resourceInstance->modelId;
    animationObject->state = BATTLE_MODEL_ANIMATION_STATE_LOADED;
    animationObject->mesh = &resourceInstance->mesh;

    return resourceInstance;
}

/* The original loader assumes valid archive spans and room for a model descriptor and mesh. */
s32 LoadBattleEnemyModelResources(BattleTaskHeader *taskHeader) {
    BattleModelLoadTask *task = (BattleModelLoadTask *)taskHeader;
    struct BattleModelResource *resource;
    struct BattleModelResource *entry;
    struct BattleModelResource *meshResource;
    struct BattleModelResource *animationResource;
    struct BattleModelResource *enemyResource;
    BattleArchiveBuffer *textureFile;
    BattleArchiveBuffer *soundFile;
    BattleArchiveBuffer *file;
    BattleModelSectionOffset *textureOffset;
    BattleModelSectionOffset *skeletonOffset;
    BattleModelSectionOffset *soundOffset;
    u8 *cursor;
    s32 resourceIndex;
    s32 loadedState;
    u32 sharedDataSize;
    u16 textureSlotMask;

    switch (task->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        resourceIndex = 0;
        loadedState = BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED;
        for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT; resourceIndex++) {
            entry = &g_battleModelResources[resourceIndex];
            if (entry->state == loadedState && entry->modelId == task->modelId) {
                resource = CreateBattleModelResourceInstance(entry, &g_battleEntitySlots[task->slotIndex].modelAnimation.object);
                g_battleLoadingEnemyModelResource = resource;
                g_battleEntitySlots[task->slotIndex].modelResource = resource;
                task->entity->entityData = &resource->enemy.fields.entityData;
                task->entity->enemyAiSection = &resource->enemy.fields.enemyAiSection;
                return BATTLE_TASK_FINISHED;
            }
        }

        RequestUncompressedBattleResourceLoad(task->modelId + BATTLE_ENEMY_MODEL_RESOURCE_BASE, func_801A0000.bytes);
        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        g_battleLoadingEnemyModelResource = FindFreeBattleModelResource();
        g_battleLoadingEnemyModelResource->state = BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED;
        textureOffset = &func_801A0000.enemy.textures;
        textureFile = &func_801A0000;
        g_battleLoadingEnemyModelResource->modelId = task->modelId;
        textureSlotMask = AllocateAndQueueBattleModelTextures(
            (BattleModelTexturePackage *)&textureFile->bytes[textureOffset->byteOffset],
            (BattleModelMeshTable *)&textureFile->bytes[textureFile->enemy.meshPartsOffset],
            g_battleModelTextureSlotMask
        );
        g_battleLoadingEnemyModelResource->textureSlotMask = textureSlotMask;
        g_battleModelTextureSlotMask |= textureSlotMask;
        g_battleLoadingEnemyModelResource->sampleBankSlot = BATTLE_MODEL_SAMPLE_BANK_SLOT_NONE;

        if (textureOffset->byteOffset != textureFile->enemy.soundBank.byteOffset) {
            for (resourceIndex = 0; resourceIndex < BATTLE_ENEMY_MODEL_SAMPLE_BANK_SLOT_COUNT; resourceIndex++) {
                if (!((g_battleModelSampleBankSlotMask >> resourceIndex) & 1)) {
                    g_battleModelSampleBankSlotMask |= 1 << resourceIndex;
                    soundOffset = &func_801A0000.enemy.soundBank;
                    soundFile = &func_801A0000;
                    LoadSoundBankIntoUpperSpuSlot(
                        (SndBankDesc *)&soundFile->bytes[soundOffset->byteOffset],
                        (g_battleLoadingEnemyModelResource->sampleBankSlot = resourceIndex),
                        0
                    );
                    break;
                }
            }
        }
        task->loadState++;
        break;

    case BATTLE_ENEMY_MODEL_WAIT_SOUND:
        if (sndGetEngineState() != 0) {
            return BATTLE_TASK_RUNNING;
        }

        skeletonOffset = &func_801A0000.enemy.skeleton;
        file = &func_801A0000;
        MoveBattleBuffer(g_battleModelHeapCursor, &file->bytes[skeletonOffset->byteOffset],
                         file->enemy.soundBank.byteOffset - skeletonOffset->byteOffset);

        skeletonOffset = &func_801A0000.enemy.skeleton;
        cursor = g_battleModelHeapCursor;
        meshResource = g_battleLoadingEnemyModelResource;
        meshResource->skeletonSize = file->enemy.meshPartsOffset - skeletonOffset->byteOffset;
        sharedDataSize = file->enemy.soundBank.byteOffset - file->enemy.meshPartsOffset;
        meshResource->mesh.skeleton = (EffectSkeleton *)cursor;
        meshResource->storage.meshAndAuxDataSize = sharedDataSize;
        cursor += file->enemy.meshPartsOffset - skeletonOffset->byteOffset;
        meshResource->mesh.parts = (u32 *)cursor;
        cursor += file->enemy.animationBankOffset - file->enemy.meshPartsOffset;
        meshResource->mesh.modelAnimationBank = (union BattleModelAnimationBank *)cursor;
        ReserveBattleProjectedVertexBuffer((const BattleMeshSectionTrailer *)cursor);

        animationResource = g_battleLoadingEnemyModelResource;
        cursor += file->enemy.dynamicTextureOffset - file->enemy.animationBankOffset;
        animationResource->dynamicTextureTable = (BattleDynamicTextureTable *)cursor;
        cursor += file->enemy.scriptBankOffset - file->enemy.dynamicTextureOffset;
        animationResource->mesh.animationScriptBank = (union BattleAnimationScriptBank *)cursor;
        cursor += file->enemy.cameraAnimationOffset - file->enemy.scriptBankOffset;
        animationResource->cameraAnimationCollection = (struct BattleCameraAnimationCollection *)cursor;
        if (file->enemy.entityDataOffset == file->enemy.cameraAnimationOffset) {
            animationResource->cameraAnimationCollection = NULL;
        }
        cursor += file->enemy.entityDataOffset - file->enemy.cameraAnimationOffset;
        enemyResource = g_battleLoadingEnemyModelResource;
        enemyResource->enemy.fields.entityData = (BattleEntityData *)cursor;
        cursor += file->enemy.enemyAiOffset - file->enemy.entityDataOffset;
        enemyResource->enemy.fields.enemyAiSection = (BattleEnemyAiSection *)cursor;
        cursor += file->enemy.soundEffectTableOffset - file->enemy.enemyAiOffset;
        enemyResource->soundEffectTable = (BattleSoundEffectTable *)cursor;
        cursor += file->enemy.soundBank.byteOffset - file->enemy.soundEffectTableOffset;
        g_battleModelHeapCursor = cursor;
        g_battleEntitySlots[task->slotIndex].modelResource = enemyResource;
        g_battleEntitySlots[task->slotIndex].modelAnimation.object.mesh = &enemyResource->mesh;
        task->entity->entityData = &enemyResource->enemy.fields.entityData;
        task->entity->enemyAiSection = &enemyResource->enemy.fields.enemyAiSection;
        return BATTLE_TASK_FINISHED;
    }

    return BATTLE_TASK_RUNNING;
}


/* The loader assumes a free or reusable descriptor and valid archive section spans. */
static s32 LoadBattlePartyModelResources(BattleTaskHeader *taskHeader) {
    BattleModelLoadTask *task = (BattleModelLoadTask *)taskHeader;
    BattleEffectSlot *slot;
    struct BattleModelResource *resource;
    struct BattleModelResource *entry;
    BattleArchiveBuffer *textureFile;
    BattleArchiveBuffer *file;
    BattleModelSectionOffset *textureOffset;
    BattleModelSectionOffset *skeletonOffset;
    u8 *cursor;
    s32 slotIndex;
    s32 resourceIndex;
    s32 loadedState;
    u32 slotBufferSize;
    u8 modelId;

    slotIndex = task->slotIndex;
    slot = &g_battleEntitySlots[slotIndex];

    switch (task->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        RequestUncompressedBattleResourceLoad(
            g_battlePartyModelResourceIdLists[task->modelId][slot->modelVariant],
            func_801A0000.bytes
        );

        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        textureOffset = &func_801A0000.party.textures;
        textureFile = &func_801A0000;

        AllocateAndQueueBattleModelTextures(
            (BattleModelTexturePackage *)&textureFile->bytes[textureOffset->byteOffset],
            (BattleModelMeshTable *)&textureFile->bytes[textureFile->party.meshPartsOffset],
            ~(BATTLE_PARTY_MODEL_TEXTURE_MASK <<
                   (slotIndex * BATTLE_PARTY_MODEL_TEXTURE_SLOTS))
        );

        task->loadState++;
        break;

    case BATTLE_PARTY_MODEL_LOAD_STATE_INSTALL:
        resource = FindFreeBattleModelResource();

        resourceIndex = 0;
        loadedState = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
        entry = g_battleModelResources;

        for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT;
             resourceIndex++, entry++) {
            if (entry->state == loadedState &&
                entry->modelId == task->modelId) {
                resource = entry;
                break;
            }
        }

        modelId = task->modelId;
        resource->state = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
        resource->modelId = modelId;

        resource->textureSlotMask =
            BATTLE_PARTY_MODEL_TEXTURE_MASK <<
            (task->slotIndex * BATTLE_PARTY_MODEL_TEXTURE_SLOTS);

        slot->modelAnimation.object.mesh = &resource->mesh;
        slot->modelResource = resource;

        slotBufferSize = (u32)g_battlePartyModelBufferSize;
        cursor = &g_battlePartyModelBuffers[task->slotIndex * slotBufferSize];

        skeletonOffset = &func_801A0000.party.skeleton;
        file = &func_801A0000;

        MoveBattleBuffer(
            cursor,
            &file->bytes[skeletonOffset->byteOffset],
            file->party.textures.byteOffset - skeletonOffset->byteOffset
        );

        resource->mesh.skeleton = (EffectSkeleton *)cursor;

        cursor += file->party.meshPartsOffset -
                  skeletonOffset->byteOffset;

        resource->mesh.parts = (u32 *)cursor;

        cursor += file->party.animationBankOffset - file->party.meshPartsOffset;
        resource->mesh.modelAnimationBank = (union BattleModelAnimationBank *)cursor;

        ReserveBattleProjectedVertexBuffer((const BattleMeshSectionTrailer *)cursor);

        cursor += file->party.dynamicTextureOffset - file->party.animationBankOffset;

        resource->dynamicTextureTable =
            (BattleDynamicTextureTable *)cursor;

        if (file->party.cameraAnimationOffset == file->party.dynamicTextureOffset) {
            resource->dynamicTextureTable = NULL;
        }

        cursor += file->party.cameraAnimationOffset - file->party.dynamicTextureOffset;
        resource->cameraAnimationCollection = (struct BattleCameraAnimationCollection *)cursor;

        resource->storage.secondaryModelBuffer =
            cursor + (file->party.textures.byteOffset - file->party.cameraAnimationOffset);

        MoveBattleBuffer(
            g_battleModelAnimationOverrideBuffers[task->slotIndex].modelStream,
            &file->bytes[file->party.overrideStreamOffset],
            file->party.overrideStreamEndOffset - file->party.overrideStreamOffset
        );

        g_battleModelAnimationOverrideBuffers[task->slotIndex].modelMesh.modelAnimationBank =
            (union BattleModelAnimationBank *)g_battleModelAnimationOverrideBuffers[task->slotIndex].modelStream;

        if (file->party.overrideStreamEndOffset == file->party.overrideStreamOffset) {
            g_battleModelAnimationOverrideBuffers[task->slotIndex].modelMesh.modelAnimationBank = NULL;
        }

        return BATTLE_TASK_FINISHED;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

/* The loader assumes a free or reusable descriptor and valid archive section spans. */
s32 LoadBattleEdeaModelResources(BattleTaskHeader *taskHeader) {
    BattleModelLoadTask *task = (BattleModelLoadTask *)taskHeader;
    BattleEffectSlot *slot;
    struct BattleModelResource *resource;
    struct BattleModelResource *entry;
    BattleArchiveBuffer *textureFile;
    u32 textureByteOffset;
    u32 soundBankByteOffset;
    BattleArchiveBuffer *file;
    BattleModelSectionOffset *textureOffset;
    BattleModelSectionOffset *soundTextureOffset;
    BattleModelSectionOffset *skeletonOffset;
    u8 *cursor;
    s32 slotIndex;
    s32 resourceIndex;
    s32 loadedState;
    u32 slotBufferSize;
    u8 modelId;

    slotIndex = task->slotIndex;
    slot = &g_battleEntitySlots[slotIndex];

    switch (task->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        RequestUncompressedBattleResourceLoad(
            g_battlePartyModelResourceIdLists[task->modelId][slot->modelVariant],
            func_801A0000.bytes
        );

        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        textureOffset = &func_801A0000.edea.soundAndTextureOffsets[
            BATTLE_MODEL_SECTION_TEXTURES
        ];

        textureFile = &func_801A0000;

        AllocateAndQueueBattleModelTextures(
            (BattleModelTexturePackage *)&textureFile->bytes[textureOffset->byteOffset],
            (BattleModelMeshTable *)&textureFile->bytes[textureFile->edea.meshPartsOffset],
            (u16)~(BATTLE_PARTY_MODEL_TEXTURE_MASK <<
                   (slotIndex * BATTLE_PARTY_MODEL_TEXTURE_SLOTS))
        );

        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_LOAD_SOUND:
        soundTextureOffset = &func_801A0000.edea.soundAndTextureOffsets[
            BATTLE_MODEL_SECTION_TEXTURES
        ];

        textureByteOffset = soundTextureOffset->byteOffset;
        soundBankByteOffset = soundTextureOffset[
            BATTLE_MODEL_SECTION_SOUND_BANK -
            BATTLE_MODEL_SECTION_TEXTURES
        ].byteOffset;

        if (textureByteOffset != soundBankByteOffset) {
            LoadSoundBankIntoLowerSpuSlot(
                (SndBankDesc *)&func_801A0000.bytes[soundBankByteOffset],
                slotIndex,
                0
            );
        }

        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_SOUND:
        if (sndGetEngineState() == 0) {
            resource = FindFreeBattleModelResource();

            resourceIndex = 0;
            loadedState = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
            entry = g_battleModelResources;

            for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT;
                 resourceIndex++, entry++) {
                if (entry->state == loadedState &&
                    entry->modelId == task->modelId) {
                    resource = entry;
                    break;
                }
            }

            modelId = task->modelId;
            resource->state = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
            resource->modelId = modelId;

            resource->textureSlotMask =
                BATTLE_PARTY_MODEL_TEXTURE_MASK <<
                (task->slotIndex * BATTLE_PARTY_MODEL_TEXTURE_SLOTS);

            slot->modelAnimation.object.mesh = &resource->mesh;
            slot->modelResource = resource;

            slotBufferSize = (u32)g_battlePartyModelBufferSize;
            cursor = &g_battlePartyModelBuffers[task->slotIndex * slotBufferSize];

            skeletonOffset = &func_801A0000.edea.skeleton;
            file = &func_801A0000;

            MoveBattleBuffer(
                cursor,
                &file->bytes[skeletonOffset->byteOffset],
                file->edea.soundAndTextureOffsets[
                    BATTLE_MODEL_SECTION_SOUND_BANK
                ].byteOffset - skeletonOffset->byteOffset
            );

            resource->mesh.skeleton = (EffectSkeleton *)cursor;

            cursor += file->edea.meshPartsOffset -
                      skeletonOffset->byteOffset;

            resource->mesh.parts = (u32 *)cursor;

            cursor += file->edea.animationBankOffset - file->edea.meshPartsOffset;
            resource->mesh.modelAnimationBank = (union BattleModelAnimationBank *)cursor;

            ReserveBattleProjectedVertexBuffer((const BattleMeshSectionTrailer *)cursor);

            cursor += file->edea.dynamicTextureOffset - file->edea.animationBankOffset;

            resource->dynamicTextureTable =
                (BattleDynamicTextureTable *)cursor;

            if (file->edea.cameraAnimationOffset == file->edea.dynamicTextureOffset) {
                resource->dynamicTextureTable = NULL;
            }

            cursor += file->edea.cameraAnimationOffset - file->edea.dynamicTextureOffset;
            resource->cameraAnimationCollection = (struct BattleCameraAnimationCollection *)cursor;

            cursor += file->edea.scriptBankOffset - file->edea.cameraAnimationOffset;
            resource->mesh.animationScriptBank = (union BattleAnimationScriptBank *)cursor;

            cursor += file->edea.soundEffectTableOffset - file->edea.scriptBankOffset;
            resource->soundEffectTable = (BattleSoundEffectTable *)cursor;

            MoveBattleBuffer(
                g_battleModelAnimationOverrideBuffers[task->slotIndex].modelStream,
                &file->bytes[file->edea.overrideStreamOffset],
                file->edea.overrideStreamEndOffset - file->edea.overrideStreamOffset
            );

            g_battleModelAnimationOverrideBuffers[task->slotIndex].modelMesh.modelAnimationBank =
                (union BattleModelAnimationBank *)g_battleModelAnimationOverrideBuffers[task->slotIndex].modelStream;

            if (file->edea.overrideStreamEndOffset == file->edea.overrideStreamOffset) {
                g_battleModelAnimationOverrideBuffers[task->slotIndex].modelMesh.modelAnimationBank = NULL;
            }

            return BATTLE_TASK_FINISHED;
        }
        break;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

static inline BattleModelLoadTask *GetBattleModelLoadTask(BattleTaskHeader *taskHeader) {
    return (BattleModelLoadTask *)taskHeader;
}

/* The primary model must already be installed and have room for the attachment. */
static s32 LoadBattlePartyWeaponResources(BattleTaskHeader *taskHeader) {
    BattleEffectSlot *slot;
    struct EffectAttachment *attachment;
    struct BattleModelResource *resource;
    struct BattleModelResource *bodyResource;
    struct BattleModelResource *entry;
    BattleArchiveBuffer *textureFile;
    BattleArchiveBuffer *file;
    BattleModelSectionOffset *textureOffset;
    BattleModelSectionOffset *skeletonOffset;
    u8 *cursor;
    s32 slotIndex;
    s32 resourceIndex;
    s32 loadedState;
    u8 modelId;

    slotIndex = GetBattleModelLoadTask(taskHeader)->slotIndex;
    slot = &g_battleEntitySlots[slotIndex];

    switch (GetBattleModelLoadTask(taskHeader)->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        RequestUncompressedBattleResourceLoad(
            g_battleWeaponResourceIdLists[GetBattleModelLoadTask(taskHeader)->modelId][slot->weaponTier],
            func_801A0000.bytes
        );

        GetBattleModelLoadTask(taskHeader)->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        textureOffset = &func_801A0000.attachment.soundAndTextureOffsets[BATTLE_MODEL_SECTION_TEXTURES];
        textureFile = &func_801A0000;

        AllocateAndQueueBattleModelTextures(
            (BattleModelTexturePackage *)&textureFile->bytes[textureOffset->byteOffset],
            (BattleModelMeshTable *)&textureFile->bytes[textureFile->attachment.meshPartsOffset],
            (u16)~(1 << (slotIndex + BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT))
        );

        if (textureOffset->byteOffset != textureFile->attachment.soundAndTextureOffsets[BATTLE_MODEL_SECTION_SOUND_BANK].byteOffset) {
            LoadSoundBankIntoLowerSpuSlot(
                (SndBankDesc *)&textureFile->bytes[textureOffset[BATTLE_MODEL_SECTION_SOUND_BANK -
                                                              BATTLE_MODEL_SECTION_TEXTURES].byteOffset],
                GetBattleModelLoadTask(taskHeader)->slotIndex,
                0
            );
        }

        GetBattleModelLoadTask(taskHeader)->loadState++;
        break;

    case BATTLE_PARTY_MODEL_LOAD_STATE_INSTALL:
        if (sndGetEngineState() == 0) {
            resource = FindFreeBattleModelResource();

            resourceIndex = 0;
            loadedState = BATTLE_MODEL_RESOURCE_STATE_ATTACHMENT_LOADED;
            entry = g_battleModelResources;

            for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT;
                 resourceIndex++, entry++) {
                if (entry->state == loadedState &&
                    entry->modelId == GetBattleModelLoadTask(taskHeader)->modelId) {
                    resource = entry;
                    break;
                }
            }

            resourceIndex = 0;
            loadedState = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
            entry = g_battleModelResources;

            for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT;
                 resourceIndex++, entry++) {
                if (entry->state == loadedState &&
                    entry->modelId == GetBattleModelLoadTask(taskHeader)->modelId) {
                    bodyResource = entry;
                    break;
                }
            }

            skeletonOffset = &func_801A0000.attachment.skeleton;
            file = &func_801A0000;

            attachment = slot->attachment;
            modelId = GetBattleModelLoadTask(taskHeader)->modelId;
            resource->state = BATTLE_MODEL_RESOURCE_STATE_ATTACHMENT_LOADED;
            resource->modelId = modelId;
            bodyResource->sampleBankSlot = GetBattleModelLoadTask(taskHeader)->slotIndex;
            attachment->animation.object.mesh = &resource->mesh;

            cursor = bodyResource->storage.secondaryModelBuffer;

            MoveBattleBuffer(
                cursor,
                &file->bytes[skeletonOffset->byteOffset],
                file->attachment.soundAndTextureOffsets[BATTLE_MODEL_SECTION_SOUND_BANK].byteOffset - skeletonOffset->byteOffset
            );

            skeletonOffset = &func_801A0000.attachment.skeleton;
            resource->mesh.skeleton = (EffectSkeleton *)cursor;

            cursor += file->attachment.meshPartsOffset -
                      skeletonOffset->byteOffset;

            resource->mesh.parts = (u32 *)cursor;

            cursor += file->attachment.animationBankOffset - file->attachment.meshPartsOffset;
            resource->mesh.modelAnimationBank = (union BattleModelAnimationBank *)cursor;

            ReserveBattleProjectedVertexBuffer((const BattleMeshSectionTrailer *)cursor);

            cursor += file->attachment.scriptBankOffset - file->attachment.animationBankOffset;
            bodyResource->mesh.animationScriptBank = (union BattleAnimationScriptBank *)cursor;

            cursor += file->attachment.soundEffectTableOffset - file->attachment.scriptBankOffset;
            bodyResource->soundEffectTable = (BattleSoundEffectTable *)cursor;

            MoveBattleBuffer(
                g_battleModelAnimationOverrideBuffers[GetBattleModelLoadTask(taskHeader)->slotIndex].attachmentStream,
                &file->bytes[file->attachment.overrideStreamOffset],
                file->attachment.overrideStreamEndOffset - file->attachment.overrideStreamOffset
            );

            g_battleModelAnimationOverrideBuffers[GetBattleModelLoadTask(taskHeader)->slotIndex].attachmentMesh.modelAnimationBank =
                (union BattleModelAnimationBank *)g_battleModelAnimationOverrideBuffers[GetBattleModelLoadTask(taskHeader)->slotIndex].attachmentStream;

            if (file->attachment.overrideStreamEndOffset == file->attachment.overrideStreamOffset) {
                g_battleModelAnimationOverrideBuffers[GetBattleModelLoadTask(taskHeader)->slotIndex].attachmentMesh.modelAnimationBank = NULL;
            }

            return BATTLE_TASK_FINISHED;
        }
        break;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

/* The primary model must already be installed and have room for the integrated weapon mesh. */
static s32 LoadBattlePartyIntegratedWeaponResources(BattleTaskHeader *taskHeader) {
    struct BattleModelResource *bodyResource;
    struct BattleModelResource *entry;
    BattleArchiveBuffer *textureFile;
    BattleArchiveBuffer *file;
    BattleModelSectionOffset *textureOffset;
    BattleModelSectionOffset *meshOffset;
    BattlePartyBodyMeshTable *bodyMesh;
    u8 *cursor;
    s32 resourceIndex;
    s32 loadedState;

    switch (GetBattleModelLoadTask(taskHeader)->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        RequestUncompressedBattleResourceLoad(
            g_battleWeaponResourceIdLists[GetBattleModelLoadTask(taskHeader)->modelId][
                g_battleEntitySlots[GetBattleModelLoadTask(taskHeader)->slotIndex].weaponTier
            ],
            func_801A0000.bytes
        );

        GetBattleModelLoadTask(taskHeader)->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        textureOffset = &func_801A0000.integratedWeapon.soundAndTextureOffsets[BATTLE_MODEL_SECTION_TEXTURES];
        textureFile = &func_801A0000;

        AllocateAndQueueBattleModelTextures(
            (BattleModelTexturePackage *)&textureFile->bytes[textureOffset->byteOffset],
            (BattleModelMeshTable *)&textureFile->bytes[textureFile->integratedWeapon.meshParts.byteOffset],
            ~(1 << (GetBattleModelLoadTask(taskHeader)->slotIndex + BATTLE_PARTY_ATTACHMENT_FIRST_TEXTURE_SLOT))
        );

        if (textureOffset->byteOffset != textureFile->integratedWeapon.soundAndTextureOffsets[BATTLE_MODEL_SECTION_SOUND_BANK].byteOffset) {
            LoadSoundBankIntoLowerSpuSlot(
                (SndBankDesc *)&textureFile->bytes[textureOffset[BATTLE_MODEL_SECTION_SOUND_BANK -
                                                              BATTLE_MODEL_SECTION_TEXTURES].byteOffset],
                GetBattleModelLoadTask(taskHeader)->slotIndex,
                0
            );
        }

        GetBattleModelLoadTask(taskHeader)->loadState++;
        break;

    case BATTLE_PARTY_MODEL_LOAD_STATE_INSTALL:
        if (sndGetEngineState() == 0) {
            resourceIndex = 0;
            loadedState = BATTLE_MODEL_RESOURCE_STATE_PARTY_LOADED;
            entry = g_battleModelResources;

            for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT;
                 resourceIndex++, entry++) {
                if (entry->state == loadedState &&
                    entry->modelId == GetBattleModelLoadTask(taskHeader)->modelId) {
                    bodyResource = entry;
                    break;
                }
            }

            meshOffset = &func_801A0000.integratedWeapon.meshParts;
            file = &func_801A0000;
            cursor = bodyResource->storage.secondaryModelBuffer;

            MoveBattleBuffer(
                cursor,
                &file->bytes[meshOffset->byteOffset],
                file->integratedWeapon.soundAndTextureOffsets[BATTLE_MODEL_SECTION_SOUND_BANK].byteOffset -
                    meshOffset->byteOffset
            );

            bodyMesh = (BattlePartyBodyMeshTable *)bodyResource->mesh.parts;
            bodyMesh->partOffsets[BATTLE_PARTY_WEAPON_MESH_INDEX] =
                ((BattleIntegratedWeaponMeshHeader *)cursor)->partData - (u8 *)bodyMesh;
            bodyResource->sampleBankSlot = GetBattleModelLoadTask(taskHeader)->slotIndex;

            cursor += file->integratedWeapon.scriptBankOffset - meshOffset->byteOffset;
            bodyResource->mesh.animationScriptBank = (union BattleAnimationScriptBank *)cursor;

            cursor += file->integratedWeapon.soundEffectTableOffset - file->integratedWeapon.scriptBankOffset;
            bodyResource->soundEffectTable = (BattleSoundEffectTable *)cursor;

            return BATTLE_TASK_FINISHED;
        }
        break;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

/* The original requires a free resource entry and the C0M126 model already loaded. */
s32 LoadBattleUltimeciaLowerHalfResources(BattleTaskHeader *taskHeader) {
    BattleModelLoadTask *task = (BattleModelLoadTask *)taskHeader;
    struct BattleModelResource *resource;
    struct BattleModelResource *newResource;
    s32 loadedState;
    s32 parentModelId;
    struct BattleModelResource *parentResource;
    struct BattleModelResource *entry;
    BattleArchiveBuffer *archive;
    BattleModelSectionOffset *entityOffset;
    BattleModelSectionOffset *aiOffset;
    s32 resourceIndex;
    u8 *heapCursor;

    switch (task->loadState) {
    case BATTLE_MODEL_LOAD_STATE_REQUEST:
        RequestUncompressedBattleResourceLoad(task->modelId + BATTLE_ENEMY_MODEL_RESOURCE_BASE, func_801A0000.bytes);
        task->loadState++;
        break;

    case BATTLE_MODEL_LOAD_STATE_WAIT_FOR_FILE:
        if (g_battleResourceLoadResult < 0) {
            return BATTLE_TASK_RUNNING;
        }

        g_battleC0M127Resource = FindFreeBattleModelResource();
        g_battleC0M127Resource->state = BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED;
        g_battleC0M127Resource->modelId = task->modelId;
        newResource = g_battleC0M127Resource;
        newResource->sampleBankSlot = BATTLE_MODEL_SAMPLE_BANK_SLOT_NONE;
        newResource->textureSlotMask = BATTLE_MODEL_TEXTURE_SLOT_MASK_NONE;

        entityOffset = &func_801A0000.c0m127.sectionOffsets[BATTLE_C0M127_ENTITY_DATA];
        archive = &func_801A0000;
        MoveBattleBuffer(g_battleModelHeapCursor, &archive->bytes[entityOffset->byteOffset],
                      archive->c0m127.sectionOffsets[BATTLE_C0M127_END].byteOffset - entityOffset->byteOffset);

        resourceIndex = 0;
        loadedState = BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED;
        parentModelId = BATTLE_ENTITY_ID_C0M126;
        g_battleC0M127Resource->skeletonSize = 0;
        g_battleC0M127Resource->storage.meshAndAuxDataSize = 0;
        for (; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT; resourceIndex++) {
            entry = &g_battleModelResources[resourceIndex];
            if (entry->state == loadedState && entry->modelId == parentModelId) {
                g_battleC0M126Resource = entry;
            }
        }

        heapCursor = g_battleModelHeapCursor;
        resource = g_battleC0M127Resource;
        parentResource = g_battleC0M126Resource;
        resource->mesh.skeleton = parentResource->mesh.skeleton;
        resource->mesh.parts = &g_battleEmptyMeshParts;
        resource->mesh.modelAnimationBank = parentResource->mesh.modelAnimationBank;
        resource->dynamicTextureTable = NULL;
        resource->mesh.animationScriptBank = parentResource->mesh.animationScriptBank;
        resource->cameraAnimationCollection = parentResource->cameraAnimationCollection;
        resource->enemy.fields.entityData = (BattleEntityData *)heapCursor;

        aiOffset = &func_801A0000.c0m127.sectionOffsets[BATTLE_C0M127_ENEMY_AI];
        heapCursor += aiOffset->byteOffset - aiOffset[BATTLE_C0M127_ENTITY_DATA - BATTLE_C0M127_ENEMY_AI].byteOffset;
        resource->enemy.fields.enemyAiSection = (BattleEnemyAiSection *)heapCursor;
        heapCursor += aiOffset[BATTLE_C0M127_END - BATTLE_C0M127_ENEMY_AI].byteOffset - aiOffset->byteOffset;
        g_battleModelHeapCursor = heapCursor;

        g_battleEntitySlots[task->slotIndex].modelResource = resource;
        g_battleEntitySlots[task->slotIndex].modelAnimation.object.mesh = &resource->mesh;
        task->entity->entityData = &resource->enemy.fields.entityData;
        task->entity->enemyAiSection = &resource->enemy.fields.enemyAiSection;
        return BATTLE_TASK_FINISHED;

    default:
        return BATTLE_TASK_RUNNING;
    }

    return BATTLE_TASK_RUNNING;
}

s32 UpdateBattleModelResourceLoad(void) {
    return ProcessBattleTaskPool(&g_battleModelLoadTaskPool);
}

void QueueBattleModelResourceLoad(s32 modelId, s32 slotIndex, BattleEntity *entity) {
    BattleModelLoadTask *task;
    BattleTaskCallback callback;

    InitializeBattleTaskPool(&g_battleModelLoadTaskPool, &g_battleModelLoadTask,
                             sizeof(BattleModelLoadTask), BATTLE_MODEL_LOAD_TASK_CAPACITY);

    if (modelId < BATTLE_PARTY_MODEL_ID_LIMIT) {
        if (modelId != CHAR_EDEA) {
            callback = LoadBattlePartyModelResources;
        } else {
            callback = LoadBattleEdeaModelResources;
        }
    } else if (modelId < BATTLE_MODEL_RESOURCE_LOAD_SECONDARY) {
        if (modelId == BATTLE_ENTITY_ID_C0M127) {
            callback = LoadBattleUltimeciaLowerHalfResources;
        } else {
            callback = LoadBattleEnemyModelResources;
        }
    } else {
        modelId -= BATTLE_MODEL_RESOURCE_LOAD_SECONDARY;

        if (modelId == CHAR_EDEA) {
            return;
        }

        if (modelId != CHAR_ZELL && modelId != CHAR_KIROS) {
            callback = LoadBattlePartyWeaponResources;
        } else {
            callback = LoadBattlePartyIntegratedWeaponResources;
        }
    }

    task = AllocateAndAppendBattleTask(&g_battleModelLoadTaskPool, callback);
    task->modelId = modelId;
    task->slotIndex = slotIndex;
    task->reserved = 0;
    task->loadState = BATTLE_MODEL_LOAD_STATE_REQUEST;
    task->entity = entity;
}

static inline void *ShiftBattleModelHeapSection(void *section, u32 byteCount) {
    u8 *bytes = section;

    return bytes - byteCount;
}

void CompactBattleModelHeap(u8 *heapBlock, u32 byteCount) {
    s32 sectionIndex;
    s32 modelIndex;

    MoveBattleBuffer(heapBlock, &heapBlock[byteCount], g_battleModelHeapCursor - heapBlock - byteCount);
    for (modelIndex = 0; modelIndex < BATTLE_MODEL_RESOURCE_COUNT; modelIndex++) {
        if (g_battleModelResources[modelIndex].state == BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED) {
            if ((u8 *)g_battleModelResources[modelIndex].mesh.skeleton > heapBlock) {
                g_battleModelResources[modelIndex].mesh.skeleton =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].mesh.skeleton, byteCount);
            }
            if ((u8 *)g_battleModelResources[modelIndex].mesh.parts > heapBlock) {
                g_battleModelResources[modelIndex].mesh.parts =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].mesh.parts, byteCount);
            }
            if ((u8 *)g_battleModelResources[modelIndex].mesh.modelAnimationBank > heapBlock) {
                g_battleModelResources[modelIndex].mesh.modelAnimationBank =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].mesh.modelAnimationBank, byteCount);
            }
            if ((u8 *)g_battleModelResources[modelIndex].mesh.animationScriptBank > heapBlock) {
                g_battleModelResources[modelIndex].mesh.animationScriptBank =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].mesh.animationScriptBank, byteCount);
            }
            for (sectionIndex = 0; sectionIndex < BATTLE_MODEL_ENEMY_SECTION_COUNT; sectionIndex++) {
                if (g_battleModelResources[modelIndex].enemy.sections[sectionIndex] > heapBlock) {
                    g_battleModelResources[modelIndex].enemy.sections[sectionIndex] -= byteCount;
                }
            }
            if ((u8 *)g_battleModelResources[modelIndex].soundEffectTable > heapBlock) {
                g_battleModelResources[modelIndex].soundEffectTable =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].soundEffectTable, byteCount);
            }
            if ((u8 *)g_battleModelResources[modelIndex].cameraAnimationCollection > heapBlock) {
                g_battleModelResources[modelIndex].cameraAnimationCollection =
                    ShiftBattleModelHeapSection(g_battleModelResources[modelIndex].cameraAnimationCollection, byteCount);
            }
            if ((u8 *)g_battleModelResources[modelIndex].dynamicTextureTable > heapBlock) {
                g_battleModelResources[modelIndex].dynamicTextureTable = (BattleDynamicTextureTable *)(
                    (u16 *)g_battleModelResources[modelIndex].dynamicTextureTable - byteCount / sizeof(u16)
                );
            }
        }
    }
    g_battleModelHeapCursor -= byteCount;
}

/* The original assumes a registered mesh; a failed lookup reads past the table. */
void ReleaseBattleModelResources(EffectMesh *mesh) {
    struct BattleModelResource *resource = g_battleModelResources;
    s32 resourceIndex;
    u8 *heapBlock;

    for (resourceIndex = 0; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT; resourceIndex++) {
        if (&resource->mesh == mesh) {
            break;
        }
        resource++;
    }

    if (resource->state != BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED) {
        return;
    }

    heapBlock = (u8 *)resource->mesh.skeleton;
    CompactBattleModelHeap(heapBlock, resource->skeletonSize);
    resource->state = BATTLE_MODEL_RESOURCE_FREE;

    for (resourceIndex = 0; resourceIndex < BATTLE_MODEL_RESOURCE_COUNT; resourceIndex++) {
        if (g_battleModelResources[resourceIndex].state == BATTLE_MODEL_RESOURCE_HEAP_ALLOCATED &&
            g_battleModelResources[resourceIndex].modelId == resource->modelId) {
            return;
        }
    }

    heapBlock = (u8 *)resource->mesh.parts;
    CompactBattleModelHeap(heapBlock, resource->storage.meshAndAuxDataSize);
    g_battleModelTextureSlotMask &= ~resource->textureSlotMask;
    if (resource->sampleBankSlot != BATTLE_MODEL_SAMPLE_BANK_SLOT_NONE) {
        g_battleModelSampleBankSlotMask &= ~(1 << resource->sampleBankSlot);
    }
}

void ReleaseBattleModelResourcesById(s32 modelId) {
    struct BattleModelResource *resource = g_battleModelResources;
    s32 resourceIndex = 0;
    s32 secondaryModelId = modelId + BATTLE_MODEL_RESOURCE_LOAD_SECONDARY;

    do {
        if (resource->modelId == modelId || resource->modelId == secondaryModelId) {
            resource->state = BATTLE_MODEL_RESOURCE_FREE;
        }
        resourceIndex++;
        resource++;
    } while (resourceIndex < BATTLE_MODEL_RESOURCE_COUNT);
}


void InitializeBattleModelResourceSystem(void) {
    s32 resourceIndex = BATTLE_MODEL_RESOURCE_COUNT - 1;

    g_battleModelHeapCursor = (u8 *)EnterBattleStageOverlay;
    g_battleProjectedVertexBuffer = (BattleProjectedMeshVertex *)g_battlePartyModelBuffers;

    for (; resourceIndex >= 0; resourceIndex--) {
        g_battleModelResources[resourceIndex].state = BATTLE_MODEL_RESOURCE_FREE;
    }

    g_battleProjectedVertexCapacity = 0;
    g_battleModelTextureSlotMask = BATTLE_PARTY_RESERVED_MODEL_TEXTURE_MASK;
    g_battleModelSampleBankSlotMask = 0;
    g_battleModelAnimationOverrideBuffers = g_battleModelAnimationOverrideStorage;
}

void ResetBattleVramTransferQueue(void) {
    g_battleVramTransferCount = 0;
}
