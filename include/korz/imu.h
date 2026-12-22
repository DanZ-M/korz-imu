/* korz-imu public interface: events, readings and commands. With the module off the functions are
 * empty stubs, so other modules and the keymap build either way. */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <errno.h>
#include <zephyr/kernel.h>
#include <korz/imu_sample.h>

/* korz_imu_changed.type */
#define KORZ_IMU_MOTION 1 /* the dongle started to move */
#define KORZ_IMU_STILL  2
#define KORZ_IMU_SHAKE  3
#define KORZ_IMU_ORIENT 4 /* the orientation changed */

#if IS_ENABLED(CONFIG_KORZ_IMU)
#include <zmk/event_manager.h>

struct korz_imu_changed {
	uint8_t type;
	int16_t orientation; /* 0, 90, 180 or 270 */
};

ZMK_EVENT_DECLARE(korz_imu_changed);

/* IMU_SET_FLAT / IMU_ORIENT_LOCK / ... (dt-bindings/korz/imu.h) */
void korz_imu_command(int cmd);
/* 0, 90, 180 or 270 (the turn of the picture, clockwise); IMU_ORIENT_DEFAULT until the first reading */
int korz_imu_orientation(void);
/* chip temperature in milli-degrees Celsius; -ENODATA before the first reading.
 * It is the temperature of the chip, a few degrees above the air around the dongle. */
int korz_imu_get_temp(int32_t *milli_celsius);

/* every reading, from the one reader (the mouse uses this); dt_ms since the previous reading */
typedef void (*korz_imu_cb)(const struct korz_imu_sample *s, uint32_t dt_ms, void *user);
int korz_imu_subscribe(korz_imu_cb cb, void *user);
/* true while the mouse layer is active (or the layer setting is -1): the mouse wants fast readings */
bool korz_imu_mouse_wanted(void);
/* the mouse switch (&imu IMU_MOUSE_TOGGLE) and the counter that goes up at every IMU_MOUSE_ZERO */
bool korz_imu_mouse_enabled(void);
uint32_t korz_imu_mouse_zero_seq(void);
#else
static inline void korz_imu_command(int cmd) { (void)cmd; }
static inline int korz_imu_orientation(void) { return 0; }
static inline int korz_imu_get_temp(int32_t *c) { (void)c; return -ENODATA; }
#endif
