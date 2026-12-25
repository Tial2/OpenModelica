# Builds only OMEdit and OMPlot, against an installed OpenModelica. See README.md.
cmake_minimum_required(VERSION 3.21)
project(OMEditOnly LANGUAGES C CXX)

get_filename_component(REPO "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
set(OMHOME "" CACHE PATH "Installed OpenModelica")
set(PREPARED "" CACHE PATH "Directory with the files that build.ps1 generates")
set(IMPLIBS "${PREPARED}/implibs")
set(OMC_SCRIPTING_API_QT_DIR "${PREPARED}/scripting-api-qt")

list(APPEND CMAKE_MODULE_PATH "${REPO}/cmake/modules/")
set(OPENMODELICA_NEW_CMAKE_BUILD ON)
include(${REPO}/cmake/omc_utils.cmake)

add_compile_definitions(WIN32_LEAN_AND_MEAN)
add_compile_options(/utf-8 /bigobj "$<$<COMPILE_LANGUAGE:CXX>:/EHsc>")
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(BUILD_SHARED_LIBS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

option(OM_UPDATE_TRANSLATIONS "" OFF)
option(OM_UNITY_BUILD "" OFF)
option(OM_OMEDIT_BUNDLE_LANGUAGE_SERVER "" OFF)
set(OM_QT_MAJOR_VERSION 6)
include(GNUInstallDirs)

# --- omc::config -----------------------------------------------------------
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/config)
set(OMCompiler_SOURCE_DIR ${REPO}/OMCompiler)
set(OMCompiler_BINARY_DIR ${CMAKE_BINARY_DIR}/config)
set(OM_LIBRARY_ARCH x86_64-windows-msvc)
set(host_short ${OM_LIBRARY_ARCH})
set(SOURCE_REVISION "v2.0.0-dev-modern-ui")
set(SHREXT .dll)
set(MODELICA_SPEC_PLATFORM win64)
set(OPENMODELICA_SPEC_PLATFORM x86_64-windows)
set(CONFIG_WITH_OPENMP 0)
set(WITH_HWLOC 0)
set(USE_GRAPH 0)
configure_file(${REPO}/OMCompiler/omc_config.unix.h.in ${CMAKE_BINARY_DIR}/config/omc_config.unix.h)
configure_file(${REPO}/OMCompiler/revision.h.in ${CMAKE_BINARY_DIR}/config/revision.h)
add_library(omc_config INTERFACE)
add_library(omc::config ALIAS omc_config)
target_include_directories(omc_config INTERFACE ${CMAKE_BINARY_DIR}/config ${REPO}/OMCompiler)

# --- third-party libraries --------------------------------------------------
set(P3 ${REPO}/OMCompiler/3rdParty)
add_subdirectory(${P3}/ryu 3rd/ryu)
add_library(omc::3rd::ryu ALIAS ryu)
add_subdirectory(${P3}/zlib 3rd/zlib)
add_library(omc::3rd::zlib ALIAS zlib)
add_subdirectory(${P3}/open62541 3rd/open62541)
add_library(omc::3rd::opcua ALIAS opcua)
add_subdirectory(${P3}/simdjson 3rd/simdjson)
add_library(omc::3rd::simdjson ALIAS simdjson)

set(ZMQ_BUILD_TESTS OFF CACHE BOOL "")
set(ZMQ_BUILD_STATIC ON CACHE BOOL "")
set(ZMQ_BUILD_SHARED OFF CACHE BOOL "")
add_subdirectory(${P3}/libzmq 3rd/libzmq)
add_library(omc::3rd::libzmq ALIAS libzmq-static)

set(FMILIB_GENERATE_DOXYGEN_DOC OFF CACHE BOOL "")
set(FMILIB_BUILD_TESTS OFF CACHE BOOL "")
set(FMILIB_BUILD_SHARED_LIB OFF CACHE BOOL "")
set(FMILIB_EXPAT_AS_SUBPROJECT ON CACHE BOOL "")
set(EXPAT_DEBUG_POSTFIX "" CACHE STRING "" FORCE)
add_subdirectory(${P3}/fmi-library 3rd/fmi-library)
set(FI ${CMAKE_BINARY_DIR}/fmil-include)
file(MAKE_DIRECTORY ${FI})
file(COPY ${FMILibrary_SOURCE_DIR}/Config.cmake/fmilib.h DESTINATION ${FI})
foreach(d FMI FMI1 FMI2 FMI3)
  file(COPY ${FMILibrary_SOURCE_DIR}/src/Import/include/${d} DESTINATION ${FI})
  file(COPY ${FMILibrary_SOURCE_DIR}/src/Util/include/${d} DESTINATION ${FI})
endforeach()
file(COPY ${FMILibrary_SOURCE_DIR}/src/Util/include/JM DESTINATION ${FI})
foreach(d FMI1 FMI2 FMI3)
  file(COPY ${FMILibrary_SOURCE_DIR}/ThirdParty/FMI/default/${d} DESTINATION ${FI})
endforeach()
file(COPY ${FMILibrary_BINARY_DIR}/fmilib_config_include/fmilib_config.h DESTINATION ${FI})
target_include_directories(fmilib INTERFACE ${FI})
target_link_libraries(fmilib PUBLIC omc::3rd::zlib)
add_library(omc::3rd::fmilib ALIAS fmilib)

# --- prebuilt backend -------------------------------------------------------
add_library(OpenModelicaCompiler SHARED IMPORTED GLOBAL)
set_target_properties(OpenModelicaCompiler PROPERTIES
  IMPORTED_LOCATION ${OMHOME}/bin/OpenModelicaCompiler.dll
  IMPORTED_IMPLIB ${IMPLIBS}/OpenModelicaCompiler.lib
  INTERFACE_COMPILE_DEFINITIONS IMPORT_INTO=1
  INTERFACE_INCLUDE_DIRECTORIES
    "${REPO}/OMCompiler/Compiler/OpenModelica.rs/libopenmodelica_compiler/include;${REPO}/OMCompiler/SimulationRuntime/c")
target_link_libraries(OpenModelicaCompiler INTERFACE fmilib omc::3rd::libzmq omc::config)

add_library(omc::result SHARED IMPORTED GLOBAL)
set_target_properties(omc::result PROPERTIES
  IMPORTED_LOCATION ${OMHOME}/bin/omc_result.dll
  IMPORTED_IMPLIB ${IMPLIBS}/omc_result.lib
  INTERFACE_INCLUDE_DIRECTORIES ${REPO}/OMCompiler/SimulationRuntime/rust/openmodelica_result_capi/include)

add_library(omc::runtime_rust STATIC IMPORTED GLOBAL)
set_target_properties(omc::runtime_rust PROPERTIES
  IMPORTED_LOCATION ${PREPARED}/rust-omcruntime/release/omcruntime_rust.lib
  INTERFACE_INCLUDE_DIRECTORIES ${REPO}/OMCompiler/Compiler/runtime/rust/include
  INTERFACE_LINK_LIBRARIES "ws2_32;userenv;ntdll;bcrypt;advapi32")

# build.ps1 generates the scripting API; this gives ninja a producer for it.
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/codegen.stamp
  COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_BINARY_DIR}/codegen.stamp
  BYPRODUCTS ${OMC_SCRIPTING_API_QT_DIR}/OpenModelicaScriptingAPIQt.cpp ${OMC_SCRIPTING_API_QT_DIR}/OpenModelicaScriptingAPIQt.h)
add_custom_target(rust_codegen DEPENDS ${CMAKE_BINARY_DIR}/codegen.stamp)

set(WITH_STATIC_CRT OFF CACHE BOOL "" FORCE)
# --- the GUI itself ---------------------------------------------------------
add_subdirectory(${REPO}/OMParser OMParser)
add_subdirectory(${REPO}/OMPlot OMPlot)
add_subdirectory(${REPO}/OMEdit OMEdit)
