file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

if(NOT TARGET rigComponent)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rigComponent_dir "${RIGKIT_ROOT}/packs/rigComponent")
	else()
		set(_rigComponent_dir "${CMAKE_SOURCE_DIR}/packs/rigComponent")
	endif()
	if(EXISTS "${_rigComponent_dir}/CMakeLists.txt")
		add_subdirectory("${_rigComponent_dir}" "${CMAKE_BINARY_DIR}/packs/rigComponent")
	else()
		message(FATAL_ERROR "rigManifold requires rigComponent under packs/rigComponent")
	endif()
endif()

# Opt-in CSG kernel. Default ON so Pi and desktop both get a real bake.
option(RIGMANIFOLD_FETCH_KERNEL "Fetch elalish/manifold via FetchContent" ON)

set(_rigManifold_has_kernel OFF)
set(_rigManifold_kernel_target "")

if(RIGMANIFOLD_FETCH_KERNEL)
	include(FetchContent)
	set(MANIFOLD_TEST OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_EXPORT OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_PAR OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_JSBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_CBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_PYBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_FUZZ OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(
		manifold
		GIT_REPOSITORY https://github.com/elalish/manifold.git
		GIT_TAG v3.0.1
		GIT_SHALLOW TRUE
	)
	FetchContent_MakeAvailable(manifold)
	if(TARGET manifold)
		set(_rigManifold_kernel_target manifold)
		set(_rigManifold_has_kernel ON)
	elseif(TARGET Manifold)
		set(_rigManifold_kernel_target Manifold)
		set(_rigManifold_has_kernel ON)
	else()
		message(WARNING "rigManifold: FetchContent manifold produced no link target - pack builds without kernel")
	endif()
endif()

if(NOT TARGET rigCadComponent)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rigCadComponent_dir "${RIGKIT_ROOT}/packs/rigCadComponent")
	else()
		set(_rigCadComponent_dir "${CMAKE_SOURCE_DIR}/packs/rigCadComponent")
	endif()
	if(EXISTS "${_rigCadComponent_dir}/CMakeLists.txt")
		add_subdirectory("${_rigCadComponent_dir}" "${CMAKE_BINARY_DIR}/packs/rigCadComponent")
	else()
		message(FATAL_ERROR "rigManifold requires rigCadComponent under packs/rigCadComponent")
	endif()
endif()

if(NOT TARGET rigProject)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rigProject_dir "${RIGKIT_ROOT}/packs/rigProject")
	else()
		set(_rigProject_dir "${CMAKE_SOURCE_DIR}/packs/rigProject")
	endif()
	if(EXISTS "${_rigProject_dir}/CMakeLists.txt")
		add_subdirectory("${_rigProject_dir}" "${CMAKE_BINARY_DIR}/packs/rigProject")
	endif()
endif()

add_library(${PACK_NAME} STATIC
	src/rigManifold.cpp
	src/rigManifold.h
	src/ManifoldMesh.cpp
	src/ManifoldMesh.h
	src/CadSerializers.cpp
	src/CadSerializers.h
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit rigCadComponent)
if(TARGET rigComponent)
	target_link_libraries(${PACK_NAME} PUBLIC rigComponent)
endif()
if(TARGET rigProject)
	target_link_libraries(${PACK_NAME} PUBLIC rigProject)
endif()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
if(_rigManifold_has_kernel)
	target_compile_definitions(${PACK_NAME} PUBLIC RIGMANIFOLD_HAS_KERNEL=1)
	target_link_libraries(${PACK_NAME} PUBLIC ${_rigManifold_kernel_target})
	message(STATUS "Configured pack: ${PACK_NAME} (Manifold kernel via FetchContent v3.0.1)")
else()
	message(STATUS "Configured pack: ${PACK_NAME} (no Manifold kernel - available()=false)")
endif()
