cmake_minimum_required(VERSION 3.18)
project(intonarumori C)

set(CORE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../../core)
file(GLOB CORE_SRC ${CORE}/*.c)

add_library(intonarumori SHARED jni.c ${CORE_SRC})
target_include_directories(intonarumori PRIVATE ${CORE})
target_compile_options(intonarumori PRIVATE -O2 -std=gnu11 -Wall)
target_link_options(intonarumori PRIVATE -Wl,-z,max-page-size=16384)   # aparelhos com paginas de 16 KB
target_link_libraries(intonarumori jnigraphics log m)
