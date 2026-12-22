/* korz-imu: &imu <command>   (needs #include <dt-bindings/korz/imu.h>) */
#pragma once

#define IMU_SET_FLAT      0 /* the dongle lies on a flat surface now: take this as level (until restart) */
#define IMU_ORIENT_LOCK   1 /* keep the display orientation as it is */
#define IMU_ORIENT_AUTO   2 /* the display follows the dongle again */
#define IMU_ORIENT_TOGGLE 3
#define IMU_MOUSE_ZERO    4 /* the mouse takes the pose it is in now as its neutral (keep the dongle still for about a second) */
#define IMU_MOUSE_TOGGLE  5 /* the mouse on / off (switching on also takes the neutral) */
#define IMU_MOUSE_ON      6
#define IMU_MOUSE_OFF     7
