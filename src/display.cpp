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
  char tempInBuf[20];
  char tempOutBuf[20];
  char dateBuf[8];
  char dayBuf[4];

  static const char *dayNames[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};

  snprintf(hmBuf, sizeof(hmBuf), "%02d:%02d",
           timeinfo->tm_hour, timeinfo->tm_min);
  snprintf(secBuf, sizeof(secBuf), "%02d", timeinfo->tm_sec);
  snprintf(dateBuf, sizeof(dateBuf), "%02d/%02d",
           timeinfo->tm_mon + 1, timeinfo->tm_mday);
  snprintf(dayBuf, sizeof(dayBuf), "%s", dayNames[timeinfo->tm_wday]);

  snprintf(tempInBuf, sizeof(tempInBuf), "へや:%.1f", indoor_temp);
  if (weather && weather->valid)
  {
    snprintf(tempOutBuf, sizeof(tempOutBuf), "そと:%.1f", weather->outdoor_temp);
  }
  else
  {
    snprintf(tempOutBuf, sizeof(tempOutBuf), "そと:--.-");
  }

  u8g2.firstPage();
  do
  {
    // 日付（左上）
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(0, 11, dateBuf);

    // 曜日（日付の下、センタリング）
    int16_t dateWidth = u8g2.getStrWidth(dateBuf);
    int16_t dayWidth = u8g2.getStrWidth(dayBuf);
    int16_t dayX = (dateWidth - dayWidth) / 2;
    u8g2.drawStr(dayX, 23, dayBuf);

    // 天気アイコンの有無を先に判定
    bool showIcon = weather && weather->valid;

    // 時刻 "HH:MM" + "SS" を固定幅基準でセンタリング
    u8g2.setFont(u8g2_font_logisoso20_tr);
    int16_t hmRefWidth = u8g2.getStrWidth("88:88"); // 最大幅基準
    int16_t hmWidth = u8g2.getStrWidth(hmBuf);
    u8g2.setFont(u8g2_font_6x12_tr);
    int16_t secRefWidth = u8g2.getStrWidth("00");

    int16_t gap = 2;
    int16_t timeRefWidth = hmRefWidth + gap + secRefWidth;
    // 日付エリア(左)とアイコンエリア(右)を避けて中央配置
    int16_t leftMargin = dateWidth + 4;
    int16_t rightMargin = showIcon ? 22 : 0;
    int16_t startX = leftMargin + (128 - leftMargin - rightMargin - timeRefWidth) / 2;

    // "HH:MM" を固定枠内で中央寄せ描画（baseline=24）
    u8g2.setFont(u8g2_font_logisoso20_tr);
    int16_t hmOffset = (hmRefWidth - hmWidth) / 2;
    u8g2.drawStr(startX + hmOffset, 24, hmBuf);

    // "SS" を固定位置に描画（baseline=24に合わせる）
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(startX + hmRefWidth + gap, 24, secBuf);

    // 天気アイコン（右寄せ）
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

    // 温度行（日本語ラベル、2行表示、°Cは手描き）
    u8g2.setFont(u8g2_font_unifont_t_japanese1);
    int16_t cWidth = u8g2.getUTF8Width("C");
    int16_t unitWidth = 6 + cWidth; // 度記号(丸)+間隔+C

    int16_t inWidth = u8g2.getUTF8Width(tempInBuf);
    int16_t inX = (128 - (inWidth + unitWidth)) / 2;
    u8g2.drawUTF8(inX, 44, tempInBuf);
    u8g2.drawCircle(inX + inWidth + 3, 44 - 11, 1, U8G2_DRAW_ALL);
    u8g2.drawUTF8(inX + inWidth + 6, 44, "C");

    int16_t outWidth = u8g2.getUTF8Width(tempOutBuf);
    int16_t outX = (128 - (outWidth + unitWidth)) / 2;
    u8g2.drawUTF8(outX, 60, tempOutBuf);
    u8g2.drawCircle(outX + outWidth + 3, 60 - 11, 1, U8G2_DRAW_ALL);
    u8g2.drawUTF8(outX + outWidth + 6, 60, "C");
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
