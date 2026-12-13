cmake_minimum_required (VERSION 3.10.2)

##### PLUGIN NAME #####
set(pluginname gipWebGL)

##### PLUGIN PATHS #####
set(PLUGIN_DIR ${PLUGINS_DIR}/${pluginname})
set(PLUGIN_LIBS_DIR ${PLUGIN_DIR}/libs)

if(EMSCRIPTEN)

##### DEPENDENCIES #####
# Fetched at configure time, see external/ for the pinned versions.
#
# Everything ends up in one wasm module, so the dependencies are built static.
# assimp would otherwise turn BUILD_SHARED_LIBS on for the whole build and leave
# the engine linking against a libassimp.so that the app cannot resolve.
#
# They are linked into the engine, which is a shared module, so they have to be
# position independent as well.
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
include(${PLUGIN_DIR}/external/assimp.cmake)
include(${PLUGIN_DIR}/external/freetype.cmake)

##### ENGINE DEFINES #####
# Emscripten only defines __EMSCRIPTEN__ these days, the engine sources still
# test the unprefixed name. Set after the dependencies so it stays off their
# builds.
add_compile_definitions(EMSCRIPTEN)

##### THREADS #####
# The engine links with -pthread, which asks wasm-ld for shared memory. Nothing
# is compiled with it and the web build is single threaded, so drop it.
list(REMOVE_ITEM GLIST_SHARED_LINKER_FLAGS -pthread)

list(APPEND PLUGIN_INCLUDES
		${PLUGIN_DIR}/src
		${PLUGIN_DIR}/include
		${freetype_SOURCE_DIR}/include
)

list(APPEND SRC_FILES
)

# SQLite is not built here: the engine compiles its own (libs/sqlite) on every
# platform, and a second copy fails the link with duplicate sqlite3_ symbols.
list(APPEND PLUGIN_SRCS
		${PLUGIN_DIR}/src/gWebApp.cpp
		${PLUGIN_DIR}/src/gWebCanvas.cpp
		${ENGINE_DIR}/core/gGLFWWindow.cpp
)

list(APPEND PLUGIN_LINKLIBS
		assimp
		GL
		freetype
		glfw
)

if(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux" AND CMAKE_HOST_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$")
	set(SHADERTOHEADER_EXEC_PATH "${PLUGIN_DIR}/tools/GlistShaderToHeader-linux-x86_64")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
	# No prebuilt tool runs on this processor (Linux on ARM), so it is built for
	# it once, from the engine's own source, which needs only the standard library.
	set(SHADERTOHEADER_EXEC_PATH "${CMAKE_BINARY_DIR}/GlistShaderToHeader-host")
	if(NOT EXISTS "${SHADERTOHEADER_EXEC_PATH}")
		find_program(GLIST_HOST_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH)
		if(NOT GLIST_HOST_CXX)
			message(FATAL_ERROR "gipWebGL: no C++ compiler for this computer to build GlistShaderToHeader with")
		endif()
		execute_process(
			COMMAND "${GLIST_HOST_CXX}" -std=c++17 -O2 "${ENGINE_DIR}/tools/ShaderToHeader.cpp" -o "${SHADERTOHEADER_EXEC_PATH}"
			RESULT_VARIABLE GLIST_SHADERTOHEADER_RESULT
		)
		if(NOT GLIST_SHADERTOHEADER_RESULT EQUAL 0)
			message(FATAL_ERROR "gipWebGL: building GlistShaderToHeader for this computer failed")
		endif()
	endif()
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Darwin")
	set(SHADERTOHEADER_EXEC_PATH "${PLUGIN_DIR}/tools/GlistShaderToHeader-macos-universal")
elseif(CMAKE_HOST_SYSTEM_NAME STREQUAL "Windows")
	set(SHADERTOHEADER_EXEC_PATH "${PLUGIN_DIR}/tools/GlistShaderToHeader-win-x86_64.exe")
endif()

endif()