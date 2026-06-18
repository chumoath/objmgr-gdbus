#ifndef OBJMGR_ASSOC_TEST_H
#define OBJMGR_ASSOC_TEST_H

#include <gio/gio.h>

typedef struct {
    GDBusConnection *connection;
    GDBusObjectManagerServer *obj_manager;
    GMainLoop *loop;
    guint bus_name_id;
    GBusType bus_type;
    gchar *service_name;
} AssocTestContext;

AssocTestContext *assoc_test_context_new(GBusType bus_type,
                                          const gchar *service_name,
                                          const gchar *base_path);
void assoc_test_context_free(AssocTestContext *ctx);

gboolean assoc_test_bus_acquire(AssocTestContext *ctx, GError **error);

guint assoc_test_export_object_with_assoc(
    AssocTestContext *ctx,
    const gchar *object_path,
    const gchar *iface_name,
    const gchar *prop_name,
    GVariant *prop_value);

void assoc_test_unexport_object(AssocTestContext *ctx,
                                const gchar *object_path);

void assoc_test_update_assoc_property(
    AssocTestContext *ctx,
    const gchar *object_path,
    const gchar *iface_name,
    const gchar *prop_name,
    GVariant *prop_value);

#endif
