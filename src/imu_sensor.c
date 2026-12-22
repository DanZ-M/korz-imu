/*
 * korz-imu: the one reader of the motion sensor. It reads slowly at rest and fast while the
 * dongle moves (or on the mouse layer), feeds imu_core.c (orientation, motion, shake), keeps the
 * temperature, raises korz_imu_changed events and hands every reading to the mouse.
 */
#define DT_DRV_COMPAT korz_imu

#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/sensor.h>
#include <zephyr/logging/log.h>
#include <zmk/event_manager.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <dt-bindings/korz/imu.h>
#include <korz/imu.h>

#include "imu_core.h"
#include "imu_defaults.h"

LOG_MODULE_REGISTER(korz_imu, LOG_LEVEL_INF);

#if DT_HAS_COMPAT_STATUS_OKAY(korz_imu)

#define MAX_SUBS 2

ZMK_EVENT_IMPL(korz_imu_changed);

static const struct device *const sensor = DEVICE_DT_GET(DT_INST_PHANDLE(0, sensor));

static struct imu core;
static K_MUTEX_DEFINE(core_lock);
static struct k_work_delayable work;
static uint32_t last_t, boot_t;
static bool have_last_t;
static bool mouse_layer_on;
static bool mouse_enabled = IMU_MOUSE_START;
static uint32_t mouse_zero_seq;   /* goes up at every IMU_MOUSE_ZERO: the mouse takes its neutral again */
static uint32_t mouse_zero_until; /* read fast until then, so the neutral is taken quickly */
static struct {
	korz_imu_cb cb;
	void *user;
} subs[MAX_SUBS];
#if IMU_LOG_MS > 0
static uint32_t log_acc;
#endif

static int32_t to_mg(const struct sensor_value *v)
{
	return (int32_t)(sensor_value_to_milli(v) * 1000 / 9807);
}

static int32_t to_mdps(const struct sensor_value *v)
{
	return (int32_t)(sensor_value_to_milli(v) * 57296 / 1000);
}

int korz_imu_subscribe(korz_imu_cb cb, void *user)
{
	for (int i = 0; i < MAX_SUBS; i++) {
		if (subs[i].cb == NULL) {
			subs[i].cb = cb;
			subs[i].user = user;
			return 0;
		}
	}
	return -ENOMEM;
}

bool korz_imu_mouse_wanted(void)
{
#if IMU_MOUSE_LAYER < 0
	return mouse_enabled;
#else
	return mouse_enabled && mouse_layer_on;
#endif
}

bool korz_imu_mouse_enabled(void)
{
	return mouse_enabled;
}

uint32_t korz_imu_mouse_zero_seq(void)
{
	return mouse_zero_seq;
}

static void mouse_zero(void)
{
	mouse_zero_seq++;
	mouse_zero_until = k_uptime_get_32() + 1500;
	LOG_INF("mouse neutral: taken again, keep the dongle still");
}

int korz_imu_orientation(void)
{
	return core.orient;
}

int korz_imu_get_temp(int32_t *milli_celsius)
{
	int r = -ENODATA;

	k_mutex_lock(&core_lock, K_FOREVER);
	if (core.has_temp) {
		*milli_celsius = core.temp_mc;
		r = 0;
	}
	k_mutex_unlock(&core_lock);
	return r;
}

void korz_imu_command(int cmd)
{
	k_mutex_lock(&core_lock, K_FOREVER);
	switch (cmd) {
	case IMU_SET_FLAT: imu_set_flat(&core); LOG_INF("flat reference taken"); break;
	case IMU_ORIENT_LOCK: imu_lock(&core, 1); break;
	case IMU_ORIENT_AUTO: imu_lock(&core, 0); break;
	case IMU_ORIENT_TOGGLE: imu_lock(&core, 2); break;
	case IMU_MOUSE_ZERO: mouse_zero(); break;
	case IMU_MOUSE_TOGGLE:
	case IMU_MOUSE_ON:
	case IMU_MOUSE_OFF: {
		bool on = cmd == IMU_MOUSE_TOGGLE ? !mouse_enabled : cmd == IMU_MOUSE_ON;

		if (on && !mouse_enabled) {
			mouse_zero(); /* switched on in a new pose: no jump */
		}
		mouse_enabled = on;
		LOG_INF("mouse %s", on ? "on" : "off");
		break;
	}
	default: break;
	}
	k_mutex_unlock(&core_lock);
}

static void raise(uint8_t type, int16_t orient)
{
	raise_korz_imu_changed((struct korz_imu_changed){.type = type, .orientation = orient});
}

static void tick(struct k_work *w)
{
	struct sensor_value acc[3], gyr[3], tmp;
	struct korz_imu_sample s;
	uint32_t now = k_uptime_get_32(), dt;
	unsigned ev;
	bool fast;
	int16_t orient;

	if (!device_is_ready(sensor) || sensor_sample_fetch(sensor) != 0 ||
	    sensor_channel_get(sensor, SENSOR_CHAN_ACCEL_XYZ, acc) != 0 ||
	    sensor_channel_get(sensor, SENSOR_CHAN_GYRO_XYZ, gyr) != 0) {
		k_work_reschedule(&work, K_MSEC(IMU_POLL_SLOW_MS));
		return;
	}
	for (int i = 0; i < 3; i++) {
		s.a[i] = to_mg(&acc[i]);
		s.g[i] = to_mdps(&gyr[i]);
	}
	if (sensor_channel_get(sensor, SENSOR_CHAN_DIE_TEMP, &tmp) == 0) {
		s.temp_mc = (int32_t)sensor_value_to_milli(&tmp);
	} else {
		s.temp_mc = core.has_temp ? core.temp_mc : 0;
	}
	dt = have_last_t ? now - last_t : IMU_POLL_FAST_MS;
	if (dt > 50) {
		dt = 50;
	}
	last_t = now;
	have_last_t = true;

	k_mutex_lock(&core_lock, K_FOREVER);
	ev = imu_feed(&core, &s, now);
	fast = imu_wants_fast(&core, now);
	orient = core.orient;
	k_mutex_unlock(&core_lock);

#if IMU_LOG_MS > 0
	log_acc += dt;
	if (log_acc >= IMU_LOG_MS) {
		log_acc = 0;
		LOG_INF("imu a=%d %d %d mg  g=%d %d %d mdps  t=%d mC  orient=%d", s.a[0], s.a[1], s.a[2],
			s.g[0], s.g[1], s.g[2], s.temp_mc, orient);
	}
#endif

	for (int i = 0; i < MAX_SUBS; i++) {
		if (subs[i].cb != NULL) {
			subs[i].cb(&s, dt, subs[i].user);
		}
	}
	if (ev & IMU_EV_MOTION) {
		raise(KORZ_IMU_MOTION, orient);
	}
	if (ev & IMU_EV_STILL) {
		raise(KORZ_IMU_STILL, orient);
	}
	if (ev & IMU_EV_SHAKE) {
		raise(KORZ_IMU_SHAKE, orient);
	}
	if (ev & IMU_EV_RESEED) {
		LOG_INF("gyro rest value taken again (it was off at the start)");
	}
	if (ev & IMU_EV_ORIENT) {
		LOG_INF("orientation %d", orient);
		raise(KORZ_IMU_ORIENT, orient);
	}

	if ((uint32_t)(now - boot_t) < IMU_BOOT_FAST_MS) {
		fast = true;
	}
	if (IS_ENABLED(CONFIG_KORZ_IMU_MOUSE) &&
	    (korz_imu_mouse_wanted() || (int32_t)(mouse_zero_until - now) > 0)) {
		fast = true;
	}
	k_work_reschedule(&work, K_MSEC(fast ? IMU_POLL_FAST_MS : IMU_POLL_SLOW_MS));
}

#if IMU_MOUSE_LAYER >= 0
static int layer_listener(const zmk_event_t *eh)
{
	mouse_layer_on = zmk_keymap_layer_active(IMU_MOUSE_LAYER);
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(korz_imu_layer, layer_listener);
ZMK_SUBSCRIPTION(korz_imu_layer, zmk_layer_state_changed);
#endif

static int imu_sensor_init(const struct device *dev)
{
	imu_init(&core);
	k_work_init_delayable(&work, tick);
	boot_t = k_uptime_get_32();
	k_work_schedule(&work, K_MSEC(1500)); /* let the sensor and the dongle settle */
	return 0;
}

/* priority 99: after the sensor driver (CONFIG_SENSOR_INIT_PRIORITY, 90). It has to be a plain number: the
 * macro pastes it into a section name, so an expression like "X + 1" breaks the link. */
#define IMU_SENSOR(n)                                                                              \
	DEVICE_DT_INST_DEFINE(n, imu_sensor_init, NULL, NULL, NULL, POST_KERNEL,                   \
			      99, NULL);

DT_INST_FOREACH_STATUS_OKAY(IMU_SENSOR)

#endif /* DT_HAS_COMPAT_STATUS_OKAY(korz_imu) */
