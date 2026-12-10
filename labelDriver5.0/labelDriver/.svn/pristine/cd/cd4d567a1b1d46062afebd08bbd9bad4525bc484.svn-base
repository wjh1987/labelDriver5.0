# 指定版本和项目
cmake_minimum_required(VERSION 3.10)

set(TARGET_NAME labelDeviceView)
project(${TARGET_NAME} )

include(${CMAKE_CURRENT_LIST_DIR}/../../../cmake/labelUi.cmake)

set(CMAKE_PREFIX_PATH $ENV{QT_PATH})


set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)


find_package(Qt6 COMPONENTS Widgets REQUIRED)

file(GLOB LD_INC 			"../../../include/*.*")
file(GLOB LD_SRC 			"./main/*.cpp" )
file(GLOB LD_MAIN_HEADER	"./main/*.h")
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

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_DEBUG  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/debug)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY_RELEASE  ${CMAKE_CURRENT_LIST_DIR}/../../../bin/${os}/${platform}/Release)


add_executable(${TARGET_NAME} WIN32
	${LD_SRC} 
	${LD_MAIN_HEADER_MOC} 
	${LD_MAIN_HEADER}
    ${LD_FORMS_HEADERS}
	${LD_FORMS}
	${LD_RESOURCES_RCC}
	${LD_RESOURCES}
)

target_link_libraries(${TARGET_NAME} PRIVATE ${Qt6Widgets_LIBRARIES} Qt6::Widgets)
target_link_libraries(${TARGET_NAME} PRIVATE optimized ossLib debug ossLibd )
target_link_libraries(${TARGET_NAME} PRIVATE ${LABEL_UI_LIBS})

# 配置命令行参数
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND	"./labelDeviceView.exe")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_COMMAND_ARGUMENTS	"${CMAKE_CURRENT_LIST_DIR}/config/labelDriver.cfg")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_WORKING_DIRECTORY	"$(OutDir)/")
set_property(TARGET  ${TARGET_NAME} PROPERTY   VS_DEBUGGER_ENVIRONMENT	"")		



set_target_properties (${TARGET_NAME} PROPERTIES
FOLDER "testMain"
)

set(CMAKE_INSTALL_PREFIX ${PUBLISH_DIR})
message(STATUS "PUBLISH_DIR dir:${PUBLISH_DIR}")
install(TARGETS ${TARGET_NAME}
	RUNTIME DESTINATION ${PUBLISH_DIR}/labelDriver5.0/examples/${os}/${platform}/$<CONFIG>
)

addVersion(${TARGET_NAME} 5 0 0 labelDeviceView)

# 生成后把 Qt 运行库拷贝到可执行文件目录，便于直接运行
# 根据构建配置自动选择 Debug/Release 版 Qt 库：Debug 部署 *d.dll，其余配置部署发布版
get_filename_component(QT6_BIN_DIR "${Qt6_DIR}/../../../bin" ABSOLUTE)
find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${QT6_BIN_DIR}" "$ENV{QT_PATH}/bin")
if(WIN32 AND WINDEPLOYQT_EXECUTABLE)
	add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
		COMMAND ${WINDEPLOYQT_EXECUTABLE}
			$<IF:$<CONFIG:Debug>,--debug,--release>
			--no-translations --no-system-d3d-compiler
			"$<TARGET_FILE:labelDeviceView>"
		COMMENT "Deploying Qt runtime for labelDeviceView($<CONFIG>)"
	)
endif()

# 运行时依赖库：从发布目录拷贝到可执行文件输出目录
# copy_if_different 在目标文件缺失或内容不一致时会拷贝，内容一致时跳过
# 根据构建配置自动选择 Debug/Release 版本(ossLib为静态库，无需拷贝)
add_custom_command(TARGET ${TARGET_NAME} POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"$<IF:$<CONFIG:Debug>,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Debug/labelDriverd.dll,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Release/labelDriver.dll>"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>"
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		"$<IF:$<CONFIG:Debug>,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Debug/labelUid.dll,${thirdParty}/labelDriver5.0/bin/${os}/${platform}/Release/labelUi.dll>"
		"$<TARGET_FILE_DIR:${TARGET_NAME}>"
	COMMENT "检查并拷贝 labelDriver/labelUi 运行时库"
)