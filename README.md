# SoracomBeamClient

Soracom Beam へチャンネルベースでデータを送信する Arduino ライブラリ。
Sakura IO ライクな `enqueueTx()` / `send()` API を提供します。

TinyGSM (SIM7080G) を使用し、CAT-M1 経由で Soracom Beam に TCP 接続してデータを送信します。

## Soracom Beam 設定

Soracom コンソールで SIM グループの Beam 設定に TCPToHTTP のエントリポイントを作成してください。
本ライブラリはデフォルトで `beam.soracom.io:23080` に TCP 接続します。

## 対応ハードウェア

- M5Stack STAMP S3 + STAMP CAT-M (SIM7080G)
- その他 ESP32 + SIM7080G の組み合わせ

## インストール

### PlatformIO

`platformio.ini` に以下を追加:

```ini
lib_deps =
    vshymanskyy/TinyGSM@^0.11.7
    https://github.com/katsuyoshi/SoracomBeamClient.git
build_flags =
    -DTINY_GSM_MODEM_SIM7080
```

## 使い方

```cpp
#include <Arduino.h>
// TINY_GSM_MODEM_SIM7080 is defined in platformio.ini build_flags
#include <SoracomBeamClient.h>

HardwareSerial SerialAT(1);
SoracomBeamClient beam(SerialAT, /*RX=*/15, /*TX=*/13, /*baud=*/57600);

void setup() {
    Serial.begin(115200);
    delay(2000);
    beam.begin();
}

void loop() {
    beam.enqueueTx(0, (int32_t)25);     // ch0: 温度
    beam.enqueueTx(1, (float)60.5);     // ch1: 湿度
    beam.send();
    delay(60000);
}
```

## API

| メソッド | 説明 |
|---|---|
| `begin(apn, user, pass)` | モデム初期化・ネットワーク接続 |
| `setEndpoint(host, port)` | Beam エンドポイント設定 (デフォルト: `beam.soracom.io:23080`) |
| `enqueueTx(ch, value)` | チャンネルにデータをキューイング |
| `send()` | キューのデータをまとめて TCP 送信 |
| `clearTx()` | キューをクリア |
| `getTxQueueLength()` | キュー内のエントリ数を取得 |
| `isConnected()` | ネットワーク接続状態を確認 |
| `getDateTime(year, month, day, hour, min, sec)` | セルラーネットワークから現在時刻を取得 |
| `getDateTimeRaw()` | ネットワーク時刻を生文字列で取得 (例: `"26/03/26,14:50:33+36"`) |
| `getUnixTime()` | ネットワーク時刻を Unix タイムスタンプ (秒) で取得 |

### 対応する値の型

`int32_t`, `uint32_t`, `int64_t`, `uint64_t`, `float`, `double`

### 送信 JSON フォーマット

```json
[
  {"ch": 0, "type": "i32", "value": 25},
  {"ch": 1, "type": "f32", "value": 60.500000}
]
```

型識別子: `i32`, `u32`, `i64`, `u64`, `f32`, `f64`

## ライセンス

MIT
