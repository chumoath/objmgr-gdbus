#ifndef OBJMGR_PROCESSING_H
#define OBJMGR_PROCESSING_H

#include "types.h"
#include <gio/gio.h>

gboolean get_well_known(GHashTable *owners, const gchar *request,
                        gchar **well_known);

gboolean need_to_introspect(const gchar *process_name);

void process_name_change_delete(GHashTable *name_owners,
                                const gchar *well_known,
                                const gchar *old_owner,
                                InterfaceMapType *iface_map,
                                AssociationMaps *assoc_maps,
                                GDBusConnection *connection);

void process_interface_added(InterfaceMapType *iface_map,
                             const gchar *obj_path,
                             GVariant *interfaces_added,
                             const gchar *well_known,
                             AssociationMaps *assoc_maps,
                             GDBusConnection *connection);

void process_interface_removed(InterfaceMapType *iface_map,
                               GHashTable *name_owners,
                               const gchar *obj_path,
                               gchar **interfaces_removed,
                               gsize interfaces_len,
                               const gchar *sender,
                               AssociationMaps *assoc_maps,
                               GDBusConnection *connection);

void remove_unneeded_parents(const gchar *object_path, const gchar *owner,
                             InterfaceMapType *iface_map);

#endif
