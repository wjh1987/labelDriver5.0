# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2019 Intel Corporation. All Rights Reserved.
#  minimum required cmake version: 3.1.0
cmake_minimum_required(VERSION 3.10.0)

set(TARGET_NAME consoleTest)
project(${TARGET_NAME})

include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelDriver.cmake)

file(GLOB LD_SRC 	"./*.*")
file(GLOB LD_INC 	"../../../include/*.*")
file(GLOB LD_MAIN 	"./main/*.*")

include_directories(./)
include_directories(./main)
#include_directories(${thirdParty}/vld/include/)


link_directories(${thirdParty}/vld/lib/${os}/${platform})

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)


add_executable(${TARGET_NAME} ${LD_SRC} ${LD_INC} ${LD_MAIN} )

target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_DRV_LIBS})
#target_link_libraries(${TARGET_NAME} PRIVATE optimized vld	debug vld)

# 运行时依赖库：从发布目录拷贝到可执行文件输出目录
# copy_if_different 在目标文件缺失或内容不一致时会拷贝，内容一致时跳过
set(LD_RUNTIME_DLL
	"$<IF:$<CONFIG:Debug>,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Debug/labelDriverd.dll,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Release/labelDriver.dll>"
)

add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"${LD_RUNTIME_DLL}"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>"
	COMMENT "检查并拷贝 labelDriver 运行时库"
)

if(TARGET logFile.drv)
	add_dependencies(${TARGET_NAME} "logFile.drv")
endif()

# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./consoleTest.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"PATH=${thirdParty}/vld/lib/${os}/${platform};%PATH%")
				
set_target_properties (${TARGET_NAME} PROPERTIES
FOLDER "testMain"
)

message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>
)


addVersion(${TARGET_NAME} 5 0 6 labelDriver)

