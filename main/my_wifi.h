#ifndef MY_WIFI_H
#define MY_WIFI_H

#include <stdint.h>

void wifi_init();
void wifi_send_beacon_packet(const char *ssid, uint8_t last_mac_byte);

#endif // MY_WIFI_H