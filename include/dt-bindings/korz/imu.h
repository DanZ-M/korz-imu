/* korz-imu: &imu <command>   (needs #include <dt-bindings/korz/imu.h>) */
#pragma once

#define IMU_SET_FLAT      0 /* the dongle lies on a flat surface now: take this as level (until restart) */
#define IMU_ORIENT_LOCK   1 /* keep the display orientation as it is */
#define IMU_ORIENT_AUTO   2 /* the display follows the dongle again */
#define IMU_ORIENT_TOGGLE 3
