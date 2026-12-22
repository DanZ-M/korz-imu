/* korz-imu: every setting with its default; config/imu_config.h (if it exists) is read first. */
#pragma once

#if defined(__has_include)
#if __has_include("imu_config.h")
#include "imu_config.h"
#endif
#endif

#ifndef IMU_POSE0_AXIS
#define IMU_POSE0_AXIS 2
#endif
#ifndef IMU_POSE0_SIGN
#define IMU_POSE0_SIGN 1
#endif
#ifndef IMU_POSE90_AXIS
#define IMU_POSE90_AXIS 1
#endif
#ifndef IMU_POSE90_SIGN
#define IMU_POSE90_SIGN 1
#endif
#ifndef IMU_POSE180_AXIS
#define IMU_POSE180_AXIS 2
#endif
#ifndef IMU_POSE180_SIGN
#define IMU_POSE180_SIGN -1
#endif
#ifndef IMU_POSE270_AXIS
#define IMU_POSE270_AXIS 1
#endif
#ifndef IMU_POSE270_SIGN
#define IMU_POSE270_SIGN -1
#endif
#ifndef IMU_FLAT_AXIS
#define IMU_FLAT_AXIS 0
#endif
#ifndef IMU_FLAT_SIGN
#define IMU_FLAT_SIGN 1
#endif
#ifndef IMU_OFFSET_X
#define IMU_OFFSET_X 0
#endif
#ifndef IMU_OFFSET_Y
#define IMU_OFFSET_Y 0
#endif
#ifndef IMU_OFFSET_Z
#define IMU_OFFSET_Z 0
#endif
#ifndef IMU_FLIP_MG
#define IMU_FLIP_MG 600
#endif
#ifndef IMU_FLIP_DELAY_MS
#define IMU_FLIP_DELAY_MS 1500
#endif
#ifndef IMU_ORIENT_DEFAULT
#define IMU_ORIENT_DEFAULT 0
#endif
#ifndef IMU_MOTION_MG
#define IMU_MOTION_MG 60
#endif
#ifndef IMU_MOTION_MDPS
#define IMU_MOTION_MDPS 8000
#endif
#ifndef IMU_MOTION_HITS
#define IMU_MOTION_HITS 2
#endif
#ifndef IMU_BIAS_RESEED_MS
#define IMU_BIAS_RESEED_MS 3000
#endif
#ifndef IMU_STILL_MS
#define IMU_STILL_MS 1500
#endif
#ifndef IMU_SHAKE_MG
#define IMU_SHAKE_MG 500
#endif
#ifndef IMU_SHAKE_PEAKS
#define IMU_SHAKE_PEAKS 4
#endif
#ifndef IMU_SHAKE_WINDOW_MS
#define IMU_SHAKE_WINDOW_MS 1200
#endif
#ifndef IMU_SHAKE_GAP_MS
#define IMU_SHAKE_GAP_MS 60
#endif
#ifndef IMU_POLL_SLOW_MS
#define IMU_POLL_SLOW_MS 100
#endif
#ifndef IMU_POLL_FAST_MS
#define IMU_POLL_FAST_MS 10
#endif
#ifndef IMU_FAST_HOLD_MS
#define IMU_FAST_HOLD_MS 2000
#endif
#ifndef IMU_BOOT_FAST_MS
#define IMU_BOOT_FAST_MS 3000
#endif
#ifndef IMU_LOG_MS
#define IMU_LOG_MS 0
#endif
#ifndef IMU_MOUSE_LAYER
#define IMU_MOUSE_LAYER 2
#endif
#ifndef IMU_MOUSE_START
#define IMU_MOUSE_START 1
#endif
#if IMU_MOUSE_START < 0 || IMU_MOUSE_START > 1
#error "imu_config.h: IMU_MOUSE_START must be 0 or 1"
#endif
#ifndef IMU_MOUSE_GYRO
#define IMU_MOUSE_GYRO 0
#endif
#ifndef IMU_MOUSE_SPEED
#define IMU_MOUSE_SPEED 700
#endif
#ifndef IMU_MOUSE_TILT_RANGE
#define IMU_MOUSE_TILT_RANGE 500
#endif
#ifndef IMU_MOUSE_TILT_DEADZONE
#define IMU_MOUSE_TILT_DEADZONE 10
#endif
#ifndef IMU_MOUSE_GYRO_GAIN
#define IMU_MOUSE_GYRO_GAIN 15
#endif
#ifndef IMU_MOUSE_GYRO_DEADZONE
#define IMU_MOUSE_GYRO_DEADZONE 1200
#endif

#if IMU_POSE0_AXIS < -1 || IMU_POSE0_AXIS > 2 || IMU_POSE90_AXIS < -1 || IMU_POSE90_AXIS > 2 || \
	IMU_POSE180_AXIS < -1 || IMU_POSE180_AXIS > 2 || IMU_POSE270_AXIS < -1 || IMU_POSE270_AXIS > 2
#error "imu_config.h: a pose axis is 0 (X), 1 (Y), 2 (Z) or -1 (not used)"
#endif
#if IMU_FLAT_AXIS < 0 || IMU_FLAT_AXIS > 2
#error "imu_config.h: IMU_FLAT_AXIS is 0 (X), 1 (Y) or 2 (Z)"
#endif
#if (IMU_POSE0_SIGN != 1 && IMU_POSE0_SIGN != -1) || (IMU_POSE90_SIGN != 1 && IMU_POSE90_SIGN != -1) || \
	(IMU_POSE180_SIGN != 1 && IMU_POSE180_SIGN != -1) || (IMU_POSE270_SIGN != 1 && IMU_POSE270_SIGN != -1) || \
	(IMU_FLAT_SIGN != 1 && IMU_FLAT_SIGN != -1)
#error "imu_config.h: a sign is 1 or -1"
#endif
#if IMU_ORIENT_DEFAULT != 0 && IMU_ORIENT_DEFAULT != 90 && IMU_ORIENT_DEFAULT != 180 && IMU_ORIENT_DEFAULT != 270
#error "imu_config.h: IMU_ORIENT_DEFAULT is 0, 90, 180 or 270"
#endif
#if IMU_BIAS_RESEED_MS != 0 && (IMU_BIAS_RESEED_MS < 500 || IMU_BIAS_RESEED_MS > 60000)
#error "imu_config.h: IMU_BIAS_RESEED_MS is 0 (off) or 500..60000"
#endif
#if IMU_SHAKE_PEAKS < 2 || IMU_SHAKE_PEAKS > 8
#error "imu_config.h: IMU_SHAKE_PEAKS is 2..8"
#endif
#if IMU_POLL_FAST_MS < 5 || IMU_POLL_FAST_MS > IMU_POLL_SLOW_MS
#error "imu_config.h: IMU_POLL_FAST_MS is 5 .. IMU_POLL_SLOW_MS"
#endif
#if IMU_MOUSE_TILT_DEADZONE < 0 || IMU_MOUSE_TILT_DEADZONE > 60 || IMU_MOUSE_TILT_RANGE < 100 || IMU_MOUSE_TILT_RANGE > 1000
#error "imu_config.h: mouse tilt range 100..1000, dead zone 0..60"
#endif
