#pragma once

#include <Arduino.h>

enum AppMode : uint8_t
{
    APP_MODE_CLOCK,
    APP_MODE_SCANNING,
    APP_MODE_REPORT,
};

void appModeInit();
void appModeUpdate();
AppMode appModeGet();
