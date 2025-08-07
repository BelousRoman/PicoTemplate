#ifndef _MSP3223_PINOUT_H
#define _MSP3223_PINOUT_H

#include "pico/mutex.h"

#include "hardware/spi.h"
#include "hardware/i2c.h"
#include "hardware/pio.h"

#include "spi.pio.h"
#include "pio_spi.h"

#ifdef PICO_FREERTOS_BUILD
#include "FreeRTOS.h"
#include "queue.h"
#endif

#ifdef PICO_FAT_BUILD
#include "hw_config.h"
#endif

#ifdef PICO_FAT_BUILD
#define FS_NAME                     "sd0"
#endif

#define SPI_INST                    spi0        /* default SPI instance used */
#define PIO_INST                    pio0        /* default PIO instance used */
#define I2C_INST                    i2c0        /* default I2C instance used */

#define ILI9341_FREQ                30000000    /* In HZ */

#define PWM_FREQ                    1000        /* In HZ */
#define PWM_DUTY                    50          /* In % */

#define I2C_FREQ                    10000       /* In HZ*/

/* Set pins for MSP3223 display module */
#define SPI_SCK	                    2
#define SPI_TX	                    3
#define SPI_RX	                    4

#define LCD_CS	                    5
#define LCD_RST	                    6
#define LCD_RS	                    7
#define LED_PWM 	                8

#define SD_CS	                    9

#define CTP_RST	                    10
#define CTP_INT	                    11
#define CTP_SDA	                    12
#define CTP_SCL	                    13

/* Control pins definitions */
#define CS_ACTIVE                   0
#define CS_PASSIVE                  1

#define RST_RESET                   0
#define RST_IDLE                    1

#define RS_COMMAND                  0
#define RS_DATA                     1

#define MSP3223_ILI9341_DFL         (1 << 0)
#define MSP3223_FT6336_DFL          (1 << 1)
#ifdef PICO_FAT_BUILD
    #define MSP3223_SD_DFL          (1 << 2)
#endif
#define MSP3223_PINOUT_DFL          (1 << 3)
#define MSP3223_DIMS_DFL            (1 << 4)

enum display_orientation_t {
    TOP_LEFT_PORTRAIT = 1,
    TOP_LEFT_LANDSCAPE,
    TOP_RIGHT_PORTRAIT,
    TOP_RIGHT_LANDSCAPE,
    BOTTOM_LEFT_PORTRAIT,
    BOTTOM_LEFT_LANDSCAPE,
    BOTTOM_RIGHT_PORTRAIT,
    BOTTOM_RIGHT_LANDSCAPE
};

enum display_mode_t {
    MODE_NONE = 0,
    MODE_SPI,
#ifdef _PIO_SPI_H
    MODE_PIO,
    MODE_PIO_SPI,
#endif
};

#if 0
struct MSP3223 {
#ifdef _PIO_SPI_H
    pio_spi_inst_t pio_spi;
#endif
    spi_inst_t *spi;
    uint32_t spi_freq;
    uint32_t pwm_freq;
    uint8_t pwm_duty;
    i2c_inst_t *i2c;
    uint32_t i2c_freq;
    uint8_t spi_sck;
    uint8_t spi_tx;
    uint8_t spi_rx;
    uint8_t lcd_cs;
    uint8_t lcd_rst;
    uint8_t lcd_rs;
    uint8_t lcd_led;
#ifdef PICO_FAT_BUILD
    uint8_t sd_cs;
    sd_card_t sd;
#endif
    uint8_t ctp_scl;
    uint8_t ctp_sda;
    uint8_t ctp_int;
    uint8_t ctp_rst;
    uint8_t orientation;
    uint16_t width;
    uint16_t height;
#ifndef PICO_LVGL_BUILD
    uint16_t tp_x1;
    uint16_t tp_y1;
    uint16_t tp_x2;
    uint16_t tp_y2;
#endif
};
#endif

#define REFACTORED_MSP
#ifdef REFACTORED_MSP 
struct pwm_t {
    uint32_t frequency;
    uint8_t duty;
    int8_t pin;
};

struct msp3223_pinout_t {
    int8_t spi_sck;
    int8_t spi_tx;
    int8_t spi_rx;
    int8_t lcd_cs;
    int8_t lcd_rst;
    int8_t lcd_rs;
    struct pwm_t led;
    int8_t sd_cs;
    int8_t ctp_scl;
    int8_t ctp_sda;
    int8_t ctp_int;
    int8_t ctp_rst;
};

struct msp3223_dimensions_t {
    enum display_orientation_t orientation;
    uint16_t width;
    uint16_t height;
};

struct ili9341_t {
    union {
#ifdef _PIO_SPI_H
        pio_spi_inst_t pio;
#endif
        spi_inst_t *spi;
    };
    uint32_t frequency;
    enum display_mode_t mode;
};

struct ft6336_t {
    i2c_inst_t *i2c;
    uint32_t frequency;
#ifndef PICO_LVGL_BUILD
    uint16_t tp_x1;
    uint16_t tp_y1;
    uint16_t tp_x2;
    uint16_t tp_y2;
#endif
};

struct msp3223_t {
    struct ili9341_t ili9341;
    struct ft6336_t ft6336;
#ifdef PICO_FAT_BUILD
    sd_card_t sd;
#endif
    struct msp3223_pinout_t pins;
    struct msp3223_dimensions_t dims;
};
#endif

#endif /* _MSP3223_PINOUT_H */