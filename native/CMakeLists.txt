cmake_minimum_required(VERSION 3.24)
project(xm5_desktop VERSION 0.1.0 LANGUAGES CXX)
if(NOT WIN32)
  message(FATAL_ERROR "This prototype requires Windows Bluetooth APIs.")
endif()
include(FetchContent)
# Pin the upstream revision inspected in the audit. Do not build the upstream GUI.
FetchContent_Declare(sonybridge
  GIT_REPOSITORY https://github.com/AmitRajput-Dev/SonyBridge.git
  GIT_TAG d0ecd561ebf6f1cb87ffbf29528107b2221724d5
  GIT_SUBMODULES ""
  SOURCE_SUBDIR no_cmake_target)
FetchContent_MakeAvailable(sonybridge)
set(SB "${sonybridge_SOURCE_DIR}/Client")
# Keep upstream immutable; compile a generated copy with focused read APIs.
set(PATCHED "${CMAKE_CURRENT_BINARY_DIR}/patched")
file(MAKE_DIRECTORY "${PATCHED}")
file(READ "${SB}/Headphones.h" HEADPHONES_HEADER)
set(OLD_DECL "void requestMultipoint();")
string(FIND "${HEADPHONES_HEADER}" "${OLD_DECL}" DECL_POS)
if(DECL_POS EQUAL -1)
  message(FATAL_ERROR "Pinned SonyBridge header no longer matches the patch")
endif()
string(REPLACE "${OLD_DECL}" "void requestMultipoint();\n\tvoid requestPlaybackDevices();\n\tvoid requestPlaybackPin();" HEADPHONES_HEADER "${HEADPHONES_HEADER}")
file(WRITE "${PATCHED}/Headphones.h" "${HEADPHONES_HEADER}")
file(READ "${SB}/Headphones.cpp" HEADPHONES_SOURCE)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/focused_reads.inc" FOCUSED_READS)
file(WRITE "${PATCHED}/Headphones.cpp" "${HEADPHONES_SOURCE}\n${FOCUSED_READS}")
find_package(Threads REQUIRED)
add_executable(xm5-bridge src/main.cpp src/audio_meter.cpp
  "${SB}/BluetoothWrapper.cpp" "${SB}/ByteMagic.cpp"
  "${SB}/CommandSerializer.cpp" "${SB}/TimedMessageQueue.cpp"
  "${PATCHED}/Headphones.cpp" "${SB}/windows/WindowsBluetoothConnector.cpp")
target_compile_features(xm5-bridge PRIVATE cxx_std_20)
target_include_directories(xm5-bridge PRIVATE "${PATCHED}" "${SB}" "${SB}/windows")
target_compile_definitions(xm5-bridge PRIVATE UNICODE _UNICODE NOMINMAX WIN32_LEAN_AND_MEAN)
target_link_libraries(xm5-bridge PRIVATE Threads::Threads ws2_32 rpcrt4 bthprops ole32 uuid)
# Static C++ runtime for the bundled bridge. Keep the pinned upstream license.
set_property(TARGET xm5-bridge PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
file(COPY "${sonybridge_SOURCE_DIR}/LICENSE" DESTINATION "${CMAKE_CURRENT_BINARY_DIR}/licenses/SonyBridge")
