build_lib_example(
    NAME sptm-iot-monitoring-example
    SOURCE_FILES sptm-iot-monitoring-example.cc
    LIBRARIES_TO_LINK ${libsptm-iot-monitoring}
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
