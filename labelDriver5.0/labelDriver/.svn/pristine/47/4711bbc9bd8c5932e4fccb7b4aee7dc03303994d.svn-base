# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2019 Intel Corporation. All Rights Reserved.
#  minimum required cmake version: 3.1.0
cmake_minimum_required(VERSION 3.10.0)

project(labelDriver)

set(thirdParty $ENV{LD_PUBLISH})
include(${thirdParty}/ossLib/cmake/env.cmake)
message(STATUS "os-platform:${os}/${platform}")

# 设置静态库文件目录 动态库文件目录  可执行文件目录
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/debug/drvs)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/debug/drvs)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/debug/drvs)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY_RELEASE 	${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/Release/drvs)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/Release/drvs)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/bin/${os}/${platform}/Release/drvs)


add_subdirectory(examples)

set_property(GLOBAL PROPERTY USE_FOLDERS ON)
set_property(GLOBAL PROPERTY AUTOGEN_TARGETS_FOLDER "QtAutoGenInternal")
set_property(GLOBAL PROPERTY QT_TARGETS_FOLDER "QtInternal")






