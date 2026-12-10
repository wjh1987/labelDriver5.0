# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2019 Intel Corporation. All Rights Reserved.
#  minimum required cmake version: 3.1.0
cmake_minimum_required(VERSION 3.10.0)

set(TARGET_NAME backgroundTest)
project(${TARGET_NAME})


include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelDriver.cmake)

file(GLOB LD_SRC 	"./*.*")
file(GLOB LD_INC 	"../../../include/*.*")
file(GLOB LD_MAIN 	"./main/*.*")

include_directories(./)
include_directories(./main)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)

add_executable(${TARGET_NAME} ${LD_SRC} ${LD_INC} ${LD_MAIN} )

target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_DRV_LIBS})

add_dependencies(${TARGET_NAME} "logFile.drv")

# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./backgroundTest.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/../../../config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"${CMAKE_CURRENT_LIST_DIR}/../../../thirdParty/vld/lib/${os}/${platform}")		
				
set_target_properties (${TARGET_NAME} PROPERTIES
FOLDER "testMain"
)

set(CMAKE_INSTALL_PREFIX ${PUBLISH_DIR})
message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>
)


