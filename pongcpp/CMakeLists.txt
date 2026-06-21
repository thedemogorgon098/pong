cmake_minimum_required(VERSION 3.16)
project(GhostPong VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Release build by default ─────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# ── Find SFML ────────────────────────────────────────────
find_package(SFML 2.5 COMPONENTS graphics window audio system REQUIRED)

# ── Executable ──────────────────────────────────────────
add_executable(ghostpong src/main.cpp)

target_link_libraries(ghostpong PRIVATE
    sfml-graphics
    sfml-window
    sfml-audio
    sfml-system
)

# ── Platform tweaks ──────────────────────────────────────
if(WIN32)
    # Remove console window on Windows release builds
    set_target_properties(ghostpong PROPERTIES WIN32_EXECUTABLE TRUE)
    target_link_libraries(ghostpong PRIVATE sfml-main)
endif()

if(APPLE)
    set_target_properties(ghostpong PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "GhostPong"
    )
endif()

# ── Install ──────────────────────────────────────────────
install(TARGETS ghostpong DESTINATION bin)

message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "SFML found: ${SFML_VERSION}")
