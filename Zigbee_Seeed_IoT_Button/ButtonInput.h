#pragma once

#include <stdint.h>

enum class ButtonEvent : uint8_t {
  None,
  SingleClick,
  DoubleClick,
  TripleClick,
  LongPress,
  FactoryReset,
};

struct ButtonTiming {
  uint32_t debounceMs;
  uint32_t minPressMs;
  uint32_t multiClickMs;
  uint32_t longPressMs;
  uint32_t factoryResetMs;
};

class ButtonInput {
 public:
  explicit ButtonInput(ButtonTiming timing) : timing_(timing) {}
  ButtonEvent update(bool pressed, uint32_t now);

 private:
  ButtonEvent finishClicks();

  ButtonTiming timing_;
  bool rawPressed_ = false;
  bool stablePressed_ = false;
  bool resetReported_ = false;
  uint8_t clickCount_ = 0;
  uint32_t edgeTime_ = 0;
  uint32_t pressTime_ = 0;
  uint32_t lastRelease_ = 0;
};
