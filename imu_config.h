/* ===========================================================================
 * imu_config.h - the motion sensor (MPU6050) of the dongle. Copy it to your ZMK config folder
 * (config/imu_config.h). Without it the values written here are used. Wiring (bus, address, pins)
 * is in the shield overlay, not here.
 * Switch the whole module off with CONFIG_KORZ_IMU=n (the mouse part: CONFIG_KORZ_IMU_MOUSE=n)
 * in korzdongle.conf; the keymap still builds, &imu then does nothing.
 *
 * AXES. The sensor is glued somewhere inside the dongle, so say which sensor axis points where.
 * Read the numbers with IMU_LOG_MS (a few lines below), put the dongle in its normal upright
 * position and look: the axis that shows about +-1000 mg is the one gravity pulls on.
 * =========================================================================== */

/* which sensor axis carries "up" for the display: 0 = X, 1 = Y, 2 = Z */
#define IMU_UP_AXIS               1
/* +1: the display is the right way up (0 degrees) when that axis reads positive; -1: the other way */
#define IMU_UP_SIGN               1
/* which axis gravity pulls on when the dongle lies flat, and with what sign (&imu IMU_SET_FLAT) */
#define IMU_FLAT_AXIS             2
#define IMU_FLAT_SIGN             1
/* sensor offsets in mg (what the sensor reads on a flat surface minus what it should read); &imu IMU_SET_FLAT
 * measures them again until the next restart. Usually 0. */
#define IMU_OFFSET_X              0
#define IMU_OFFSET_Y              0
#define IMU_OFFSET_Z              0

/* ORIENTATION (0 or 180 degrees) */
#define IMU_FLIP_MG               600  /* the up axis must pass this (600 mg = about 37 degrees) to flip */
#define IMU_FLIP_DELAY_MS         1500 /* ... and the dongle must then be still for this long */
#define IMU_ORIENT_DEFAULT        0    /* until the first still reading: 0 or 180 */

/* MOTION: the dongle was picked up, moved or knocked */
#define IMU_MOTION_MG             60   /* change of the acceleration between two readings */
#define IMU_MOTION_MDPS           8000 /* rotation speed (milli-degrees per second) */
#define IMU_MOTION_HITS           2    /* readings in a row above the limits */
#define IMU_STILL_MS              1500 /* no motion for this long = still */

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
