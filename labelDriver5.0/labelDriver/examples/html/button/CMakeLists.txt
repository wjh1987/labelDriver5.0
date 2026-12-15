# License: Apache 2.0. See LICENSE file in root directory.
# Copyright(c) 2019 Intel Corporation. All Rights Reserved.
#  minimum required cmake version: 3.1.0
cmake_minimum_required(VERSION 3.20.0)

set(TARGET_NAME button.ui)
project(${TARGET_NAME})


include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelUi.cmake)

set(CMAKE_PREFIX_PATH ${QT_PATH})


set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

file(GLOB LD_INC 			"../../../include/*.*")
file(GLOB LD_SRC 			"./main/*.cpp" )
file(GLOB LD_MAIN_HEADER	"./main/*.h*")
file(GLOB LD_FORMS 			"./main/*.ui")
file(GLOB LD_RESOURCES		
#main.qrc
)

#调用预编译器moc，需要使用 QT6_WRAP_CPP宏
QT6_WRAP_CPP(LD_MAIN_HEADER_MOC ${LD_MAIN_HEADER})
QT6_WRAP_UI(LD_FORMS_HEADERS ${LD_FORMS})
QT6_ADD_RESOURCES(LD_RESOURCES_RCC ${LD_RESOURCES})

include_directories(./)
include_directories(./main)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug/uis)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug/uis)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release/uis)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release/uis)


add_library(${TARGET_NAME} SHARED ${LD_SRC} 
	${LD_MAIN_HEADER_MOC} 
	${LD_MAIN_HEADER}
    ${LD_FORMS_HEADERS}
	${LD_FORMS}
	${LD_RESOURCES_RCC}
	${LD_RESOURCES})

target_link_libraries(${TARGET_NAME} PRIVATE ${Qt6Widgets_LIBRARIES} Qt6::Widgets)
target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_UI_LIBS})
target_link_libraries(${TARGET_NAME} ${Qt5Widgets_LIBRARIES}  ${Qt5Charts_LIBRARIES} ${Qt5OpenGL_LIBRARIES})


# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./labelDeviceView.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/../")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"")		

set_target_properties (${PROJECT_NAME} PROPERTIES
FOLDER "examples\\html"
)

set(CMAKE_INSTALL_PREFIX ${PUBLISH_DIR})
message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>/uis
)


addVersion(${TARGET_NAME} 5 0 0 button)

