#include "test_runner.h"
#include "client_bus.h"
#include <glib.h>
#include <string.h>

#define MAPPER_IFACE "xyz.openbmc_project.ObjectMapper"
#define MAPPER_PATH "/xyz/openbmc_project/object_mapper"

static GDBusConnection *test_connection = NULL;

static void setup_test_connection(void)
{
    GError *error = NULL;
    test_connection = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, &error);
    if (error)
    {
        g_printerr("Failed to connect to session bus: %s\n", error->message);
        g_clear_error(&error);
    }
}

static void teardown_test_connection(void)
{
    if (test_connection)
    {
        g_object_unref(test_connection);
        test_connection = NULL;
    }
}

static void test_mapper_service_exists(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        "org.freedesktop.DBus",
        "/org/freedesktop/DBus",
        "org.freedesktop.DBus",
        "NameHasOwner",
        g_variant_new("(s)", MAPPER_IFACE),
        G_VARIANT_TYPE("(b)"),
        G_DBUS_CALL_FLAGS_NONE,
        -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper service not running");
        g_clear_error(&error);
        return;
    }

    gboolean has_owner = FALSE;
    g_variant_get(result, "(b)", &has_owner);
    g_variant_unref(result);

    if (!has_owner)
    {
        g_test_skip("Mapper service not running on session bus");
        return;
    }

    g_assert_true(has_owner);
}

static void test_mapper_get_object_root(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetObject",
        g_variant_new("(sas)", "/", NULL),
        G_VARIANT_TYPE("(a{sas})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    g_variant_unref(result);
}

static void test_mapper_get_sub_tree(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetSubTree",
        g_variant_new("(sias)", "/", 0, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    GVariant *inner = g_variant_get_child_value(result, 0);
    gsize n = g_variant_n_children(inner);
    g_assert_cmpuint(n, >, 0);
    g_variant_unref(inner);
    g_variant_unref(result);
}

static void test_mapper_get_sub_tree_paths(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetSubTreePaths",
        g_variant_new("(sias)", "/", 0, NULL),
        G_VARIANT_TYPE("(as)"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    GVariant *inner = g_variant_get_child_value(result, 0);
    gsize n = g_variant_n_children(inner);
    g_assert_cmpuint(n, >, 0);
    g_variant_unref(inner);
    g_variant_unref(result);
}

static void test_mapper_get_ancestors(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetAncestors",
        g_variant_new("(sas)", MAPPER_PATH, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    g_variant_unref(result);
}

static void test_mapper_get_object_not_found(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetObject",
        g_variant_new("(sas)", "/no/such/path/ever", NULL),
        G_VARIANT_TYPE("(a{sas})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    g_assert_null(result);
    g_assert_nonnull(error);
    g_clear_error(&error);
}

static void test_mapper_get_sub_tree_with_depth(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetSubTree",
        g_variant_new("(sias)", "/", 1, NULL),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    g_variant_unref(result);
}

static void test_mapper_get_sub_tree_with_filter(void)
{
    if (!test_connection)
    {
        g_test_skip("No D-Bus connection");
        return;
    }

    GError *error = NULL;
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));
    g_variant_builder_add(&builder, "s", "org.freedesktop.DBus.Introspectable");

    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, MAPPER_PATH, MAPPER_IFACE,
        "GetSubTree",
        g_variant_new("(si@as)", "/", 0, g_variant_builder_end(&builder)),
        G_VARIANT_TYPE("(a{sa{sas}})"),
        G_DBUS_CALL_FLAGS_NONE, -1, NULL, &error);

    if (error)
    {
        g_test_skip("Mapper not available");
        g_clear_error(&error);
        return;
    }

    g_assert_nonnull(result);
    g_variant_unref(result);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);

    setup_test_connection();

    g_test_add_func("/client/handler/mapper_exists", test_mapper_service_exists);
    g_test_add_func("/client/handler/get_object_root", test_mapper_get_object_root);
    g_test_add_func("/client/handler/get_sub_tree", test_mapper_get_sub_tree);
    g_test_add_func("/client/handler/get_sub_tree_paths", test_mapper_get_sub_tree_paths);
    g_test_add_func("/client/handler/get_ancestors", test_mapper_get_ancestors);
    g_test_add_func("/client/handler/get_object_not_found", test_mapper_get_object_not_found);
    g_test_add_func("/client/handler/get_sub_tree_depth", test_mapper_get_sub_tree_with_depth);
    g_test_add_func("/client/handler/get_sub_tree_filter", test_mapper_get_sub_tree_with_filter);

    gint ret = g_test_run();

    teardown_test_connection();
    return ret;
}
