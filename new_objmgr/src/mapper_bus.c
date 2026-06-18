#include "mapper_bus.h"
#include "handler.h"
#include "processing.h"
#include "associations.h"
#include "types.h"
#include <gio/gio.h>
#include <string.h>

static void return_result_tuple1(GDBusMethodInvocation *invocation,
                                 GVariant *result)
{
    GVariant *tuple = g_variant_new_tuple(&result, 1);
    g_dbus_method_invocation_return_value(invocation, tuple);
}

static void on_method_call(G_GNUC_UNUSED GDBusConnection *connection,
                           G_GNUC_UNUSED const gchar *sender,
                           G_GNUC_UNUSED const gchar *object_path,
                           G_GNUC_UNUSED const gchar *iface_name,
                           const gchar *method_name, GVariant *parameters,
                           GDBusMethodInvocation *invocation,
                           gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;
    GError *error = NULL;

    if (strcmp(method_name, "GetObject") == 0)
    {
        const gchar *path;
        gchar **interfaces;
        g_variant_get(parameters, "(&s^as)", &path, &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_object(ctx->iface_map, path, interfaces,
                                             interfaces_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetSubTree") == 0)
    {
        const gchar *path;
        gint32 depth;
        gchar **interfaces;
        g_variant_get(parameters, "(&si^as)", &path, &depth, &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_sub_tree(ctx->iface_map, path, depth,
                                               interfaces, interfaces_len,
                                               &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetSubTreePaths") == 0)
    {
        const gchar *path;
        gint32 depth;
        gchar **interfaces;
        g_variant_get(parameters, "(&si^as)", &path, &depth, &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_sub_tree_paths(
            ctx->iface_map, path, depth, interfaces, interfaces_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetAncestors") == 0)
    {
        const gchar *path;
        gchar **interfaces;
        g_variant_get(parameters, "(&s^as)", &path, &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_ancestors(ctx->iface_map, path,
                                                interfaces, interfaces_len,
                                                &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetAssociatedSubTree") == 0)
    {
        const gchar *assoc_path;
        const gchar *path;
        gint32 depth;
        gchar **interfaces;
        g_variant_get(parameters, "(&o&oi^as)", &assoc_path, &path, &depth,
                      &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_associated_sub_tree(
            ctx->iface_map, ctx->assoc_maps, assoc_path, path, depth,
            interfaces, interfaces_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetAssociatedSubTreePaths") == 0)
    {
        const gchar *assoc_path;
        const gchar *path;
        gint32 depth;
        gchar **interfaces;
        g_variant_get(parameters, "(&o&oi^as)", &assoc_path, &path, &depth,
                      &interfaces);
        gsize interfaces_len = interfaces ? g_strv_length(interfaces) : 0;

        GVariant *result = handle_get_associated_sub_tree_paths(
            ctx->iface_map, ctx->assoc_maps, assoc_path, path, depth,
            interfaces, interfaces_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(interfaces);
    }
    else if (strcmp(method_name, "GetAssociatedSubTreeById") == 0)
    {
        const gchar *id;
        const gchar *object_path;
        gchar **subtree_interfaces;
        const gchar *association;
        gchar **endpoint_interfaces;
        g_variant_get(parameters, "(&s&s^as&s^as)", &id, &object_path,
                      &subtree_interfaces, &association,
                      &endpoint_interfaces);
        gsize subtree_len = subtree_interfaces ? g_strv_length(subtree_interfaces) : 0;
        gsize endpoint_len = endpoint_interfaces ? g_strv_length(endpoint_interfaces) : 0;

        GVariant *result = handle_get_associated_sub_tree_by_id(
            ctx->iface_map, ctx->assoc_maps, id, object_path,
            subtree_interfaces, subtree_len, association,
            endpoint_interfaces, endpoint_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(subtree_interfaces);
        g_free(endpoint_interfaces);
    }
    else if (strcmp(method_name, "GetAssociatedSubTreePathsById") == 0)
    {
        const gchar *id;
        const gchar *object_path;
        gchar **subtree_interfaces;
        const gchar *association;
        gchar **endpoint_interfaces;
        g_variant_get(parameters, "(&s&s^as&s^as)", &id, &object_path,
                      &subtree_interfaces, &association,
                      &endpoint_interfaces);
        gsize subtree_len = subtree_interfaces ? g_strv_length(subtree_interfaces) : 0;
        gsize endpoint_len = endpoint_interfaces ? g_strv_length(endpoint_interfaces) : 0;

        GVariant *result = handle_get_associated_sub_tree_paths_by_id(
            ctx->iface_map, ctx->assoc_maps, id, object_path,
            subtree_interfaces, subtree_len, association,
            endpoint_interfaces, endpoint_len, &error);
        if (result)
        {
            return_result_tuple1(invocation, result);
            g_variant_unref(result);
        }
        else
        {
            g_dbus_method_invocation_return_gerror(invocation, error);
            g_clear_error(&error);
        }
        g_free(subtree_interfaces);
        g_free(endpoint_interfaces);
    }
    else
    {
        g_dbus_method_invocation_return_error(invocation, G_DBUS_ERROR,
                                              G_DBUS_ERROR_UNKNOWN_METHOD,
                                              "Unknown method: %s",
                                              method_name);
    }
}

static const GDBusInterfaceVTable interface_vtable = {
    on_method_call,
    NULL,
    NULL,
    {0}
};

static GDBusInterfaceInfo *introspection_data = NULL;

static void load_introspection_data(void)
{
    const gchar introspection_xml[] =
        "<node>"
        "  <interface name='xyz.openbmc_project.ObjectMapper'>"
        "    <method name='GetObject'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='a{sas}' direction='out'/>"
        "    </method>"
        "    <method name='GetSubTree'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='i' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='a{sa{sas}}' direction='out'/>"
        "    </method>"
        "    <method name='GetSubTreePaths'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='i' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='as' direction='out'/>"
        "    </method>"
        "    <method name='GetAncestors'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='a{sa{sas}}' direction='out'/>"
        "    </method>"
        "    <method name='GetAssociatedSubTree'>"
        "      <arg type='o' direction='in'/>"
        "      <arg type='o' direction='in'/>"
        "      <arg type='i' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='a{sa{sas}}' direction='out'/>"
        "    </method>"
        "    <method name='GetAssociatedSubTreePaths'>"
        "      <arg type='o' direction='in'/>"
        "      <arg type='o' direction='in'/>"
        "      <arg type='i' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='as' direction='out'/>"
        "    </method>"
        "    <method name='GetAssociatedSubTreeById'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='a{sa{sas}}' direction='out'/>"
        "    </method>"
        "    <method name='GetAssociatedSubTreePathsById'>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='s' direction='in'/>"
        "      <arg type='as' direction='in'/>"
        "      <arg type='as' direction='out'/>"
        "    </method>"
        "  </interface>"
        "</node>";

    GDBusNodeInfo *node_info =
        g_dbus_node_info_new_for_xml(introspection_xml, NULL);
    if (node_info && node_info->interfaces)
        introspection_data = node_info->interfaces[0];
}

static void on_name_owner_changed(G_GNUC_UNUSED GDBusConnection *connection,
                                  G_GNUC_UNUSED const gchar *sender_name,
                                  G_GNUC_UNUSED const gchar *object_path,
                                  G_GNUC_UNUSED const gchar *iface_name,
                                  G_GNUC_UNUSED const gchar *signal_name,
                                  GVariant *parameters, gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;

    const gchar *name;
    const gchar *old_owner;
    const gchar *new_owner;
    g_variant_get(parameters, "(&s&s&s)", &name, &old_owner, &new_owner);

    if (name[0] == ':')
        return;

    if (old_owner[0] != '\0')
    {
        process_name_change_delete(ctx->name_owners, name, old_owner,
                                   ctx->iface_map, ctx->assoc_maps,
                                   ctx->connection);
    }

    if (new_owner[0] != '\0')
    {
        if (need_to_introspect(name))
        {
            g_hash_table_insert(ctx->name_owners, g_strdup(new_owner),
                                g_strdup(name));
            start_new_introspect(ctx, name);
        }
    }
}

static void on_interfaces_added(G_GNUC_UNUSED GDBusConnection *connection,
                                const gchar *sender_name,
                                G_GNUC_UNUSED const gchar *object_path,
                                G_GNUC_UNUSED const gchar *iface_name,
                                G_GNUC_UNUSED const gchar *signal_name,
                                GVariant *parameters, gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;

    gchar *self_check = NULL;
    if (get_well_known(ctx->name_owners, sender_name, &self_check))
    {
        if (self_check && strcmp(self_check, MAPPER_SERVICE_NAME) == 0)
        {
            g_free(self_check);
            g_variant_unref(parameters);
            return;
        }
    }
    g_free(self_check);

    const gchar *obj_path;
    GVariant *interfaces_added;
    g_variant_get(parameters, "(&o@a{sa{sv}})", &obj_path, &interfaces_added);

    gchar *well_known = NULL;
    if (!get_well_known(ctx->name_owners, sender_name, &well_known))
    {
        GError *list_error = NULL;
        GVariant *list_res = g_dbus_connection_call_sync(
            ctx->connection,
            "org.freedesktop.DBus", "/org/freedesktop/DBus",
            "org.freedesktop.DBus", "ListNames", NULL,
            G_VARIANT_TYPE("(as)"),
            G_DBUS_CALL_FLAGS_NONE, 1000, NULL, &list_error);
        if (list_res)
        {
            gchar **names = NULL;
            g_variant_get(list_res, "(^as)", &names);
            for (gint i = 0; names[i] && !well_known; i++)
            {
                if (names[i][0] == ':')
                    continue;
                if (!need_to_introspect(names[i]))
                    continue;
                GError *owner_error = NULL;
                GVariant *owner_res = g_dbus_connection_call_sync(
                    ctx->connection,
                    "org.freedesktop.DBus", "/org/freedesktop/DBus",
                    "org.freedesktop.DBus", "GetNameOwner",
                    g_variant_new("(s)", names[i]),
                    G_VARIANT_TYPE("(s)"),
                    G_DBUS_CALL_FLAGS_NONE, 1000, NULL, &owner_error);
                if (owner_res)
                {
                    const gchar *owner;
                    g_variant_get(owner_res, "(&s)", &owner);
                    if (strcmp(owner, sender_name) == 0)
                    {
                        well_known = g_strdup(names[i]);
                        g_hash_table_insert(ctx->name_owners,
                                            g_strdup(sender_name),
                                            g_strdup(names[i]));
                    }
                    g_variant_unref(owner_res);
                }
                g_clear_error(&owner_error);
            }
            g_strfreev(names);
            g_variant_unref(list_res);
        }
        g_clear_error(&list_error);

        if (!well_known)
        {
            g_variant_unref(interfaces_added);
            return;
        }
    }

    if (need_to_introspect(well_known))
    {
        process_interface_added(ctx->iface_map, obj_path, interfaces_added,
                                well_known, ctx->assoc_maps, ctx->connection);
    }

    g_free(well_known);
    g_variant_unref(interfaces_added);
}

static void on_interfaces_removed(G_GNUC_UNUSED GDBusConnection *connection,
                                  const gchar *sender_name,
                                  G_GNUC_UNUSED const gchar *object_path,
                                  G_GNUC_UNUSED const gchar *iface_name,
                                  G_GNUC_UNUSED const gchar *signal_name,
                                  GVariant *parameters, gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;

    gchar *self_check = NULL;
    if (get_well_known(ctx->name_owners, sender_name, &self_check))
    {
        if (self_check && strcmp(self_check, MAPPER_SERVICE_NAME) == 0)
        {
            g_free(self_check);
            g_variant_unref(parameters);
            return;
        }
    }
    g_free(self_check);

    const gchar *obj_path;
    gchar **interfaces;
    g_variant_get(parameters, "(&o^as)", &obj_path, &interfaces);

    ConnectionNames *conn_map = g_hash_table_lookup(ctx->iface_map, obj_path);
    if (!conn_map)
    {
        g_free(interfaces);
        return;
    }

    gchar *well_known = NULL;
    if (!get_well_known(ctx->name_owners, sender_name, &well_known))
    {
        GError *error = NULL;
        GVariant *res = g_dbus_connection_call_sync(
            ctx->connection,
            "org.freedesktop.DBus", "/org/freedesktop/DBus",
            "org.freedesktop.DBus", "GetNameOwner",
            g_variant_new("(s)", sender_name),
            G_VARIANT_TYPE("(s)"),
            G_DBUS_CALL_FLAGS_NONE, 1000, NULL, &error);
        if (!res)
        {
            g_free(interfaces);
            g_clear_error(&error);
            return;
        }
        const gchar *unique_owner;
        g_variant_get(res, "(&s)", &unique_owner);
        g_hash_table_insert(ctx->name_owners, g_strdup(unique_owner),
                            g_strdup(sender_name));
        g_variant_unref(res);
        well_known = g_strdup(sender_name);
    }

    process_interface_removed(ctx->iface_map, ctx->name_owners, obj_path,
                              interfaces, g_strv_length(interfaces), well_known,
                              ctx->assoc_maps, ctx->connection);

    g_free(well_known);
    g_free(interfaces);
}

static void on_bus_acquired(GDBusConnection *connection,
                            G_GNUC_UNUSED const gchar *name,
                            gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;
    ctx->connection = connection;

    GError *error = NULL;
    ctx->reg_id = g_dbus_connection_register_object(
        connection, MAPPER_OBJECT_PATH, introspection_data,
        &interface_vtable, ctx, NULL, &error);

    if (ctx->reg_id == 0)
    {
        g_printerr("Failed to register object: %s\n", error->message);
        g_clear_error(&error);
        return;
    }

    g_print("Object registered at %s\n", MAPPER_OBJECT_PATH);
    mapper_bus_subscribe_signals(ctx);
}

static void on_name_acquired(G_GNUC_UNUSED GDBusConnection *connection,
                            const gchar *name,
                            gpointer user_data)
{
    g_print("Acquired D-Bus name: %s\n", name);
    MapperContext *ctx = (MapperContext *)user_data;
    mapper_bus_start_introspection(ctx);
}

static void on_name_lost(G_GNUC_UNUSED GDBusConnection *connection,
                         const gchar *name,
                         gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;
    g_printerr("Lost D-Bus name: %s\n", name);
    if (ctx->loop && g_main_loop_is_running(ctx->loop))
    {
        g_main_loop_quit(ctx->loop);
    }
}

static void on_list_names_finished(G_GNUC_UNUSED GObject *source,
                                   GAsyncResult *result,
                                   gpointer user_data)
{
    MapperContext *ctx = (MapperContext *)user_data;
    GError *error = NULL;
    GVariant *res = g_dbus_connection_call_finish(ctx->connection, result,
                                                  &error);
    if (!res)
    {
        g_printerr("ListNames failed: %s\n", error->message);
        g_clear_error(&error);
        return;
    }

    gchar **names = NULL;
    g_variant_get(res, "(^as)", &names);

    for (gint i = 0; names[i]; i++)
    {
        if (need_to_introspect(names[i]))
        {
            start_new_introspect(ctx, names[i]);
        }
    }
    g_strfreev(names);
    g_variant_unref(res);
}

typedef struct
{
    gchar *name;
    MapperContext *ctx;
} GetNameOwnerData;

static GetNameOwnerData *get_name_owner_data_new(MapperContext *ctx,
                                                  const gchar *name)
{
    GetNameOwnerData *d = g_new0(GetNameOwnerData, 1);
    d->name = g_strdup(name);
    d->ctx = ctx;
    return d;
}

static void get_name_owner_data_free(GetNameOwnerData *d)
{
    if (!d)
        return;
    g_free(d->name);
    g_free(d);
}

static void on_get_name_owner_finished(G_GNUC_UNUSED GObject *source,
                                       GAsyncResult *result,
                                       gpointer user_data)
{
    GetNameOwnerData *nod = (GetNameOwnerData *)user_data;
    GError *error = NULL;
    GVariant *res = g_dbus_connection_call_finish(nod->ctx->connection, result,
                                                  &error);
    if (!res)
    {
        g_printerr("GetNameOwner failed for %s: %s\n", nod->name, error->message);
        g_clear_error(&error);
        get_name_owner_data_free(nod);
        return;
    }

    const gchar *owner;
    g_variant_get(res, "(&s)", &owner);
    g_hash_table_insert(nod->ctx->name_owners, g_strdup(owner),
                        g_strdup(nod->name));

    g_variant_unref(res);
    get_name_owner_data_free(nod);
}

typedef struct
{
    gchar *process_name;
    gchar *path;
    MapperContext *ctx;
} IntrospectData;

static IntrospectData *introspect_data_new(MapperContext *ctx,
                                           const gchar *process_name,
                                           const gchar *path)
{
    IntrospectData *idata = g_new0(IntrospectData, 1);
    idata->process_name = g_strdup(process_name);
    idata->path = g_strdup(path);
    idata->ctx = ctx;
    return idata;
}

static void introspect_data_free(IntrospectData *idata)
{
    if (!idata)
        return;
    g_free(idata->process_name);
    g_free(idata->path);
    g_free(idata);
}

static void on_get_all_assoc_defs_finished(G_GNUC_UNUSED GObject *source,
                                            GAsyncResult *result,
                                            gpointer user_data)
{
    IntrospectData *idata = (IntrospectData *)user_data;
    MapperContext *ctx = idata->ctx;
    GError *error = NULL;

    GVariant *res = g_dbus_connection_call_finish(ctx->connection, result,
                                                   &error);
    if (!res)
    {
        g_printerr("GetAll failed on %s path %s: %s\n",
                   idata->process_name, idata->path, error->message);
        g_clear_error(&error);
        introspect_data_free(idata);
        return;
    }

    GVariant *all_props;
    g_variant_get(res, "(@a{sv})", &all_props);

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sv}}"));
    g_variant_builder_add(&builder, "{s@a{sv}}", ASSOC_DEFS_INTERFACE,
                          all_props);
    GVariant *interfaces_added = g_variant_builder_end(&builder);
    g_variant_ref_sink(interfaces_added);

    process_interface_added(ctx->iface_map, idata->path, interfaces_added,
                            idata->process_name, ctx->assoc_maps,
                            ctx->connection);

    g_variant_unref(interfaces_added);
    g_variant_unref(res);
    introspect_data_free(idata);
}

static void on_introspect_finished(G_GNUC_UNUSED GObject *source,
                                   GAsyncResult *result,
                                   gpointer user_data)
{
    IntrospectData *idata = (IntrospectData *)user_data;
    MapperContext *ctx = idata->ctx;
    GError *error = NULL;

    GVariant *res = g_dbus_connection_call_finish(ctx->connection, result,
                                                  &error);
    if (!res)
    {
        g_printerr("Introspect failed on %s path %s: %s\n",
                   idata->process_name, idata->path, error->message);
        g_clear_error(&error);
        introspect_data_free(idata);
        return;
    }

    const gchar *xml;
    g_variant_get(res, "(&s)", &xml);

    GDBusNodeInfo *node_info = g_dbus_node_info_new_for_xml(xml, NULL);
    if (node_info)
    {
        ConnectionNames *conn_map =
            g_hash_table_lookup(ctx->iface_map, idata->path);
        if (!conn_map)
        {
            conn_map = connection_names_new();
            g_hash_table_insert(ctx->iface_map, g_strdup(idata->path),
                                conn_map);
        }

        InterfaceNames *iface_set =
            g_hash_table_lookup(conn_map, idata->process_name);
        if (!iface_set)
        {
            iface_set = interface_names_new();
            g_hash_table_insert(conn_map, g_strdup(idata->process_name),
                                iface_set);
        }

        gboolean has_assoc_defs = FALSE;
        for (gint i = 0; node_info->interfaces && node_info->interfaces[i]; i++)
        {
            g_hash_table_add(iface_set,
                             g_strdup(node_info->interfaces[i]->name));
            if (strcmp(node_info->interfaces[i]->name,
                       ASSOC_DEFS_INTERFACE) == 0)
                has_assoc_defs = TRUE;
        }

        if (has_assoc_defs &&
            strcmp(idata->process_name, MAPPER_SERVICE_NAME) != 0)
        {
            g_dbus_connection_call(
                ctx->connection, idata->process_name, idata->path,
                "org.freedesktop.DBus.Properties", "GetAll",
                g_variant_new("(s)", ASSOC_DEFS_INTERFACE),
                G_VARIANT_TYPE("(a{sv})"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
                on_get_all_assoc_defs_finished, introspect_data_new(
                    ctx, idata->process_name, idata->path));
        }

        for (gint i = 0; node_info->nodes && node_info->nodes[i]; i++)
        {
            const gchar *child_name = node_info->nodes[i]->path;
            if (child_name)
            {
                gchar *child_path;
                if (strcmp(idata->path, "/") == 0)
                    child_path = g_strconcat("/", child_name, NULL);
                else
                    child_path = g_strconcat(idata->path, "/", child_name,
                                             NULL);

                IntrospectData *child_idata =
                    introspect_data_new(ctx, idata->process_name, child_path);

                g_dbus_connection_call(
                    ctx->connection, idata->process_name, child_path,
                    "org.freedesktop.DBus.Introspectable", "Introspect", NULL,
                    G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
                    on_introspect_finished, child_idata);

                g_free(child_path);
            }
        }

        g_dbus_node_info_unref(node_info);
    }

    send_introspection_complete_signal(ctx->connection, idata->process_name);

    g_variant_unref(res);
    introspect_data_free(idata);
}

MapperContext *mapper_context_new(GBusType bus_type)
{
    MapperContext *ctx = g_new0(MapperContext, 1);
    ctx->loop = g_main_loop_new(NULL, FALSE);
    ctx->iface_map = interface_map_new();
    ctx->name_owners = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                             g_free);
    ctx->assoc_maps = association_maps_new();
    ctx->assoc_maps->mapper_ctx = ctx;
    ctx->assoc_maps->register_assoc_cb = (void (*)(gpointer, const gchar *))mapper_register_assoc_object;
    ctx->assoc_maps->unregister_assoc_cb = (void (*)(gpointer, const gchar *))mapper_unregister_assoc_object;
    ctx->assoc_reg_ids = g_hash_table_new_full(g_str_hash, g_str_equal,
                                               g_free, NULL);
    ctx->bus_type = bus_type;
    return ctx;
}

void mapper_context_free(MapperContext *ctx)
{
    if (!ctx)
        return;
    if (ctx->name_owner_changed_id > 0)
        g_dbus_connection_signal_unsubscribe(ctx->connection,
                                            ctx->name_owner_changed_id);
    if (ctx->interfaces_added_id > 0)
        g_dbus_connection_signal_unsubscribe(ctx->connection,
                                            ctx->interfaces_added_id);
    if (ctx->interfaces_removed_id > 0)
        g_dbus_connection_signal_unsubscribe(ctx->connection,
                                            ctx->interfaces_removed_id);
    if (ctx->reg_id > 0 && ctx->connection)
        g_dbus_connection_unregister_object(ctx->connection, ctx->reg_id);
    if (ctx->assoc_reg_ids && ctx->connection)
    {
        GHashTableIter iter;
        gpointer key, value;
        g_hash_table_iter_init(&iter, ctx->assoc_reg_ids);
        while (g_hash_table_iter_next(&iter, &key, &value))
        {
            guint reg_id = GPOINTER_TO_UINT(value);
            if (reg_id > 0)
                g_dbus_connection_unregister_object(ctx->connection, reg_id);
        }
    }
    if (ctx->bus_name_id > 0)
        g_bus_unown_name(ctx->bus_name_id);
    if (ctx->assoc_reg_ids)
        g_hash_table_unref(ctx->assoc_reg_ids);
    if (ctx->iface_map)
        interface_map_free(ctx->iface_map);
    if (ctx->name_owners)
        g_hash_table_unref(ctx->name_owners);
    if (ctx->assoc_maps)
        association_maps_free(ctx->assoc_maps);
    if (ctx->loop)
        g_main_loop_unref(ctx->loop);
    g_free(ctx);
}

gboolean mapper_bus_acquire(MapperContext *ctx, G_GNUC_UNUSED GError **error)
{
    load_introspection_data();

    ctx->bus_name_id = g_bus_own_name(
        ctx->bus_type, MAPPER_SERVICE_NAME,
        G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, on_name_acquired,
        on_name_lost, ctx, NULL);

    return TRUE;
}

void mapper_bus_subscribe_signals(MapperContext *ctx)
{
    ctx->name_owner_changed_id = g_dbus_connection_signal_subscribe(
        ctx->connection, "org.freedesktop.DBus", "org.freedesktop.DBus",
        "NameOwnerChanged", "/org/freedesktop/DBus", NULL,
        G_DBUS_SIGNAL_FLAGS_NONE, on_name_owner_changed, ctx, NULL);

    ctx->interfaces_added_id = g_dbus_connection_signal_subscribe(
        ctx->connection, NULL, "org.freedesktop.DBus.ObjectManager",
        "InterfacesAdded", NULL, NULL, G_DBUS_SIGNAL_FLAGS_NONE,
        on_interfaces_added, ctx, NULL);

    ctx->interfaces_removed_id = g_dbus_connection_signal_subscribe(
        ctx->connection, NULL, "org.freedesktop.DBus.ObjectManager",
        "InterfacesRemoved", NULL, NULL, G_DBUS_SIGNAL_FLAGS_NONE,
        on_interfaces_removed, ctx, NULL);
}

void mapper_bus_start_introspection(MapperContext *ctx)
{
    g_dbus_connection_call(
        ctx->connection, "org.freedesktop.DBus", "/org/freedesktop/DBus",
        "org.freedesktop.DBus", "ListNames", NULL,
        G_VARIANT_TYPE("(as)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
        on_list_names_finished, ctx);
}

void send_introspection_complete_signal(GDBusConnection *connection,
                                        const gchar *process_name)
{
    GError *error = NULL;
    g_dbus_connection_emit_signal(
        connection, NULL, MAPPER_OBJECT_PATH,
        "xyz.openbmc_project.ObjectMapper.Private",
        "IntrospectionComplete",
        g_variant_new("(s)", process_name), &error);
    if (error)
    {
        g_printerr("Failed to emit IntrospectionComplete: %s\n",
                   error->message);
        g_clear_error(&error);
    }
}

void start_new_introspect(MapperContext *ctx, const gchar *process_name)
{
    if (!need_to_introspect(process_name))
        return;

    IntrospectData *idata = introspect_data_new(ctx, process_name, "/");

    g_dbus_connection_call(
        ctx->connection, process_name, "/",
        "org.freedesktop.DBus.Introspectable", "Introspect", NULL,
        G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
        on_introspect_finished, idata);

    g_dbus_connection_call(
        ctx->connection, "org.freedesktop.DBus", "/org/freedesktop/DBus",
        "org.freedesktop.DBus", "GetNameOwner",
        g_variant_new("(s)", process_name),
        G_VARIANT_TYPE("(s)"), G_DBUS_CALL_FLAGS_NONE, -1, NULL,
        on_get_name_owner_finished,
        get_name_owner_data_new(ctx, process_name));
}

static GDBusInterfaceInfo *assoc_iface_info = NULL;

static void load_assoc_iface_info(void)
{
    if (assoc_iface_info)
        return;

    GDBusPropertyInfo *endpoints_prop = g_new0(GDBusPropertyInfo, 1);
    endpoints_prop->ref_count = 1;
    endpoints_prop->name = g_strdup("endpoints");
    endpoints_prop->signature = g_strdup("as");
    endpoints_prop->flags = G_DBUS_PROPERTY_INFO_FLAGS_READABLE;
    endpoints_prop->annotations = NULL;

    assoc_iface_info = g_new0(GDBusInterfaceInfo, 1);
    assoc_iface_info->ref_count = 1;
    assoc_iface_info->name = g_strdup(XYZ_ASSOCIATION_INTERFACE);
    assoc_iface_info->methods = NULL;
    assoc_iface_info->signals = NULL;
    assoc_iface_info->properties = g_new0(GDBusPropertyInfo *, 2);
    assoc_iface_info->properties[0] = endpoints_prop;
    assoc_iface_info->properties[1] = NULL;
    assoc_iface_info->annotations = NULL;
}

typedef struct {
    MapperContext *ctx;
    gchar *assoc_path;
} AssocObjData;

static AssocObjData *assoc_obj_data_new(MapperContext *ctx,
                                         const gchar *assoc_path)
{
    AssocObjData *d = g_new0(AssocObjData, 1);
    d->ctx = ctx;
    d->assoc_path = g_strdup(assoc_path);
    return d;
}

static void assoc_obj_data_free(gpointer data)
{
    AssocObjData *d = (AssocObjData *)data;
    if (!d)
        return;
    g_free(d->assoc_path);
    g_free(d);
}

static void on_assoc_method_call(G_GNUC_UNUSED GDBusConnection *connection,
                                 G_GNUC_UNUSED const gchar *sender,
                                 G_GNUC_UNUSED const gchar *object_path,
                                 G_GNUC_UNUSED const gchar *iface_name,
                                 G_GNUC_UNUSED const gchar *method_name,
                                 G_GNUC_UNUSED GVariant *parameters,
                                 G_GNUC_UNUSED GDBusMethodInvocation *invocation,
                                 G_GNUC_UNUSED gpointer user_data)
{
}

static GVariant *on_assoc_get_property(G_GNUC_UNUSED GDBusConnection *connection,
                                       G_GNUC_UNUSED const gchar *sender,
                                       G_GNUC_UNUSED const gchar *object_path,
                                       G_GNUC_UNUSED const gchar *iface_name,
                                       const gchar *property_name,
                                       G_GNUC_UNUSED GError **error,
                                       gpointer user_data)
{
    AssocObjData *d = (AssocObjData *)user_data;

    if (strcmp(property_name, "endpoints") != 0)
        return NULL;

    AssocIfaceEntry *entry = g_hash_table_lookup(d->ctx->assoc_maps->ifaces,
                                                  d->assoc_path);
    if (!entry)
        return g_variant_new("as", NULL);

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));
    for (guint i = 0; i < entry->endpoints->len; i++)
    {
        g_variant_builder_add(&builder, "s",
                              (const gchar *)g_ptr_array_index(entry->endpoints, i));
    }
    return g_variant_builder_end(&builder);
}

static const GDBusInterfaceVTable assoc_vtable = {
    on_assoc_method_call,
    on_assoc_get_property,
    NULL,
    {0}
};

void mapper_register_assoc_object(MapperContext *ctx, const gchar *assoc_path)
{
    if (!ctx->connection)
        return;

    guint existing = GPOINTER_TO_UINT(g_hash_table_lookup(ctx->assoc_reg_ids,
                                                           assoc_path));
    if (existing > 0)
        return;

    load_assoc_iface_info();

    AssocObjData *data = assoc_obj_data_new(ctx, assoc_path);

    GError *error = NULL;
    guint reg_id = g_dbus_connection_register_object(
        ctx->connection, assoc_path, assoc_iface_info,
        &assoc_vtable, data, assoc_obj_data_free, &error);

    if (reg_id == 0)
    {
        g_printerr("Failed to register assoc object at %s: %s\n",
                   assoc_path, error->message);
        g_clear_error(&error);
        assoc_obj_data_free(data);
        return;
    }

    g_hash_table_insert(ctx->assoc_reg_ids, g_strdup(assoc_path),
                        GUINT_TO_POINTER(reg_id));

    ConnectionNames *conn_map = g_hash_table_lookup(ctx->iface_map, assoc_path);
    if (!conn_map)
    {
        conn_map = connection_names_new();
        g_hash_table_insert(ctx->iface_map, g_strdup(assoc_path), conn_map);
    }

    InterfaceNames *iface_set = g_hash_table_lookup(conn_map, MAPPER_SERVICE_NAME);
    if (!iface_set)
    {
        iface_set = interface_names_new();
        g_hash_table_insert(conn_map, g_strdup(MAPPER_SERVICE_NAME), iface_set);
    }
    g_hash_table_add(iface_set, g_strdup(XYZ_ASSOCIATION_INTERFACE));

    GVariantBuilder iface_builder;
    g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("a{sa{sv}}"));

    GVariantBuilder prop_builder;
    g_variant_builder_init(&prop_builder, G_VARIANT_TYPE("a{sv}"));

    AssocIfaceEntry *entry = g_hash_table_lookup(ctx->assoc_maps->ifaces, assoc_path);
    if (entry)
    {
        GVariantBuilder ep_builder;
        g_variant_builder_init(&ep_builder, G_VARIANT_TYPE("as"));
        for (guint i = 0; i < entry->endpoints->len; i++)
        {
            g_variant_builder_add(&ep_builder, "s",
                                  (const gchar *)g_ptr_array_index(entry->endpoints, i));
        }
        g_variant_builder_add(&prop_builder, "{sv}", "endpoints",
                               g_variant_builder_end(&ep_builder));
    }

    g_variant_builder_add(&iface_builder, "{sa{sv}}", XYZ_ASSOCIATION_INTERFACE,
                          &prop_builder);

    GError *emit_error = NULL;
    g_dbus_connection_emit_signal(
        ctx->connection, NULL, MAPPER_OBJECT_PATH,
        "org.freedesktop.DBus.ObjectManager", "InterfacesAdded",
        g_variant_new("(oa{sa{sv}})", assoc_path, &iface_builder),
        &emit_error);
    if (emit_error)
    {
        g_printerr("Failed to emit InterfacesAdded for %s: %s\n",
                   assoc_path, emit_error->message);
        g_clear_error(&emit_error);
    }
}

void mapper_unregister_assoc_object(MapperContext *ctx, const gchar *assoc_path)
{
    if (!ctx->connection)
        return;

    guint reg_id = GPOINTER_TO_UINT(g_hash_table_lookup(ctx->assoc_reg_ids,
                                                         assoc_path));
    if (reg_id == 0)
        return;

    g_dbus_connection_unregister_object(ctx->connection, reg_id);
    g_hash_table_remove(ctx->assoc_reg_ids, assoc_path);

    GVariantBuilder iface_builder;
    g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("as"));
    g_variant_builder_add(&iface_builder, "s", XYZ_ASSOCIATION_INTERFACE);

    GError *error = NULL;
    g_dbus_connection_emit_signal(
        ctx->connection, NULL, MAPPER_OBJECT_PATH,
        "org.freedesktop.DBus.ObjectManager", "InterfacesRemoved",
        g_variant_new("(oas)", assoc_path, &iface_builder),
        &error);
    if (error)
    {
        g_printerr("Failed to emit InterfacesRemoved for %s: %s\n",
                   assoc_path, error->message);
        g_clear_error(&error);
    }

    ConnectionNames *conn_map = g_hash_table_lookup(ctx->iface_map, assoc_path);
    if (conn_map)
    {
        g_hash_table_remove(conn_map, MAPPER_SERVICE_NAME);
        if (g_hash_table_size(conn_map) == 0)
            g_hash_table_remove(ctx->iface_map, assoc_path);
    }
}
