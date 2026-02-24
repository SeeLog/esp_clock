#pragma once

#include <Arduino.h>

enum WeatherCondition : uint8_t
{
    WEATHER_CLEAR,
    WEATHER_PARTLY,
    WEATHER_CLOUDY,
    WEATHER_FOG,
    WEATHER_DRIZZLE,
    WEATHER_RAIN,
    WEATHER_SNOW,
    WEATHER_THUNDER,
    WEATHER_UNKNOWN,
};

struct WeatherData
{
    float outdoor_temp;
    WeatherCondition condition;
    uint8_t wmo_code;
    bool valid;
    unsigned long last_update_ms;
};

struct GeoLocation
{
    float latitude;
    float longitude;
    bool valid;
};

void weatherInit();
void weatherUpdate();
const WeatherData *weatherGetData();
const char *weatherConditionToStr(WeatherCondition condition);
uint8_t weatherConditionToIcon(WeatherCondition condition, bool isNight);
