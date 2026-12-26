# Headless Beta 1.6.6 dedicated server executable.
add_executable(b166_server
    src/main.cpp
    src/PropertyManager.cpp
)

target_include_directories(b166_server
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(b166_server
    PRIVATE
        b166::core
)

b166_set_warnings(b166_server)
