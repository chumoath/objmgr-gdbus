#ifndef OBJMGR_MAPPER_BUS_H
#define OBJMGR_MAPPER_BUS_H

#include "types.h"
#include <gio/gio.h>

typedef struct {
    GDBusConnection *connection;
    GMainLoop *loop;
    InterfaceMapType *iface_map;
    GHashTable *name_owners;
    AssociationMaps *assoc_maps;
    GHashTable *assoc_reg_ids;
    guint name_owner_changed_id;
    guint interfaces_added_id;
    guint interfaces_removed_id;
    guint assoc_changed_id;
    guint bus_name_id;
    guint reg_id;
    GObject *skeleton;
    GBusType bus_type;
} MapperContext;

MapperContext *mapper_context_new(GBusType bus_type);
void mapper_context_free(MapperContext *ctx);

gboolean mapper_bus_acquire(MapperContext *ctx, GError **error);
void mapper_bus_subscribe_signals(MapperContext *ctx);
void mapper_bus_start_introspection(MapperContext *ctx);

void send_introspection_complete_signal(GDBusConnection *connection,
                                        const gchar *process_name);

void start_new_introspect(MapperContext *ctx, const gchar *process_name);

void mapper_register_assoc_object(MapperContext *ctx, const gchar *assoc_path);
void mapper_unregister_assoc_object(MapperContext *ctx, const gchar *assoc_path);

#endif
