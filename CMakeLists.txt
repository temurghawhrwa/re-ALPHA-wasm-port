# re-ALPHA: Half-Life Alpha 0.52 engine + game module, built for the browser.
#
#   emcmake cmake -S . -B build-wasm -DGAME_DATA=/path/to/hla_data
#   cmake --build build-wasm -j1
#
# GAME_DATA is the directory containing the user's own Half-Life Alpha `valve/`
# folder. It is packed into the page with --preload-file. The game data is not
# part of this repository.

cmake_minimum_required(VERSION 3.16)
project(re_alpha C CXX)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "Configure with emcmake, e.g. emcmake cmake -S . -B build-wasm")
endif()

include(${CMAKE_SOURCE_DIR}/wasm/sources.cmake)

set(GAME_DATA "" CACHE PATH "Optional: bake a local valve/ folder into the page (developer use)")

set(RA_COMPAT_INC ${CMAKE_SOURCE_DIR}/wasm/compat)
set(RA_FLAGS -fms-extensions -w -include ${RA_COMPAT_INC}/msvc_compat.h)

# ---- Game module (hl.dll), linked statically ---------------------------------
add_library(hldll STATIC ${HLDLL_SOURCES})
target_include_directories(hldll PRIVATE
  ${CMAKE_SOURCE_DIR}/src/hldll/src/dlls
  ${CMAKE_SOURCE_DIR}/src/hldll/src/public
  ${RA_COMPAT_INC})
target_compile_definitions(hldll PRIVATE _USRDLL NDEBUG)
target_compile_options(hldll PRIVATE ${RA_FLAGS} -sUSE_SDL=2)

# ---- Engine -------------------------------------------------------------------
# Platform layer (replaces the Win32 files). Filled in by wasm/platform/.
file(GLOB RA_PLATFORM_SOURCES CONFIGURE_DEPENDS
  ${CMAKE_SOURCE_DIR}/wasm/platform/*.c
  ${CMAKE_SOURCE_DIR}/wasm/platform/*.cpp)

add_executable(enginegl
  ${ENGINE_SOURCES}
  ${RA_PLATFORM_SOURCES})
target_include_directories(enginegl PRIVATE
  ${CMAKE_SOURCE_DIR}/src/enginegl/engine
  ${RA_COMPAT_INC})
target_compile_definitions(enginegl PRIVATE GLQUAKE NDEBUG)
target_compile_options(enginegl PRIVATE ${RA_FLAGS} -sUSE_SDL=2)
target_link_libraries(enginegl PRIVATE hldll)

set(RA_LINK_FLAGS
  -sUSE_SDL=2
  -sLEGACY_GL_EMULATION=1
  -sALLOW_MEMORY_GROWTH=1
  -sINITIAL_MEMORY=134217728
  -sFORCE_FILESYSTEM=1
  -sNO_EXIT_RUNTIME=1
  -sEXPORTED_RUNTIME_METHODS=callMain,ccall,cwrap,FS
  -sEXPORTED_FUNCTIONS=_main,_RA_SetBackbuffer,_RA_SetWidescreen,_RA_SetSensitivity,_RA_BuildId,_RA_SetConNotify
  -sINVOKE_RUN=0
  # The engine and game module call through function pointers cast to other
  # signatures (MSVC allowed this). WebAssembly checks signatures exactly, so
  # emulate the casts instead of trapping. Slower, but correct.
  -sEMULATE_FUNCTION_POINTER_CASTS=1
  -lidbfs.js
  --shell-file ${CMAKE_SOURCE_DIR}/wasm/shell.html)
# Optional developer shortcut: bake a local game folder into the page instead
# of asking for it in the browser. Do not publish a build made this way.
if(GAME_DATA)
  list(APPEND RA_LINK_FLAGS --preload-file ${GAME_DATA}@/)
endif()

# RA_DEBUG=ON: runtime assertions and source-level debug info (larger output).
option(RA_DEBUG "Enable Emscripten assertions and debug info" OFF)
if(RA_DEBUG)
  list(APPEND RA_LINK_FLAGS -sASSERTIONS=2 -sSTACK_OVERFLOW_CHECK=2 -g)
else()
  # Avoid aborting on WebGL type checks (e.g. "numVertices must be an integer")
  # that can fire from LEGACY_GL_EMULATION on recent Emscripten versions.
  list(APPEND RA_LINK_FLAGS -sASSERTIONS=0 -sGL_ASSERTIONS=0)
endif()
target_link_options(enginegl PRIVATE ${RA_LINK_FLAGS} -Wl,--error-limit=0)
set_target_properties(enginegl PROPERTIES SUFFIX ".html")
