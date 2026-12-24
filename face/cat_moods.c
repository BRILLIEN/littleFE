#include "cat_face.h"

typedef struct { const char *name; cat_pose_t p; } row_t;
#define M(id, n, ...) [id] = {n, {__VA_ARGS__}}

static const row_t rows[CAT_MOODS] = {
    M(CAT_NEUTRAL, "neutral", 0),
    M(CAT_HAPPY, "happy", .lid_up = 1, .lid_low = 1, .arc = -46, .mouth = .6f, .blush = 1, .whisker = -8),
    M(CAT_SAD, "sad", .lid_up = .34f, .tilt = -24, .gaze_y = .6f, .smile = -1, .whisker = 14, .tear = 1),
    M(CAT_ANGRY, "angry", .lid_up = .42f, .tilt = 30, .slit = .6f, .smile = -1, .whisker = -6),
    M(CAT_SURPRISED, "surprised", .size = .12f, .pupil = -.35f, .mouth = .3f, .mouth_w = -.2f, .mark = MARK_BANG, .whisker = -10),
    M(CAT_SLEEPY, "sleepy", .lid_up = .66f, .gaze_y = .5f, .mouth = .14f, .mouth_w = -.2f, .whisker = 8),
    M(CAT_ASLEEP, "asleep", .lid_up = 1, .lid_low = 1, .arc = 34, .whisker = 10, .zzz = 1),
    M(CAT_SKEPTICAL, "skeptical", .lid_up = .2f, .asym = .36f, .pupil = -.2f, .smile = -.5f),
    M(CAT_CURIOUS, "curious", .size = .06f, .pupil = .2f, .gaze_y = -.4f, .mark = MARK_ASK, .whisker = -8),
    M(CAT_LOVE, "love", .eye = EYE_HEART, .size = .06f, .blush = 1, .mouth = .35f, .whisker = -8),
    M(CAT_DIZZY, "dizzy", .eye = EYE_SPIRAL, .mouth = .3f, .mouth_w = .1f, .smile = -1),
    M(CAT_OUCH, "ouch", .eye = EYE_SQUEEZE, .smile = -1, .mouth_w = .2f, .whisker = -10),

    M(CAT_CATNIP, "catnip", .eye = EYE_STAR, .lid_up = .3f, .pupil = .35f, .blush = 1, .mouth = .4f, .whisker = 4),
    M(CAT_PINKEYE, "pinkeye", .lid_up = .1f, .asym = 1, .arc = 4, .smile = -.8f, .tear = 1),
    M(CAT_NAUSEOUS, "nauseous", .eye = EYE_SPIRAL, .size = -.25f, .smile = -1, .mouth_w = .2f, .sweat = 1, .whisker = 10),
    M(CAT_SICK, "sick", .lid_up = .6f, .tilt = -14, .gaze_y = .5f, .smile = -1, .blush = 1, .sweat = 1, .whisker = 16),
    M(CAT_TIRED, "tired", .lid_up = .58f, .tilt = -12, .gaze_y = .5f, .smile = -.6f, .whisker = 12),
    M(CAT_EXHAUSTED, "exhausted", .lid_up = 1, .lid_low = 1, .tilt = -12, .arc = 4, .mouth = .4f, .smile = -.5f, .whisker = 18, .sweat = 1),

    M(CAT_ANNOYED, "annoyed", .lid_up = .46f, .pupil = -.25f, .gaze_x = .8f, .smile = -.7f, .mark = MARK_DOTS),
    M(CAT_FURIOUS, "furious", .lid_up = .46f, .tilt = 38, .slit = .8f, .mouth = .4f, .smile = -1, .whisker = -10, .mark = MARK_ANGER),
    M(CAT_RAGE, "rage", .lid_up = .46f, .tilt = 44, .slit = 1, .mouth = 1, .mouth_w = .3f, .smile = -1, .whisker = -14, .tremble = 2.5f, .mark = MARK_ANGER),
    M(CAT_SWEARING, "swearing", .eye = EYE_SQUEEZE, .mouth = .9f, .mouth_w = .3f, .smile = -1, .whisker = -10, .tremble = 1.6f, .mark = MARK_ANGER),
    M(CAT_INDIGNANT, "indignant", .lid_up = .3f, .tilt = 20, .gaze_y = -.6f, .pupil = -.2f, .smile = -1, .mouth_w = -.3f, .blush = 1),
    M(CAT_BELLIGERENT, "belligerent", .lid_up = .5f, .tilt = 18, .slit = .5f, .mouth_w = .3f),
    M(CAT_HURT, "hurt", .lid_up = .22f, .tilt = -26, .pupil = .3f, .gaze_x = -.4f, .gaze_y = .5f, .smile = -1, .mouth_w = -.3f, .whisker = 12, .tremble = .5f, .tear = .8f),

    M(CAT_DISGUSTED, "disgusted", .lid_up = .5f, .lid_low = .26f, .pupil = -.3f, .gaze_x = -.9f, .smile = -1, .mouth_w = .4f),
    M(CAT_SUSPICIOUS, "suspicious", .lid_up = .6f, .lid_low = .46f, .pupil = -.25f, .smile = -.5f),
    M(CAT_CYNICAL, "cynical", .lid_up = .5f, .pupil = -.35f, .gaze_y = -.7f, .gaze_x = .4f, .smile = -.6f),
    M(CAT_AFRAID, "afraid", .size = .1f, .pupil = -.6f, .smile = -1, .mouth_w = .3f, .whisker = 14, .tremble = 2.2f, .sweat = 1),
    M(CAT_NERVOUS, "nervous", .pupil = -.45f, .gaze_x = .7f, .smile = -1, .mouth_w = .1f, .tremble = .8f, .sweat = 1),
    M(CAT_DESPONDENT, "despondent", .eye = EYE_BEAD, .gaze_y = .8f, .smile = -1, .whisker = 18, .mark = MARK_GLOOM),
    M(CAT_LONELY, "lonely", .lid_up = .24f, .tilt = -18, .size = -.08f, .pupil = .2f, .gaze_x = -.6f, .gaze_y = .7f, .smile = -1, .mouth_w = -.35f, .whisker = 14),
    M(CAT_GLOOMY, "gloomy", .lid_up = .6f, .gaze_y = .6f, .smile = -1, .whisker = 16, .mark = MARK_GLOOM),
    M(CAT_DULL, "dull", .eye = EYE_BEAD, .mouth = .16f, .mouth_w = -.2f),

    M(CAT_SHY, "shy", .lid_up = .2f, .tilt = -12, .pupil = .25f, .gaze_x = -.9f, .gaze_y = .5f, .blush = 1, .mouth_w = -.3f),
    M(CAT_SMUG, "smug", .lid_up = .56f, .gaze_x = .5f, .mouth_w = .5f, .blush = 1, .whisker = -8),
    M(CAT_BORED, "bored", .lid_up = .5f, .pupil = -.2f, .smile = -.5f, .whisker = 6, .mark = MARK_DOTS),
    M(CAT_SHOCKED, "shocked", .eye = EYE_BEAD, .size = -.12f, .mouth = 1, .mouth_w = -.1f, .whisker = -16, .tremble = 1, .mark = MARK_BANG),
    M(CAT_DISMAYED, "dismayed", .eye = EYE_BEAD, .size = .1f, .mouth = .5f, .smile = -1, .sweat = 1, .whisker = 8),
    M(CAT_PUZZLED, "puzzled", .asym = .4f, .pupil = -.1f, .gaze_x = .4f, .gaze_y = -.5f, .smile = -.5f, .mouth_w = -.3f, .mark = MARK_ASK),

    M(CAT_AMAZED, "amazed", .eye = EYE_STAR, .size = .12f, .pupil = .35f, .mouth = .8f, .blush = 1, .whisker = -12),
    M(CAT_CHEEKY, "cheeky", .asym = 1, .arc = -34, .pupil = .15f, .mouth = .45f, .blush = 1, .whisker = -8),
    M(CAT_CONTENT, "content", .lid_up = 1, .lid_low = 1, .arc = -40, .blush = 1, .whisker = -4),
    M(CAT_COMFY, "comfy", .lid_up = 1, .lid_low = 1, .arc = 4, .blush = 1, .mouth_w = .3f),

    M(CAT_YES, "yes", .pupil = .2f, .mouth = .5f, .whisker = -8),
    M(CAT_NO, "no", .lid_up = 1, .lid_low = 1, .tilt = 12, .arc = 4, .smile = -1),

    M(CAT_WORKOUT, "workout", .eye = EYE_STAR, .pupil = .25f, .mouth = .7f, .sweat = 1, .whisker = -8),
    M(CAT_URGE, "urge", .lid_up = .36f, .tilt = 26, .pupil = -.15f, .smile = -.6f, .whisker = -4, .mark = MARK_BANG),
    M(CAT_PROUD, "proud", .lid_up = 1, .lid_low = 1, .arc = -50, .mouth = 1, .mouth_w = .2f, .blush = 1, .whisker = -12),
};

const char *cat_mood_name(int m) { return m >= 0 && m < CAT_MOODS ? rows[m].name : ""; }
const cat_pose_t *cat_mood_pose(int m) { return &rows[m >= 0 && m < CAT_MOODS ? m : 0].p; }

const cat_preset_t cat_presets[] = {
    /*           脸        头顶      下半脸    鼻子      线条      胡须      腮红      眼睛 */
    {"小黑猫", {0x24222B, 0xF3C063, 0x24222B, 0xE59A92, 0xF6EBD2, 0xF6EBD2, 0xE8806E, 0xB9E37A, CAT_BLAZE, 100, 105, 0, WEAR_NONE}},
    {"金渐层", {0xF3C063, 0xC98232, 0xFFF1D0, 0xD9654C, 0x3B2214, 0x3B2214, 0xF58E62, 0x9BDB6A, CAT_PLAIN, 100, 100, 0, WEAR_NONE}},
    {"银渐层", {0xD3DAE2, 0x8D99A8, 0xFFFFFF, 0xE08A8A, 0x2A3038, 0x2A3038, 0xF5A3A3, 0x5FD3B4, CAT_PLAIN, 100, 100, 0, WEAR_NONE}},
    {"蓝猫", {0x8496AE, 0x5B6C85, 0xDCE4EE, 0x4A5568, 0x1C2431, 0x1C2431, 0xE895A0, 0xFFC247, CAT_PLAIN, 100, 100, 0, WEAR_NONE}},
    {"虎斑", {0xF0A24A, 0xB5631C, 0xFFEFD2, 0xD9654C, 0x3B2214, 0x3B2214, 0xF47F5A, 0xFFDD55, CAT_TABBY, 100, 100, 0, WEAR_NONE}},
    {"三花", {0xFFF6E8, 0xFFF6E8, 0xFFFFFF, 0xEE8C80, 0x33272A, 0x33272A, 0xF7A08E, 0xB9D85A, CAT_CALICO, 100, 100, 0, WEAR_NONE}},
    {"奶牛", {0xFFFFFF, 0x34343C, 0xFFFFFF, 0xEE9AA0, 0x26262C, 0x26262C, 0xF7AAB0, 0x8FD0F0, CAT_PLAIN, 100, 100, 0, WEAR_NONE}},
};
const int cat_preset_count = sizeof cat_presets / sizeof cat_presets[0];
