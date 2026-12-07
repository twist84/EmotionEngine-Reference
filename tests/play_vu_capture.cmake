# Inject only original build glue, without editing the peer checkout.
function(ee_add_play_vu_capture)
    add_executable(ee_play_vu_capture
        "$ENV{REFERENCE_ROOT}/tests/play_vu_peer_capture.cpp"
        "${CMAKE_SOURCE_DIR}/tools/VuTest/TestVm.cpp")
    target_include_directories(ee_play_vu_capture PRIVATE
        "${CMAKE_SOURCE_DIR}/tools/VuTest")
    target_link_libraries(ee_play_vu_capture PRIVATE PlayCore)
    set_target_properties(ee_play_vu_capture PROPERTIES CXX_STANDARD 23 CXX_STANDARD_REQUIRED YES)
endfunction()
cmake_language(DEFER CALL ee_add_play_vu_capture)
