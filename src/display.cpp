#include "display.h"
#include <U8g2lib.h>
#include <Wire.h>

static U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

// 16x16 snow bitmap (XBM format) - scattered small cross flakes
static const uint8_t icon_snow[] = {
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x08, 0x00, //     . . . * . . . . . . . . . . . .
    0x1C, 0x00, //     . . * * * . . . . . . . . . . .
    0x08, 0x00, //     . . . * . . . . . . . . . . . .
    0x00, 0x04, //     . . . . . . . . . . * . . . . .
    0x00, 0x0E, //     . . . . . . . . . * * * . . . .
    0x00, 0x04, //     . . . . . . . . . . * . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x20, 0x00, //     . . . . . * . . . . . . . . . .
    0x70, 0x00, //     . . . . * * * . . . . . . . . .
    0x20, 0x00, //     . . . . . * . . . . . . . . . .
    0x00, 0x08, //     . . . . . . . . . . . * . . . .
    0x00, 0x1C, //     . . . . . . . . . . * * * . . .
    0x00, 0x08, //     . . . . . . . . . . . * . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
};

// 16x16 fog bitmap (XBM format) - staggered horizontal lines
static const uint8_t icon_fog[] = {
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xFE, 0x0F, //     . * * * * * * * * * * * . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xF0, 0x7F, //     . . . . * * * * * * * * * * * .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xFC, 0x3F, //     . . * * * * * * * * * * * * . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xFE, 0x0F, //     . * * * * * * * * * * * . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xF0, 0x7F, //     . . . . * * * * * * * * * * * .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0xFC, 0x3F, //     . . * * * * * * * * * * * * . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
    0x00, 0x00, //     . . . . . . . . . . . . . . . .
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
        const uint8_t *bmp = nullptr;
        switch (weather->condition)
        {
        case WEATHER_SNOW:
          bmp = icon_snow;
          break;
        case WEATHER_THUNDER:
          bmp = icon_thunder;
          break;
        case WEATHER_FOG:
          bmp = icon_fog;
          break;
        default:
          break;
        }
        if (bmp)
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

static void drawWeatherIcon(WeatherCondition condition, bool isNight)
{
  uint8_t iconCode = weatherConditionToIcon(condition, isNight);
  if (iconCode > 0)
  {
    u8g2.setFont(u8g2_font_open_iconic_weather_2x_t);
    u8g2.drawGlyph(56, 40, iconCode);
  }
  else
  {
    const uint8_t *bmp = nullptr;
    switch (condition)
    {
    case WEATHER_SNOW:
      bmp = icon_snow;
      break;
    case WEATHER_THUNDER:
      bmp = icon_thunder;
      break;
    case WEATHER_FOG:
      bmp = icon_fog;
      break;
    default:
      break;
    }
    if (bmp)
      u8g2.drawXBM(56, 40 - 16, 16, 16, bmp);
  }
}

void displayIconTest()
{
  struct
  {
    WeatherCondition condition;
    bool isNight;
    const char *label;
  } tests[] = {
      {WEATHER_CLEAR, false, "Clear (Day)"},
      {WEATHER_CLEAR, true, "Clear (Night)"},
      {WEATHER_PARTLY, false, "Partly (Day)"},
      {WEATHER_PARTLY, true, "Partly (Night)"},
      {WEATHER_CLOUDY, false, "Cloudy"},
      {WEATHER_FOG, false, "Fog"},
      {WEATHER_DRIZZLE, false, "Drizzle"},
      {WEATHER_RAIN, false, "Rain"},
      {WEATHER_SNOW, false, "Snow"},
      {WEATHER_THUNDER, false, "Thunder"},
      {WEATHER_UNKNOWN, false, "Unknown"},
  };

  for (auto &t : tests)
  {
    u8g2.firstPage();
    do
    {
      u8g2.setFont(u8g2_font_6x12_tr);
      const char *label = t.label;
      int16_t w = u8g2.getStrWidth(label);
      u8g2.drawStr((128 - w) / 2, 12, label);

      drawWeatherIcon(t.condition, t.isNight);

      bool isXBM = (t.condition == WEATHER_SNOW || t.condition == WEATHER_THUNDER || t.condition == WEATHER_FOG);
    bool noIcon = (t.condition == WEATHER_UNKNOWN);
    const char *src = noIcon ? "(none)" : isXBM ? "XBM" : "Font";
      int16_t sw = u8g2.getStrWidth(src);
      u8g2.drawStr((128 - sw) / 2, 60, src);
    } while (u8g2.nextPage());

    delay(2000);
  }
}
