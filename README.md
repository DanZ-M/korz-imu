# korz-imu

ZMK module for the MPU6050 (or any Zephyr accelerometer + gyroscope sensor) on the dongle.

| File | What it is |
|---|---|
| `src/imu_sensor.c` | `korz,imu`: the one reader of the sensor. Slow at rest, fast while moving or on the mouse layer. Raises `korz_imu_changed` (motion, still, shake, orientation), keeps the chip temperature. |
| `src/imu_core.c` | Plain C (tested on the computer with `sh tests/run.sh`): orientation 0/180 with hysteresis and a still-time, motion, shake, flat reference. |
| `src/imu_mouse.c` | `korz,imu-mouse`: the readings as a pointing device (tilt or air mouse). Moves only while the mouse layer is active. |
| `src/behavior_imu.c` | `&imu IMU_SET_FLAT / IMU_ORIENT_LOCK / IMU_ORIENT_AUTO / IMU_ORIENT_TOGGLE / IMU_MOUSE_ZERO / IMU_MOUSE_TOGGLE / IMU_MOUSE_ON / IMU_MOUSE_OFF` (`dt-bindings/korz/imu.h`, `behaviors/imu.dtsi`). |
| `include/korz/imu.h` | Public interface: `korz_imu_changed`, `korz_imu_orientation()`, `korz_imu_get_temp()`. |

Configuration: one switch per part in korzdongle.conf (`CONFIG_KORZ_IMU`, `CONFIG_KORZ_IMU_MOUSE`),
every value in `config/imu_config.h` (template `imu_config.h` here). Kconfig holds no values.
Wiring (bus, address, pins) is in the shield overlays of the config repo.

The e-paper (korz-epaper) listens to `korz_imu_changed` to wake the eyes; it needs nothing else from here.
Planned: the display flip (needs a small change in the e-paper driver), the temperature on the screen.

## Gyro rest value

The gyro rest value is the first reading after the start. If the dongle was turning then, the module could count as moving for ever and never find the orientation. Now, when the gyro says "moving" for `IMU_BIAS_RESEED_MS` (default 3000) while the acceleration has not changed, the rest value is taken again and the log says "gyro rest value taken again". `0` switches this off.

## Mouse neutral and switch

`IMU_SET_FLAT` is for the display orientation only; it does not touch the mouse. The mouse measures its neutral (the pose where the pointer stands still) from the first readings after power-up, so a dongle that is moved or put down differently later makes the pointer run away.

- `&imu IMU_MOUSE_ZERO`: take the pose the dongle is in now as the neutral. Hold the dongle still for about a second. Put the key on the mouse layer.
- `&imu IMU_MOUSE_TOGGLE` (or `IMU_MOUSE_ON` / `IMU_MOUSE_OFF`): the mouse on or off. While off, the pointer never moves and the sensor is not read fast. Switching on takes the neutral again, so there is no jump. `IMU_MOUSE_START 0` in `imu_config.h` starts it off.
