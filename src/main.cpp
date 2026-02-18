#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#define LED_1_PIN 32
#define LED_2_PIN 25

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
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED)
  {
    // 接続中は点滅
    digitalWrite(LED_1_PIN, 1);
    delay(200);
    digitalWrite(LED_1_PIN, 0);
    delay(200);
    Serial.println("Connecting to WiFi... SSID: " + String(WIFI_SSID));
  }
  // WiFi connected -> LED点灯
  digitalWrite(LED_1_PIN, 1);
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
  pinMode(LED_1_PIN, OUTPUT);
  pinMode(LED_2_PIN, OUTPUT);
  pinMode(BUTTON_1_PIN, INPUT_PULLUP);
  pinMode(BUTTON_2_PIN, INPUT_PULLUP);
  Serial.println("Setup pins done. Connecting to WiFi...");
  connectToWiFi();
  Serial.println("Start");
}

void loop()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("WiFi connection lost. Reconnecting...");
    connectToWiFi();
  }

  configTime(gmtOffsetSec, daylightOffsetSec, ntpServer1, ntpServer2, ntpServer3);
  printLocalTime();

  delay(100);
}
