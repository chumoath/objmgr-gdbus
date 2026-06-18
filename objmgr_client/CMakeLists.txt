cmake_minimum_required(VERSION 3.16)
project(objmgr_client C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(GIO_UNIX REQUIRED gio-unix-2.0)

set(MAPPER_IFACE "xyz.openbmc_project.ObjectMapper")
set(MAPPER_PATH "/xyz/openbmc_project/object_mapper")

set(XML_FILE ${CMAKE_CURRENT_SOURCE_DIR}/data/xyz.openbmc_project.Association.Definitions.xml)
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_DIR})

add_custom_command(
    OUTPUT ${GENERATED_DIR}/client-generated.c
           ${GENERATED_DIR}/client-generated.h
    COMMAND gdbus-codegen
        --interface-prefix=xyz.openbmc_project.
        --generate-c-code=${GENERATED_DIR}/client-generated
        --c-namespace=Client
        ${XML_FILE}
    DEPENDS ${XML_FILE}
    COMMENT "Generating D-Bus glue code from XML introspection"
)

add_custom_target(generated_code DEPENDS
    ${GENERATED_DIR}/client-generated.c
    ${GENERATED_DIR}/client-generated.h
)

add_executable(objmgr_client
    src/main.c
    src/client_bus.c
    src/test_runner.c
    ${GENERATED_DIR}/client-generated.c
)

add_dependencies(objmgr_client generated_code)

target_include_directories(objmgr_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GENERATED_DIR}
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GIO_UNIX_INCLUDE_DIRS}
)

target_compile_options(objmgr_client PRIVATE
    -Wall -Wextra -Wpedantic
    ${GLIB_CFLAGS_OTHER}
)

target_link_libraries(objmgr_client
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GIO_UNIX_LIBRARIES}
)

target_link_directories(objmgr_client PRIVATE
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GIO_UNIX_LIBRARY_DIRS}
)

add_subdirectory(test)
