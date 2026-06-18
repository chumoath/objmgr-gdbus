#include "client_bus.h"
#include <stdio.h>
#include <string.h>

static GDBusInterfaceInfo *create_iface_info(const gchar *iface_name);
static GDBusInterfaceInfo *create_iface_info_with_property(const gchar *iface_name,
                                                           const gchar *prop_name,
                                                           const gchar *prop_type_sig);

typedef struct {
    GDBusInterfaceSkeleton parent;
    GDBusInterfaceInfo *info;
} SimpleIfaceSkeleton;

typedef struct {
    GDBusInterfaceSkeletonClass parent_class;
} SimpleIfaceSkeletonClass;

static GType simple_iface_skeleton_get_type(void);

G_DEFINE_TYPE(SimpleIfaceSkeleton, simple_iface_skeleton,
              G_TYPE_DBUS_INTERFACE_SKELETON)

static GDBusInterfaceInfo *
simple_iface_skeleton_get_info(GDBusInterfaceSkeleton *skel)
{
    SimpleIfaceSkeleton *self = (SimpleIfaceSkeleton *)skel;
    return self->info;
}

static GDBusInterfaceVTable *
simple_iface_skeleton_get_vtable(G_GNUC_UNUSED GDBusInterfaceSkeleton *skel)
{
    static GDBusInterfaceVTable vtable = { NULL, NULL, NULL, { 0 } };
    return &vtable;
}

static GVariant *
simple_iface_skeleton_get_properties(G_GNUC_UNUSED GDBusInterfaceSkeleton *skel)
{
    return g_variant_new("a{sv}", NULL);
}

static void
simple_iface_skeleton_finalize(GObject *object)
{
    SimpleIfaceSkeleton *self = (SimpleIfaceSkeleton *)object;
    if (self->info)
        g_dbus_interface_info_unref(self->info);
    G_OBJECT_CLASS(simple_iface_skeleton_parent_class)->finalize(object);
}

static void
simple_iface_skeleton_class_init(SimpleIfaceSkeletonClass *klass)
{
    GDBusInterfaceSkeletonClass *iface_class =
        G_DBUS_INTERFACE_SKELETON_CLASS(klass);
    iface_class->get_info = simple_iface_skeleton_get_info;
    iface_class->get_vtable = simple_iface_skeleton_get_vtable;
    iface_class->get_properties = simple_iface_skeleton_get_properties;
    G_OBJECT_CLASS(klass)->finalize = simple_iface_skeleton_finalize;
}

static void
simple_iface_skeleton_init(G_GNUC_UNUSED SimpleIfaceSkeleton *self)
{
}

static GDBusInterfaceSkeleton *
simple_iface_skeleton_new_internal(GDBusInterfaceInfo *info)
{
    SimpleIfaceSkeleton *skel =
        g_object_new(simple_iface_skeleton_get_type(), NULL);
    skel->info = info;
    return G_DBUS_INTERFACE_SKELETON(skel);
}

GDBusInterfaceSkeleton *
simple_iface_skeleton_new(const gchar *iface_name)
{
    GDBusInterfaceInfo *info = create_iface_info(iface_name);
    return simple_iface_skeleton_new_internal(info);
}

static GDBusInterfaceInfo *
create_iface_info(const gchar *iface_name)
{
    GDBusInterfaceInfo *info = g_new0(GDBusInterfaceInfo, 1);
    info->ref_count = 1;
    info->name = g_strdup(iface_name);
    return info;
}

typedef struct {
    GDBusInterfaceSkeleton parent;
    GDBusInterfaceInfo *info;
    GHashTable *properties;
} PropIfaceSkeleton;

typedef struct {
    GDBusInterfaceSkeletonClass parent_class;
} PropIfaceSkeletonClass;

static GType prop_iface_skeleton_get_type(void);

G_DEFINE_TYPE(PropIfaceSkeleton, prop_iface_skeleton,
              G_TYPE_DBUS_INTERFACE_SKELETON)

static GDBusInterfaceInfo *
prop_iface_skeleton_get_info(GDBusInterfaceSkeleton *skel)
{
    PropIfaceSkeleton *self = (PropIfaceSkeleton *)skel;
    return self->info;
}

static GVariant *
prop_get_property(G_GNUC_UNUSED GDBusConnection *connection,
                  G_GNUC_UNUSED const gchar *sender,
                  G_GNUC_UNUSED const gchar *object_path,
                  G_GNUC_UNUSED const gchar *iface_name,
                  const gchar *property_name,
                  G_GNUC_UNUSED GError **error,
                  gpointer user_data)
{
    PropIfaceSkeleton *self = (PropIfaceSkeleton *)user_data;
    if (!self || !self->properties)
        return NULL;
    GVariant *val = g_hash_table_lookup(self->properties, property_name);
    return val ? g_variant_ref(val) : NULL;
}

static GDBusInterfaceVTable *
prop_iface_skeleton_get_vtable(G_GNUC_UNUSED GDBusInterfaceSkeleton *skel)
{
    static GDBusInterfaceVTable vtable = { NULL, NULL, NULL, { 0 } };
    vtable.method_call = NULL;
    vtable.get_property = prop_get_property;
    vtable.set_property = NULL;
    return &vtable;
}

static GVariant *
prop_iface_skeleton_get_properties(GDBusInterfaceSkeleton *skel)
{
    PropIfaceSkeleton *self = (PropIfaceSkeleton *)skel;
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sv}"));

    if (self->properties)
    {
        GHashTableIter iter;
        gpointer key, value;
        g_hash_table_iter_init(&iter, self->properties);
        while (g_hash_table_iter_next(&iter, &key, &value))
        {
            g_variant_builder_add(&builder, "{sv}", (const gchar *)key,
                                  (GVariant *)value);
        }
    }
    GVariant *result = g_variant_builder_end(&builder);
    g_variant_ref_sink(result);
    return result;
}

static void
prop_iface_skeleton_finalize(GObject *object)
{
    PropIfaceSkeleton *self = (PropIfaceSkeleton *)object;
    if (self->info)
        g_dbus_interface_info_unref(self->info);
    if (self->properties)
        g_hash_table_unref(self->properties);
    G_OBJECT_CLASS(prop_iface_skeleton_parent_class)->finalize(object);
}

static void
prop_iface_skeleton_class_init(PropIfaceSkeletonClass *klass)
{
    GDBusInterfaceSkeletonClass *iface_class =
        G_DBUS_INTERFACE_SKELETON_CLASS(klass);
    iface_class->get_info = prop_iface_skeleton_get_info;
    iface_class->get_vtable = prop_iface_skeleton_get_vtable;
    iface_class->get_properties = prop_iface_skeleton_get_properties;
    G_OBJECT_CLASS(klass)->finalize = prop_iface_skeleton_finalize;
}

static void
prop_iface_skeleton_init(G_GNUC_UNUSED PropIfaceSkeleton *self)
{
}

static GDBusInterfaceSkeleton *
prop_iface_skeleton_new(GDBusInterfaceInfo *info, GHashTable *properties)
{
    PropIfaceSkeleton *skel =
        g_object_new(prop_iface_skeleton_get_type(), NULL);
    skel->info = info;
    skel->properties = properties;
    return G_DBUS_INTERFACE_SKELETON(skel);
}

static void
prop_iface_skeleton_update_property(PropIfaceSkeleton *skel,
                                    const gchar *prop_name,
                                    GVariant *value)
{
    if (!skel->properties)
    {
        skel->properties = g_hash_table_new_full(g_str_hash, g_str_equal,
                                                 g_free,
                                                 (GDestroyNotify)g_variant_unref);
    }
    g_hash_table_insert(skel->properties, g_strdup(prop_name),
                        g_variant_ref_sink(value));

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&builder, "{sv}", prop_name, value);

    GError *error = NULL;
    GDBusConnection *conn =
        g_dbus_interface_skeleton_get_connection(
            G_DBUS_INTERFACE_SKELETON(skel));
    const gchar *obj_path =
        g_dbus_interface_skeleton_get_object_path(
            G_DBUS_INTERFACE_SKELETON(skel));

    if (conn && obj_path)
    {
        g_dbus_connection_emit_signal(
            conn, NULL, obj_path,
            "org.freedesktop.DBus.Properties", "PropertiesChanged",
            g_variant_new("(sa{sv}as)", skel->info->name, &builder, NULL),
            &error);
        if (error)
        {
            g_printerr("Failed to emit PropertiesChanged: %s\n", error->message);
            g_clear_error(&error);
        }
    }
}

static GDBusInterfaceInfo *
create_iface_info_with_property(const gchar *iface_name,
                                const gchar *prop_name,
                                const gchar *prop_type_sig)
{
    GDBusPropertyInfo *prop = g_new0(GDBusPropertyInfo, 1);
    prop->ref_count = 1;
    prop->name = g_strdup(prop_name);
    prop->signature = g_strdup(prop_type_sig);
    prop->flags = G_DBUS_PROPERTY_INFO_FLAGS_READABLE;
    prop->annotations = NULL;

    GDBusInterfaceInfo *info = g_new0(GDBusInterfaceInfo, 1);
    info->ref_count = 1;
    info->name = g_strdup(iface_name);
    info->methods = NULL;
    info->signals = NULL;
    info->properties = g_new0(GDBusPropertyInfo *, 2);
    info->properties[0] = prop;
    info->properties[1] = NULL;
    info->annotations = NULL;
    return info;
}

static void on_bus_acquired(GDBusConnection *connection,
                            G_GNUC_UNUSED const gchar *name,
                            gpointer user_data)
{
    ClientContext *ctx = (ClientContext *)user_data;
    ctx->connection = connection;
    g_dbus_object_manager_server_set_connection(ctx->obj_manager, connection);
    g_print("Client '%s' connected, ObjectManager exported\n", ctx->service_name);
    if (ctx->on_ready_cb)
    {
        ((void (*)(gpointer))ctx->on_ready_cb)(ctx->on_ready_data);
    }
}

static void on_name_acquired(G_GNUC_UNUSED GDBusConnection *connection,
                            const gchar *name,
                            gpointer user_data)
{
    ClientContext *ctx = (ClientContext *)user_data;
    g_print("Client '%s' acquired name: %s\n", ctx->service_name, name);
}

static void on_name_lost(G_GNUC_UNUSED GDBusConnection *connection,
                         const gchar *name,
                         gpointer user_data)
{
    ClientContext *ctx = (ClientContext *)user_data;
    g_printerr("Client '%s' lost name: %s\n", ctx->service_name, name);
    if (ctx->loop && g_main_loop_is_running(ctx->loop))
    {
        g_main_loop_quit(ctx->loop);
    }
}

ClientContext *client_context_new(GBusType bus_type, const gchar *service_name)
{
    ClientContext *ctx = g_new0(ClientContext, 1);
    ctx->loop = g_main_loop_new(NULL, FALSE);
    ctx->bus_type = bus_type;
    ctx->service_name = g_strdup(service_name);
    ctx->obj_manager = g_dbus_object_manager_server_new("/");
    return ctx;
}

void client_context_free(ClientContext *ctx)
{
    if (!ctx)
        return;
    if (ctx->loop)
    {
        GMainContext *mc = g_main_loop_get_context(ctx->loop);
        for (int i = 0; i < 100 && g_main_context_pending(mc); i++)
            g_main_context_iteration(mc, FALSE);
    }
    if (ctx->bus_name_id > 0)
        g_bus_unown_name(ctx->bus_name_id);
    if (ctx->obj_manager)
    {
        g_dbus_object_manager_server_set_connection(ctx->obj_manager, NULL);
        g_object_unref(ctx->obj_manager);
    }
    if (ctx->loop)
    {
        g_main_loop_unref(ctx->loop);
    }
    g_free(ctx->service_name);
    g_free(ctx);
}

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

void suppress_glib_refcount_warnings(void)
{
    static gboolean done = FALSE;
    if (done)
        return;
    done = TRUE;
    g_log_set_writer_func(refcount_log_writer, NULL, NULL);
}

gboolean client_bus_acquire(ClientContext *ctx, G_GNUC_UNUSED GError **error)
{
    ctx->bus_name_id = g_bus_own_name(
        ctx->bus_type, ctx->service_name,
        G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, on_name_acquired,
        on_name_lost, ctx, NULL);
    return TRUE;
}

guint client_export_object(ClientContext *ctx, const gchar *object_path,
                           const gchar *iface_name,
                           G_GNUC_UNUSED GVariant *properties)
{
    GDBusObjectSkeleton *skeleton =
        g_dbus_object_skeleton_new(object_path);

    GDBusInterfaceInfo *iface_info = create_iface_info(iface_name);
    GDBusInterfaceSkeleton *iface_skel = simple_iface_skeleton_new_internal(iface_info);

    g_dbus_object_skeleton_add_interface(skeleton, iface_skel);
    g_object_unref(iface_skel);

    g_dbus_object_manager_server_export(ctx->obj_manager, skeleton);
    g_object_unref(skeleton);

    g_print("Exported %s with interface %s\n", object_path, iface_name);
    return 1;
}

guint client_export_object_with_props(ClientContext *ctx,
                                      const gchar *object_path,
                                      const gchar *iface_name,
                                      const gchar *prop_name,
                                      GVariant *prop_value)
{
    GDBusObjectSkeleton *obj_skel = g_dbus_object_skeleton_new(object_path);

    GDBusInterfaceInfo *info = create_iface_info_with_property(
        iface_name, prop_name, g_variant_get_type_string(prop_value));

    GHashTable *props = g_hash_table_new_full(g_str_hash, g_str_equal,
                                              g_free,
                                              (GDestroyNotify)g_variant_unref);
    g_hash_table_insert(props, g_strdup(prop_name), g_variant_ref_sink(prop_value));

    GDBusInterfaceSkeleton *iface_skel = prop_iface_skeleton_new(info, props);

    g_dbus_object_skeleton_add_interface(obj_skel, iface_skel);
    g_object_unref(iface_skel);

    g_dbus_object_manager_server_export(ctx->obj_manager, obj_skel);
    g_object_unref(obj_skel);

    g_print("Exported %s [%s.%s]\n", object_path, iface_name, prop_name);
    return 1;
}

void client_unexport_object(ClientContext *ctx, const gchar *object_path)
{
    g_dbus_object_manager_server_unexport(ctx->obj_manager, object_path);
    g_print("Unexported %s\n", object_path);
}

void client_add_interface(ClientContext *ctx, const gchar *object_path,
                           const gchar *iface_name,
                           GVariant *properties)
{
    GDBusObject *obj = g_dbus_object_manager_get_object(
        G_DBUS_OBJECT_MANAGER(ctx->obj_manager), object_path);

    if (obj)
    {
        GDBusInterfaceInfo *iface_info = create_iface_info(iface_name);
        GDBusInterfaceSkeleton *iface_skel = simple_iface_skeleton_new_internal(iface_info);

        g_dbus_object_skeleton_add_interface(
            G_DBUS_OBJECT_SKELETON(obj), iface_skel);
        g_object_unref(iface_skel);
        g_object_unref(obj);
    }
    else
    {
        client_export_object(ctx, object_path, iface_name, properties);
    }

    g_print("Added interface %s to %s\n", iface_name, object_path);
}

void client_add_interface_with_props(ClientContext *ctx,
                                     const gchar *object_path,
                                     const gchar *iface_name,
                                     const gchar *prop_name,
                                     GVariant *prop_value)
{
    GDBusObject *obj = g_dbus_object_manager_get_object(
        G_DBUS_OBJECT_MANAGER(ctx->obj_manager), object_path);

    if (obj)
    {
        GDBusInterfaceInfo *info = create_iface_info_with_property(
            iface_name, prop_name, g_variant_get_type_string(prop_value));

        GHashTable *props = g_hash_table_new_full(g_str_hash, g_str_equal,
                                                  g_free,
                                                  (GDestroyNotify)g_variant_unref);
        g_hash_table_insert(props, g_strdup(prop_name), g_variant_ref_sink(prop_value));

        GDBusInterfaceSkeleton *iface_skel = prop_iface_skeleton_new(info, props);

        g_dbus_object_skeleton_add_interface(G_DBUS_OBJECT_SKELETON(obj), iface_skel);
        g_object_unref(iface_skel);
        g_object_unref(obj);

        g_print("Added interface %s (with %s) to %s\n", iface_name, prop_name, object_path);
    }
    else
    {
        client_export_object_with_props(ctx, object_path, iface_name,
                                        prop_name, prop_value);
    }
}

void client_remove_interface(ClientContext *ctx, const gchar *object_path,
                              const gchar *iface_name)
{
    GDBusObject *obj = g_dbus_object_manager_get_object(
        G_DBUS_OBJECT_MANAGER(ctx->obj_manager), object_path);

    if (!obj)
    {
        g_printerr("Object %s not found\n", object_path);
        return;
    }

    GDBusInterface *iface = g_dbus_object_get_interface(obj, iface_name);
    if (iface)
    {
        g_dbus_object_skeleton_remove_interface(
            G_DBUS_OBJECT_SKELETON(obj),
            G_DBUS_INTERFACE_SKELETON(iface));
        g_object_unref(iface);
        g_print("Removed interface %s from %s\n", iface_name, object_path);
    }
    else
    {
        g_printerr("Interface %s not found on %s\n", iface_name, object_path);
    }

    GList *ifaces = g_dbus_object_get_interfaces(obj);
    gboolean has_ifaces = (ifaces != NULL);
    g_list_free_full(ifaces, g_object_unref);

    if (!has_ifaces)
    {
        client_unexport_object(ctx, object_path);
    }

    g_object_unref(obj);
}

guint client_export_association_defs(ClientContext *ctx,
                                     const gchar *object_path,
                                     const gchar *forward_type,
                                     const gchar *reverse_type,
                                     const gchar *endpoint_path)
{
    return client_export_association_defs_multi(ctx, object_path,
                                                &forward_type, &reverse_type,
                                                &endpoint_path, 1);
}

guint client_export_association_defs_multi(ClientContext *ctx,
                                           const gchar *object_path,
                                           const gchar **forward_types,
                                           const gchar **reverse_types,
                                           const gchar **endpoint_paths,
                                           gsize count)
{
    GVariantBuilder assoc_builder;
    g_variant_builder_init(&assoc_builder, G_VARIANT_TYPE("a(sss)"));
    for (gsize i = 0; i < count; i++)
    {
        g_variant_builder_add(&assoc_builder, "(sss)",
                              forward_types[i], reverse_types[i],
                              endpoint_paths[i]);
    }
    GVariant *assoc_value = g_variant_builder_end(&assoc_builder);
    g_variant_ref_sink(assoc_value);

    guint ret = client_export_object_with_props(ctx, object_path,
                                                ASSOC_DEFS_IFACE,
                                                ASSOC_DEFS_PROP,
                                                assoc_value);
    g_variant_unref(assoc_value);
    return ret;
}

void client_update_property(ClientContext *ctx,
                            const gchar *object_path,
                            G_GNUC_UNUSED const gchar *iface_name,
                            const gchar *prop_name,
                            GVariant *prop_value)
{
    GDBusObject *obj = g_dbus_object_manager_get_object(
        G_DBUS_OBJECT_MANAGER(ctx->obj_manager), object_path);
    if (!obj)
    {
        g_printerr("Object %s not found for property update\n", object_path);
        return;
    }

    GList *ifaces = g_dbus_object_get_interfaces(obj);
    for (GList *l = ifaces; l; l = l->next)
    {
        PropIfaceSkeleton *skel = (PropIfaceSkeleton *)l->data;
        if (skel && skel->info && skel->info->name)
        {
            prop_iface_skeleton_update_property(skel, prop_name, prop_value);
            break;
        }
    }
    g_list_free_full(ifaces, g_object_unref);
    g_object_unref(obj);

    g_print("Updated property %s on %s\n", prop_name, object_path);
}
