#include "assoc_test.h"
#include <string.h>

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
    return g_variant_builder_end(&builder);
}

static void
prop_iface_skeleton_class_init(PropIfaceSkeletonClass *klass)
{
    GDBusInterfaceSkeletonClass *iface_class =
        G_DBUS_INTERFACE_SKELETON_CLASS(klass);
    iface_class->get_info = prop_iface_skeleton_get_info;
    iface_class->get_vtable = prop_iface_skeleton_get_vtable;
    iface_class->get_properties = prop_iface_skeleton_get_properties;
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
create_iface_with_property(const gchar *iface_name,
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
    AssocTestContext *ctx = (AssocTestContext *)user_data;
    ctx->connection = connection;
    g_dbus_object_manager_server_set_connection(ctx->obj_manager, connection);
    g_print("AssocTest '%s' connected\n", ctx->service_name);
}

static void on_name_acquired(G_GNUC_UNUSED GDBusConnection *connection,
                            const gchar *name,
                            gpointer user_data)
{
    AssocTestContext *ctx = (AssocTestContext *)user_data;
    g_print("AssocTest '%s' acquired name: %s\n", ctx->service_name, name);
}

static void on_name_lost(G_GNUC_UNUSED GDBusConnection *connection,
                         const gchar *name,
                         gpointer user_data)
{
    AssocTestContext *ctx = (AssocTestContext *)user_data;
    g_printerr("AssocTest '%s' lost name: %s\n", ctx->service_name, name);
}

AssocTestContext *assoc_test_context_new(GBusType bus_type,
                                          const gchar *service_name,
                                          const gchar *base_path)
{
    AssocTestContext *ctx = g_new0(AssocTestContext, 1);
    ctx->loop = g_main_loop_new(NULL, FALSE);
    ctx->bus_type = bus_type;
    ctx->service_name = g_strdup(service_name);
    ctx->obj_manager = g_dbus_object_manager_server_new(base_path ? base_path : "/");
    return ctx;
}

void assoc_test_context_free(AssocTestContext *ctx)
{
    if (!ctx)
        return;
    if (ctx->bus_name_id > 0)
        g_bus_unown_name(ctx->bus_name_id);
    if (ctx->obj_manager)
    {
        g_dbus_object_manager_server_set_connection(ctx->obj_manager, NULL);
        g_object_unref(ctx->obj_manager);
    }
    if (ctx->loop)
        g_main_loop_unref(ctx->loop);
    g_free(ctx->service_name);
    g_free(ctx);
}

gboolean assoc_test_bus_acquire(AssocTestContext *ctx,
                                G_GNUC_UNUSED GError **error)
{
    ctx->bus_name_id = g_bus_own_name(
        ctx->bus_type, ctx->service_name,
        G_BUS_NAME_OWNER_FLAGS_NONE, on_bus_acquired, on_name_acquired,
        on_name_lost, ctx, NULL);
    return TRUE;
}

guint assoc_test_export_object_with_assoc(
    AssocTestContext *ctx,
    const gchar *object_path,
    const gchar *iface_name,
    const gchar *prop_name,
    GVariant *prop_value)
{
    GDBusObjectSkeleton *obj_skel = g_dbus_object_skeleton_new(object_path);

    GDBusInterfaceInfo *info = create_iface_with_property(iface_name, prop_name,
                                                          g_variant_get_type_string(prop_value));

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

void assoc_test_unexport_object(AssocTestContext *ctx,
                                const gchar *object_path)
{
    g_dbus_object_manager_server_unexport(ctx->obj_manager, object_path);
    g_print("Unexported %s\n", object_path);
}

void assoc_test_update_assoc_property(
    AssocTestContext *ctx,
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
