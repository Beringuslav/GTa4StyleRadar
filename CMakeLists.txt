cmake_minimum_required(VERSION 3.24)

project(GTa4StyleRadar VERSION 0.1.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "GTa4StyleRadar currently targets Windows only.")
endif()

if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "GTa4StyleRadar must be built for 64-bit Windows (x64).")
endif()

add_library(GTa4StyleRadar SHARED src/dllmain.cpp)
target_compile_features(GTa4StyleRadar PRIVATE cxx_std_17)
target_compile_definitions(GTa4StyleRadar PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)

set_target_properties(GTa4StyleRadar PROPERTIES
    OUTPUT_NAME "GTa4StyleRadar"
    PREFIX ""
    SUFFIX ".asi"
)

if(MSVC)
    target_compile_options(GTa4StyleRadar PRIVATE /W4 /permissive- /EHsc)
endif()
