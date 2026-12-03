
if(BUILD_GAME_ENGINE)
    if(MSVC)
        set(ASSIMP_BUILD_DLL OFF CACHE BOOL "" FORCE)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
        set(USE_MSVC_RUNTIME_LIBRARY_DLL OFF CACHE BOOL "" FORCE)
        set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
        set(BULLET2_MULTITHREADING OFF CACHE BOOL "" FORCE)
    else()
        set(ASSIMP_BUILD_DLL ON CACHE BOOL "" FORCE)
    endif()

    if(WIN32)
        set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "" FORCE)
    else()
        set(ASSIMP_BUILD_ZLIB ON CACHE BOOL "Build zlib from assimp sources")
    endif()

    set(ASSIMP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(ASSIMP_BUILD_ASSIMP_TOOLS OFF CACHE BOOL "" FORCE)
    set(BUILD_OPENGL3_DEMOS OFF CACHE BOOL "" FORCE)
    set(USE_GRAPHICAL_BENCHMARK OFF CACHE BOOL "" FORCE)
    set(USE_GLUT OFF CACHE BOOL "" FORCE)
    set(BUILD_CLSOCKET OFF CACHE BOOL "" FORCE)
    set(BUILD_EGL OFF CACHE BOOL "" FORCE)
    set(BUILD_ENET OFF CACHE BOOL "" FORCE)
    set(BUILD_EXTRAS OFF CACHE BOOL "" FORCE)

    if(MSVC)

    elseif(NOT EMSCRIPTEN)
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-error=maybe-uninitialized")
        set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-class-memaccess")
    elseif(EMSCRIPTEN)
        add_compile_options(-Wno-error=nontrivial-memcall)
    endif()

    # ---------------------------------------------------------
    # Bullet
    # ---------------------------------------------------------

    set(BULLET_DLL_DIR "${CMAKE_CURRENT_BINARY_DIR}/lib")

    add_subdirectory(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/bullet
        ${CMAKE_CURRENT_BINARY_DIR}/bullet
    )

    set(BULLET_LIBS
        BulletDynamics
        Bullet3Common
        Bullet3Collision
        Bullet3Dynamics
        Bullet3Geometry
        Bullet3OpenCL_clew
        BulletCollision
        BulletInverseDynamics
        BulletSoftBody
        LinearMath
    )

    # Disable warnings in Bullet source files
    if(NOT MSVC)
        foreach(target IN LISTS BULLET_LIBS)
            if(TARGET ${target})
                target_compile_options(${target} PRIVATE -w)
            endif()
        endforeach()
    endif()

    # ---------------------------------------------------------
    # Assimp
    # ---------------------------------------------------------

    set(ASSIMP_DLL_DIR "${CMAKE_CURRENT_BINARY_DIR}/assimp/bin")

    add_subdirectory(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/assimp
        ${CMAKE_CURRENT_BINARY_DIR}/assimp
    )

    # Disable warnings in Assimp source files
    if(NOT MSVC)
        get_target_property(_assimp_target assimp::assimp ALIASED_TARGET)

        if(NOT _assimp_target)
            set(_assimp_target assimp::assimp)
        endif()

        get_target_property(_assimp_imported ${_assimp_target} IMPORTED)

        if(NOT _assimp_imported)
            target_compile_options(${_assimp_target} PRIVATE -w)
        endif()
    endif()

    get_target_property(_deps assimp::assimp INTERFACE_LINK_LIBRARIES)
    message(STATUS "assimp deps: ${_deps}")

    # ---------------------------------------------------------
    # GameEngineLib
    # ---------------------------------------------------------

    include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/GameEngineSources.cmake)

    if(MSVC OR EMSCRIPTEN)
        add_library(GameEngineLib STATIC ${GameEngineSources})
    else()
        add_library(GameEngineLib SHARED ${GameEngineSources})
    endif()

    target_compile_definitions(GameEngineLib PRIVATE ENGINE_EXPORTS)

    set_target_properties(GameEngineLib PROPERTIES
        POSITION_INDEPENDENT_CODE ON
        WIN32_EXECUTABLE OFF
    )

    target_compile_options(GameEngineLib PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CXX_COMPILE_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${C_COMPILE_FLAGS}>
    )

    target_include_directories(GameEngineLib
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Sources
    )

    # Treat Bullet headers as system headers
    if(NOT MSVC)
        target_include_directories(GameEngineLib SYSTEM PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/bullet/src
        )
    endif()

    target_link_libraries(GameEngineLib
        PUBLIC
            assimp::assimp
            ${BULLET_LIBS}
            GraphicsApiLib
            InputLib
            CommonLib
            UtilsLib
            ${LINK_LIBS}
    )

    if(NOT EMSCRIPTEN)
        include_directories(
            ../../Sources/OpenGLApi
            ../../Sources/GraphicsApi
        )

        target_link_libraries(GameEngineLib
            PUBLIC
                OpenGLApiLib
                VulkanApiLib
        )
    endif()

    if(EMSCRIPTEN)
        target_link_libraries(GameEngineLib PUBLIC
            FreeImageLib
            SDL2_ttfLib
        )
    endif()

    if(WIN32)
        target_link_libraries(GameEngineLib
            PUBLIC
                DirectXApiLib
            PRIVATE
                dbghelp
        )

        copy_dll_to_build_dir(GameEngineLib)
        copy_all_dlls_to_target("${BULLET_DLL_DIR}" GameEngineLib)
        copy_all_dlls_to_target("${ASSIMP_DLL_DIR}" GameEngineLib)
    endif()

endif()
