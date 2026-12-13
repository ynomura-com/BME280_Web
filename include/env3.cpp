// SPDX-License-Identifier: MIT
#include "env3.h"

namespace {
constexpr uint8_t SHT30_ADDR  = 0x44;
constexpr uint8_t QMP_ADDR    = 0x70;
constexpr uint8_t QMP_RESET   = 0xE0;
constexpr uint8_t QMP_CONFIG  = 0xF1;
constexpr uint8_t QMP_CTRL    = 0xF4;
constexpr uint8_t QMP_DATA    = 0xF7;   // 気圧3バイト + 温度3バイト
constexpr uint8_t QMP_CALIB   = 0xA0;   // 補正データ25バイト
constexpr int32_t QMP_OFFSET  = 8388608;  // 2^23
}  // namespace

bool Env3::exists(uint8_t addr) {
  _w->beginTransmission(addr);
  return _w->endTransmission() == 0;
}

bool Env3::qmpRead(uint8_t reg, uint8_t* buf, uint8_t len) {
  _w->beginTransmission(QMP_ADDR);
  _w->write(reg);
  if (_w->endTransmission() != 0) return false;
  if (_w->requestFrom(QMP_ADDR, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = _w->read();
  return true;
}

bool Env3::qmpWrite(uint8_t reg, uint8_t value) {
  _w->beginTransmission(QMP_ADDR);
  _w->write(reg);
  _w->write(value);
  return _w->endTransmission() == 0;
}

bool Env3::begin(TwoWire& wire) {
  _w = &wire;
  if (!exists(SHT30_ADDR) || !exists(QMP_ADDR)) return false;

  // QMP6988: リセット → 補正データ読み出し → 設定
  qmpWrite(QMP_RESET, 0xE6);
  delay(20);
  qmpWrite(QMP_RESET, 0x00);
  delay(20);

  uint8_t calib[25];
  if (!qmpRead(QMP_CALIB, calib, sizeof(calib))) return false;
  env3math::qmpDecodeCalib(calib, _k);

  qmpWrite(QMP_CONFIG, 0x02);   // IIRフィルター係数 4
  qmpWrite(QMP_CTRL, 0x33);     // 温度 1x, 気圧 8x, 連続測定モード
  delay(50);                    // 最初の測定完了を待つ
  return true;
}

bool Env3::readSht(float& tempC, float& humidity) {
  _w->beginTransmission(SHT30_ADDR);
  _w->write(0x2C);              // 単発測定・高繰り返し性
  _w->write(0x06);
  if (_w->endTransmission() != 0) return false;
  delay(20);                    // 測定時間(最大15ms)

  if (_w->requestFrom(SHT30_ADDR, (uint8_t)6) != 6) return false;
  uint8_t b[6];
  for (int i = 0; i < 6; i++) b[i] = _w->read();
  if (env3math::crc8(&b[0], 2) != b[2] || env3math::crc8(&b[3], 2) != b[5]) return false;

  const uint16_t rawT = ((uint16_t)b[0] << 8) | b[1];
  const uint16_t rawH = ((uint16_t)b[3] << 8) | b[4];
  tempC    = -45.0f + 175.0f * (float)rawT / 65535.0f;
  humidity = 100.0f * (float)rawH / 65535.0f;
  if (humidity < 0.0f)   humidity = 0.0f;
  if (humidity > 100.0f) humidity = 100.0f;
  return true;
}

bool Env3::readQmp(float& pressurePa) {
  uint8_t d[6];
  if (!qmpRead(QMP_DATA, d, sizeof(d))) return false;
  const uint32_t pRead = ((uint32_t)d[0] << 16) | ((uint32_t)d[1] << 8) | d[2];
  const uint32_t tRead = ((uint32_t)d[3] << 16) | ((uint32_t)d[4] << 8) | d[5];
  const int32_t pRaw = (int32_t)(pRead - (uint32_t)QMP_OFFSET);
  const int32_t tRaw = (int32_t)(tRead - (uint32_t)QMP_OFFSET);

  const int16_t tx = env3math::qmpConvTemp(_k, tRaw);
  const int32_t pi = env3math::qmpConvPress(_k, pRaw, tx);
  pressurePa = (float)pi / 16.0f;
  return true;
}

bool Env3::read(float& tempC, float& humidity, float& pressureHPa) {
  if (_w == nullptr) return false;
  float t, h, pPa;
  if (!readSht(t, h)) return false;
  if (!readQmp(pPa)) return false;
  tempC        = t;       // 温度・湿度は SHT30 の値を使う
  humidity     = h;
  pressureHPa  = pPa / 100.0f;
  return true;
}
