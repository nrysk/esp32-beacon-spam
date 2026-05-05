#ifndef MY_BLE_H
#define MY_BLE_H

// Start BLE configuration mode (30 seconds)
void ble_config_start();

// Stop BLE configuration mode and free resources
void ble_config_stop();

// Get the SSID received via BLE (returns NULL if no SSID received)
const char* ble_get_ssid();

#endif // MY_BLE_H