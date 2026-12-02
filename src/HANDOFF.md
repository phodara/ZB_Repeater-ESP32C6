# Handoff: DoorSensor link RSSI/LQI reporting on the XIAO C6 Zigbee repeater

## Goal
Measure whether the parabolic reflector behind the **Seeed Studio XIAO ESP32-C6 Zigbee Repeater** actually improves the link to the mailbox **DoorSensor**. A full parabolic dish showed no RSSI change compared with the earlier parabolic-cylinder reflector. We need a trustworthy number for the **sensor → repeater** hop, visible in Home Assistant without a laptop attached.

## Network facts (ZHA, Home Assistant)
- Coordinator: dresden elektronik ConBee II (Basement)
- Routers: XIAO C6 repeater (Living Room), Beacon light (Living Room), Vindstyrka (Basement)
- End device: **DoorSensor**, Third Reality 3RDS17BZ, battery/sleepy
  - IEEE (as HA displays it): `B4:0E:06:0F:FF:E2:AB:AC`
  - ZHA map shows it joined to the XIAO repeater
- The XIAO has no direct link to the ConBee; it routes via Beacon light / Vindstyrka.

## Why the existing numbers are useless for this test
- The RSSI/LQI on the DoorSensor's HA device page (−81 dBm / LQI 255) is measured by the ConBee on the **last hop** (likely Vindstyrka or Beacon light → ConBee), not the sensor → repeater hop. The reflector can't move it.
- The ZHA map's link labels come from Mgmt_Lqi neighbor tables, which carry **LQI only** (no RSSI). Every router-to-router line shows LQI; the **DoorSensor → XIAO line shows none**, probably because the C6 stack reports LQI 0/unknown for its sleepy child.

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

## New files (in `src/`)
- **`neighbor_dump.h`**: walks the neighbor table with `esp_zb_nwk_get_next_neighbor()` (under `esp_zb_lock_acquire/release`) and prints short addr, IEEE, type, relationship, LQI, RSSI and age to serial. Marks the DoorSensor with `>>`. The IEEE comparison accounts for the stack storing addresses little-endian.
- **`link_sensors.h`**: two `ZigbeeAnalog` endpoints (**10 = RSSI**, **11 = LQI**) with Analog Input clusters. Each update looks up the DoorSensor in the neighbor table and reports both values. It also calls `dumpNeighbors()` when serial is connected.

## Integration (still to do)
1. `#include "link_sensors.h"` in the main sketch.
2. `linkSensorsSetup();` **before** `Zigbee.begin(...)`, alongside the existing `Zigbee.addEndpoint(...)` for the range extender.
3. `linkSensorsConfigure();` after `Zigbee.connected()` is true.
4. In `loop()`:
   ```cpp
   static uint32_t lastLink = 0;
   if (Zigbee.connected() && millis() - lastLink > 15000) {
     lastLink = millis();
     linkSensorsUpdate();
   }
   ```
5. Keep the existing manufacturer/model strings unchanged.

## Unverified (written without compiling)
- `esp_zb_nwk_get_next_neighbor`, `esp_zb_nwk_neighbor_info_t` field names (`rssi`, `lqi`, `age`, `relationship`, `device_type`), and `ESP_ZB_NWK_INFO_ITERATOR_INIT`: check against the esp-zigbee-lib headers bundled with this core.
- `ZigbeeAnalog::addAnalogInput()`, `setAnalogInput(float)`, `reportAnalogInput()`, `setAnalogInputReporting(min, max, delta)`: check the signatures in the Arduino Zigbee library for core 3.3.11.
- Whether `if (Serial)` works as a "USB attached" test on the C6's HW CDC.

## Home Assistant steps after flashing
- **Remove and re-pair the XIAO in ZHA.** ZHA only discovers endpoints at join, so Reconfigure won't add the new sensors.
- Rename the two new "Analog input" entities, e.g. "Mailbox link RSSI" and "Mailbox link LQI".

## Test procedure
- Open and close the mailbox door 8–10 times in each configuration: no reflector, dish aimed at the mailbox, and dish rotated 180°. Compare the plateaus in HA history.
- A working reflector should show roughly **6–10+ dB front-to-back** difference.
- Slide the feed along the mount to find the focus: f = D² / (16 × depth).

## Possible outcomes
- **Values change with door events:** done. Use the history graphs.
- **LQI 0 or RSSI stuck:** the stack doesn't track sleepy-child link quality in the neighbor table. Next step is to capture RSSI/LQI per received frame from the DoorSensor's short address (MAC/raw-frame hook in the ESP Zigbee SDK) and publish that instead.
- **DoorSensor not found as a neighbor:** it isn't actually a direct child of the XIAO, despite the map. Re-check the routing.
