#include <stdio.h>
#include <stdlib.h>
#include "imu_core.h"
#include "imu_defaults.h"

static int fails, total;
#define CHECK(c) do { total++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

/* gravity on the up axis: sign*1000, others 0 */
static struct korz_imu_sample pose(int up_mg, int flat_mg)
{
	struct korz_imu_sample s = {0};

	s.a[IMU_UP_AXIS] = up_mg * IMU_UP_SIGN;
	if (IMU_FLAT_AXIS != IMU_UP_AXIS) {
		s.a[IMU_FLAT_AXIS] = flat_mg * IMU_FLAT_SIGN;
	}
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

int main(void)
{
	struct imu s;
	uint32_t t = 1000;
	struct korz_imu_sample up = pose(1000, 0), down = pose(-1000, 0), flat = pose(0, 1000);
	unsigned ev;

	imu_init(&s);
	CHECK(s.orient == IMU_ORIENT_DEFAULT && !s.known);

	/* still, upright: orientation found after the delay, no motion */
	ev = run(&s, &up, &t, 4000, 100);
	CHECK(s.known && s.orient == 0);
	CHECK(!(ev & IMU_EV_MOTION));
	CHECK(ev & IMU_EV_ORIENT);
	CHECK(s.has_temp && s.temp_mc == 31250);

	/* turned upside down: only flips after stillness */
	ev = 0;
	for (int i = 1; i <= 4; i++) {        /* turned over in four steps */
		struct korz_imu_sample m = pose(1000 - i * 500, 0);

		ev |= imu_feed(&s, &m, t += 100);
	}
	CHECK(ev & IMU_EV_MOTION);
	CHECK(s.orient == 0);                 /* not yet */
	ev = run(&s, &down, &t, 800, 100);
	CHECK(s.orient == 0);                 /* still moving, or not still long enough */
	ev = run(&s, &down, &t, 3000, 100);
	CHECK(s.orient == 180);
	CHECK(ev & IMU_EV_ORIENT);
	CHECK(ev & IMU_EV_STILL);

	/* lying flat: the orientation is kept */
	ev = imu_feed(&s, &flat, t += 100);
	ev |= run(&s, &flat, &t, 5000, 100);
	CHECK(s.orient == 180);
	CHECK(!(ev & IMU_EV_ORIENT));

	/* back upright: flips to 0 */
	imu_feed(&s, &up, t += 100);
	run(&s, &up, &t, 5000, 100);
	CHECK(s.orient == 0);

	/* lock: no flip while locked */
	imu_lock(&s, 1);
	imu_feed(&s, &down, t += 100);
	run(&s, &down, &t, 6000, 100);
	CHECK(s.orient == 0);
	imu_lock(&s, 0);
	run(&s, &down, &t, 200, 100);
	CHECK(s.orient == 180);
	imu_lock(&s, 2);
	CHECK(s.locked);
	imu_lock(&s, 2);
	CHECK(!s.locked);

	/* a small tilt below the limit does not flip */
	{
		struct korz_imu_sample tilt = pose(-IMU_FLIP_MG + 100, 0);

		imu_feed(&s, &up, t += 100);
		run(&s, &up, &t, 5000, 100);
		CHECK(s.orient == 0);
		imu_feed(&s, &tilt, t += 100);
		run(&s, &tilt, &t, 5000, 100);
		CHECK(s.orient == 0);
	}

	/* vibration below the limits is not motion */
	{
		struct korz_imu_sample v = up;
		unsigned all = 0;

		for (int i = 0; i < 200; i++) {
			v.a[IMU_UP_AXIS] = up.a[IMU_UP_AXIS] + ((i & 1) ? 20 : -20) * IMU_UP_SIGN;
			all |= imu_feed(&s, &v, t += 10);
		}
		CHECK(!(all & IMU_EV_MOTION));
	}

	/* a single spike is not motion (HITS = 2), two readings in a row are */
	{
		struct korz_imu_sample sp = up;
		unsigned a1, a2;

		run(&s, &up, &t, 4000, 100);
		sp.a[IMU_UP_AXIS] += 300 * IMU_UP_SIGN;
		a1 = imu_feed(&s, &sp, t += 10);   /* jump */
		a1 |= imu_feed(&s, &up, t += 10);  /* and back: two readings above the limit in a row (both changes) */
		CHECK(a1 & IMU_EV_MOTION);
		run(&s, &up, &t, 4000, 100);
		CHECK(!s.moving);
		CHECK(imu_wants_fast(&s, t) == false);
		a2 = imu_feed(&s, &sp, t += 100);
		CHECK(!(a2 & IMU_EV_MOTION) && imu_wants_fast(&s, t)); /* one hit: asks to read faster */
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
		off.a[0] = 40;
		off.a[1] = -25;
		off.a[2] = 1000 * IMU_FLAT_SIGN + 60;
		run(&f, &off, &t2, 1000, 100);
		imu_set_flat(&f);
			run(&f, &off, &t2, 1000, 100);
		CHECK(abs(f.last[0]) <= 1 && abs(f.last[1]) <= 1);
		CHECK(abs(f.last[IMU_FLAT_AXIS] - IMU_FLAT_SIGN * 1000) <= 1);
		CHECK(!f.moving);
	}

	printf("%d checks, %d failed\n", total, fails);
	return fails != 0;
}
