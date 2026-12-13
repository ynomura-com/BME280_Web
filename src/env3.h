// SPDX-License-Identifier: MIT
// M5Stack ENV III ユニット (SHT30 + QMP6988) の簡易ドライバー(Wire のみ使用)
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "env3_math.h"

class Env3 {
 public:
  // ENV III が接続されていれば true(SHT30=0x44 と QMP6988=0x70 の両方が必要)
  bool begin(TwoWire& wire = Wire);
  // 温度[℃] 湿度[%] 気圧[hPa] を読む。失敗したら false(引数は変更しない)
  bool read(float& tempC, float& humidity, float& pressureHPa);

 private:
  TwoWire* _w = nullptr;
  env3math::QmpCalib _k;

  bool exists(uint8_t addr);
  bool qmpRead(uint8_t reg, uint8_t* buf, uint8_t len);
  bool qmpWrite(uint8_t reg, uint8_t value);
  bool readSht(float& tempC, float& humidity);
  bool readQmp(float& pressurePa);
};
