if(BUILD_UTILS)
    include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/CoreSources.cmake)

    if(MSVC OR EMSCRIPTEN)
        add_library(UtilsLib STATIC ${CoreSources})
    else()
        add_library(UtilsLib SHARED ${CoreSources})
    endif()

    target_compile_definitions(UtilsLib PRIVATE ENGINE_EXPORTS)

    set_target_properties(UtilsLib PROPERTIES POSITION_INDEPENDENT_CODE ON)


    target_compile_options(UtilsLib PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CXX_COMPILE_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${C_COMPILE_FLAGS}>
        )

    target_include_directories(UtilsLib
        PUBLIC
            ${CMAKE_CURRENT_SOURCE_DIR}/Sources/Core
    )


    if(MSVC OR EMSCRIPTEN)
        target_link_libraries(UtilsLib
            PUBLIC
                ${LINK_LIBS}
                FreeImageLib
        )
    else()
        target_link_libraries(UtilsLib
            PUBLIC
                stdc++fs
                ${LINK_LIBS}
        )
    endif()

    if(WIN32)
        target_link_libraries(UtilsLib PUBLIC dbghelp)
        copy_dll_to_build_dir(UtilsLib)
    endif()

endif()
