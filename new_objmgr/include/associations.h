#ifndef OBJMGR_ASSOCIATIONS_H
#define OBJMGR_ASSOCIATIONS_H

#include "types.h"
#include <gio/gio.h>

void remove_association(const gchar *source_path, const gchar *owner,
                        AssociationMaps *assoc_maps,
                        GDBusConnection *connection);

void remove_association_endpoints(const gchar *assoc_path,
                                  GHashTable *endpoints_to_remove,
                                  AssociationMaps *assoc_maps,
                                  GDBusConnection *connection);

void association_changed(GPtrArray *associations, const gchar *path,
                         const gchar *owner, InterfaceMapType *iface_map,
                         AssociationMaps *assoc_maps,
                         GDBusConnection *connection);

void add_pending_association(const gchar *object_path, const gchar *type,
                             const gchar *endpoint_path,
                             const gchar *endpoint_type, const gchar *owner,
                             AssociationMaps *assoc_maps);

void remove_from_pending_associations(const gchar *endpoint_path,
                                      const gchar *owner,
                                      AssociationMaps *assoc_maps);

void add_single_association(const gchar *assoc_path, const gchar *endpoint,
                            const gchar *owner, const gchar *owner_path,
                            AssociationMaps *assoc_maps,
                            GDBusConnection *connection);

void check_if_pending_association(const gchar *object_path,
                                  InterfaceMapType *iface_map,
                                  AssociationMaps *assoc_maps,
                                  GDBusConnection *connection);

void find_associations(const gchar *endpoint_path, AssociationMaps *assoc_maps,
                       GPtrArray *results);

void move_association_to_pending(const gchar *endpoint_path,
                                 AssociationMaps *assoc_maps,
                                 GDBusConnection *connection);

void update_endpoints_on_dbus(const gchar *assoc_path,
                              AssociationMaps *assoc_maps,
                              GDBusConnection *connection);

#endif
