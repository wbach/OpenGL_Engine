cmake_minimum_required(VERSION 3.5)
project(GameEngineCM LANGUAGES C CXX)

set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU")
    add_compile_definitions(_GLIBCXX_USE_CXX11_ABI=1)
endif()

set(CMAKE_CONFIGURATION_TYPES
    "Debug;Release;RelWithDebInfo;MinSizeRel"
    CACHE STRING "Available build configurations" FORCE)

# --- Kompilacja ---
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(DEFINED ENV{DISTCC})
    set(CMAKE_C_COMPILER_LAUNCHER   "/usr/bin/distcc"  CACHE STRING "C compiler" FORCE)
    set(CMAKE_CXX_COMPILER_LAUNCHER "/usr/bin/distcc" CACHE STRING "C++ compiler" FORCE)
endif()

if(NOT MSVC AND WIN32)
    # Flagi, które miałeś do tej pory + dopisane na końcu flagi statyczne dla MinGW
    set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -Wl,--export-all-symbols -Wl,--allow-multiple-definition -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,--allow-multiple-definition -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic")

    # DODAJEMY RÓWNIEŻ TO (bardzo ważne dla modułów wczytywanych przez silnik):
    set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -static-libgcc -static-libstdc++ -Wl,-Bstatic -lwinpthread -Wl,-Bdynamic")
endif()

message(STATUS "CMAKE_BUILD_TYPE: ${CMAKE_BUILD_TYPE}")
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    #add_compile_options(-Wall -Wextra -Wpedantic)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(STATUS "Debug build (GCC/Clang) with sanitizers")
        add_compile_options(-O0 -g -fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined -fno-omit-frame-pointer)

    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(STATUS "Release build (GCC/Clang)")
        add_compile_options(-O3 -DNDEBUG)

    elseif(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        message(STATUS "RelWithDebInfo build (GCC/Clang)")
        add_compile_options(-O2 -g -DNDEBUG)

    elseif(CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        message(STATUS "MinSizeRel build (GCC/Clang)")
        add_compile_options(-Os -DNDEBUG)
    endif()

elseif(MSVC)
    add_compile_options(/W4 /permissive-)

    if(CMAKE_BUILD_TYPE STREQUAL "Debug")
        message(STATUS "Debug build (MSVC)")
        add_compile_options(/Zi /Od)

    elseif(CMAKE_BUILD_TYPE STREQUAL "Release")
        message(STATUS "Release build (MSVC)")
       # add_compile_options(/O2 /DNDEBUG)

    elseif(CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo")
        message(STATUS "RelWithDebInfo build (MSVC)")
        add_compile_options(/O2 /Zi /DNDEBUG)

    elseif(CMAKE_BUILD_TYPE STREQUAL "MinSizeRel")
        message(STATUS "MinSizeRel build (MSVC)")
        add_compile_options(/O1 /DNDEBUG)
    endif()
endif()


# --- Domyślne flagi i linker ---
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -pipe")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -pipe")
#set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -rdynamic")

if(UNIX AND NOT APPLE)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -rdynamic")
    set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
endif()

if(MSVC)
    set(CXX_COMPILE_FLAGS
        /W3
        /permissive
        /bigobj
        /MP
        /Zc:__cplusplus
    )
    add_definitions(-D_CRT_SECURE_NO_WARNINGS)
elseif(EMSCRIPTEN)
    set(CXX_COMPILE_FLAGS
        -Wall
        -Wextra
        -pedantic
        -Wno-error=nontrivial-memcall
    )
else()
    set(CXX_COMPILE_FLAGS
        -Wall
        -pedantic
        -Wdelete-incomplete
        -Wno-expansion-to-defined
        -Wno-deprecated
    )
    set(C_COMPILE_FLAGS
        -Wall
        -pedantic
        -Wno-expansion-to-defined
    )
endif()

if(WIN32)
    add_compile_options(-O3 -Wa,-mbig-obj)
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -mconsole")
endif()


# --- Środowisko (USERROOT) ---
if(DEFINED ENV{USERROOT})
    message(STATUS "Using sysroot: $ENV{USERROOT}")
    set(CMAKE_SYSROOT $ENV{USERROOT})
    include_directories($ENV{USERROOT}/usr/include)
endif()

# --- Opcje budowania ---
option(BUILD_ALL                 "Build everything" OFF)
option(BUILD_UTILS               "Build game engine utils" OFF)
option(BUILD_UTILS_NETWORK       "Build network utils" OFF)
option(BUILD_UTILS_NETWORK_TESTS "Build network utils tests" OFF)
option(BUILD_COMMON              "Build common" OFF)
option(BUILD_GAME_ENGINE         "Build game engine" ON)
option(BUILD_TESTS               "Build tests" OFF)
option(BUILD_BENCHMARK           "Build benchmark" OFF)
option(BUILD_GAME                "Build avatar game" ON)
option(BUILD_RPG_GAME_SERVER     "Build RPG game server" OFF)
option(BUILD_WX_EDITOR           "Build wxEditor" OFF)
option(BUILD_I386                "32bit build" OFF)
option(BUILD_WEB_GPU_GAME        "Build WebGPU backend" OFF)

message(STATUS "BUILD_UTILS_NETWORK_TESTS: ${BUILD_UTILS_NETWORK_TESTS}")
message(STATUS "BUILD_WX_EDITOR: ${BUILD_WX_EDITOR}")
message(STATUS "BUILD_GAME: ${BUILD_GAME}")
message(STATUS "BUILD_TESTS: ${BUILD_TESTS}")
message(STATUS "BUILD_GAME_ENGINE: ${BUILD_GAME_ENGINE}")

# --- Makro do włączania komponentów ---
macro(enable_components)
    foreach(comp ${ARGV})
        set(${comp} ON CACHE BOOL "" FORCE)
    endforeach()
endmacro()

if(BUILD_ALL)
    enable_components(
        BUILD_UTILS
        BUILD_UTILS_NETWORK
        BUILD_UTILS_NETWORK_TESTS
        BUILD_COMMON
        BUILD_GAME_ENGINE
        BUILD_TESTS
        BUILD_GAME
        BUILD_RPG_GAME_SERVER
        BUILD_WX_EDITOR
    )
endif()

if(BUILD_WX_EDITOR)
    enable_components(BUILD_UTILS BUILD_UTILS_NETWORK BUILD_COMMON BUILD_GAME_ENGINE)
    set(BUILD_EDITOR OFF CACHE BOOL "" FORCE)
endif()

if(BUILD_GAME)
    enable_components(BUILD_UTILS BUILD_UTILS_NETWORK BUILD_COMMON BUILD_GAME_ENGINE)
endif()

if(BUILD_TESTS)
    enable_components(BUILD_UTILS BUILD_UTILS_NETWORK BUILD_UTILS_NETWORK_TESTS BUILD_COMMON BUILD_GAME_ENGINE)
endif()

# --- 32-bit ---
if(BUILD_I386)
    add_compile_options(-m32)
    set(CMAKE_C_FLAGS   "${CMAKE_C_FLAGS} -m32")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")
    set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -m32")
endif()

# --- Ścieżki globalne ---
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Sources/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Sources/Core/
    #${CMAKE_CURRENT_SOURCE_DIR}/../../Sources/UtilsNetwork/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/glm
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/assimp/include/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/bullet/src/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/rapidxml-1.13/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/rapidjson-1.1.0/include/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/magic_enum-v0.9.7/include/
    ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/miniaudio-0.11.25/
)

function(copy_dll_to_build_dir lib_target)
add_custom_command(TARGET ${lib_target} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:${lib_target}>
        ${CMAKE_BINARY_DIR}
        COMMENT "Kopiowanie ${lib_target} do folderu wykonywalnego"
)
endfunction()

function(copy_all_dlls_to_target dll_dir exe_target)
    file(GLOB DLL_FILES "${dll_dir}/*.dll")

    foreach(dll_file ${DLL_FILES})
        add_custom_command(TARGET ${exe_target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${dll_file}"
                ${CMAKE_BINARY_DIR}
                COMMENT "Kopiowanie ${dll_file} do folderu wykonywalnego"
        )
    endforeach()
endfunction()

if(EMSCRIPTEN)
    add_compile_options(
        "-sMEMORY64=1"
        "-pthread"
    )
    add_link_options(
        "-sMEMORY64=1"
        "-pthread"
    )
endif()

# --- Platform sources ---
include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/WindowsSources.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/Unix.cmake)

# --- Wspólne biblioteki ---
include(${CMAKE_CURRENT_SOURCE_DIR}/Core.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/Input.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/GraphicsApi.cmake)
include(${CMAKE_CURRENT_SOURCE_DIR}/Common.cmake)

# --- Silnik ---
include(${CMAKE_CURRENT_SOURCE_DIR}/GameEngine.cmake)

# --- Pozostałe backendy i aplikacje ---
if(NOT BUILD_WEB_GPU_GAME)
    include(${CMAKE_CURRENT_SOURCE_DIR}/NetworkUtils.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/DirectXApi.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/OpenGLApi.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/VulkanApi.cmake)

    include(${CMAKE_CURRENT_SOURCE_DIR}/NetworkUtilsTests.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/WxEditor.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/Game.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/GameServer.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/Tests.cmake)
    include(${CMAKE_CURRENT_SOURCE_DIR}/Benchmark.cmake)
else()
    include(${CMAKE_CURRENT_SOURCE_DIR}/WebGpuApi.cmake)
endif()



# --- Debug info ---
message(STATUS "Build configuration:")
foreach(opt
    BUILD_I386 BUILD_UTILS BUILD_UTILS_NETWORK BUILD_UTILS_NETWORK_TESTS
    BUILD_COMMON BUILD_GAME_ENGINE BUILD_TESTS BUILD_GAME
    BUILD_RPG_GAME_SERVER BUILD_WX_EDITOR
)
    message(STATUS "  ${opt}: ${${opt}}")
endforeach()

get_filename_component(PROJECT_ROOT_PATH
    "${CMAKE_CURRENT_SOURCE_DIR}/../../Sources"
    ABSOLUTE
)

add_compile_definitions(
    PROJECT_ROOT_PATH="${PROJECT_ROOT_PATH}"
)

message(STATUS "CMAKE_CURRENT_SOURCE_DIR: ${CMAKE_CURRENT_SOURCE_DIR}")
message(STATUS "CMAKE_CURRENT_LIST_DIR:  ${CMAKE_CURRENT_LIST_DIR}")
message(STATUS "PROJECT_BINARY_DIR:      ${PROJECT_BINARY_DIR}")

find_program(CLANG_FORMAT_EXE NAMES "clang-format")

if(CLANG_FORMAT_EXE)
    # Normalizujemy ścieżkę do głównego katalogu repozytorium (usuwa '/../../')
    set(PROJECT_ROOT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../..")
    cmake_path(NORMAL_PATH PROJECT_ROOT_DIR)

    file(GLOB_RECURSE ALL_SOURCE_FILES
        CONFIGURE_DEPENDS
        "${PROJECT_ROOT_DIR}/Sources/*.cpp"
        "${PROJECT_ROOT_DIR}/Sources/*.hpp"
        "${PROJECT_ROOT_DIR}/Sources/*.c"
        "${PROJECT_ROOT_DIR}/Sources/*.h"
    )

    if(ALL_SOURCE_FILES)
        add_custom_target(format
            COMMAND ${CLANG_FORMAT_EXE} -i -style=file ${ALL_SOURCE_FILES}
            WORKING_DIRECTORY "${PROJECT_ROOT_DIR}"
            COMMENT "Formatowanie kodu w Sources za pomocą clang-format..."
        )
    else()
        message(WARNING "Nie znaleziono plików w: ${PROJECT_ROOT_DIR}/Sources")
    endif()
endif()
