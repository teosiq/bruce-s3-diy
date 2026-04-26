#ifndef Pins_Arduino_h
#define Pins_Arduino_h

#include "soc/soc_caps.h"
#include <stdint.h>

#define USB_VID 0x303a
#define USB_PID 0x1001

// Serial over USB / default UART aliases
#define SERIAL_TX 43
#define SERIAL_RX 44
static const uint8_t TX = SERIAL_TX;
static const uint8_t RX = SERIAL_RX;
#define TX1 TX
#define RX1 RX

// BadUSB
#define USB_as_HID 1

// Optional I2C/Grove (not used now, just keep free defaults)
#define GROVE_SDA 1
#define GROVE_SCL 2
static const uint8_t SDA = GROVE_SDA;
static const uint8_t SCL = GROVE_SCL;

// Main shared SPI bus
#define SPI_SCK_PIN 18
#define SPI_MOSI_PIN 17
#define SPI_MISO_PIN 14

// Generic SS pin for the SPI bus
// Here we reuse TFT CS because Bruce expects SS to exist and be valid
#define SPI_SS_PIN 15

static const uint8_t SS   = SPI_SS_PIN;
static const uint8_t MOSI = SPI_MOSI_PIN;
static const uint8_t MISO = SPI_MISO_PIN;
static const uint8_t SCK  = SPI_SCK_PIN;

// Buttons / 5-way joystick
#define BTN_ALIAS "\"OK\""
#define HAS_5_BUTTONS
#define SEL_BTN 38
#define UP_BTN 47
#define DW_BTN 48
#define R_BTN 39
#define L_BTN 40
#define BTN_ACT LOW

// No dedicated ESC button on your hardware.
// We emulate ESC by long-press on SEL_BTN in interface.cpp
#define ESC_BTN SEL_BTN

#define TXLED -1
#define LED_ON HIGH
#define LED_OFF LOW

// CC1101
#define USE_CC1101_VIA_SPI
#define CC1101_GDO0_PIN 41
#define CC1101_SS_PIN 20
#define CC1101_MOSI_PIN SPI_MOSI_PIN
#define CC1101_SCK_PIN  SPI_SCK_PIN
#define CC1101_MISO_PIN SPI_MISO_PIN
// #define CC1101_GDO2_PIN 42

// NRF24
#define USE_NRF24_VIA_SPI
#define NRF24_CE_PIN   19
#define NRF24_SS_PIN   21
#define NRF24_MOSI_PIN SPI_MOSI_PIN
#define NRF24_SCK_PIN  SPI_SCK_PIN
#define NRF24_MISO_PIN SPI_MISO_PIN

// Font sizes
#define FP 1
#define FM 2
#define FG 3

// Display: ST7789 170x320 over SPI
#define HAS_SCREEN 1
#define ROTATION 1
#define MINBRIGHT (uint8_t)1

#define USER_SETUP_LOADED 1
#define USE_HSPI_PORT 1
#define ST7789_DRIVER 1

// Most 1.9" ST7789 170x320 modules compatible with Bruce/Reaper work with this.
#define TFT_RGB_ORDER 0

#define TFT_WIDTH 170
#define TFT_HEIGHT 320
#define TFT_BACKLIGHT_ON 1

#define TFT_BL   16
#define TFT_RST  4
#define TFT_DC   5
#define TFT_CS   15

#define TFT_MISO SPI_MISO_PIN
#define TFT_MOSI SPI_MOSI_PIN
#define TFT_SCLK SPI_SCK_PIN

#define TOUCH_CS -1
#define SMOOTH_FONT 1

#define SPI_FREQUENCY      40000000
#define SPI_READ_FREQUENCY 20000000

// SD card on the same SPI bus
#define SDCARD_CS   13
#define SDCARD_SCK  SPI_SCK_PIN
#define SDCARD_MISO SPI_MISO_PIN
#define SDCARD_MOSI SPI_MOSI_PIN

#endif /* Pins_Arduino_h */