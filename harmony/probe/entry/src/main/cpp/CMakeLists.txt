cmake_minimum_required(VERSION 3.5.0)
project(probe)

set(NATIVERENDER_ROOT_PATH ${CMAKE_CURRENT_SOURCE_DIR})
set(BB_REPO_ROOT ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../..)

include_directories(${NATIVERENDER_ROOT_PATH})
include_directories(${BB_REPO_ROOT}/utils/harmony)

add_library(probe SHARED
    probe.cpp
    ${BB_REPO_ROOT}/utils/harmony/HarmonyJvmHost.cpp
    ${BB_REPO_ROOT}/utils/harmony/HarmonyJavaCommand.cpp
)

target_link_libraries(probe PUBLIC
    libace_napi.z.so
    libhilog_ndk.z.so
    libnative_window.so
    libdeviceinfo_ndk.z.so
    EGL
    GLESv3
)
