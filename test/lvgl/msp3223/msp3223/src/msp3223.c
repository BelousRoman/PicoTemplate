#include "msp3223.h"

void msp3223_init_spi(struct ili9341_t *ili9341, struct msp3223_pinout_t *pinout) {
    if (ili9341->mode != MODE_SPI 
#ifdef _PIO_SPI_H
        && ili9341->mode != MODE_PIO_SPI
#endif
        )
        return;

    spi_init(ili9341->spi, ili9341->frequency);

    // Assign SPI functions to the default SPI pins
    gpio_set_function (pinout->spi_sck, GPIO_FUNC_SPI);
    gpio_set_function (pinout->spi_tx, GPIO_FUNC_SPI);
    gpio_set_function (pinout->spi_rx, GPIO_FUNC_SPI);
}

#ifdef _PIO_SPI_H
void msp3223_init_pio(struct ili9341_t *ili9341, struct msp3223_pinout_t *pinout) {
    if (ili9341->mode != MODE_PIO && ili9341->mode != MODE_PIO_SPI)
        return;
    
    uint32_t sys_freq = clock_get_hz(clk_sys); // typically 125'000'000 Hz
	float clkdiv = (sys_freq / 1000000);  // let's arbitrarily choose to run pwm clock at 1MHz
    clkdiv = (sys_freq / ili9341->frequency);  // let's arbitrarily choose to run pwm clock at 1MHz
    uint offset = pio_add_program(ili9341->pio.pio, &spi_cpha0_program);

    pio_spi_init(ili9341->pio.pio,
                ili9341->pio.sm,
                offset,
                8,       // 8 bits per SPI frame
                clkdiv,  // 1 MHz @ 125 clk_sys
                false,   // CPHA = 0
                false,   // CPOL = 0
                pinout->spi_sck,
                pinout->spi_tx,
                pinout->spi_rx
    );
}
#endif

// TODO: Save in structure pwm_chan, pwm_slice, pwm_level, mb also top
void msp3223_init_pwm(struct pwm_t* pwm) {
    uint pwm_chan;
    
    if ((pwm->pin % 2) == 0) {
        pwm_chan = PWM_CHAN_A;
    } else {
        pwm_chan = PWM_CHAN_B;
    }

	gpio_set_function(pwm->pin, GPIO_FUNC_PWM); // alloc GPIO to the PWM
	uint pwm_slice = pwm_gpio_to_slice_num(pwm->pin); // get PWM slice

	// set frequency
	// determine top given Hz - assumes free-running counter rather than phase-correct
	uint32_t sys_freq = clock_get_hz(clk_sys); // typically 125'000'000 Hz
	float clkdiv = (sys_freq / 1000000);
	pwm_set_clkdiv(pwm_slice, clkdiv); // pwm clock should now be running at 1MHz
	uint32_t top = (1000000/pwm->frequency - 1); // TOP is u16 has a max of 65535, being 65536 cycles
	pwm_set_wrap(pwm_slice, top);

	// set duty cycle
	uint16_t pwm_level = (top+1) * pwm->duty / 100 -1; // calculate channel level from given duty cycle in %
	pwm_set_chan_level(pwm_slice, pwm_chan, pwm_level); 
	
	pwm_set_enabled(pwm_slice, true); // Enable PWM
}

void msp3223_init_i2c(struct ft6336_t *ft6336, struct msp3223_pinout_t *pinout) {
    i2c_init(ft6336->i2c, ft6336->frequency);
    // i2c_set_slave_mode(i2c, false, 0);
    gpio_pull_up(pinout->ctp_scl);
    gpio_pull_up(pinout->ctp_sda);
    gpio_set_function(pinout->ctp_scl, GPIO_FUNC_I2C);
    gpio_set_function(pinout->ctp_sda, GPIO_FUNC_I2C);
}

bool msp3223_default_struct(struct msp3223_t * msp3223, int flag) {
    // bool ret = false;
    if (!msp3223)
        return false;

    if (flag & MSP3223_ILI9341_DFL) {
        struct ili9341_t *ili9341 = &msp3223->ili9341;
        if (ili9341->mode != MODE_NONE) {
            switch (ili9341->mode) {
#ifdef _PIO_SPI_H
                case MODE_PIO:
                    ili9341->pio.pio = PIO_INST;
                    ili9341->pio.sm = 0;
                break;
#endif
                case MODE_SPI:
                    ili9341->spi = SPI_INST;
                break;
                default:
                    ili9341->mode = MODE_NONE;
                break;
            }
            ili9341->frequency = ILI9341_FREQ;
        }
    }
    if (flag & MSP3223_FT6336_DFL) {
        struct ft6336_t *ft6336 = &msp3223->ft6336;
        ft6336->i2c = I2C_INST;
		ft6336->frequency = I2C_FREQ;
    }
#ifdef PICO_FAT_BUILD
    if (flag & MSP3223_SD_DFL) {
        /* Add initialization for SD module, either spi and pio*/
    }
#endif
    if (flag & MSP3223_PINOUT_DFL) {
        struct msp3223_pinout_t *pins = &msp3223->pins;
        pins->spi_sck = SPI_SCK;
        pins->spi_tx = SPI_TX;
        pins->spi_rx = SPI_RX;
        pins->lcd_cs = LCD_CS;
        pins->lcd_rst = LCD_RST;
        pins->lcd_rs = LCD_RS;
        pins->led.pin = LED_PWM;
        pins->led.frequency = PWM_FREQ;
        pins->led.duty = PWM_DUTY;
        pins->sd_cs = SD_CS;
        pins->ctp_scl = CTP_SCL;
        pins->ctp_sda = CTP_SDA;
        pins->ctp_int = CTP_INT;
        pins->ctp_rst = CTP_RST;
    }
    return true;
}

bool msp3223_init(struct msp3223_t *msp3223) {
    if (!msp3223)
        return false;

#ifndef _PIO_SPI_H
    msp3223_init_spi(&msp3223->ili9341, &msp3223->pins);
#else
    msp3223_init_pio(&msp3223->ili9341, &msp3223->pins);
#endif
    msp3223_init_pwm(&msp3223->pins.led);
    msp3223_init_i2c(&msp3223->ft6336, &msp3223->pins);

    if (!ili9341_init(&msp3223->ili9341, &msp3223->pins, &msp3223->dims))
        return false;
    
    if (!ft6336_init(&msp3223->ft6336, &msp3223->pins, &msp3223->dims))
        return false;

#ifdef PICO_FAT_BUILD
    // if (!sd_init(display))
    //     return false;
#endif

    msp3223_set_orientation(&msp3223->dims);

    return true;
}

bool msp3223_set_orientation(struct msp3223_dimensions_t *dims) {
    switch (dims->orientation) {
        case TOP_LEFT_PORTRAIT:
            dims->width = DISPLAY_DIM_B;
            dims->height = DISPLAY_DIM_A;
        break;
        case TOP_LEFT_LANDSCAPE:
            dims->width = DISPLAY_DIM_A;
            dims->height = DISPLAY_DIM_B;
        break;
        case TOP_RIGHT_PORTRAIT:
            dims->width = DISPLAY_DIM_B;
            dims->height = DISPLAY_DIM_A;
        break;
        case TOP_RIGHT_LANDSCAPE:
            dims->width = DISPLAY_DIM_A;
            dims->height = DISPLAY_DIM_B;
        break;
        case BOTTOM_LEFT_PORTRAIT:
            dims->width = DISPLAY_DIM_B;
            dims->height = DISPLAY_DIM_A;
        break;
        case BOTTOM_LEFT_LANDSCAPE:
            dims->width = DISPLAY_DIM_A;
            dims->height = DISPLAY_DIM_B;
        break;
        case BOTTOM_RIGHT_PORTRAIT:
            dims->width = DISPLAY_DIM_B;
            dims->height = DISPLAY_DIM_A;
        break;
        case BOTTOM_RIGHT_LANDSCAPE:
            dims->width = DISPLAY_DIM_A;
            dims->height = DISPLAY_DIM_B;
        break;
        /*
        case TOP_LEFT_LANDSCAPE:
        case TOP_RIGHT_LANDSCAPE:
        case BOTTOM_LEFT_LANDSCAPE:
        case BOTTOM_RIGHT_LANDSCAPE:
            dims->width = DISPLAY_DIM_A;
            dims->height = DISPLAY_DIM_B;
        break;
        case TOP_LEFT_PORTRAIT:
        case TOP_RIGHT_PORTRAIT:
        case BOTTOM_LEFT_PORTRAIT:
        case BOTTOM_RIGHT_PORTRAIT:
            dims->width = DISPLAY_DIM_B;
            dims->height = DISPLAY_DIM_A;
        break;
        */

        default:
            return false;
    }
    ili9341_set_orientation(dims->orientation);
    return true;
}
