if(BUILD_GAME_ENGINE OR BUILD_GAME)

    # --- Źródła ---
    include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/InputSources.cmake)

    # --- Biblioteka Input ---
    if(MSVC OR EMSCRIPTEN)
        add_library(InputLib STATIC ${InputSources})
    else()
        add_library(InputLib SHARED ${InputSources})
    endif()

    target_compile_definitions(InputLib PRIVATE ENGINE_EXPORTS)

    set_target_properties(InputLib PROPERTIES POSITION_INDEPENDENT_CODE ON)

    # Flagi kompilacji (tylko dla InputLib)
    target_compile_options(InputLib PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CXX_COMPILE_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${C_COMPILE_FLAGS}>
        )

    # Include directories (jeśli Input ma swoje nagłówki)
    target_include_directories(InputLib
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Input

    )

    target_link_libraries(InputLib
        PRIVATE
        UtilsLib
    )

    if(WIN32)
        copy_dll_to_build_dir(InputLib)
    endif()
endif()
