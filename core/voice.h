/* 小猫的声音：实时算出来的，不用录音文件。纯 C，固件和网页共用。
   一次喵叫 = 一串谐波，按"嘴型"（两个共鸣峰）调大小，音高和嘴型跟着关键点变。 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define VOICE_RATE 16000 /* 单声道，16 位 */

typedef enum {
    SND_NONE,
    SND_CHIRP,   /* 咕噜一声打招呼，尾音上扬 */
    SND_SOFT,    /* 轻轻的喵 */
    SND_MEOW,    /* 喵 */
    SND_CALL,    /* 大声催，连叫两声 */
    SND_LONG,    /* 想你：拖长、往下滑 */
    SND_CHEER,   /* 庆祝：两声咕噜接一声喵 */
    SND_OUCH,    /* 被戳疼 */
    SND_GROWL,   /* 低吼 */
    SND_YAWN,    /* 打哈欠 */
    SND_CHATTER, /* 盯着小鸟，咔咔咔 */
    SND_PURR,    /* 呼噜，会一直响到时间用完 */
    SND_COUNT
} snd_t;

enum { TIMBRE_KITTEN, TIMBRE_CLEAR, TIMBRE_DEEP, TIMBRES };

typedef struct {
    uint8_t timbre, volume; /* volume 0..100，0 静音 */
    uint8_t kind, part;     /* 正在发的声音，第几节 */
    int32_t pos, len;       /* 当前这节的采样位置和长度 */
    int32_t left;           /* 呼噜还剩多少采样 */
    float pitch, speed, gain; /* 每次叫都略有不同 */
    float phase, trill, amp[24], step[24];
    int32_t n;              /* 谐波个数 */
    float lp, bp1, bp2, duck, level;
    float purr;             /* 呼噜的音量，渐入渐出 */
    float purr_pos, purr_env, r1, r2, r3, r4;
    uint32_t rng;
} voice_t;

void voice_init(voice_t *v, uint32_t seed);
void voice_play(voice_t *v, snd_t s, bool quiet); /* quiet: 夜里，小声。新的叫声打断旧的；呼噜可以和叫声叠着 */
void voice_purr(voice_t *v, float secs, bool quiet); /* 再呼噜这么久，不会累加 */
void voice_stop(voice_t *v);
bool voice_busy(const voice_t *v);
float voice_level(const voice_t *v); /* 现在叫得多大声 0..1，用来张嘴；呼噜不张嘴 */
void voice_render(voice_t *v, int16_t *out, int n);
snd_t voice_for(int say); /* brain_say() 的动静该发什么声 */
