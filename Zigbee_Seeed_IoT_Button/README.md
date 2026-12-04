# Build and flash the Zigbee IoT Button

The sketch builds with Arduino-ESP32 3.3.4 for the Seeed Studio IoT Button (ESP32-C6). In Arduino IDE, select **ESP32C6 Dev Module**, **Zigbee End Device**, **Zigbee 4MB with SPIFFS**, and **USB CDC On Boot**. The default build uses the V1 button pin. For V2, define `IOT_BUTTON_V2` before the hardware selection at the top of the sketch. Select the button's USB port and upload. The serial monitor identifies the build as V1 or V2 at 115200 baud.

Name each merged binary for its hardware revision:

| Hardware | Button GPIO | Merged firmware filename |
| --- | --- | --- |
| V1 | 9 | `seeed-iot-button-actions-v1.factory.bin` |
| V2 | 2 | `seeed-iot-button-actions-v2.factory.bin` |

The Arduino CLI build for V1 is:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32c6:ZigbeeMode=ed,PartitionScheme=zigbee,CDCOnBoot=cdc --build-property 'compiler.cpp.extra_flags=-DIOT_BUTTON_V1' Zigbee_Seeed_IoT_Button
```

For V2, compile with the V2 pin selection:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32c6:ZigbeeMode=ed,PartitionScheme=zigbee,CDCOnBoot=cdc --build-property 'compiler.cpp.extra_flags=-DIOT_BUTTON_V2' Zigbee_Seeed_IoT_Button
```

## Gestures

| Gesture | Default timing |
| --- | --- |
| Single click | One short press |
| Double click | Two short presses, with the second starting within 600 ms of the first release |
| Triple click | Three short presses, each starting within 600 ms of the previous release |
| Long press | Hold for at least 1 second and release before 5 seconds |
| Reset pairing | Hold for 5 seconds |

Each short press must last at least 15 ms. The button reports one gesture and plays its light pattern once the 600 ms click window closes. Groups of four or more quick presses are ignored.

The constants at the top of the sketch control the polling interval, contact debounce, minimum press duration, and gesture thresholds. Change them before rebuilding and uploading.

## Verify the button input

From the repository root:

```sh
c++ -std=c++11 -I Zigbee_Seeed_IoT_Button test/test_button_input.cpp Zigbee_Seeed_IoT_Button/ButtonInput.cpp -o /tmp/seeed-button-input
/tmp/seeed-button-input
```

The serial monitor prints the gesture that the firmware recognized. To confirm Zigbee delivery, follow the [Home Assistant guide](../docs/home-assistant.md) and repeat the same gesture several times.

## Original prebuilt firmware

The files in [build/factory_firmware_zigbee](build/factory_firmware_zigbee) contain the original two-state Zigbee build. Its Home Assistant controls and reset timing are described in the [firmware comparison](../docs/home-assistant.md#identify-your-firmware).
