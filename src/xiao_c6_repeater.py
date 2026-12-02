"""ZHA quirk: XIAO C6 Zigbee Repeater (Seeed Studio, custom Arduino firmware).

- Endpoint 10 Analog Input -> "Mailbox link RSSI" (dBm): the DoorSensor's signal
  as heard by this repeater.
- Suppresses ZHA's default entities for the Analog Inputs on endpoints 10 and 11,
  which ZHA otherwise shows as bogus "Temperature" sensors (application_type 0 = °C).
  Endpoint 11 (always-0 LQI) is gone in newer firmware; suppressing it is harmless.
- Endpoint 12 On/Off (newer firmware) is left to ZHA's default switch entity:
  ON = external U.FL antenna, OFF = onboard ceramic. Rename it in HA.

Install: /config/custom_zha_quirks/xiao_c6_repeater.py, with
    zha:
      custom_quirks_path: /config/custom_zha_quirks/
in configuration.yaml. Restart Home Assistant, then Reconfigure the repeater.
"""

from zigpy.quirks.v2 import QuirkBuilder, ReportingConfig
from zigpy.quirks.v2.homeassistant import SIGNAL_STRENGTH_DECIBELS_MILLIWATT
from zigpy.quirks.v2.homeassistant.sensor import SensorDeviceClass, SensorStateClass
from zigpy.zcl.clusters.general import AnalogInput

MANUFACTURER = "Seeed Studio"
MODEL = "XIAO C6 Zigbee Repeater"

(
    QuirkBuilder(MANUFACTURER, MODEL)
    .prevent_default_entity_creation(endpoint_id=10, cluster_id=AnalogInput.cluster_id)
    .prevent_default_entity_creation(endpoint_id=11, cluster_id=AnalogInput.cluster_id)
    .sensor(
        AnalogInput.AttributeDefs.present_value.name,
        AnalogInput.cluster_id,
        endpoint_id=10,
        device_class=SensorDeviceClass.SIGNAL_STRENGTH,
        state_class=SensorStateClass.MEASUREMENT,
        unit=SIGNAL_STRENGTH_DECIBELS_MILLIWATT,
        reporting_config=ReportingConfig(
            min_interval=10, max_interval=300, reportable_change=1
        ),
        translation_key="mailbox_link_rssi",
        fallback_name="Mailbox link RSSI",
        unique_id_suffix="mailbox_link_rssi",
    )
    .add_to_registry()
)
