#pragma once

#include <time.h>
#include "weather.h"

void displayInit();
void displayUpdate(struct tm *timeinfo, float indoor_temp, const WeatherData *weather);
void displayIconTest();
