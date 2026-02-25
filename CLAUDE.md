# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## プロジェクト概要

ESP32ベースの時計プロジェクト。PlatformIO + Arduinoフレームワークで構築。NTPによる時刻同期、FreeRTOSによるマルチスレッドLEDパターン管理を行う。

## ビルド・開発コマンド

```bash
# ビルド
~/.platformio/penv/bin/pio run

# ビルド＆書き込み
~/.platformio/penv/bin/pio run --target upload

# シリアルモニタ（115200 baud）
~/.platformio/penv/bin/pio device monitor

# ビルド＆書き込み＆モニタ
~/.platformio/penv/bin/pio run --target upload && ~/.platformio/penv/bin/pio device monitor
```

テストディレクトリは存在するが、現時点でテストは未実装。

## WiFi認証情報

WiFi資格情報はプロジェクトルートの `.env` ファイルから読み込まれ、ビルド時にプリプロセッサマクロとして注入される。

```
WIFI_SSID=your_ssid
WIFI_PASSWORD=your_password
```

`platformio.ini` の `build_flags` でbashコマンド置換を使って `.env` を読み込み、`-DWIFI_SSID` と `-DWIFI_PASSWORD` を定義する。`.env` は `.gitignore` に含まれる。

## アーキテクチャ

### main.cpp
- WiFi接続管理（切断時の自動再接続）
- NTP時刻同期（JST, GMT+9）。サーバ: `ntp.nict.jp`, `time.google.com`, `ntp.jst.mfeed.ad.jp`
- `loop()` は100ms間隔で実行

### led_pattern.h / led_pattern.cpp
- FreeRTOSタスクとしてCore 0で動作するLEDパターンシステム（優先度1、スタック2048バイト、10msティック）
- `LedPattern` enumでパターンを定義（OFF, ON, BLINK_SLOW, BLINK_FAST, DOUBLE_BLINK）
- `LedPatternDef` は `LedStep`（GPIO状態＋持続時間）の配列で各パターンを定義
- `LedState` の `current_pattern` は `volatile` でメインスレッドからのパターン変更をスレッドセーフに処理
- 公開API: `ledPatternInit()`, `ledPatternSet(uint8_t led_id, LedPattern pattern)`

### ピン割り当て
- LED: GPIO 32（LED_1）, GPIO 25（LED_2）
- ボタン: GPIO 26（BUTTON_1）, GPIO 19（BUTTON_2）
- SCA: GPIO 21
- SCL: GPIO 22
