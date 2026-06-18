cmake_minimum_required(VERSION 3.16)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(GIO_UNIX REQUIRED gio-unix-2.0)

set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/../generated)

set(COMMON_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/client_bus.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/test_runner.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/assoc_test.c
    ${GENERATED_DIR}/client-generated.c
)

function(add_test_executable name source)
    add_executable(${name}
        ${source}
        ${COMMON_SOURCES}
    )
    target_include_directories(${name} PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../include
        ${GENERATED_DIR}
        ${GLIB_INCLUDE_DIRS}
        ${GIO_INCLUDE_DIRS}
        ${GIO_UNIX_INCLUDE_DIRS}
    )
    target_compile_options(${name} PRIVATE
        -Wall -Wextra
        ${GLIB_CFLAGS_OTHER}
    )
    target_link_libraries(${name}
        ${GLIB_LIBRARIES}
        ${GIO_LIBRARIES}
        ${GIO_UNIX_LIBRARIES}
    )
    target_link_directories(${name} PRIVATE
        ${GLIB_LIBRARY_DIRS}
        ${GIO_LIBRARY_DIRS}
        ${GIO_UNIX_LIBRARY_DIRS}
    )
endfunction()

add_test_executable(test_client_handler test_client_handler.c)
add_test_executable(test_client_iface_add_remove test_client_iface_add_remove.c)
add_test_executable(test_association test_association.c)

find_program(MAPPER_EXECUTABLE objmgr
    HINTS ${CMAKE_CURRENT_SOURCE_DIR}/../../new_objmgr/build
    NO_DEFAULT_PATH
)
if(NOT MAPPER_EXECUTABLE)
    set(MAPPER_EXECUTABLE "/usr/local/libexec/phosphor-objmgr/objmgr")
endif()

configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/run_integration_test.sh.in
    ${CMAKE_CURRENT_BINARY_DIR}/run_integration_test.sh
    @ONLY
)

enable_testing()
add_test(NAME test_client_handler COMMAND test_client_handler)
add_test(NAME test_client_iface_add_remove COMMAND test_client_iface_add_remove)
add_test(NAME test_association COMMAND test_association)
add_test(NAME integration_test
         COMMAND ${CMAKE_CURRENT_BINARY_DIR}/run_integration_test.sh
         WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
