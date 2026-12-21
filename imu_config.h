/* ===========================================================================
 * imu_config.h - the motion sensor (MPU6050) of the dongle. Copy it to your ZMK config folder
 * (config/imu_config.h). Without it the values written here are used. Wiring (bus, address, pins)
 * is in the shield overlay, not here.
 * Switch the whole module off with CONFIG_KORZ_IMU=n (the mouse part: CONFIG_KORZ_IMU_MOUSE=n)
 * in korzdongle.conf; the keymap still builds, &imu then does nothing.
 *
 * AXES. The sensor sits somewhere inside the dongle, so say which sensor axis points where.
 * Read the numbers with IMU_LOG_MS (a few lines below), put the dongle in each position
 * and look: the axis that shows about +-1000 mg is the one gravity pulls on.
 * =========================================================================== */

/* DISPLAY ORIENTATION. The dongle can stand in up to four positions; in each one gravity pulls on one
 * sensor axis. For every position say which axis (0 = X, 1 = Y, 2 = Z, -1 = position not used) and
 * which sign it reads there (+1 or -1: the axis points up = +1). The number in the name is the turn of the
 * picture in degrees clockwise that makes it upright again. Other positions (lying flat, in the
 * middle of a turn) keep the last orientation.
 * Mounted as now: display standing up = +Z; turned 90 degrees to the right (clockwise, seen from the front) = -Y. */
#define IMU_POSE0_AXIS            2    /* upright: the picture is not turned */
#define IMU_POSE0_SIGN            1
#define IMU_POSE90_AXIS           1    /* turned to the left: the picture turns 90 degrees clockwise */
#define IMU_POSE90_SIGN           1
#define IMU_POSE180_AXIS          2    /* upside down */
#define IMU_POSE180_SIGN          -1
#define IMU_POSE270_AXIS          1    /* turned to the right: the picture turns 90 degrees anticlockwise */
#define IMU_POSE270_SIGN          -1
/* which axis gravity pulls on when the dongle lies flat on the desk, and with what sign (&imu IMU_SET_FLAT);
 * with the display facing the ceiling the sensor reads about X +1000 */
#define IMU_FLAT_AXIS             0
#define IMU_FLAT_SIGN             1
/* sensor offsets in mg (what the sensor reads on a flat surface minus what it should read); &imu IMU_SET_FLAT
 * measures them again until the next restart. Usually 0. */
#define IMU_OFFSET_X              0
#define IMU_OFFSET_Y              0
#define IMU_OFFSET_Z              0

/* ORIENTATION */
#define IMU_FLIP_MG               600  /* the axis of a position must pass this (600 mg = about 37 degrees) */
#define IMU_FLIP_DELAY_MS         1500 /* ... and the dongle must then be still for this long */
#define IMU_ORIENT_DEFAULT        0    /* until the first still reading: 0, 90, 180 or 270 */

/* MOTION: the dongle was picked up, moved or knocked */
#define IMU_MOTION_MG             60   /* change of the acceleration between two readings */
#define IMU_MOTION_MDPS           8000 /* rotation speed (milli-degrees per second) */
#define IMU_MOTION_HITS           2    /* readings in a row above the limits */
#define IMU_STILL_MS              1500 /* no motion for this long = still */
#define IMU_BIAS_RESEED_MS        3000 /* the gyro says moving but the acceleration has not changed for this long: take the gyro rest value again (0 = never; 500..60000) */

/* SHAKE */
#define IMU_SHAKE_MG              500  /* a peak is a change this big between two readings */
#define IMU_SHAKE_PEAKS           4    /* this many peaks ... (2..8) */
#define IMU_SHAKE_WINDOW_MS       1200 /* ... within this time make a shake */
#define IMU_SHAKE_GAP_MS          60   /* peaks closer than this count once */

/* HOW OFTEN THE SENSOR IS READ (the one reader serves the display wake-up and the mouse) */
#define IMU_POLL_SLOW_MS          100  /* at rest */
#define IMU_POLL_FAST_MS          10   /* while moving, on the mouse layer, and just after the start */
#define IMU_FAST_HOLD_MS          2000 /* stay fast this long after the last motion */
#define IMU_BOOT_FAST_MS          3000 /* fast after the start (the mouse takes its neutral pose then) */
#define IMU_LOG_MS                0    /* >0: log the readings (mg, mdps, temperature) this often; needs the zmk-usb-logging snippet */

/* THE MOUSE (korz,imu-mouse in the shield) */
#define IMU_MOUSE_LAYER           2    /* the pointer moves only while this layer is active (-1 = always) */
#define IMU_MOUSE_GYRO            0    /* 0: tilt the dongle; 1: air mouse (rotation speed) */
#define IMU_MOUSE_SPEED           700  /* tilt: pixels per second at full tilt */
#define IMU_MOUSE_TILT_RANGE      500  /* tilt: milli-g that count as full tilt (500 = about 30 degrees) */
#define IMU_MOUSE_TILT_DEADZONE   10   /* tilt: dead zone, percent of the range */
#define IMU_MOUSE_GYRO_GAIN       15   /* air mouse: pixels per degree turned */
#define IMU_MOUSE_GYRO_DEADZONE   1200 /* air mouse: ignore rotation slower than this (mdps) */
