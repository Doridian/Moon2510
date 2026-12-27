# The native build of src/ (docs/PORT.md): clang or gcc, x86-64.
# So far object libraries: the program also needs the
# tables tools/port_link.py makes from the player's executable, over several
# links, and `tools/port.py link` does all of it (docs/PORT.md, "Linking").
cmake_minimum_required(VERSION 3.20)
project(Moon2510 CXX)

if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    message(FATAL_ERROR "src/ is built with clang or gcc for now, not ${CMAKE_CXX_COMPILER_ID}")
endif()
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE RelWithDebInfo)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

# The flags, from port/flags.txt
set(kind clang)
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set(kind gnu)
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS flags.txt blocked.tsv)
file(STRINGS flags.txt lines REGEX "^[^#]")
set(flags)
foreach(line IN LISTS lines)
    if(line MATCHES "^([a-z]+): (.*)$")
        if(NOT CMAKE_MATCH_1 STREQUAL kind)
            continue()
        endif()
        set(line "${CMAKE_MATCH_2}")
    endif()
    list(APPEND flags "${line}")
endforeach()

# Every file of src/ but the ones port/blocked.tsv gives a reason for
# (file, cause)
file(GLOB sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/../src/*.cpp")
file(STRINGS blocked.tsv blocked REGEX "^[a-z]")
foreach(line IN LISTS blocked)
    if(line MATCHES "^([a-z0-9_]+\\.cpp)\t(.*)$")
        list(REMOVE_ITEM sources "${CMAKE_CURRENT_SOURCE_DIR}/../src/${CMAKE_MATCH_1}")
        message(STATUS "left out: src/${CMAKE_MATCH_1}: ${CMAKE_MATCH_2}")
    endif()
endforeach()

add_library(game OBJECT ${sources})
target_compile_definitions(game PRIVATE PORT)
target_include_directories(game PRIVATE include)
target_compile_options(game PRIVATE ${flags} "SHELL:-include msvc.h")
if(kind STREQUAL "gnu")
    # The x87, as the original's code has it (docs/PORT.md, "Numbers"); SSE3 has
    # it make whole numbers by itself (fisttp)
    target_compile_options(game PRIVATE -mfpmath=387 -msse3)
else()
    # clang: floats computed as doubles, on any processor
    target_compile_options(game PRIVATE -ffp-eval-method=double)
endif()

# The layer between the game and the system (docs/PORT.md, "The platform
# layer"), with one of its two sides
option(MOON_HEADLESS "No window and no sound: for replays and tests" OFF)
set(side sdl)
if(MOON_HEADLESS)
    set(side headless)
endif()
set(system linux)
if(APPLE)
    set(system mac)
endif()
file(GLOB layer CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/platform/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/platform/posix/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/platform/${system}/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/platform/${side}/*.cpp")
add_library(platform OBJECT ${layer})
target_compile_definitions(platform PRIVATE PORT)
target_include_directories(platform PRIVATE include)
target_compile_options(platform PRIVATE ${flags} "SHELL:-include msvc.h")
# The texts' fonts
find_package(Freetype REQUIRED)
target_include_directories(platform PRIVATE ${FREETYPE_INCLUDE_DIRS})
target_link_libraries(platform PUBLIC Freetype::Freetype)
if(NOT MOON_HEADLESS)
    find_package(SDL3 REQUIRED CONFIG)
    target_link_libraries(platform PUBLIC SDL3::SDL3)
endif()

# The start, the original's data and VC6's C runtime (docs/PORT.md, "Linking")
file(GLOB runtime CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/runtime/*.cpp")
add_library(runtime OBJECT ${runtime})
target_compile_definitions(runtime PRIVATE PORT)
target_include_directories(runtime PRIVATE include)
target_compile_options(runtime PRIVATE ${flags} "SHELL:-include msvc.h")
