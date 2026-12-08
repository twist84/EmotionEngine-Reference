cmake_minimum_required(VERSION 3.20)
project(EmotionEngineReference VERSION 0.1.0 LANGUAGES CXX)

add_library(ee_reference INTERFACE)
add_library(ee_reference::ee_reference ALIAS ee_reference)
target_compile_features(ee_reference INTERFACE cxx_std_23)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

target_include_directories(ee_reference INTERFACE
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")

set(ee_reference_top_level OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(ee_reference_top_level ON)
endif()
option(EE_REFERENCE_INSTALL "Install the reference library and selected tools" ${ee_reference_top_level})
option(EE_REFERENCE_BUILD_TESTS "Build reference tests" ${ee_reference_top_level})

function(ee_reference_strict target)
    target_link_libraries(${target} PRIVATE ee_reference::ee_reference)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /permissive-)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
    endif()
endfunction()

option(EE_REFERENCE_BUILD_TOOLS "Build standalone inspection tools" ${ee_reference_top_level})
if(EE_REFERENCE_BUILD_TOOLS)
    add_executable(ee-disasm src/disasm.cpp)
    ee_reference_strict(ee-disasm)
    add_executable(ee-elf src/elf.cpp)
    ee_reference_strict(ee-elf)
    add_executable(ee-hw src/hardware.cpp)
    ee_reference_strict(ee-hw)
    add_executable(ee-mwo3 src/mwo3.cpp)
    ee_reference_strict(ee-mwo3)
    add_executable(ee-toolchain src/toolchain.cpp)
    ee_reference_strict(ee-toolchain)
    add_executable(ee-fingerprint src/fingerprint.cpp)
    ee_reference_strict(ee-fingerprint)
    add_executable(ee-compare-functions src/compare_functions.cpp)
    ee_reference_strict(ee-compare-functions)
    add_executable(ee-data-flow src/data_flow.cpp)
    ee_reference_strict(ee-data-flow)
endif()

if(EE_REFERENCE_INSTALL)
    set(ee_reference_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/EmotionEngineReference")
    install(TARGETS ee_reference EXPORT EmotionEngineReferenceTargets)
    install(DIRECTORY include/ee_reference DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT EmotionEngineReferenceTargets
        NAMESPACE ee_reference::
        DESTINATION "${ee_reference_package_dir}")
    configure_package_config_file(
        cmake/EmotionEngineReferenceConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/EmotionEngineReferenceConfig.cmake"
        INSTALL_DESTINATION "${ee_reference_package_dir}")
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/EmotionEngineReferenceConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMinorVersion
        ARCH_INDEPENDENT)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/EmotionEngineReferenceConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/EmotionEngineReferenceConfigVersion.cmake"
        DESTINATION "${ee_reference_package_dir}")
    if(EE_REFERENCE_BUILD_TOOLS)
        install(TARGETS ee-disasm ee-elf ee-hw ee-mwo3 ee-toolchain ee-fingerprint ee-data-flow ee-compare-functions RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
    endif()
endif()

if(EE_REFERENCE_BUILD_TESTS)
    include(CTest)
endif()
if(EE_REFERENCE_BUILD_TESTS AND BUILD_TESTING)
    add_executable(ee_reference_tests tests/reference.cpp)
    ee_reference_strict(ee_reference_tests)
    add_test(NAME reference_selectors COMMAND ee_reference_tests)

    add_executable(ee_ps2_boot_tests tests/ps2_boot.cpp)
    ee_reference_strict(ee_ps2_boot_tests)
    add_test(NAME reference_ps2_boot COMMAND ee_ps2_boot_tests)

    add_executable(ee_function_comparison_structure_tests tests/function_comparison_structure.cpp)
    ee_reference_strict(ee_function_comparison_structure_tests)
    add_test(NAME reference_function_comparison_structure COMMAND ee_function_comparison_structure_tests)

    add_executable(ee_function_comparison_structural_tests tests/function_comparison_structural.cpp)
    ee_reference_strict(ee_function_comparison_structural_tests)
    add_test(NAME reference_function_comparison_structural COMMAND ee_function_comparison_structural_tests)

    add_executable(ee_function_comparison_linear_tests tests/function_comparison_linear.cpp)
    ee_reference_strict(ee_function_comparison_linear_tests)
    add_test(NAME reference_function_comparison_linear COMMAND ee_function_comparison_linear_tests)

    add_executable(ee_function_comparison_graph_change_tests tests/function_comparison_graph_change.cpp)
    ee_reference_strict(ee_function_comparison_graph_change_tests)
    add_test(NAME reference_function_comparison_graph_change COMMAND ee_function_comparison_graph_change_tests)

    add_executable(ee_function_comparison_outgoing_tests tests/function_comparison_outgoing.cpp)
    ee_reference_strict(ee_function_comparison_outgoing_tests)
    add_test(NAME reference_function_comparison_outgoing COMMAND ee_function_comparison_outgoing_tests)

    add_executable(ee_function_comparison_outgoing_observer_tests tests/function_comparison_outgoing_observer.cpp)
    ee_reference_strict(ee_function_comparison_outgoing_observer_tests)
    add_test(NAME reference_function_comparison_outgoing_observer COMMAND ee_function_comparison_outgoing_observer_tests)

    add_executable(ee_encoding_observation_tests tests/encoding_observations.cpp)
    ee_reference_strict(ee_encoding_observation_tests)
    add_test(NAME reference_encoding_observations COMMAND ee_encoding_observation_tests)

    add_executable(ee_cop0_tlb_fields_tests tests/cop0_tlb_fields.cpp)
    ee_reference_strict(ee_cop0_tlb_fields_tests)
    add_test(NAME reference_cop0_tlb_fields COMMAND ee_cop0_tlb_fields_tests)

    add_executable(ee_coprocessor_access_tests tests/coprocessor_access.cpp)
    ee_reference_strict(ee_coprocessor_access_tests)
    add_test(NAME reference_coprocessor_access COMMAND ee_coprocessor_access_tests)

    add_executable(ee_vu_observation_tests tests/vu_observations.cpp)
    ee_reference_strict(ee_vu_observation_tests)
    add_test(NAME reference_vu_observations COMMAND ee_vu_observation_tests)

    add_executable(ee_gs_capture_comparison_tests tests/gs_capture_comparison.cpp)
    ee_reference_strict(ee_gs_capture_comparison_tests)
    add_test(NAME reference_gs_capture_comparison COMMAND ee_gs_capture_comparison_tests)

    add_executable(ee_gs_storage_overlap_tests tests/gs_storage_overlap.cpp)
    ee_reference_strict(ee_gs_storage_overlap_tests)
    add_test(NAME reference_gs_storage_overlap COMMAND ee_gs_storage_overlap_tests)

    add_executable(ee_gs_address_tests tests/gs_address.cpp)
    ee_reference_strict(ee_gs_address_tests)
    add_test(NAME reference_gs_address COMMAND ee_gs_address_tests)

    add_executable(ee_ipu_sif_observation_tests tests/ipu_sif_observations.cpp)
    ee_reference_strict(ee_ipu_sif_observation_tests)
    add_test(NAME reference_ipu_sif_observations COMMAND ee_ipu_sif_observation_tests)

    add_executable(ee_multi_oracle_tests tests/multi_oracle.cpp)
    ee_reference_strict(ee_multi_oracle_tests)
    add_test(NAME reference_multi_oracle COMMAND ee_multi_oracle_tests)
    add_executable(ee_peer_oracle_probe tests/peer_oracle_probe.cpp)
    ee_reference_strict(ee_peer_oracle_probe)

    add_executable(ee_debug_mutation_tests tests/debug_mutation.cpp)
    ee_reference_strict(ee_debug_mutation_tests)
    add_test(NAME reference_debug_mutation COMMAND ee_debug_mutation_tests)

    add_executable(ee_transport_mutation_tests tests/transport_mutation.cpp)
    ee_reference_strict(ee_transport_mutation_tests)
    add_test(NAME reference_transport_mutation COMMAND ee_transport_mutation_tests)

    add_executable(ee_transport_sequence_mutation_tests tests/transport_sequence_mutation.cpp)
    ee_reference_strict(ee_transport_sequence_mutation_tests)
    add_test(NAME reference_transport_sequence_mutation COMMAND ee_transport_sequence_mutation_tests)

    add_executable(ee_seeded_mutation_tests tests/seeded_mutation.cpp)
    ee_reference_strict(ee_seeded_mutation_tests)
    add_test(NAME reference_seeded_mutation COMMAND ee_seeded_mutation_tests)

    add_executable(ee_bounded_mutation_tests tests/bounded_mutation.cpp)
    ee_reference_strict(ee_bounded_mutation_tests)
    add_test(NAME reference_bounded_mutation COMMAND ee_bounded_mutation_tests)

    add_executable(ee_runtime_observation_tests tests/runtime_observations.cpp)
    ee_reference_strict(ee_runtime_observation_tests)
    add_test(NAME reference_runtime_observations COMMAND ee_runtime_observation_tests)

    add_executable(ee_irq_observation_tests tests/irq_observations.cpp)
    ee_reference_strict(ee_irq_observation_tests)
    add_test(NAME reference_irq_observations COMMAND ee_irq_observation_tests)

    add_executable(ee_primary_device_constraint_tests tests/primary_device_constraints.cpp)
    ee_reference_strict(ee_primary_device_constraint_tests)
    add_test(NAME reference_primary_device_constraints COMMAND ee_primary_device_constraint_tests)

    add_executable(ee_primary_sif_constraint_tests tests/primary_sif_constraints.cpp)
    ee_reference_strict(ee_primary_sif_constraint_tests)
    add_test(NAME reference_primary_sif_constraints COMMAND ee_primary_sif_constraint_tests)

    add_executable(ee_primary_ipu_constraint_tests tests/primary_ipu_constraints.cpp)
    ee_reference_strict(ee_primary_ipu_constraint_tests)
    add_test(NAME reference_primary_ipu_constraints COMMAND ee_primary_ipu_constraint_tests)

    add_executable(ee_primary_gif_constraint_tests tests/primary_gif_constraints.cpp)
    ee_reference_strict(ee_primary_gif_constraint_tests)
    add_test(NAME reference_primary_gif_constraints COMMAND ee_primary_gif_constraint_tests)

    add_executable(ee_primary_gs_constraint_tests tests/primary_gs_constraints.cpp)
    ee_reference_strict(ee_primary_gs_constraint_tests)
    add_test(NAME reference_primary_gs_constraints COMMAND ee_primary_gs_constraint_tests)

    add_executable(ee_vif_observation_tests tests/vif_observations.cpp)
    ee_reference_strict(ee_vif_observation_tests)
    add_test(NAME reference_vif_observations COMMAND ee_vif_observation_tests)

    add_executable(ee_vif_gif_boundary_tests tests/vif_gif_boundary.cpp)
    ee_reference_strict(ee_vif_gif_boundary_tests)
    add_test(NAME reference_vif_gif_boundary COMMAND ee_vif_gif_boundary_tests)

    add_executable(ee_vu_memory_overlap_tests tests/vu_memory_overlap.cpp)
    ee_reference_strict(ee_vu_memory_overlap_tests)
    add_test(NAME reference_vu_memory_overlap COMMAND ee_vu_memory_overlap_tests)

    add_executable(ee_primary_vu_dependency_tests tests/primary_vu_dependencies.cpp)
    ee_reference_strict(ee_primary_vu_dependency_tests)
    add_test(NAME reference_primary_vu_dependencies COMMAND ee_primary_vu_dependency_tests)

    add_executable(ee_primary_vu_placement_tests tests/primary_vu_placement.cpp)
    ee_reference_strict(ee_primary_vu_placement_tests)
    add_test(NAME reference_primary_vu_placement COMMAND ee_primary_vu_placement_tests)

    add_executable(ee_primary_vu_control_tests tests/primary_vu_control.cpp)
    ee_reference_strict(ee_primary_vu_control_tests)
    add_test(NAME reference_primary_vu_control COMMAND ee_primary_vu_control_tests)

    add_executable(ee_primary_constraint_tests tests/primary_constraints.cpp)
    ee_reference_strict(ee_primary_constraint_tests)
    add_test(NAME reference_primary_constraints COMMAND ee_primary_constraint_tests)

    add_executable(ee_integer_exact_probe tests/integer_exact_probe.cpp)
    ee_reference_strict(ee_integer_exact_probe)

    add_executable(ee_vu_staged_micro_probe tests/vu_staged_micro_probe.cpp)
    ee_reference_strict(ee_vu_staged_micro_probe)

    add_executable(ee_vu_peer_capture tests/vu_peer_capture.cpp)
    ee_reference_strict(ee_vu_peer_capture)

    add_executable(ee_vu_exact_micro_probe tests/vu_exact_micro_probe.cpp)
    ee_reference_strict(ee_vu_exact_micro_probe)

    add_executable(ee_cop1_staged_probe tests/cop1_staged_probe.cpp)
    ee_reference_strict(ee_cop1_staged_probe)

    add_executable(ee_cop1_exact_probe tests/cop1_exact_probe.cpp)
    ee_reference_strict(ee_cop1_exact_probe)

    add_executable(ee_fpu_candidate_tests tests/fpu_candidate.cpp)
    ee_reference_strict(ee_fpu_candidate_tests)
    add_test(NAME reference_fpu_candidate COMMAND ee_fpu_candidate_tests)

    add_executable(ee_vu_state_tests tests/vu_state.cpp)
    ee_reference_strict(ee_vu_state_tests)
    add_test(NAME reference_vu_state COMMAND ee_vu_state_tests)

    add_executable(ee_vu_local_execution_tests tests/vu_local_execution.cpp)
    ee_reference_strict(ee_vu_local_execution_tests)
    add_test(NAME reference_vu_local_execution COMMAND ee_vu_local_execution_tests)

    add_executable(ee_vu_scalar_visibility_tests tests/vu_scalar_visibility.cpp)
    ee_reference_strict(ee_vu_scalar_visibility_tests)
    add_test(NAME reference_vu_scalar_visibility COMMAND ee_vu_scalar_visibility_tests)

    add_executable(ee_vu_cop2_transfer_tests tests/vu_cop2_transfer.cpp)
    ee_reference_strict(ee_vu_cop2_transfer_tests)
    add_test(NAME reference_vu_cop2_transfer COMMAND ee_vu_cop2_transfer_tests)

    add_executable(ee_vu_micro_execution_tests tests/vu_micro_execution.cpp)
    ee_reference_strict(ee_vu_micro_execution_tests)
    add_test(NAME reference_vu_micro_execution COMMAND ee_vu_micro_execution_tests)
    add_executable(ee_vu_snapshot_validation_tests tests/vu_snapshot_validation.cpp)
    ee_reference_strict(ee_vu_snapshot_validation_tests)
    add_test(NAME reference_vu_snapshot_validation COMMAND ee_vu_snapshot_validation_tests)

    add_executable(ee_vu_execution_inventory tests/vu_execution_inventory.cpp)
    ee_reference_strict(ee_vu_execution_inventory)
    add_test(NAME reference_vu_execution_inventory COMMAND ee_vu_execution_inventory)

    add_executable(ee_vu_clip_probe tests/vu_clip_probe.cpp)
    ee_reference_strict(ee_vu_clip_probe)
    add_test(NAME reference_vu_clip_probe COMMAND ee_vu_clip_probe)

    add_executable(ee_vu_peer_numerical_probe tests/vu_peer_numerical_probe.cpp)
    ee_reference_strict(ee_vu_peer_numerical_probe)

    add_executable(ee_vu_reported_multiply tests/vu_reported_multiply.cpp)
    ee_reference_strict(ee_vu_reported_multiply)
    add_test(NAME reference_vu_reported_multiply COMMAND ee_vu_reported_multiply)

    add_executable(ee_vu_numeric_differential tests/vu_numeric_differential.cpp)
    ee_reference_strict(ee_vu_numeric_differential)
    add_test(NAME reference_vu_numeric_differential COMMAND ee_vu_numeric_differential)

    add_executable(ee_vu_numeric_boundaries tests/vu_numeric_boundaries.cpp)
    ee_reference_strict(ee_vu_numeric_boundaries)
    add_test(NAME reference_vu_numeric_boundaries COMMAND ee_vu_numeric_boundaries)

    add_executable(ee_vu_fmac_probe tests/vu_fmac_probe.cpp)
    ee_reference_strict(ee_vu_fmac_probe)
    add_test(NAME reference_vu_fmac_probe COMMAND ee_vu_fmac_probe)

    add_executable(ee_vu_fdiv_probe tests/vu_fdiv_probe.cpp)
    ee_reference_strict(ee_vu_fdiv_probe)
    add_test(NAME reference_vu_fdiv_sequences COMMAND ee_vu_fdiv_probe)

    add_executable(ee_vu_efu_probe tests/vu_efu_probe.cpp)
    ee_reference_strict(ee_vu_efu_probe)
    find_package(Python3 COMPONENTS Interpreter QUIET)
    if(Python3_Interpreter_FOUND)
        add_test(NAME reference_peer_oracle_import
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_peer_oracle_import.py"
                --probe $<TARGET_FILE:ee_peer_oracle_probe>)
        add_test(NAME reference_integer_exact_oracle
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_integer_exact_oracle.py"
                $<TARGET_FILE:ee_integer_exact_probe>)
        add_test(NAME reference_vu_staged_micro_oracle
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vu_staged_micro_oracle.py"
                $<TARGET_FILE:ee_vu_staged_micro_probe>)
        add_test(NAME reference_vu_peer_capture
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vu_peer_capture.py"
                --native $<TARGET_FILE:ee_vu_peer_capture>)
        add_test(NAME reference_vu_peer_flag_capture
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vu_peer_flag_capture.py"
                --native $<TARGET_FILE:ee_vu_peer_capture>)
        add_test(NAME reference_vu_peer_clip_capture
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vu_peer_clip_capture.py"
                --native $<TARGET_FILE:ee_vu_peer_capture>)
        add_test(NAME reference_vu_exact_micro_oracle
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vu_exact_micro_oracle.py"
                $<TARGET_FILE:ee_vu_exact_micro_probe>)
        add_test(NAME reference_cop1_staged_oracle
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cop1_staged_oracle.py"
                $<TARGET_FILE:ee_cop1_staged_probe>)
        add_test(NAME reference_cop1_exact_oracle
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cop1_exact_oracle.py"
                $<TARGET_FILE:ee_cop1_exact_probe>)
        add_test(NAME reference_vu_peer_numerical_probe_interchange
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_peer_numerical.py"
                --probe $<TARGET_FILE:ee_vu_peer_numerical_probe> --self-test)
        add_test(NAME reference_vu_efu_probe_interchange
            COMMAND "${Python3_EXECUTABLE}" -W error
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_efu_candidate.py"
                --probe $<TARGET_FILE:ee_vu_efu_probe> --self-test)
    endif()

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
    add_executable(ee_elf_name_lookup_tests tests/elf_name_lookup.cpp)
    ee_reference_strict(ee_elf_name_lookup_tests)
    add_test(NAME reference_elf_name_lookup COMMAND ee_elf_name_lookup_tests)

    add_executable(ee_irx_tests tests/irx.cpp)
    ee_reference_strict(ee_irx_tests)
    add_test(NAME reference_irx COMMAND ee_irx_tests)

    add_executable(ee_sony_relocation_tests tests/sony_relocations.cpp)
    ee_reference_strict(ee_sony_relocation_tests)
    add_test(NAME reference_sony_relocations COMMAND ee_sony_relocation_tests)

    add_executable(ee_sony_group_conflict_tests tests/sony_group_conflicts.cpp)
    ee_reference_strict(ee_sony_group_conflict_tests)
    add_test(NAME reference_sony_group_conflicts COMMAND ee_sony_group_conflict_tests)

    add_executable(ee_sony_load_placement_tests tests/sony_load_placement.cpp)
    ee_reference_strict(ee_sony_load_placement_tests)
    add_test(NAME reference_sony_load_placement COMMAND ee_sony_load_placement_tests)

    add_executable(ee_device_tests tests/devices.cpp)
    ee_reference_strict(ee_device_tests)
    add_test(NAME reference_devices COMMAND ee_device_tests)

    add_executable(ee_device_stream_tests tests/device_streams.cpp)
    ee_reference_strict(ee_device_stream_tests)
    add_test(NAME reference_device_streams COMMAND ee_device_stream_tests
        "${CMAKE_CURRENT_BINARY_DIR}/synthetic.vif"
        "${CMAKE_CURRENT_BINARY_DIR}/synthetic.gif"
        "${CMAKE_CURRENT_BINARY_DIR}/synthetic.dma"
        "${CMAKE_CURRENT_BINARY_DIR}/cyclic.dma")
    set_tests_properties(reference_device_streams PROPERTIES FIXTURES_SETUP device_stream_fixtures)

    add_executable(ee_vu_upload_tests tests/vu_uploads.cpp)
    ee_reference_strict(ee_vu_upload_tests)
    add_test(NAME reference_vu_uploads COMMAND ee_vu_upload_tests "${CMAKE_CURRENT_BINARY_DIR}/synthetic.mpg")
    set_tests_properties(reference_vu_uploads PROPERTIES FIXTURES_SETUP mpg_fixture)

    add_executable(ee_vutrace_tests tests/vutrace.cpp)
    ee_reference_strict(ee_vutrace_tests)
    add_test(NAME reference_vutrace COMMAND ee_vutrace_tests "${CMAKE_CURRENT_BINARY_DIR}/synthetic.vutr")
    set_tests_properties(reference_vutrace PROPERTIES FIXTURES_SETUP vutrace_fixture)

    add_executable(ee_ee_data_flow_tests tests/ee_data_flow.cpp)
    ee_reference_strict(ee_ee_data_flow_tests)
    add_test(NAME reference_ee_data_flow COMMAND ee_ee_data_flow_tests)

    add_executable(ee_ee_linked_data_flow_tests tests/ee_linked_data_flow.cpp)
    ee_reference_strict(ee_ee_linked_data_flow_tests)
    add_test(NAME reference_ee_linked_data_flow COMMAND ee_ee_linked_data_flow_tests)

    add_executable(ee_ee_flow_tests tests/ee_flow.cpp)
    ee_reference_strict(ee_ee_flow_tests)
    add_test(NAME reference_ee_flow COMMAND ee_ee_flow_tests)

    add_executable(ee_vu_flow_tests tests/vu_flow.cpp)
    ee_reference_strict(ee_vu_flow_tests)
    add_test(NAME reference_vu_flow COMMAND ee_vu_flow_tests)

    add_executable(ee_discovery_tests tests/discovery.cpp)
    ee_reference_strict(ee_discovery_tests)
    add_test(NAME reference_discovery COMMAND ee_discovery_tests "${CMAKE_CURRENT_BINARY_DIR}/discovery.elf")
    set_tests_properties(reference_discovery PROPERTIES FIXTURES_SETUP discovery_fixture)

    add_executable(ee_analysis_tests tests/analysis.cpp)
    ee_reference_strict(ee_analysis_tests)
    add_test(NAME reference_analysis COMMAND ee_analysis_tests)

    add_executable(ee_abi_tests tests/abi.cpp)
    ee_reference_strict(ee_abi_tests)
    add_test(NAME reference_abi COMMAND ee_abi_tests)

    add_executable(ee_mdebug_files_tests tests/mdebug_files.cpp)
    ee_reference_strict(ee_mdebug_files_tests)
    add_test(NAME reference_mdebug_files COMMAND ee_mdebug_files_tests)

    add_executable(ee_mdebug_tests tests/mdebug.cpp)
    ee_reference_strict(ee_mdebug_tests)
    add_test(NAME reference_mdebug COMMAND ee_mdebug_tests)

    add_executable(ee_dwarf1_tests tests/dwarf1.cpp)
    ee_reference_strict(ee_dwarf1_tests)
    add_test(NAME reference_dwarf1 COMMAND ee_dwarf1_tests)

    add_executable(ee_toolchain_comment_tests tests/toolchain_comments.cpp)
    ee_reference_strict(ee_toolchain_comment_tests)
    add_test(NAME reference_toolchain_comments COMMAND ee_toolchain_comment_tests)

    add_executable(ee_mwo_header_tests tests/mwo_header.cpp)
    ee_reference_strict(ee_mwo_header_tests)
    add_test(NAME reference_mwo_header COMMAND ee_mwo_header_tests)

    add_executable(ee_replay_contract_tests tests/replay_contract.cpp)
    ee_reference_strict(ee_replay_contract_tests)
    add_test(NAME reference_replay_contract COMMAND ee_replay_contract_tests)

    add_executable(ee_checkpoint_comparison_tests tests/checkpoint_comparison.cpp)
    ee_reference_strict(ee_checkpoint_comparison_tests)
    add_test(NAME reference_checkpoint_comparison COMMAND ee_checkpoint_comparison_tests)

    add_executable(ee_ps2gdb_payload_tests tests/ps2gdb_payload.cpp)
    ee_reference_strict(ee_ps2gdb_payload_tests)
    add_test(NAME reference_ps2gdb_payload COMMAND ee_ps2gdb_payload_tests)

    add_executable(ee_overlay_inventory_tests tests/overlay_inventory.cpp)
    ee_reference_strict(ee_overlay_inventory_tests)
    add_test(NAME reference_overlay_inventory COMMAND ee_overlay_inventory_tests)

    add_executable(ee_indirect_provenance_tests tests/indirect_provenance.cpp)
    ee_reference_strict(ee_indirect_provenance_tests)
    add_test(NAME reference_indirect_provenance COMMAND ee_indirect_provenance_tests)

    add_executable(ee_candidate_dependency_tests tests/candidate_dependencies.cpp)
    ee_reference_strict(ee_candidate_dependency_tests)
    add_test(NAME reference_candidate_dependencies COMMAND ee_candidate_dependency_tests)

    add_executable(ee_interval_coverage_tests tests/interval_coverage.cpp)
    ee_reference_strict(ee_interval_coverage_tests)
    add_test(NAME reference_interval_coverage COMMAND ee_interval_coverage_tests)

    add_executable(ee_symbol_range_tests tests/symbol_ranges.cpp)
    ee_reference_strict(ee_symbol_range_tests)
    add_test(NAME reference_symbol_ranges COMMAND ee_symbol_range_tests)

    add_executable(ee_vu_finite_loop_tests tests/vu_finite_loop.cpp)
    ee_reference_strict(ee_vu_finite_loop_tests)
    add_test(NAME reference_vu_finite_loop COMMAND ee_vu_finite_loop_tests)

    add_executable(ee_vu_modulo_tests tests/vu_modulo.cpp)
    ee_reference_strict(ee_vu_modulo_tests)
    add_test(NAME reference_vu_modulo COMMAND ee_vu_modulo_tests)

    add_executable(ee_vu_schedule_tests tests/vu_schedule.cpp)
    ee_reference_strict(ee_vu_schedule_tests)
    add_test(NAME reference_vu_schedule COMMAND ee_vu_schedule_tests)

    add_executable(ee_fixed_stride_tests tests/fixed_stride_transfer.cpp)
    ee_reference_strict(ee_fixed_stride_tests)
    add_test(NAME reference_fixed_stride_transfer COMMAND ee_fixed_stride_tests)

    add_executable(ee_guard_path_tests tests/guard_paths.cpp)
    ee_reference_strict(ee_guard_path_tests)
    add_test(NAME reference_guard_paths COMMAND ee_guard_path_tests)

    add_executable(ee_index_guard_tests tests/ee_index_guard.cpp)
    ee_reference_strict(ee_index_guard_tests)
    add_test(NAME reference_ee_index_guard COMMAND ee_index_guard_tests)

    add_executable(ee_linked_guard_tests tests/ee_linked_guard.cpp)
    ee_reference_strict(ee_linked_guard_tests)
    add_test(NAME reference_ee_linked_guard COMMAND ee_linked_guard_tests)

    add_executable(ee_memory_alias_tests tests/ee_memory_alias.cpp)
    ee_reference_strict(ee_memory_alias_tests)
    add_test(NAME reference_ee_memory_alias COMMAND ee_memory_alias_tests)

    add_executable(ee_execution_residency_tests tests/execution_residency.cpp)
    ee_reference_strict(ee_execution_residency_tests)
    add_test(NAME reference_execution_residency COMMAND ee_execution_residency_tests)

    add_executable(ee_execution_feedback_tests tests/execution_feedback.cpp)
    ee_reference_strict(ee_execution_feedback_tests)
    add_test(NAME reference_execution_feedback COMMAND ee_execution_feedback_tests)

    add_executable(ee_discovery_score_tests tests/discovery_score.cpp)
    ee_reference_strict(ee_discovery_score_tests)
    add_test(NAME reference_discovery_score COMMAND ee_discovery_score_tests)

    add_executable(ee_function_match_tests tests/function_matching.cpp)
    ee_reference_strict(ee_function_match_tests)
    add_test(NAME reference_function_matching COMMAND ee_function_match_tests)

    add_executable(ee_function_fingerprint_tests tests/function_fingerprint.cpp)
    ee_reference_strict(ee_function_fingerprint_tests)
    add_test(NAME reference_function_fingerprint COMMAND ee_function_fingerprint_tests)

    add_executable(ee_short_loop_tests tests/short_loop_observations.cpp)
    ee_reference_strict(ee_short_loop_tests)
    add_test(NAME reference_short_loop_observations COMMAND ee_short_loop_tests)

    add_executable(ee_wide_pointer_family_tests tests/wide_pointer_families.cpp)
    ee_reference_strict(ee_wide_pointer_family_tests)
    add_test(NAME reference_wide_pointer_families COMMAND ee_wide_pointer_family_tests)

    add_executable(ee_dvp_shadow_fill_tests tests/dvp_shadow_fill.cpp)
    ee_reference_strict(ee_dvp_shadow_fill_tests)
    add_test(NAME reference_dvp_shadow_fill COMMAND ee_dvp_shadow_fill_tests)

    add_executable(ee_r5900_elf_profile_tests tests/r5900_elf_profile.cpp)
    ee_reference_strict(ee_r5900_elf_profile_tests)
    add_test(NAME reference_r5900_elf_profile COMMAND ee_r5900_elf_profile_tests)

    add_executable(ee_eh_frame_tests tests/eh_frame.cpp)
    ee_reference_strict(ee_eh_frame_tests)
    add_test(NAME reference_eh_frame COMMAND ee_eh_frame_tests)

    add_executable(ee_linked_eh_frame_tests tests/linked_eh_frame.cpp)
    ee_reference_strict(ee_linked_eh_frame_tests)
    add_test(NAME reference_linked_eh_frame COMMAND ee_linked_eh_frame_tests)

    add_executable(ee_gif_primary_pre_tests tests/gif_primary_pre.cpp)
    ee_reference_strict(ee_gif_primary_pre_tests)
    add_test(NAME reference_gif_primary_pre COMMAND ee_gif_primary_pre_tests)

    add_executable(ee_gs_ordered_dependency_tests tests/gs_ordered_dependencies.cpp)
    ee_reference_strict(ee_gs_ordered_dependency_tests)
    add_test(NAME reference_gs_ordered_dependencies COMMAND ee_gs_ordered_dependency_tests)

    add_executable(ee_dmac_pending_comparison_tests tests/dmac_pending_comparison.cpp)
    ee_reference_strict(ee_dmac_pending_comparison_tests)
    add_test(NAME reference_dmac_pending_comparison COMMAND ee_dmac_pending_comparison_tests)

    add_executable(ee_device_irq_sequence_tests tests/device_irq_sequence.cpp)
    ee_reference_strict(ee_device_irq_sequence_tests)
    add_test(NAME reference_device_irq_sequence COMMAND ee_device_irq_sequence_tests)

    add_executable(ee_hardware_report_projection_tests tests/hardware_report_projections.cpp)
    ee_reference_strict(ee_hardware_report_projection_tests)
    add_test(NAME reference_hardware_report_projections COMMAND ee_hardware_report_projection_tests)

    add_executable(ee_mwo3_entry_tests tests/mwo3_entries.cpp)
    ee_reference_strict(ee_mwo3_entry_tests)
    add_test(NAME reference_mwo3_entries COMMAND ee_mwo3_entry_tests)

    add_executable(ee_mwo3_tests tests/mwo3.cpp)
    ee_reference_strict(ee_mwo3_tests)
    add_test(NAME reference_mwo3 COMMAND ee_mwo3_tests)

    add_executable(ee_dvp_tests tests/dvp.cpp)
    ee_reference_strict(ee_dvp_tests)
    add_test(NAME reference_dvp COMMAND ee_dvp_tests)

    add_executable(ee_disassembly_tests tests/disassembly.cpp)
    ee_reference_strict(ee_disassembly_tests)
    add_test(NAME reference_disassembly COMMAND ee_disassembly_tests)

    add_executable(ee_zword_decoder_screen_tests tests/zword_decoder_screen.cpp)
    ee_reference_strict(ee_zword_decoder_screen_tests)
    add_test(NAME reference_zword_decoder_screen COMMAND ee_zword_decoder_screen_tests)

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
        find_package(Python3 COMPONENTS Interpreter QUIET)
        if(Python3_Interpreter_FOUND)
            if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND EXISTS "/dev/full")
                add_test(NAME cli_output_completion
                    COMMAND "${Python3_EXECUTABLE}" -W error
                        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_cli_output.py"
                        $<TARGET_FILE:ee-elf> $<TARGET_FILE:ee-disasm> $<TARGET_FILE:ee-hw>
                        $<TARGET_FILE:ee-mwo3> $<TARGET_FILE:ee-toolchain>
                        $<TARGET_FILE:ee-fingerprint> $<TARGET_FILE:ee-data-flow>)
            endif()
            add_test(NAME linked_eh_frame_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_linked_eh_frame_interchange.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME vcl_object_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_vcl_object.py"
                    --elf-tool $<TARGET_FILE:ee-elf> --disasm-tool $<TARGET_FILE:ee-disasm>)
            add_test(NAME mwcc_codegen_collector
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_mwcc_codegen_probe.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME dwarf1_association_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_dwarf1_associations.py" $<TARGET_FILE:ee-toolchain>)
            add_test(NAME dwarf1_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_dwarf1_interchange.py" $<TARGET_FILE:ee-toolchain>)
            add_test(NAME symbol_coverage_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_symbol_coverage_interchange.py"
                    $<TARGET_FILE:ee-fingerprint>)
            add_test(NAME symbol_overlay_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_symbol_overlay_interchange.py"
                    $<TARGET_FILE:ee-fingerprint> $<TARGET_FILE:ee-mwo3>)
            add_test(NAME indirect_provenance_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_indirect_provenance_interchange.py"
                    $<TARGET_FILE:ee-data-flow>)
            add_test(NAME ee_data_flow_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_ee_data_flow_interchange.py" $<TARGET_FILE:ee-data-flow>)
            add_test(NAME discovered_function_comparison_cli
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_discovered_function_comparison.py" $<TARGET_FILE:ee-compare-functions>)
            add_test(NAME function_matching_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_function_matching_interchange.py" $<TARGET_FILE:ee-fingerprint>)
            add_test(NAME fingerprint_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_fingerprint_interchange.py" $<TARGET_FILE:ee-fingerprint>)
            add_test(NAME toolchain_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_toolchain_comments.py" $<TARGET_FILE:ee-toolchain>)
            add_test(NAME mwo3_entry_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_mwo3_entries.py" $<TARGET_FILE:ee-mwo3>)
            add_test(NAME mwo3_cli_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_mwo3_interchange.py" $<TARGET_FILE:ee-mwo3>)
            add_test(NAME primary_vu_inventory_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_primary_vu_inventory.py" $<TARGET_FILE:ee-disasm>)
            add_test(NAME ee_encoding_audit_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_ee_encoding_audit.py" $<TARGET_FILE:ee-disasm>)
            add_test(NAME ee_jump_table_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_jump_tables.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME elf_cli_erx_provider_policy
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_erx_provider_policy.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME elf_cli_erx_ranges
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_erx_ranges.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME elf_cli_inspection_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_elf_inspection.py" $<TARGET_FILE:ee-elf>
                    "${CMAKE_CURRENT_BINARY_DIR}/synthetic.elf" "${CMAKE_CURRENT_BINARY_DIR}/synthetic.irx")
            set_tests_properties(elf_cli_inspection_interchange PROPERTIES FIXTURES_REQUIRED elf_fixture)
            add_test(NAME elf_cli_inspection_budgets
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_elf_inspection_budgets.py" $<TARGET_FILE:ee-elf>)
            add_test(NAME hw_cli_device_interchange
                COMMAND "${Python3_EXECUTABLE}" -W error
                    "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_device_interchange.py" $<TARGET_FILE:ee-hw>)
        endif()
        add_test(NAME hw_cli_vif_stream COMMAND ee-hw vif-stream "${CMAKE_CURRENT_BINARY_DIR}/synthetic.vif")
        set_tests_properties(hw_cli_vif_stream PROPERTIES FIXTURES_REQUIRED device_stream_fixtures
            PASS_REGULAR_EXPRESSION "entries=3")
        add_test(NAME hw_cli_gif_stream COMMAND ee-hw gif-stream "${CMAKE_CURRENT_BINARY_DIR}/synthetic.gif")
        set_tests_properties(hw_cli_gif_stream PROPERTIES FIXTURES_REQUIRED device_stream_fixtures
            PASS_REGULAR_EXPRESSION "entries=2")
        add_test(NAME hw_cli_dma_chain COMMAND ee-hw dma-chain "${CMAKE_CURRENT_BINARY_DIR}/synthetic.dma" 0x100 0x100)
        set_tests_properties(hw_cli_dma_chain PROPERTIES FIXTURES_REQUIRED device_stream_fixtures
            PASS_REGULAR_EXPRESSION "entries=3")
        add_test(NAME hw_cli_dma_cycle COMMAND ee-hw dma-chain "${CMAKE_CURRENT_BINARY_DIR}/cyclic.dma" 0x100 0x100)
        set_tests_properties(hw_cli_dma_cycle PROPERTIES FIXTURES_REQUIRED device_stream_fixtures WILL_FAIL TRUE)
        add_test(NAME hw_cli_vutrace COMMAND ee-hw vutrace "${CMAKE_CURRENT_BINARY_DIR}/synthetic.vutr")
        set_tests_properties(hw_cli_vutrace PROPERTIES FIXTURES_REQUIRED vutrace_fixture
            PASS_REGULAR_EXPRESSION "snapshots=2")
        add_test(NAME hw_cli_mpg_launches COMMAND ee-hw mpg-launches "${CMAKE_CURRENT_BINARY_DIR}/synthetic.mpg" vu0)
        set_tests_properties(hw_cli_mpg_launches PROPERTIES FIXTURES_REQUIRED mpg_fixture
            PASS_REGULAR_EXPRESSION "launch_offset=20")
        add_test(NAME hw_cli_mpg COMMAND ee-hw mpg-stream "${CMAKE_CURRENT_BINARY_DIR}/synthetic.mpg" vu0)
        set_tests_properties(hw_cli_mpg PROPERTIES FIXTURES_REQUIRED mpg_fixture
            PASS_REGULAR_EXPRESSION "known_pairs=2 written_pairs=3 overwritten_pairs=1")
        add_test(NAME hw_cli_dma COMMAND ee-hw dma 0x0000080050000002 0)
        set_tests_properties(hw_cli_dma PROPERTIES PASS_REGULAR_EXPRESSION "tag=call qwc=2")
        add_test(NAME hw_cli_vif COMMAND ee-hw vif 0x6c000000 1 1)
        set_tests_properties(hw_cli_vif PROPERTIES PASS_REGULAR_EXPRESSION "payload_words=1024")
        add_test(NAME hw_cli_gif COMMAND ee-hw gif 2 0)
        set_tests_properties(hw_cli_gif PROPERTIES PASS_REGULAR_EXPRESSION "payload_qwords=32")
        add_test(NAME hw_cli_gs COMMAND ee-hw gs-ad 7 0)
        set_tests_properties(hw_cli_gs PROPERTIES PASS_REGULAR_EXPRESSION "layout=hardware/bitfields.json:gs_tex0")
        add_test(NAME hw_cli_ipu COMMAND ee-hw ipu 0x80000000)
        set_tests_properties(hw_cli_ipu PROPERTIES PASS_REGULAR_EXPRESSION "pinned_runtime_handler=0")
        add_test(NAME hw_cli_sif COMMAND ee-hw sif 0x12345610 0 0x8000000a 0)
        set_tests_properties(hw_cli_sif PROPERTIES PASS_REGULAR_EXPRESSION "command=rpc_call psize=16")
        add_test(NAME hw_cli_mmio COMMAND ee-hw mmio 0x1000e010)
        set_tests_properties(hw_cli_mmio PROPERTIES PASS_REGULAR_EXPRESSION "observed_policy=split")
        add_test(NAME hw_cli_overflow COMMAND ee-hw ipu 0x100000000)
        set_tests_properties(hw_cli_overflow PROPERTIES WILL_FAIL TRUE)
        add_test(NAME disasm_cli_ee COMMAND ee-disasm --json --pc 0x1000 ee 0x1043ffff)
        set_tests_properties(disasm_cli_ee PROPERTIES PASS_REGULAR_EXPRESSION "beq r2, r3, 0x00001000")
        add_test(NAME disasm_cli_vu COMMAND ee-disasm --json vu1 0x12345678 0x800002ff)
        set_tests_properties(disasm_cli_vu PROPERTIES PASS_REGULAR_EXPRESSION "literal 0x12345678")
        add_test(NAME disasm_cli_reject_overflow COMMAND ee-disasm ee 0x100000000)
        set_tests_properties(disasm_cli_reject_overflow PROPERTIES WILL_FAIL TRUE)
    endif()
endif()
