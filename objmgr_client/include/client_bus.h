#ifndef OBJMGR_CLIENT_BUS_H
#define OBJMGR_CLIENT_BUS_H

#include <gio/gio.h>

#define ASSOC_DEFS_IFACE "xyz.openbmc_project.Association.Definitions"
#define ASSOC_DEFS_PROP "Associations"

typedef struct {
    GDBusConnection *connection;
    GDBusObjectManagerServer *obj_manager;
    GMainLoop *loop;
    guint bus_name_id;
    GBusType bus_type;
    gchar *service_name;
    GCallback on_ready_cb;
    gpointer on_ready_data;
} ClientContext;

ClientContext *client_context_new(GBusType bus_type, const gchar *service_name);
void client_context_free(ClientContext *ctx);

gboolean client_bus_acquire(ClientContext *ctx, GError **error);

guint client_export_object(ClientContext *ctx, const gchar *object_path,
                           const gchar *iface_name,
                           GVariant *properties);

guint client_export_object_with_props(ClientContext *ctx,
                                      const gchar *object_path,
                                      const gchar *iface_name,
                                      const gchar *prop_name,
                                      GVariant *prop_value);

void client_unexport_object(ClientContext *ctx, const gchar *object_path);

void client_add_interface(ClientContext *ctx, const gchar *object_path,
                           const gchar *iface_name,
                           GVariant *properties);

void client_add_interface_with_props(ClientContext *ctx,
                                     const gchar *object_path,
                                     const gchar *iface_name,
                                     const gchar *prop_name,
                                     GVariant *prop_value);

void client_remove_interface(ClientContext *ctx, const gchar *object_path,
                              const gchar *iface_name);

guint client_export_association_defs(ClientContext *ctx,
                                     const gchar *object_path,
                                     const gchar *forward_type,
                                     const gchar *reverse_type,
                                     const gchar *endpoint_path);

guint client_export_association_defs_multi(ClientContext *ctx,
                                           const gchar *object_path,
                                           const gchar **forward_types,
                                           const gchar **reverse_types,
                                           const gchar **endpoint_paths,
                                           gsize count);

void client_update_property(ClientContext *ctx,
                            const gchar *object_path,
                            const gchar *iface_name,
                            const gchar *prop_name,
                            GVariant *prop_value);

void suppress_glib_refcount_warnings(void);

GDBusInterfaceSkeleton *simple_iface_skeleton_new(const gchar *iface_name);

#endif
