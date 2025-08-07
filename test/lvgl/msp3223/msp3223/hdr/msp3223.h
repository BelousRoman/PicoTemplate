#ifndef _DISPLAY_H
#define _DISPLAY_H

#include "hardware/spi.h"
#include "hardware/i2c.h"
#include "hardware/pio.h"

#include "spi.pio.h"

#include "msp3223_utils.h"
#include "pio_spi.h"
#include "ili9341.h"
#include "ft6336u.h"
#include "sd.h"

// #include "sd.h"

// int msp3223_orientation;
// uint16_t msp3223_width;
// uint16_t msp3223_height;

/* Initialize MSP3223-display with default structure */

#ifdef PICO_FAT_BUILD
#define msp3223_default_init(msp3223)   do { \
    msp3223_default_struct(msp3223, \
                            MSP3223_ILI9341_DFL | MSP3223_FT6336_DFL | \
                            MSP3223_SD_DFL | MSP3223_PINOUT_DFL); \
    msp3223_init(msp3223); \
} while(0)
#else
#define msp3223_default_init(msp3223)   do { \
    msp3223_default_struct(msp3223, MSP3223_ILI9341_DFL | \
                            MSP3223_FT6336_DFL | MSP3223_PINOUT_DFL); \
    msp3223_init(msp3223); \
} while(0)
#endif

void msp3223_init_spi(struct ili9341_t *, struct msp3223_pinout_t *);
#ifdef _PIO_SPI_H
void msp3223_init_pio(struct ili9341_t *, struct msp3223_pinout_t *);
#endif
void msp3223_init_pwm(struct pwm_t*);
void msp3223_init_i2c(struct ft6336_t *, struct msp3223_pinout_t *);

bool msp3223_default_struct(struct msp3223_t *, int);

bool msp3223_init(struct msp3223_t *);

bool msp3223_set_orientation(struct msp3223_dimensions_t *);

#endif /* _DISPLAY_H */