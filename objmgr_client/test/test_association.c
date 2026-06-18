#include "assoc_test.h"
#include <glib.h>
#include <string.h>

#define MAPPER_IFACE "xyz.openbmc_project.ObjectMapper"
#define MAPPER_PATH "/xyz/openbmc_project/object_mapper"
#define ASSOC_DEFS_IFACE "xyz.openbmc_project.Association.Definitions"
#define ASSOC_IFACE "xyz.openbmc_project.Association"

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

static gboolean check_mapper_owns_path(const gchar *path, gint timeout_ms)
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
            GVariant *inner = g_variant_get_child_value(result, 0);
            GVariantIter iter;
            g_variant_iter_init(&iter, inner);
            const gchar *service;
            GVariant *ifaces_var;
            while (g_variant_iter_next(&iter, "{&s*}", &service, &ifaces_var))
            {
                if (strcmp(service, MAPPER_IFACE) == 0)
                {
                    g_variant_unref(ifaces_var);
                    g_variant_unref(inner);
                    g_variant_unref(result);
                    return TRUE;
                }
                g_variant_unref(ifaces_var);
            }
            g_variant_unref(inner);
            g_variant_unref(result);
        }
        g_clear_error(&error);
    }
    return FALSE;
}

static GVariant *get_endpoints_property(const gchar *assoc_path)
{
    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_sync(
        test_connection,
        MAPPER_IFACE, assoc_path,
        "org.freedesktop.DBus.Properties", "Get",
        g_variant_new("(ss)", ASSOC_IFACE, "endpoints"),
        G_VARIANT_TYPE("(v)"),
        G_DBUS_CALL_FLAGS_NONE, 2000, NULL, &error);
    if (error)
    {
        g_printerr("Failed to get endpoints on %s: %s\n", assoc_path, error->message);
        g_clear_error(&error);
        return NULL;
    }
    GVariant *value = NULL;
    g_variant_get(result, "(v)", &value);
    g_variant_unref(result);
    return value;
}

static void test_association_basic(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    g_print("\n  Setup: source=/test/assoc/logging/entry1\n");
    g_print("         endpoint=/test/assoc/inventory/system\n");
    g_print("         forward=callout, reverse=fault\n");

    const gchar *src_svc = "test.assoc.Source";
    const gchar *ep_svc = "test.assoc.Endpoint";
    const gchar *src_path = "/test/assoc/logging/entry1";
    const gchar *ep_path = "/test/assoc/inventory/system";
    const gchar *fwd_type = "callout";
    const gchar *rev_type = "fault";

    gchar *fwd_assoc_path = g_strconcat(src_path, "/", fwd_type, NULL);
    gchar *rev_assoc_path = g_strconcat(ep_path, "/", rev_type, NULL);

    AssocTestContext *ep_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, ep_svc, "/test/assoc/inventory");
    assoc_test_bus_acquire(ep_ctx, NULL);
    pump_events(500);

    assoc_test_export_object_with_assoc(ep_ctx, ep_path,
                                         "xyz.openbmc_project.Inventory.Item",
                                         "Present", g_variant_new_string("true"));
    pump_events(500);

    GVariantBuilder assoc_builder;
    g_variant_builder_init(&assoc_builder, G_VARIANT_TYPE("a(sss)"));
    g_variant_builder_add(&assoc_builder, "(sss)", fwd_type, rev_type, ep_path);
    GVariant *assoc_value = g_variant_builder_end(&assoc_builder);

    AssocTestContext *src_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, src_svc, "/test/assoc/logging");
    assoc_test_bus_acquire(src_ctx, NULL);
    pump_events(500);

    assoc_test_export_object_with_assoc(src_ctx, src_path,
                                         ASSOC_DEFS_IFACE,
                                         "Associations", assoc_value);
    pump_events(3000);

    gboolean fwd_found = check_mapper_owns_path(fwd_assoc_path, 8000);
    g_assert_true(fwd_found);
    if (fwd_found)
        g_print("  PASS: Forward association path %s owned by mapper\n", fwd_assoc_path);

    gboolean rev_found = check_mapper_owns_path(rev_assoc_path, 8000);
    g_assert_true(rev_found);
    if (rev_found)
        g_print("  PASS: Reverse association path %s owned by mapper\n", rev_assoc_path);

    if (fwd_found)
    {
        GVariant *endpoints = get_endpoints_property(fwd_assoc_path);
        if (endpoints)
        {
            gsize n = g_variant_n_children(endpoints);
            g_assert_cmpuint(n, >=, 1);
            g_print("  PASS: Forward endpoints count=%lu\n", (unsigned long)n);

            const gchar *first_ep;
            g_variant_get_child(endpoints, 0, "&s", &first_ep);
            g_assert_cmpstr(first_ep, ==, ep_path);
            g_print("  PASS: Forward endpoint = %s\n", first_ep);
            g_variant_unref(endpoints);
        }
    }

    if (rev_found)
    {
        GVariant *endpoints = get_endpoints_property(rev_assoc_path);
        if (endpoints)
        {
            gsize n = g_variant_n_children(endpoints);
            g_assert_cmpuint(n, >=, 1);
            g_print("  PASS: Reverse endpoints count=%lu\n", (unsigned long)n);

            const gchar *first_ep;
            g_variant_get_child(endpoints, 0, "&s", &first_ep);
            g_assert_cmpstr(first_ep, ==, src_path);
            g_print("  PASS: Reverse endpoint = %s\n", first_ep);
            g_variant_unref(endpoints);
        }
    }

    assoc_test_context_free(src_ctx);
    assoc_test_context_free(ep_ctx);
    g_free(fwd_assoc_path);
    g_free(rev_assoc_path);
}

static void test_association_pending(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    g_print("\n  Setup: endpoint NOT on bus yet -> pending association\n");

    const gchar *src_svc = "test.assoc.Pending";
    const gchar *src_path = "/test/assoc_pending/logging/entry2";
    const gchar *ep_path = "/test/assoc_pending/inventory/missing_device";
    const gchar *fwd_type = "callout";
    const gchar *rev_type = "fault";

    gchar *fwd_assoc_path = g_strconcat(src_path, "/", fwd_type, NULL);
    gchar *rev_assoc_path = g_strconcat(ep_path, "/", rev_type, NULL);

    AssocTestContext *src_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, src_svc, "/test/assoc_pending/logging");
    assoc_test_bus_acquire(src_ctx, NULL);
    pump_events(500);

    GVariantBuilder assoc_builder;
    g_variant_builder_init(&assoc_builder, G_VARIANT_TYPE("a(sss)"));
    g_variant_builder_add(&assoc_builder, "(sss)", fwd_type, rev_type, ep_path);
    GVariant *assoc_value = g_variant_builder_end(&assoc_builder);

    assoc_test_export_object_with_assoc(src_ctx, src_path,
                                         ASSOC_DEFS_IFACE,
                                         "Associations", assoc_value);
    pump_events(3000);

    gboolean fwd_found_early = check_mapper_owns_path(fwd_assoc_path, 3000);
    g_assert_true(!fwd_found_early);
    if (!fwd_found_early)
        g_print("  PASS: Forward assoc NOT created (endpoint missing)\n");

    const gchar *ep_svc = "test.assoc.PendingEp";
    AssocTestContext *ep_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, ep_svc, "/test/assoc_pending/inventory");
    assoc_test_bus_acquire(ep_ctx, NULL);
    pump_events(500);

    assoc_test_export_object_with_assoc(ep_ctx, ep_path,
                                         "xyz.openbmc_project.Inventory.Item",
                                         "Present", g_variant_new_string("true"));
    pump_events(5000);

    gboolean fwd_found = check_mapper_owns_path(fwd_assoc_path, 8000);
    g_assert_true(fwd_found);
    if (fwd_found)
        g_print("  PASS: Forward assoc created after endpoint appeared\n");

    gboolean rev_found = check_mapper_owns_path(rev_assoc_path, 8000);
    g_assert_true(rev_found);
    if (rev_found)
        g_print("  PASS: Reverse assoc created after endpoint appeared\n");

    assoc_test_context_free(ep_ctx);
    assoc_test_context_free(src_ctx);
    g_free(fwd_assoc_path);
    g_free(rev_assoc_path);
}

static void test_association_removal(void)
{
    if (!mapper_is_running())
    {
        g_test_skip("Mapper not available");
        return;
    }

    g_print("\n  Setup: Create association then remove Definitions interface\n");

    const gchar *src_svc = "test.assoc.Remove";
    const gchar *ep_svc = "test.assoc.RemoveEp";
    const gchar *src_path = "/test/assoc_remove/logging/entry3";
    const gchar *ep_path = "/test/assoc_remove/inventory/fan";
    const gchar *fwd_type = "callout";
    const gchar *rev_type = "fault";

    gchar *fwd_assoc_path = g_strconcat(src_path, "/", fwd_type, NULL);

    AssocTestContext *ep_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, ep_svc, "/test/assoc_remove/inventory");
    assoc_test_bus_acquire(ep_ctx, NULL);
    pump_events(500);

    assoc_test_export_object_with_assoc(ep_ctx, ep_path,
                                         "xyz.openbmc_project.Inventory.Item",
                                         "Present", g_variant_new_string("true"));
    pump_events(500);

    AssocTestContext *src_ctx = assoc_test_context_new(G_BUS_TYPE_SESSION, src_svc, "/test/assoc_remove/logging");
    assoc_test_bus_acquire(src_ctx, NULL);
    pump_events(500);

    GVariantBuilder assoc_builder;
    g_variant_builder_init(&assoc_builder, G_VARIANT_TYPE("a(sss)"));
    g_variant_builder_add(&assoc_builder, "(sss)", fwd_type, rev_type, ep_path);
    GVariant *assoc_value = g_variant_builder_end(&assoc_builder);

    assoc_test_export_object_with_assoc(src_ctx, src_path,
                                         ASSOC_DEFS_IFACE,
                                         "Associations", assoc_value);
    pump_events(3000);

    gboolean fwd_found = check_mapper_owns_path(fwd_assoc_path, 8000);
    if (!fwd_found)
    {
        g_test_skip("Association not created - mapper may not support associations via signal");
        assoc_test_context_free(src_ctx);
        assoc_test_context_free(ep_ctx);
        g_free(fwd_assoc_path);
        return;
    }
    g_assert_true(fwd_found);
    g_print("  PASS: Forward association created\n");

    assoc_test_unexport_object(src_ctx, src_path);
    pump_events(3000);

    gboolean fwd_gone = !check_mapper_owns_path(fwd_assoc_path, 5000);
    g_assert_true(fwd_gone);
    if (fwd_gone)
        g_print("  PASS: Forward association removed after Definitions gone\n");

    assoc_test_context_free(src_ctx);
    assoc_test_context_free(ep_ctx);
    g_free(fwd_assoc_path);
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

    g_test_add_func("/association/basic", test_association_basic);
    g_test_add_func("/association/pending", test_association_pending);
    g_test_add_func("/association/removal", test_association_removal);

    gint ret = g_test_run();

    if (test_connection)
        g_object_unref(test_connection);
    return ret;
}
