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

# RelWithDebInfo（优化 + 调试符号）：沿用 Release 的输出目录布局，
# 统一落到 bin/<os>/<platform>/RelWithDebInfo 下（uis/drvs/根目录结构与 Release 一致），
# 这样可直接从 bin/<os>/<platform>/RelWithDebInfo 运行并在 VS 中带符号调试。
function(mirrorRelWithDebInfoDir dir)
	get_property(_targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
	foreach(_target IN LISTS _targets)
		foreach(_kind RUNTIME LIBRARY ARCHIVE)
			get_target_property(_rel ${_target} ${_kind}_OUTPUT_DIRECTORY_RELEASE)
			if(_rel AND NOT _rel STREQUAL "_rel-NOTFOUND")
				string(REPLACE "/Release" "/RelWithDebInfo" _rwd "${_rel}")
				set_target_properties(${_target} PROPERTIES ${_kind}_OUTPUT_DIRECTORY_RELWITHDEBINFO "${_rwd}")
			endif()
		endforeach()
	endforeach()
	get_property(_subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
	foreach(_sub IN LISTS _subdirs)
		mirrorRelWithDebInfoDir("${_sub}")
	endforeach()
endfunction()
mirrorRelWithDebInfoDir(${CMAKE_CURRENT_SOURCE_DIR})






