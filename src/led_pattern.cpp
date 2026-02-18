#include "led_pattern.h"

#define LED_1_PIN 32
#define LED_2_PIN 25
#define LED_COUNT 2
#define TICK_MS 10

// --- パターン定義 ---

static const LedStep steps_off[] = {
    {LOW, 1000},
};

static const LedStep steps_on[] = {
    {HIGH, 1000},
};

static const LedStep steps_blink_slow[] = {
    {HIGH, 500},
    {LOW, 500},
};

static const LedStep steps_blink_fast[] = {
    {HIGH, 100},
    {LOW, 100},
};

static const LedStep steps_double_blink[] = {
    {HIGH, 100},
    {LOW, 100},
    {HIGH, 100},
    {LOW, 600},
};

static const LedPatternDef patterns[] = {
    [LED_PATTERN_OFF] = {steps_off, 1},
    [LED_PATTERN_ON] = {steps_on, 1},
    [LED_PATTERN_BLINK_SLOW] = {steps_blink_slow, 2},
    [LED_PATTERN_BLINK_FAST] = {steps_blink_fast, 2},
    [LED_PATTERN_DOUBLE_BLINK] = {steps_double_blink, 4},
};

static LedState leds[LED_COUNT];
static LedPattern prev_pattern[LED_COUNT];

static void resetStep(uint8_t i)
{
    leds[i].step_index = 0;
    leds[i].step_start_ms = millis();
    const LedPatternDef *def = &patterns[leds[i].current_pattern];
    digitalWrite(leds[i].pin, def->steps[0].state);
}

static void ledPatternTask(void *)
{
    for (;;)
    {
        uint32_t now = millis();
        for (uint8_t i = 0; i < LED_COUNT; i++)
        {
            LedPattern pat = leds[i].current_pattern;

            // パターンが変わったらステップをリセット
            if (pat != prev_pattern[i])
            {
                prev_pattern[i] = pat;
                resetStep(i);
                continue;
            }

            const LedPatternDef *def = &patterns[pat];
            const LedStep *step = &def->steps[leds[i].step_index];

            if (now - leds[i].step_start_ms >= step->duration_ms)
            {
                leds[i].step_index = (leds[i].step_index + 1) % def->step_count;
                leds[i].step_start_ms = now;
                digitalWrite(leds[i].pin, def->steps[leds[i].step_index].state);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(TICK_MS));
    }
}

void ledPatternInit()
{
    leds[0].pin = LED_1_PIN;
    leds[1].pin = LED_2_PIN;

    for (uint8_t i = 0; i < LED_COUNT; i++)
    {
        pinMode(leds[i].pin, OUTPUT);
        leds[i].current_pattern = LED_PATTERN_OFF;
        prev_pattern[i] = LED_PATTERN_OFF;
        leds[i].step_index = 0;
        leds[i].step_start_ms = millis();
        digitalWrite(leds[i].pin, LOW);
    }

    xTaskCreatePinnedToCore(
        ledPatternTask,
        "led_pattern",
        2048,
        NULL,
        1,
        NULL,
        0 // Core 0
    );
}

void ledPatternSet(uint8_t led_id, LedPattern pattern)
{
    if (led_id < LED_COUNT)
    {
        leds[led_id].current_pattern = pattern;
    }
}
