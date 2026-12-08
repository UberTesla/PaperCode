#pragma once

#include <Arduino.h>

// Shared I2C Bus (PCA9535, TPS651851, GT911, BQ27220, BQ25896, PCF8563)
#define PIN_I2C_SDA           39
#define PIN_I2C_SCL           40
#define I2C_CLOCK_HZ          400000

// I2C Peripheral 7-bit Addresses
#define ADDR_PCA9535          0x20
#define ADDR_PCF8563          0x51
#define ADDR_BQ27220          0x55
#define ADDR_GT911_PRIMARY    0x5D
#define ADDR_GT911_ALT        0x14
#define ADDR_TPS65185         0x68
#define ADDR_BQ25896          0x6B

// PCA9535 Expander Pins (0-7: IO0_x, 8-15: IO1_x)
#define PIN_PCA_LORA_EN       0    // IO0_0: LoRa/GPS 3.3V rail
#define PIN_PCA_BTN_S3        10   // IO1_2: On-board function button S3
#define PIN_PCA9535_INT       38

// FastEPD Panel Selection for T5-4.7 E-Paper S3 Pro (PCA9535 + TPS651851)
#define EPD_PANEL_TYPE        BB_PANEL_EPDIY_V7
#define EPD_BUS_SPEED_HZ      26666666

// Frontlight / Backlight (PT4103B23F EN, PWM <= 1 kHz)
#define PIN_BL_EN             11
#define BL_PWM_FREQ_HZ        1000
#define BL_PWM_CHANNEL        0
#define BL_PWM_RES_BITS       8

// GT911 Capacitive Touch
#define PIN_TOUCH_INT         3
#define PIN_TOUCH_RST         9

// Shared SPI Bus (MicroSD + LoRa SX1262)
#define PIN_SPI_MISO          21
#define PIN_SPI_MOSI          13
#define PIN_SPI_SCLK          14
#define PIN_SD_CS             12
#define PIN_LORA_CS           46
#define SD_SPI_FREQ_HZ        20000000
#define SD_SPI_INIT_FREQ_HZ   4000000
#define SD_SPI_FALLBACK_FREQ_HZ 1000000
#define SD_SPI_SETTLE_MS      20
#define SD_SPI_RETRY_COUNT    2

// Physical Boot Button (Direct MCU GPIO, active LOW)
#define PIN_BTN_BOOT          0

// BQ27220 Fuel Gauge Standard Commands
#define BQ27220_REG_VOLT_MV   0x08
#define BQ27220_REG_STATUS    0x0A
#define BQ27220_REG_CURRENT_MA 0x0C
#define BQ27220_REG_SOC_PCT   0x2C
#define BQ27220_STATUS_DSG    0x0001
#define BQ27220_STATUS_FC     0x0200
#define BATT_MIN_VALID_MV     2500
#define BATT_MAX_VALID_MV     4600
#define BATT_CHARGING_MA_THRESH 20

// BQ25896 Charger IC Status Register
#define BQ25896_REG_SYS_STATUS 0x0B
#define BQ25896_CHRG_STAT_MASK 0x18
#define BQ25896_CHRG_STAT_SHIFT 3
#define BQ25896_CHRG_PRE      1
#define BQ25896_CHRG_FAST     2
#define BQ25896_CHRG_DONE     3
#define BQ25896_PG_STAT_MASK  0x04
