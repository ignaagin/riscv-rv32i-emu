add_executable(rv32_tests
    test_ram.cpp
    test_bus.cpp
    test_decoder.cpp
    test_cpu.cpp
)

target_link_libraries(rv32_tests PRIVATE
    rv32_core
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(rv32_tests)