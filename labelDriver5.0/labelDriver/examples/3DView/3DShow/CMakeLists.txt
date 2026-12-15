cmake_minimum_required(VERSION 3.10.0)

set(TARGET_NAME show3D.ui)
project(${TARGET_NAME})


include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelUi.cmake)

# algorithmBase：三角面片(triangle3D)/线段(lineSegment)类型与 STL/PLY 文件读写
set(ALGORITHM_BASE ${thirdParty}/algorithmBase)
if(NOT EXISTS "${ALGORITHM_BASE}/inc/algorithmBase/stlFile.h")
	message(FATAL_ERROR "algorithmBase 不存在: '${ALGORITHM_BASE}'")
endif()
include_directories(${ALGORITHM_BASE}/inc)
link_directories(${ALGORITHM_BASE}/lib/${os}/${platform})

# JHSolidCore 公共类型(JH::Model)：getModel 消息使用
set(JH_SOLIDCORE_API ${CMAKE_CURRENT_LIST_DIR}/../../../../../JHSolidCore/JHSolidCoreAPI)
if(NOT EXISTS "${JH_SOLIDCORE_API}/JHSolidCoreDef.h")
	message(FATAL_ERROR "JHSolidCoreAPI 不存在: '${JH_SOLIDCORE_API}'")
endif()
include_directories(${JH_SOLIDCORE_API})


set(CMAKE_PREFIX_PATH ${QT_PATH})


set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 COMPONENTS Widgets OpenGL OpenGLWidgets REQUIRED)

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

target_link_libraries(${TARGET_NAME} PRIVATE ${Qt6Widgets_LIBRARIES} Qt6::Widgets Qt6::OpenGL Qt6::OpenGLWidgets)
target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE optimized algorithmBase debug algorithmBased )
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_UI_LIBS})


# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./labelDeviceView.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/../")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"")		

set_target_properties (${PROJECT_NAME} PROPERTIES
FOLDER "examples\\3Dview"
)

# 拷贝 Qt OpenGL 运行库与测试数据到运行目录（exe 所在目录）
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"$<IF:$<CONFIG:Debug>,${QT_PATH}/bin/Qt6OpenGLd.dll,${QT_PATH}/bin/Qt6OpenGL.dll>"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>/.."
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"$<IF:$<CONFIG:Debug>,${QT_PATH}/bin/Qt6OpenGLWidgetsd.dll,${QT_PATH}/bin/Qt6OpenGLWidgets.dll>"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>/.."
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		"${CMAKE_CURRENT_LIST_DIR}/testData"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>/../testData"
	COMMAND ${CMAKE_COMMAND} -E copy_directory
		"${CMAKE_CURRENT_LIST_DIR}/img"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>/../img"
	COMMENT "拷贝3DShow运行时依赖与测试数据"
)

set(CMAKE_INSTALL_PREFIX ${PUBLISH_DIR})
message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>/uis
)

addVersion(${TARGET_NAME} 5 0 0 ${TARGET_NAME})
