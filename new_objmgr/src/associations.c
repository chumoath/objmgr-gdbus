#include "associations.h"
#include "path_util.h"
#include "types.h"
#include <string.h>

void update_endpoints_on_dbus(const gchar *assoc_path,
                              AssociationMaps *assoc_maps,
                              GDBusConnection *connection)
{
    AssocIfaceEntry *entry = g_hash_table_lookup(assoc_maps->ifaces, assoc_path);
    if (!entry)
        return;

    if (connection && entry->endpoints->len > 0)
    {
        GError *error = NULL;
        GVariantBuilder builder;
        g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));
        for (guint i = 0; i < entry->endpoints->len; i++)
        {
            g_variant_builder_add(&builder, "s",
                                  (const gchar *)g_ptr_array_index(entry->endpoints, i));
        }
        GVariant *endpoints_var = g_variant_builder_end(&builder);

        GVariantBuilder changed_props;
        g_variant_builder_init(&changed_props, G_VARIANT_TYPE("a{sv}"));
        g_variant_builder_add(&changed_props, "{sv}", "endpoints",
                              g_variant_new_variant(endpoints_var));

        g_dbus_connection_emit_signal(
            connection, NULL, assoc_path,
            "org.freedesktop.DBus.Properties", "PropertiesChanged",
            g_variant_new("(sa{sv}as)", XYZ_ASSOCIATION_INTERFACE,
                          &changed_props, NULL),
            &error);
        if (error)
        {
            g_printerr("Failed to emit PropertiesChanged: %s\n",
                       error->message);
            g_clear_error(&error);
        }
    }

    if (entry->endpoints->len == 0)
    {
        g_hash_table_remove(assoc_maps->ifaces, assoc_path);
        if (assoc_maps->mapper_ctx && assoc_maps->unregister_assoc_cb)
            assoc_maps->unregister_assoc_cb(assoc_maps->mapper_ctx, assoc_path);
    }
}

void remove_association(const gchar *source_path, const gchar *owner,
                        AssociationMaps *assoc_maps,
                        GDBusConnection *connection)
{
    GHashTable *service_map = g_hash_table_lookup(assoc_maps->owners, source_path);
    if (!service_map)
        return;

    GHashTable *assoc_paths = g_hash_table_lookup(service_map, owner);
    if (!assoc_paths)
        return;

    GHashTableIter assoc_iter;
    gpointer assoc_key, assoc_value;
    g_hash_table_iter_init(&assoc_iter, assoc_paths);
    while (g_hash_table_iter_next(&assoc_iter, &assoc_key, &assoc_value))
    {
        const gchar *assoc_path = (const gchar *)assoc_key;
        GHashTable *endpoints_set = (GHashTable *)assoc_value;
        remove_association_endpoints(assoc_path, endpoints_set, assoc_maps,
                                     connection);
    }

    g_hash_table_remove(service_map, owner);
    if (g_hash_table_size(service_map) == 0)
        g_hash_table_remove(assoc_maps->owners, source_path);

    remove_from_pending_associations(source_path, owner, assoc_maps);
}

void remove_association_endpoints(const gchar *assoc_path,
                                  GHashTable *endpoints_to_remove,
                                  AssociationMaps *assoc_maps,
                                  GDBusConnection *connection)
{
    AssocIfaceEntry *entry = g_hash_table_lookup(assoc_maps->ifaces, assoc_path);
    if (!entry)
        return;

    GHashTableIter iter;
    gpointer key;
    g_hash_table_iter_init(&iter, endpoints_to_remove);
    while (g_hash_table_iter_next(&iter, &key, NULL))
    {
        const gchar *ep = (const gchar *)key;
        for (guint i = 0; i < entry->endpoints->len; i++)
        {
            if (strcmp((const gchar *)g_ptr_array_index(entry->endpoints, i),
                       ep) == 0)
            {
                g_ptr_array_remove_index_fast(entry->endpoints, i);
                break;
            }
        }
    }

    update_endpoints_on_dbus(assoc_path, assoc_maps, connection);
}

void association_changed(GPtrArray *associations, const gchar *path,
                         const gchar *owner, InterfaceMapType *iface_map,
                         AssociationMaps *assoc_maps,
                         GDBusConnection *connection)
{
    GHashTable *objects = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                                (GDestroyNotify)g_hash_table_unref);

    for (guint i = 0; i < associations->len; i++)
    {
        const Association *a = (const Association *)g_ptr_array_index(associations, i);
        if (!a->endpoint_path || a->endpoint_path[0] == '\0')
        {
            g_printerr("Found invalid association on path %s\n", path);
            continue;
        }

        if (!g_hash_table_contains(iface_map, a->endpoint_path))
        {
            add_pending_association(a->endpoint_path, a->reverse_type, path,
                                    a->forward_type, owner, assoc_maps);
            continue;
        }

        if (a->forward_type && a->forward_type[0] != '\0')
        {
            gchar *fwd_path = append_path_segment(path, a->forward_type);
            GHashTable *ep_set = g_hash_table_lookup(objects, fwd_path);
            if (!ep_set)
            {
                ep_set = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
                g_hash_table_insert(objects, g_strdup(fwd_path), ep_set);
            }
            g_hash_table_add(ep_set, g_strdup(a->endpoint_path));
            g_free(fwd_path);
        }

        if (a->reverse_type && a->reverse_type[0] != '\0')
        {
            gchar *rev_path = append_path_segment(a->endpoint_path, a->reverse_type);
            GHashTable *ep_set = g_hash_table_lookup(objects, rev_path);
            if (!ep_set)
            {
                ep_set = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
                g_hash_table_insert(objects, g_strdup(rev_path), ep_set);
            }
            g_hash_table_add(ep_set, g_strdup(path));
            g_free(rev_path);
        }
    }

    GHashTableIter obj_iter;
    gpointer obj_key, obj_value;
    g_hash_table_iter_init(&obj_iter, objects);
    while (g_hash_table_iter_next(&obj_iter, &obj_key, &obj_value))
    {
        const gchar *assoc_path = (const gchar *)obj_key;
        GHashTable *endpoint_paths = (GHashTable *)obj_value;

        AssocIfaceEntry *entry = g_hash_table_lookup(assoc_maps->ifaces, assoc_path);
        if (!entry)
        {
            entry = assoc_iface_entry_new();
            g_hash_table_insert(assoc_maps->ifaces, g_strdup(assoc_path), entry);
        }

        GHashTableIter ep_iter;
        gpointer ep_key;
        g_hash_table_iter_init(&ep_iter, endpoint_paths);
        while (g_hash_table_iter_next(&ep_iter, &ep_key, NULL))
        {
            const gchar *ep = (const gchar *)ep_key;
            gboolean found = FALSE;
            for (guint j = 0; j < entry->endpoints->len; j++)
            {
                if (strcmp((const gchar *)g_ptr_array_index(entry->endpoints, j),
                           ep) == 0)
                {
                    found = TRUE;
                    break;
                }
            }
            if (!found)
            {
                g_ptr_array_add(entry->endpoints, g_strdup(ep));
            }
        }

        update_endpoints_on_dbus(assoc_path, assoc_maps, connection);

        if (assoc_maps->mapper_ctx && assoc_maps->register_assoc_cb)
            assoc_maps->register_assoc_cb(assoc_maps->mapper_ctx, assoc_path);
    }

    if (g_hash_table_size(objects) > 0)
    {
        GHashTable *service_map = g_hash_table_lookup(assoc_maps->owners, path);
        if (service_map)
        {
            g_hash_table_insert(service_map, g_strdup(owner),
                                g_hash_table_ref(objects));
        }
        else
        {
            service_map = g_hash_table_new_full(g_str_hash, g_str_equal,
                                                g_free,
                                                (GDestroyNotify)g_hash_table_unref);
            g_hash_table_insert(service_map, g_strdup(owner),
                                g_hash_table_ref(objects));
            g_hash_table_insert(assoc_maps->owners, g_strdup(path), service_map);
        }
    }

    g_hash_table_unref(objects);
}

void add_pending_association(const gchar *object_path, const gchar *type,
                             const gchar *endpoint_path,
                             const gchar *endpoint_type, const gchar *owner,
                             AssociationMaps *assoc_maps)
{
    Association assoc;
    assoc.forward_type = g_strdup(type);
    assoc.reverse_type = g_strdup(endpoint_type);
    assoc.endpoint_path = g_strdup(endpoint_path);

    GPtrArray *ee_list = g_hash_table_lookup(assoc_maps->pending, object_path);
    if (!ee_list)
    {
        ee_list =
            g_ptr_array_new_with_free_func((GDestroyNotify)existing_endpoint_free);
        g_hash_table_insert(assoc_maps->pending, g_strdup(object_path), ee_list);
    }

    ExistingEndpoint *ee = existing_endpoint_new(owner, &assoc);
    g_ptr_array_add(ee_list, ee);

    association_free(&assoc);
}

void remove_from_pending_associations(const gchar *endpoint_path,
                                      const gchar *owner,
                                      AssociationMaps *assoc_maps)
{
    GList *keys = g_hash_table_get_keys(assoc_maps->pending);
    for (GList *l = keys; l != NULL; l = l->next)
    {
        const gchar *key = (const gchar *)l->data;
        GPtrArray *ee_list = g_hash_table_lookup(assoc_maps->pending, key);
        if (!ee_list)
            continue;

        for (gint i = (gint)ee_list->len - 1; i >= 0; i--)
        {
            ExistingEndpoint *ee =
                (ExistingEndpoint *)g_ptr_array_index(ee_list, i);
            if (strcmp(ee->assoc.endpoint_path, endpoint_path) == 0 &&
                strcmp(ee->owner, owner) == 0)
            {
                g_ptr_array_remove_index_fast(ee_list, i);
            }
        }

        if (ee_list->len == 0)
            g_hash_table_remove(assoc_maps->pending, key);
    }
    g_list_free(keys);
}

void add_single_association(const gchar *assoc_path, const gchar *endpoint,
                            const gchar *owner, const gchar *owner_path,
                            AssociationMaps *assoc_maps,
                            GDBusConnection *connection)
{
    AssocIfaceEntry *entry = g_hash_table_lookup(assoc_maps->ifaces, assoc_path);
    if (!entry)
    {
        entry = assoc_iface_entry_new();
        g_hash_table_insert(assoc_maps->ifaces, g_strdup(assoc_path), entry);
    }

    gboolean found = FALSE;
    for (guint i = 0; i < entry->endpoints->len; i++)
    {
        if (strcmp((const gchar *)g_ptr_array_index(entry->endpoints, i),
                   endpoint) == 0)
        {
            found = TRUE;
            break;
        }
    }
    if (!found)
    {
        g_ptr_array_add(entry->endpoints, g_strdup(endpoint));
    }

    update_endpoints_on_dbus(assoc_path, assoc_maps, connection);

    if (assoc_maps->mapper_ctx && assoc_maps->register_assoc_cb)
        assoc_maps->register_assoc_cb(assoc_maps->mapper_ctx, assoc_path);

    GHashTable *service_map = g_hash_table_lookup(assoc_maps->owners, owner_path);
    if (!service_map)
    {
        service_map = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                            (GDestroyNotify)g_hash_table_unref);
        g_hash_table_insert(assoc_maps->owners, g_strdup(owner_path), service_map);
    }

    GHashTable *assoc_paths = g_hash_table_lookup(service_map, owner);
    if (!assoc_paths)
    {
        assoc_paths = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                            (GDestroyNotify)g_hash_table_unref);
        g_hash_table_insert(service_map, g_strdup(owner), assoc_paths);
    }

    GHashTable *ep_set = g_hash_table_lookup(assoc_paths, assoc_path);
    if (!ep_set)
    {
        ep_set = g_hash_table_new(g_str_hash, g_str_equal);
        g_hash_table_insert(assoc_paths, g_strdup(assoc_path), ep_set);
    }
    g_hash_table_add(ep_set, (gpointer)endpoint);
}

void check_if_pending_association(const gchar *object_path,
                                  InterfaceMapType *iface_map,
                                  AssociationMaps *assoc_maps,
                                  GDBusConnection *connection)
{
    GPtrArray *ee_list = g_hash_table_lookup(assoc_maps->pending, object_path);
    if (!ee_list)
        return;

    if (!g_hash_table_contains(iface_map, object_path))
        return;

    for (gint i = (gint)ee_list->len - 1; i >= 0; i--)
    {
        ExistingEndpoint *ee =
            (ExistingEndpoint *)g_ptr_array_index(ee_list, i);

        if (!g_hash_table_contains(iface_map, ee->assoc.endpoint_path))
            continue;

        const gchar *owner_path = ee->assoc.endpoint_path;
        const gchar *owner = ee->owner;

        gchar *fwd_path = append_path_segment(object_path, ee->assoc.forward_type);
        add_single_association(fwd_path, owner_path, owner, owner_path,
                               assoc_maps, connection);
        g_free(fwd_path);

        gchar *rev_path = append_path_segment(owner_path, ee->assoc.reverse_type);
        add_single_association(rev_path, object_path, owner, owner_path,
                               assoc_maps, connection);
        g_free(rev_path);

        g_ptr_array_remove_index_fast(ee_list, i);
    }

    if (ee_list->len == 0)
        g_hash_table_remove(assoc_maps->pending, object_path);
}

void find_associations(const gchar *endpoint_path, AssociationMaps *assoc_maps,
                       GPtrArray *results)
{
    GHashTableIter src_iter;
    gpointer src_key, src_value;
    g_hash_table_iter_init(&src_iter, assoc_maps->owners);
    while (g_hash_table_iter_next(&src_iter, &src_key, &src_value))
    {
        GHashTable *service_map = (GHashTable *)src_value;

        GHashTableIter svc_iter;
        gpointer svc_key, svc_value;
        g_hash_table_iter_init(&svc_iter, service_map);
        while (g_hash_table_iter_next(&svc_iter, &svc_key, &svc_value))
        {
            GHashTable *assoc_paths = (GHashTable *)svc_value;

            GHashTableIter ap_iter;
            gpointer ap_key, ap_value;
            g_hash_table_iter_init(&ap_iter, assoc_paths);
            while (g_hash_table_iter_next(&ap_iter, &ap_key, &ap_value))
            {
                const gchar *assoc_path = (const gchar *)ap_key;
                GHashTable *endpoints = (GHashTable *)ap_value;

                if (g_hash_table_contains(endpoints, endpoint_path))
                {
                    gchar *pos = strrchr(assoc_path, '/');
                    if (pos)
                    {
                        gchar *other_path = g_strndup(assoc_path, pos - assoc_path);
                        gchar *other_type = g_strdup(pos + 1);

                        gchar *ep_prefix = g_strconcat(endpoint_path, "/", NULL);
                        gchar *search_path = other_path;

                        GHashTableIter ap2_iter;
                        gpointer ap2_key, ap2_value;
                        g_hash_table_iter_init(&ap2_iter, assoc_paths);
                        while (g_hash_table_iter_next(&ap2_iter, &ap2_key,
                                                      &ap2_value))
                        {
                            const gchar *a2_path = (const gchar *)ap2_key;
                            GHashTable *a2_endpoints = (GHashTable *)ap2_value;

                            if (g_str_has_prefix(a2_path, ep_prefix) &&
                                g_hash_table_contains(a2_endpoints, search_path))
                            {
                                gchar *pos2 = strrchr(a2_path, '/');
                                gchar *this_type = g_strdup(pos2 + 1);

                                Association *result = g_new0(Association, 1);
                                result->forward_type = this_type;
                                result->reverse_type = other_type;
                                result->endpoint_path = other_path;
                                g_ptr_array_add(results, result);
                            }
                        }
                        g_free(ep_prefix);
                        g_free(search_path);
                    }
                }
            }
        }
    }
}

void move_association_to_pending(const gchar *endpoint_path,
                                 AssociationMaps *assoc_maps,
                                 GDBusConnection *connection)
{
    GPtrArray *assoc_data = g_ptr_array_new_with_free_func(
        (GDestroyNotify)association_free);

    find_associations(endpoint_path, assoc_maps, assoc_data);

    for (guint i = 0; i < assoc_data->len; i++)
    {
        Association *a = (Association *)g_ptr_array_index(assoc_data, i);

        add_pending_association(endpoint_path, a->forward_type,
                                a->endpoint_path, a->reverse_type,
                                "", assoc_maps);

        gchar *fwd_path = append_path_segment(endpoint_path, a->forward_type);
        AssocIfaceEntry *fwd_entry =
            g_hash_table_lookup(assoc_maps->ifaces, fwd_path);
        if (fwd_entry)
        {
            for (guint j = 0; j < fwd_entry->endpoints->len; j++)
            {
                if (strcmp((const gchar *)g_ptr_array_index(fwd_entry->endpoints, j),
                           a->endpoint_path) == 0)
                {
                    g_ptr_array_remove_index_fast(fwd_entry->endpoints, j);
                    break;
                }
            }
            update_endpoints_on_dbus(fwd_path, assoc_maps, connection);
        }
        g_free(fwd_path);

        gchar *rev_path = append_path_segment(a->endpoint_path, a->reverse_type);
        AssocIfaceEntry *rev_entry =
            g_hash_table_lookup(assoc_maps->ifaces, rev_path);
        if (rev_entry)
        {
            for (guint j = 0; j < rev_entry->endpoints->len; j++)
            {
                if (strcmp((const gchar *)g_ptr_array_index(rev_entry->endpoints, j),
                           endpoint_path) == 0)
                {
                    g_ptr_array_remove_index_fast(rev_entry->endpoints, j);
                    break;
                }
            }
            update_endpoints_on_dbus(rev_path, assoc_maps, connection);
        }
        g_free(rev_path);
    }

    g_ptr_array_unref(assoc_data);
}
