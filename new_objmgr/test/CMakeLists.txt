cmake_minimum_required(VERSION 3.16)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB REQUIRED glib-2.0)
pkg_check_modules(GIO REQUIRED gio-2.0)
pkg_check_modules(GIO_UNIX REQUIRED gio-unix-2.0)

set(GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/../generated)
set(COMMON_SOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/types.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/handler.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/processing.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/associations.c
    ${CMAKE_CURRENT_SOURCE_DIR}/../src/path_util.c
)

add_executable(test_handler
    test_handler.c
    ${COMMON_SOURCES}
)

target_include_directories(test_handler PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${GENERATED_DIR}
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GIO_UNIX_INCLUDE_DIRS}
)

target_compile_options(test_handler PRIVATE
    -Wall -Wextra
    ${GLIB_CFLAGS_OTHER}
)

target_link_libraries(test_handler
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GIO_UNIX_LIBRARIES}
)

target_link_directories(test_handler PRIVATE
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GIO_UNIX_LIBRARY_DIRS}
)

add_executable(test_processing
    test_processing.c
    ${COMMON_SOURCES}
)

target_include_directories(test_processing PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${GENERATED_DIR}
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GIO_UNIX_INCLUDE_DIRS}
)

target_compile_options(test_processing PRIVATE
    -Wall -Wextra
    ${GLIB_CFLAGS_OTHER}
)

target_link_libraries(test_processing
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GIO_UNIX_LIBRARIES}
)

target_link_directories(test_processing PRIVATE
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GIO_UNIX_LIBRARY_DIRS}
)

add_executable(test_associations
    test_associations.c
    ${COMMON_SOURCES}
)

target_include_directories(test_associations PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${GENERATED_DIR}
    ${GLIB_INCLUDE_DIRS}
    ${GIO_INCLUDE_DIRS}
    ${GIO_UNIX_INCLUDE_DIRS}
)

target_compile_options(test_associations PRIVATE
    -Wall -Wextra
    ${GLIB_CFLAGS_OTHER}
)

target_link_libraries(test_associations
    ${GLIB_LIBRARIES}
    ${GIO_LIBRARIES}
    ${GIO_UNIX_LIBRARIES}
)

target_link_directories(test_associations PRIVATE
    ${GLIB_LIBRARY_DIRS}
    ${GIO_LIBRARY_DIRS}
    ${GIO_UNIX_LIBRARY_DIRS}
)

enable_testing()
add_test(NAME test_handler COMMAND test_handler)
add_test(NAME test_processing COMMAND test_processing)
add_test(NAME test_associations COMMAND test_associations)
