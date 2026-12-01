
#pragma once

// Dad's Daily Briefing
// Hardware: ESP32-2432S028R

#define USER_SETUP_INFO "Dads Daily Briefing CYD"

// Working display driver
#define ILI9341_2_DRIVER

// Verified color configuration
#define TFT_RGB_ORDER TFT_BGR
#define TFT_INVERSION_ON

// Native display resolution
#define TFT_WIDTH 240
#define TFT_HEIGHT 320

// Display SPI connections
#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST -1

// Backlight
#define TFT_BL 21
#define TFT_BACKLIGHT_ON HIGH

// Fonts
#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6

// SPI speeds
#define SPI_FREQUENCY 40000000
#define SPI_READ_FREQUENCY 16000000
#define SPI_TOUCH_FREQUENCY 2500000
