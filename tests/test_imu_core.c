#include <stdio.h>
#include <stdlib.h>
#include "imu_core.h"
#include "imu_defaults.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

/* gravity of 1000 mg * sign on one axis */
static struct korz_imu_sample on(int axis, int sign)
{
	struct korz_imu_sample s = {0};

	s.a[axis] = 1000 * sign;
	s.temp_mc = 31250;
	return s;
}

static unsigned run(struct imu *s, const struct korz_imu_sample *p, uint32_t *t, uint32_t ms, uint32_t step)
{
	unsigned ev = 0;

	for (uint32_t e = 0; e < ms; e += step) {
		*t += step;
		ev |= imu_feed(s, p, *t);
	}
	return ev;
}

/* a slow turn from one pose to another in 6 steps, then still */
static unsigned turn(struct imu *s, struct korz_imu_sample from, struct korz_imu_sample to, uint32_t *t)
{
	unsigned ev = 0;

	for (int i = 1; i <= 6; i++) {
		struct korz_imu_sample m = from;

		for (int k = 0; k < 3; k++) {
			m.a[k] = from.a[k] + (to.a[k] - from.a[k]) * i / 6;
		}
		ev |= imu_feed(s, &m, *t += 100);
	}
	return ev | run(s, &to, t, 4000, 100);
}

int main(void)
{
	struct imu s;
	uint32_t t = 1000;
	/* as mounted now: +Z upright, -Y turned right, +Y turned left, -Z upside down, +X lying flat */
	struct korz_imu_sample up = on(2, 1), right = on(1, -1), left = on(1, 1), down = on(2, -1), flat = on(0, 1);
	unsigned ev;

	/* turning at the start: the first gyro reading is far from rest. Without the fix the dongle counts
	 * as moving for ever and the orientation is never found. */
	{
		struct imu b;
		struct korz_imu_sample first = right, rest = right;
		uint32_t tb = 1000;
		unsigned evb = 0;

		first.g[0] = 90000;
		first.g[1] = -40000;
		imu_init(&b);
		evb |= imu_feed(&b, &first, tb);
		evb |= run(&b, &rest, &tb, 8000, 100);
		CHECK(evb & IMU_EV_RESEED);
		CHECK(b.known && b.orient == 270);
		CHECK(!b.moving);
	}

	imu_init(&s);
	CHECK(s.orient == IMU_ORIENT_DEFAULT && !s.known);

	/* still, upright: orientation found after the delay, no motion */
	ev = run(&s, &up, &t, 4000, 100);
	CHECK(s.known && s.orient == 0);
	CHECK(!(ev & IMU_EV_MOTION));
	CHECK(ev & IMU_EV_ORIENT);
	CHECK(s.has_temp && s.temp_mc == 31250);

	/* turned right: motion, then 270 only after stillness */
	ev = 0;
	for (int i = 1; i <= 6; i++) {
		struct korz_imu_sample m = up;

		for (int k = 0; k < 3; k++) {
			m.a[k] = up.a[k] + (right.a[k] - up.a[k]) * i / 6;
		}
		ev |= imu_feed(&s, &m, t += 100);
	}
	CHECK(ev & IMU_EV_MOTION);
	CHECK(s.orient == 0);
	ev = run(&s, &right, &t, 800, 100);
	CHECK(s.orient == 0);
	ev = run(&s, &right, &t, 3000, 100);
	CHECK(s.orient == 270);
	CHECK(ev & IMU_EV_ORIENT);
	CHECK(ev & IMU_EV_STILL);

	/* back upright, then left, then upside down */
	turn(&s, right, up, &t);
	CHECK(s.orient == 0);
	turn(&s, up, left, &t);
	CHECK(s.orient == 90);
	turn(&s, left, down, &t);
	CHECK(s.orient == 180);

	/* lying flat (display to the ceiling): the orientation is kept, no event */
	ev = turn(&s, down, flat, &t);
	CHECK(s.orient == 180);
	CHECK(!(ev & IMU_EV_ORIENT));
	turn(&s, flat, up, &t);
	CHECK(s.orient == 0);
	ev = turn(&s, up, flat, &t);
	CHECK(s.orient == 0 && !(ev & IMU_EV_ORIENT));

	/* lock: no change while locked, then it follows again */
	turn(&s, flat, up, &t);
	imu_lock(&s, 1);
	turn(&s, up, right, &t);
	CHECK(s.orient == 0);
	imu_lock(&s, 0);
	run(&s, &right, &t, 2000, 100);
	CHECK(s.orient == 270);
	imu_lock(&s, 2);
	CHECK(s.locked);
	imu_lock(&s, 2);
	CHECK(!s.locked);

	/* a position that is not strong enough (below IMU_FLIP_MG) does not count */
	{
		struct korz_imu_sample half = on(2, 1);

		half.a[2] = IMU_FLIP_MG - 100;
		half.a[1] = -(IMU_FLIP_MG - 100) / 2;
		turn(&s, right, half, &t);
		CHECK(s.orient == 270);
	}

	/* vibration below the limits is not motion */
	{
		struct korz_imu_sample v = up;
		unsigned all = 0;

		turn(&s, s.orient == 270 ? right : up, up, &t);
		for (int i = 0; i < 200; i++) {
			v.a[2] = up.a[2] + ((i & 1) ? 20 : -20);
			all |= imu_feed(&s, &v, t += 10);
		}
		CHECK(!(all & IMU_EV_MOTION));
	}

	/* a single spike is not motion (HITS = 2) but asks for faster readings; two in a row are motion */
	{
		struct korz_imu_sample sp = up;
		unsigned a1, a2;

		run(&s, &up, &t, 4000, 100);
		sp.a[2] += 300;
		a1 = imu_feed(&s, &sp, t += 10);
		a1 |= imu_feed(&s, &up, t += 10);
		CHECK(a1 & IMU_EV_MOTION);
		run(&s, &up, &t, 4000, 100);
		CHECK(!s.moving);
		CHECK(imu_wants_fast(&s, t) == false);
		a2 = imu_feed(&s, &sp, t += 100);
		CHECK(!(a2 & IMU_EV_MOTION) && imu_wants_fast(&s, t));
	}

	/* gyro alone is motion */
	{
		struct korz_imu_sample g = up;
		unsigned x = 0;

		run(&s, &up, &t, 5000, 100);
		g.g[0] = 30000;
		x |= imu_feed(&s, &g, t += 10);
		x |= imu_feed(&s, &g, t += 10);
		CHECK(x & IMU_EV_MOTION);
	}

	/* shake: peaks of 800 mg every 100 ms */
	{
		struct korz_imu_sample hi = up, lo = up;
		unsigned x = 0;

		run(&s, &up, &t, 5000, 100);
		hi.a[0] = 800;
		lo.a[0] = -800;
		for (int i = 0; i < 8; i++) {
			x |= imu_feed(&s, (i & 1) ? &lo : &hi, t += 100);
		}
		CHECK(x & IMU_EV_SHAKE);
	}
	/* slow big movement is no shake */
	{
		struct korz_imu_sample p = up;
		unsigned x = 0;

		run(&s, &up, &t, 5000, 100);
		for (int i = 0; i < 8; i++) {
			p.a[0] = (i & 1) ? 800 : -800;
			x |= imu_feed(&s, &p, t += 2000);
		}
		CHECK(!(x & IMU_EV_SHAKE));
	}

	/* flat reference: a sensor that reads a bit off on the desk is corrected */
	{
		struct imu f;
		struct korz_imu_sample off = flat;
		uint32_t t2 = 5000;

		imu_init(&f);
		off.a[0] = 1000 * IMU_FLAT_SIGN + 60;
		off.a[1] = 40;
		off.a[2] = -25;
		run(&f, &off, &t2, 1000, 100);
		imu_set_flat(&f);
		run(&f, &off, &t2, 1000, 100);
		CHECK(abs(f.last[IMU_FLAT_AXIS] - IMU_FLAT_SIGN * 1000) <= 1);
		CHECK(abs(f.last[1]) <= 1 || abs(f.last[2]) <= 1);
		CHECK(!f.moving);
	}

	printf("%d checks, %d failed\n", total, fails);
	return fails != 0;
}
