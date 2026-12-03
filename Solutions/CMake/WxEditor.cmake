if(BUILD_WX_EDITOR)
    option(BUILD_UNIT_TESTS "" OFF)

    set(wxUSE_GRAPHICS_DIRECT2D OFF CACHE BOOL "" FORCE)
    set(wxUSE_DIRECT2D OFF CACHE BOOL "" FORCE)
    set(wxUSE_MANIFEST ON CACHE BOOL "" FORCE)
    set(wxUSE_LIBWEBP builtin CACHE STRING "" FORCE)

    #find_package(wxWidgets REQUIRED gl core base)
    #include(${wxWidgets_USE_FILE})

    include(${CMAKE_CURRENT_SOURCE_DIR}/Sources/WxEditorSources.cmake)

    set(WX_WIDGETS_DLL_DIR "${CMAKE_CURRENT_BINARY_DIR}/wxWidgets/lib/gcc_x64_dll")

    add_subdirectory(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/wxWidgets/
        ${CMAKE_CURRENT_BINARY_DIR}/wxWidgets
    )

    # Disable warnings in wxWidgets source files
    if(NOT MSVC)
        foreach(target
            wxbase
            wxbase_net
            wxbase_xml
            wxcore
            wxgl
            wxaui
            wxpropgrid
            wxhtml
            wxadv
            wxrichtext
            wxstc
            wxwebview
            wxscintilla
        )
            if(TARGET ${target})
                target_compile_options(${target} PRIVATE -w)
            endif()
        endforeach()
    endif()

    add_executable(WxEditorExe ${WxEditorSources})

    if(WIN32 AND MINGW)
        target_sources(WxEditorExe PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/resource.rc
        )
    endif()

    target_compile_options(WxEditorExe PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:${CXX_COMPILE_FLAGS}>
        $<$<COMPILE_LANGUAGE:C>:${C_COMPILE_FLAGS}>
    )

    # wxWidgets headers as SYSTEM
    target_include_directories(WxEditorExe SYSTEM PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../Tools/common/wxWidgets/include
        ${CMAKE_CURRENT_BINARY_DIR}/wxWidgets/lib/gcc_x64_dll/mswu
    )

    target_include_directories(WxEditorExe PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../../Sources/GameEngine
        ${CMAKE_CURRENT_SOURCE_DIR}/Sources/WxEditor
    )

    target_link_libraries(WxEditorExe
        PUBLIC
            GameEngineLib
            OpenGLApiLib
            VulkanApiLib
            $<$<PLATFORM_ID:Windows>:DirectXApiLib>
            GraphicsApiLib
            InputLib
            CommonLib
            UtilsLib
            wx::base
            wx::core
            wx::gl
            wx::aui
            wx::propgrid
            ${BULLET_LIBS}
            ${LINK_LIBS}
    )

    if(WIN32)
        copy_all_dlls_to_target("${WX_WIDGETS_DLL_DIR}" WxEditorExe)
    endif()

endif()
