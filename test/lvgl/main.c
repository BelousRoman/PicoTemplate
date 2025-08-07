#include "pico/stdlib.h"

#ifdef CYW43_WL_GPIO_LED_PIN
#include "pico/cyw43_arch.h"
#endif // CYW43_WL_GPIO_LED_PIN

#include "pico/bootrom.h"
#include "hardware/spi.h"

#ifdef PICO_FREERTOS_BUILD
	#include "FreeRTOS.h"
	#include "task.h"
	#include "queue.h"
#endif // PICO_FREERTOS_BUILD

#ifdef PICO_FREERTOS_FAT_BUILD
	#include "ff_headers.h"
	#include "ff_sddisk.h"
	#include "ff_stdio.h"
	#include "ff_utils.h"

	#include "hw_config.h"
#endif // PICO_FREERTOS_FAT_BUILD

#include "lvgl.h"
#include "msp3223.h"

#ifndef TEMPLATE_STR
#define TEMPLATE_STR    "No template string provided"
#endif // TEMPLATE_STR

struct msp3223_t msp3223 = {
	.ili9341 = {
#ifdef _PIO_SPI_H
		.mode = MODE_PIO,
#else
		.mode = MODE_SPI,
#endif
	},
#ifdef PICO_FAT_BUILD
	.sd = {
		// "device_name" is arbitrary:
		.device_name = FS_NAME,
		// "mount_point" must be a directory off the file system's root directory and must be an absolute path:
		.mount_point = "/"FS_NAME,
		.type = SD_IF_SPI,
		.spi_if_p = &(sd_spi_if_t){  // Pointer to the SPI interface driving this card
			.spi = &(spi_t){  // Pointer to the SPI driving this card
				.hw_inst = SPI_INST,  // RP2040 SPI component
				.sck_gpio = SPI_SCK,
				.mosi_gpio = SPI_TX,
				.miso_gpio = SPI_RX,
				.baud_rate = 12 * 1000 * 1000,  // Actual frequency: 10416666.
				.mutex = NULL,
			},
    		.ss_gpio = SD_CS  // The SPI slave select GPIO for this SD card
		}
	},
#endif
	.dims = {
		.orientation = TOP_RIGHT_LANDSCAPE
	}
};

lv_draw_buf_t *buf1 = NULL;
lv_draw_buf_t *buf2 = NULL;

lv_obj_t *label1 = NULL;

static void slider_event_cb(lv_event_t * e)
{
    lv_obj_t * slider = lv_event_get_target(e);
	lv_obj_t *label = lv_event_get_user_data(e);

    /*Refresh the text*/
    lv_label_set_text_fmt(label, "%"LV_PRId32, lv_slider_get_value(slider));
    lv_obj_align_to(label, slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);    /*Align top of the slider*/
}

void flush_screen_cb(lv_display_t *display, const lv_area_t *area, uint8_t *buf)
{
	if (gpio_get(msp3223.pins.sd_cs) != 1)
		return;

	ili9341_set_window(area->x1, area->y1, area->x2, area->y2);

	// ideally use by hardware
	lv_draw_sw_rgb565_swap(buf, DISPLAY_DIM_A * DISPLAY_DIM_B / 10);
	uint32_t len = (area->x2 - area->x1 + 1) * (area->y2 - area->y1 + 1) * 2;

	ili9341_send_command_w_data(MEM_WRITE, buf, len);

    /* Inform LVGL that flushing is complete so buffer can be modified again. */
    lv_display_flush_ready(display);
}

void touch_read(lv_indev_t *indev, lv_indev_data_t *data)
{
	if (gpio_get(msp3223.pins.ctp_int) == 0 && ft6336_read_register(FT6336U_TD_STATUS) > 0)
	{
		ft6336_read_one_touch((uint16_t *)&data->point.x, (uint16_t *)&data->point.y);

		data->state = LV_INDEV_STATE_PRESSED;

		lv_label_set_text_fmt(label1, "%d;%d (x;y)", data->point.x, data->point.y);
    	lv_obj_align(label1, LV_ALIGN_TOP_MID, 0, 0);
	} else {
		data->state = LV_INDEV_STATE_RELEASED;
	}
}

void init_gui() {
	lv_obj_t *scr = lv_scr_act();  // Get the current screen
	lv_obj_set_style_bg_color(scr, lv_color_make(0xFF, 0xFF, 0xFF), LV_PART_MAIN);
	lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, LV_PART_MAIN); // Make it fully opaque

    lv_obj_t *btn1 = lv_btn_create(scr);
    lv_obj_set_size(btn1, 200, 50);
    lv_obj_align(btn1, LV_ALIGN_CENTER, 0, 0);

	label1 = lv_label_create(scr);
    lv_label_set_text(label1, "0:0");
    lv_obj_align(label1, LV_ALIGN_TOP_MID, 0, 0);

	lv_obj_t * slider = lv_slider_create(scr);
    lv_obj_set_width(slider, 200);
	lv_obj_align_to(slider, btn1, LV_ALIGN_OUT_BOTTOM_MID, 0, 20);

    lv_obj_t *label2 = lv_label_create(scr);
    lv_label_set_text(label2, "0");
    lv_obj_align_to(label2, slider, LV_ALIGN_OUT_BOTTOM_MID, 0, 10);

    lv_obj_add_event_cb(slider, slider_event_cb, LV_EVENT_VALUE_CHANGED, label2);     /*Assign an event function*/
}

void lvgl_task(void *args) 
{
	// display_init(&msp3223);
	msp3223_default_init(&msp3223);

	// SemaphoreHandle_t mutex_inst = xSemaphoreCreateMutex();
	// mutex_inst = mutex_inst;

	// TaskHandle_t mutex_ret = xSemaphoreGetMutexHolder(mutex_inst);
	// printf("%d - %d\n", xTaskGetCurrentTaskHandle(), mutex_ret);
	// xSemaphoreTake(mutex_inst, pdMS_TO_TICKS(1000));
	// mutex_ret = xSemaphoreGetMutexHolder(mutex_inst);
	// printf("%d - %d\n", xTaskGetCurrentTaskHandle(), mutex_ret);

	lv_init();

	lv_tick_set_cb(xTaskGetTickCount); // or since_ms()

	/* Create a display */
	lv_display_t *display = lv_display_create(msp3223.dims.width, msp3223.dims.height);
	// lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
	// lv_disp_set_default(display);

    lv_display_set_flush_cb(display, flush_screen_cb);

	/* Set draw buffers for display */
    buf1 = lv_draw_buf_create(msp3223.dims.width, (msp3223.dims.height/10), LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
    buf2 = lv_draw_buf_create(msp3223.dims.width, (msp3223.dims.height/10), LV_COLOR_FORMAT_RGB565, LV_STRIDE_AUTO);
    lv_display_set_draw_buffers(display, buf1, buf2);
    lv_display_set_render_mode(display, LV_DISPLAY_RENDER_MODE_PARTIAL);

    lv_obj_t *screen = lv_obj_create(NULL);

	/* Create input device connected to Default Display. */
	lv_indev_t *indev;
	indev = lv_indev_create();
	if (indev != NULL)
	{
		lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    	lv_indev_set_read_cb(indev, touch_read);
		// lv_indev_set_mode(index, LV_INDEV_MODE_EVENT);
		// lv_indev_set_display(indev, display);
	}
	else
	{
		puts("Failed to create Input Device!");
	}

	lv_obj_t * cursor_obj = lv_image_create(screen);  /* Create image Widget for cursor. */
	lv_image_set_src(cursor_obj, LV_SYMBOL_BULLET);             /* Set image source. */
	lv_indev_set_cursor(indev, cursor_obj);

	init_gui();

    while (1) {
        uint32_t time_till_next = lv_timer_handler();
        vTaskDelay(pdMS_TO_TICKS(time_till_next));
    }

	vTaskDelete(NULL);
}

// void led_cs(uint gpio, __unused uint32_t events)
// {
// 	printf("LED CS\n");
// }

int main()
{
	stdio_init_all();
    
	puts(TEMPLATE_STR);

	// gpio_set_irq_enabled_with_callback(msp3223.lcd_cs, GPIO_IRQ_EDGE_FALL, true, led_cs); // GPIO_IRQ_LEVEL_LOW

#ifndef PICO_FREERTOS_BUILD
	reset_usb_boot(0, 0);
#endif

    xTaskCreate(lvgl_task, "lvgl_task", 16384, NULL, 1, NULL);    

    vTaskStartScheduler();

	panic("RTOS kernel is not running!"); // we shouldn't get here

	return 0;
}
