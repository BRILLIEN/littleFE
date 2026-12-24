/* 住在板子上的猫，以及它和手机的联动。纯 C，不依赖蓝牙和硬件：收发的都是一小段字节，可以在电脑上测试。

   猫只有一只，归板子管。手机要猫：板子发出存档和一个编号，手机确认收到后，猫才算在手机里。
   手机还猫：带着同一个编号送回来。编号对不上的一律不认，所以断线、重发都不会多出一只。
   猫在手机里时，手机每隔几秒送一份备份；断线满两分钟，板子用备份把它接回家。

   一条消息拆成若干帧：[类型][序号，最高位表示最后一帧][内容]。多字节数一律小端。 */
#pragma once
#include "cat_face.h"
#include "save.h"

#define PET_PROTO 1
#define PET_LOOK 13
#define PET_KEYS 4        /* 记住几台手机 */
#define PET_RETURN_S 120  /* 断线多久后自己回家 */
#define PET_QUIET_S 180   /* 连着但手机一直没动静（App 被系统冻住），也回家 */
#define PET_MSG 1200

enum { PET_HOME, PET_LENT, PET_EMPTY }; /* 猫在板子上 / 在手机里 / 还没有猫 */
enum { /* 手机 → 板子 */
    MSG_HELLO = 1, /* 版本 u8，手机钥匙 16 字节，本地秒 i64 */
    MSG_TAKE,      /* 想要猫 */
    MSG_GOT,       /* 收到了，编号 u32 */
    MSG_GIVE,      /* 还猫：同 MSG_CAT，用途那一字节不管 */
    MSG_BACKUP,    /* 备份，格式同上 */
    MSG_LOOK,      /* 外貌 13 × u32，双向 */
    MSG_ACT,       /* 动作 u8，a i32，b i32：猫在板子上时，手机上的操作 */
    MSG_WAND,      /* 开关 u8：要不要甩动数据 */
    MSG_CENTER,    /* 逗猫棒对准 */
    MSG_RECALL,    /* 不管它在哪台手机里，让它回家 */
};
enum { /* 板子 → 手机 */
    MSG_INFO = 0x81, /* 版本 u8，认识这台手机吗 u8，猫在哪 u8，编号 u32，电量 i8（-1 不知道），充电 u8，存档大小 u16 */
    MSG_CAT,         /* 用途 u8（0 只是给你看，1 交给你），编号 u32，crc u32，存档 */
    MSG_SAY,         /* 类 u8（0 叫声，其余同 grow_kind_t），编号 u8，第一次 u8 */
    MSG_AIM,         /* x i16，y i16，-10000..10000 */
    MSG_COME,        /* 主人摇板子叫它回去 */
};
enum { ACT_STROKE, ACT_POKE, ACT_STEPS, ACT_EXERCISE, ACT_REST, ACT_CFG, ACT_PHONE, ACT_PLAY };

typedef struct { /* 存进闪存的内容 */
    uint32_t magic, lease;
    uint8_t where, nkeys, keys[PET_KEYS][16];
    uint32_t look[PET_LOOK];
    save_t cat;
    uint32_t crc; /* 以上全部 */
} pet_save_t;

typedef struct {
    brain_t b;
    checkin_t c;
    growth_t g;
    uint32_t look[PET_LOOK], lease;
    uint8_t where, nkeys, keys[PET_KEYS][16];
    /* 时间：本地秒 = base + 开机毫秒 / 1000；base 为 0 表示还不知道 */
    int64_t base, ms;
    /* 连接 */
    void (*send)(void *ctx, const uint8_t *frame, int n);
    void *ctx;
    int frame_max;
    bool linked, trusted, asking, pending, wand;
    uint8_t asker[16];
    int64_t lost_at, ask_at, pend_at, mirror_at, come_at, heard_at;
    uint8_t rx[PET_MSG];
    int rx_n, rx_next;
    int battery; /* -1 不知道 */
    bool charging;
    /* 给固件看的：处理完自己清掉 */
    bool store_now, changed, look_new, time_new, center;
} pet_t;

void pet_init(pet_t *p, const uint32_t look[PET_LOOK], void (*send)(void *, const uint8_t *, int), void *ctx);
void pet_store(const pet_t *p, pet_save_t *out);
bool pet_load(pet_t *p, const pet_save_t *s);
void pet_set_time(pet_t *p, int64_t local); /* 时钟芯片或手机给的时间 */
int64_t pet_now(const pet_t *p);            /* 0：还不知道 */
void pet_tick(pet_t *p, int64_t ms);        /* ms: 开机以来的毫秒，经常调用 */

void pet_born(pet_t *p, uint32_t seed);      /* 领养：要先知道时间 */
void pet_show(pet_t *p, cat_t *cat);        /* 决定屏幕上画什么；猫在家时用它自己的表情 */

void pet_link_up(pet_t *p, int frame_max);
void pet_link_down(pet_t *p);
void pet_rx(pet_t *p, const uint8_t *frame, int n);

void pet_confirm(pet_t *p);                 /* asking 时按下 BOOT：允许这台手机 */
void pet_shake(pet_t *p);
void pet_aim(pet_t *p, float x, float y);
/* 猫身上发生的事，手机和板子共用这一份 */
bool pet_act(brain_t *b, checkin_t *c, growth_t *g, int act, int32_t x, int32_t y);
void pet_touch(pet_t *p, int act);          /* 板子上的摸和戳 */
