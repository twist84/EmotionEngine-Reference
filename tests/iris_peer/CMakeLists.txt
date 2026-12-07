cmake_minimum_required(VERSION 3.20)
project(ee_iris_probe LANGUAGES C CXX)
if(NOT IS_DIRECTORY "${IRIS_ROOT}/src/ee")
    message(FATAL_ERROR "Provide the exact pinned IRIS_ROOT checkout")
endif()
# Current upstream x86 cached interpreter sources and intrinsics configuration.
# No renderer/frontend dependencies or upstream source edits.
add_library(iris_isolated STATIC
    "${IRIS_ROOT}/src/ee/ee_cached.cpp"
    "${IRIS_ROOT}/src/ee/ee_dis.c"
    "${IRIS_ROOT}/src/ee/vu_cached.cpp"
    "${IRIS_ROOT}/src/ee/vu_dis.c"
    "${IRIS_ROOT}/src/shared/ram.c")
target_include_directories(iris_isolated PUBLIC "${IRIS_ROOT}/src")
target_compile_features(iris_isolated PRIVATE cxx_std_20)
target_compile_definitions(iris_isolated PUBLIC _EE_USE_INTRINSICS)
target_compile_options(iris_isolated PUBLIC -mssse3 -msse4.1)
add_executable(ee_iris_integer_probe ../iris_integer_probe.cpp)
target_include_directories(ee_iris_integer_probe SYSTEM PRIVATE "${IRIS_ROOT}/src")
target_compile_features(ee_iris_integer_probe PRIVATE cxx_std_23)
target_compile_options(ee_iris_integer_probe PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_libraries(ee_iris_integer_probe PRIVATE iris_isolated)
