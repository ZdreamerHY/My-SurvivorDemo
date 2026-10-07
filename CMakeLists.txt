cmake_minimum_required(VERSION 3.16)
project(SurvivorDemo LANGUAGES CXX)

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# C++ 标准 & 编译选项
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)  # 严格用 -std=c++17，不用 GNU 扩展

# 输出目录统一放在 build/bin，方便调试时找 exe
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_DEBUG ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_RELEASE ${CMAKE_BINARY_DIR}/bin)

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 第三方库（通过 vcpkg + CMAKE_TOOLCHAIN_FILE 引入）
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# ⚠️ vcpkg 安装的是 SFML 3.0.2，不是 2.6！
# ⚠️ SFML 3 组件名首字母大写：Graphics 不是 graphics
find_package(SFML 3 COMPONENTS Graphics Window System Audio REQUIRED)
find_package(EnTT CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 源文件收集
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 自动收集 src/ 下所有 .cpp 文件
# ⚠️ 新增 .cpp 文件后需重新 CMake Configure（CMake 不会自动检测新文件）
file(GLOB_RECURSE SOURCES "src/*.cpp")

set(SIMULATION_SOURCES
    src/systems/CollisionSystem.cpp src/systems/CombatSystem.cpp
    src/systems/EnemySpawnSystem.cpp src/systems/EnemyAISystem.cpp
    src/systems/MovementSystem.cpp src/systems/LifeTimeSystem.cpp)
foreach(source IN LISTS SIMULATION_SOURCES)
    list(REMOVE_ITEM SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/${source}")
endforeach()
add_library(SurvivorSimulation STATIC ${SIMULATION_SOURCES})
target_include_directories(SurvivorSimulation PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(SurvivorSimulation PUBLIC SFML::Graphics SFML::Audio EnTT::EnTT)

add_executable(SurvivorDemo ${SOURCES})

# Windows 下隐藏控制台黑窗口（正式游戏不需要终端）
# 开发阶段建议注释掉这两行，方便看 cout/stderr 输出调试
if(WIN32)
    if(MINGW)
        target_link_options(SurvivorDemo PRIVATE -mwindows)
    endif()
endif()

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 头文件搜索路径
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
target_include_directories(SurvivorDemo PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 链接第三方库
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
target_link_libraries(SurvivorDemo PRIVATE
    SurvivorSimulation
    SFML::Graphics
    SFML::Window
    SFML::System
    SFML::Audio
    EnTT::EnTT
    nlohmann_json::nlohmann_json
    ws2_32
)

include(CTest)
if(BUILD_TESTING)
    add_executable(SurvivorTests tests/SimulationTests.cpp)
    target_link_libraries(SurvivorTests PRIVATE SurvivorSimulation)
    add_test(NAME simulation_regressions COMMAND SurvivorTests)
    set_tests_properties(simulation_regressions PROPERTIES
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}")
    # A manual diagnostic, not a passing-correctness test of the UDP protocol.
    add_executable(SurvivorNetworkAudit tests/NetworkAudit.cpp src/net/NetworkManager.cpp)
    target_include_directories(SurvivorNetworkAudit PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
    target_link_libraries(SurvivorNetworkAudit PRIVATE ws2_32)
endif()

find_package(OpenGL REQUIRED)
add_executable(SurvivorBenchmark benchmarks/CollisionBenchmark.cpp)
target_link_libraries(SurvivorBenchmark PRIVATE SurvivorSimulation OpenGL::GL)
target_compile_definitions(SurvivorBenchmark PRIVATE
    SURVIVOR_BUILD_TYPE="${CMAKE_BUILD_TYPE}")

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 编译警告（帮助尽早发现错误）
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
if(MINGW OR UNIX)
    target_compile_options(SurvivorSimulation PRIVATE
        -Wall -Wextra -Wshadow -Wnon-virtual-dtor -Wold-style-cast
        -Wcast-align -Wunused -Woverloaded-virtual -Wpedantic)
    target_compile_options(SurvivorDemo PRIVATE
        -Wall -Wextra -Wshadow -Wnon-virtual-dtor
        -Wold-style-cast -Wcast-align -Wunused
        -Woverloaded-virtual -Wpedantic
        # 不开 -Werror，开发阶段警告不阻塞编译
    )
endif()

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# 资源文件复制（assets → build/bin/assets）
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
add_custom_command(TARGET SurvivorDemo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets"
    COMMENT "Copying assets to output directory"
)

# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# DLL 部署
# ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
# vcpkg + MinGW 动态链接模式下，vcpkg 会自动部署需要的 DLL
# （编译时可见 "deploying dependencies" 消息），不需要手动复制
#
# 如果 vcpkg 自动部署没生效，手动方案：
#   把 D:/vcpkg/installed/x64-mingw-dynamic/bin/*.dll 复制到 build/bin/
#   把 D:/vcpkg/installed/x64-mingw-dynamic/debug/bin/*.dll 也复制过去
#   两套 DLL 名字不同（debug 版带 -d 后缀），不会冲突
