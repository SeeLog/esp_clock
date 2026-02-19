#include "app_mode.h"
#include "led_pattern.h"
#include "wifi_monitor.h"
#include <WiFi.h>

#define BUTTON_1_PIN 26
#define BUTTON_2_PIN 19
#define DEBOUNCE_MS 50

static volatile AppMode current_mode = APP_MODE_CLOCK;

static bool btn1_pressed = false;
static bool btn2_pressed = false;
static uint32_t btn1_last_change = 0;
static uint32_t btn2_last_change = 0;
static bool btn1_last_state = HIGH;
static bool btn2_last_state = HIGH;

static bool readButtonDebounced(uint8_t pin, bool &last_state, uint32_t &last_change, bool &pressed)
{
    bool current = digitalRead(pin);
    uint32_t now = millis();

    if (current != last_state)
    {
        last_change = now;
    }
    last_state = current;

    if ((now - last_change) >= DEBOUNCE_MS)
    {
        if (current == LOW && !pressed)
        {
            pressed = true;
            return true; // button press detected
        }
        if (current == HIGH)
        {
            pressed = false;
        }
    }
    return false;
}

static void enterClockMode()
{
    current_mode = APP_MODE_CLOCK;
    ledPatternSet(0, LED_PATTERN_BLINK_FAST); // reconnecting
    ledPatternSet(1, LED_PATTERN_OFF);

    Serial.println("[Mode] Returning to clock mode, reconnecting WiFi...");
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

static void enterScanMode()
{
    current_mode = APP_MODE_SCANNING;
    ledPatternSet(0, LED_PATTERN_BLINK_SLOW);
    ledPatternSet(1, LED_PATTERN_BLINK_FAST);

    Serial.println("[Mode] Starting WiFi monitor scan...");
    wifiMonitorStartScan();
}

static void enterReportMode()
{
    current_mode = APP_MODE_REPORT;
    ledPatternSet(0, LED_PATTERN_BLINK_SLOW);
    ledPatternSet(1, LED_PATTERN_ON);

    wifiMonitorPrintReport();
}

void appModeInit()
{
    pinMode(BUTTON_1_PIN, INPUT_PULLUP);
    pinMode(BUTTON_2_PIN, INPUT_PULLUP);
    current_mode = APP_MODE_CLOCK;
}

void appModeUpdate()
{
    bool b1 = readButtonDebounced(BUTTON_1_PIN, btn1_last_state, btn1_last_change, btn1_pressed);
    bool b2 = readButtonDebounced(BUTTON_2_PIN, btn2_last_state, btn2_last_change, btn2_pressed);

    switch (current_mode)
    {
    case APP_MODE_CLOCK:
        if (b1)
        {
            enterScanMode();
        }
        break;

    case APP_MODE_SCANNING:
        if (b1)
        {
            // Stop scan and show report
            wifiMonitorStopScan();
            while (wifiMonitorIsRunning())
            {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            enterReportMode();
        }
        else if (b2)
        {
            // Abort scan and return to clock
            wifiMonitorAbortScan();
            while (wifiMonitorIsRunning())
            {
                vTaskDelay(pdMS_TO_TICKS(10));
            }
            enterClockMode();
        }
        break;

    case APP_MODE_REPORT:
        if (b1)
        {
            enterScanMode();
        }
        else if (b2)
        {
            enterClockMode();
        }
        break;
    }
}

AppMode appModeGet()
{
    return current_mode;
}
