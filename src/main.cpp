#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include <Wire.h>
#include "led_pattern.h"
#include "wifi_monitor.h"
#include "app_mode.h"
#include "display.h"
#include "weather.h"

#define I2C_ADD_JP 0x48
#define I2C_SDA_PIN 21
#define I2C_SCL_PIN 22
#define TEMP_OFFSET -4.0

const char *ntpServer1 = "ntp.nict.jp";
const char *ntpServer2 = "time.google.com";
const char *ntpServer3 = "ntp.jst.mfeed.ad.jp";
const long gmtOffsetSec = 9 * 3600; // JST: GMT+9
const int daylightOffsetSec = 0;

void connectToWiFi()
{
  Serial.println("Connecting to WiFi...");
  displayBootStatus("WiFi接続中...", WIFI_SSID);
  ledPatternSet(0, LED_PATTERN_BLINK_FAST);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Connecting to WiFi... SSID: " + String(WIFI_SSID));
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  ledPatternSet(0, LED_PATTERN_ON);
  displayBootStatus("WiFi接続OK!", WiFi.localIP().toString().c_str());
  Serial.println("Connected to WiFi!!\nSSID: " + WiFi.SSID() + "\nIP: " + WiFi.localIP().toString());
  vTaskDelay(pdMS_TO_TICKS(500));
}

void printLocalTime()
{
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo))
  {
    Serial.println("Failed to obtain time");
    return;
  }

  Serial.println(&timeinfo, "%Y-%m-%d %H:%M:%S");
}

float get_temperature()
{
  Wire.beginTransmission(I2C_ADD_JP);
  Wire.write(0);
  Wire.endTransmission();

  Wire.requestFrom(I2C_ADD_JP, 2);
  uint8_t msb = Wire.read();
  uint8_t lsb = Wire.read();
  int16_t raw = (msb << 8) | lsb;

  return (raw >> 4) * 0.0625 + TEMP_OFFSET;
}

void setup()
{
  Serial.begin(115200);
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  ledPatternInit();
  wifiMonitorInit();
  appModeInit();
  displayInit();
  displayBootStatus("起動中...");
  float temp = get_temperature();
  Serial.println("Initial temperature: " + String(temp) + " °C");
  Serial.println("Setup pins done. Connecting to WiFi...");
  connectToWiFi();

  // NTP同期開始（バックグラウンドで動く）
  configTime(gmtOffsetSec, daylightOffsetSec, ntpServer1, ntpServer2, ntpServer3);

  // NTP同期待ちの間に天気取得を並行実行
  displayBootStatus("天気取得中...");
  weatherInit();
  const WeatherData *wd = weatherGetData();
  if (wd && wd->valid)
  {
    char weatherBuf[32];
    snprintf(weatherBuf, sizeof(weatherBuf), "%.1f°C %s", wd->outdoor_temp, weatherConditionToStr(wd->condition));
    displayBootStatus("天気取得OK!", weatherBuf);
  }
  else
  {
    displayBootStatus("天気取得失敗");
  }
  vTaskDelay(pdMS_TO_TICKS(500));

  // 天気取得中にNTP同期が完了しているか確認
  displayBootStatus("時刻同期中...");
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 5000))
  {
    char timeBuf[20];
    strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M", &timeinfo);
    displayBootStatus("時刻同期OK!", timeBuf);
  }
  else
  {
    displayBootStatus("時刻同期失敗");
  }
  vTaskDelay(pdMS_TO_TICKS(500));

  // displayDayOfWeekTest(); // 曜日表示テスト
  // displayIconTest(); // アイコン表示テストしたければコメントアウトを外す
  Serial.println("Start");
}

unsigned long lastTempReadMs = 0;
float lastTemp = 0;

void loop()
{
  appModeUpdate();
  unsigned long now = millis();
  if (now - lastTempReadMs >= 1000)
  {
    lastTempReadMs = now;
    lastTemp = get_temperature();
  }
  Serial.println("Temperature: " + String(lastTemp) + " °C");

  struct tm timeinfo;
  if (getLocalTime(&timeinfo))
  {
    // 前回と秒が変わった時だけ描画（秒境界に同期）
    static int lastSec = -1;
    if (timeinfo.tm_sec != lastSec)
    {
      lastSec = timeinfo.tm_sec;
      displayUpdate(&timeinfo, lastTemp, weatherGetData());
    }
  }

  if (appModeGet() == APP_MODE_CLOCK)
  {
    weatherUpdate();
    if (WiFi.status() != WL_CONNECTED)
    {
      Serial.println("WiFi connection lost. Reconnecting...");
      connectToWiFi();
    }

    printLocalTime();
  }

  vTaskDelay(pdMS_TO_TICKS(100));
}
