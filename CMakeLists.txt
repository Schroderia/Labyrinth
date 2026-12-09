cmake_minimum_required(VERSION 3.10.0)
project(code VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

# 1. 显式列出你的源文件
add_executable(maze_game 
    src/main.cpp
    src/GameController.cpp
    src/MapManager.cpp
    src/PathFinder.cpp
    src/Renderer.cpp
)

# 2. 包含你自己项目的头文件目录
target_include_directories(maze_game PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ==================== 新增：raylib 配置 ====================
# 告诉 CMake 你的 MSYS2/MinGW64 环境根目录在哪里
set(CMAKE_PREFIX_PATH "D:/mingw64" ${CMAKE_PREFIX_PATH})

# 寻找 raylib 库 (REQUIRED 表示找不到就直接报错终止)
find_package(raylib REQUIRED)

# 链接 raylib 到你的项目
target_link_libraries(maze_game PRIVATE raylib)

# 链接 Windows 下必需的底层系统库
if(WIN32)
    target_link_libraries(maze_game PRIVATE winmm gdi32 opengl32)
endif()
# ==========================================================

# 3. 把可执行文件输出到 build 目录下（方便找）
set_target_properties(maze_game PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)