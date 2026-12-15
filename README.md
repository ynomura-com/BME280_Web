# Env_Web_Monitor_ESP32

ESP32 に BME280 / BMP280 / M5Stack ENV III のいずれかを接続し、**温度・湿度・気圧**を同じネットワーク内の他の PC・スマホのブラウザーから確認できる環境モニターです。推移グラフと CSV 出力にも対応しています。Wi-Fi ルーターのない場所でも、**本機が Wi-Fi 親機(アクセスポイント)になって**単独で使えます。

**対応ボード**

- MH-ET LIVE(ESP32 MiniKit)
- M5Stack ATOM Lite

PlatformIO(VS Code)でビルドします。ボードごとの違いは I2C ピンの設定だけで、`platformio.ini` の環境を選ぶだけで切り替えられます。

## 特長

- 温度・湿度・気圧をリアルタイム表示(2秒ごとに自動更新)
- 推移グラフ(温度・湿度・気圧)。外部ライブラリ不要で、インターネットに出られない LAN 内でも動作
- 表示期間の切り替え(1時間 / 6時間 / 12時間 / 24時間 / すべて)
- 履歴の CSV ダウンロード(日時は日本時間)
- **センサーを起動時に自動判定**: BME280 / BMP280 / M5Stack ENV III(BMP280 の場合、湿度は N/A)
- BME280・BMP280 は I2C アドレス(0x76 / 0x77)も自動検出
- **親機モード**: Wi-Fi ルーターがない場所では、本機がアクセスポイントになり、スマホ・PC から直接接続できる(自動切り替えにも対応)
- 時刻は NTP で同期。インターネットのない親機モードでは、ブラウザーの時刻で自動設定
- `esp32-env.local` でのアクセスに対応(mDNS)
- JSON API(`/api`、`/history`)

## 必要なもの

- 対応ボード(上記いずれか)
- 次のいずれかのセンサー(I2C 接続)
  - BME280 または BMP280 モジュール
  - M5Stack ENV III ユニット(SHT30 + QMP6988)
- VS Code + PlatformIO

ライブラリ(Adafruit BME280 / BMP280 / Unified Sensor)は PlatformIO が自動でインストールします。ENV III は専用ライブラリ不要で、本リポジトリ内のドライバー(`src/env3.*`)で動作します。

## 配線

### MH-ET LIVE

| センサー | MH-ET LIVE |
|----------|------------|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

### M5Stack ATOM Lite

Grove ポートに接続する場合の初期設定です。

| センサー | ATOM Lite |
|----------|-----------|
| SDA | G26(Grove 白) |
| SCL | G32(Grove 黄) |
| GND | GND |
| VCC | **3V3**(底面端子) |

> **注意**: ATOM Lite の Grove ポートの電源ピンは **5V** です。3.3V 専用のセンサー基板(レギュレーターなし)を接続すると故障する恐れがあります。不明な場合は、VCC を底面端子の 3V3 から給電してください。

底面端子の G21(SDA) / G22(SCL) に配線する場合は、`platformio.ini` の `[env:atom-lite]` にある次の2行のコメントを外します。

```ini
-DI2C_SDA_PIN=21
-DI2C_SCL_PIN=22
```

### M5Stack ENV III

Grove ケーブルで接続するだけです。ATOM Lite の Grove ポート(G26 / G32)なら、初期設定のまま使えます。MH-ET LIVE では、ENV III の SDA / SCL を GPIO21 / GPIO22 に接続してください。電源は、Grove 接続を前提とした M5Stack ユニットなので、ATOM Lite の Grove ポート(5V)にそのままつなげます。

| センサー | I2C アドレス | 測定項目 |
|----------|--------------|----------|
| SHT30 | 0x44 | 温度・湿度 |
| QMP6988 | 0x70 | 気圧 |

- 温度と湿度は SHT30、気圧は QMP6988 の値を使います。
- 気圧は海面更正していない値です(BME280 のときと同じです)。
- ATOM Lite 本体の発熱で温度が高めに出ることがあります。Grove ケーブルを延長するなどして、本体から離して設置してください。

## 使い方

1. このリポジトリをクローンし、VS Code の PlatformIO で開きます。
2. `include/secrets.h.example` を `include/secrets.h` にコピーし、Wi-Fi の SSID とパスワードを書き換えます。`secrets.h` は `.gitignore` に含まれており、GitHub には公開されません。
3. ボードに合わせてビルド・書き込みをします。

   ```bash
   # MH-ET LIVE
   pio run -e mhetlive -t upload

   # M5Stack ATOM Lite
   pio run -e atom-lite -t upload
   ```

4. シリアルモニター(115200bps)に表示される IP アドレス、または `http://esp32-env.local/` にブラウザーでアクセスします。ルーターに接続できず親機モードで起動した場合は、次の「親機モード」を参照してください。

   ```bash
   pio device monitor
   ```

## 親機モード(Wi-Fi ルーターのない場所で使う)

本機が Wi-Fi 親機(アクセスポイント)になり、スマホや PC を直接接続して使えます。

| 環境 | 動作 |
|------|------|
| `mhetlive` / `atom-lite` | **自動切り替え**。ルーターへの接続を最大15秒試し、つながらなければ親機モードで起動 |
| `mhetlive-ap` / `atom-lite-ap` | **常に親機モード**(ルーターへの接続を試さないので起動が速い) |

```bash
# 例: ATOM Lite を常に親機モードで書き込む
pio run -e atom-lite-ap -t upload
```

**接続手順**

1. 本機の電源を入れます(USB 電源やモバイルバッテリーで動作します)。
2. スマホ・PC の Wi-Fi 設定で、本機の SSID に接続します(初期値: `BME280-Monitor`)。パスワードは `include/secrets.h` の `AP_PASS` です。
3. ブラウザーで **`http://192.168.4.1/`** を開きます。

**時刻について**

インターネットがないため NTP は使えません。そのかわり、**最初にページを開いたブラウザーの時刻**が本機に自動で設定されます。それまでに記録された履歴にも、記録間隔から逆算したおおよその時刻が付きます。電源を入れ直すと時刻は失われるので、起動のたびに一度ページを開いてください。

**注意**

- 接続中に「インターネットに接続されていません」と表示されることがあります。そのまま接続を維持してください(Android では「このまま接続する」を選択)。
- スマホがモバイル回線に自動で切り替わってしまう場合は、Wi-Fi の設定で「自動切り替え」や「モバイルデータ通信の併用」をオフにしてください。
- 同時に接続できる端末は最大4台です。
- `esp32-env.local` は親機モードでは使えない端末があります。`192.168.4.1` で直接アクセスしてください。
- Wi-Fi チャネルは初期値で `1`、本機の IP アドレスは `192.168.4.1` 固定です。周囲の Wi-Fi と干渉して通信が不安定な場合は、`include/config.h` の `AP_CHANNEL` を `6` や `11` に変更してください。
- SSID とパスワードは `include/secrets.h` の `AP_SSID` / `AP_PASS` で変更できます。パスワードは8文字以上にしてください(8文字未満にするとパスワードなしで起動します)。

## 設定

`include/config.h` で設定を変更できます。

| 項目 | 内容 | 初期値 |
|------|------|--------|
| `NET_MODE` | `NET_MODE_STA`(ルーター接続のみ) / `NET_MODE_AP`(親機のみ) / `NET_MODE_AUTO`(自動切り替え) | `NET_MODE_AUTO` |
| `STA_CONNECT_TIMEOUT_MS` | 自動切り替え時にルーターへの接続を待つ時間 | `15000`(15秒) |
| `AP_CHANNEL` | 親機モードの Wi-Fi チャネル(1〜13) | `1` |
| `MDNS_HOST_NAME` | mDNS のホスト名 | `esp32-env` |
| `GMT_OFFSET_SEC` | 時差(秒) | `9 * 3600`(日本時間) |
| `RECORD_INTERVAL_SEC` | 履歴の記録間隔(秒) | `60` |
| `RECORD_HOURS` | 履歴の保持時間(時間) | `24` |

### 履歴の記録間隔と保持期間

記録点数は自動計算され、1点あたり 12 バイトを RAM に保存します。

| 記録間隔 | 保持期間 | 記録点数 | 使用 RAM |
|----------|----------|----------|----------|
| 60秒 | 24時間 | 1440点 | 約17KB(初期値) |
| 300秒 | 7日 | 2016点 | 約24KB |
| 600秒 | 30日 | 4320点 | 約52KB |

記録点数の上限は 5000 点です。超えるとコンパイルエラーになります。

> **注意**: 履歴は RAM に保存されるため、リセットや電源断で消えます。必要なデータは CSV で保存してください。保持期間を過ぎた古いデータは、新しいデータで順に上書きされます。

## エンドポイント

| パス | 内容 |
|------|------|
| `/` | Web ページ(現在値 + グラフ) |
| `/api` | 現在値(JSON) |
| `/history` | 履歴(JSON) |
| `/history.csv` | 履歴(CSV ダウンロード) |
| `/settime?t=<UNIX秒>` | 時刻の設定(時刻が未設定のときだけ有効。ページが自動で呼び出します) |

`sensor` には、判定されたセンサー(`BME280` / `BMP280` / `ENV III`)が入ります。`/api` の例:

```json
{"sensor":"BME280","temperature":24.31,"humidity":45.20,"pressure":1012.80,"synced":true,"mode":"STA"}
```

`synced` は時刻が設定済みかどうか、`mode` は `STA`(ルーター接続)か `AP`(親機モード)です。

## トラブルシューティング

- **ビルド時に `include/secrets.h not found` と出る**: `include/secrets.h.example` を `include/secrets.h` にコピーしてください。
- **親機モードの SSID が見つからない**: シリアルモニターで「親機(アクセスポイント)モードで起動しました」と出ているか確認してください。自動切り替えでは、ルーターへの接続を試す約15秒間は表示されません。
- **ルーターがある場所なのに親機モードになる**: `secrets.h` の `WIFI_SSID` / `WIFI_PASS` を確認してください。ESP32 は 2.4GHz のみ対応です。
- **「センサーが見つかりません」と表示される**: 配線を確認してください。BME280 / BMP280 の場合は、モジュールの I2C アドレス(0x76 / 0x77)も確認してください。ENV III は、SHT30(0x44)と QMP6988(0x70)の両方が見つかったときだけ認識されます。
- **`.local` で開けない**: Android の一部環境では mDNS が使えません。IP アドレスで直接アクセスしてください。
- **グラフの時刻が「-◯分」表示になる**: NTP 同期に失敗しています。Wi-Fi のインターネット接続を確認してください。
- **温度が少し高めに出る**: 基板の自己発熱の影響があります。ESP32 から離して設置すると改善します。

## ディレクトリ構成

```
BME280_Web/
├── platformio.ini          # ビルド設定(mhetlive / atom-lite / *-ap)
├── include/
│   ├── config.h            # ピン・間隔などの設定
│   └── secrets.h.example   # Wi-Fi・親機モード設定のひな形
├── src/
│   ├── main.cpp            # 本体
│   ├── env3.h / env3.cpp   # M5Stack ENV III 用ドライバー(Wire のみ使用)
│   └── env3_math.h         # ENV III の計算処理(CRC・QMP6988 補正)
├── LICENSE
├── THIRD_PARTY_NOTICES.md  # 第三者ライセンス表記
└── README.md
```

## ライセンス

[MIT License](LICENSE)

QMP6988 の補正計算は、M5Stack の [M5Unit-ENV](https://github.com/m5stack/M5Unit-ENV)(MIT License)を元に移植しています。詳細は [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) を参照してください。
