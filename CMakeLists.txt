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
	set(MANIFOLD_PAR OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_JSBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_CBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_PYBIND OFF CACHE BOOL "" FORCE)
	set(MANIFOLD_FUZZ OFF CACHE BOOL "" FORCE)
	FetchContent_Declare(
		manifold
		GIT_REPOSITORY https://github.com/elalish/manifold.git
		GIT_TAG v4.0.0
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

if(NOT TARGET rig3D)
	if(DEFINED RIGKIT_ROOT AND NOT RIGKIT_ROOT STREQUAL "")
		set(_rig3D_dir "${RIGKIT_ROOT}/packs/rig3D")
	else()
		set(_rig3D_dir "${CMAKE_SOURCE_DIR}/packs/rig3D")
	endif()
	if(EXISTS "${_rig3D_dir}/CMakeLists.txt")
		add_subdirectory("${_rig3D_dir}" "${CMAKE_BINARY_DIR}/packs/rig3D")
	else()
		message(FATAL_ERROR "rigManifold requires rig3D under packs/rig3D")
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

add_library(${PACK_NAME} STATIC
	src/rigManifold.cpp
	src/rigManifold.h
	src/ManifoldMesh.cpp
	src/ManifoldMesh.h
	src/CadSerializers.cpp
	src/CadSerializers.h
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit rig3D rigCadComponent)
if(TARGET rigComponent)
	target_link_libraries(${PACK_NAME} PUBLIC rigComponent)
endif()
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
if(_rigManifold_has_kernel)
	target_compile_definitions(${PACK_NAME} PUBLIC RIGMANIFOLD_HAS_KERNEL=1)
	target_link_libraries(${PACK_NAME} PUBLIC ${_rigManifold_kernel_target})
	message(STATUS "Configured pack: ${PACK_NAME} (Manifold kernel via FetchContent v4.0.0)")
else()
	message(STATUS "Configured pack: ${PACK_NAME} (no Manifold kernel - available()=false)")
endif()
