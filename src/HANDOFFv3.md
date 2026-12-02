# Handoff: XIAO C6 Zigbee repeater: link RSSI sensor + antenna switch

## Goal
Measure whether the parabolic reflector behind the **Seeed Studio XIAO ESP32-C6 Zigbee Repeater** improves the link to the mailbox **DoorSensor**, and add an HA switch to choose the **onboard ceramic** or **external U.FL** antenna.

## Status (2026-12-02)
- **Working:** endpoint 10 Analog Input reports the DoorSensor's RSSI as heard by the repeater (read −84 dBm). The ZHA quirk exposes it as **"Mailbox link RSSI"**.
- **Dropped:** LQI on endpoint 11 always reads 0. The C6 stack doesn't fill LQI for its sleepy child, so this build removes endpoint 11.
- **Known issue:** ZHA showed two bogus "Temperature" entities (32 °F = LQI 0, −119.2 °F = RSSI −84 read as °C). That happens because the Analog Input application_type defaults to 0 (= temperature °C). The updated quirk suppresses ZHA's default entities on endpoints 10/11.
- **To build now:** antenna switch on endpoint 12, plus the endpoint 11 removal.

## Network facts (ZHA, Home Assistant)
- Coordinator: dresden elektronik ConBee II (Basement)
- Routers: **XIAO C6 Zigbee RepeaterV2** (IEEE a0:f2:62:ff:fe:78:2b:80), Beacon light, Vindstyrka
- End device: **DoorSensor**, Third Reality 3RDS17BZ, sleepy. IEEE as HA shows it: `B4:0E:06:0F:FF:E2:AB:AC`. Currently a child of the XIAO.
- Basic cluster strings (quirk matches on these): manufacturer `Seeed Studio`, model `XIAO C6 Zigbee Repeater`. **Don't change them.**

## Firmware project
PlatformIO, Arduino on pioarduino (core 3.3.11), router mode:

```ini
[env:seeed_xiao_esp32c6]
platform = https://github.com/pioarduino/platform-espressif32.git#dd01e49e4695933bc29c1bf6be9a19a6572527a6
board = seeed_xiao_esp32c6
framework = arduino
monitor_speed = 115200
board_build.partitions = zigbee_zczr.csv
build_flags =
    -D ZIGBEE_MODE_ZCZR
    -lesp_zb_api.zczr
    -lzboss_stack.zczr
    -lzboss_port.native
```

## Files in `src/`
- **`neighbor_dump.h`**: neighbor-table walk and serial dump. Marks the DoorSensor with `>>`. Defines `isDoorSensor()`; the stack stores IEEE little-endian.
- **`link_sensors.h`** (updated): one `ZigbeeAnalog` on **endpoint 10** reporting the DoorSensor RSSI every 15 s. If the DoorSensor isn't in the neighbor table, it reports **−127 dBm** ("no link") so the HA value never freezes on a stale reading. Endpoint 11 removed. If a local version already has the fallback, keep that behavior (RSSI only).
- **`antenna_switch.h`** (new): `ZigbeePowerOutlet` on **endpoint 12**. ON = external U.FL (GPIO14 HIGH), OFF = onboard ceramic (GPIO14 LOW). GPIO3 (`WIFI_ENABLE`) is held LOW to power the RF switch. The state is saved in NVS (`Preferences`, namespace `antenna`) and restored before the radio starts. Default is onboard.

## Integration
1. `#include "antenna_switch.h"` and `#include "link_sensors.h"` in the main sketch.
2. In `setup()`:
   - `antennaSetup();` **first thing** (before Serial or Zigbee start).
   - `linkSensorsSetup();` with the other `Zigbee.addEndpoint(...)` calls, **before** `Zigbee.begin(...)`.
   - After `Zigbee.connected()`: `linkSensorsConfigure();` and `antennaSyncState();`.
3. In `loop()`:
   ```cpp
   static uint32_t lastLink = 0;
   if (Zigbee.connected() && millis() - lastLink > 15000) {
     lastLink = millis();
     linkSensorsUpdate();
   }
   ```
4. Remove any other code that drives GPIO3/GPIO14.

## Home Assistant side
- Quirk file: `/config/custom_zha_quirks/xiao_c6_repeater.py` (already installed; replace it with the updated version that adds `prevent_default_entity_creation`). `configuration.yaml` already has `zha: custom_quirks_path: /config/custom_zha_quirks/`.
- After flashing: **remove and re-pair** the repeater (endpoint 12 is new and endpoint 11 is gone; ZHA only reads endpoints at join). Then restart HA if the quirk changed, and press **Reconfigure**.
- Rename ZHA's new switch entity to "External antenna".
- **Re-pairing the repeater drops the DoorSensor** (it happened last time). Afterwards, check the ZHA map or "Mailbox link RSSI": −127 means the sensor isn't a child of the XIAO. To put it back, use **Add devices via this device** on the XIAO's device page and re-pair the DoorSensor next to it.

## Unverified (written without compiling)
- `ZigbeePowerOutlet` in core 3.3.11: `onPowerOutletChange(void(*)(bool))`, `setState(bool)`, `setManufacturerAndModel()`. If the class or methods differ, use whatever On/Off **server** endpoint class the library provides (a plug-in unit device type is preferred, so ZHA makes a switch rather than a light).
- `WIFI_ENABLE` / `WIFI_ANT_CONFIG` names in the board variant (fallback `#define`s are included).
- `esp_zb_nwk_get_next_neighbor` / `esp_zb_nwk_neighbor_info_t` fields: compiled and working in the previous build, so these are fine.
- Quirk: `QuirkBuilder.prevent_default_entity_creation(endpoint_id=..., cluster_id=...)` needs a recent zigpy. If HA logs an error loading the quirk, remove those two lines and disable the bogus Temperature entities in the HA UI instead.

## Test procedure
- Use the **Mailbox link RSSI** history graph. Updates arrive about 15–25 s after the DoorSensor transmits; open and close the door to force a transmission.
- Compare: onboard antenna vs external (flip the switch); dish facing the mailbox vs rotated 180°. Expect roughly 6–10+ dB front-to-back from a working reflector.
- Find the focus by sliding the feed: f = D² / (16 × depth).
