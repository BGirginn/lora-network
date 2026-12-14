#pragma once
#include <stdint.h>

//* 0x80 yaparsan yazma moduna geçirirsin

constexpr uint8_t REG_OP_MODE = 0x01; // Çalışma modu registeri: FSK/OOK, LoRa, Sleep, Standby, TX ve RX modlarını belirler. 
constexpr uint8_t REG_FRF_MSB = 0x06; // Frekans registeri: 24 bitlik frekans değerinin en yüksek 8 bitini tutar (23-16).
constexpr uint8_t REG_FRF_MID = 0x07; // Frekans registeri: 24 bitlik frekans değerinin ortadaki 8 bitini tutar (15-8).
constexpr uint8_t REG_FRF_LSB = 0x08; // Frekans registeri: 24 bitlik frekans değerinin en düşük 8 bitini tutar (7-0).
constexpr uint8_t REG_VERSION = 0x42; // Çipin sürüm bilgisini tutan, sadece okunabilir register. Beklenen değer 0x12.

// Çalışma modu değerleri

constexpr uint8_t MODE_FSK_STANDBY = 0x09;
constexpr uint8_t MODE_FSK_SLEEP   = 0x08;
constexpr uint8_t MODE_LORA_SLEEP  = 0x88;
constexpr uint8_t MODE_LORA_STANDBY = 0x89;
