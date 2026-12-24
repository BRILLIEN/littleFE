/* 整屏猫脸。纯 C，不依赖 LVGL 和硬件：固件、测试和网页预览共用。
   毛色底图只在换外貌时算一次；每帧只重画变化的区域。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define CAT_S 466 /* 屏幕边长 */

/* ---------- 外貌：手机和网页改的就是它。颜色都是 0xRRGGBB ---------- */
enum { CAT_PLAIN, CAT_TABBY, CAT_CALICO, CAT_HEARTS, CAT_STARRY, CAT_BLAZE, CAT_PATTERNS };
enum { WEAR_NONE, WEAR_BAND, WEAR_BELL, WEAR_FLOWER, WEAR_GLASSES, WEAR_STICKER, WEAR_CROWN, WEAR_COUNT };
typedef struct {
    uint32_t fur, cap, belly;  /* 三大色块：脸、头顶、下半脸 */
    uint32_t nose, line, whisker, blush, iris;
    uint8_t pattern;
    uint8_t eye_size;   /* %，80..115 */
    uint8_t pupil;      /* %，瞳孔大小，50..130 */
    uint8_t whiskers;   /* 每侧根数，0..3 */
    uint8_t wear;       /* 配饰 WEAR_* */
} cat_look_t;

typedef struct { const char *name; cat_look_t look; } cat_preset_t;
extern const cat_preset_t cat_presets[];
extern const int cat_preset_count;

/* ---------- 表情：名字和 Pip 的情绪一一对应，方便接入 ---------- */
enum {
    CAT_NEUTRAL, CAT_HAPPY, CAT_SAD, CAT_ANGRY, CAT_SURPRISED, CAT_SLEEPY, CAT_ASLEEP, CAT_SKEPTICAL,
    CAT_CURIOUS, CAT_LOVE, CAT_DIZZY, CAT_OUCH,
    CAT_CATNIP, CAT_PINKEYE, CAT_NAUSEOUS, CAT_SICK, CAT_TIRED, CAT_EXHAUSTED,
    CAT_ANNOYED, CAT_FURIOUS, CAT_RAGE, CAT_SWEARING, CAT_INDIGNANT, CAT_BELLIGERENT, CAT_HURT,
    CAT_DISGUSTED, CAT_SUSPICIOUS, CAT_CYNICAL, CAT_AFRAID, CAT_NERVOUS, CAT_DESPONDENT, CAT_LONELY, CAT_GLOOMY, CAT_DULL,
    CAT_SHY, CAT_SMUG, CAT_BORED, CAT_SHOCKED, CAT_DISMAYED, CAT_PUZZLED,
    CAT_AMAZED, CAT_CHEEKY, CAT_CONTENT, CAT_COMFY,
    CAT_YES, CAT_NO,
    /* 运动用 */
    CAT_WORKOUT, CAT_URGE, CAT_PROUD,
    CAT_MOODS
};
const char *cat_mood_name(int mood);

/* 眼睛的画法：平时是大圆眼，情绪强烈时换成符号（趁眨眼时切换） */
enum { EYE_DISC, EYE_STAR, EYE_HEART, EYE_BEAD, EYE_SQUEEZE, EYE_SPIRAL };
/* 头边的漫画符号 */
enum { MARK_NONE, MARK_BANG, MARK_ASK, MARK_DOTS, MARK_ANGER, MARK_GLOOM };

/* 一张脸的全部可动参数；0 = 平常的样子 */
typedef struct {
    float eye, mark;        /* EYE_*、MARK_*：直接切换，不过渡 */
    float lid_up, lid_low;  /* 上下眼皮，0 睁开 .. 1 合拢 */
    float asym;             /* 右眼上眼皮再多合一点（负数：左眼） */
    float tilt;             /* 正：眼角内侧压低（凶），负：外侧下垂（委屈），像素 */
    float arc;              /* 合眼时的弧度：正 下弯（睡），负 上弯（笑），像素 */
    float pupil;            /* 瞳孔大小的增减，比例 */
    float slit;             /* 瞳孔变竖 0..1 */
    float size;             /* 眼睛大小的增减，比例 */
    float gaze_x, gaze_y;   /* -1..1 */
    float smile;            /* 嘴角：0 小 w 形，-1 撇嘴 */
    float mouth;            /* 张嘴 0..1 */
    float mouth_w;          /* 嘴宽的增减，比例 */
    float blush, whisker;   /* 腮红 0..1；胡须下垂（正）或上扬（负），像素 */
    float tremble;          /* 发抖，像素 */
    float sweat, tear, zzz; /* 汗珠、眼泪、睡觉的 Z，0..1 */
} cat_pose_t;
#define CAT_POSE_N ((int)(sizeof(cat_pose_t) / sizeof(float)))

typedef struct { int16_t x0, y0, x1, y1; } cat_rect_t; /* 不含 x1、y1 */
typedef struct { int32_t kind; cat_rect_t box; float p[14]; } cat_item_t;
#define CAT_ITEMS 14
#define CAT_RECTS CAT_ITEMS

typedef struct {
    cat_look_t look;
    uint16_t *bg;     /* 毛色底图，CAT_S * CAT_S，调用者提供（放 PSRAM） */
    int mood;
    cat_pose_t cur, vel;
    float t, blink, blink_in, glance_in, gx, gy, pop; /* pop: 漫画符号弹出的程度 */
    float look_x, look_y, look_s; /* 正在看的地方，还看多久 */
    float talk;       /* 正在叫：嘴张多大 0..1 */
    float ring;       /* 进度圈 0..1，负数不显示 */
    uint32_t rng;
    cat_item_t shown[CAT_ITEMS];
    int shown_n;
    bool all;         /* 下一帧整屏重画 */
    bool away;        /* 不在家：只画字条 */
} cat_t;

void cat_init(cat_t *c, uint16_t *bg, const cat_look_t *look, uint32_t seed);
void cat_set_look(cat_t *c, const cat_look_t *look); /* 重算底图，较慢 */
void cat_set_mood(cat_t *c, int mood);
void cat_snap(cat_t *c);                             /* 立刻变成目标表情，不过渡 */
void cat_look_at(cat_t *c, float x, float y, float secs); /* -1..1，看向某处 */
void cat_set_talk(cat_t *c, float open);             /* 跟着声音张嘴，0 恢复表情本来的嘴 */
void cat_set_ring(cat_t *c, float progress);         /* 负数：不显示 */
void cat_set_away(cat_t *c, bool away);              /* 离家出走：换成留字条的画面 */
void cat_tick(cat_t *c, float dt);
/* 把变化的部分画进 fb（RGB565，本机字节序），返回需要刷到屏幕的矩形数，最多 CAT_RECTS 个 */
int cat_render(cat_t *c, uint16_t *fb, cat_rect_t *out);
