#pragma once
// Diagnostic: print the Zigbee router's neighbor table (LQI + RSSI) to USB serial.
// For the XIAO ESP32-C6 range extender (pioarduino / Arduino core 3.3.x, ZBOSS stack).
//
// Use:
//   #include "neighbor_dump.h"
//   ...in loop():
//     static uint32_t lastDump = 0;
//     if (Zigbee.connected() && millis() - lastDump > 15000) {
//       lastDump = millis();
//       dumpNeighbors();
//     }

#include <Arduino.h>
#include "esp_zigbee_core.h"

// DoorSensor IEEE exactly as Home Assistant shows it: B4:0E:06:0F:FF:E2:AB:AC
static const uint8_t DOOR_SENSOR_IEEE_HA[8] = {0xB4, 0x0E, 0x06, 0x0F, 0xFF, 0xE2, 0xAB, 0xAC};

static const char *nbrTypeName(uint8_t t) {
  switch (t) {
    case 0: return "coord";
    case 1: return "router";
    case 2: return "end-dev";
    default: return "?";
  }
}

static const char *nbrRelName(uint8_t r) {
  switch (r) {
    case 0: return "parent";
    case 1: return "child";
    case 2: return "sibling";
    case 3: return "none";
    case 4: return "prev-child";
    case 5: return "unauth-child";
    default: return "?";
  }
}

// The stack stores IEEE addresses little-endian; HA displays them big-endian.
static bool isDoorSensor(const esp_zb_ieee_addr_t ieee) {
  for (int i = 0; i < 8; i++) {
    if (ieee[i] != DOOR_SENSOR_IEEE_HA[7 - i]) return false;
  }
  return true;
}

inline void dumpNeighbors() {
  static const int MAX_NBRS = 32;
  static esp_zb_nwk_neighbor_info_t nbrs[MAX_NBRS];
  int count = 0;

  // Copy the table while holding the stack lock, print after releasing it.
  esp_zb_nwk_info_iterator_t it = ESP_ZB_NWK_INFO_ITERATOR_INIT;
  esp_zb_lock_acquire(portMAX_DELAY);
  while (count < MAX_NBRS && esp_zb_nwk_get_next_neighbor(&it, &nbrs[count]) == ESP_OK) {
    count++;
  }
  esp_zb_lock_release();

  Serial.printf("\n--- neighbor table @ %lus (%d entries) ---\n",
                (unsigned long)(millis() / 1000), count);

  for (int i = 0; i < count; i++) {
    const esp_zb_nwk_neighbor_info_t &n = nbrs[i];
    Serial.printf("%s 0x%04X  %02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X  %-7s %-12s LQI %3u  RSSI %4d dBm  age %u\n",
                  isDoorSensor(n.ieee_addr) ? ">>" : "  ",
                  n.short_addr,
                  n.ieee_addr[7], n.ieee_addr[6], n.ieee_addr[5], n.ieee_addr[4],
                  n.ieee_addr[3], n.ieee_addr[2], n.ieee_addr[1], n.ieee_addr[0],
                  nbrTypeName(n.device_type), nbrRelName(n.relationship),
                  n.lqi, (int)n.rssi, n.age);
  }
}
