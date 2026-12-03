build_lib_example(
    NAME sptm-iot-monitoring-example
    SOURCE_FILES sptm-iot-monitoring-example.cc
    LIBRARIES_TO_LINK ${libsptm-iot-monitoring}
)
build_lib_example(
    NAME iot-energy
    SOURCE_FILES iot-energy.cc
    LIBRARIES_TO_LINK
        ${libsptm-iot-monitoring}
        ${libenergy}
        ${libwifi}
        ${libmobility}
        ${libpoint-to-point}
        ${libinternet}
)
