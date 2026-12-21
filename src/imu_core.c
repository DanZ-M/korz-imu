#include <stdlib.h>
#include <string.h>
#include "imu_core.h"
#include "imu_defaults.h"

static int32_t maxabs3(const int32_t *a, const int32_t *b)
{
	int32_t m = 0;

	for (int i = 0; i < 3; i++) {
		int32_t d = abs(a[i] - (b ? b[i] : 0));

		if (d > m) {
			m = d;
		}
	}
	return m;
}

void imu_init(struct imu *s)
{
	memset(s, 0, sizeof(*s));
	s->off[0] = IMU_OFFSET_X;
	s->off[1] = IMU_OFFSET_Y;
	s->off[2] = IMU_OFFSET_Z;
	s->orient = IMU_ORIENT_DEFAULT;
}

unsigned imu_feed(struct imu *s, const struct korz_imu_sample *in, uint32_t now)
{
	unsigned ev = 0;
	int32_t c[3];

	for (int i = 0; i < 3; i++) {
		s->raw[i] = in->a[i];
		c[i] = in->a[i] - s->off[i];
	}
	s->temp_mc = in->temp_mc;
	s->has_temp = true;

	if (!s->have) {
		s->have = true;
		memcpy(s->last, c, sizeof(c));
		memcpy(s->bias, in->g, sizeof(s->bias));
		s->last_motion = now;
		s->last_over = now;
		s->last_acc = now;
		s->over_t0 = now;
		s->last_peak = now - IMU_SHAKE_GAP_MS;
		return 0;
	}

	int32_t da = maxabs3(c, s->last);
	int32_t gm = maxabs3(in->g, s->bias);

	bool over = da > IMU_MOTION_MG || gm > IMU_MOTION_MDPS;

	/* The gyro rest value is the first reading. If the dongle was turning then, every later reading
	 * looks like motion, the rest value is never corrected (that only happens while still) and the
	 * orientation is never looked for. A gyro that has said "moving" for a long time while the
	 * acceleration has not changed is wrong about its rest value: take it again. (A short gyro
	 * impulse is real motion and is left alone.) */
	if (da > IMU_MOTION_MG) {
		s->last_acc = now;
	}
	if (!over) {
		s->over_t0 = now;
	} else if (IMU_BIAS_RESEED_MS > 0 && gm > IMU_MOTION_MDPS &&
		   (uint32_t)(now - s->over_t0) >= IMU_BIAS_RESEED_MS &&
		   (uint32_t)(now - s->last_acc) >= IMU_BIAS_RESEED_MS) {
		memcpy(s->bias, in->g, sizeof(s->bias));
		gm = 0;
		over = da > IMU_MOTION_MG;
		s->over_t0 = now;
		ev |= IMU_EV_RESEED;
	}

	memcpy(s->last, c, sizeof(c));
	if (over) {
		s->last_over = now;
	}
	s->hits = over ? (s->hits < 255 ? s->hits + 1 : 255) : 0;

	/* shake: sharp peaks close together */
	if (da > IMU_SHAKE_MG && (uint32_t)(now - s->last_peak) >= IMU_SHAKE_GAP_MS) {
		uint8_t k = 0;

		s->last_peak = now;
		for (uint8_t i = 0; i < s->peak_n; i++) {
			if ((uint32_t)(now - s->peak_t[i]) <= IMU_SHAKE_WINDOW_MS) {
				s->peak_t[k++] = s->peak_t[i];
			}
		}
		s->peak_n = k;
		if (s->peak_n < 8) {
			s->peak_t[s->peak_n++] = now;
		}
		if (s->peak_n >= IMU_SHAKE_PEAKS) {
			s->peak_n = 0;
			ev |= IMU_EV_SHAKE;
		}
	}

	if (s->hits >= IMU_MOTION_HITS) {
		s->last_motion = now;
		if (!s->moving) {
			s->moving = true;
			ev |= IMU_EV_MOTION;
		}
	} else if (s->moving && (uint32_t)(now - s->last_motion) >= IMU_STILL_MS) {
		s->moving = false;
		ev |= IMU_EV_STILL;
	}

	if (!s->moving && !over) {
		for (int i = 0; i < 3; i++) {
			s->bias[i] += (in->g[i] - s->bias[i]) / 16;
		}
	}

	/* orientation: gravity must lie on the axis of one of the positions, and the dongle must have been
	 * still for a while. Other positions (flat, in the middle of a turn) keep the last orientation. */
	if (!s->locked && !s->moving && (uint32_t)(now - s->last_over) >= IMU_FLIP_DELAY_MS) {
		static const struct {
			int8_t axis, sign;
			int16_t deg;
		} poses[4] = {
			{IMU_POSE0_AXIS, IMU_POSE0_SIGN, 0},
			{IMU_POSE90_AXIS, IMU_POSE90_SIGN, 90},
			{IMU_POSE180_AXIS, IMU_POSE180_SIGN, 180},
			{IMU_POSE270_AXIS, IMU_POSE270_SIGN, 270},
		};

		for (int i = 0; i < 4; i++) {
			if (poses[i].axis >= 0 && poses[i].sign * s->raw[poses[i].axis] > IMU_FLIP_MG) {
				if (poses[i].deg != s->orient || !s->known) {
					s->orient = poses[i].deg;
					s->known = true;
					ev |= IMU_EV_ORIENT;
				}
				break;
			}
		}
	}
	return ev;
}

void imu_set_flat(struct imu *s)
{
	if (!s->have) {
		return;
	}
	for (int i = 0; i < 3; i++) {
		s->off[i] = s->raw[i] - (i == IMU_FLAT_AXIS ? IMU_FLAT_SIGN * 1000 : 0);
	}
	s->have = false; /* the corrected reading jumps: start the motion comparison again */
	s->hits = 0;
}

void imu_lock(struct imu *s, int mode)
{
	s->locked = mode == 2 ? !s->locked : mode == 1;
}

bool imu_wants_fast(const struct imu *s, uint32_t now)
{
	return s->moving || s->hits > 0 || (uint32_t)(now - s->last_motion) < IMU_FAST_HOLD_MS;
}
