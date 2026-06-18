cmake_minimum_required(VERSION 3.16)
project(objmgr C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(GIO_UNIX REQUIRED gio-unix-2.0)

include(GNUInstallDirs)

set(XML_FILE ${CMAKE_CURRENT_SOURCE_DIR}/data/xyz.openbmc_project.ObjectMapper.xml)
set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
file(MAKE_DIRECTORY ${GENERATED_DIR})

add_custom_command(
    OUTPUT ${GENERATED_DIR}/mapper-generated.c
           ${GENERATED_DIR}/mapper-generated.h
    COMMAND gdbus-codegen
        --interface-prefix=xyz.openbmc_project.
        --generate-c-code=${GENERATED_DIR}/mapper-generated
        --c-namespace=Mapper
        ${XML_FILE}
    DEPENDS ${XML_FILE}
    COMMENT "Generating D-Bus glue code from XML introspection"
)

add_custom_target(generated_code DEPENDS
    ${GENERATED_DIR}/mapper-generated.c
    ${GENERATED_DIR}/mapper-generated.h
)

set(OBJMGR_SOURCES
    src/main.c
    src/types.c
    src/handler.c
    src/processing.c
    src/associations.c
    src/path_util.c
    src/mapper_bus.c
    ${GENERATED_DIR}/mapper-generated.c
)

add_executable(objmgr ${OBJMGR_SOURCES})
add_dependencies(objmgr generated_code)

target_include_directories(objmgr PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GENERATED_DIR}
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GIO_UNIX_INCLUDE_DIRS}
)

target_compile_options(objmgr PRIVATE
    -Wall -Wextra -Wpedantic
    ${GLIB_CFLAGS_OTHER}
)

target_link_libraries(objmgr
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GIO_UNIX_LIBRARIES}
)

target_link_directories(objmgr PRIVATE
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GIO_UNIX_LIBRARY_DIRS}
)

install(TARGETS objmgr DESTINATION ${CMAKE_INSTALL_LIBEXECDIR}/phosphor-objmgr)

install(FILES data/dbus/xyz.openbmc_project.ObjectMapper.conf
        DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/dbus-1/system.d)

install(FILES data/dbus/xyz.openbmc_project.ObjectMapper.service
        DESTINATION ${CMAKE_INSTALL_DATADIR}/dbus-1/system-services)

add_subdirectory(test)
