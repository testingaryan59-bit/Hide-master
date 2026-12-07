cmake_minimum_required(VERSION 3.22.1)
project(hidemaster)

set(CMAKE_CXX_STANDARD 17)

add_library(hidemaster SHARED
    main.cpp
    hook_engine.cpp
    fs_filter.cpp
    prop_spoof.cpp
    pkg_filter.cpp
    config_reader.cpp
)

target_include_directories(hidemaster PRIVATE
    include/
)

target_link_libraries(hidemaster
    android
    log
)

target_compile_options(hidemaster PRIVATE
    -fvisibility=hidden
    -ffunction-sections
    -fdata-sections
    -O2
)

target_link_options(hidemaster PRIVATE
    -Wl,--gc-sections
    -Wl,--strip-all
)
