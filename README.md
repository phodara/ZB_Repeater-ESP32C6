I had a Zigbee Sensor in my mailbox across the street and it didn't have quite enough oomph to reach my Conbee II (in my basement) 
so I vibe coded a repeater/route for the Esp32-C6 and 3d modeled and printed this gadget.  
NOTE everything is on sliders for tuning.
Before: LQI 128, RSSI −89 dBm
After: LQI 255, RSSI −70 dBm (a 19 dB improvement)
I am using the onboard ceramic antenna I ordered a couple of external antennas to try.
If anybody wants the model (free) its here:
https://makerworld.com/en/models/3724723-2-4-ghz-zigbee-wi-fi-directional-antenna-reflector#profileId-4282531

## Mailbox link diagnostics

The repeater reports **Mailbox link RSSI** from its Zigbee neighbor table on endpoint 10 every 15 seconds. This is the mailbox DoorSensor’s signal as received by the XIAO. The coordinator’s readings describe the final hop into the coordinator. A value of **−127 dBm** is the firmware’s sentinel for a sensor missing from the XIAO’s neighbor table. The old LQI endpoint was removed after it consistently reported zero for the sleepy DoorSensor. [RSSI source](src/link_sensors.h)

Send `n` in the USB serial monitor at **115200 baud** to dump the neighbor table. The output marks the configured mailbox sensor with `>>`. If you use a different sensor, update its IEEE address in the firmware. [Neighbor dump source](src/neighbor_dump.h)

## Home Assistant setup (ZHA)

1. Copy [xiao_c6_repeater.py](src/xiao_c6_repeater.py) to `/config/custom_zha_quirks/` and add the following under the existing `zha` configuration in `configuration.yaml`.

   ```yaml
   zha:
     custom_quirks_path: /config/custom_zha_quirks/
   ```

2. Restart Home Assistant. For an already-paired repeater, use **Reconfigure**. If you’re upgrading from firmware with a different set of endpoints and ZHA still shows the old set, remove and re-pair the repeater.
3. Find **Mailbox link RSSI** and rename the endpoint 12 switch **External antenna**. On selects the external U.FL antenna. Off selects the onboard ceramic antenna. The selection is saved across reboots.
4. If re-pairing the repeater dislodges the mailbox sensor, verify its connection using the ZHA map or the neighbor dump. To pair it through the XIAO, choose **Add devices via this device** on the repeater’s ZHA page and put the DoorSensor into pairing mode near it.

The quirk matches the firmware’s `Seeed Studio` manufacturer and `XIAO C6 Zigbee Repeater` model strings. It exposes endpoint 10 as RSSI and suppresses the default Temperature entity ZHA can assign to that analog input.

To compare antenna or reflector configurations, keep the repeater in the same spot and open and close the mailbox several times per configuration. Compare the RSSI history and count how many events reach Home Assistant.

[Comparison with Espressif’s range-extender example](FIRMWARE_COMPARISON.md)
