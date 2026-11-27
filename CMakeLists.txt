
build_lib(
    LIBNAME sptm-iot-monitoring

    SOURCE_FILES
        model/sptm-iot-monitoring.cc
        helper/sptm-iot-monitoring-helper.cc
        model/iot-sensor-app.cc
        model/iot-sensor-header.cc
        model/iot-server-app.cc

    HEADER_FILES
        model/sptm-iot-monitoring.h
        helper/sptm-iot-monitoring-helper.h
        model/iot-sensor-app.h
        model/iot-sensor-header.h
        model/iot-server-app.h

    LIBRARIES_TO_LINK
        ${libcore}
        ${libnetwork}
        ${libinternet}
)
