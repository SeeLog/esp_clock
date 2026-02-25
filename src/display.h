#pragma once

#include <time.h>
#include "weather.h"

void displayInit();
void displayBootStatus(const char *line1, const char *line2 = nullptr);
void displayUpdate(struct tm *timeinfo, float indoor_temp, const WeatherData *weather);
void displayDayOfWeekTest();
void displayIconTest();
