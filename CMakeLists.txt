cmake_minimum_required(VERSION 3.16)
project(jadidi)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(JADIDI_BUILD_PROFILE "generic" CACHE STRING "Build profile: generic or native")

option(DEV_MODE "Enable development mode (debug physics, on-screen logs)" ON)

# detect platform
if(WIN32)
    set(BUILDING_FOR_WINDOWS TRUE)
else()
    set(BUILDING_FOR_WINDOWS FALSE)
endif()

# dependencies
if(BUILDING_FOR_WINDOWS)
    # windows: use find_package (works with vcpkg or manual installs)
    find_package(SDL2 CONFIG REQUIRED)
    find_package(SDL2_image CONFIG REQUIRED)
    find_package(SDL2_ttf CONFIG REQUIRED)
    find_package(SDL2_mixer CONFIG REQUIRED)
    find_package(Lua REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(sol2 CONFIG REQUIRED)
    find_package(box2d CONFIG REQUIRED) # Box2D uses CMake config

    # set(SDL2_LIBS SDL2::SDL2 SDL2::SDL2main)
    set(SDL2_LIBS SDL2::SDL2)
    set(SDL2_IMAGE_LIBS SDL2_image::SDL2_image)
    set(SDL2_TTF_LIBS SDL2_ttf::SDL2_ttf)
    set(SDL2_MIXER_LIBS SDL2_mixer::SDL2_mixer)
    set(LUA_LIBS ${LUA_LIBRARIES})
    set(BOX2D_LIBS box2d::box2d)
else()
    # linux: use pkg-config for SDL/Lua, but find_package for Box2D
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)
    pkg_check_modules(SDL2_IMAGE REQUIRED SDL2_image)
    pkg_check_modules(SDL2_TTF REQUIRED SDL2_ttf)
    pkg_check_modules(SDL2_MIXER REQUIRED SDL2_mixer)
    pkg_check_modules(LUA REQUIRED lua5.4)
    find_package(OpenGL REQUIRED)
    
    # sol2
    list(APPEND CMAKE_PREFIX_PATH "$ENV{HOME}/.jadidi")
    set(sol2_DIR "$ENV{HOME}/.jadidi/lib/cmake/sol2")
    find_package(sol2 CONFIG REQUIRED)

    # Box2D (uses CMake config, not pkg-config)
    find_package(box2d CONFIG REQUIRED)

    set(SDL2_LIBS ${SDL2_LIBRARIES})
    set(SDL2_IMAGE_LIBS ${SDL2_IMAGE_LIBRARIES})
    set(SDL2_TTF_LIBS ${SDL2_TTF_LIBRARIES})
    set(SDL2_MIXER_LIBS ${SDL2_MIXER_LIBRARIES})
    set(LUA_LIBS ${LUA_LIBRARIES})
    set(BOX2D_LIBS box2d::box2d)
endif()

# sol2 is header-only
if(TARGET sol2::sol2)
    set(SOL2_LIBS sol2::sol2)
elseif(TARGET sol2)
    set(SOL2_LIBS sol2)
else()
    find_path(SOL2_INCLUDE_DIR
        NAMES sol/sol.hpp
        HINTS "$ENV{HOME}/.jadidi/include"
        REQUIRED
    )

    add_library(jadidi_sol2 INTERFACE)
    target_include_directories(jadidi_sol2 INTERFACE
        "${SOL2_INCLUDE_DIR}"
    )

    set(SOL2_LIBS jadidi_sol2)
endif()

# sources
file(GLOB_RECURSE ENGINE_SOURCES "engine/*.cpp")
add_executable(jadidi
    main.cpp
    ${ENGINE_SOURCES}
    vendor/glad/src/glad.c
)

if(DEV_MODE)
    target_compile_definitions(jadidi PRIVATE DEV_MODE)
endif()

# includes
target_include_directories(jadidi PRIVATE
    engine
    vendor/glad/include
    ${SDL2_INCLUDE_DIRS}
    ${SDL2_IMAGE_INCLUDE_DIRS}
    ${SDL2_TTF_INCLUDE_DIRS}
    ${SDL2_MIXER_INCLUDE_DIRS}
    ${LUA_INCLUDE_DIRS}
    # Box2D includes are handled automatically by the box2d::box2d target
)

# link libraries
target_link_libraries(jadidi PRIVATE
    ${SDL2_LIBS}
    ${SDL2_IMAGE_LIBS}
    ${SDL2_TTF_LIBS}
    ${SDL2_MIXER_LIBS}
    OpenGL::GL
    ${LUA_LIBS}
    ${SOL2_LIBS}
    ${BOX2D_LIBS}
)

# link directories (only for linux)
if(NOT BUILDING_FOR_WINDOWS)
    target_link_directories(jadidi PRIVATE
        ${SDL2_LIBRARY_DIRS}
        ${SDL2_IMAGE_LIBRARY_DIRS}
        ${SDL2_TTF_LIBRARY_DIRS}
        ${SDL2_MIXER_LIBRARY_DIRS}
        ${LUA_LIBRARY_DIRS}
        # Box2D library dirs are handled automatically by the box2d::box2d target
    )
    target_compile_options(jadidi PRIVATE
        ${SDL2_CFLAGS_OTHER}
        ${SDL2_IMAGE_CFLAGS_OTHER}
        ${SDL2_TTF_CFLAGS_OTHER}
        ${SDL2_MIXER_CFLAGS_OTHER}
        # Box2D compile flags are handled automatically
    )
endif()

# optimization flags
if(BUILDING_FOR_WINDOWS)
    # windows: no special march needed
else()
    if(JADIDI_BUILD_PROFILE STREQUAL "native")
        target_compile_options(jadidi PRIVATE -march=native -mtune=native)
    else()
        target_compile_options(jadidi PRIVATE -march=x86-64 -mtune=generic)
    endif()
endif()
