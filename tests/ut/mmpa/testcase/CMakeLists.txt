set(MMPA_UT_TEST_LIST
    "mmpa_linux_unittest.cc"
    "../stub/mmpa_linux_stubtest.cc"
    "../../../../../src/mmpa/src/mmpa_linux.c"
    "../../../../../src/mmpa/src/mmpa_linux_thread.c"
    "../../../../../src/mmpa/src/mmpa_linux_file.c"
    "../../../../../src/mmpa/src/mmpa_linux_time.c"
    "../../../../../src/mmpa/src/mmpa_linux_atom.c"
    "../../../../../src/mmpa/src/mmpa_linux_dlfcn.c"
    "../../../../../src/mmpa/src/mmpa_linux_memory.c"
    "../../../../../src/mmpa/src/mmpa_linux_message.c"
    "../../../../../src/mmpa/src/mmpa_linux_option.c"
    "../../../../../src/mmpa/src/mmpa_linux_env.c"
)

add_executable(mmpa_cpp_utest
    ${MMPA_UT_TEST_LIST}
)

target_compile_definitions(mmpa_cpp_utest PRIVATE
    OS_TYPE=0
)

target_include_directories(mmpa_cpp_utest PRIVATE
    ${BASE_DIR}/pkg_inc/mmpa
    ${OPEN_SOURCE_DIR}/mockcpp_src/include
    ${OPEN_SOURCE_DIR}/boost-1.87.0
)

target_link_options(mmpa_cpp_utest PRIVATE
    $<$<BOOL:${ENABLE_GCOV}>:-fprofile-arcs -ftest-coverage>
    -Wl,-rpath,${CMAKE_INSTALL_PREFIX}/c_sec/lib
)

target_link_libraries(mmpa_cpp_utest PRIVATE
    $<BUILD_INTERFACE:intf_pub>
    $<BUILD_INTERFACE:c_sec_headers>
    -fsanitize=address -fsanitize=leak -fsanitize-recover=address
    c_sec
    json
    GTest::gtest
    GTest::gtest_main
    GTest::gmock
    GTest::gmock_main
    ${OPEN_SOURCE_DIR}/mockcpp/lib/libmockcpp.a
    -lgcov
)
