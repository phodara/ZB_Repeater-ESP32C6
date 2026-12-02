#include <Arduino.h>
#include <Zigbee.h>

#include "antenna_switch.h"
#include "link_sensors.h"

namespace {
constexpr uint8_t kRouterEndpoint = 1;
constexpr uint32_t kResetHoldMs = 3000;
constexpr uint32_t kJoinBlinkMs = 500;
constexpr uint32_t kErrorBlinkMs = 125;
constexpr uint32_t kCoordinatorCheckDelayMs = 3000;
constexpr uint32_t kLinkUpdateMs = 15000;
constexpr uint16_t kCoordinatorAddress = 0x0000;

ZigbeeRangeExtender repeater(kRouterEndpoint);
bool routerStarted = false;
bool wasConnected = false;
bool coordinatorChecked = false;
bool joinSetupDone = false;
uint32_t connectedAt = 0;
uint32_t lastLinkUpdate = 0;

void setStatusLed(bool on) {
  digitalWrite(LED_BUILTIN, on ? LOW : HIGH);
}

void printIeeeAddress(const uint8_t *address) {
  Serial.printf("%02X:%02X:%02X:%02X:%02X:%02X:%02X:%02X\n",
                address[7], address[6], address[5], address[4],
                address[3], address[2], address[1], address[0]);
}

void onCoordinatorResponse(esp_zb_zdp_status_t status, esp_zb_zdo_ieee_addr_rsp_t *response, void *) {
  if (status == ESP_ZB_ZDP_STATUS_SUCCESS && response && response->nwk_addr == kCoordinatorAddress) {
    Serial.print("Coordinator replied. IEEE address: ");
    printIeeeAddress(response->ieee_addr);
  } else {
    Serial.printf("Could not verify coordinator communication (ZDO status 0x%02X).\n", status);
  }
}

bool checkCoordinator() {
  if (!esp_zb_lock_acquire(pdMS_TO_TICKS(50))) {
    return false;
  }

  esp_zb_ieee_addr_t address;
  esp_zb_get_long_address(address);
  Serial.print("XIAO IEEE address: ");
  printIeeeAddress(address);
  Serial.printf("Zigbee channel %u, PAN ID 0x%04X, short address 0x%04X. Checking coordinator.\n",
                esp_zb_get_current_channel(), esp_zb_get_pan_id(), esp_zb_get_short_address());

  esp_zb_zdo_ieee_addr_req_param_t request = {};
  request.dst_nwk_addr = kCoordinatorAddress;
  request.addr_of_interest = kCoordinatorAddress;
  esp_zb_zdo_ieee_addr_req(&request, onCoordinatorResponse, nullptr);
  esp_zb_lock_release();
  return true;
}

void checkResetButton(uint32_t now) {
  static bool held = false;
  static uint32_t pressedAt = 0;

  if (digitalRead(BOOT_PIN) == LOW) {
    if (!held) {
      held = true;
      pressedAt = now;
    }
    return;
  }

  // Wait for release so BOOT is not held when the board restarts.
  if (held && now - pressedAt >= kResetHoldMs && esp_zb_lock_acquire(portMAX_DELAY)) {
    Serial.println("Clearing Zigbee pairing and restarting.");
    Zigbee.factoryReset();
    esp_zb_lock_release();
  }
  held = false;
}
}  // namespace

void setup() {
  antennaSetup();  // select the saved antenna before the radio starts
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  setStatusLed(false);
  pinMode(BOOT_PIN, INPUT_PULLUP);

  repeater.setManufacturerAndModel("Seeed Studio", "XIAO C6 Zigbee Repeater");
  repeater.setPowerSource(ZB_POWER_SOURCE_MAINS);
  repeater.setManualBinding(true);

  Serial.println("Starting Zigbee repeater.");
  linkSensorsSetup();
  routerStarted = Zigbee.addEndpoint(&repeater) && Zigbee.begin(ZIGBEE_ROUTER);
  if (!routerStarted) {
    Serial.println("Zigbee startup failed.");
  } else if (!Zigbee.connected()) {
    Serial.println("Waiting to join. Enable pairing on your Zigbee coordinator.");
  }
}

void loop() {
  const uint32_t now = millis();
  if (!routerStarted) {
    setStatusLed((now / kErrorBlinkMs) % 2 == 0);
    delay(20);
    return;
  }

  const bool connected = Zigbee.connected();
  if (connected != wasConnected) {
    Serial.println(connected ? "Zigbee network information is available."
                             : "Zigbee network disconnected.");
    connectedAt = now;
    coordinatorChecked = false;
    wasConnected = connected;
  }

  if (connected && !coordinatorChecked && now - connectedAt >= kCoordinatorCheckDelayMs) {
    coordinatorChecked = checkCoordinator();
  }
  if (connected && !joinSetupDone) {
    linkSensorsConfigure();
    antennaSyncState();  // so HA shows the saved antenna choice
    joinSetupDone = true;
  }
  if (connected && now - lastLinkUpdate >= kLinkUpdateMs) {
    lastLinkUpdate = now;
    linkSensorsUpdate();
  }
  if (Serial.read() == 'n') {
    if (connected) {
      dumpNeighbors();
    } else {
      Serial.println("Waiting for a Zigbee network.");
    }
  }

  setStatusLed(connected || (now / kJoinBlinkMs) % 2 == 0);
  checkResetButton(now);
  delay(20);
}
