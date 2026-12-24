/* 一只猫的全部状态。板子存盘、蓝牙传输、网页存档用同一种格式；
   三处编译出来的大小必须一样，下面的断言保证这一点。 */
#pragma once
#include <string.h>
#include "brain.h"
#include "growth.h"
#define SAVE_MAGIC 0x6C666531u
typedef struct { uint32_t magic; brain_t b; checkin_t c; growth_t g; } save_t;
_Static_assert(sizeof(brain_t) == 256 && sizeof(checkin_t) == 588 && sizeof(growth_t) == 48, "存档格式变了：升 VERSION，并处理旧存档");

static inline void save_pack(save_t *s, const brain_t *b, const checkin_t *c, const growth_t *g)
{
    memset(s, 0, sizeof *s);
    s->magic = SAVE_MAGIC, s->b = *b, s->c = *c, s->g = *g;
}
bool save_ok(const save_t *s); /* 版本对、每个数都在合理范围内 */
uint32_t save_crc(const void *data, size_t n);
