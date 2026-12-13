// SPDX-License-Identifier: MIT
// M5Stack ENV III (SHT30 + QMP6988) 用の計算処理(Arduino非依存)
//
// QMP6988 の補正計算は M5Stack の M5Unit-ENV (MIT License, Copyright (c) 2021 M5Stack)
// https://github.com/m5stack/M5Unit-ENV を元に移植しています。
// 詳細は THIRD_PARTY_NOTICES.md を参照してください。
#pragma once
#include <stdint.h>

namespace env3math {

// ----- SHT30 -----
// CRC-8 (多項式 0x31, 初期値 0xFF)
inline uint8_t crc8(const uint8_t* d, int n) {
  uint8_t crc = 0xFF;
  for (int i = 0; i < n; i++) {
    crc ^= d[i];
    for (int b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

// ----- QMP6988 -----
struct QmpCalib {
  int32_t a0, b00, a1, a2;
  int64_t bt1, bt2, bp1, b11, bp2, b12, b21, bp3;
};

inline int16_t s16(uint8_t hi, uint8_t lo) {
  return (int16_t)(((uint16_t)hi << 8) | lo);
}

// 20ビットの値を符号つき32ビットに拡張
inline int32_t signExtend20(uint32_t v) {
  return (int32_t)(v << 12) >> 12;
}

// 0xA0 から読み出した25バイトの補正データを係数に変換する
inline void qmpDecodeCalib(const uint8_t* d, QmpCalib& k) {
  const int32_t coe_a0  = signExtend20(((uint32_t)d[18] << 12) | ((uint32_t)d[19] << 4) | (d[24] & 0x0f));
  const int16_t coe_a1  = s16(d[20], d[21]);
  const int16_t coe_a2  = s16(d[22], d[23]);
  const int32_t coe_b00 = signExtend20(((uint32_t)d[0] << 12) | ((uint32_t)d[1] << 4) | ((d[24] & 0xf0) >> 4));
  const int16_t coe_bt1 = s16(d[2], d[3]);
  const int16_t coe_bt2 = s16(d[4], d[5]);
  const int16_t coe_bp1 = s16(d[6], d[7]);
  const int16_t coe_b11 = s16(d[8], d[9]);
  const int16_t coe_bp2 = s16(d[10], d[11]);
  const int16_t coe_b12 = s16(d[12], d[13]);
  const int16_t coe_b21 = s16(d[14], d[15]);
  const int16_t coe_bp3 = s16(d[16], d[17]);

  k.a0  = coe_a0;
  k.b00 = coe_b00;
  k.a1  = (int32_t)(3608LL * (int64_t)coe_a1 - 1731677965LL);
  k.a2  = (int32_t)(16889LL * (int64_t)coe_a2 - 87619360LL);
  k.bt1 = 2982LL * (int64_t)coe_bt1 + 107370906LL;
  k.bt2 = 329854LL * (int64_t)coe_bt2 + 108083093LL;
  k.bp1 = 19923LL * (int64_t)coe_bp1 + 1133836764LL;
  k.b11 = 2406LL * (int64_t)coe_b11 + 118215883LL;
  k.bp2 = 3079LL * (int64_t)coe_bp2 - 181579595LL;
  k.b12 = 6846LL * (int64_t)coe_b12 + 85590281LL;
  k.b21 = 13836LL * (int64_t)coe_b21 + 79333336LL;
  k.bp3 = 2915LL * (int64_t)coe_bp3 + 157155561LL;
}

// 温度の生値(24bit - 2^23)から温度値(1/256 ℃単位)へ
inline int16_t qmpConvTemp(const QmpCalib& k, int32_t dt) {
  int64_t wk1 = (int64_t)k.a1 * (int64_t)dt;
  int64_t wk2 = ((int64_t)k.a2 * (int64_t)dt) >> 14;
  wk2 = (wk2 * (int64_t)dt) >> 10;
  wk2 = ((wk1 + wk2) / 32767) >> 19;
  return (int16_t)((k.a0 + wk2) >> 4);
}

// 気圧の生値(24bit - 2^23)と温度値から気圧(1/16 Pa単位)へ
inline int32_t qmpConvPress(const QmpCalib& k, int32_t dp, int16_t tx) {
  int64_t wk1, wk2, wk3;
  wk1 = (k.bt1 * (int64_t)tx);
  wk2 = (k.bp1 * (int64_t)dp) >> 5;
  wk1 += wk2;
  wk2 = (k.bt2 * (int64_t)tx) >> 1;
  wk2 = (wk2 * (int64_t)tx) >> 8;
  wk3 = wk2;
  wk2 = (k.b11 * (int64_t)tx) >> 4;
  wk2 = (wk2 * (int64_t)dp) >> 1;
  wk3 += wk2;
  wk2 = (k.bp2 * (int64_t)dp) >> 13;
  wk2 = (wk2 * (int64_t)dp) >> 1;
  wk3 += wk2;
  wk1 += wk3 >> 14;
  wk2 = (k.b12 * (int64_t)tx);
  wk2 = (wk2 * (int64_t)tx) >> 22;
  wk2 = (wk2 * (int64_t)dp) >> 1;
  wk3 = wk2;
  wk2 = (k.b21 * (int64_t)tx) >> 6;
  wk2 = (wk2 * (int64_t)dp) >> 23;
  wk2 = (wk2 * (int64_t)dp) >> 1;
  wk3 += wk2;
  wk2 = (k.bp3 * (int64_t)dp) >> 12;
  wk2 = (wk2 * (int64_t)dp) >> 23;
  wk2 = (wk2 * (int64_t)dp);
  wk3 += wk2;
  wk1 += wk3 >> 15;
  wk1 /= 32767LL;
  wk1 >>= 11;
  wk1 += k.b00;
  return (int32_t)wk1;
}

}  // namespace env3math
