I had a Zigbee Sensor in my mailbox across the street and it didn't have quite enough oomph to reach my Conbee II (in my basement) 
so I vibe coded a repeater/route for the Esp32-C6 and 3d modeled and printed this gadget.  
NOTE everything is on sliders for tuning.
Before: LQI 128, RSSI −89 dBm
After: LQI 255, RSSI −70 dBm (a 19 dB improvement)
I am using the onboard ceramic antenna I ordered a couple of external antennas to try.
If anybody wants the model (free) its here:
https://makerworld.com/en/models/3724723-2-4-ghz-zigbee-wi-fi-directional-antenna-reflector#profileId-4282531

## Proposed DoorSensor link diagnostics

The goal is to see the signal from the mailbox DoorSensor **as received by the XIAO ESP32-C6 repeater**. RSSI measures received signal strength in dBm. LQI is a separate link-quality indicator. When the XIAO forwards a message directly to the ConBee II, the ConBee’s radio readings describe the XIAO → ConBee hop. A thin line on the mesh map, especially when the neighbor table shows LQI 0, is inconclusive for the DoorSensor → XIAO hop.

### Firmware on the XIAO repeater

The proposed change is in the XIAO firmware. The DoorSensor can use its existing firmware. The XIAO would use the Zigbee SDK’s receive callback to capture RSSI and LQI from frames sent by the DoorSensor. It would associate each reading with the immediate sender’s MAC address and record when it was received so an old sample is easy to recognize. The callback would let the Zigbee stack process every frame normally.

The existing `n` command in the USB serial monitor at 115200 baud prints the Zigbee neighbor table. We could add the latest locally measured RSSI and LQI to that output for a bench check. Open or close the DoorSensor, then run `n` to check that the XIAO has a fresh sample for the right device.

### Wireless reporting to Home Assistant

**DoorSensor → XIAO repeater → ConBee II → Home Assistant**

The XIAO would send the measurements over the existing Zigbee mesh. If the ConBee II is managed by deCONZ, the proposed approach is to add a deCONZ Device Description File (DDF) for the XIAO and verify that deCONZ exposes both measurements as values the Home Assistant integration can read. Start with one DoorSensor and check that opening or closing it produces a fresh reading in both the XIAO’s serial output and Home Assistant. This would let you graph the link over time. [deCONZ device definitions](https://dresden-elektronik.github.io/deconz-dev-doc/modules/ddf/) · [Home Assistant deCONZ integration](https://www.home-assistant.io/integrations/deconz/)

This feature is a proposal. Wireless reporting and Home Assistant entity mapping still need testing. Changing mesh map line thickness would require a separate investigation into how the coordinator gets its neighbor-table values.
