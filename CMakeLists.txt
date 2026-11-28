cmake_minimum_required(VERSION 3.22)
project(Timeline VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(TIMELINE_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../SightLine/.tools/JUCE-8.0.6" CACHE PATH "JUCE 8 source tree")
set(TIMELINE_CORE Source/core/TimeEngine.cpp)
enable_testing()
add_executable(TimelineTests Tests/main.cpp ${TIMELINE_CORE})
target_include_directories(TimelineTests PRIVATE Source)
add_test(NAME TimelineDSP COMMAND TimelineTests)
if(NOT MSVC)
    target_compile_options(TimelineTests PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
if(MINGW)
  target_link_options(TimelineTests PRIVATE -static -static-libgcc -static-libstdc++)
endif()
if(EXISTS "${TIMELINE_JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${TIMELINE_JUCE_DIR}" "${CMAKE_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)
    if(APPLE)
        set(IOLINE_ICON_ARGS
            ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon-1024.png"
            ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon-256.png")
    endif()
    juce_add_plugin(Timeline
        ${IOLINE_ICON_ARGS}
        COMPANY_NAME "Cdbx"
        BUNDLE_ID "com.codebuff.timeline"
        PLUGIN_MANUFACTURER_CODE Cdbx
        PLUGIN_CODE Tmln
        PRODUCT_NAME "timeline"
        DESCRIPTION "Draw rhythm into time"
        IS_SYNTH FALSE
        NEEDS_MIDI_INPUT TRUE
        NEEDS_MIDI_OUTPUT FALSE
        IS_MIDI_EFFECT FALSE
        EDITOR_WANTS_KEYBOARD_FOCUS FALSE
        COPY_PLUGIN_AFTER_BUILD FALSE
        FORMATS VST3 AU Standalone
        VST3_CATEGORIES "Fx" "Delay")
    target_sources(Timeline PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp ${TIMELINE_CORE})
    target_include_directories(Timeline PRIVATE Source)
    target_compile_definitions(Timeline PUBLIC
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0 JUCE_STRICT_REFCOUNTEDPOINTER=1)
    set(TIMELINE_WIN_LIBS)
    if(WIN32)
        set(TIMELINE_WIN_LIBS wininet winmm ws2_32 ole32 oleaut32 uuid version shlwapi user32 gdi32
            shell32 comdlg32 imm32 rstrtmgr dwmapi d2d1 d3d11 dxgi dcomp windowscodecs setupapi
            crypt32 secur32 winhttp uxtheme oleacc propsys hid shcore dbghelp comctl32 avrt ksuser)
        target_sources(Timeline_Standalone PRIVATE Source/platform/win_manifest.rc)
        target_sources(Timeline_VST3 PRIVATE Source/platform/dll_manifest.rc)
        # The .rc files name app.manifest and app.ico relative to their own directory.
        if(MSVC)
            set(CMAKE_RC_FLAGS "${CMAKE_RC_FLAGS} /I\"${CMAKE_CURRENT_SOURCE_DIR}/Source/platform\"")
        else()
            set_source_files_properties(Source/platform/win_manifest.rc Source/platform/dll_manifest.rc
                PROPERTIES COMPILE_FLAGS "--include-dir=${CMAKE_CURRENT_SOURCE_DIR}/Source/platform")
        endif()
    endif()
    target_link_libraries(Timeline PRIVATE juce::juce_audio_utils
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags ${TIMELINE_WIN_LIBS})
    add_executable(TimelineSmoke Tests/smoke.cpp)
    target_include_directories(TimelineSmoke PRIVATE Source "${TIMELINE_JUCE_DIR}/modules")
    target_compile_definitions(TimelineSmoke PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_STRICT_REFCOUNTEDPOINTER=1
        JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=1)
    target_link_libraries(TimelineSmoke PRIVATE Timeline ${TIMELINE_WIN_LIBS})
    if(WIN32)
        target_sources(TimelineSmoke PRIVATE Source/platform/win_manifest.rc)
        if(MSVC)
            # These targets embed app.manifest via their .rc files. MSVC's generated
            # manifest would duplicate resource 1 (executables) or 2 (the VST3 DLL).
            foreach(timelineTarget Timeline_VST3 Timeline_Standalone TimelineSmoke)
                target_link_options(${timelineTarget} PRIVATE /MANIFEST:NO)
            endforeach()
        endif()
    endif()
    add_test(NAME TimelineSmoke COMMAND TimelineSmoke)
  if(MINGW)
    foreach(timelineTarget Timeline_VST3 Timeline_Standalone TimelineSmoke)
            target_link_options(${timelineTarget} PRIVATE -static -static-libgcc -static-libstdc++)
        endforeach()
    endif()
else()
    message(WARNING "JUCE not found at ${TIMELINE_JUCE_DIR}; only DSP tests are available.")
endif()
