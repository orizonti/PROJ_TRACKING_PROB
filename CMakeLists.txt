cmake_minimum_required(VERSION 3.14)
project(ImageProcProject)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC_SEARCH_PATHS ./gui_files)

#===========================================================
function(CHECK_SET_LIB_PATH LIB_DIR_PATH COMPILER_NAME TORCH_NAME CV_NAME)
message("[ TRY LIB DIR ] ${LIB_DIR_PATH}")

if(NOT EXISTS ${LIB_DIR_PATH})
message("DIR NOT EXISTS: ${LIB_DIR_PATH}")
return()
endif()
        set(LIBRARY_DIR ${LIB_DIR_PATH} CACHE INTERNAL "${LIBRARY_DIR}")
        set(COMPILER ${COMPILER_NAME} CACHE INTERNAL "${COMPILER}")
        set(TORCH_VERSION ${TORCH_NAME} CACHE INTERNAL "${TORCH_VERSION}")

        set(PYTORCH_DIR "${LIBRARY_DIR}/NN_LIBRARY/LIBTORCH/${TORCH_VERSION}/" CACHE INTERNAL "${PYTORCH_DIR}")
        set(Torch_DIR ${PYTORCH_DIR} CACHE INTERNAL "${Torch_DIR}")

if(NOT EXISTS "${LIBRARY_DIR}/IMAGE_PROCESSING/OPENCV/${CV_NAME}")
message("DIR NOT EXISTS: ${LIBRARY_DIR}/IMAGE_PROCESSING/OPENCV/${CV_NAME}")
return()
endif()

        set(CV_VERSION ${CV_NAME} CACHE INTERNAL "${CV_VERSION}")
        set(OPENCV_LIB_DIR "${LIBRARY_DIR}/IMAGE_PROCESSING/OPENCV/${CV_VERSION}/" CACHE INTERNAL "${OPENCV_LIB_DIR}")

        set(HIK_LIB_DIR "${LIBRARY_DIR}/CAMERA_LIBRARY/HIKROBOT/" CACHE INTERNAL "${OPENCV_LIB_DIR}")

        set(QT_LIB_DIR "${LIBRARY_DIR}/Qt683" CACHE INTERNAL "${QT_LIB_DIR}")
        if(EXISTS "${LIBRARY_DIR}/Qt683/6.8.3/${COMPILER}/lib")
        set(QT_LIB_DIR "${LIBRARY_DIR}/Qt683/6.8.3/${COMPILER}" CACHE INTERNAL "${QT_LIB_DIR}")
        endif()

message("=============================================")
message("SET QT     LIBRARY - ${QT_LIB_DIR}")
message("SET OPENCV LIBRARY - ${LIBRARY_DIR}/IMAGE_PROCESSING/OPENCV/${CV_VERSION}")
message("SET TORCH  LIBRARY - ${PYTORCH_DIR}")
message("=============================================")

endfunction()

function(LINK_QT_LIBS PROJECT_NAME)
        target_link_libraries(${PROJECT_NAME} ${OpenCV_LIBS})
        target_link_libraries(${PROJECT_NAME} Qt6::Widgets)
        target_link_libraries(${PROJECT_NAME} Qt6::Network)
        target_link_libraries(${PROJECT_NAME} Qt6::Core)
        target_link_libraries(${PROJECT_NAME} Qt6::PrintSupport)
        target_link_libraries(${PROJECT_NAME} Qt6::SerialBus)
        target_link_libraries(${PROJECT_NAME} Qt6::SerialPort)

        if($ENV{USER} MATCHES "broms")
        target_link_libraries(${PROJECT_NAME} Qt6::Quick)
        target_link_libraries(${PROJECT_NAME} Qt6::Graphs)
        target_link_libraries(${PROJECT_NAME} Qt6::QuickWidgets)
        endif()

        message("[ LINK ] QT WIDGETS NETWORK CORE PRINT_SUPPORT")
endfunction()

function(LINK_RKNN PROJECT_NAME)
        include_directories("/home/orangepi/LIBRARY/RKNN/rknn-toolkit2-2.3.2/rknpu2/runtime/Linux/librknn_api/include")
        target_link_libraries(ImageProcProject /usr/lib/librknnrt.so)
        message("[ LINK ] RKNN")
endfunction()

function(INCLUDE_ARAVIS_HEADERS PROJECT_NAME)
        include_directories("/usr/local/include/aravis-0.8")
        include_directories("/usr/include/glib-2.0")
        include_directories("/usr/lib/x86_64-linux-gnu/glib-2.0/include")
endfunction()

function(LINK_ARAVIS_AARCH64 PROJECT_NAME)
        include_directories("/usr/local/include/aravis-0.8")
        include_directories("/usr/include/glib-2.0")
        include_directories("/usr/lib/x86_64-linux-gnu/glib-2.0/include")

        target_link_libraries(ImageProcProject /usr/lib/aarch64-linux-gnu/libglib-2.0.so)
        target_link_libraries(ImageProcProject /usr/lib/aarch64-linux-gnu/libgobject-2.0.so)
        target_link_libraries(ImageProcProject /usr/local/lib/aarch64-linux-gnu/libaravis-0.8.so)
        target_link_libraries(ImageProcProject /usr/lib/aarch64-linux-gnu/libusb-1.0.so)
        message("[ LINK ] ARAVIS AARCH64")
endfunction()

function(LINK_ARAVIS_X86 PROJECT_NAME)
        include_directories("/usr/local/include/aravis-0.8")
        include_directories("/usr/include/glib-2.0")
        include_directories("/usr/lib/x86_64-linux-gnu/glib-2.0/include")

        target_link_libraries(ImageProcProject /lib/x86_64-linux-gnu/libglib-2.0.so)
        target_link_libraries(ImageProcProject /lib/x86_64-linux-gnu/libgobject-2.0.so)
        target_link_libraries(ImageProcProject /usr/local/lib/x86_64-linux-gnu/libaravis-0.8.so)
        message("[ LINK ] ARAVIS X86")
endfunction()

function(LINK_TORCH PROJECT_NAME)
        target_link_libraries(ImageProcProject ${TORCH_PROCESS_MODULE})

        if (WIN32)
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/torch_cpu.lib")
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/torch.lib")
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/c10.lib")
        endif (WIN32)

        if (UNIX)
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/libtorch_cpu.so")
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/libtorch.so")
        target_link_libraries(ImageProcProject "${PYTORCH_DIR}/lib/libc10.so")
        endif (UNIX)

        include_directories("${PYTORCH_DIR}/include")
        include_directories("${PYTORCH_DIR}/include/torch/csrc/api/include")

        #====================SUBPROJECTS=============================
        #add_subdirectory(PYTORCH_PROCESSING)
        if( UNIX )
        SET(TORCH_PROCESS_MODULE "${CMAKE_CURRENT_SOURCE_DIR}/build/PYTORCH_PROCESSING/libTorchProcessingModule.so") 
        endif()

        if( WIN32 )
        SET(TORCH_PROCESS_MODULE "${CMAKE_CURRENT_SOURCE_DIR}/build/PYTORCH_PROCESSING/TorchProcessingModule.lib") 
        endif()
        #============================================================

        message("[ LINK ] TORCH")
endfunction()

function(LINK_HIK_VISION PROJECT_NAME)

        target_link_libraries(ImageProcProject libMvCameraControl.so)
        target_link_libraries(ImageProcProject libMvUsb3vTL.so)
        target_link_libraries(ImageProcProject libMvSDKVersion.so)
        target_link_libraries(ImageProcProject libMediaProcess.so)

        include_directories("/home/$ENV{USER}/LIBRARY/CAMERA_LIBRARY/HIKROBOT/include")
message("[ LINK ] HIK CAMERA")

endfunction()

function(LINK_ROTATE_OPTIMIZATION PROJECT_NAME)
        target_link_libraries(ImageProcProject "${CMAKE_CURRENT_SOURCE_DIR}/build/ROTATE_OPTIMIZATION/RotationContainerLib/libRotateOptimization.so")

#=========================SUBPROJECTS============================
add_subdirectory("ROTATE_OPTIMIZATION/RotationContainerLib")
include_directories("${PROJECT_SOURCE_DIR}/ROTATE_OPTIMIZATION/RotationContainerLib")
include_directories("${PROJECT_SOURCE_DIR}/ROTATE_OPTIMIZATION")
#==============================================================

        message("[ LINK ] ROTATE OPTIMIZATION")
endfunction()

function(LINK_ONNX PROJECT_NAME)
        include_directories("${LIBRARY_DIR}/NN_LIBRARY/LIB_TORCH/onnxruntime/include/")
        target_link_libraries(ImageProcProject onnxruntime.so)
        message("[ LINK ] ONNX")
endfunction()


function(INCLUDE_PROJECT_DIRS)
        include_directories("./gui_sources")
        include_directories("./gui_sources/GRAPHICS_WINDOW")
        include_directories("./gui_sources/GRAPHICS_WINDOW_GRAPH")
        include_directories("${PROJECT_SOURCE_DIR}/LOGGER_MONITOR") 
        include_directories("${PROJECT_SOURCE_DIR}/IMAGE_PROCESSING") 
        include_directories("${PROJECT_SOURCE_DIR}/IMAGE_PROCESSING/TRACKER_ROBUST") 
        include_directories("${PROJECT_SOURCE_DIR}/UTILITIES") 
        include_directories("${PROJECT_SOURCE_DIR}/UTILITIES/COMMON") 
        include_directories("${PROJECT_SOURCE_DIR}/AIMING_MODULES") 
        include_directories("${PROJECT_SOURCE_DIR}/DEVICES") 
        include_directories("${PROJECT_SOURCE_DIR}/ROTATE_OPTIMIZATION") 
        include_directories("${PROJECT_SOURCE_DIR}/DEVICES/LaserIllumControlLib") 
        include_directories("${PROJECT_SOURCE_DIR}/DEVICES/MotorImitatorLib") 
        include_directories("${PROJECT_SOURCE_DIR}/CAMERA_INTERFACE") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/DATA_STRUCTURES") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/NETWORK_INTERFACES") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/GENERIC_MESSAGES") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/TRANSMISSION_MODULES") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/RING_BUFFER") 
        include_directories("${PROJECT_SOURCE_DIR}/TRANSMISSION_MODULES/RING_BUFFER_ADAPTERS") 
        message("[ INCLUDE ] PROJECT DIRS")
endfunction()

function(INCLUDE_STANDART_DIRS)
include_directories("/usr/include/c++/12")
#include_directories("/home/orangepi/LIBRARY/LIB_STD_INCLUDE/")
#include_directories("/home/orangepi/LIBRARY/LIB_STD/")
#include_directories("${LIBRARY_DIR}/COMMON_LIBRARRY/boost_1_68_0/boost_1_68_0")
#link_directories("${LIBRARY_DIR}/NN_LIBRARY/ONNX/onnxruntime/lib/")
#include_directories("${PROJECT_SOURCE_DIR}/PYTORCH_PROCESSING") #SUBPROJECT PYTORCH_PROCESSING
include_directories("${LIBRARY_DIR}/MATH_LIBRARY/Eigen")
include_directories("${LIBRARY_DIR}/MATH_LIBRARY/")
endfunction()


#===========================================================
        set(GUI_FILES_LIST "")
list(APPEND GUI_FILES_LIST "./gui_files/widget_processing_image_generic.ui")
list(APPEND GUI_FILES_LIST "./gui_files/widget_container_group.ui")
list(APPEND GUI_FILES_LIST "./gui_files/pictures.qrc")

        set(GUI_SOURCES_LIST "")
list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_processing_image_generic.cpp")
list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_container_group.cpp")
list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_table_group.cpp")
list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_device_control.cpp")
list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_adjustable.cpp")
list(APPEND GUI_SOURCES_LIST "./gui_sources/labelimage.cpp")

#list(APPEND GUI_SOURCES_LIST "./gui_sources/link_line.cpp")
#list(APPEND GUI_SOURCES_LIST "./gui_sources/node.cpp")
#list(APPEND GUI_SOURCES_LIST "./gui_sources/widget_scene_node_interface.cpp")
#list(APPEND GUI_SOURCES_LIST "./gui_sources/GRAPHICS_WINDOW/widget_graphics_plot.cpp")
#list(APPEND GUI_SOURCES_LIST "./gui_sources/GRAPHICS_WINDOW/widget_graphics_plot.ui")

        set(IMAGE_PROCESSING_SOURCES "")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/module_image_processing.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/tracker_centroid.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/tracker_template.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/tracker_neural.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/module_finder_moving.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/tracker_neural.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/node_contour_processing.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/optimization_threshold.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/TRACKER_ROBUST/Tracker.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/interface_rockchip_neural.cpp")
list(APPEND IMAGE_PROCESSING_SOURCES "./IMAGE_PROCESSING/node_detector_track_loss.cpp")

        set(TRANSMISSION_MODULE_SOURCES "")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/NETWORK_INTERFACES/engine_udp_interface.cpp")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/NETWORK_INTERFACES/engine_tcp_interface.cpp")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/NETWORK_INTERFACES/engine_can_interface.cpp")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/NETWORK_INTERFACES/engine_canopen_interface.cpp")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/NETWORK_INTERFACES/engine_uart_interface.cpp")
list(APPEND TRANSMISSION_MODULE_SOURCES "./TRANSMISSION_MODULES/DATA_STRUCTURES/message_command_structures_rotary.cpp")

        set(UTILITIES_SOURCES "")
list(APPEND UTILITIES_SOURCES "./UTILITIES/debug_output_filter.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/register_settings.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/engine_statistics.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/sinus_generator_class.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/COMMON/interface_pass_coord.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/COMMON/interface_image_source.cpp")
list(APPEND UTILITIES_SOURCES "./UTILITIES/COMMON/interface_node_signal_adapter.cpp")

        set(LOGGER_MODULE_SOURCES "")
list(APPEND LOGGER_MODULE_SOURCES "./LOGGER_MONITOR/DataDisplay.cpp")
list(APPEND LOGGER_MODULE_SOURCES "./LOGGER_MONITOR/SinkLoggerFTXUI.cpp")
list(APPEND LOGGER_MODULE_SOURCES "./LOGGER_MONITOR/SinkLoggerGroupFTXUI.cpp")
list(APPEND LOGGER_MODULE_SOURCES "./LOGGER_MONITOR/DeviceWatcherGeneric.cpp")

         set(DEVICE_CONTROL_SOURCES "")
list(APPEND DEVICE_CONTROL_SOURCES "./CAMERA_INTERFACE/interface_camera_hik.cpp")
list(APPEND DEVICE_CONTROL_SOURCES "./CAMERA_INTERFACE/interface_camera_rtsp.cpp")
#list(APPEND DEVICE_CONTROL_SOURCES "./CAMERA_INTERFACE/camera_interface_class.cpp")

#=========================FIND LIBRARIES=====================
        message("USER: $ENV{USER}")
        message("=============================================")
        CHECK_SET_LIB_PATH("/home/$ENV{USER}/LIBRARY"  "gcc_64" "libtorch" "opencv412")
        message("=============================================")

        link_directories("${HIK_LIB_DIR}/lib/aarch64")
        message("LINK LIBS: ${HIK_LIB_DIR}/lib/aarch64")

        list(APPEND CMAKE_PREFIX_PATH ${QT_LIB_DIR})
        list(APPEND CMAKE_PREFIX_PATH ${OPENCV_LIB_DIR})
        list(APPEND CMAKE_PREFIX_PATH ${PYTORCH_DIR})

        if($ENV{USER} MATCHES "broms")
        find_package(Qt6 COMPONENTS Widgets Network Core PrintSupport Quick Graphs QuickWidgets REQUIRED)
        endif()

        if($ENV{USER} MATCHES "orangepi")
          find_package(Qt6 COMPONENTS Widgets Network Core PrintSupport SerialBus SerialPort REQUIRED)
        endif()

        find_package(OpenCV REQUIRED )
        find_package(fmt REQUIRED)
        #find_package(Torch REQUIRED)


find_package(PkgConfig REQUIRED)
pkg_search_module(gstreamer REQUIRED IMPORTED_TARGET gstreamer-1.0>=1.4)
pkg_search_module(gstreamer-sdp REQUIRED IMPORTED_TARGET gstreamer-sdp-1.0>=1.4)
pkg_search_module(gstreamer-app REQUIRED IMPORTED_TARGET gstreamer-app-1.0>=1.4)
pkg_search_module(gstreamer-video REQUIRED IMPORTED_TARGET gstreamer-video-1.0>=1.4)
pkg_search_module(gstreamer-rtsp-server REQUIRED IMPORTED_TARGET gstreamer-rtsp-server-1.0>=1.4)

pkg_check_modules(LELY REQUIRED IMPORTED_TARGET liblely-coapp)

pkg_check_modules(FTXUI REQUIRED ftxui)
include_directories(${FTXUI_INCLUDE_DIRS})

pkg_check_modules(SPDLOG REQUIRED IMPORTED_TARGET spdlog)
include_directories(${SPDLOG_INCLUDE_DIRS})
message("SPDLOG INCLUDE: ${SPDLOG_INCLUDE_DIRS}")
message("SPDLOG INCLUDE: ${SPDLOG_LIBRARIES}")
#add_compile_definitions(${SPDLOG_CFLAGS_OTHER}) # Handles flags like -DSPDLOG_COMPILED_LIB

#=============================================================
        INCLUDE_PROJECT_DIRS()
        INCLUDE_STANDART_DIRS()
#======================LINK PROJECT===========================
        add_executable (ImageProcProject
                "main.cpp"
                "controller_process_class.cpp"
                "stream_video_rtsp.cpp"

                "./AIMING_MODULES/aiming_monitoring_module.cpp"
                "./AIMING_MODULES/node_kalman_filter.cpp"
                "./AIMING_MODULES/nodes_track_approximation.cpp"
                "./AIMING_MODULES/aiming_class.cpp"
                "./AIMING_MODULES/pid_class.cpp"
                "./AIMING_MODULES/rotate_vector_class.cpp"
                "./DEVICES/device_rotary_interface.cpp"
                "./DEVICES/device_ranger.cpp"
                "./DEVICES/device_generic_setting.cpp"
                "./ROTATE_OPTIMIZATION/rotation_data_collector.cpp"

                ${GUI_FILES_LIST}
                ${GUI_SOURCES_LIST}
                ${IMAGE_PROCESSING_SOURCES}
                ${TRANSMISSION_MODULE_SOURCES}
                ${UTILITIES_SOURCES}
                ${DEVICE_CONTROL_SOURCES}
                ${LOGGER_MODULE_SOURCES}
                )

        target_link_libraries(ImageProcProject
                      PkgConfig::gstreamer
                      PkgConfig::gstreamer-sdp
                      PkgConfig::gstreamer-app
                      PkgConfig::gstreamer-rtsp-server
                      PkgConfig::gstreamer-video)
        target_link_libraries(ImageProcProject PkgConfig::LELY)

        target_link_libraries(ImageProcProject ${FTXUI_LIBRARIES})
        target_link_libraries(ImageProcProject ${SPDLOG_LIBRARIES})

        message("=============================================")
        LINK_QT_LIBS(ImageProcProject)

        if($ENV{USER} MATCHES "broms")
        #LINK_TORCH(ImageProcProject)
        LINK_ROTATE_OPTIMIZATION(ImageProcProject)
        endif()
        LINK_HIK_VISION(ImageProcProject)
	      LINK_RKNN(ImageProcProject)
        #LINK_ONNX(ImageProcProject)
        #LINK_ARAVIS_AARCH64(ImageProcProject)
        INCLUDE_ARAVIS_HEADERS(ImageProcProject)
        #LINK_ARAVIS_X86(ImageProcProject)
        message("=============================================")
        message("OPENCV LIBS "${OpenCV_LIBS})
#==========================================================

set(RKNN_INCLUDE "/home/orangepi/LIBRARY/RKNN/rknn-toolkit2-2.3.2/rknpu2/runtime/Linux/librknn_api/include")
target_precompile_headers(ImageProcProject PRIVATE
    # Часто используемые заголовки STL
    <gst/gst.h>
    <gst/app/gstappsrc.h>
    <gst/app/gstappsink.h>
    <gst/rtsp-server/rtsp-server.h>
    <atomic>
    <opencv2/highgui.hpp>
    <opencv2/opencv.hpp>
    <opencv2/videoio.hpp>

    <vector>
    <string>
    <map>
    <queue>
    <memory>
    <cmath>
    <functional>
    <thread>
    <condition_variable>
    <mutex>
    <iostream>
    <atomic>
    <initializer_list>
    <chrono>
    <span>
    <tuple>
    <algorithm>

    <stdio.h>
    <stdlib.h>

    <QTimer>
    <QThread>
    <QFile>
    <QObject>
    <QDebug>
    <QPair>
    <QString>
    <QImage>
    <QSettings>
    <QSharedPointer>

    <Eigen/Eigen>
    <Eigen/Dense>
    <Eigen/src/Core/Matrix.h>
    <Eigen/src/Core/Matrix.h>

    <rknn_api.h>   
    #"src/common.h"
    #"src/utils/logger.h"
)

#target_link_libraries(ImageProcProject /usr/local/lib/aarch64-linux-gnu/libaravis-0.10.so)
#target_link_libraries(ImageProcProject "${CMAKE_CURRENT_SOURCE_DIR}/DEVICES/LaserIllumControlLib/libLaserControlLib.so")
#target_link_libraries(ImageProcProject "${CMAKE_CURRENT_SOURCE_DIR}/DEVICES/MotorImitatorLib/libMotorControlLib.so")
