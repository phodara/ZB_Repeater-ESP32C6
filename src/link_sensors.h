#pragma once
// Publishes the repeater's view of the DoorSensor link (RSSI, dBm) to Home Assistant
// as a Zigbee Analog Input on endpoint 10. No USB laptop needed.
//
// The LQI endpoint (11) was removed: the C6 stack always reports LQI 0 for its
// sleepy child, so it carried no information.
//
// Use in your sketch:
//   #include "link_sensors.h"
//   setup():  linkSensorsSetup();      // BEFORE Zigbee.begin(...)
//             ...Zigbee.begin, wait for Zigbee.connected()...
//             linkSensorsConfigure();  // AFTER connected
//   loop():   static uint32_t lastLink = 0;
//             if (Zigbee.connected() && millis() - lastLink > 15000) {
//               lastLink = millis();
//               linkSensorsUpdate();
//             }

#include "Zigbee.h"
#include "neighbor_dump.h"   // for DOOR_SENSOR_IEEE_HA / isDoorSensor / dumpNeighbors

#define LINK_RSSI_ENDPOINT 10

static ZigbeeAnalog zbLinkRssi(LINK_RSSI_ENDPOINT);

inline void linkSensorsSetup() {
  zbLinkRssi.setManufacturerAndModel("Seeed Studio", "XIAO C6 Zigbee Repeater");
  zbLinkRssi.addAnalogInput();
  Zigbee.addEndpoint(&zbLinkRssi);
}

inline void linkSensorsConfigure() {
  // min 10 s, max 300 s, report on change of 1 dB
  zbLinkRssi.setAnalogInputReporting(10, 300, 1);
}

// Looks up the DoorSensor in the neighbor table. Returns false if it isn't a neighbor.
inline bool readDoorSensorRssi(int8_t &rssi) {
  esp_zb_nwk_info_iterator_t it = ESP_ZB_NWK_INFO_ITERATOR_INIT;
  esp_zb_nwk_neighbor_info_t n;
  bool found = false;
  esp_zb_lock_acquire(portMAX_DELAY);
  while (esp_zb_nwk_get_next_neighbor(&it, &n) == ESP_OK) {
    if (isDoorSensor(n.ieee_addr)) {
      rssi = n.rssi;
      found = true;
      break;
    }
  }
  esp_zb_lock_release();
  return found;
}

// Reported when the DoorSensor is not in the neighbor table (not a child of this
// repeater any more), so HA shows "no link" instead of freezing on the last value.
#define LINK_RSSI_NO_LINK -127

inline void linkSensorsUpdate(bool alsoSerial = true) {
  int8_t rssi;
  if (!readDoorSensorRssi(rssi)) {
    rssi = LINK_RSSI_NO_LINK;
  }
  zbLinkRssi.setAnalogInput((float)rssi);
  zbLinkRssi.reportAnalogInput();
  if (alsoSerial && Serial) dumpNeighbors();   // still prints if a laptop happens to be attached
}
