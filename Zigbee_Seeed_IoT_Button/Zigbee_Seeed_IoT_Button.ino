#ifndef ZIGBEE_MODE_ED
#error "Enable Zigbee end device mode for this sketch"
#endif

#include "Zigbee.h"
#include "ButtonInput.h"
#include "esp32-hal-rgb-led.h"

#if defined(IOT_BUTTON_V1) && defined(IOT_BUTTON_V2)
#error "Select one IoT Button hardware revision"
#elif defined(IOT_BUTTON_V2)
#define BUTTON_PIN 2
#define HARDWARE_REVISION "V2"
#define BATTERY_ENABLE_PIN 0
#define BATTERY_ADC_PIN 1
#else
#define BUTTON_PIN 9
#define HARDWARE_REVISION "V1"
#endif

#define BUTTON_ENDPOINT_NUMBER 10
#define RGB_ENABLE_PIN 18
#define RGB_PIN 19

// Durations in milliseconds.
#define DEBOUNCE_TIME 10
#define MIN_PRESS_TIME 15
#define MULTI_CLICK_TIME 600
#define LONG_PRESS_TIME 1000
#define FACTORY_RESET_TIME 5000
#define BUTTON_POLL_INTERVAL 5
#define ZIGBEE_STARTUP_WAIT 5000
#define PAIRING_FLASH_INTERVAL 500
#define PAIRING_INDICATOR_TIME 600000
#define CONNECTED_INDICATOR_TIME 2000

#ifdef IOT_BUTTON_V2
#include "zcl/esp_zigbee_zcl_power_config.h"

static constexpr uint32_t BATTERY_REFRESH_TIME = 300000;
static constexpr uint8_t BATTERY_UNKNOWN = 0xff;

static uint32_t readBatteryMillivolts() {
  constexpr uint8_t samples = 10;
  uint32_t sum = 0;
  digitalWrite(BATTERY_ENABLE_PIN, HIGH);
  delay(50);
  for (uint8_t i = 0; i < samples; ++i) {
    sum += analogReadMilliVolts(BATTERY_ADC_PIN);
    delay(5);
  }
  digitalWrite(BATTERY_ENABLE_PIN, LOW);

  // The V2 schematic uses R10 (20 kΩ) and R19 (10 kΩ), dividing the cell voltage by three.
  return (sum * 3 + samples / 2) / samples;
}

static bool validBatteryReading(uint32_t millivolts) {
  return millivolts >= 2750 && millivolts <= 4500;
}

static uint8_t batteryPercentage(uint32_t millivolts) {
  constexpr uint16_t voltage[] = {3000, 3500, 3700, 4000, 4150};
  constexpr uint8_t percent[] = {0, 6, 53, 96, 100};
  for (size_t i = 1; i < sizeof(percent); ++i) {
    if (millivolts < voltage[i - 1]) return percent[i - 1];
    if (millivolts < voltage[i]) {
      const uint16_t range = voltage[i] - voltage[i - 1];
      return percent[i - 1] +
             ((millivolts - voltage[i - 1]) * (percent[i] - percent[i - 1]) + range / 2) / range;
    }
  }
  return 100;
}

static uint8_t batteryVoltage(uint32_t millivolts) {
  return millivolts ? (millivolts + 50) / 100 : BATTERY_UNKNOWN;
}
#endif

static_assert(DEBOUNCE_TIME > 0 && MIN_PRESS_TIME >= DEBOUNCE_TIME, "Invalid press timing");
static_assert(MULTI_CLICK_TIME > 0 && FACTORY_RESET_TIME > LONG_PRESS_TIME &&
                  LONG_PRESS_TIME > MIN_PRESS_TIME, "Invalid gesture timing");

class ZigbeeActionButton : public ZigbeeEP {
 public:
  explicit ZigbeeActionButton(uint8_t endpoint) : ZigbeeEP(endpoint) {
    _device_id = ESP_ZB_HA_ON_OFF_SWITCH_DEVICE_ID;
    esp_zb_on_off_switch_cfg_t config = ESP_ZB_DEFAULT_ON_OFF_SWITCH_CONFIG();
    _cluster_list = esp_zb_on_off_switch_clusters_create(&config);
    _ep_config = {endpoint, ESP_ZB_AF_HA_PROFILE_ID, _device_id, 0};
  }

  void sendAction(uint8_t command) {
    if (!Zigbee.connected()) {
      Serial.println("Gesture occurred before Zigbee connected");
      return;
    }
    esp_zb_lock_acquire(portMAX_DELAY);
    if (command == ESP_ZB_ZCL_CMD_ON_OFF_ON_WITH_RECALL_GLOBAL_SCENE_ID) {
      esp_zb_zcl_on_off_on_with_recall_global_scene_cmd_t request = {};
      request.zcl_basic_cmd.src_endpoint = _endpoint;
      request.address_mode = ESP_ZB_APS_ADDR_MODE_DST_ADDR_ENDP_NOT_PRESENT;
      esp_zb_zcl_on_off_on_with_recall_global_scene_cmd_req(&request);
    } else {
      esp_zb_zcl_on_off_cmd_t request = {};
      request.zcl_basic_cmd.src_endpoint = _endpoint;
      request.address_mode = ESP_ZB_APS_ADDR_MODE_DST_ADDR_ENDP_NOT_PRESENT;
      request.on_off_cmd_id = command;
      esp_zb_zcl_on_off_cmd_req(&request);
    }
    esp_zb_lock_release();
  }

#ifdef IOT_BUTTON_V2
  void configureBattery(uint32_t millivolts) {
    if (!validBatteryReading(millivolts)) millivolts = 0;
    setPowerSource(ZB_POWER_SOURCE_BATTERY, batteryPercentage(millivolts), batteryVoltage(millivolts));
    if (!millivolts) {
      uint8_t unknown = BATTERY_UNKNOWN;
      auto *cluster = esp_zb_cluster_list_get_cluster(
          _cluster_list, ESP_ZB_ZCL_CLUSTER_ID_POWER_CONFIG, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE);
      if (cluster) {
        esp_zb_cluster_update_attr(cluster, ESP_ZB_ZCL_ATTR_POWER_CONFIG_BATTERY_PERCENTAGE_REMAINING_ID, &unknown);
      }
    }
  }

  void publishBattery(uint32_t millivolts) {
    const bool valid = validBatteryReading(millivolts);
    uint8_t percentage = valid ? batteryPercentage(millivolts) * 2 : BATTERY_UNKNOWN;
    uint8_t voltage = valid ? batteryVoltage(millivolts) : BATTERY_UNKNOWN;
    esp_zb_lock_acquire(portMAX_DELAY);
    const auto voltageStatus = esp_zb_zcl_set_attribute_val(
        _endpoint, ESP_ZB_ZCL_CLUSTER_ID_POWER_CONFIG, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
        ESP_ZB_ZCL_ATTR_POWER_CONFIG_BATTERY_VOLTAGE_ID, &voltage, false);
    const auto percentageStatus = esp_zb_zcl_set_attribute_val(
        _endpoint, ESP_ZB_ZCL_CLUSTER_ID_POWER_CONFIG, ESP_ZB_ZCL_CLUSTER_SERVER_ROLE,
        ESP_ZB_ZCL_ATTR_POWER_CONFIG_BATTERY_PERCENTAGE_REMAINING_ID, &percentage, false);
    const bool reported = percentageStatus == ESP_ZB_ZCL_STATUS_SUCCESS && reportBatteryPercentageToCoordinator();
    esp_zb_lock_release();

    if (voltageStatus != ESP_ZB_ZCL_STATUS_SUCCESS) Serial.println("Battery voltage attribute update failed");
    if (!reported) Serial.println("Battery percentage report failed");
    if (valid) {
      Serial.printf("Battery: %u%% (%lu mV)\n", (unsigned)(percentage / 2), (unsigned long)millivolts);
    } else {
      Serial.printf("Battery: no valid cell reading (%lu mV)\n", (unsigned long)millivolts);
    }
  }

 private:
  bool reportBatteryPercentageToCoordinator() {
    // A paired coordinator can receive new power attributes before it re-interviews the endpoint.
    esp_zb_zcl_report_attr_cmd_t report = {};
    report.zcl_basic_cmd.dst_addr_u.addr_short = 0x0000;
    report.zcl_basic_cmd.dst_endpoint = 1;
    report.zcl_basic_cmd.src_endpoint = _endpoint;
    report.address_mode = ESP_ZB_APS_ADDR_MODE_16_ENDP_PRESENT;
    report.clusterID = ESP_ZB_ZCL_CLUSTER_ID_POWER_CONFIG;
    report.direction = ESP_ZB_ZCL_CMD_DIRECTION_TO_CLI;
    report.attributeID = ESP_ZB_ZCL_ATTR_POWER_CONFIG_BATTERY_PERCENTAGE_REMAINING_ID;
    report.manuf_code = ESP_ZB_ZCL_ATTR_NON_MANUFACTURER_SPECIFIC;
    return esp_zb_zcl_report_attr_cmd_req(&report) == ESP_OK;
  }
#endif
};

ZigbeeActionButton zbIoTButton(BUTTON_ENDPOINT_NUMBER);
ButtonInput buttonInput({DEBOUNCE_TIME, MIN_PRESS_TIME, MULTI_CLICK_TIME, LONG_PRESS_TIME, FACTORY_RESET_TIME});

static constexpr uint32_t SEARCHING_COLOR = 0x000018;
static constexpr uint32_t CONNECTED_COLOR = 0x001800;
static constexpr uint32_t SINGLE_CLICK_COLOR = 0x008000;
static constexpr uint32_t DOUBLE_CLICK_COLOR = 0x000080;
static constexpr uint32_t TRIPLE_CLICK_COLOR = 0x500050;
static constexpr uint32_t RGB_POWER_SETTLE_TIME = 20;
static constexpr uint32_t CLICK_FLASH_TIME = 140;
static constexpr uint32_t CLICK_FLASH_PERIOD = 225;
static uint32_t indicator = 0;
static bool indicatorPowered = false;
static uint32_t indicatorPowerOnAt = 0;
static bool networkConnected = false;
static uint32_t connectionChangedAt = 0;
static ButtonEvent gestureIndicator = ButtonEvent::None;
static uint32_t gestureStartedAt = 0;

static void setIndicator(uint32_t next, uint32_t now, bool keepPowered = false) {
  const bool needsPower = keepPowered || next != 0;
  if (!indicatorPowered) {
    if (!needsPower) return;
    digitalWrite(RGB_ENABLE_PIN, HIGH);
    indicatorPowerOnAt = now;
    indicatorPowered = true;
    return;
  }
  if (now - indicatorPowerOnAt < RGB_POWER_SETTLE_TIME) return;

  if (indicator != next) {
    rgbLedWriteOrdered(RGB_PIN, LED_COLOR_ORDER_GRB,
                       (uint8_t)(next >> 16), (uint8_t)(next >> 8), (uint8_t)next);
    indicator = next;
  }
  if (!needsPower) {
    digitalWrite(RGB_ENABLE_PIN, LOW);
    indicatorPowered = false;
  }
}

static uint32_t gestureColor(uint8_t hue, uint8_t brightness) {
  const uint8_t phase = hue % 192;
  const uint8_t increase = (phase % 64) * brightness / 63;
  const uint8_t decrease = brightness - increase;
  if (phase < 64) return ((uint32_t)decrease << 16) | ((uint32_t)increase << 8);
  if (phase < 128) return ((uint32_t)decrease << 8) | increase;
  return ((uint32_t)increase << 16) | decrease;
}

static bool showClickFlashes(uint32_t now, uint32_t elapsed, uint8_t count, uint32_t color) {
  if (elapsed >= (count - 1) * CLICK_FLASH_PERIOD + CLICK_FLASH_TIME) return false;

  setIndicator(elapsed % CLICK_FLASH_PERIOD < CLICK_FLASH_TIME ? color : 0, now, true);
  return true;
}

static bool updateGestureIndicator(uint32_t now) {
  const uint32_t elapsed = now - gestureStartedAt;
  switch (gestureIndicator) {
    case ButtonEvent::SingleClick:
      if (showClickFlashes(now, elapsed, 1, SINGLE_CLICK_COLOR)) return true;
      break;
    case ButtonEvent::DoubleClick:
      if (showClickFlashes(now, elapsed, 2, DOUBLE_CLICK_COLOR)) return true;
      break;
    case ButtonEvent::TripleClick:
      if (showClickFlashes(now, elapsed, 3, TRIPLE_CLICK_COLOR)) return true;
      break;
    case ButtonEvent::LongPress:
      if (elapsed < 1200) {
        setIndicator(gestureColor(elapsed * 192 / 1200, 48), now, true);
        return true;
      }
      break;
    default:
      return false;
  }
  gestureIndicator = ButtonEvent::None;
  return false;
}

static void updateIndicator(uint32_t now) {
  const bool connected = Zigbee.connected();
  if (connected != networkConnected) {
    networkConnected = connected;
    connectionChangedAt = now;
    Serial.println(connected ? "Zigbee network connected" : "Searching for a Zigbee network");
  }
  if (updateGestureIndicator(now)) return;
  const uint32_t elapsed = now - connectionChangedAt;
  if (connected) {
    setIndicator(elapsed < CONNECTED_INDICATOR_TIME ? CONNECTED_COLOR : 0, now);
  } else {
    const bool searching = elapsed < PAIRING_INDICATOR_TIME;
    const bool showPulse = searching && (elapsed / PAIRING_FLASH_INTERVAL) % 2 == 0;
    setIndicator(showPulse ? SEARCHING_COLOR : 0, now, searching);
  }
}

#ifdef IOT_BUTTON_V2
static void batteryTask(void *) {
  bool wasConnected = false;
  uint32_t lastReportAt = 0;
  for (;;) {
    const bool connected = Zigbee.connected();
    const uint32_t now = millis();
    if (connected && (!wasConnected || now - lastReportAt >= BATTERY_REFRESH_TIME)) {
      zbIoTButton.publishBattery(readBatteryMillivolts());
      lastReportAt = now;
    }
    wasConnected = connected;
    delay(500);
  }
}
#endif

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(RGB_ENABLE_PIN, OUTPUT);
  digitalWrite(RGB_ENABLE_PIN, LOW);
  setIndicator(SEARCHING_COLOR, millis());

  Serial.println("Seeed IoT Button " HARDWARE_REVISION " action firmware");
  zbIoTButton.setManufacturerAndModel("Seeed Studio", "IoT_Button_Actions");
#ifdef IOT_BUTTON_V2
  pinMode(BATTERY_ENABLE_PIN, OUTPUT);
  digitalWrite(BATTERY_ENABLE_PIN, LOW);
  zbIoTButton.configureBattery(readBatteryMillivolts());
#endif
  Zigbee.addEndpoint(&zbIoTButton);
  Zigbee.setTimeout(pdMS_TO_TICKS(ZIGBEE_STARTUP_WAIT));
  if (!Zigbee.begin()) {
    // The Zigbee task keeps trying to rejoin. Keep the button responsive for a manual pairing reset.
    Serial.println("Zigbee is still joining. Hold the button for 5 seconds to reset pairing.");
  }
#ifdef IOT_BUTTON_V2
  xTaskCreate(batteryTask, "button_battery", 4096, nullptr, 1, nullptr);
#endif
}

void loop() {
  const uint32_t now = millis();
  const ButtonEvent event = buttonInput.update(digitalRead(BUTTON_PIN) == LOW, now);
  if (event != ButtonEvent::None && event != ButtonEvent::FactoryReset) {
    gestureIndicator = event;
    gestureStartedAt = now;
  }
  updateIndicator(now);
  switch (event) {
    case ButtonEvent::SingleClick:
      Serial.println("Single click");
      zbIoTButton.sendAction(ESP_ZB_ZCL_CMD_ON_OFF_TOGGLE_ID);
      break;
    case ButtonEvent::DoubleClick:
      Serial.println("Double click");
      zbIoTButton.sendAction(ESP_ZB_ZCL_CMD_ON_OFF_ON_ID);
      break;
    case ButtonEvent::TripleClick:
      Serial.println("Triple click");
      zbIoTButton.sendAction(ESP_ZB_ZCL_CMD_ON_OFF_ON_WITH_RECALL_GLOBAL_SCENE_ID);
      break;
    case ButtonEvent::LongPress:
      Serial.println("Long press");
      zbIoTButton.sendAction(ESP_ZB_ZCL_CMD_ON_OFF_OFF_ID);
      break;
    case ButtonEvent::FactoryReset:
      Serial.println("Resetting Zigbee pairing");
      Zigbee.factoryReset();
      break;
    case ButtonEvent::None:
      break;
  }
  delay(BUTTON_POLL_INTERVAL);
}
