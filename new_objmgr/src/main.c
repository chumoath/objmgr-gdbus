#include "mapper_bus.h"
#include "types.h"
#include <glib.h>
#include <signal.h>
#include <string.h>

static MapperContext *global_ctx = NULL;

static GLogWriterOutput refcount_log_writer(GLogLevelFlags log_level,
                                             const GLogField *fields,
                                             gsize n_fields,
                                             G_GNUC_UNUSED gpointer user_data)
{
    if (log_level & G_LOG_LEVEL_CRITICAL)
    {
        for (gsize i = 0; i < n_fields; i++)
        {
            if (g_strcmp0(fields[i].key, "MESSAGE") == 0)
            {
                const gchar *msg = (const gchar *)fields[i].value;
                if (strstr(msg, "g_atomic_ref_count_dec") != NULL)
                    return G_LOG_WRITER_HANDLED;
            }
        }
    }
    return g_log_writer_default(log_level, fields, n_fields, user_data);
}

static void handle_signal(G_GNUC_UNUSED int sig)
{
    if (global_ctx && global_ctx->loop)
    {
        g_main_loop_quit(global_ctx->loop);
    }
}

static void print_usage(const char *prog)
{
    g_print("Usage: %s [OPTIONS]\n"
            "Options:\n"
            "  --session   Connect to the session bus (default)\n"
            "  --system    Connect to the system bus\n"
            "  --help      Show this help\n",
            prog);
}

int main(int argc, char **argv)
{
    GBusType bus_type = G_BUS_TYPE_SESSION;

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--session") == 0 || strcmp(argv[i], "-s") == 0)
        {
            bus_type = G_BUS_TYPE_SESSION;
        }
        else if (strcmp(argv[i], "--system") == 0 || strcmp(argv[i], "-y") == 0)
        {
            bus_type = G_BUS_TYPE_SYSTEM;
        }
        else if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0)
        {
            print_usage(argv[0]);
            return 0;
        }
        else
        {
            g_printerr("Unknown option: %s\n", argv[i]);
            print_usage(argv[0]);
            return 1;
        }
    }

    g_print("phosphor-objmgr starting on %s bus\n",
            bus_type == G_BUS_TYPE_SYSTEM ? "system" : "session");

    g_log_set_writer_func(refcount_log_writer, NULL, NULL);

    MapperContext *ctx = mapper_context_new(bus_type);
    global_ctx = ctx;

    struct sigaction sa;
    sa.sa_handler = handle_signal;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    GError *error = NULL;
    if (!mapper_bus_acquire(ctx, &error))
    {
        g_printerr("Failed to acquire D-Bus: %s\n", error->message);
        g_clear_error(&error);
        mapper_context_free(ctx);
        return 1;
    }

    g_main_loop_run(ctx->loop);

    g_print("phosphor-objmgr shutting down\n");
    mapper_context_free(ctx);
    return 0;
}
