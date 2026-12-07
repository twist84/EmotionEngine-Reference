cmake_minimum_required(VERSION 3.20)
project(ee_pcsx2_probe LANGUAGES CXX)
if(NOT IS_DIRECTORY "${PCSX2_ROOT}/pcsx2")
    message(FATAL_ERROR "Provide exact pinned PCSX2_ROOT")
endif()
if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang" OR NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
    message(FATAL_ERROR "Isolated peer build requires Linux Clang")
endif()
# Compile the complete unchanged original translation units. Dead sections
# are discarded by the ordinary static linker, not by rewriting peer code.
# Any dependency reachable from a retained handler must resolve normally.
add_library(pcsx2_handlers STATIC
    "${PCSX2_ROOT}/pcsx2/R5900OpcodeImpl.cpp"
    "${PCSX2_ROOT}/pcsx2/MMI.cpp")
target_compile_features(pcsx2_handlers PRIVATE cxx_std_20)
target_compile_definitions(pcsx2_handlers PUBLIC _M_X86=1 FMT_USE_EXCEPTIONS=0 FMT_USE_RTTI=0)
target_include_directories(pcsx2_handlers SYSTEM PUBLIC
    "${PCSX2_ROOT}" "${PCSX2_ROOT}/pcsx2"
    "${PCSX2_ROOT}/3rdparty/include"
    "${PCSX2_ROOT}/3rdparty/fmt/include"
    "${PCSX2_ROOT}/3rdparty/ccc/src"
    "${PCSX2_ROOT}/3rdparty/imgui/include"
    "${PCSX2_ROOT}/3rdparty/rapidjson/include"
    "${PCSX2_ROOT}/3rdparty/xbyak")
target_compile_options(pcsx2_handlers PUBLIC -msse4.1 -mfxsr
    PRIVATE -ffunction-sections -fdata-sections -fno-exceptions
    -include "${PCSX2_ROOT}/pcsx2/PrecompiledHeader.h")
add_executable(ee_pcsx2_integer_probe ../pcsx2_integer_probe.cpp)
target_compile_features(ee_pcsx2_integer_probe PRIVATE cxx_std_23)
target_compile_options(ee_pcsx2_integer_probe PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_options(ee_pcsx2_integer_probe PRIVATE -Wl,--gc-sections -Wl,--no-undefined -Wl,-Map=pcsx2-peer-link.map)
target_link_libraries(ee_pcsx2_integer_probe PRIVATE pcsx2_handlers)
