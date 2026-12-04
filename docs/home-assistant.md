# Connect the Seeed IoT Button to Home Assistant

## Identify your firmware

| Firmware | What the coordinator shows | Pairing reset |
| --- | --- | --- |
| Event firmware built from this repository | Model `IoT_Button_Actions`. One button for single click, double click, triple click, and long press. | Hold for 5 seconds |
| Original `Zigbee_Seeed_IoT_Button.merged.bin` in this repository | Model `IoT_Button`. A single IAS Zone endpoint. ZHA shows **Off** after a single click and **On** after a double click. T1 1.0.6 turns each report into a button event. | Hold for about 1 second |
| Firmware from the [product Wiki](https://wiki.seeedstudio.com/seeed_iot_button_with_zigbee/) | A physical button and three virtual switches on endpoints 10–13 in ZHA. Follow the Wiki's automation steps for this firmware. | Hold for more than 5 seconds |

## Pair the event firmware

1. Open permit join on the coordinator. In T1, use **Permit Join (10 min)**.
2. Power on the button. If it has a previous pairing or you upgraded from the original binary, hold it for 5 seconds while permit join is open so the coordinator discovers the new endpoint.
3. Check that the coordinator identifies the model as `IoT_Button_Actions`. Try one, two, and three quick clicks, then a 1–4 second hold followed by release.

The RGB indicator starts blue, then blinks while the button searches for a Zigbee network. Green for two seconds confirms a connection. The indicator turns off after connection confirmation or after ten minutes of searching.

The RGB indicator flashes green once for a single click, blue twice for a double click, and purple three times for a triple click. A long press followed by release runs a rainbow effect. The flash pattern starts after the click window closes.

## T1 with Seeed HA Discovery

Use T1 firmware 1.0.7 or later for triple clicks and Seeed HA Discovery 3.10.5 or later. Open **Settings → Devices & services → Seeed HA Discovery → Devices → Seeed Studio IoT Button**. For the event firmware, wait until the gateway reports `IoT_Button_Actions actions ready`. For the original firmware, the gateway can expose the button as soon as it recognizes its IAS Zone endpoint.

Create an automation with a **State** trigger on the **Button** event entity. Filter by the `event_type` attribute. A single click is `single_press`. Double and triple clicks are `multi_press` with `press_count: 2` or `press_count: 3`. A long hold followed by release is `long_press_end` with the updated integration. Seeed HA Discovery 3.10.5 exposes this gesture as `long_press_start` at the same release time.

The action entity includes a per-device sequence number. Repeating the same gesture advances the number each time.

The V2 hardware also reports the cell voltage and estimated battery percentage. It takes a reading when it connects and refreshes every five minutes. The readings are available on the same T1 device page as the button event. V1 uses the action and indicator features supported by its hardware.

## ZHA

For the event firmware, install the [Seeed ZHA quirk](../integrations/zha/seeed_iot_button.py) in your ZHA custom quirks folder before pairing. Use a ZHA version that supports button event entities. In Home Assistant's `configuration.yaml`, point ZHA at the folder containing the file:

```yaml
zha:
  custom_quirks_path: /config/zha_quirks
```

Restart Home Assistant, then pair the button. Choose the single-click, double-click, triple-click, or long-release trigger on the device.

### Original bundled binary in ZHA

On the `IoT_Button` device page, find the binary sensor and note its entity ID. In **Developer tools → States**, a single click sets the sensor to `off` and a double click sets it to `on`.

In **Settings → Automations & scenes**, add an entity **State** trigger for that sensor. Use **From On, To Off** for a single click or **From Off, To On** for a double click. Then choose the action and save. For example, this automation toggles a light when the sensor changes to `off`:

```yaml
alias: IoT Button single click
triggers:
  - trigger: state
    entity_id: binary_sensor.seeed_studio_iot_button
    from: "on"
    to: "off"
actions:
  - action: light.toggle
    target:
      entity_id: light.living_room
```

Replace the example entity IDs with yours. These automations run when the sensor changes state. To trigger an automation on every press, including consecutive identical presses, build the event firmware and use the ZHA button entity described above.

## Zigbee2MQTT

For the event firmware, load the [external converter](../integrations/zigbee2mqtt/seeed_iot_button.mjs) using the [Zigbee2MQTT converter instructions](https://www.zigbee2mqtt.io/advanced/more/external_converters.html), then pair the button. The action values are `single`, `double`, `triple`, and `long`. Trigger Home Assistant automations from the corresponding MQTT device trigger.
