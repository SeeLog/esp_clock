#pragma once

#include <Arduino.h>

enum LedPattern : uint8_t {
    LED_PATTERN_OFF,
    LED_PATTERN_ON,
    LED_PATTERN_BLINK_SLOW,
    LED_PATTERN_BLINK_FAST,
    LED_PATTERN_DOUBLE_BLINK,
};

struct LedStep {
    uint8_t state;
    uint16_t duration_ms;
};

struct LedPatternDef {
    const LedStep *steps;
    uint8_t step_count;
};

struct LedState {
    uint8_t pin;
    volatile LedPattern current_pattern;
    uint8_t step_index;
    uint32_t step_start_ms;
};

void ledPatternInit();
void ledPatternSet(uint8_t led_id, LedPattern pattern);
