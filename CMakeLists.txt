cmake_minimum_required(VERSION 3.16)
project(ai-chat VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── 输出目录 ──────────────────────────────────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# ── nlohmann/json (header-only, 已内置在 src/nlohmann/json.hpp) ────────────────
# 无需下载，无需安装，直接使用本地文件

# ── HTTP 库：Windows 用 WinHTTP（零依赖），其他平台用 libcurl ────────────────
if (WIN32)
    set(HTTP_LIBS winhttp ws2_32)
    message(STATUS "HTTP backend: WinHTTP (built-in, no external dependency)")
else()
    find_package(CURL REQUIRED)
    set(HTTP_LIBS CURL::libcurl)
    message(STATUS "HTTP backend: libcurl ${CURL_VERSION_STRING}")
endif()

# ── 可执行文件 ────────────────────────────────────────────────────────────────
add_executable(ai-chat src/main.cpp)

# src 目录已在 include 路径中，nlohmann/json.hpp 自动可见
target_include_directories(ai-chat PRIVATE src)

target_link_libraries(ai-chat PRIVATE ${HTTP_LIBS})

# Windows 设置
if (WIN32)
    target_compile_definitions(ai-chat PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN)
    if (MSVC)
        set_property(TARGET ai-chat PROPERTY
            MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    endif()
endif()

# ── 安装 ──────────────────────────────────────────────────────────────────────
install(TARGETS ai-chat DESTINATION bin)

message(STATUS "")
message(STATUS "  Build type : ${CMAKE_BUILD_TYPE}")
message(STATUS "  Output dir : ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}")
message(STATUS "")
