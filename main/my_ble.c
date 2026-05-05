#include "my_ble.h"
#include <stdint.h>
#include "esp_bt.h"
#include "esp_log.h"
#include "nimble/ble.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

#define TAG "BEACON_SPAM > MY_BLE"

static char g_ble_ssid[33] = {"InitialFakeAP"};

static int gatt_svr_write_ssid(
    uint16_t conn_handle,
    uint16_t attr_handle,
    struct ble_gatt_access_ctxt *ctxt,
    void *arg)
{
    size_t len = OS_MBUF_PKTLEN(ctxt->om);
    if (len > 32)
    {
        ESP_LOGW(TAG, "Received SSID is too long (%d bytes), ignoring", len);
        return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
    }

    os_mbuf_copydata(ctxt->om, 0, len, g_ble_ssid);
    g_ble_ssid[len] = '\0'; // Ensure null termination
    ESP_LOGI(TAG, "Received new SSID via BLE: '%s'", g_ble_ssid);
    return 0;
}

static const struct ble_gatt_svc_def gatt_svcs[] = {
    {.type = BLE_GATT_SVC_TYPE_PRIMARY,
     .uuid = BLE_UUID128_DECLARE(0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0, 0x12, 0x34, 0x56, 0x78, 0x9a, 0xbc, 0xde, 0xf0),
     .characteristics = (struct ble_gatt_chr_def[]){
         {
             .uuid = BLE_UUID128_DECLARE(0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0x01),
             .access_cb = gatt_svr_write_ssid,
             .flags = BLE_GATT_CHR_F_WRITE,
         },
         {0} // End of characteristics
     }},
    {0} // End of services
};

void ble_advertise()
{
    // Enable Connectable and Discoverable mode
    struct ble_gap_adv_params adv_params = {0};
    adv_params.conn_mode = BLE_GAP_CONN_MODE_UND;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;

    struct ble_hs_adv_fields adv_fields = {0};
    const char *name = "ESP32_Config";
    adv_fields.name = (uint8_t *)name;
    adv_fields.name_len = strlen(name);
    adv_fields.name_is_complete = 1;
    ble_gap_adv_set_fields(&adv_fields);
    ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, BLE_HS_FOREVER, &adv_params, NULL, NULL);
}

void ble_host_task(void *params)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

void ble_config_start()
{
    ESP_LOGI(TAG, "Starting BLE configuration mode...");
    nimble_port_init();
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_gatts_count_cfg(gatt_svcs);
    ble_gatts_add_svcs(gatt_svcs);
    nimble_port_freertos_init(ble_host_task);
    ble_advertise();
    ESP_LOGI(TAG, "BLE configuration mode started, advertising as 'ESP32_Config'");
}

void ble_config_stop()
{
    ESP_LOGI(TAG, "Stopping BLE configuration mode...");
    nimble_port_stop();

    esp_bt_controller_disable();
    esp_bt_controller_deinit();
    ESP_LOGI(TAG, "BLE configuration mode stopped");
}

const char *ble_get_ssid()
{
    return g_ble_ssid;
}