/*
 * korz-imu: motion sensor (MPU6050) as a pointing device.
 *   TILT: the tilt away from the neutral pose moves the pointer, like the joystick.
 *   GYRO: air mouse, the rotation speed moves the pointer.
 * The readings come from the one reader (imu_sensor.c). The neutral pose / gyro offsets are measured
 * from the first readings after power-up: keep the dongle still then. The pointer moves only while
 * the mouse layer is active (IMU_MOUSE_LAYER in imu_config.h). ZMK's `zmk,input-listener` turns the events into HID mouse reports.
 */
#define DT_DRV_COMPAT korz_imu_mouse

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/input/input.h>
#include <zephyr/logging/log.h>
#include <stdlib.h>
#include <string.h>
#include <korz/imu.h>

#include "imu_defaults.h"

LOG_MODULE_REGISTER(korz_imu_mouse, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(korz_imu_mouse)

#define CAL_SAMPLES 40

struct imu_cfg {
	struct gpio_dt_spec en;
	bool has_en;
	bool invert[2];
	bool swap;
};

struct imu_data {
	int32_t sum[5]; /* ax ay gx gy gz */
	int32_t base[5];
	uint16_t cal_n;
	uint32_t zero_seen; /* korz_imu_mouse_zero_seq() when the neutral was last asked for */
	int32_t acc[2];
	bool en_prev;
};

#if !IMU_MOUSE_GYRO
/* tilt (mg away from neutral) -> 0..1000 after the dead zone */
static int32_t tilt_deflection(int32_t d)
{
	const int32_t range = IMU_MOUSE_TILT_RANGE;
	const int32_t dz = range * IMU_MOUSE_TILT_DEADZONE / 100;
	int32_t a = abs(d);

	if (a <= dz) {
		return 0;
	}
	a = (a - dz) * 1000 / (range - dz);
	return a > 1000 ? 1000 : a;
}
#endif

static int32_t whole_steps(int32_t milli, int32_t *acc)
{
	*acc += milli;
	int32_t out = *acc / 1000;

	*acc -= out * 1000;
	return out;
}

static void imu_tick(const struct korz_imu_sample *smp, uint32_t dt_ms, void *user)
{
	const struct device *dev = user;
	const struct imu_cfg *cfg = dev->config;
	struct imu_data *data = dev->data;
	int32_t v[5] = {smp->a[0], smp->a[1], smp->g[0], smp->g[1], smp->g[2]};

	uint32_t zs = korz_imu_mouse_zero_seq();

	if (zs != data->zero_seen) { /* &imu IMU_MOUSE_ZERO: measure the neutral again */
		data->zero_seen = zs;
		data->cal_n = 0;
		memset(data->sum, 0, sizeof(data->sum));
		data->acc[0] = data->acc[1] = 0;
	}
	if (data->cal_n < CAL_SAMPLES) {
		for (int i = 0; i < 5; i++) {
			data->sum[i] += v[i];
		}
		if (++data->cal_n == CAL_SAMPLES) {
			for (int i = 0; i < 5; i++) {
				data->base[i] = data->sum[i] / CAL_SAMPLES;
			}
			LOG_INF("imu neutral: ax=%d ay=%d mg, gyro offset %d %d %d mdps",
				data->base[0], data->base[1], data->base[2], data->base[3],
				data->base[4]);
		}
		return;
	}

	if (!korz_imu_mouse_wanted()) {
		data->acc[0] = data->acc[1] = 0;
		return;
	}
	/* optional clutch: move only while the button is held, neutral = pose at the press */
	if (cfg->has_en) {
		bool en = gpio_pin_get_dt(&cfg->en) > 0;

		if (en && !data->en_prev) {
			data->base[0] = v[0];
			data->base[1] = v[1];
		}
		data->en_prev = en;
		if (!en) {
			data->acc[0] = data->acc[1] = 0;
			return;
		}
	}

	int32_t milli[2] = {0, 0};

#if !IMU_MOUSE_GYRO
	int32_t d[2] = {v[0] - data->base[0], v[1] - data->base[1]};

	if (cfg->swap) {
		int32_t t = d[0];

		d[0] = d[1];
		d[1] = t;
	}
	for (int i = 0; i < 2; i++) {
		int32_t n = tilt_deflection(d[i]);
		int32_t n2 = n * n / 1000;
		int32_t m = n2 * IMU_MOUSE_SPEED * dt_ms / 1000;

		milli[i] = n == 0 ? 0 : (((d[i] < 0) != cfg->invert[i]) ? -m : m);
	}
#else
	/* yaw (gyro z) moves X, pitch (gyro x) moves Y */
	int32_t r[2] = {v[4] - data->base[4], v[2] - data->base[2]};

	if (cfg->swap) {
		int32_t t = r[0];

		r[0] = r[1];
		r[1] = t;
	}
	for (int i = 0; i < 2; i++) {
		if (abs(r[i]) < IMU_MOUSE_GYRO_DEADZONE) {
			milli[i] = 0;
			continue;
		}
		/* mdps * ms / 1000 = milli-degrees turned in this tick; times px per degree */
		int32_t m = r[i] * dt_ms / 1000 * IMU_MOUSE_GYRO_GAIN;

		milli[i] = cfg->invert[i] ? -m : m;
	}
#endif

	int32_t sx = whole_steps(milli[0], &data->acc[0]);
	int32_t sy = whole_steps(milli[1], &data->acc[1]);

	if (sx != 0) {
		input_report_rel(dev, INPUT_REL_X, sx, sy == 0, K_FOREVER);
	}
	if (sy != 0) {
		input_report_rel(dev, INPUT_REL_Y, sy, true, K_FOREVER);
	}
}

static int imu_init(const struct device *dev)
{
	const struct imu_cfg *cfg = dev->config;

	if (cfg->has_en) {
		if (!gpio_is_ready_dt(&cfg->en) || gpio_pin_configure_dt(&cfg->en, GPIO_INPUT) != 0) {
			LOG_ERR("enable GPIO failed");
			return -ENODEV;
		}
	}
	return korz_imu_subscribe(imu_tick, (void *)dev);
}

#define IMU_INIT(n)                                                                                \
	static struct imu_data imu_data_##n;                                                       \
	static const struct imu_cfg imu_cfg_##n = {                                                \
		.en = GPIO_DT_SPEC_INST_GET_OR(n, enable_gpios, {0}),                              \
		.has_en = DT_INST_NODE_HAS_PROP(n, enable_gpios),                                  \
		.invert = {DT_INST_PROP(n, invert_x), DT_INST_PROP(n, invert_y)},                  \
		.swap = DT_INST_PROP(n, swap_xy),                                                  \
	};                                                                                         \
	DEVICE_DT_INST_DEFINE(n, imu_init, NULL, &imu_data_##n, &imu_cfg_##n, POST_KERNEL,         \
			      CONFIG_INPUT_INIT_PRIORITY, NULL);

DT_INST_FOREACH_STATUS_OKAY(IMU_INIT)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(korz_imu_mouse) */
