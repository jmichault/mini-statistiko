cmake_minimum_required(VERSION 3.19)

set(CMAKE_BUILD_TYPE Debug)

project(correl LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")


set(CMAKE_INCLUDE_CURRENT_DIR ON)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# QtCreator supports the following variables for Android, which are identical to qmake Android variables.
# Check https://doc.qt.io/qt/deployment-android.html for more information.
# They need to be set before the find_package( ...) calls below.

#if(ANDROID)
#    set(ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android")
#    if (ANDROID_ABI STREQUAL "armeabi-v7a")
#        set(ANDROID_EXTRA_LIBS
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libcrypto.so
#            ${CMAKE_CURRENT_SOURCE_DIR}/path/to/libssl.so)
#    endif()
#endif()

find_package(QT NAMES Qt6 COMPONENTS Widgets REQUIRED)
find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Widgets REQUIRED)

set(PROJECT_SOURCES
        eval.cpp
        eval.h
        main.cpp
        mainwindow.cpp
        mainwindow.h
        qdsvtablemodel.h
        qdsvtablemodel.cpp
        mainwindow.ui
        mainwindow.h
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(correl
        ${PROJECT_SOURCES}
    )
else()
    if(ANDROID)
        add_library(correl SHARED
            ${PROJECT_SOURCES}
        )
    else()
        add_executable(correl
            ${PROJECT_SOURCES}
        )
    endif()
endif()

find_package(MPFR REQUIRED)
message(STATUS "MPFR Found: ${MPFR_FOUND}")
#target_link_libraries(correl ${MPFR_LIBRARIES})

target_link_libraries(correl PRIVATE Qt${QT_VERSION_MAJOR}::Widgets ${MPFR_LIBRARIES} )

