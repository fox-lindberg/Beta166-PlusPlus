# Unit and Java differential parity tests using GTest.
find_package(GTest REQUIRED)

add_executable(b166_tests
    unit/test_java_primitives.cpp
    unit/test_nbt_mcregion.cpp
    unit/test_registries.cpp
    unit/test_worldgen.cpp
    unit/test_entities_inventory.cpp
    unit/test_packets.cpp
    unit/test_b166_quirks.cpp
    diff/test_java_differential.cpp
)

target_link_libraries(b166_tests
    PRIVATE
        b166::core
        GTest::gtest_main
)

b166_set_warnings(b166_tests)

include(GoogleTest)
gtest_discover_tests(b166_tests)
