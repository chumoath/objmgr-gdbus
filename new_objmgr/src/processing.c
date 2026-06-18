#include "processing.h"
#include "associations.h"
#include "types.h"
#include <string.h>

gboolean get_well_known(GHashTable *owners, const gchar *request,
                        gchar **well_known)
{
    if (!request || !request[0])
        return FALSE;

    if (request[0] != ':')
    {
        *well_known = g_strdup(request);
        return TRUE;
    }

    const gchar *found = g_hash_table_lookup(owners, request);
    if (!found)
        return FALSE;

    *well_known = g_strdup(found);
    return TRUE;
}

gboolean need_to_introspect(const gchar *process_name)
{
    if (!process_name || !process_name[0])
        return FALSE;
    if (process_name[0] == ':')
        return FALSE;
    if (g_str_has_prefix(process_name, "org.freedesktop"))
        return FALSE;
    return TRUE;
}

void process_name_change_delete(GHashTable *name_owners,
                                const gchar *well_known,
                                const gchar *old_owner,
                                InterfaceMapType *iface_map,
                                AssociationMaps *assoc_maps,
                                GDBusConnection *connection)
{
    if (old_owner && old_owner[0] == ':')
    {
        g_hash_table_remove(name_owners, old_owner);
    }

    GList *paths = g_hash_table_get_keys(iface_map);
    GList *l;
    for (l = paths; l != NULL; l = l->next)
    {
        const gchar *path = (const gchar *)l->data;
        ConnectionNames *conn_map = g_hash_table_lookup(iface_map, path);
        if (!conn_map)
            continue;

        InterfaceNames *ifaces = g_hash_table_lookup(conn_map, well_known);
        if (ifaces)
        {
            if (g_hash_table_contains(ifaces, ASSOC_DEFS_INTERFACE))
            {
                remove_association(path, well_known, assoc_maps, connection);
            }

            if (g_hash_table_size(conn_map) == 2 &&
                g_hash_table_contains(conn_map, MAPPER_SERVICE_NAME))
            {
                move_association_to_pending(path, assoc_maps, connection);
            }
        }

        g_hash_table_remove(conn_map, well_known);

        if (g_hash_table_size(conn_map) == 0)
        {
            g_hash_table_remove(iface_map, path);
        }
    }
    g_list_free(paths);
}

void process_interface_added(InterfaceMapType *iface_map,
                             const gchar *obj_path,
                             GVariant *interfaces_added,
                             const gchar *well_known,
                             AssociationMaps *assoc_maps,
                             GDBusConnection *connection)
{
    ConnectionNames *conn_map = g_hash_table_lookup(iface_map, obj_path);
    if (!conn_map)
    {
        conn_map = connection_names_new();
        g_hash_table_insert(iface_map, g_strdup(obj_path), conn_map);
    }

    InterfaceNames *iface_set = g_hash_table_lookup(conn_map, well_known);
    if (!iface_set)
    {
        iface_set = interface_names_new();
        g_hash_table_insert(conn_map, g_strdup(well_known), iface_set);
    }

    GVariantIter iface_iter;
    const gchar *iface_name;
    GVariant *props;
    g_variant_iter_init(&iface_iter, interfaces_added);
    while (g_variant_iter_next(&iface_iter, "{&s@a{sv}}", &iface_name, &props))
    {
        g_hash_table_add(iface_set, g_strdup(iface_name));

        if (strcmp(iface_name, ASSOC_DEFS_INTERFACE) == 0)
        {
            GVariant *assoc_var =
                g_variant_lookup_value(props, ASSOC_DEFS_PROPERTY, NULL);
            if (assoc_var)
            {
                GPtrArray *associations = g_ptr_array_new_with_free_func(
                    (GDestroyNotify)association_free);

                GVariantIter assoc_iter;
                GVariant *assoc_tuple;
                g_variant_iter_init(&assoc_iter, assoc_var);
                while ((assoc_tuple = g_variant_iter_next_value(&assoc_iter)))
                {
                    Association *a = g_new0(Association, 1);
                    g_variant_get(assoc_tuple, "(sss)", &a->forward_type,
                                  &a->reverse_type, &a->endpoint_path);
                    g_ptr_array_add(associations, a);
                    g_variant_unref(assoc_tuple);
                }

                association_changed(associations, obj_path, well_known,
                                    iface_map, assoc_maps, connection);

                g_ptr_array_unref(associations);
                g_variant_unref(assoc_var);
            }
        }
        g_variant_unref(props);
    }

    gchar *parent = g_strdup(obj_path);
    while (TRUE)
    {
        gchar *pos = strrchr(parent, '/');
        if (!pos || pos == parent)
            break;
        *pos = '\0';

        ConnectionNames *parent_conn =
            g_hash_table_lookup(iface_map, parent);
        if (!parent_conn)
        {
            parent_conn = connection_names_new();
            g_hash_table_insert(iface_map, g_strdup(parent), parent_conn);

            InterfaceNames *parent_ifaces = interface_names_new();
            g_hash_table_insert(parent_conn, g_strdup(well_known),
                                parent_ifaces);
        }
        else
        {
            if (g_hash_table_contains(parent_conn, well_known))
                break;

            InterfaceNames *parent_ifaces = interface_names_new();
            g_hash_table_insert(parent_conn, g_strdup(well_known),
                                parent_ifaces);
        }
    }
    g_free(parent);

    check_if_pending_association(obj_path, iface_map, assoc_maps, connection);
}

void process_interface_removed(InterfaceMapType *iface_map,
                               G_GNUC_UNUSED GHashTable *name_owners,
                               const gchar *obj_path,
                               gchar **interfaces_removed,
                               gsize interfaces_len,
                               const gchar *sender,
                               AssociationMaps *assoc_maps,
                               GDBusConnection *connection)
{
    ConnectionNames *conn_map = g_hash_table_lookup(iface_map, obj_path);
    if (!conn_map)
        return;

    for (gsize i = 0; i < interfaces_len; i++)
    {
        const gchar *iface = interfaces_removed[i];
        InterfaceNames *iface_set = g_hash_table_lookup(conn_map, sender);
        if (!iface_set)
            continue;

        if (strcmp(iface, ASSOC_DEFS_INTERFACE) == 0)
        {
            remove_association(obj_path, sender, assoc_maps, connection);
        }

        g_hash_table_remove(iface_set, iface);

        if (g_hash_table_size(iface_set) == 0)
        {
            g_hash_table_remove(conn_map, sender);

            if (g_hash_table_size(conn_map) == 1 &&
                g_hash_table_contains(conn_map, MAPPER_SERVICE_NAME))
            {
                move_association_to_pending(obj_path, assoc_maps, connection);
            }
        }
    }

    if (g_hash_table_size(conn_map) == 0)
    {
        g_hash_table_remove(iface_map, obj_path);
    }

    remove_unneeded_parents(obj_path, sender, iface_map);
}

void remove_unneeded_parents(const gchar *object_path, const gchar *owner,
                             InterfaceMapType *iface_map)
{
    gchar *parent = g_strdup(object_path);

    while (TRUE)
    {
        gchar *pos = strrchr(parent, '/');
        if (!pos || pos == parent)
            break;
        *pos = '\0';

        ConnectionNames *parent_conn = g_hash_table_lookup(iface_map, parent);
        if (!parent_conn)
            break;

        InterfaceNames *parent_ifaces =
            g_hash_table_lookup(parent_conn, owner);
        if (!parent_ifaces)
            break;

        if (g_hash_table_size(parent_ifaces) != 3)
            break;

        gchar *child_prefix = g_strconcat(parent, "/", NULL);

        gboolean has_child = FALSE;
        GHashTableIter iter;
        gpointer key;
        g_hash_table_iter_init(&iter, iface_map);
        while (g_hash_table_iter_next(&iter, &key, NULL))
        {
            const gchar *p = (const gchar *)key;
            if (g_str_has_prefix(p, child_prefix))
            {
                ConnectionNames *cm = g_hash_table_lookup(iface_map, p);
                if (cm && g_hash_table_contains(cm, owner))
                {
                    has_child = TRUE;
                    break;
                }
            }
        }
        g_free(child_prefix);

        if (!has_child)
        {
            g_hash_table_remove(parent_conn, owner);
            if (g_hash_table_size(parent_conn) == 0)
                g_hash_table_remove(iface_map, parent);
        }
        else
        {
            break;
        }
    }
    g_free(parent);
}
