#include "display.h"
#include <U8g2lib.h>
#include <Wire.h>

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// 16x16 snowflake bitmap (XBM format)
static const uint8_t icon_snow[] = {
    0x80, 0x01, //     . . . . . . . * * . . . . . . .
    0x80, 0x01, //     . . . . . . . * * . . . . . . .
    0x84, 0x21, //     . . * . . . . * * . . . . * . .
    0x88, 0x11, //     . . . * . . . * * . . . * . . .
    0xD0, 0x0B, //     . . . . * . * * * * . * . . . .
    0x60, 0x06, //     . . . . . * * . . * * . . . . .
    0x3E, 0x7C, //     . * * * * * . . . . * * * * * .
    0x1E, 0x78, //     . * * * * . . . . . . * * * * .
    0x3E, 0x7C, //     . * * * * * . . . . * * * * * .
    0x60, 0x06, //     . . . . . * * . . * * . . . . .
    0xD0, 0x0B, //     . . . . * . * * * * . * . . . .
    0x88, 0x11, //     . . . * . . . * * . . . * . . .
    0x84, 0x21, //     . . * . . . . * * . . . . * . .
    0x80, 0x01, //     . . . . . . . * * . . . . . . .
    0x80, 0x01, //     . . . . . . . * * . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
};

// 16x16 lightning bolt bitmap (XBM format)
static const uint8_t icon_thunder[] = {
    0x00, 0x02, //     . . . . . . . . . * . . . . . .
    0x00, 0x03, //     . . . . . . . . * * . . . . . .
    0x80, 0x03, //     . . . . . . . * * * . . . . . .
    0xC0, 0x03, //     . . . . . . * * * * . . . . . .
    0xE0, 0x03, //     . . . . . * * * * * . . . . . .
    0xF0, 0x03, //     . . . . * * * * * * . . . . . .
    0xF8, 0xFF, //     . . . * * * * * * * * * * * * *
    0x00, 0x7F, //     . . . . . . . . * * * * * * * .
    0x00, 0x3F, //     . . . . . . . . * * * * * * . .
    0x00, 0x1F, //     . . . . . . . . * * * * * . . .
    0x00, 0x0F, //     . . . . . . . . * * * * . . . .
    0x00, 0x07, //     . . . . . . . . * * * . . . . .
    0x00, 0x03, //     . . . . . . . . * * . . . . . .
    0x00, 0x01, //     . . . . . . . . * . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
};

void displayInit()
{
  u8g2.setI2CAddress(0x3C * 2);
  u8g2.begin();
}

void displayUpdate(struct tm *timeinfo, float indoor_temp, const WeatherData *weather)
{
  char hmBuf[6];
  char secBuf[3];
  char tempBuf[24];
  char dateBuf[16];

  static const char *dayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

  snprintf(hmBuf, sizeof(hmBuf), "%02d:%02d",
           timeinfo->tm_hour, timeinfo->tm_min);
  snprintf(secBuf, sizeof(secBuf), "%02d", timeinfo->tm_sec);
  snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d %s",
           timeinfo->tm_mon + 1, timeinfo->tm_mday, dayNames[timeinfo->tm_wday]);

  if (weather && weather->valid)
  {
    snprintf(tempBuf, sizeof(tempBuf), "In:%.1f Out:%.1f",
             indoor_temp, weather->outdoor_temp);
  }
  else
  {
    snprintf(tempBuf, sizeof(tempBuf), "In:%.1f Out:--.-", indoor_temp);
  }

  u8g2.firstPage();
  do
  {
    // 時刻 "HH:MM" + "SS" をセンタリング
    u8g2.setFont(u8g2_font_logisoso20_tr);
    int16_t hmWidth = u8g2.getStrWidth(hmBuf);
    u8g2.setFont(u8g2_font_6x12_tr);
    int16_t secWidth = u8g2.getStrWidth(secBuf);

    int16_t gap = 2;
    int16_t timeWidth = hmWidth + gap + secWidth;
    int16_t startX = (128 - timeWidth) / 2;

    // "HH:MM" を描画（baseline=24）
    u8g2.setFont(u8g2_font_logisoso20_tr);
    u8g2.drawStr(startX, 24, hmBuf);

    // "SS" を描画（baseline=24に合わせる）
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(startX + hmWidth + gap, 24, secBuf);

    // 天気アイコン（右寄せ）
    bool showIcon = weather && weather->valid;
    if (showIcon)
    {
      bool isNight = timeinfo->tm_hour < 6 || timeinfo->tm_hour >= 18;
      uint8_t iconCode = weatherConditionToIcon(weather->condition, isNight);
      if (iconCode > 0)
      {
        u8g2.setFont(u8g2_font_open_iconic_weather_2x_t);
        u8g2.drawGlyph(128 - 16, 24, iconCode);
      }
      else
      {
        const uint8_t *bmp = (weather->condition == WEATHER_SNOW) ? icon_snow : icon_thunder;
        u8g2.drawXBM(128 - 16, 24 - 16, 16, 16, bmp);
      }
    }

    // 区切り線
    u8g2.drawHLine(0, 28, 128);

    // 温度行
    u8g2.setFont(u8g2_font_6x12_tr);
    int16_t tempWidth = u8g2.getStrWidth(tempBuf);
    u8g2.drawStr((128 - tempWidth) / 2, 44, tempBuf);

    // 日付行
    int16_t dateWidth = u8g2.getStrWidth(dateBuf);
    u8g2.drawStr((128 - dateWidth) / 2, 58, dateBuf);
  } while (u8g2.nextPage());
}
