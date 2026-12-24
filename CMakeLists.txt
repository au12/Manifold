cmake_minimum_required(VERSION 3.15)
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/VERSION MANIFOLD_VERSION)
string(STRIP "${MANIFOLD_VERSION}" MANIFOLD_VERSION)
project(manifold VERSION ${MANIFOLD_VERSION} LANGUAGES CXX)

# The simulation needs optimisation to keep up with live audio.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Let the Windows program run without the Visual C++ runtime installed.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_executable(manifold manifold.cpp)
target_compile_features(manifold PRIVATE cxx_std_17)
target_compile_definitions(manifold PRIVATE MANIFOLD_VERSION="${MANIFOLD_VERSION}")
set_target_properties(manifold PROPERTIES CXX_EXTENSIONS OFF)

if(MSVC)
  target_compile_options(manifold PRIVATE /utf-8 /EHsc /W3)
  target_compile_definitions(manifold PRIVATE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(manifold PRIVATE -Wall -Wextra)
endif()

if(WIN32)
  target_link_libraries(manifold PRIVATE winmm user32)
  if(MINGW)
    target_link_options(manifold PRIVATE -static)
  endif()
elseif(APPLE)
  target_link_libraries(manifold PRIVATE "-framework AudioToolbox")
else()
  find_package(Threads REQUIRED)
  target_link_libraries(manifold PRIVATE Threads::Threads ${CMAKE_DL_LIBS})
endif()

enable_testing()
add_test(NAME all_engines COMMAND manifold --test)
