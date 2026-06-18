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

add_executable(objmgr_client
    src/main.c
    src/client_bus.c
    src/test_runner.c
)

target_include_directories(objmgr_client PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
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
