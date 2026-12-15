# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2019 Intel Corporation. All Rights Reserved.
#  minimum required cmake version: 3.1.0
cmake_minimum_required(VERSION 3.10.0)

set(TARGET_NAME jpgDecoder.drv)
project(${TARGET_NAME})

include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelDriver.cmake)

file(GLOB LD_SRC 	"./*.*")

include_directories(./)
include_directories(${thirdParty}/libjpeg/libjpeg-turbo/include)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug/drvs)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug/drvs)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release/drvs)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release/drvs)


add_library(${TARGET_NAME} SHARED  ${LD_SRC} ${LD_INC})

target_link_directories(${TARGET_NAME} PRIVATE ${thirdParty}/libjpeg/libjpeg-turbo/lib/${os}/${platform})
# 第三方库只提供 Debug/Release 两套目录，RelWithDebInfo 等其余配置复用 Release 版
target_link_directories(${TARGET_NAME} PRIVATE
	$<IF:$<CONFIG:Debug>,${thirdParty}/libjpeg/libjpeg-turbo/lib/${os}/${platform}/Debug,${thirdParty}/libjpeg/libjpeg-turbo/lib/${os}/${platform}/Release>)

target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_DRV_LIBS})
target_link_libraries(${TARGET_NAME} PRIVATE optimized  ossLib debug  ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE optimized  turbojpeg-static debug  turbojpeg-staticd )

# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./consoleTest.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/../config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/../")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"")		

set_target_properties (${TARGET_NAME} PROPERTIES
FOLDER "examples\\decoder"
)

set(CMAKE_INSTALL_PREFIX ${PUBLISH_DIR})
message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>/drvs
)




