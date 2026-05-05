#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "my_wifi.h"
#include "ssid_list.h"

#define TAG "BEACON_SPAM"

void app_main(void)
{

    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    wifi_init();

    ESP_LOGI(TAG, "Starting beacon spam...");

    // Send beacon packets in a loop
    uint8_t mac_byte = 0x10;
    while (1)
    {
        for (int i = 0; i < ssid_list_size; i++)
        {
            wifi_send_beacon_packet(ssid_list[i], mac_byte + i);

            vTaskDelay((100 / ssid_list_size) / portTICK_PERIOD_MS); // Spread out the beacon transmissions
        }
    }
}