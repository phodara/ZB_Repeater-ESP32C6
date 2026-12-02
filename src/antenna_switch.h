#pragma once
// External/onboard antenna selection for the XIAO ESP32-C6, exposed to Home Assistant
// as a Zigbee On/Off endpoint (ZHA shows it as a switch).
//   ON  = external antenna (U.FL)
//   OFF = onboard ceramic antenna
// The choice is stored in flash (NVS) and restored at boot.
//
// Use in your sketch:
//   #include "antenna_switch.h"
//   setup():  antennaSetup();        // FIRST thing in setup(), and before Zigbee.begin(...)
//             ...Zigbee.begin, wait for Zigbee.connected()...
//             antennaSyncState();    // AFTER connected, so HA shows the right state
//
// Remove any other code in the sketch that drives GPIO3 / GPIO14.

#include "Zigbee.h"
#include <Preferences.h>

// Defined by the seeed_xiao_esp32c6 board variant; fallbacks just in case.
#ifndef WIFI_ENABLE
#define WIFI_ENABLE 3        // RF switch power: LOW = enabled
#endif
#ifndef WIFI_ANT_CONFIG
#define WIFI_ANT_CONFIG 14   // LOW = onboard ceramic, HIGH = external U.FL
#endif

#define ANTENNA_SWITCH_ENDPOINT 12
#define ANTENNA_DEFAULT_EXTERNAL false   // board default is the onboard antenna

static ZigbeePowerOutlet zbAntenna(ANTENNA_SWITCH_ENDPOINT);
static Preferences antennaPrefs;

static void antennaWritePin(bool external) {
  digitalWrite(WIFI_ANT_CONFIG, external ? HIGH : LOW);
}

// Called by the Zigbee stack when HA toggles the switch.
static void antennaOnChange(bool external) {
  antennaWritePin(external);
  antennaPrefs.putBool("external", external);
  Serial.printf("[antenna] %s\n", external ? "external U.FL" : "onboard ceramic");
}

inline void antennaSetup() {
  pinMode(WIFI_ENABLE, OUTPUT);
  digitalWrite(WIFI_ENABLE, LOW);          // power the RF switch
  pinMode(WIFI_ANT_CONFIG, OUTPUT);

  antennaPrefs.begin("antenna", false);
  bool external = antennaPrefs.getBool("external", ANTENNA_DEFAULT_EXTERNAL);
  antennaWritePin(external);               // select the antenna before the radio starts

  zbAntenna.setManufacturerAndModel("Seeed Studio", "XIAO C6 Zigbee Repeater");
  zbAntenna.onPowerOutletChange(antennaOnChange);
  Zigbee.addEndpoint(&zbAntenna);
}

inline void antennaSyncState() {
  zbAntenna.setState(antennaPrefs.getBool("external", ANTENNA_DEFAULT_EXTERNAL));
}
