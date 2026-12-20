cmake_minimum_required(VERSION 3.20)
project(StumpwizardsGuitarToyBox VERSION 1.4.0 LANGUAGES CXX RC)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a Windows x86-64 compiler or x86-64 MinGW toolchain.")
endif()

set_property(SOURCE Resources.rc APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Stumpwizard.ico")

add_library(StumpwizardsGuitarToyBox MODULE Plugin.cpp Resources.rc)
target_compile_features(StumpwizardsGuitarToyBox PRIVATE cxx_std_17)
target_include_directories(StumpwizardsGuitarToyBox PRIVATE third_party "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(StumpwizardsGuitarToyBox PRIVATE user32 gdi32)
set_target_properties(StumpwizardsGuitarToyBox PROPERTIES
    PREFIX ""
    SUFFIX ".vst3"
    OUTPUT_NAME "Stumpwizards Guitar Toy Box"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>/Stumpwizards Guitar Toy Box.vst3/Contents/x86_64-win"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>/Stumpwizards Guitar Toy Box.vst3/Contents/x86_64-win"
)
if(MINGW)
    target_link_options(StumpwizardsGuitarToyBox PRIVATE -static -static-libgcc -static-libstdc++)
endif()

add_executable(StumpwizardsGuitarToyBoxStandalone WIN32 Standalone.cpp Plugin.cpp Resources.rc)
target_compile_features(StumpwizardsGuitarToyBoxStandalone PRIVATE cxx_std_17)
target_compile_definitions(StumpwizardsGuitarToyBoxStandalone PRIVATE STUMPWIZARD_STANDALONE UNICODE _UNICODE)
target_include_directories(StumpwizardsGuitarToyBoxStandalone PRIVATE third_party "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(StumpwizardsGuitarToyBoxStandalone PRIVATE user32 gdi32 ole32 uuid avrt)
set_target_properties(StumpwizardsGuitarToyBoxStandalone PROPERTIES
    OUTPUT_NAME "Stumpwizards Guitar Toy Box"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>"
)
if(MINGW)
    target_link_options(StumpwizardsGuitarToyBoxStandalone PRIVATE -municode -static -static-libgcc -static-libstdc++)
endif()

# Optional local build only. The Steinberg SDK is not fetched or redistributed.
set(STUMPWIZARD_ASIO_SDK "" CACHE PATH "Local Steinberg ASIO SDK root (optional)")
if(STUMPWIZARD_ASIO_SDK)
    if(NOT EXISTS "${STUMPWIZARD_ASIO_SDK}/common/iasiodrv.h")
        message(FATAL_ERROR "STUMPWIZARD_ASIO_SDK must point to the ASIO SDK root.")
    endif()
    target_compile_definitions(StumpwizardsGuitarToyBoxStandalone PRIVATE STUMPWIZARD_ASIO)
    target_include_directories(StumpwizardsGuitarToyBoxStandalone PRIVATE "${STUMPWIZARD_ASIO_SDK}/common")
    target_link_libraries(StumpwizardsGuitarToyBoxStandalone PRIVATE advapi32)
    if(MSVC)
        target_link_options(StumpwizardsGuitarToyBoxStandalone PRIVATE /STACK:16777216)
    elseif(MINGW)
        target_compile_options(StumpwizardsGuitarToyBoxStandalone PRIVATE -march=x86-64)
        target_link_options(StumpwizardsGuitarToyBoxStandalone PRIVATE -Wl,--stack,16777216)
    endif()
endif()
