#include "test_runner.h"
#include "client_bus.h"
#include <string.h>
#include <stdio.h>

#define MAPPER_IFACE "xyz.openbmc_project.ObjectMapper"
#define MAPPER_PATH "/xyz/openbmc_project/object_mapper"

static void test_assert(TestRunner *r, gboolean condition, const gchar *test_name)
{
    r->tests_total++;
    if (condition)
    {
        r->tests_passed++;
        g_print("  PASS: %s\n", test_name);
    }
    else
    {
        r->tests_failed++;
        g_print("  FAIL: %s\n", test_name);
    }
}

static GVariant *call_mapper_method(TestRunner *runner,
                                    const gchar *method_name,
                                    GVariant *parameters,
                                    const GVariantType *reply_type,
                                    GError **error)
{
    return g_dbus_connection_call_sync(
        runner->connection,
        MAPPER_IFACE,
        MAPPER_PATH,
        MAPPER_IFACE,
        method_name,
        parameters,
        reply_type,
        G_DBUS_CALL_FLAGS_NONE,
        5000,
        NULL,
        error);
}

TestRunner *test_runner_new(GDBusConnection *connection, GBusType bus_type)
{
    TestRunner *runner = g_new0(TestRunner, 1);
    runner->connection = connection;
    runner->bus_type = bus_type;
    return runner;
}

void test_runner_free(TestRunner *runner)
{
    if (!runner)
        return;
    g_free(runner);
}

void test_get_object(TestRunner *runner)
{
    g_print("\n=== Test GetObject ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetObject",
        g_variant_new("(sas)", "/xyz/openbmc_project/inventory/system", NULL),
        G_VARIANT_TYPE("(a{sas})"),
        &error);

    if (result)
    {
        test_assert(runner, TRUE, "GetObject returns result for known path");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetObject returns result for known path");
        g_clear_error(&error);
    }

    result = call_mapper_method(
        runner, "GetObject",
        g_variant_new("(sas)", "/nonexistent/path", NULL),
        G_VARIANT_TYPE("(a{sas})"),
        &error);

    test_assert(runner, result == NULL && error != NULL,
                "GetObject fails for nonexistent path");
    g_clear_error(&error);
    if (result)
        g_variant_unref(result);
}

void test_get_object_not_found(TestRunner *runner)
{
    g_print("\n=== Test GetObject Not Found ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetObject",
        g_variant_new("(sas)", "/no/such/path", NULL),
        G_VARIANT_TYPE("(a{sas})"),
        &error);

    test_assert(runner, result == NULL, "GetObject returns NULL for missing path");
    test_assert(runner, error != NULL, "GetObject sets error for missing path");
    g_clear_error(&error);
    if (result)
        g_variant_unref(result);
}

void test_get_sub_tree(TestRunner *runner)
{
    g_print("\n=== Test GetSubTree ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetSubTree",
        g_variant_new("(sias)", "/", 0, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        &error);

    if (result)
    {
        gsize n = g_variant_n_children(g_variant_get_child_value(result, 0));
        test_assert(runner, n > 0, "GetSubTree / returns non-empty result");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetSubTree / returns non-empty result");
        g_clear_error(&error);
    }

    result = call_mapper_method(
        runner, "GetSubTree",
        g_variant_new("(sias)", "/", 1, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        &error);

    if (result)
    {
        test_assert(runner, TRUE, "GetSubTree / depth=1 succeeds");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetSubTree / depth=1 succeeds");
        g_clear_error(&error);
    }
}

void test_get_sub_tree_not_found(TestRunner *runner)
{
    g_print("\n=== Test GetSubTree Not Found ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetSubTree",
        g_variant_new("(sias)", "/nonexistent", 0, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        &error);

    test_assert(runner, result == NULL && error != NULL,
                "GetSubTree fails for nonexistent base path");
    g_clear_error(&error);
    if (result)
        g_variant_unref(result);
}

void test_get_sub_tree_paths(TestRunner *runner)
{
    g_print("\n=== Test GetSubTreePaths ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetSubTreePaths",
        g_variant_new("(sias)", "/", 0, NULL),
        G_VARIANT_TYPE("(as)"),
        &error);

    if (result)
    {
        gsize n = g_variant_n_children(g_variant_get_child_value(result, 0));
        test_assert(runner, n > 0, "GetSubTreePaths / returns paths");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetSubTreePaths / returns paths");
        g_clear_error(&error);
    }

    const gchar *filter_ifaces[] = {"org.freedesktop.DBus.Introspectable", NULL};
    result = call_mapper_method(
        runner, "GetSubTreePaths",
        g_variant_new("(sias)", "/", 0, filter_ifaces),
        G_VARIANT_TYPE("(as)"),
        &error);

    if (result)
    {
        test_assert(runner, TRUE, "GetSubTreePaths with interface filter succeeds");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetSubTreePaths with interface filter succeeds");
        g_clear_error(&error);
    }
}

void test_get_ancestors(TestRunner *runner)
{
    g_print("\n=== Test GetAncestors ===\n");
    GError *error = NULL;

    GVariant *result = call_mapper_method(
        runner, "GetAncestors",
        g_variant_new("(sas)", "/xyz/openbmc_project/object_mapper", NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        &error);

    if (result)
    {
        test_assert(runner, TRUE, "GetAncestors succeeds for valid path");
        g_variant_unref(result);
    }
    else
    {
        test_assert(runner, FALSE, "GetAncestors succeeds for valid path");
        g_clear_error(&error);
    }

    result = call_mapper_method(
        runner, "GetAncestors",
        g_variant_new("(sas)", "/nonexistent/path", NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        &error);

    test_assert(runner, result == NULL && error != NULL,
                "GetAncestors fails for nonexistent path");
    g_clear_error(&error);
    if (result)
        g_variant_unref(result);
}

static gboolean wait_for_mapper_path(GDBusConnection *connection,
                                     const gchar *path,
                                     gint timeout_ms)
{
    gint64 end_time = g_get_monotonic_time() + (gint64)timeout_ms * 1000;
    while (g_get_monotonic_time() < end_time)
    {
        GError *error = NULL;
        GVariant *result = g_dbus_connection_call_sync(
            connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetObject", g_variant_new("(sas)", path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &error);
        if (result)
        {
            g_variant_unref(result);
            return TRUE;
        }
        g_clear_error(&error);
        g_usleep(100000);
    }
    return FALSE;
}

static gboolean wait_for_mapper_path_removed(GDBusConnection *connection,
                                             const gchar *path,
                                             gint timeout_ms)
{
    gint64 end_time = g_get_monotonic_time() + (gint64)timeout_ms * 1000;
    while (g_get_monotonic_time() < end_time)
    {
        GError *error = NULL;
        GVariant *result = g_dbus_connection_call_sync(
            connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetObject", g_variant_new("(sas)", path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &error);
        if (!result)
        {
            g_clear_error(&error);
            return TRUE;
        }
        g_variant_unref(result);
        g_usleep(100000);
    }
    return FALSE;
}

void test_interfaces_added_removed(TestRunner *runner)
{
    g_print("\n=== Test InterfacesAdded / InterfacesRemoved ===\n");

    const gchar *test_service = "test.objmgr_client.IfaceTest";
    const gchar *test_path = "/test/objmgr_client/inventory/system";
    const gchar *test_iface = "xyz.openbmc_project.Inventory.Item";

    ClientContext *client = client_context_new(runner->bus_type, test_service);
    GError *error = NULL;
    client_bus_acquire(client, &error);
    g_usleep(300000);

    test_assert(runner, client->connection != NULL, "Acquire test service name");

    client_export_object(client, test_path, test_iface, NULL);
    g_usleep(500000);

    gboolean found = wait_for_mapper_path(runner->connection, test_path, 5000);
    test_assert(runner, found, "Mapper sees path after InterfacesAdded");

    if (found)
    {
        GVariant *result = call_mapper_method(
            runner, "GetObject",
            g_variant_new("(sas)", test_path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            &error);

        if (result)
        {
            GVariant *inner = g_variant_get_child_value(result, 0);
            gsize n_services = g_variant_n_children(inner);
            test_assert(runner, n_services > 0,
                        "GetObject returns services for added path");
            g_variant_unref(inner);
            g_variant_unref(result);
        }
        else
        {
            test_assert(runner, FALSE,
                        "GetObject returns services for added path");
            g_clear_error(&error);
        }
    }

    client_unexport_object(client, test_path);
    g_usleep(500000);

    gboolean removed = wait_for_mapper_path_removed(runner->connection,
                                                    test_path, 5000);
    test_assert(runner, removed, "Mapper removes path after InterfacesRemoved");

    client_context_free(client);
}

void test_runner_run_all(TestRunner *runner)
{
    g_print("\n========================================\n");
    g_print("  Running Mapper Handler Method Tests\n");
    g_print("========================================\n");

    test_get_object(runner);
    test_get_sub_tree(runner);
    test_get_sub_tree_paths(runner);
    test_get_ancestors(runner);
    test_get_object_not_found(runner);
    test_get_sub_tree_not_found(runner);
    test_interfaces_added_removed(runner);

    g_print("\n========================================\n");
    g_print("  Results: %d/%d passed, %d failed\n",
            runner->tests_passed, runner->tests_total, runner->tests_failed);
    g_print("========================================\n");
}
