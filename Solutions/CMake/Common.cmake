if(BUILD_COMMON)

    # --- Źródła ---
    include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/CommonSources.cmake)

    # --- Biblioteka Common ---
    if(MSVC OR EMSCRIPTEN)
        add_library(CommonLib STATIC ${CommonSources})
    else()
        add_library(CommonLib SHARED ${CommonSources})
    endif()

    set_target_properties(CommonLib PROPERTIES POSITION_INDEPENDENT_CODE ON)

    target_compile_definitions(CommonLib PRIVATE ENGINE_EXPORTS)


    # Flagi kompilacji (tylko dla tego targetu)
    target_compile_options(CommonLib PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CXX_COMPILE_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${C_COMPILE_FLAGS}>
        )

    # Include directories (nagłówki dla innych modułów)
    target_include_directories(CommonLib
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Common
    )

    # Linkowanie (jeśli potrzebne)
    target_link_libraries(CommonLib
        PRIVATE
        UtilsLib
    )
    if(WIN32)
        copy_dll_to_build_dir(CommonLib)
    endif()
endif()
