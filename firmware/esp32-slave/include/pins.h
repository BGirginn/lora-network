#pragma once 

//! SPI bağlantıları tüm lora cihazları arasında ortaktır

constexpr int SPI_SCK = 18;
constexpr int SPI_MOSI = 23;
constexpr int SPI_MISO = 19;

//! Cihaza özel bağlantılar

constexpr int SLAVE1_CS = 5;
constexpr int SLAVE1_RST = 14;
constexpr int SLAVE1_DIO0 = 26;
