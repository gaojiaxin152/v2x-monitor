cmake_minimum_required(VERSION 3.20)
project(v2x_agent VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 依赖
find_package(Threads REQUIRED)

# 第三方（通过 FetchContent）
include(FetchContent)

FetchContent_Declare(
  nlohmann_json
  GIT_REPOSITORY https://github.com/nlohmann/json.git
  GIT_TAG        v3.11.2
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
  mosquitto
  GIT_REPOSITORY https://github.com/eclipse/mosquitto.git
  GIT_TAG        v2.0.18
)
# mosquitto 仅使用客户端库
set(WITH_BROKER OFF CACHE BOOL "" FORCE)
set(WITH_APPS OFF CACHE BOOL "" FORCE)
set(WITH_PLUGINS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(mosquitto)

# Agent 源文件
add_executable(v2x_agent
  src/main.cpp
  src/collector.cpp
  src/metrics.cpp
  src/heartbeat.cpp
  src/mqtt_client.cpp
  src/config.cpp
)

target_include_directories(v2x_agent PRIVATE include)
target_link_libraries(v2x_agent
  PRIVATE
    Threads::Threads
    nlohmann_json::nlohmann_json
    mosquitto
)

# 安装
install(TARGETS v2x_agent DESTINATION bin)
install(FILES config/agent.json DESTINATION etc/v2x-agent)
