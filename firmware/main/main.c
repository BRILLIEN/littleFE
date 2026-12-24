/* 开机自检，然后养一只猫：core/ 决定它的行为，face/ 画脸，ble.c 和手机联动。
   BOOT 键：有手机想连时是允许，当逗猫棒时是对准，平时依次换表情（检查屏幕用）。 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "aim.h"
#include "ble.h"
#include "board.h"
#include "pet.h"
#include "driver/gpio.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_psram.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs.h"
#include "nvs_flash.h"

#define KEY GPIO_NUM_0 /* BOOT 键 */
#define DIM_AFTER 60   /* 秒没人理就调暗，省电也保护屏幕 */

static bool has_lcd, has_touch, has_imu, has_power, has_ble, has_nvs;
static pet_t pet;
static aim_t aim;
static volatile struct { bool down; int x, y; } finger;
static cat_t cat;
static uint16_t *bg, *fb; /* 毛色底图和画面，放 PSRAM */

static float now_s(void) { return (float)(esp_timer_get_time() / 1000) / 1000.0f; }

/* 自检结果留着反复打印：开机那一刻电脑往往还没连上 */
static char results[1200];
static void report(const char *name, bool ok, const char *more)
{
    size_t n = strlen(results);
    snprintf(results + n, sizeof results - n, "  [%s] %-8s %s\n", ok ? " OK " : "FAIL", name, more);
}
static void show_results(void) { printf("\n===== littleFE self test =====\n%s==============================\n\n", results); }

static void self_test(void)
{
    char s[120];
    uint32_t flash = 0;
    esp_flash_get_size(NULL, &flash);
    bool ps = esp_psram_is_initialized();
    size_t psz = ps ? esp_psram_get_size() : 0;
    snprintf(s, sizeof s, "%u MB (expect 32)", (unsigned)(flash >> 20)), report("flash", flash >> 20 == 32, s);
    snprintf(s, sizeof s, "%u MB (expect 8)", (unsigned)(psz >> 20)), report("psram", psz >> 20 == 8, s);
    report("screen", has_lcd, "commands sent; check the picture by eye");
    report("touch", has_touch, "CST9217 at 0x5A");

    float a[3] = {0}, g[3] = {0};
    vTaskDelay(pdMS_TO_TICKS(100));
    bool ok = has_imu && imu_read(a, g);
    float len = sqrtf(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
    snprintf(s, sizeof s, "QMI8658, gravity %.2f g (expect about 1, keep it still)", len), report("motion", ok && len > 0.8f && len < 1.2f, s);

    power_t p = {.pct = -1, .mv = -1};
    ok = has_power && power_read(&p);
    snprintf(s, sizeof s, "AXP2101, battery %s, %d %%, %d mV, usb %s, %s", p.present ? "found" : "MISSING", p.pct, p.mv, p.usb ? "yes" : "no", p.charging ? "charging" : "not charging");
    report("power", ok && p.present, s);
    report("clock", board_i2c_found(0x51), "PCF85063 at 0x51");

    float q = 0, l = 0;
    ok = sound_test(&q, &l);
    snprintf(s, sizeof s, "mic level %.0f quiet, %.0f during the beep (expect at least 3x)", q, l), report("sound", ok && l > q * 3 && l > 50, s);
    report("storage", has_nvs, has_nvs ? "settings area opened" : "cannot save the cat");
    report("bluetooth", has_ble, "advertising as littleFE; check with the phone page");
    show_results();
}

/* ---------- 存盘 ---------- */
static void store(void)
{
    static pet_save_t s;
    nvs_handle_t h;
    if (!has_nvs || pet.where == PET_EMPTY || nvs_open("cat", NVS_READWRITE, &h) != ESP_OK) return;
    pet_store(&pet, &s);
    if (nvs_set_blob(h, "save", &s, sizeof s) != ESP_OK || nvs_commit(h) != ESP_OK) printf("saving failed\n");
    nvs_close(h);
}
static void load(void)
{
    static pet_save_t s;
    size_t n = sizeof s;
    nvs_handle_t h;
    if (!has_nvs || nvs_open("cat", NVS_READONLY, &h) != ESP_OK) return;
    if (nvs_get_blob(h, "save", &s, &n) == ESP_OK) printf("saved cat: %s\n", n == sizeof s && pet_load(&pet, &s) ? "loaded" : "not usable, a new one will be adopted");
    nvs_close(h);
}

/* 传感器的方向换成屏幕的方向：x 向右，y 向顶边，z 朝屏幕外。
   芯片怎么贴的还没在真板子上核对过，不对就改这里。 */
static void to_screen(float v[3]) { (void)v; }

static void touch_task(void *arg)
{
    for (int miss = 0;;) {
        int x, y;
        if (touch_read(&x, &y)) finger.x = x, finger.y = y, finger.down = true, miss = 0;
        else if (++miss >= 3) finger.down = false; /* 偶尔读空一次不算抬手 */
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* 手指和摇晃带来的反应；返回现在该有的表情 */
static int react(float t, float dt)
{
    static int mood = CAT_NEUTRAL, manual = -1, pokes;
    static float until, down_at, travel, last_poke, shaken;
    static int lx, ly;
    static bool was, key_was;

    bool key = !gpio_get_level(KEY);
    if (key && !key_was && pet.asking) pet_confirm(&pet), printf("phone allowed\n");
    else if (key && !key_was && pet.wand) pet.center = true;
    else if (key && !key_was) manual = (manual + 2) % (CAT_MOODS + 1) - 1, printf("mood: %s\n", manual < 0 ? "auto" : cat_mood_name(manual));
    key_was = key;

    bool down = finger.down;
    int x = finger.x, y = finger.y;
    if (down) {
        if (!was) down_at = t, travel = 0, printf("touch %d,%d\n", x, y);
        else travel += hypotf((float)(x - lx), (float)(y - ly));
        lx = x, ly = y;
        cat_look_at(&cat, (float)x / (LCD_W / 2) - 1, (float)y / (LCD_W / 2) - 1, 1.2f);
        if (travel > 80) mood = CAT_LOVE, until = t + 1.5f;
        if (travel > 250) travel = 81, pet_touch(&pet, ACT_STROKE);
    } else if (was && travel < 25 && t - down_at < 0.4f) {
        pokes = t - last_poke < 3 ? pokes + 1 : 1, last_poke = t;
        pet_touch(&pet, ACT_POKE);
        mood = pokes >= 4 ? CAT_ANGRY : CAT_OUCH, until = t + (pokes >= 4 ? 3 : 1);
    }
    was = down;

    float a[3], g[3];
    if (has_imu && imu_read(a, g)) {
        to_screen(a), to_screen(g);
        if (pet.center) aim_center(&aim), pet.center = false;
        aim_update(&aim, a, g, dt);
        static float sent;
        if (pet.wand && t - sent > 0.03f) sent = t, pet_aim(&pet, aim.x, aim.y);
        float spin = sqrtf(g[0] * g[0] + g[1] * g[1] + g[2] * g[2]);
        shaken = pet.wand ? 0 : spin > 250 ? shaken + dt : fmaxf(0, shaken - dt * 2);
        if (shaken > 0.5f) pet_shake(&pet), mood = CAT_DIZZY, until = t + 3, shaken = 0;
    }
    if (t > until) mood = CAT_NEUTRAL;
    /* 没有特别的反应时听它自己的；刚摸过、戳过由它的脑子决定怎么回应 */
    return manual >= 0 ? manual : pet.where == PET_EMPTY || (t < until && mood == CAT_DIZZY) ? mood : -1;
}

void app_main(void)
{
    gpio_config_t key = {.pin_bit_mask = 1ULL << KEY, .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&key);
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) nvs_flash_erase(), e = nvs_flash_init();
    has_nvs = e == ESP_OK;
    if (!board_i2c()) printf("I2C bus did not start\n");
    has_lcd = lcd_init();
    has_touch = touch_init(), has_imu = imu_init(), has_power = power_init();

    const cat_look_t *l = &cat_presets[0].look;
    pet_init(&pet, (const uint32_t[PET_LOOK]){l->fur, l->cap, l->belly, l->nose, l->line, l->whisker, l->blush, l->iris, l->pattern, l->eye_size, l->pupil, l->whiskers, l->wear}, ble_send, NULL);
    load(), pet.look_new = true, aim_init(&aim);
    pet.ms = esp_timer_get_time() / 1000;
    int64_t clock = clock_read();
    if (clock) pet_set_time(&pet, clock);
#ifdef EMULATOR
    if (!clock) pet_set_time(&pet, 1798106400); /* 模拟器没有时钟芯片和蓝牙 */
#else
    has_ble = ble_start();
#endif

    bg = heap_caps_malloc(CAT_S * CAT_S * 2, MALLOC_CAP_SPIRAM), fb = heap_caps_malloc(CAT_S * CAT_S * 2, MALLOC_CAP_SPIRAM);
    if (bg && fb) {
        cat_init(&cat, bg, &cat_presets[0].look, esp_random());
        cat_rect_t r[CAT_RECTS];
        int n = cat_render(&cat, fb, r);
        if (has_lcd) for (int i = 0; i < n; i++) lcd_push(fb, r[i].x0, r[i].y0, r[i].x1, r[i].y1);
    }
    self_test(); /* 猫脸先出来，再放提示音 */
    if (!bg || !fb) {
        printf("no memory for the picture: PSRAM is not working\n");
        return;
    }
    if (has_touch) xTaskCreatePinnedToCore(touch_task, "touch", 4096, NULL, 5, NULL, 0);

    float last = now_s(), busy = last, told = last;
    int frames = 0, shown = -1, lines = 0;
    float worst = 0;
    bool dim = false;
    int scene = 0;
    float saved = last;
    for (;;) {
        float t = now_s(), dt = t - last;
        last = t;
        static ble_event_t ev;
        while (ble_poll(&ev)) {
            ble_event_t *x = &ev;
            if (x->kind == BLE_UP) pet_link_up(&pet, x->d[0]);
            else if (x->kind == BLE_MTU) pet.frame_max = x->d[0];
            else if (x->kind == BLE_DOWN) pet_link_down(&pet);
            else pet_rx(&pet, x->d, x->len);
        }
        pet_tick(&pet, esp_timer_get_time() / 1000);
        if (pet.where == PET_EMPTY && pet_now(&pet)) pet_born(&pet, esp_random()), printf("a cat was adopted\n");
        if (pet.time_new) pet.time_new = false, clock_write(pet_now(&pet));
        if (pet.store_now || (pet.changed && t - saved > 300)) pet.store_now = pet.changed = false, saved = t, store();
        pet_show(&pet, &cat);
        int mood = react(t, dt), now_scene = pet.where | pet.asking << 2 | pet.wand << 3;
        if (mood >= 0) cat_set_mood(&cat, mood);
        if (mood != shown || now_scene != scene) shown = mood, scene = now_scene, busy = t;
        if (finger.down) busy = t;
        if (dim != (t - busy > DIM_AFTER)) dim = !dim, lcd_bright(dim ? 15 : 100);
        cat_tick(&cat, dt);
        cat_rect_t r[CAT_RECTS];
        int n = cat_render(&cat, fb, r);
        if (has_lcd) for (int i = 0; i < n; i++) lcd_push(fb, r[i].x0, r[i].y0, r[i].x1, r[i].y1);
        frames++, worst = fmaxf(worst, now_s() - t);
        if (t - told >= 5) {
            float a[3] = {0}, g[3] = {0};
            power_t p = {.pct = -1, .mv = -1};
            if (has_imu) imu_read(a, g);
            if (has_power) power_read(&p);
            pet.battery = p.pct, pet.charging = p.charging;
            printf("cat %s, phone %s, %u steps | free memory %u KB\n", pet.where == PET_HOME ? "home" : pet.where == PET_LENT ? "on the phone" : "none yet: connect a phone to set the clock", pet.trusted ? "connected" : pet.linked ? "waiting" : "no", (unsigned)ck_day_steps(&pet.c, pet.c.today), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024));
            printf("fps %.0f, slowest frame %.0f ms | accel %+.2f %+.2f %+.2f | battery %d %% %d mV%s | stack left %u\n", frames / (t - told), worst * 1000, a[0], a[1], a[2], p.pct, p.mv, p.charging ? " charging" : "", (unsigned)uxTaskGetStackHighWaterMark(NULL));
            if (++lines % 4 == 0) show_results(); /* 每 20 秒 */
            told = t, frames = 0, worst = 0;
        }
        /* 最快约 60 帧，至少让出 1 毫秒给别的任务 */
        int spare = 16 - (int)((now_s() - t) * 1000);
        vTaskDelay(pdMS_TO_TICKS(spare > 1 ? spare : 1));
    }
}
