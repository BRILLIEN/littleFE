#include "ble.h"
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#define NAME "littleFE"
#define ID(n) BLE_UUID128_INIT(n, 0x00, 0x00, 0x74, 0x61, 0x0c, 0x57, 0x9a, 0x0e, 0x4d, 0x5a, 0x1c, 0x31, 0x65, 0x66, 0x6c)
static const ble_uuid128_t id_service = ID(1), id_rx = ID(2), id_tx = ID(3); /* 和 web/link.js 里的一致 */
static uint16_t tx_handle, conn = BLE_HS_CONN_HANDLE_NONE;
static uint8_t own_addr;
static QueueHandle_t events;

static void post(ble_kind_t kind, const struct os_mbuf *om)
{
    ble_event_t e = {.kind = kind};
    if (kind == BLE_DATA) {
        uint16_t n = 0;
        if (ble_hs_mbuf_to_flat(om, e.d, sizeof e.d, &n)) return; /* 太长的不要 */
        e.len = (uint8_t)n;
    } else if (kind != BLE_DOWN) {
        int room = ble_att_mtu(conn) - 3;
        e.d[0] = room > 244 ? 244 : room < 20 ? 20 : room;
    }
    if (!xQueueSend(events, &e, pdMS_TO_TICKS(200))) ESP_LOGW("ble", "queue full");
}

static int on_access(uint16_t c, uint16_t attr, struct ble_gatt_access_ctxt *x, void *arg)
{
    if (x->op != BLE_GATT_ACCESS_OP_WRITE_CHR) return BLE_ATT_ERR_UNLIKELY;
    post(BLE_DATA, x->om);
    return 0;
}
static const struct ble_gatt_svc_def table[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY, .uuid = &id_service.u, .characteristics = (struct ble_gatt_chr_def[]){
        {.uuid = &id_rx.u, .access_cb = on_access, .flags = BLE_GATT_CHR_F_WRITE},
        {.uuid = &id_tx.u, .access_cb = on_access, .flags = BLE_GATT_CHR_F_NOTIFY, .val_handle = &tx_handle},
        {0}}},
    {0}};

static void advertise(void);
static int on_gap(struct ble_gap_event *e, void *arg)
{
    switch (e->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (e->connect.status) { advertise(); break; }
        conn = e->connect.conn_handle;
        /* 间隔 15 到 30 毫秒：iPhone 允许的最快一档，甩板子才跟得上 */
        ble_gap_update_params(conn, &(struct ble_gap_upd_params){.itvl_min = 12, .itvl_max = 24, .latency = 0, .supervision_timeout = 400});
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        conn = BLE_HS_CONN_HANDLE_NONE;
        post(BLE_DOWN, NULL), advertise();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE:
        if (e->subscribe.attr_handle == tx_handle && e->subscribe.cur_notify && !e->subscribe.prev_notify) post(BLE_UP, NULL);
        break;
    case BLE_GAP_EVENT_MTU: post(BLE_MTU, NULL); break;
    case BLE_GAP_EVENT_ADV_COMPLETE: advertise(); break;
    default: break;
    }
    return 0;
}
static void advertise(void)
{
    struct ble_hs_adv_fields f = {.flags = BLE_HS_ADV_F_DISC_GEN | BLE_HS_ADV_F_BREDR_UNSUP, .uuids128 = &id_service, .num_uuids128 = 1, .uuids128_is_complete = 1};
    struct ble_hs_adv_fields more = {.name = (const uint8_t *)NAME, .name_len = strlen(NAME), .name_is_complete = 1};
    /* 每 0.3 秒左右喊一声，省电 */
    struct ble_gap_adv_params p = {.conn_mode = BLE_GAP_CONN_MODE_UND, .disc_mode = BLE_GAP_DISC_MODE_GEN, .itvl_min = 400, .itvl_max = 520};
    int rc = ble_gap_adv_set_fields(&f);
    if (!rc) rc = ble_gap_adv_rsp_set_fields(&more);
    if (!rc) rc = ble_gap_adv_start(own_addr, NULL, BLE_HS_FOREVER, &p, on_gap, NULL);
    if (rc && rc != BLE_HS_EALREADY) ESP_LOGE("ble", "advertise failed %d", rc);
}
static void on_sync(void)
{
    if (ble_hs_util_ensure_addr(0) || ble_hs_id_infer_auto(0, &own_addr)) ESP_LOGE("ble", "no address");
    else advertise();
}
static void host_task(void *arg) { nimble_port_run(); nimble_port_freertos_deinit(); }

bool ble_start(void)
{
    events = xQueueCreate(16, sizeof(ble_event_t));
    if (!events || nimble_port_init() != ESP_OK) return false;
    ble_hs_cfg.sync_cb = on_sync;
    ble_svc_gap_init(), ble_svc_gatt_init();
    if (ble_gatts_count_cfg(table) || ble_gatts_add_svcs(table) || ble_svc_gap_device_name_set(NAME)) return false;
    ble_att_set_preferred_mtu(247);
    nimble_port_freertos_init(host_task);
    return true;
}
bool ble_poll(ble_event_t *e) { return events && xQueueReceive(events, e, 0); }
void ble_send(void *ctx, const uint8_t *frame, int n)
{
    /* 缓冲满了就稍等；还不行就丢掉这一帧，对方会把整条作废，下一次再来 */
    for (int i = 0; i < 20 && conn != BLE_HS_CONN_HANDLE_NONE; i++) {
        struct os_mbuf *om = ble_hs_mbuf_from_flat(frame, (uint16_t)n);
        if (om && !ble_gatts_notify_custom(conn, tx_handle, om)) return; /* 不管成败，om 都由协议栈收回 */
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
