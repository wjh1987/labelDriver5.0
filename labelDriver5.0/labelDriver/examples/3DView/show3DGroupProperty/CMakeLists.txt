cmake_minimum_required(VERSION 3.10.0)

set(TARGET_NAME show3DGroupProperty.ui)
project(${TARGET_NAME})

include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelUi.cmake)

set(CMAKE_PREFIX_PATH ${QT_PATH})

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

file(GLOB LD_INC 				"../../../include/*.*")
file(GLOB LD_SRC 				"./main/*.cpp")
file(GLOB LD_MAIN_HEADER		"./main/*.h*")
file(GLOB LD_FORMS 				"./main/*.ui")
file(GLOB LD_RESOURCES)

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
target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd)
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_UI_LIBS})

# 调试时复用 3DShow 的配置（show3DGroupProperty 作为其中一个子控件加载）
set_property(TARGET ${TARGET_NAME} PROPERTY VS_DEBUGGER_COMMAND "./labelDeviceView.exe")
set_property(TARGET ${TARGET_NAME} PROPERTY VS_DEBUGGER_COMMAND_ARGUMENTS "${CMAKE_CURRENT_LIST_DIR}/../3DShow/config/labelDriver.cfg")
set_property(TARGET ${TARGET_NAME} PROPERTY VS_DEBUGGER_WORKING_DIRECTORY "$(OutDir)/../")
set_property(TARGET ${TARGET_NAME} PROPERTY VS_DEBUGGER_ENVIRONMENT "")

set_target_properties(${PROJECT_NAME} PROPERTIES
FOLDER "examples\\3Dview"
)
