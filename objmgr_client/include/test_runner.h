#ifndef OBJMGR_TEST_RUNNER_H
#define OBJMGR_TEST_RUNNER_H

#include <gio/gio.h>

typedef struct {
    GDBusConnection *connection;
    GBusType bus_type;
    gint tests_passed;
    gint tests_failed;
    gint tests_total;
} TestRunner;

TestRunner *test_runner_new(GDBusConnection *connection, GBusType bus_type);
void test_runner_free(TestRunner *runner);

void test_runner_run_all(TestRunner *runner);

void test_get_object(TestRunner *runner);
void test_get_sub_tree(TestRunner *runner);
void test_get_sub_tree_paths(TestRunner *runner);
void test_get_ancestors(TestRunner *runner);
void test_get_object_not_found(TestRunner *runner);
void test_get_sub_tree_not_found(TestRunner *runner);
void test_interfaces_added_removed(TestRunner *runner);

#endif
