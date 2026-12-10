cmake_minimum_required(VERSION 3.10)

set(CMAKE_INSTALL_PREFIX $ENV{LD_PUBLISH} CACHE PATH "Installation directory" FORCE)
set(PUBLISH_DIR $ENV{LD_PUBLISH})

IF(DEFINED ENV{OSS_C_COMPLIER})
	set(CMAKE_C_COMPILER $ENV{OSS_C_COMPLIER})
    MESSAGE(STATUS "Set CMAKE_C_COMPILER to ${CMAKE_C_COMPILER} by environment")
ELSE()
	MESSAGE(STATUS "Set CMAKE_C_COMPILER to ${CMAKE_C_COMPILER} by default")
ENDIF()

IF(DEFINED ENV{OSS_CXX_COMPLIER})
	set(CMAKE_CXX_COMPILER $ENV{OSS_CXX_COMPLIER})
    MESSAGE(STATUS "Set CMAKE_CXX_COMPILER to ${CMAKE_CXX_COMPILER} by environment")
ELSE()
	MESSAGE(STATUS "Set CMAKE_CXX_COMPILER to ${CMAKE_CXX_COMPILER} by default")
ENDIF()

MESSAGE(STATUS "c complier:${CMAKE_C_COMPILER}")
MESSAGE(STATUS "cxx complier:${CMAKE_CXX_COMPILER}")

set( CMAKE_CXX_FLAGS "-std=c++11" )

set(CMAKE_DEBUG_POSTFIX "d")
IF (DEBUG)
	add_definitions(-D__DEBUG__)
	set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -g")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g")
ENDIF()
#要求支持c++11
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++11")
#add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/source-charset:utf-8>")
add_compile_options(/utf-8)

#设置平台
#CMAKE_GENERATOR_PLATFORM 是针对vs的设置
#message(STATUS "CMAKE_GENERATOR_PLATFORM: ${CMAKE_GENERATOR_PLATFORM}")
#OR ${CMAKE_GENERATOR_PLATFORM} STREQUAL ""
IF(NOT DEFINED ENV{CMAKE_GENERATOR_PLATFORM})
	set(platform "none")
ELSE()
	set(platform ${CMAKE_GENERATOR_PLATFORM})
ENDIF()

IF(DEFINED CMAKE_CL_64)
	if(CMAKE_CL_64)
		set(platform "x64")
		message(STATUS "Current Platform is ${platform}")
	else(CMAKE_CL_64)
		set(platform "x86")
		message(STATUS "Current Platform is ${platform}")
	endif(CMAKE_CL_64)
ENDIF()



IF(${platform} STREQUAL "none")	
	IF(DEFINED PLATFORM )
		set(platform ${PLATFORM})
	ELSEIF(DEFINED ENV{PLATFORM} )
		set(platform $ENV{PLATFORM})
	ELSE()
		set(platform "x64")
	ENDIF()
ENDIF()

IF (CMAKE_SYSTEM_NAME MATCHES "Linux")
	set(os "linux")
	add_definitions(-DLINUX_OS)
ELSEIF (CMAKE_SYSTEM_NAME MATCHES "Windows")
	set(os "windows")
	add_definitions(-DWINDOWS_OS)
	#专门针对windows.h和winsock2.h冲突的宏定义
	add_definitions(-DWIN32_LEAN_AND_MEAN)

#mac system is Darwin
ELSEIF (CMAKE_SYSTEM_NAME MATCHES "Darwin")
	add_definitions(-DMACOS)
	set(os "macos")
ELSEIF (CMAKE_SYSTEM_NAME MATCHES "iOS")
	add_definitions(-DIOS)
	set(os "ios")
ELSEIF (CMAKE_SYSTEM_NAME MATCHES "Android")
	add_definitions(-DANDROID_OS)
	set(os "android")
ELSEIF (CMAKE_SYSTEM_NAME MATCHES "FreeBSD")
	add_definitions(-DFREEBSD_OS)

ELSE ()
	MESSAGE(STATUS "other os: ${CMAKE_SYSTEM_NAME}")
	#FATAL_ERROR("unknow os")
	set(os "windows")
	add_definitions(-DWINDOWS_OS)
	#专门针对windows.h和winsock2.h冲突的宏定义
	add_definitions(-DWIN32_LEAN_AND_MEAN)
ENDIF (CMAKE_SYSTEM_NAME MATCHES "Linux")



set(OSS_LIBS_D ossLibd)
set(OSS_LIBS ossLib )

if(NOT nolinkOssLib)
link_libraries(optimized ossLib debug ossLibd)
endif()

MESSAGE(STATUS "c complier:${CMAKE_C_COMPILER}")
message(STATUS "current os:${os}")
message(STATUS "plat form: ${platform}")
message(STATUS "install dir:${CMAKE_INSTALL_PREFIX}")
#请在依赖本cmake的地方增加如下语句，放在add_executable后面

#target_link_libraries(${PROJECT_NAME} PRIVATE 
#				optimized  ossLib 
#				debug  ossLibd )


#以下定义常用的宏
# 获取目录下的子目录名
# subdirnamelist 子目录名称列表，输出变量，调用处定义，填充时不能加${}
# targetdir      目标路径，为全路径
macro(SUBDIRNAMELIST_MACRO subdirnamelist targetdir)
    # message(STATUS "macro subdirnamelist = ${subdirnamelist}")
    # message(STATUS "macro targetdir = ${targetdir}")
    file(GLOB children ${targetdir}/*) # 获取目标路径下的内容，深度为1
    # message(STATUS "macro children = ${children}")
    set(dirlist "")
    foreach(child ${children})
        file(RELATIVE_PATH child_name ${targetdir} ${child}) # 通过相对路径计算获取名称
        # message(STATUS "macro child = ${child_name}")
        # message(STATUS "targetdir/child = ${targetdir}/${child_name}")
        if(IS_DIRECTORY ${targetdir}/${child_name})
            # message(STATUS "yes dir : targetdir/child = ${targetdir}/${child_name}")
            list(APPEND dirlist ${child_name})
        endif()
    endforeach()
    list(APPEND ${subdirnamelist} ${dirlist})
    # message(STATUS "macro dirlist = ${dirlist}")
    # message(STATUS "macro subdirnamelist = ${subdirnamelist}")
endmacro()
 
# 获取目录下是否有CMakeLists
# hascmakelist 是否含有CMakeLists.txt，输出变量，调用处定义，填充时不能加${}
# targetdir    目标路径，为全路径
macro(CHECK_DIR_HAS_CMAKELIST hascmakelist targetdir)
    # message(STATUS "macro check has cmakelist targetdir = ${targetdir}")
    set(${hascmakelist} FALSE)
    if(IS_DIRECTORY ${targetdir})
        # message(STATUS "macro check has cmakelist is dir, targetdir = ${targetdir}")
        if(EXISTS ${targetdir}/CMakeLists.txt)
            set(${hascmakelist} TRUE)
        endif()
    else()
        message(FATAL_ERROR "Invalid dir para: targetdir = ${targetdir}")
    endif()
endmacro()
 
# 为含有CMakeList的子目录添加add_subdirectory调用
# 自动识别调用处所在目录有哪些子目录，并为还有CMakeLists.txt的子目录添加add_sundirectory调用
macro(ADD_SUBDIRECTORY_MACRO)
    set(subdirnamelisttemp "")
    SUBDIRNAMELIST_MACRO(subdirnamelisttemp ${CMAKE_CURRENT_SOURCE_DIR})
    # message(STATUS "macro add_subdir subdirnamelisttemp = ${subdirnamelisttemp}")
    foreach(subdir ${subdirnamelisttemp})
        # message(STATUS "macro add_subdir subdir = ${subdir}")
        set(hascmakelisttemp FALSE)
        CHECK_DIR_HAS_CMAKELIST(hascmakelisttemp ${CMAKE_CURRENT_SOURCE_DIR}/${subdir})
        # message(STATUS "macro add_subdir hascmakelisttemp = ${hascmakelisttemp}")
        if(${hascmakelisttemp})
            # message(STATUS "macro add_subdir go to add_subdir = ${subdir}")
            add_subdirectory(${subdir})
        endif()
    endforeach()
endmacro()

# 添加source_group函数宏，用户建立目录结构
macro(source_group_by_dir source_files)       
	set(sgbd_cur_dir ${CMAKE_CURRENT_SOURCE_DIR}/)
	foreach(sgbd_file ${${source_files}})
		string(REGEX REPLACE ${sgbd_cur_dir} "" sgbd_fpath ${sgbd_file})
		string(REGEX REPLACE "[^/\\\\]+$" "" sgbd_group_name ${sgbd_fpath})
		if(sgbd_group_name)
			string(REPLACE "/"   "\\\\"  sgbd_group_name_normal ${sgbd_group_name})
			source_group(${sgbd_group_name_normal} FILES ${sgbd_file})
		endif(sgbd_group_name)	
	endforeach(sgbd_file)
endmacro(source_group_by_dir)

# #########################################################
# add version info
function(addVersion target versionMajor versionMinor verPatch copyRight)
	set(OSS_VERSION_MAJOR ${versionMajor})
	set(OSS_VERSION_MINOR ${versionMinor})
	set(OSS_VERSION_PATCH ${verPatch})
	set(OSS_VERSION_TWEAK 0)
	set(OSS_TARGET_NAME ${target})
	set(OSS_COMPANY_NAME ${copyRight})
	configure_file(${CMAKE_CURRENT_FUNCTION_LIST_DIR}/version.rc.in ${CMAKE_CURRENT_LIST_DIR}/version.rc)
	
	target_sources(${target} PRIVATE ${CMAKE_CURRENT_LIST_DIR}/version.rc)
	set_target_properties(${target}  PROPERTIES   
			VERSION ${versionMajor}.${versionMinor}.${verPatch} 
			SOVERSION ${OSS_VERSION_TWEAK}
			NO_SONAME 1
	)
	
	message(STATUS "CMAKE_CURRENT_FUNCTION_LIST_DIR:${CMAKE_CURRENT_FUNCTION_LIST_DIR}")
	message(STATUS "CMAKE_CURRENT_LIST_DIR:${CMAKE_CURRENT_LIST_DIR}")
	message(STATUS "config version ${CMAKE_CURRENT_LIST_DIR}/version.rc" )
	message(STATUS "version info ${OSS_TARGET_NAME} ${OSS_VERSION_MAJOR}.${OSS_VERSION_MINOR}.${OSS_VERSION_PATCH}.${OSS_VERSION_TWEAK}" )
endfunction(addVersion)