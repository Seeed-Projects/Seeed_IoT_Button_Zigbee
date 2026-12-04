#include "ButtonInput.h"

static constexpr uint8_t MAX_GESTURE_CLICKS = 3;

ButtonEvent ButtonInput::update(bool pressed, uint32_t now) {
  if (rawPressed_ != pressed) {
    rawPressed_ = pressed;
    edgeTime_ = now;
  }

  // An edge inside the click window can finish settling after the deadline.
  const bool nextPressPending =
      rawPressed_ && edgeTime_ - lastRelease_ <= timing_.multiClickMs;
  ButtonEvent pending = ButtonEvent::None;
  if (clickCount_ && !stablePressed_ && !nextPressPending &&
      now - lastRelease_ >= timing_.multiClickMs) {
    pending = finishClicks();
  }

  if (rawPressed_ != stablePressed_ && now - edgeTime_ >= timing_.debounceMs) {
    stablePressed_ = rawPressed_;
    if (stablePressed_) {
      pressTime_ = edgeTime_;
    } else if (resetReported_) {
      resetReported_ = false;
    } else {
      const uint32_t duration = edgeTime_ - pressTime_;
      if (duration >= timing_.longPressMs) {
        clickCount_ = 0;
        return duration >= timing_.factoryResetMs ? ButtonEvent::FactoryReset : ButtonEvent::LongPress;
      }
      if (duration >= timing_.minPressMs) {
        if (clickCount_ <= MAX_GESTURE_CLICKS) ++clickCount_;
        lastRelease_ = edgeTime_;
      }
    }
  }

  if (rawPressed_ && stablePressed_ && !resetReported_ &&
      now - pressTime_ >= timing_.factoryResetMs) {
    resetReported_ = true;
    clickCount_ = 0;
    return ButtonEvent::FactoryReset;
  }
  return pending;
}

ButtonEvent ButtonInput::finishClicks() {
  const uint8_t clicks = clickCount_;
  clickCount_ = 0;
  switch (clicks) {
    case 1: return ButtonEvent::SingleClick;
    case 2: return ButtonEvent::DoubleClick;
    case 3: return ButtonEvent::TripleClick;
    default: return ButtonEvent::None;
  }
}
