# JHSolidCore 公共头文件展示工程
#
# 仅用于在 IDE(Visual Studio) 解决方案中, 把 JHSolidCoreAPI 目录下的公共头文件
# 显示到一个空(不参与编译/链接)工程里, 方便浏览接口定义。
# 该目标不产生任何构建输出, 也不会被链接到其它产物。

cmake_minimum_required(VERSION 3.10)

set(TARGET_NAME JHSolidCoreAPI)
project(${TARGET_NAME})

# 收集当前目录下的所有公共头文件
file(GLOB JHSOLID_CORE_API_HEADERS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

# 用 SOURCES 把头文件挂到自定义目标上: 不在编译/链接图中, 仅在解决方案资源管理器中可见
add_custom_target(${TARGET_NAME} SOURCES ${JHSOLID_CORE_API_HEADERS})

# 按相对目录在工程内分组(顶层头文件直接显示在工程根下)
source_group_by_dir(JHSOLID_CORE_API_HEADERS)

# 归入解决方案的 "API" 文件夹, 与测试工程区分开
set_target_properties(${TARGET_NAME} PROPERTIES FOLDER "API")
