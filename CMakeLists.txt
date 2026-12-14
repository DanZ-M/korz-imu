# Always present: a keymap that uses &imu still builds when the module is off (the key then does nothing).
zephyr_library()
zephyr_library_include_directories(${APPLICATION_SOURCE_DIR}/include)
zephyr_library_include_directories(${ZMK_CONFIG}) # config/imu_config.h
zephyr_library_include_directories(src)
zephyr_include_directories(include)
zephyr_library_sources(src/behavior_imu.c)
zephyr_library_sources_ifdef(CONFIG_KORZ_IMU src/imu_core.c src/imu_sensor.c)
zephyr_library_sources_ifdef(CONFIG_KORZ_IMU_MOUSE src/imu_mouse.c)
