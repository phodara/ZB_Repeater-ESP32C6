# XIAO ESP32-C6 repeater vs. Espressif’s example

Our firmware uses the same Espressif Arduino Zigbee router stack as the official `Zigbee_Range_Extender` example. Both extend an existing Zigbee mesh. Our version adds an onboard status LED, remote antenna selection, and diagnostics for the mailbox sensor. Espressif’s example supports more directly attached devices. [Espressif range-extender example](https://github.com/espressif/arduino-esp32/blob/3.3.11/libraries/Zigbee/examples/Zigbee_Range_Extender/Zigbee_Range_Extender.ino)

| Feature | Our repeater firmware | Espressif’s example |
|---|---|---|
| **Mesh routing** | Standard `ZigbeeRangeExtender` router with the default limit of **10 direct children** | Same router with the limit raised to **20 direct children** |
| **Transmit power** | The radio driver defaults to its highest setting, nominally **+20 dBm** in this build | Also leaves transmit power to the driver. With the same driver build, it uses the same default |
| **Onboard LED** | Slow blink while waiting to join, solid once the stack reports joined, fast blink on startup failure | Uses the LED for Zigbee Identify commands and reports join progress over serial |
| **Antenna selection** | Switches between the onboard ceramic antenna and the external U.FL antenna over Zigbee. Saves the choice across reboots | Leaves antenna selection to the board configuration |
| **Diagnostics** | Reports the mailbox sensor’s neighbor-table RSSI over Zigbee, can dump neighbors over USB serial, and checks for a coordinator reply after joining | Provides basic startup and join logs |

[Router and LED code](src/main.cpp#L85) · [Antenna control](src/antenna_switch.h#L27) · [RSSI reporting](src/link_sensors.h#L37) · [ESP-IDF radio initialization](https://github.com/espressif/esp-idf/blob/v5.5.5/components/ieee802154/driver/esp_ieee802154_pib.c#L52-L67) · [Espressif power table](https://docs.espressif.com/projects/esp-test-tools/en/latest/esp32c6/development_stage/rf_test_items/zigbee_non_signaling_test.html#appendix)

## What this means for the mailbox

The practical advantage is being able to change antennas and see how well the XIAO hears the mailbox sensor. The solid LED shows that the stack considers the repeater joined. It can stay lit if the coordinator goes offline. The coordinator check runs after joining and reports its result over serial. [Coordinator check](src/main.cpp#L34) · [Espressif Zigbee core](https://github.com/espressif/arduino-esp32/blob/3.3.11/libraries/Zigbee/src/ZigbeeCore.cpp)

With the same XIAO, antenna, placement, and channel, both builds should have similar range. The **+20 dBm** figure is the configured transmit power target verified from the build. Actual RF output and comparative range remain unmeasured.
