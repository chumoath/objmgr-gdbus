#include "test_runner.h"
#include "client_bus.h"
#include <glib.h>
#include <string.h>

#define MAPPER_IFACE "xyz.openbmc_project.ObjectMapper"
#define MAPPER_PATH "/xyz/openbmc_project/object_mapper"
#define WAIT_MS 8000

static GDBusConnection *test_connection = NULL;

static void pump_events(gint duration_ms)
{
    GMainContext *ctx = g_main_context_default();
    gint64 end = g_get_monotonic_time() + (gint64)duration_ms * 1000;
    while (g_get_monotonic_time() < end)
    {
        g_main_context_iteration(ctx, FALSE);
        g_usleep(10000);
    }
}

static gboolean mapper_is_running(void)
{
    if (!test_connection)
        return FALSE;
    GError *error = NULL;
    GVariant *check = g_dbus_connection_call_sync(
        test_connection,
        "org.freedesktop.DBus", "/org/freedesktop/DBus",
        "org.freedesktop.DBus", "NameHasOwner",
        g_variant_new("(s)", MAPPER_IFACE),
        G_VARIANT_TYPE("(b)"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
    if (error || !check)
    {
        g_clear_error(&error);
        return FALSE;
    }
    gboolean has_owner = FALSE;
    g_variant_get(check, "(b)", &has_owner);
    g_variant_unref(check);
    return has_owner;
}

static gboolean wait_for_path(const gchar *path, gint timeout_ms)
{
    gint64 end = g_get_monotonic_time() + (gint64)timeout_ms * 1000;
    while (g_get_monotonic_time() < end)
    {
        pump_events(50);
        GError *error = NULL;
        GVariant *result = g_dbus_connection_call_sync(
            test_connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetObject", g_variant_new("(sas)", path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &error);
        if (result)
        {
            g_variant_unref(result);
            return TRUE;
        }
        g_clear_error(&error);
    }
    return FALSE;
}

static gboolean wait_for_path_gone(const gchar *path, gint timeout_ms)
{
    gint64 end = g_get_monotonic_time() + (gint64)timeout_ms * 1000;
    while (g_get_monotonic_time() < end)
    {
        pump_events(50);
        GError *error = NULL;
        GVariant *result = g_dbus_connection_call_sync(
            test_connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetObject", g_variant_new("(sas)", path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &error);
        if (!result)
        {
            g_clear_error(&error);
            return TRUE;
        }
        g_variant_unref(result);
    }
    return FALSE;
}

static void test_iface_add_basic(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    const gchar *svc = "test.iface_add.Basic";
    const gchar *path = "/test/iface_add/inventory/board";
    const gchar *iface = "xyz.openbmc_project.Inventory.Item";

    ClientContext *client = client_context_new(G_BUS_TYPE_SESSION, svc);
    client_bus_acquire(client, NULL);
    pump_events(500);

    client_export_object(client, path, iface, NULL);
    pump_events(3000);

    gboolean found = wait_for_path(path, WAIT_MS);
    g_assert_true(found);

    if (found)
    {
        GError *error = NULL;
        GVariant *result = g_dbus_connection_call_sync(
            test_connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetObject", g_variant_new("(sas)", path, NULL),
            G_VARIANT_TYPE("(a{sas})"),
            G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
        g_assert_no_error(error);
        g_assert_nonnull(result);
        if (result)
            g_variant_unref(result);
        g_clear_error(&error);
    }

    client_context_free(client);
}

static void test_iface_add_multiple(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    const gchar *svc = "test.iface_add.Multi";
    const gchar *paths[] = {
        "/test/iface_add_multi/sensor/temp1",
        "/test/iface_add_multi/sensor/temp2",
        "/test/iface_add_multi/sensor/volt1",
        NULL
    };
    const gchar *ifaces[] = {
        "xyz.openbmc_project.Sensor.Value",
        "xyz.openbmc_project.Sensor.Threshold",
        "xyz.openbmc_project.Sensor.Value",
        NULL
    };

    ClientContext *client = client_context_new(G_BUS_TYPE_SESSION, svc);
    client_bus_acquire(client, NULL);
    pump_events(500);

    for (int i = 0; paths[i]; i++)
    {
        client_export_object(client, paths[i], ifaces[i], NULL);
    }
    pump_events(3000);

    for (int i = 0; paths[i]; i++)
    {
        gboolean found = wait_for_path(paths[i], WAIT_MS);
        g_assert_true(found);
    }

    client_context_free(client);
}

static void test_iface_remove_basic(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    const gchar *svc = "test.iface_remove.Basic";
    const gchar *path = "/test/iface_remove/inventory/fan";
    const gchar *iface = "xyz.openbmc_project.Inventory.Item";

    ClientContext *client = client_context_new(G_BUS_TYPE_SESSION, svc);
    client_bus_acquire(client, NULL);
    pump_events(500);

    client_export_object(client, path, iface, NULL);
    pump_events(3000);

    gboolean found = wait_for_path(path, WAIT_MS);
    g_assert_true(found);

    client_unexport_object(client, path);
    pump_events(3000);

    gboolean removed = wait_for_path_gone(path, WAIT_MS);
    g_assert_true(removed);

    client_context_free(client);
}

static void test_iface_add_then_get_subtree(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    const gchar *svc = "test.iface_add.SubTree";
    const gchar *base = "/test/iface_add_subtree";
    const gchar *path1 = "/test/iface_add_subtree/sensor/cpu_temp";
    const gchar *path2 = "/test/iface_add_subtree/sensor/fan_speed";
    const gchar *iface = "xyz.openbmc_project.Sensor.Value";

    ClientContext *client = client_context_new(G_BUS_TYPE_SESSION, svc);
    client_bus_acquire(client, NULL);
    pump_events(500);

    client_export_object(client, path1, iface, NULL);
    client_export_object(client, path2, iface, NULL);
    pump_events(3000);

    gboolean found1 = wait_for_path(path1, WAIT_MS);
    gboolean found2 = wait_for_path(path2, WAIT_MS);
    g_assert_true(found1);
    g_assert_true(found2);

    if (found1 && found2)
    {
        GError *error = NULL;
        GVariantBuilder builder;
        g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));
        g_variant_builder_add(&builder, "s", iface);

        GVariant *result = g_dbus_connection_call_sync(
            test_connection, MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
            "GetSubTreePaths",
            g_variant_new("(si@as)", base, 0, g_variant_builder_end(&builder)),
            G_VARIANT_TYPE("(as)"),
            G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);
        g_assert_no_error(error);
        g_assert_nonnull(result);
        if (result)
        {
            GVariant *inner = g_variant_get_child_value(result, 0);
            gsize n = g_variant_n_children(inner);
            g_assert_cmpuint(n, >=, 2);
            g_variant_unref(inner);
            g_variant_unref(result);
        }
        g_clear_error(&error);
    }

    client_context_free(client);
}

static void test_iface_add_remove_add(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    const gchar *svc = "test.iface_add_remove.Cycle";
    const gchar *path = "/test/iface_cycle/device";
    const gchar *iface = "xyz.openbmc_project.Inventory.Item";

    ClientContext *client = client_context_new(G_BUS_TYPE_SESSION, svc);
    client_bus_acquire(client, NULL);
    pump_events(500);

    client_export_object(client, path, iface, NULL);
    pump_events(3000);

    gboolean found1 = wait_for_path(path, WAIT_MS);
    g_assert_true(found1);

    client_unexport_object(client, path);
    pump_events(3000);

    gboolean removed = wait_for_path_gone(path, WAIT_MS);
    g_assert_true(removed);

    client_export_object(client, path, iface, NULL);
    pump_events(3000);

    gboolean found2 = wait_for_path(path, WAIT_MS);
    g_assert_true(found2);

    client_context_free(client);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);

    GError *error = NULL;
    test_connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (error)
    {
        g_printerr("Cannot connect to session bus: %s\n", error->message);
        g_clear_error(&error);
    }

    g_test_add_func("/client/iface_add/basic", test_iface_add_basic);
    g_test_add_func("/client/iface_add/multiple", test_iface_add_multiple);
    g_test_add_func("/client/iface_remove/basic", test_iface_remove_basic);
    g_test_add_func("/client/iface_add/get_subtree_after_add", test_iface_add_then_get_subtree);
    g_test_add_func("/client/iface_add_remove/cycle", test_iface_add_remove_add);

    gint ret = g_test_run();

    if (test_connection)
        g_object_unref(test_connection);
    return ret;
}
