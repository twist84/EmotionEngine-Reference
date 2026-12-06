cmake_minimum_required(VERSION 3.20)
project(EmotionEngineReference VERSION 0.1.0 LANGUAGES CXX)

add_library(ee_reference INTERFACE)
add_library(ee_reference::ee_reference ALIAS ee_reference)
target_compile_features(ee_reference INTERFACE cxx_std_23)
target_include_directories(ee_reference INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

function(ee_reference_strict target)
    target_link_libraries(${target} PRIVATE ee_reference::ee_reference)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

option(EE_REFERENCE_BUILD_TOOLS "Build standalone inspection tools" ON)
if(EE_REFERENCE_BUILD_TOOLS)
    add_executable(ee-disasm src/disasm.cpp)
    ee_reference_strict(ee-disasm)
    add_executable(ee-elf src/elf.cpp)
    ee_reference_strict(ee-elf)
endif()

include(CTest)
if(BUILD_TESTING)
    add_executable(ee_reference_tests tests/reference.cpp)
    ee_reference_strict(ee_reference_tests)
    add_test(NAME reference_selectors COMMAND ee_reference_tests)

    add_executable(ee_metadata_tests tests/metadata.cpp)
    ee_reference_strict(ee_metadata_tests)
    add_test(NAME reference_metadata COMMAND ee_metadata_tests)

    add_executable(ee_elf_tests tests/elf.cpp)
    ee_reference_strict(ee_elf_tests)
    add_test(NAME reference_elf COMMAND ee_elf_tests
        "${CMAKE_CURRENT_BINARY_DIR}/synthetic.elf"
        "${CMAKE_CURRENT_BINARY_DIR}/synthetic.irx"
        "${CMAKE_CURRENT_BINARY_DIR}/cyclic.irx")
    set_tests_properties(reference_elf PROPERTIES FIXTURES_SETUP elf_fixture)

    add_executable(ee_irx_tests tests/irx.cpp)
    ee_reference_strict(ee_irx_tests)
    add_test(NAME reference_irx COMMAND ee_irx_tests)

    add_executable(ee_sony_relocation_tests tests/sony_relocations.cpp)
    ee_reference_strict(ee_sony_relocation_tests)
    add_test(NAME reference_sony_relocations COMMAND ee_sony_relocation_tests)

    add_executable(ee_device_tests tests/devices.cpp)
    ee_reference_strict(ee_device_tests)
    add_test(NAME reference_devices COMMAND ee_device_tests)

    add_executable(ee_disassembly_tests tests/disassembly.cpp)
    ee_reference_strict(ee_disassembly_tests)
    add_test(NAME reference_disassembly COMMAND ee_disassembly_tests)

    if(EE_REFERENCE_BUILD_TOOLS)
        add_test(NAME elf_cli_inspect COMMAND ee-elf "${CMAKE_CURRENT_BINARY_DIR}/synthetic.elf")
        set_tests_properties(elf_cli_inspect PROPERTIES FIXTURES_REQUIRED elf_fixture
            PASS_REGULAR_EXPRESSION "SYM\\[0\\] name=\"foo\"")
        add_test(NAME elf_cli_irx COMMAND ee-elf --irx-libraries "${CMAKE_CURRENT_BINARY_DIR}/synthetic.irx")
        set_tests_properties(elf_cli_irx PROPERTIES FIXTURES_REQUIRED elf_fixture
            PASS_REGULAR_EXPRESSION "IRX_IMPORT_CANDIDATE.*name=\"sys\"")
        add_test(NAME elf_cli_chains COMMAND ee-elf --sony-chains "${CMAKE_CURRENT_BINARY_DIR}/synthetic.irx")
        set_tests_properties(elf_cli_chains PROPERTIES FIXTURES_REQUIRED elf_fixture
            PASS_REGULAR_EXPRESSION "MHI16_CHAIN addend_raw=0xdeadbeef links=2")
        add_test(NAME elf_cli_cyclic_chain COMMAND ee-elf --sony-chains "${CMAKE_CURRENT_BINARY_DIR}/cyclic.irx")
        set_tests_properties(elf_cli_cyclic_chain PROPERTIES FIXTURES_REQUIRED elf_fixture WILL_FAIL TRUE)
        add_test(NAME elf_cli_missing COMMAND ee-elf "${CMAKE_CURRENT_BINARY_DIR}/nonexistent.elf")
        set_tests_properties(elf_cli_missing PROPERTIES WILL_FAIL TRUE)
        add_test(NAME disasm_cli_ee COMMAND ee-disasm --json --pc 0x1000 ee 0x1043ffff)
        set_tests_properties(disasm_cli_ee PROPERTIES PASS_REGULAR_EXPRESSION "beq r2, r3, 0x00001000")
        add_test(NAME disasm_cli_vu COMMAND ee-disasm --json vu1 0x12345678 0x800002ff)
        set_tests_properties(disasm_cli_vu PROPERTIES PASS_REGULAR_EXPRESSION "literal 0x12345678")
        add_test(NAME disasm_cli_reject_overflow COMMAND ee-disasm ee 0x100000000)
        set_tests_properties(disasm_cli_reject_overflow PROPERTIES WILL_FAIL TRUE)
    endif()
endif()
