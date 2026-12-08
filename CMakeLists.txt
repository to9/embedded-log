cmake_minimum_required(VERSION 3.14)

# 版本号与 src/log.h 中的 LOG_VERSION 保持一致
project(embedded-log VERSION 2.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 静态库：纯 C、零依赖，仅 log.c 参与编译，头文件在 src/ 下
add_library(embedded_log STATIC src/log.c)

target_include_directories(embedded_log PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:include>
)

# 可选：编译期等级裁剪
#   cmake -DLOG_ACTIVE_LEVEL=LOG_LEVEL_WARNING ..
set(LOG_ACTIVE_LEVEL "" CACHE STRING
    "Compile-time log level trim (e.g. LOG_LEVEL_WARNING)")
if(LOG_ACTIVE_LEVEL)
    target_compile_definitions(embedded_log PUBLIC
        LOG_ACTIVE_LEVEL=${LOG_ACTIVE_LEVEL})
endif()

# 测试
option(EMBEDDED_LOG_BUILD_TESTS "Build unit tests" ON)
if(EMBEDDED_LOG_BUILD_TESTS)
    enable_testing()
    add_executable(log_test tests/test.c)
    target_link_libraries(log_test PRIVATE embedded_log)
    add_test(NAME log_test COMMAND log_test)
endif()

