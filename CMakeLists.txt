cmake_minimum_required(VERSION 3.22)

########################
#       PROJECT        #
########################
project(the-facility LANGUAGES C CXX)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)

########################
#     DEPENDENCIES     #
########################
set(EXTERNAL_DIR "${PROJECT_SOURCE_DIR}/external")
add_subdirectory(${EXTERNAL_DIR}/cglm EXCLUDE_FROM_ALL)

########################
#  EXECUTABLE TARGET   #
########################
file(GLOB SRC_FILES CONFIGURE_DEPENDS
  "${PROJECT_SOURCE_DIR}/src/*.c")
if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  add_executable(the-facility WIN32
    ${SRC_FILES}
    ${EXTERNAL_DIR}/cgltf.c
    ${EXTERNAL_DIR}/mikktspace/mikktspace.c
    ${EXTERNAL_DIR}/sokol.c
    ${EXTERNAL_DIR}/stb.c)
  set_property(DIRECTORY ${PROJECT_SOURCE_DIR}
    PROPERTY VS_STARTUP_PROJECT the-facility)
  target_link_libraries(the-facility PRIVATE d3d11 dxgi dxguid)
else()
  add_executable(the-facility
    ${SRC_FILES}
    ${EXTERNAL_DIR}/cgltf.c
    ${EXTERNAL_DIR}/mikktspace/mikktspace.c
    ${EXTERNAL_DIR}/sokol.c
    ${EXTERNAL_DIR}/stb.c)
endif()

target_link_libraries(the-facility PRIVATE cglm_headers)

########################
#PLATFORM DEPENDENCIES#
########################
if(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set_source_files_properties(${EXTERNAL_DIR}/sokol.c
    PROPERTIES COMPILE_FLAGS "-x objective-c")
  target_link_libraries(the-facility PRIVATE
    "-framework QuartzCore"
    "-framework Cocoa"
    "-framework Metal")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(THREADS_PREFER_PTHREAD_FLAG ON)
  find_package(Threads REQUIRED)
  target_link_libraries(the-facility PRIVATE
    Threads::Threads
    X11
    Xi
    Xcursor
    GL
    dl
    m)
endif()

########################
#   EXTERNAL HEADERS   #
########################
target_include_directories(the-facility PRIVATE
  "${EXTERNAL_DIR}/cgltf"
  "${EXTERNAL_DIR}/cimgui"
  "${EXTERNAL_DIR}/mikktspace"
  "${EXTERNAL_DIR}/sokol"
  "${EXTERNAL_DIR}/stb")

########################
#   SHADER COMPILER    #
########################
# find_program(SOKOL_SHDC
#   NAMES sokol-shdc)
# if(NOT SOKOL_SHDC)
#   message(FATAL_ERROR
#     "`sokol-shdc` not found, please install `sokol-shdc`")
# endif()
set(SOKOL_SHDC
  "C:/Users/Ramil Decierdo/sokol-tools-bin/bin/win32/sokol-shdc.exe")

if(CMAKE_SYSTEM_NAME STREQUAL "Windows")
  set(SHADER_LANGUAGE "hlsl5")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Darwin")
  set(SHADER_LANGUAGE "metal_macos")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set(SHADER_LANGUAGE "glsl430")
endif()

set(GENERATED_DIR
  "${PROJECT_SOURCE_DIR}/generated")
file(MAKE_DIRECTORY "${GENERATED_DIR}")

set(SHADER_DIR
  "${PROJECT_SOURCE_DIR}/shaders")
file(GLOB SHADER_FILES CONFIGURE_DEPENDS
  "${SHADER_DIR}/*.glsl")

set(SHADER_HEADERS)
foreach(SHADER_FILE IN LISTS SHADER_FILES)
  get_filename_component(SHADER_NAME
    ${SHADER_FILE} NAME_WE)

  set(SHADER_HEADER
    "${GENERATED_DIR}/${SHADER_NAME}.glsl.h")

  add_custom_command(
    OUTPUT "${SHADER_HEADER}"

    COMMAND "${SOKOL_SHDC}"
      --input  "${SHADER_FILE}"
      --output "${SHADER_HEADER}"
      --slang  "${SHADER_LANGUAGE}"

    DEPENDS
      "${SHADER_FILE}"
      "${SOKOL_SHDC}"

    COMMENT "Compiling shader: ${SHADER_FILE}"

    VERBATIM)

  list(APPEND SHADER_HEADERS
    "${SHADER_HEADER}")
endforeach()

add_custom_target(shaders
  DEPENDS ${SHADER_HEADERS})
add_dependencies(the-facility shaders)

target_include_directories(the-facility PRIVATE
  "${GENERATED_DIR}")

########################
#    LINKER OPTIONS    #
########################
set_target_properties(the-facility PROPERTIES LINKER_LANGUAGE C)

########################
#   COMPILER OPTIONS   #
########################
target_compile_definitions(the-facility PRIVATE
  BASE_DIR="${PROJECT_SOURCE_DIR}/")