#include "weather.h"
#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#define WEATHER_UPDATE_INTERVAL_MS  (10UL * 60 * 1000) // 10 minutes
#define WEATHER_RETRY_INTERVAL_MS   (1UL * 60 * 1000)  // 1 minute
#define HTTP_TIMEOUT_MS             10000

static GeoLocation geo = {0, 0, false};
static WeatherData weatherData = {0, WEATHER_UNKNOWN, 0, false, 0};
static unsigned long lastAttemptMs = 0;
static bool lastFetchOk = false;

static WeatherCondition wmoToCondition(uint8_t code)
{
    if (code == 0)
        return WEATHER_CLEAR;
    if (code == 1 || code == 2)
        return WEATHER_PARTLY;
    if (code == 3)
        return WEATHER_CLOUDY;
    if (code >= 45 && code <= 48)
        return WEATHER_FOG;
    if (code >= 51 && code <= 57)
        return WEATHER_DRIZZLE;
    if (code >= 61 && code <= 67)
        return WEATHER_RAIN;
    if (code >= 71 && code <= 77)
        return WEATHER_SNOW;
    if (code >= 80 && code <= 82)
        return WEATHER_RAIN;
    if (code >= 85 && code <= 86)
        return WEATHER_SNOW;
    if (code >= 95 && code <= 99)
        return WEATHER_THUNDER;
    return WEATHER_UNKNOWN;
}

static bool fetchGeoLocation()
{
    HTTPClient http;
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.begin("http://ip-api.com/json/?fields=lat,lon");
    int code = http.GET();
    if (code != 200)
    {
        Serial.printf("[Weather] Geolocation failed, HTTP %d\n", code);
        http.end();
        return false;
    }

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getStream());
    http.end();
    if (err)
    {
        Serial.printf("[Weather] Geolocation JSON error: %s\n", err.c_str());
        return false;
    }

    geo.latitude = doc["lat"].as<float>();
    geo.longitude = doc["lon"].as<float>();
    geo.valid = true;
    Serial.printf("[Weather] Location: %.4f, %.4f\n", geo.latitude, geo.longitude);
    return true;
}

static bool fetchWeather()
{
    if (!geo.valid)
        return false;

    char url[256];
    snprintf(url, sizeof(url),
             "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=weather_code,temperature_2m",
             geo.latitude, geo.longitude);

    HTTPClient http;
    http.setTimeout(HTTP_TIMEOUT_MS);
    http.begin(url);
    int code = http.GET();
    if (code != 200)
    {
        Serial.printf("[Weather] API failed, HTTP %d\n", code);
        http.end();
        return false;
    }

    String payload = http.getString();
    http.end();

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (err)
    {
        Serial.printf("[Weather] API JSON error: %s\n", err.c_str());
        return false;
    }

    JsonObject current = doc["current"];
    weatherData.outdoor_temp = current["temperature_2m"].as<float>();
    weatherData.wmo_code = current["weather_code"].as<uint8_t>();
    weatherData.condition = wmoToCondition(weatherData.wmo_code);
    weatherData.valid = true;
    weatherData.last_update_ms = millis();

    Serial.printf("[Weather] Temp: %.1f, WMO: %d (%s)\n",
                  weatherData.outdoor_temp, weatherData.wmo_code,
                  weatherConditionToStr(weatherData.condition));
    return true;
}

void weatherInit()
{
    if (!fetchGeoLocation())
    {
        float lat = DEFAULT_LATITUDE;
        float lon = DEFAULT_LONGITUDE;
        if (lat != 0 || lon != 0)
        {
            geo.latitude = lat;
            geo.longitude = lon;
            geo.valid = true;
            Serial.printf("[Weather] Using fallback location: %.4f, %.4f\n", lat, lon);
        }
        else
        {
            Serial.println("[Weather] No location available, weather disabled");
            return;
        }
    }

    lastFetchOk = fetchWeather();
    lastAttemptMs = millis();
}

void weatherUpdate()
{
    if (WiFi.status() != WL_CONNECTED)
        return;
    if (!geo.valid)
        return;

    unsigned long now = millis();
    unsigned long interval = lastFetchOk ? WEATHER_UPDATE_INTERVAL_MS : WEATHER_RETRY_INTERVAL_MS;
    if (now - lastAttemptMs < interval)
        return;

    lastAttemptMs = now;
    lastFetchOk = fetchWeather();
}

const WeatherData *weatherGetData()
{
    return &weatherData;
}

const char *weatherConditionToStr(WeatherCondition condition)
{
    switch (condition)
    {
    case WEATHER_CLEAR:
        return "Clear";
    case WEATHER_PARTLY:
        return "Partly";
    case WEATHER_CLOUDY:
        return "Cloudy";
    case WEATHER_FOG:
        return "Fog";
    case WEATHER_DRIZZLE:
        return "Drizzle";
    case WEATHER_RAIN:
        return "Rain";
    case WEATHER_SNOW:
        return "Snow";
    case WEATHER_THUNDER:
        return "Thunder";
    case WEATHER_UNKNOWN:
    default:
        return "Unknown";
    }
}

uint8_t weatherConditionToIcon(WeatherCondition condition, bool isNight)
{
    switch (condition)
    {
    case WEATHER_CLEAR:
        return isNight ? 66 : 69; // moon / sun
    case WEATHER_PARTLY:
        return isNight ? 64 : 65; // cloud / cloudy(sun+cloud)
    case WEATHER_CLOUDY:
        return 64; // cloud
    case WEATHER_DRIZZLE:
    case WEATHER_RAIN:
        return 67; // rain
    case WEATHER_FOG:
    case WEATHER_SNOW:
    case WEATHER_THUNDER:
        return 0; // XBMビットマップで描画
    case WEATHER_UNKNOWN:
    default:
        return 0; // アイコン非表示
    }
}
