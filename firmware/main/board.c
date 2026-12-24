#include "board.h"
#include <math.h>
#include <string.h>
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/i2s_std.h"
#include "driver/spi_master.h"
#include "es7210.h"
#include "es8311.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_io.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

static const char *TAG = "board";
#define WAIT(ms) vTaskDelay(pdMS_TO_TICKS(ms))
#define SOON pdMS_TO_TICKS(50)

/* ---------- I2C：触摸、动作、电源、时钟、声音共用一条总线 ---------- */
#define I2C I2C_NUM_0
bool board_i2c(void)
{
    i2c_config_t c = {.mode = I2C_MODE_MASTER, .sda_io_num = 15, .scl_io_num = 14, .sda_pullup_en = true, .scl_pullup_en = true, .master.clk_speed = 400000};
    return i2c_param_config(I2C, &c) == ESP_OK && i2c_driver_install(I2C, I2C_MODE_MASTER, 0, 0, 0) == ESP_OK;
}
int board_i2c_found(uint8_t addr)
{
    i2c_cmd_handle_t h = i2c_cmd_link_create();
    i2c_master_start(h), i2c_master_write_byte(h, addr << 1, true), i2c_master_stop(h);
    esp_err_t e = i2c_master_cmd_begin(I2C, h, SOON);
    i2c_cmd_link_delete(h);
    return e == ESP_OK;
}
static bool put(uint8_t addr, uint8_t reg, uint8_t v) { return i2c_master_write_to_device(I2C, addr, (uint8_t[]){reg, v}, 2, SOON) == ESP_OK; }
static bool get(uint8_t addr, uint8_t reg, uint8_t *v, size_t n) { return i2c_master_write_read_device(I2C, addr, &reg, 1, v, n, SOON) == ESP_OK; }

/* ---------- 屏幕 CO5300，QSPI ---------- */
#define LCD_RST 1
#define LCD_HZ (40 * 1000 * 1000) /* 官方的速度；稳定后可以试 80 MHz */
#define LCD_GAP 6                 /* 面板的第 0 列在显存第 6 列 */
#define CHUNK (LCD_W * 2 * 20)
static esp_lcd_panel_io_handle_t io;
static uint16_t *chunk[2];
static SemaphoreHandle_t chunk_free;

static bool IRAM_ATTR sent(esp_lcd_panel_io_handle_t h, esp_lcd_panel_io_event_data_t *e, void *ctx)
{
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(chunk_free, &woken);
    return woken == pdTRUE;
}
static esp_err_t cmd(uint8_t c, const void *p, size_t n) { return esp_lcd_panel_io_tx_param(io, 0x02 << 24 | c << 8, p, n); }

bool lcd_init(void)
{
#ifdef EMULATOR
    return false; /* 模拟器没有这块屏，等它会卡住 */
#endif
    chunk_free = xSemaphoreCreateCounting(2, 2);
    for (int i = 0; i < 2; i++)
        if (!(chunk[i] = heap_caps_malloc(CHUNK, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL))) return false;
    spi_bus_config_t bus = {.sclk_io_num = 38, .data0_io_num = 4, .data1_io_num = 5, .data2_io_num = 6, .data3_io_num = 7, .max_transfer_sz = CHUNK};
    if (spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK) return false;
    esp_lcd_panel_io_spi_config_t cfg = {.cs_gpio_num = 12, .dc_gpio_num = -1, .spi_mode = 0, .pclk_hz = LCD_HZ, .trans_queue_depth = 4,
                                         .on_color_trans_done = sent, .lcd_cmd_bits = 32, .lcd_param_bits = 8, .flags.quad_mode = true};
    if (esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &cfg, &io) != ESP_OK) return false;

    gpio_config_t rst = {.pin_bit_mask = 1ULL << LCD_RST, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&rst);
    gpio_set_level(LCD_RST, 1), WAIT(10), gpio_set_level(LCD_RST, 0), WAIT(10), gpio_set_level(LCD_RST, 1), WAIT(150);
    static const struct { uint8_t c, n, p[4]; uint16_t wait; } init[] = {
        {0x36, 1, {0x00}, 0}, {0xFE, 1, {0x20}, 0}, {0x19, 1, {0x10}, 0}, {0x1C, 1, {0xA0}, 0}, {0xFE, 1, {0x00}, 0},
        {0xC4, 1, {0x80}, 0}, {0x3A, 1, {0x55}, 0}, {0x35, 1, {0x00}, 0}, {0x53, 1, {0x20}, 0}, {0x51, 1, {0xFF}, 0}, {0x63, 1, {0xFF}, 0},
        {0x2A, 4, {0x00, 0x06, 0x01, 0xD7}, 0}, {0x2B, 4, {0x00, 0x00, 0x01, 0xD1}, 600}, {0x11, 0, {0}, 600}, {0x29, 0, {0}, 0},
    };
    for (size_t i = 0; i < sizeof init / sizeof *init; i++) {
        if (cmd(init[i].c, init[i].n ? init[i].p : NULL, init[i].n) != ESP_OK) return false;
        if (init[i].wait) WAIT(init[i].wait);
    }
    return true;
}
void lcd_bright(int percent)
{
    uint8_t v = (uint8_t)(percent * 255 / 100);
    cmd(0x51, &v, 1);
}
void lcd_push(const uint16_t *fb, int x0, int y0, int x1, int y1)
{
    x0 &= ~1, y0 &= ~1, x1 = (x1 + 1) & ~1, y1 = (y1 + 1) & ~1; /* 面板要求起点是偶数、长宽也是偶数 */
    int w = x1 - x0, rows = CHUNK / 2 / w, a = x0 + LCD_GAP, b = x1 - 1 + LCD_GAP;
    cmd(0x2A, (uint8_t[]){a >> 8, a, b >> 8, b}, 4);
    cmd(0x2B, (uint8_t[]){y0 >> 8, y0, (y1 - 1) >> 8, y1 - 1}, 4);
    for (int y = y0, k = 0; y < y1; y += rows, k ^= 1) {
        int n = y1 - y < rows ? y1 - y : rows;
        if (xSemaphoreTake(chunk_free, pdMS_TO_TICKS(200)) != pdTRUE) return; /* 丢一帧，好过卡死 */
        uint16_t *d = chunk[k];
        for (int j = 0; j < n; j++)
            for (const uint16_t *s = &fb[(y + j) * LCD_W + x0], *e = s + w; s < e; s++) *d++ = __builtin_bswap16(*s);
        if (esp_lcd_panel_io_tx_color(io, 0x32 << 24 | (y == y0 ? 0x2C : 0x3C) << 8, chunk[k], (size_t)(n * w * 2)) != ESP_OK) xSemaphoreGive(chunk_free);
    }
    for (int i = 0; i < 2; i++) xSemaphoreTake(chunk_free, pdMS_TO_TICKS(200)); /* 等全部送完，下一帧才能改窗口 */
    for (int i = 0; i < 2; i++) xSemaphoreGive(chunk_free);
}

/* ---------- 触摸 CST9217 ---------- */
#define TP 0x5A
#define TP_RST 2
static bool tp_read(uint16_t reg, uint8_t *v, size_t n)
{
    if (i2c_master_write_to_device(I2C, TP, (uint8_t[]){reg >> 8, reg}, 2, SOON) != ESP_OK) return false;
    WAIT(2);
    return i2c_master_read_from_device(I2C, TP, v, n, SOON) == ESP_OK;
}
bool touch_init(void)
{
    gpio_config_t rst = {.pin_bit_mask = 1ULL << TP_RST, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&rst);
    gpio_set_level(TP_RST, 0), WAIT(10), gpio_set_level(TP_RST, 1), WAIT(60);
    if (!board_i2c_found(TP)) return false;
    /* 进命令模式读型号，同官方驱动 */
    uint8_t v[4];
    i2c_master_write_to_device(I2C, TP, (uint8_t[]){0xD1, 0x01}, 2, SOON), WAIT(2);
    i2c_master_write_to_device(I2C, TP, (uint8_t[]){0xD1, 0x01}, 2, SOON), WAIT(10);
    if (tp_read(0xD204, v, 4)) ESP_LOGI(TAG, "touch chip 0x%02X%02X", v[3], v[2]);
    return true;
}
bool touch_read(int *x, int *y)
{
    uint8_t d[10];
    if (!tp_read(0xD000, d, sizeof d) || d[6] != 0xAB || !(d[5] & 0x7F) || (d[0] & 0x0F) != 0x06) return false;
    int px = d[1] << 4 | d[3] >> 4, py = d[2] << 4 | (d[3] & 0x0F);
    if (px >= LCD_W || py >= LCD_W) return false;
    *x = LCD_W - 1 - px, *y = LCD_W - 1 - py; /* 触摸片相对屏幕转了 180 度 */
    return true;
}

/* ---------- 动作传感器 QMI8658 ---------- */
static uint8_t imu;
bool imu_init(void)
{
    uint8_t id = 0;
    for (uint8_t a = 0x6B; a >= 0x6A && !imu; a--)
        if (get(a, 0x00, &id, 1) && id == 0x05) imu = a;
    /* 地址自增；加速度 ±4 g；陀螺仪 ±512 度/秒；都约 117 Hz；打开两者 */
    return imu && put(imu, 0x02, 0x40) && put(imu, 0x03, 0x16) && put(imu, 0x04, 0x56) && put(imu, 0x08, 0x03);
}
bool imu_read(float acc[3], float gyr[3])
{
    uint8_t d[12];
    if (!imu || !get(imu, 0x35, d, sizeof d)) return false;
    for (int i = 0; i < 3; i++) acc[i] = (int16_t)(d[2 * i] | d[2 * i + 1] << 8) / 8192.0f, gyr[i] = (int16_t)(d[6 + 2 * i] | d[7 + 2 * i] << 8) / 64.0f;
    return true;
}

/* ---------- 时钟 PCF85063 ---------- */
#define RTC 0x51
static int bcd(uint8_t v) { return (v >> 4) * 10 + (v & 15); }
static uint8_t tobcd(int v) { return (uint8_t)(v / 10 << 4 | v % 10); }
/* 公历和天数互换，算法见 Howard Hinnant 的 days_from_civil */
static int64_t days(int y, int m, int d)
{
    y -= m <= 2;
    int era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    return era * 146097LL + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}
int64_t clock_read(void)
{
    uint8_t d[7];
    if (!get(RTC, 0x04, d, 7) || d[0] & 0x80) return 0; /* 最高位：停过，时间不可信 */
    int s = bcd(d[0] & 0x7F), mi = bcd(d[1] & 0x7F), h = bcd(d[2] & 0x3F), day = bcd(d[3] & 0x3F), mo = bcd(d[5] & 0x1F), y = 2000 + bcd(d[6]);
    if (y < 2026 || mo < 1 || mo > 12 || day < 1 || day > 31 || h > 23 || mi > 59 || s > 59) return 0;
    return days(y, mo, day) * 86400 + h * 3600 + mi * 60 + s;
}
bool clock_write(int64_t t)
{
    int64_t z = t / 86400 + 719468;
    int era = (int)(z / 146097), doe = (int)(z - era * 146097LL), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365, doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    int d = doy - (153 * mp + 2) / 5 + 1, m = mp < 10 ? mp + 3 : mp - 9, y = yoe + era * 400 + (m <= 2), s = (int)(t % 86400);
    if (y < 2026 || y > 2099) return false;
    uint8_t b[8] = {0x04, tobcd(s % 60), tobcd(s / 60 % 60), tobcd(s / 3600), tobcd(d), (uint8_t)((t / 86400 + 4) % 7), tobcd(m), tobcd(y - 2000)};
    /* 先停表，写完再走，免得写到一半进位；24 小时制 */
    return put(RTC, 0x00, 0x20) && i2c_master_write_to_device(I2C, RTC, b, sizeof b, SOON) == ESP_OK && put(RTC, 0x00, 0x00);
}

/* ---------- 电源 AXP2101：只读状态并打开电量计，不改充电和供电的设置 ---------- */
#define PMU 0x34
bool power_init(void)
{
    uint8_t g, adc;
    return get(PMU, 0x18, &g, 1) && get(PMU, 0x30, &adc, 1) && put(PMU, 0x18, g | 0x08) && put(PMU, 0x30, adc | 0x01);
}
bool power_read(power_t *p)
{
    uint8_t s[2], pct, v[2];
    if (!get(PMU, 0x00, s, 2) || !get(PMU, 0xA4, &pct, 1) || !get(PMU, 0x34, v, 2)) return false;
    p->usb = s[0] & 0x20, p->present = s[0] & 0x08, p->charging = (s[1] >> 5 & 3) == 1;
    p->pct = p->present && pct <= 100 ? pct : -1, p->mv = p->present ? (v[0] & 0x3F) << 8 | v[1] : -1;
    return true;
}

/* ---------- 喇叭 ES8311 和麦克风 ES7210，共用一组 I2S ---------- */
#define RATE 16000
#define AMP 46
static float loudness(const int16_t *s, int n)
{
    double mean = 0, sum = 0;
    for (int i = 0; i < n; i++) mean += s[i];
    mean /= n;
    for (int i = 0; i < n; i++) sum += (s[i] - mean) * (s[i] - mean);
    return (float)sqrt(sum / n);
}
bool sound_test(float *quiet, float *loud)
{
    enum { N = 512 }; /* 每次 512 个采样，32 毫秒 */
    static int16_t out[N * 2], in[N * 2];
    i2s_chan_handle_t tx = NULL, rx = NULL;
    es8311_handle_t spk = NULL;
    es7210_dev_handle_t mic = NULL;
    bool ok = false;
    i2s_chan_config_t cc = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
    cc.auto_clear = true;
    i2s_std_config_t sc = {.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(RATE),
                           .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
                           .gpio_cfg = {.mclk = 16, .bclk = 9, .ws = 45, .dout = 8, .din = 10}};
    gpio_config_t amp = {.pin_bit_mask = 1ULL << AMP, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&amp), gpio_set_level(AMP, 0);
    if (i2s_new_channel(&cc, &tx, &rx) != ESP_OK) return false;
    if (i2s_channel_init_std_mode(tx, &sc) != ESP_OK || i2s_channel_init_std_mode(rx, &sc) != ESP_OK ||
        i2s_channel_enable(tx) != ESP_OK || i2s_channel_enable(rx) != ESP_OK) goto end;

    es8311_clock_config_t clk = {.mclk_from_mclk_pin = true, .mclk_frequency = RATE * 256, .sample_frequency = RATE};
    if (!(spk = es8311_create(I2C, ES8311_ADDRESS_0)) || es8311_init(spk, &clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK) goto end;
    es8311_voice_volume_set(spk, 70, NULL);
    es7210_i2c_config_t mi = {.i2c_port = I2C, .i2c_addr = ES7210_ADDRRES_00};
    es7210_codec_config_t mc = {.sample_rate_hz = RATE, .mclk_ratio = 256, .i2s_format = ES7210_I2S_FMT_I2S, .bit_width = ES7210_I2S_BITS_16B,
                                .mic_bias = ES7210_MIC_BIAS_2V87, .mic_gain = ES7210_MIC_GAIN_30DB};
    if (es7210_new_codec(&mi, &mic) != ESP_OK || es7210_config_codec(mic, &mc) != ESP_OK) goto end;

    gpio_set_level(AMP, 1);
    float q = 0, l = 0;
    int nq = 0, nl = 0;
    for (int k = 0; k < 40; k++) { /* 前 20 段安静，后 20 段放 1 kHz；开头几段在稳定，不算 */
        for (int i = 0; i < N; i++) {
            float t = (float)((k - 20) * N + i) / (20 * N), v = k < 20 ? 0 : 6000 * sinf(6.2831853f * 1000 * i / RATE) * sinf(3.1415927f * t);
            out[2 * i] = out[2 * i + 1] = (int16_t)v;
        }
        size_t got = 0;
        if (i2s_channel_write(tx, out, sizeof out, &got, 200) != ESP_OK || i2s_channel_read(rx, in, sizeof in, &got, 200) != ESP_OK) goto end;
        float a = loudness(in, N * 2);
        if (k >= 10 && k < 20) q += a, nq++;
        if (k >= 28 && k < 38) l += a, nl++;
    }
    *quiet = q / nq, *loud = l / nl, ok = true;
end:
    gpio_set_level(AMP, 0);
    if (mic) es7210_del_codec(mic);
    if (spk) es8311_delete(spk);
    i2s_channel_disable(tx), i2s_channel_disable(rx); /* 没开过的话只会返回错误 */
    i2s_del_channel(tx), i2s_del_channel(rx);
    return ok;
}
