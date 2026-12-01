cmake_minimum_required(VERSION 3.20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
project(VEmulator LANGUAGES CXX RC)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ONE deterministic output folder for every generator / config
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/out")
foreach(_cfg DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
  set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${_cfg} "${CMAKE_BINARY_DIR}/out")
endforeach()

if(NOT EXISTS "${CMAKE_SOURCE_DIR}/assets/vemulator.ico")
  message(FATAL_ERROR "Icon missing. Run: python assets/gen_icon.py")
endif()
configure_file("${CMAKE_SOURCE_DIR}/assets/vemulator.ico" "${CMAKE_BINARY_DIR}/vemulator.ico" COPYONLY)
configure_file("${CMAKE_SOURCE_DIR}/src/app.manifest"     "${CMAKE_BINARY_DIR}/app.manifest"   COPYONLY)
file(WRITE "${CMAKE_BINARY_DIR}/app.rc" "101 ICON \"vemulator.ico\"\n1 24 \"app.manifest\"\n")

add_executable(VEmulator WIN32 src/main.cpp "${CMAKE_BINARY_DIR}/app.rc")
target_compile_definitions(VEmulator PRIVATE UNICODE _UNICODE _CRT_SECURE_NO_WARNINGS)
if(MSVC)
  target_compile_options(VEmulator PRIVATE /utf-8 /EHsc /W3)
endif()
