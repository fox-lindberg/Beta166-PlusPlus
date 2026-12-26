# SDL2 + OpenGL 3.3 Core Profile client executable.
find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED IMPORTED_TARGET sdl2)
pkg_check_modules(SDL2_IMAGE REQUIRED IMPORTED_TARGET SDL2_image)
pkg_check_modules(OPENAL REQUIRED IMPORTED_TARGET openal)
find_package(OpenGL REQUIRED)

add_executable(b166_client
    src/main.cpp
    src/assets/JarReader.cpp
    src/gfx/ShaderProgram.cpp
    src/gfx/Tessellator.cpp
    src/gfx/TextureLoader.cpp
    src/render/ChunkMesher.cpp
)

target_include_directories(b166_client
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(b166_client
    PRIVATE
        b166::core
        PkgConfig::SDL2
        PkgConfig::SDL2_IMAGE
        PkgConfig::OPENAL
        OpenGL::GL
)

b166_set_warnings(b166_client)
