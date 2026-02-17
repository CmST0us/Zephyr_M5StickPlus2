/*
 * M5StickC Plus2 - Bouncing Balls Physics Simulation
 *
 * Simulates balls with gravity, wall bouncing, and ball-to-ball collision.
 * Uses MPU6886 accelerometer for real gravity direction when available.
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/display.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <string.h>

LOG_MODULE_REGISTER(balls, LOG_LEVEL_INF);

/* Display dimensions */
#define SCREEN_W 135
#define SCREEN_H 240
#define FB_SIZE  (SCREEN_W * SCREEN_H * 2) /* RGB565: 2 bytes per pixel */

/* Fixed-point arithmetic (Q16.16) */
#define FP_SHIFT 16
#define FP_ONE   (1 << FP_SHIFT)

typedef int32_t fp_t;

static inline fp_t fp_mul(fp_t a, fp_t b)
{
	return (fp_t)(((int64_t)a * b) >> FP_SHIFT);
}

static inline fp_t fp_from_int(int v)
{
	return v << FP_SHIFT;
}

static inline int fp_to_int(fp_t v)
{
	return v >> FP_SHIFT;
}

/* Physics parameters */
#define NUM_BALLS     15
#define BOUNCE_COEFF  ((fp_t)(FP_ONE * 3 / 4))    /* 0.75 restitution */
#define DAMPING       ((fp_t)(FP_ONE * 995 / 1000)) /* 0.995 air friction */
#define GRAVITY_SCALE ((fp_t)(FP_ONE / 5))         /* accel scale for constant gravity */

/* Ball state */
struct ball {
	fp_t x, y;
	fp_t vx, vy;
	int radius;
	uint16_t color;
};

static struct ball balls[NUM_BALLS];

/* Bright RGB565 color palette */
static const uint16_t palette[] = {
	0xF800, /* Red */
	0x07E0, /* Green */
	0x001F, /* Blue */
	0xFFE0, /* Yellow */
	0xF81F, /* Magenta */
	0x07FF, /* Cyan */
	0xFD20, /* Orange */
	0xAFE5, /* Teal */
	0xFBE0, /* Gold */
	0xF8B2, /* Pink */
};

/* Simple xorshift PRNG */
static uint32_t rng_state = 0xDEADBEEF;

static uint32_t rng(void)
{
	rng_state ^= rng_state << 13;
	rng_state ^= rng_state >> 17;
	rng_state ^= rng_state << 5;
	return rng_state;
}

static void init_balls(void)
{
	for (int i = 0; i < NUM_BALLS; i++) {
		struct ball *b = &balls[i];

		b->radius = 3 + (int)(rng() % 5); /* 3-7 pixels */
		b->x = fp_from_int(b->radius +
				    (int)(rng() % (SCREEN_W - 2 * b->radius)));
		b->y = fp_from_int(b->radius +
				    (int)(rng() % (SCREEN_H / 3)));
		b->vx = (fp_t)(rng() % FP_ONE) - FP_ONE / 2;
		b->vy = 0;
		b->color = palette[i % ARRAY_SIZE(palette)];
	}
}

static void update_physics(fp_t gx, fp_t gy)
{
	/* Apply gravity, damping, and move each ball */
	for (int i = 0; i < NUM_BALLS; i++) {
		struct ball *b = &balls[i];
		fp_t r = fp_from_int(b->radius);
		fp_t max_x = fp_from_int(SCREEN_W - 1) - r;
		fp_t max_y = fp_from_int(SCREEN_H - 1) - r;

		b->vx = fp_mul(b->vx + gx, DAMPING);
		b->vy = fp_mul(b->vy + gy, DAMPING);

		b->x += b->vx;
		b->y += b->vy;

		/* Bounce off walls */
		if (b->x < r) {
			b->x = r;
			b->vx = -fp_mul(b->vx, BOUNCE_COEFF);
		} else if (b->x > max_x) {
			b->x = max_x;
			b->vx = -fp_mul(b->vx, BOUNCE_COEFF);
		}

		if (b->y < r) {
			b->y = r;
			b->vy = -fp_mul(b->vy, BOUNCE_COEFF);
		} else if (b->y > max_y) {
			b->y = max_y;
			b->vy = -fp_mul(b->vy, BOUNCE_COEFF);
		}
	}

	/* Ball-to-ball collision (simple elastic) */
	for (int i = 0; i < NUM_BALLS; i++) {
		for (int j = i + 1; j < NUM_BALLS; j++) {
			struct ball *a = &balls[i];
			struct ball *b = &balls[j];
			fp_t dx = b->x - a->x;
			fp_t dy = b->y - a->y;
			int min_d = a->radius + b->radius;
			fp_t min_d_fp = fp_from_int(min_d);

			/* Quick reject */
			if (dx > min_d_fp || dx < -min_d_fp ||
			    dy > min_d_fp || dy < -min_d_fp) {
				continue;
			}

			fp_t dist2 = fp_mul(dx, dx) + fp_mul(dy, dy);
			fp_t min_d2 = fp_mul(min_d_fp, min_d_fp);

			if (dist2 > 0 && dist2 < min_d2) {
				/* Swap velocities along collision axis */
				fp_t tmp;

				tmp = a->vx; a->vx = b->vx; b->vx = tmp;
				tmp = a->vy; a->vy = b->vy; b->vy = tmp;

				/* Push apart to resolve overlap */
				fp_t sep = min_d_fp / 8;

				if (dx >= 0) {
					a->x -= sep;
					b->x += sep;
				} else {
					a->x += sep;
					b->x -= sep;
				}
				if (dy >= 0) {
					a->y -= sep;
					b->y += sep;
				} else {
					a->y += sep;
					b->y -= sep;
				}
			}
		}
	}
}

/* Draw filled circle into framebuffer */
static void draw_ball(uint16_t *fb, int cx, int cy, int r, uint16_t color)
{
	int r2 = r * r;

	for (int dy = -r; dy <= r; dy++) {
		int y = cy + dy;

		if (y < 0 || y >= SCREEN_H) {
			continue;
		}

		int dy2 = dy * dy;
		int dx_max = 0;

		while ((dx_max + 1) * (dx_max + 1) + dy2 <= r2) {
			dx_max++;
		}

		int x0 = cx - dx_max;
		int x1 = cx + dx_max;

		if (x0 < 0) {
			x0 = 0;
		}
		if (x1 >= SCREEN_W) {
			x1 = SCREEN_W - 1;
		}

		uint16_t *row = &fb[y * SCREEN_W];

		for (int x = x0; x <= x1; x++) {
			row[x] = color;
		}
	}
}

/* Draw a small highlight on each ball for 3D effect */
static void draw_highlight(uint16_t *fb, int cx, int cy, int r)
{
	int hx = cx - r / 3;
	int hy = cy - r / 3;

	if (hx >= 0 && hx < SCREEN_W && hy >= 0 && hy < SCREEN_H) {
		fb[hy * SCREEN_W + hx] = 0xFFFF; /* white pixel */
	}
}

/* Convert accelerometer sensor_value (m/s²) to fixed-point gravity */
static fp_t accel_to_gravity(struct sensor_value *sv)
{
	/*
	 * sensor_value: val1 = integer m/s², val2 = fractional (1e-6)
	 * Full gravity ~9.8 m/s² should map to GRAVITY_SCALE
	 */
	int32_t micro = sv->val1 * 1000000 + sv->val2;

	return (fp_t)((int64_t)micro * GRAVITY_SCALE / 9800000);
}

/* GPIO specs for power hold and backlight */
#define POWER_HOLD_NODE DT_NODELABEL(power_hold_pin)
#define BACKLIGHT_NODE  DT_NODELABEL(backlight_pin)

static const struct gpio_dt_spec power_hold = GPIO_DT_SPEC_GET(POWER_HOLD_NODE, gpios);
static const struct gpio_dt_spec backlight = GPIO_DT_SPEC_GET(BACKLIGHT_NODE, gpios);

/* Early power hold init via SYS_INIT */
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
	const struct device *display = DEVICE_DT_GET(DT_CHOSEN(zephyr_display));
	const struct device *imu = DEVICE_DT_GET(DT_NODELABEL(mpu6886));
	struct display_buffer_descriptor desc;
	uint16_t *fb;
	bool use_imu = false;

	LOG_INF("M5StickC Plus2 - Bouncing Balls");

	if (!device_is_ready(display)) {
		LOG_ERR("Display not ready");
		return -1;
	}

	if (device_is_ready(imu)) {
		use_imu = true;
		LOG_INF("IMU ready - accelerometer gravity enabled");
	} else {
		LOG_INF("IMU not available - using constant downward gravity");
	}

	/* Turn on backlight */
	if (gpio_is_ready_dt(&backlight)) {
		gpio_pin_configure_dt(&backlight, GPIO_OUTPUT_ACTIVE);
		LOG_INF("Backlight on (GPIO27)");
	} else {
		LOG_WRN("Backlight GPIO not ready");
	}

	/* Allocate framebuffer */
	fb = k_malloc(FB_SIZE);
	if (fb == NULL) {
		LOG_ERR("Failed to allocate framebuffer (%d bytes)", FB_SIZE);
		return -ENOMEM;
	}

	LOG_INF("Framebuffer allocated: %d bytes", FB_SIZE);

	desc.buf_size = FB_SIZE;
	desc.width = SCREEN_W;
	desc.height = SCREEN_H;
	desc.pitch = SCREEN_W;
	desc.frame_incomplete = false;

	display_blanking_off(display);

	init_balls();

	LOG_INF("Starting simulation (%d balls)", NUM_BALLS);

	while (1) {
		fp_t gx = 0;
		fp_t gy = GRAVITY_SCALE; /* default: constant downward */

		/* Read accelerometer for real gravity direction */
		if (use_imu) {
			struct sensor_value accel[3];

			if (sensor_sample_fetch(imu) == 0 &&
			    sensor_channel_get(imu, SENSOR_CHAN_ACCEL_XYZ,
					       accel) == 0) {
				/*
				 * MPU6886 on M5StickC Plus2 (screen portrait):
				 *   IMU X → screen X
				 *   IMU Y → screen Y
				 * Sign may need adjustment after testing.
				 */
				gx = -accel_to_gravity(&accel[0]);
				gy = accel_to_gravity(&accel[1]);
			}
		}

		update_physics(gx, gy);

		/* Clear framebuffer */
		memset(fb, 0, FB_SIZE);

		/* Draw all balls */
		for (int i = 0; i < NUM_BALLS; i++) {
			int bx = fp_to_int(balls[i].x);
			int by = fp_to_int(balls[i].y);

			draw_ball(fb, bx, by, balls[i].radius, balls[i].color);
			draw_highlight(fb, bx, by, balls[i].radius);
		}

		/* Flush to display */
		display_write(display, 0, 0, &desc, fb);

		k_msleep(5);
	}

	return 0;
}
