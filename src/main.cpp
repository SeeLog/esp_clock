#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "led_pattern.h"

#define BUTTON_1_PIN 26
#define BUTTON_2_PIN 19

const char *ntpServer1 = "ntp.nict.jp";
const char *ntpServer2 = "time.google.com";
const char *ntpServer3 = "ntp.jst.mfeed.ad.jp";
const long gmtOffsetSec = 9 * 3600; // JST: GMT+9
const int daylightOffsetSec = 0;

void connectToWiFi()
{
  Serial.println("Connecting to WiFi...");
  ledPatternSet(0, LED_PATTERN_BLINK_FAST);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Connecting to WiFi... SSID: " + String(WIFI_SSID));
    vTaskDelay(pdMS_TO_TICKS(500));
  }
  ledPatternSet(0, LED_PATTERN_ON);
  Serial.println("Connected to WiFi!!\nSSID: " + WiFi.SSID() + "\nIP: " + WiFi.localIP().toString());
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

void setup()
{
  Serial.begin(115200);
  ledPatternInit();
  pinMode(BUTTON_1_PIN, INPUT_PULLUP);
  pinMode(BUTTON_2_PIN, INPUT_PULLUP);
  Serial.println("Setup pins done. Connecting to WiFi...");
  connectToWiFi();
  configTime(gmtOffsetSec, daylightOffsetSec, ntpServer1, ntpServer2, ntpServer3);
  Serial.println("Start");
}

void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi connection lost. Reconnecting...");
    connectToWiFi();
  }

  printLocalTime();

  vTaskDelay(pdMS_TO_TICKS(100));
}
