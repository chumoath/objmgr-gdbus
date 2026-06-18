#ifndef OBJMGR_HANDLER_H
#define OBJMGR_HANDLER_H

#include "types.h"
#include <glib.h>

GVariant *handle_get_object(InterfaceMapType *iface_map,
                            const gchar *path, gchar **interfaces,
                            gsize interfaces_len, GError **error);

GVariant *handle_get_sub_tree(InterfaceMapType *iface_map,
                              const gchar *path, gint32 depth,
                              gchar **interfaces, gsize interfaces_len,
                              GError **error);

GVariant *handle_get_sub_tree_paths(InterfaceMapType *iface_map,
                                    const gchar *path, gint32 depth,
                                    gchar **interfaces, gsize interfaces_len,
                                    GError **error);

GVariant *handle_get_ancestors(InterfaceMapType *iface_map,
                               const gchar *path, gchar **interfaces,
                               gsize interfaces_len, GError **error);

GVariant *handle_get_associated_sub_tree(InterfaceMapType *iface_map,
                                         AssociationMaps *assoc_maps,
                                         const gchar *assoc_path,
                                         const gchar *path, gint32 depth,
                                         gchar **interfaces,
                                         gsize interfaces_len, GError **error);

GVariant *handle_get_associated_sub_tree_paths(InterfaceMapType *iface_map,
                                               AssociationMaps *assoc_maps,
                                               const gchar *assoc_path,
                                               const gchar *path, gint32 depth,
                                               gchar **interfaces,
                                               gsize interfaces_len,
                                               GError **error);

GVariant *handle_get_associated_sub_tree_by_id(
    InterfaceMapType *iface_map, AssociationMaps *assoc_maps,
    const gchar *id, const gchar *object_path, gchar **subtree_interfaces,
    gsize subtree_interfaces_len, const gchar *association,
    gchar **endpoint_interfaces, gsize endpoint_interfaces_len,
    GError **error);

GVariant *handle_get_associated_sub_tree_paths_by_id(
    InterfaceMapType *iface_map, AssociationMaps *assoc_maps,
    const gchar *id, const gchar *object_path, gchar **subtree_interfaces,
    gsize subtree_interfaces_len, const gchar *association,
    gchar **endpoint_interfaces, gsize endpoint_interfaces_len,
    GError **error);

#endif
