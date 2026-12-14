/* korz-imu: one reading of the sensor (plain C, no Zephyr) */
#pragma once

#include <stdint.h>

struct korz_imu_sample {
	int32_t a[3];    /* acceleration in milli-g (sensor axes X Y Z) */
	int32_t g[3];    /* rotation in milli-degrees per second */
	int32_t temp_mc; /* chip temperature in milli-degrees Celsius (a few degrees above the air) */
};
