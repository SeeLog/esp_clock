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

void displayBootStatus(const char *line1, const char *line2)
{
  u8g2.firstPage();
  do
  {
    u8g2.setFont(u8g2_font_unifont_t_japanese1);
    int16_t y = line2 ? 24 : 32;
    int16_t w1 = u8g2.getUTF8Width(line1);
    u8g2.drawUTF8((128 - w1) / 2, y, line1);
    if (line2)
    {
      int16_t w2 = u8g2.getUTF8Width(line2);
      u8g2.drawUTF8((128 - w2) / 2, y + 20, line2);
    }
  } while (u8g2.nextPage());
}

void displayUpdate(struct tm *timeinfo, float indoor_temp, const WeatherData *weather)
{
  char hmBuf[6];
  char secBuf[3];
  char tempInBuf[20];
  char tempOutBuf[20];
  char dateBuf[8];
  char dayBuf[10];

  static const char *dayNames[] = {"(日)", "(月)", "(火)", "(水)", "(木)", "(金)", "(土)"};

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
    // --- 日付（左上、unifontで大きく） ---
    u8g2.setFont(u8g2_font_unifont_t_japanese1);
    u8g2.drawStr(0, 14, dateBuf);
    int16_t dateWidth = u8g2.getStrWidth(dateBuf);

    // --- 曜日（日付の下、b12で元のサイズ） ---
    u8g2.setFont(u8g2_font_b12_t_japanese1);
    int16_t dayWidth = u8g2.getUTF8Width(dayBuf);
    int16_t dayX = (dateWidth - dayWidth) / 2;
    u8g2.drawUTF8(dayX, 25, dayBuf);

    // --- 時刻 HH:MM (logisoso24) + SS (7x14) ---
    u8g2.setFont(u8g2_font_logisoso24_tn);
    int16_t hmRefWidth = u8g2.getStrWidth("88:88");
    int16_t hmWidth = u8g2.getStrWidth(hmBuf);
    u8g2.setFont(u8g2_font_7x14_tn);
    int16_t secRefWidth = u8g2.getStrWidth("00");

    int16_t gap = 2;
    int16_t timeRefWidth = hmRefWidth + gap + secRefWidth;
    int16_t leftMargin = dateWidth + 4;
    int16_t startX = leftMargin + (128 - leftMargin - timeRefWidth) / 2;
    // 右端からはみ出す場合は右寄せにクランプ
    if (startX + timeRefWidth > 128)
      startX = 128 - timeRefWidth;

    u8g2.setFont(u8g2_font_logisoso24_tn);
    int16_t hmOffset = (hmRefWidth - hmWidth) / 2;
    u8g2.drawStr(startX + hmOffset, 28, hmBuf);

    u8g2.setFont(u8g2_font_7x14_tn);
    u8g2.drawStr(startX + hmRefWidth + gap, 28, secBuf);

    // --- 区切り線 ---
    u8g2.drawHLine(0, 32, 128);

    // --- 下段レイアウト計算 ---
    int16_t bottomTop = 33;                    // 区切り線の1px下
    int16_t bottomH = 64 - bottomTop;          // 31px
    int16_t tempAreaLeft = startX;             // 時刻の左端に合わせる
    int16_t iconX = (startX - 16) / 2;        // 残った左側スペースの中央
    int16_t iconY = bottomTop + (bottomH - 16) / 2;

    if (weather && weather->valid)
    {
      // 天気アイコンを左寄せ正方形(31x31)の中央に配置
      bool isNight = timeinfo->tm_hour < 6 || timeinfo->tm_hour >= 18;
      uint8_t iconCode = weatherConditionToIcon(weather->condition, isNight);
      if (iconCode > 0)
      {
        u8g2.setFont(u8g2_font_open_iconic_weather_2x_t);
        u8g2.drawGlyph(iconX, iconY + 16, iconCode);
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
          u8g2.drawXBM(iconX, iconY, 16, 16, bmp);
      }
    }
    else
    {
      // 天気未取得: 「?」を正方形の中央に表示
      u8g2.setFont(u8g2_font_logisoso16_tr);
      int16_t qW = u8g2.getStrWidth("?");
      u8g2.drawStr((startX - qW) / 2, iconY + 16, "?");
    }

    // --- 温度2行（左寄せ） ---
    u8g2.setFont(u8g2_font_b12_t_japanese1);

    u8g2.drawUTF8(tempAreaLeft, 46, tempInBuf);
    int16_t inWidth = u8g2.getUTF8Width(tempInBuf);
    u8g2.drawCircle(tempAreaLeft + inWidth + 2, 46 - 9, 1, U8G2_DRAW_ALL);
    u8g2.drawUTF8(tempAreaLeft + inWidth + 5, 46, "C");

    u8g2.drawUTF8(tempAreaLeft, 60, tempOutBuf);
    int16_t outWidth = u8g2.getUTF8Width(tempOutBuf);
    u8g2.drawCircle(tempAreaLeft + outWidth + 2, 60 - 9, 1, U8G2_DRAW_ALL);
    u8g2.drawUTF8(tempAreaLeft + outWidth + 5, 60, "C");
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

void displayDayOfWeekTest()
{
  static const char *dayNames[] = {"(日)", "(月)", "(火)", "(水)", "(木)", "(金)", "(土)"};
  static const char *dayLabels[] = {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"};

  // 全曜日を一画面にまとめて表示
  u8g2.firstPage();
  do
  {
    u8g2.setFont(u8g2_font_6x12_tr);
    u8g2.drawStr(0, 10, "Day of Week Test");
    u8g2.drawHLine(0, 12, 128);

    u8g2.setFont(u8g2_font_b12_t_japanese1);
    for (int i = 0; i < 7; i++)
    {
      int16_t x = (i % 4) * 32;
      int16_t y = (i / 4) * 18 + 30;
      u8g2.drawUTF8(x, y, dayNames[i]);
    }
  } while (u8g2.nextPage());

  delay(5000);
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
