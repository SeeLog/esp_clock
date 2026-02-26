ESP32を使って時計を作るやつ

# ピン
- LED
  - GPIO 32(LED1)
  - GPIO 25(LED2)
- ボタン
  - GPIO 26(SW1)
  - GPIO 19(SW2)
- SCA: GPIO 21
- SCL: GPIO 22

# WiFi
- SSIDとパスワードは`.env`ファイルから読み込む
  - `WIFI_SSID=your_ssid`
  - `WIFI_PASSWORD=your_password`
- .env は.gitignoreに含まれるので自分の環境に応じて作る
