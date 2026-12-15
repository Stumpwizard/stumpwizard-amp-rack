cmake_minimum_required(VERSION 3.20)
project(StumpwizardAmpRack VERSION 1.4.0 LANGUAGES CXX RC)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Use a Windows x86-64 compiler or x86-64 MinGW toolchain.")
endif()

set_property(SOURCE Resources.rc APPEND PROPERTY OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Stumpwizard.ico")

add_library(StumpwizardAmpRack MODULE Plugin.cpp Resources.rc)
target_compile_features(StumpwizardAmpRack PRIVATE cxx_std_17)
target_include_directories(StumpwizardAmpRack PRIVATE third_party "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(StumpwizardAmpRack PRIVATE user32 gdi32)
set_target_properties(StumpwizardAmpRack PROPERTIES
    PREFIX ""
    SUFFIX ".vst3"
    OUTPUT_NAME "Stumpwizard Amp Rack"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>/Stumpwizard Amp Rack.vst3/Contents/x86_64-win"
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>/Stumpwizard Amp Rack.vst3/Contents/x86_64-win"
)
if(MINGW)
    target_link_options(StumpwizardAmpRack PRIVATE -static -static-libgcc -static-libstdc++)
endif()

add_executable(StumpwizardAmpRackStandalone WIN32 Standalone.cpp Plugin.cpp Resources.rc)
target_compile_features(StumpwizardAmpRackStandalone PRIVATE cxx_std_17)
target_compile_definitions(StumpwizardAmpRackStandalone PRIVATE STUMPWIZARD_STANDALONE UNICODE _UNICODE)
target_include_directories(StumpwizardAmpRackStandalone PRIVATE third_party "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(StumpwizardAmpRackStandalone PRIVATE user32 gdi32 ole32 uuid avrt)
set_target_properties(StumpwizardAmpRackStandalone PROPERTIES
    OUTPUT_NAME "Stumpwizard Amp Rack"
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<0:>"
)
if(MINGW)
    target_link_options(StumpwizardAmpRackStandalone PRIVATE -municode -static -static-libgcc -static-libstdc++)
endif()



