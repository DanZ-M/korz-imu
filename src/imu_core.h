/* korz-imu core: orientation, motion and shake from the readings. Plain C, tested on the computer. */
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <korz/imu_sample.h>

#define IMU_EV_MOTION 1 /* the dongle started to move */
#define IMU_EV_STILL  2 /* ... and is still again */
#define IMU_EV_SHAKE  4
#define IMU_EV_ORIENT 8 /* the orientation changed (or was found for the first time) */
#define IMU_EV_RESEED 16 /* the gyro rest value was taken again (it was off, e.g. the dongle was turning at the start) */

struct imu {
	int32_t off[3];       /* offsets from the flat reference, mg */
	int32_t raw[3];       /* last reading, uncorrected */
	int32_t last[3];      /* last corrected reading */
	int32_t bias[3];      /* gyro bias, tracked while still */
	int32_t temp_mc;
	bool have;            /* a first reading is in */
	bool moving;
	bool known;           /* an orientation has been found */
	bool locked;
	bool has_temp;
	uint8_t hits;
	uint32_t last_motion;
	uint32_t last_over;   /* last reading above the limits (even a single one) */
	uint32_t last_acc;    /* last time the acceleration changed above the limit */
	uint32_t over_t0;     /* start of the present run of readings above the limits */
	uint32_t last_peak;
	uint32_t peak_t[8];
	uint8_t peak_n;
	int16_t orient;       /* 0, 90, 180 or 270: the turn of the picture, degrees clockwise */
};

void imu_init(struct imu *s);
/* feed one reading; returns IMU_EV_* bits */
unsigned imu_feed(struct imu *s, const struct korz_imu_sample *in, uint32_t now);
/* take the present pose as the flat reference (the sensor lies on a flat surface) */
void imu_set_flat(struct imu *s);
/* 0 = automatic, 1 = keep the present orientation, 2 = toggle */
void imu_lock(struct imu *s, int mode);
/* the reader should be fast now (moving, or a reading above the limits just came in) */
bool imu_wants_fast(const struct imu *s, uint32_t now);
