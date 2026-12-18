build_lib_example(
    NAME iot-basic
    SOURCE_FILES iot-basic.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-sensor-test
    SOURCE_FILES iot-sensor-test.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libapplications}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-server-test
    SOURCE_FILES iot-server-test.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libpoint-to-point}
        ${libinternet}
)
build_lib_example(
    NAME iot-energy
    SOURCE_FILES iot-energy.cc
    LIBRARIES_TO_LINK
        ${libapplications}
        ${libsptm-iot-monitoring}
        ${libenergy}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-alarm
    SOURCE_FILES iot-alarm.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libenergy}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-query
    SOURCE_FILES iot-query.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libenergy}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-security-test
    SOURCE_FILES iot-security-test.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libcore}
        ${libnetwork}
)

build_lib_example(
    NAME iot-secure
    SOURCE_FILES iot-secure.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libenergy}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)

build_lib_example(
    NAME iot-energy-validation
    SOURCE_FILES iot-energy-validation.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libcore}
        ${libnetwork}
        ${libenergy}
)
