#include "my_wifi.h"
#include "esp_wifi.h"
#include "esp_log.h"

#define TAG "BEACON_SPAM > MY_WIFI"

void wifi_init()
{
    ESP_LOGI(TAG, "Initializing Wi-Fi...");
    // Initialize Network Interface and Event Loop
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Start Wi-Fi in default settings
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Enable promiscuous mode to send raw packets
    ESP_ERROR_CHECK(esp_wifi_set_promiscuous(true));
    ESP_ERROR_CHECK(esp_wifi_set_channel(1, WIFI_SECOND_CHAN_NONE));

    ESP_LOGI(TAG, "Wi-Fi initialized successfully");
}

void wifi_send_beacon_packet(const char *ssid, uint8_t last_mac_byte)
{
    int ssid_len = strlen(ssid);
    if (ssid_len > 32)
    {
        ssid_len = 32; // SSID max length is 32 bytes
    }

    // Sequence number changes
    static uint16_t seq_num = 0;
    uint16_t sc = seq_num << 4;
    seq_num++;
    if (seq_num > 0xFFF)
        seq_num = 0;

    uint8_t packet[256] = {
        0x80, 0x00,                                     // Frame Control: This is a beacon
        0x00, 0x00,                                     // Duration
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,             // Destination: Broadcast
        0x34, 0xAF, 0x2C, 0x00, 0x00, last_mac_byte,    // MAC Address
        0x34, 0xAF, 0x2C, 0x00, 0x00, last_mac_byte,    // BSSID
        sc & 0xFF, (sc >> 8) & 0xFF,                    // Sequence Control
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // Timestamp
        0x64, 0x00,                                     // Beacon Interval
        0x11, 0x04,                                     // Capability Info
        0x00, ssid_len                                  // SSID parameter set
    };

    // Add SSID to the packet
    memcpy(&packet[38], ssid, ssid_len);
    int packet_len = 38 + ssid_len; // 36 bytes header + 2 bytes for SSID length + SSID length

    // Supported rates (1, 2, 5.5, 11 Mbps) to fake the beacon as a real AP
    uint8_t rate_tag[] = {0x01, 0x04, 0x82, 0x84, 0x8b, 0x96}; // 1, 2, 5.5, 11 Mbps
    memcpy(&packet[packet_len], rate_tag, sizeof(rate_tag));
    packet_len += sizeof(rate_tag);

    // Extended Supported Rates (6, 9, 12, 18, 24, 36, 48, 54 Mbps)
    uint8_t ext_rate_tag[] = {0x32, 0x08, 0x0c, 0x12, 0x18, 0x24, 0x30, 0x48, 0x60, 0x6c};
    memcpy(&packet[packet_len], ext_rate_tag, sizeof(ext_rate_tag));
    packet_len += sizeof(ext_rate_tag);

    // DS Parameter Set (Channel 1)
    uint8_t ds_tag[] = {0x03, 0x01, 0x01}; // DS Parameter Set: Channel 1
    memcpy(&packet[packet_len], ds_tag, sizeof(ds_tag));
    packet_len += sizeof(ds_tag);

    // ERP Information
    uint8_t erp_tag[] = {0x2a, 0x01, 0x00};
    memcpy(&packet[packet_len], erp_tag, sizeof(erp_tag));
    packet_len += sizeof(erp_tag);

    // RSN Information (WPA2)
    uint8_t rsn_tag[] = {
        0x30, 0x14,             // RSN Information
        0x01, 0x00,             // Version 1
        0x00, 0x0F, 0xAC, 0x04, // Group Cipher Suite: AES (CCMP)
        0x01, 0x00,             // Pairwise Cipher Suite Count
        0x00, 0x0f, 0xAC, 0x04, // Pairwise Cipher Suite List: AES (CCMP)
        0x01, 0x00,             // Auth Key Management Suite Count: 1
        0x00, 0x0f, 0xAC, 0x02, // Auth Key Management: PSK
        0x00, 0x00              // RSN Capabilities
    };
    memcpy(&packet[packet_len], rsn_tag, sizeof(rsn_tag));
    packet_len += sizeof(rsn_tag);

    // --- HT Capabilities (Tag 45) ---
    uint8_t ht_capabilities[] = {
        0x2d, 0x1a,                                                                                     // Tag 45, Length 26
        0xef, 0x01,                                                                                     // HT Capabilities Info (40MHz対応、ショートGIなど)
        0x1b,                                                                                           // A-MPDU Parameters
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, // MCS Set (全速度対応を偽装)
        0x00, 0x00,                                                                                     // HT Extended Capabilities
        0x00, 0x00, 0x00, 0x00,                                                                         // Transmit Beamforming Capabilities
        0x00                                                                                            // ASSEL Capabilities
    };
    memcpy(&packet[packet_len], ht_capabilities, sizeof(ht_capabilities));
    packet_len += sizeof(ht_capabilities);

    // --- HT Information (Tag 61) ---
    uint8_t ht_information[] = {
        0x3d, 0x16,       // Tag 61, Length 22
        0x01,             // Primary Channel (1)
        0x00, 0x00, 0x00, // HT Information Subset 1, 2, 3
        0x00, 0x00,       // Basic HT-MCS Set
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
    memcpy(&packet[packet_len], ht_information, sizeof(ht_information));
    packet_len += sizeof(ht_information);

    esp_err_t err = esp_wifi_80211_tx(WIFI_IF_STA, packet, packet_len, false);
    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Failed to send beacon packet: %d", err);
    }
}
