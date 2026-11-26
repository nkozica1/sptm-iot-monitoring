
build_lib(
    LIBNAME sptm-iot-monitoring

    SOURCE_FILES
        model/sptm-iot-monitoring.cc
        helper/sptm-iot-monitoring-helper.cc
        model/iot-sensor-app.cc
        model/iot-sensor-header.cc

    HEADER_FILES
        model/sptm-iot-monitoring.h
        helper/sptm-iot-monitoring-helper.h
        model/iot-sensor-app.h
        model/iot-sensor-header.h

    LIBRARIES_TO_LINK
        ${libcore}
        ${libnetwork}
        ${libinternet}
)
