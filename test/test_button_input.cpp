#include <cassert>
#include <cstdio>

#include "ButtonInput.h"

using Event = ButtonEvent;
constexpr ButtonTiming timing{10, 15, 600, 1000, 5000};

static void press(ButtonInput &input, uint32_t from, uint32_t to)
{
  assert(input.update(true, from) == Event::None);
  assert(input.update(true, from + timing.debounceMs) == Event::None);
  assert(input.update(false, to) == Event::None);
  assert(input.update(false, to + timing.debounceMs) == Event::None);
}

int main()
{
  {
    ButtonInput input(timing);
    press(input, 10, 100);
    assert(input.update(false, 699) == Event::None);
    assert(input.update(false, 700) == Event::SingleClick);
    press(input, 710, 800);
    assert(input.update(false, 1400) == Event::SingleClick);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 100);
    press(input, 700, 720);
    assert(input.update(false, 1319) == Event::None);
    assert(input.update(false, 1320) == Event::DoubleClick);
    assert(input.update(false, 1325) == Event::None);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 25);
    press(input, 40, 55);
    assert(input.update(false, 654) == Event::None);
    assert(input.update(false, 655) == Event::DoubleClick);
    press(input, 700, 750);
    press(input, 780, 800);
    assert(input.update(false, 1400) == Event::DoubleClick);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 30);
    press(input, 60, 80);
    press(input, 680, 700);
    assert(input.update(false, 1299) == Event::None);
    assert(input.update(false, 1300) == Event::TripleClick);
    assert(input.update(false, 1310) == Event::None);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 30);
    press(input, 45, 65);
    press(input, 80, 100);
    press(input, 115, 135);
    assert(input.update(false, 735) == Event::None);
    press(input, 800, 850);
    assert(input.update(false, 1450) == Event::SingleClick);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 100);
    press(input, 300, 314);
    assert(input.update(false, 700) == Event::SingleClick);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 100);
    assert(input.update(true, 710) == Event::SingleClick);
    assert(input.update(true, 741) == Event::None);
    assert(input.update(false, 800) == Event::None);
    assert(input.update(false, 820) == Event::None);
    assert(input.update(false, 1400) == Event::SingleClick);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 24);
    assert(input.update(false, 700) == Event::None);
  }
  {
    ButtonInput input(timing);
    assert(input.update(true, 50) == Event::None);
    assert(input.update(true, 70) == Event::None);
    assert(input.update(false, 850) == Event::None);
    assert(input.update(true, 860) == Event::None);
    assert(input.update(true, 1050) == Event::None);
    assert(input.update(false, 1100) == Event::None);
    assert(input.update(false, 1120) == Event::LongPress);
  }
  {
    ButtonInput input(timing);
    assert(input.update(true, 0) == Event::None);
    assert(input.update(true, 20) == Event::None);
    assert(input.update(true, 4999) == Event::None);
    assert(input.update(true, 5000) == Event::FactoryReset);
    assert(input.update(true, 5010) == Event::None);
    assert(input.update(false, 5020) == Event::None);
    assert(input.update(false, 5040) == Event::None);
  }
  {
    ButtonInput input(timing);
    press(input, 10, 60);
    assert(input.update(true, 100) == Event::None);
    assert(input.update(true, 110) == Event::None);
    assert(input.update(true, 900) == Event::None);
    assert(input.update(false, 1100) == Event::None);
    assert(input.update(false, 1110) == Event::LongPress);
    assert(input.update(false, 1750) == Event::None);
  }
  {
    ButtonInput input(timing);
    press(input, UINT32_MAX - 60, 20);
    assert(input.update(false, 620) == Event::SingleClick);
  }
  std::puts("12 button input scenarios passed");
}
