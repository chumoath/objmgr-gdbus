#include "client_bus.h"
#include "test_runner.h"
#include <gio/gio.h>
#include <string.h>
#include <signal.h>

static ClientContext *global_ctx = NULL;
static gboolean run_tests_mode = FALSE;

typedef struct {
    gchar *src_path;
    gchar *fwd_type;
    gchar *rev_type;
    gchar *ep_path;
} AssocArg;

typedef struct {
    ClientContext *ctx;
    gboolean export_demo;
    GPtrArray *assoc_args;
    GPtrArray *export_args;
} DeferredExport;

static void handle_signal(G_GNUC_UNUSED int sig)
{
    if (global_ctx && global_ctx->loop)
        g_main_loop_quit(global_ctx->loop);
}

static gboolean on_test_timeout(gpointer user_data)
{
    GMainLoop *loop = (GMainLoop *)user_data;
    g_printerr("Test timeout - quitting\n");
    g_main_loop_quit(loop);
    return G_SOURCE_REMOVE;
}

static gboolean on_run_tests(gpointer user_data)
{
    ClientContext *ctx = (ClientContext *)user_data;
    g_print("Starting mapper tests...\n");
    TestRunner *runner = test_runner_new(ctx->connection, ctx->bus_type);
    test_runner_run_all(runner);
    if (runner->tests_failed > 0)
        g_print("Tests FAILED\n");
    test_runner_free(runner);
    g_main_loop_quit(ctx->loop);
    return G_SOURCE_REMOVE;
}

static void print_usage(const char *prog)
{
    g_print("Usage: %s [OPTIONS]\n"
            "Options:\n"
            "  --session              Connect to the session bus (default)\n"
            "  --system               Connect to the system bus\n"
            "  --test                 Run mapper tests and exit\n"
            "  --name NAME            Use NAME as D-Bus service name\n"
            "  --demo                 Export demo objects with associations\n"
            "  --assoc SRC,FWD,REV,EP  Create association:\n"
            "                           SRC  = source object path\n"
            "                           FWD  = forward association type\n"
            "                           REV  = reverse association type\n"
            "                           EP   = endpoint object path\n"
            "  --export PATH,IFACE    Export object at PATH with interface IFACE\n"
            "  --help                 Show this help\n",
            prog);
}

static gboolean parse_assoc_arg(const gchar *arg, AssocArg *out)
{
    gchar **parts = g_strsplit(arg, ",", 4);
    if (!parts || !parts[0] || !parts[1] || !parts[2] || !parts[3])
    {
        g_strfreev(parts);
        return FALSE;
    }
    out->src_path = g_strdup(parts[0]);
    out->fwd_type = g_strdup(parts[1]);
    out->rev_type = g_strdup(parts[2]);
    out->ep_path = g_strdup(parts[3]);
    g_strfreev(parts);
    return TRUE;
}

static void do_export_objects(ClientContext *ctx, gboolean export_demo,
                              GPtrArray *assoc_args, GPtrArray *export_args)
{
    if (export_demo)
    {
        client_export_object(ctx, "/test/objmgr_client/inventory/system",
                             "xyz.openbmc_project.Inventory.Item", NULL);
        client_export_object(ctx, "/test/objmgr_client/inventory/system/cpu0",
                             "xyz.openbmc_project.Inventory.CPU", NULL);
        client_export_object(ctx, "/test/objmgr_client/sensors/temperature/cpu",
                             "xyz.openbmc_project.Sensor.Value", NULL);
        client_export_object(ctx, "/test/objmgr_client/logging/entry1",
                             "xyz.openbmc_project.Logging.Entry", NULL);
        client_export_association_defs(ctx, "/test/objmgr_client/logging/entry1",
                                      "callout", "fault",
                                      "/test/objmgr_client/inventory/system/cpu0");
        g_print("Demo: exported inventory + logging objects with association\n");
    }

    for (guint i = 0; i < export_args->len; i++)
    {
        const gchar *arg = (const gchar *)g_ptr_array_index(export_args, i);
        gchar **parts = g_strsplit(arg, ",", 2);
        if (parts && parts[0] && parts[1])
            client_export_object(ctx, parts[0], parts[1], NULL);
        else
            g_printerr("Invalid --export format: %s (expected PATH,IFACE)\n", arg);
        g_strfreev(parts);
    }

    if (assoc_args->len > 0)
    {
        GPtrArray *src_paths = g_ptr_array_new();
        GPtrArray *fwd_types = g_ptr_array_new();
        GPtrArray *rev_types = g_ptr_array_new();
        GPtrArray *ep_paths = g_ptr_array_new();

        for (guint i = 0; i < assoc_args->len; i++)
        {
            const gchar *arg = (const gchar *)g_ptr_array_index(assoc_args, i);
            AssocArg a;
            if (!parse_assoc_arg(arg, &a))
            {
                g_printerr("Invalid --assoc format: %s (expected SRC,FWD,REV,EP)\n", arg);
                continue;
            }
            g_ptr_array_add(src_paths, a.src_path);
            g_ptr_array_add(fwd_types, a.fwd_type);
            g_ptr_array_add(rev_types, a.rev_type);
            g_ptr_array_add(ep_paths, a.ep_path);
        }

        for (guint i = 0; i < ep_paths->len; i++)
        {
            const gchar *ep = (const gchar *)g_ptr_array_index(ep_paths, i);
            GDBusObject *obj = g_dbus_object_manager_get_object(
                G_DBUS_OBJECT_MANAGER(ctx->obj_manager), ep);
            if (!obj)
                client_export_object(ctx, ep, "xyz.openbmc_project.Inventory.Item", NULL);
            else
                g_object_unref(obj);
        }

        GHashTable *src_groups = g_hash_table_new(g_str_hash, g_str_equal);
        for (guint i = 0; i < src_paths->len; i++)
            g_hash_table_add(src_groups, g_ptr_array_index(src_paths, i));

        GHashTableIter iter;
        gpointer key;
        g_hash_table_iter_init(&iter, src_groups);
        while (g_hash_table_iter_next(&iter, &key, NULL))
        {
            const gchar *src = (const gchar *)key;
            GPtrArray *fwd = g_ptr_array_new();
            GPtrArray *rev = g_ptr_array_new();
            GPtrArray *ep = g_ptr_array_new();

            for (guint j = 0; j < src_paths->len; j++)
            {
                if (strcmp((const gchar *)g_ptr_array_index(src_paths, j), src) == 0)
                {
                    g_ptr_array_add(fwd, g_ptr_array_index(fwd_types, j));
                    g_ptr_array_add(rev, g_ptr_array_index(rev_types, j));
                    g_ptr_array_add(ep, g_ptr_array_index(ep_paths, j));
                }
            }

            if (fwd->len > 0)
            {
                g_ptr_array_add(fwd, NULL);
                g_ptr_array_add(rev, NULL);
                g_ptr_array_add(ep, NULL);
                client_export_association_defs_multi(ctx, src,
                    (const gchar **)fwd->pdata, (const gchar **)rev->pdata,
                    (const gchar **)ep->pdata, fwd->len - 1);
            }
            g_ptr_array_unref(fwd);
            g_ptr_array_unref(rev);
            g_ptr_array_unref(ep);
        }
        g_hash_table_unref(src_groups);
        g_ptr_array_unref(src_paths);
        g_ptr_array_unref(fwd_types);
        g_ptr_array_unref(rev_types);
        g_ptr_array_unref(ep_paths);
    }

    g_ptr_array_unref(assoc_args);
    g_ptr_array_unref(export_args);
}

static gboolean on_export_objects(gpointer user_data)
{
    DeferredExport *d = (DeferredExport *)user_data;
    do_export_objects(d->ctx, d->export_demo, d->assoc_args, d->export_args);
    g_free(d);
    return G_SOURCE_REMOVE;
}

int main(int argc, char **argv)
{
    GBusType bus_type = G_BUS_TYPE_SESSION;
    const gchar *service_name = "test.objmgr_client.Service";
    gboolean export_demo = FALSE;
    GPtrArray *assoc_args = g_ptr_array_new_with_free_func((GDestroyNotify)g_free);
    GPtrArray *export_args = g_ptr_array_new_with_free_func((GDestroyNotify)g_free);

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--session") == 0 || strcmp(argv[i], "-s") == 0)
            bus_type = G_BUS_TYPE_SESSION;
        else if (strcmp(argv[i], "--system") == 0 || strcmp(argv[i], "-y") == 0)
            bus_type = G_BUS_TYPE_SYSTEM;
        else if (strcmp(argv[i], "--test") == 0 || strcmp(argv[i], "-t") == 0)
            run_tests_mode = TRUE;
        else if (strcmp(argv[i], "--name") == 0 && i + 1 < argc)
            service_name = argv[++i];
        else if (strcmp(argv[i], "--demo") == 0 || strcmp(argv[i], "-d") == 0)
            export_demo = TRUE;
        else if (strcmp(argv[i], "--assoc") == 0 && i + 1 < argc)
            g_ptr_array_add(assoc_args, g_strdup(argv[++i]));
        else if (strcmp(argv[i], "--export") == 0 && i + 1 < argc)
            g_ptr_array_add(export_args, g_strdup(argv[++i]));
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            print_usage(argv[0]);
            g_ptr_array_unref(assoc_args);
            g_ptr_array_unref(export_args);
            return 0;
        }
        else
        {
            g_printerr("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            g_ptr_array_unref(assoc_args);
            g_ptr_array_unref(export_args);
            return 1;
        }
    }

    g_print("objmgr_client starting on %s bus as '%s'\n",
            bus_type == G_BUS_TYPE_SYSTEM ? "system" : "session",
            service_name);

    suppress_glib_refcount_warnings();

    ClientContext *ctx = client_context_new(bus_type, service_name);
    global_ctx = ctx;

    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    GError *error = NULL;
    if (!client_bus_acquire(ctx, &error))
    {
        g_printerr("Failed to acquire D-Bus: %s\n", error->message);
        g_clear_error(&error);
        client_context_free(ctx);
        g_ptr_array_unref(assoc_args);
        g_ptr_array_unref(export_args);
        return 1;
    }

    if (export_demo || assoc_args->len > 0 || export_args->len > 0)
    {
        DeferredExport *d = g_new0(DeferredExport, 1);
        d->ctx = ctx;
        d->export_demo = export_demo;
        d->assoc_args = assoc_args;
        d->export_args = export_args;
        ctx->on_ready_cb = G_CALLBACK(on_export_objects);
        ctx->on_ready_data = d;
    }
    else
    {
        g_ptr_array_unref(assoc_args);
        g_ptr_array_unref(export_args);
    }

    if (run_tests_mode)
    {
        g_timeout_add_seconds(2, on_run_tests, ctx);
        g_timeout_add_seconds(30, on_test_timeout, ctx->loop);
    }

    g_main_loop_run(ctx->loop);

    g_print("objmgr_client shutting down\n");
    client_context_free(ctx);
    return 0;
}
