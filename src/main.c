/*
 * M5StickC Plus2 - LVGL Benchmark Demo
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>
#include <lvgl.h>
#include <lvgl_mem.h>
#include <lvgl_zephyr.h>
#include <lv_demos.h>

LOG_MODULE_REGISTER(app, LOG_LEVEL_INF);

/* GPIO specs for power hold and backlight */
#define POWER_HOLD_NODE DT_NODELABEL(power_hold_pin)
#define BACKLIGHT_NODE  DT_NODELABEL(backlight_pin)

static const struct gpio_dt_spec power_hold = GPIO_DT_SPEC_GET(POWER_HOLD_NODE, gpios);
static const struct gpio_dt_spec backlight = GPIO_DT_SPEC_GET(BACKLIGHT_NODE, gpios);

/* Early power hold init via SYS_INIT — keeps M5StickC Plus2 powered on */
static int power_hold_init(void)
{
	if (!gpio_is_ready_dt(&power_hold)) {
		LOG_ERR("Power hold GPIO not ready");
		return -ENODEV;
	}

	gpio_pin_configure_dt(&power_hold, GPIO_OUTPUT_ACTIVE);
	LOG_INF("Power hold GPIO4 activated");
	return 0;
}

SYS_INIT(power_hold_init, POST_KERNEL, 50);

int main(void)
{
	const struct device *display_dev = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));

	if (!device_is_ready(display_dev)) {
		LOG_ERR("Display not ready");
		return 0;
	}

	/* Turn on backlight (GPIO27, active-low) */
	if (gpio_is_ready_dt(&backlight)) {
		gpio_pin_configure_dt(&backlight, GPIO_OUTPUT_ACTIVE);
		LOG_INF("Backlight on (GPIO27)");
	} else {
		LOG_WRN("Backlight GPIO not ready");
	}

	/* Start LVGL benchmark demo */
	lvgl_lock();
	lv_demo_benchmark();
	lv_timer_handler();
	lvgl_unlock();

	display_blanking_off(display_dev);

	LOG_INF("LVGL Benchmark demo started");

	while (1) {
		uint32_t sleep_ms;

		lvgl_lock();
		sleep_ms = lv_timer_handler();
		lvgl_unlock();

		k_msleep(MIN(sleep_ms, INT32_MAX));
	}

	return 0;
}
