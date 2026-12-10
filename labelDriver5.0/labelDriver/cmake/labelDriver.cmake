cmake_minimum_required(VERSION 3.10)


# 校验发布目录环境变量，避免 include 时报“找不到文件”的晦涩错误
set(thirdParty $ENV{LD_PUBLISH})
if(NOT EXISTS "${thirdParty}/ossLib/cmake/env.cmake")
	message(FATAL_ERROR "LD_PUBLISH 环境变量未设置或无效: '${thirdParty}'")
endif()

set(QT_PATH $ENV{QT_PATH})
if(DEFINED ENV{QT_PATH})
	list(APPEND CMAKE_PREFIX_PATH "$ENV{QT_PATH}")
endif()

include(${thirdParty}/ossLib/cmake/env.cmake)

include_directories(${thirdParty}/ossLib/inc)
include_directories(${thirdParty}/labelDriver5.0/include)

link_directories(${thirdParty}/ossLib/lib/${os}/${platform})
link_directories(${thirdParty}/labelDriver5.0/lib/${os}/${platform})

add_definitions(-D_USRDLL)

#去掉debug的d后缀
set(CMAKE_DEBUG_POSTFIX "d")

set(LABEL_DRV_LIBS optimized labelDriver  debug labelDriverd)

link_libraries(${LABEL_DRV_LIBS} )
#请在依赖本cmake的地方增加如下语句，放在add_executable后面
#target_link_libraries(${PROJECT_NAME} PRIVATE 
#				optimized labelDriver labelUi
#				debug labelDriverd labelUid)






