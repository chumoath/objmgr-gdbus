#include "handler.h"
#include "path_util.h"
#include "types.h"
#include <gio/gio.h>
#include <string.h>

static gint cmp_strings(gconstpointer a, gconstpointer b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

static gchar **sort_interfaces(gchar **interfaces, gsize len)
{
    gchar **sorted = g_new0(gchar *, len + 1);
    for (gsize i = 0; i < len; i++)
        sorted[i] = g_strdup(interfaces[i]);
    sorted[len] = NULL;
    qsort(sorted, len, sizeof(gchar *), cmp_strings);
    return sorted;
}

static gboolean has_interface_intersection(gchar **sorted_interfaces,
                                           gsize interfaces_len,
                                           InterfaceNames *iface_set)
{
    if (interfaces_len == 0)
        return TRUE;
    for (gsize i = 0; i < interfaces_len; i++)
    {
        if (g_hash_table_contains(iface_set, sorted_interfaces[i]))
            return TRUE;
    }
    return FALSE;
}

static GVariant *build_connection_names_variant(ConnectionNames *conn_map)
{
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sas}"));

    GHashTableIter iter;
    gpointer key, value;
    g_hash_table_iter_init(&iter, conn_map);
    while (g_hash_table_iter_next(&iter, &key, &value))
    {
        const gchar *service = (const gchar *)key;
        InterfaceNames *ifaces = (InterfaceNames *)value;

        GVariantBuilder iface_builder;
        g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("as"));

        GHashTableIter iface_iter;
        gpointer iface_key;
        g_hash_table_iter_init(&iface_iter, ifaces);
        while (g_hash_table_iter_next(&iface_iter, &iface_key, NULL))
        {
            g_variant_builder_add(&iface_builder, "s", (const gchar *)iface_key);
        }

        g_variant_builder_add(&builder, "{sas}", service, &iface_builder);
    }
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_object(InterfaceMapType *iface_map, const gchar *path,
                            gchar **interfaces, gsize interfaces_len,
                            GError **error)
{
    gchar **sorted = sort_interfaces(interfaces, interfaces_len);

    ConnectionNames *conn_map = g_hash_table_lookup(iface_map, path);
    if (!conn_map)
    {
        g_strfreev(sorted);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "Path not found: %s", path);
        return NULL;
    }

    if (interfaces_len == 0)
    {
        GVariant *result = build_connection_names_variant(conn_map);
        g_strfreev(sorted);
        return result;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sas}"));
    gint count = 0;

    GHashTableIter iter;
    gpointer key, value;
    g_hash_table_iter_init(&iter, conn_map);
    while (g_hash_table_iter_next(&iter, &key, &value))
    {
        const gchar *service = (const gchar *)key;
        InterfaceNames *iface_set = (InterfaceNames *)value;

        if (!has_interface_intersection(sorted, interfaces_len, iface_set))
            continue;

        GVariantBuilder iface_builder;
        g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("as"));

        GHashTableIter iface_iter;
        gpointer iface_key;
        g_hash_table_iter_init(&iface_iter, iface_set);
        while (g_hash_table_iter_next(&iface_iter, &iface_key, NULL))
        {
            g_variant_builder_add(&iface_builder, "s", (const gchar *)iface_key);
        }

        g_variant_builder_add(&builder, "{sas}", service, &iface_builder);
        count++;
    }

    g_strfreev(sorted);

    if (count == 0)
    {
        g_variant_builder_clear(&builder);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "No matching interfaces found at path: %s", path);
        return NULL;
    }
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_sub_tree(InterfaceMapType *iface_map, const gchar *path,
                              gint32 depth, gchar **interfaces,
                              gsize interfaces_len, GError **error)
{
    if (depth <= 0)
        depth = G_MAXINT32;

    gchar **sorted = sort_interfaces(interfaces, interfaces_len);

    gchar *req_path = g_strdup(path);
    if (!g_str_has_suffix(req_path, "/"))
    {
        gchar *tmp = g_strconcat(req_path, "/", NULL);
        g_free(req_path);
        req_path = tmp;
    }
    gchar *req_stripped = path_strip_trailing_slash(req_path);

    if (strlen(req_stripped) > 0 &&
        !g_hash_table_contains(iface_map, req_stripped))
    {
        g_free(req_path);
        g_free(req_stripped);
        g_strfreev(sorted);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "Path not found: %s", path);
        return NULL;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sas}}"));

    GHashTableIter path_iter;
    gpointer path_key, path_value;
    g_hash_table_iter_init(&path_iter, iface_map);
    while (g_hash_table_iter_next(&path_iter, &path_key, &path_value))
    {
        const gchar *this_path = (const gchar *)path_key;
        ConnectionNames *conn_map = (ConnectionNames *)path_value;

        if (strcmp(this_path, req_stripped) == 0)
            continue;

        if (!g_str_has_prefix(this_path, req_path))
            continue;

        gint this_depth = count_path_depth(this_path, req_stripped);
        if (this_depth > depth)
            continue;

        GVariantBuilder conn_builder;
        g_variant_builder_init(&conn_builder, G_VARIANT_TYPE("a{sas}"));
        gint conn_count = 0;

        GHashTableIter conn_iter;
        gpointer conn_key, conn_value;
        g_hash_table_iter_init(&conn_iter, conn_map);
        while (g_hash_table_iter_next(&conn_iter, &conn_key, &conn_value))
        {
            const gchar *service = (const gchar *)conn_key;
            InterfaceNames *iface_set = (InterfaceNames *)conn_value;

            if (interfaces_len > 0 &&
                !has_interface_intersection(sorted, interfaces_len, iface_set))
                continue;

            GVariantBuilder iface_builder;
            g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("as"));

            GHashTableIter iface_iter;
            gpointer iface_key;
            g_hash_table_iter_init(&iface_iter, iface_set);
            while (g_hash_table_iter_next(&iface_iter, &iface_key, NULL))
            {
                g_variant_builder_add(&iface_builder, "s",
                                      (const gchar *)iface_key);
            }

            g_variant_builder_add(&conn_builder, "{sas}", service,
                                  &iface_builder);
            conn_count++;
        }

        if (conn_count > 0)
            g_variant_builder_add(&builder, "{sa{sas}}", this_path,
                                  &conn_builder);
        else
            g_variant_builder_clear(&conn_builder);
    }

    g_free(req_path);
    g_free(req_stripped);
    g_strfreev(sorted);
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_sub_tree_paths(InterfaceMapType *iface_map,
                                    const gchar *path, gint32 depth,
                                    gchar **interfaces,
                                    gsize interfaces_len, GError **error)
{
    if (depth <= 0)
        depth = G_MAXINT32;

    gchar **sorted = sort_interfaces(interfaces, interfaces_len);

    gchar *req_path = g_strdup(path);
    if (!g_str_has_suffix(req_path, "/"))
    {
        gchar *tmp = g_strconcat(req_path, "/", NULL);
        g_free(req_path);
        req_path = tmp;
    }
    gchar *req_stripped = path_strip_trailing_slash(req_path);

    if (strlen(req_stripped) > 0 &&
        !g_hash_table_contains(iface_map, req_stripped))
    {
        g_free(req_path);
        g_free(req_stripped);
        g_strfreev(sorted);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "Path not found: %s", path);
        return NULL;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));

    GHashTableIter path_iter;
    gpointer path_key, path_value;
    g_hash_table_iter_init(&path_iter, iface_map);
    while (g_hash_table_iter_next(&path_iter, &path_key, &path_value))
    {
        const gchar *this_path = (const gchar *)path_key;
        ConnectionNames *conn_map = (ConnectionNames *)path_value;

        if (strcmp(this_path, req_stripped) == 0)
            continue;

        if (!g_str_has_prefix(this_path, req_path))
            continue;

        gint this_depth = count_path_depth(this_path, req_stripped);
        if (this_depth > depth)
            continue;

        if (interfaces_len == 0)
        {
            g_variant_builder_add(&builder, "s", this_path);
            continue;
        }

        gboolean add = FALSE;
        GHashTableIter conn_iter;
        gpointer conn_key, conn_value;
        g_hash_table_iter_init(&conn_iter, conn_map);
        while (g_hash_table_iter_next(&conn_iter, &conn_key, &conn_value))
        {
            InterfaceNames *iface_set = (InterfaceNames *)conn_value;
            if (has_interface_intersection(sorted, interfaces_len, iface_set))
            {
                add = TRUE;
                break;
            }
        }
        if (add)
            g_variant_builder_add(&builder, "s", this_path);
    }

    g_free(req_path);
    g_free(req_stripped);
    g_strfreev(sorted);
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_ancestors(InterfaceMapType *iface_map, const gchar *path,
                               gchar **interfaces, gsize interfaces_len,
                               GError **error)
{
    gchar **sorted = sort_interfaces(interfaces, interfaces_len);

    gchar *req_path = path_strip_trailing_slash(path);

    if (strlen(req_path) > 0 && !g_hash_table_contains(iface_map, req_path))
    {
        g_free(req_path);
        g_strfreev(sorted);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "Path not found: %s", path);
        return NULL;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sas}}"));

    GHashTableIter path_iter;
    gpointer path_key, path_value;
    g_hash_table_iter_init(&path_iter, iface_map);
    while (g_hash_table_iter_next(&path_iter, &path_key, &path_value))
    {
        const gchar *this_path = (const gchar *)path_key;
        ConnectionNames *conn_map = (ConnectionNames *)path_value;

        if (strcmp(this_path, req_path) == 0)
            continue;

        if (!g_str_has_prefix(req_path, this_path))
            continue;

        GVariantBuilder conn_builder;
        g_variant_builder_init(&conn_builder, G_VARIANT_TYPE("a{sas}"));
        gint conn_count = 0;

        GHashTableIter conn_iter;
        gpointer conn_key, conn_value;
        g_hash_table_iter_init(&conn_iter, conn_map);
        while (g_hash_table_iter_next(&conn_iter, &conn_key, &conn_value))
        {
            const gchar *service = (const gchar *)conn_key;
            InterfaceNames *iface_set = (InterfaceNames *)conn_value;

            if (interfaces_len > 0 &&
                !has_interface_intersection(sorted, interfaces_len, iface_set))
                continue;

            GVariantBuilder iface_builder;
            g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("as"));

            GHashTableIter iface_iter;
            gpointer iface_key;
            g_hash_table_iter_init(&iface_iter, iface_set);
            while (g_hash_table_iter_next(&iface_iter, &iface_key, NULL))
            {
                g_variant_builder_add(&iface_builder, "s",
                                      (const gchar *)iface_key);
            }

            g_variant_builder_add(&conn_builder, "{sas}", service,
                                  &iface_builder);
            conn_count++;
        }

        if (conn_count > 0)
            g_variant_builder_add(&builder, "{sa{sas}}", this_path,
                                  &conn_builder);
        else
            g_variant_builder_clear(&conn_builder);
    }

    g_free(req_path);
    g_strfreev(sorted);
    return g_variant_builder_end(&builder);
}

static GHashTable *get_association_endpoints_set(AssociationMaps *assoc_maps,
                                                  const gchar *assoc_path)
{
    AssocIfaceEntry *entry = g_hash_table_lookup(assoc_maps->ifaces, assoc_path);
    if (!entry)
        return NULL;

    GHashTable *set = g_hash_table_new(g_str_hash, g_str_equal);
    for (guint i = 0; i < entry->endpoints->len; i++)
    {
        g_hash_table_add(set, g_ptr_array_index(entry->endpoints, i));
    }
    return set;
}

GVariant *handle_get_associated_sub_tree(InterfaceMapType *iface_map,
                                         AssociationMaps *assoc_maps,
                                         const gchar *assoc_path,
                                         const gchar *path, gint32 depth,
                                         gchar **interfaces,
                                         gsize interfaces_len, GError **error)
{
    GHashTable *assoc_set = get_association_endpoints_set(assoc_maps, assoc_path);
    if (!assoc_set)
    {
        GVariantBuilder builder;
        g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sas}}"));
        return g_variant_builder_end(&builder);
    }

    GVariant *subtree =
        handle_get_sub_tree(iface_map, path, depth, interfaces,
                            interfaces_len, error);
    if (!subtree)
    {
        g_hash_table_unref(assoc_set);
        return NULL;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sas}}"));

    GVariantIter path_iter;
    const gchar *obj_path;
    GVariant *conn_variant;
    g_variant_iter_init(&path_iter, subtree);
    while (g_variant_iter_next(&path_iter, "{&s@a{sas}}", &obj_path,
                               &conn_variant))
    {
        if (g_hash_table_contains(assoc_set, obj_path))
        {
            g_variant_builder_add(&builder, "{s@a{sas}}", obj_path,
                                  conn_variant);
        }
        else
        {
            g_variant_unref(conn_variant);
        }
    }
    g_variant_unref(subtree);
    g_hash_table_unref(assoc_set);
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_associated_sub_tree_paths(InterfaceMapType *iface_map,
                                               AssociationMaps *assoc_maps,
                                               const gchar *assoc_path,
                                               const gchar *path, gint32 depth,
                                               gchar **interfaces,
                                               gsize interfaces_len,
                                               GError **error)
{
    GHashTable *assoc_set = get_association_endpoints_set(assoc_maps, assoc_path);
    if (!assoc_set)
    {
        GVariantBuilder builder;
        g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));
        return g_variant_builder_end(&builder);
    }

    GVariant *subtree_paths =
        handle_get_sub_tree_paths(iface_map, path, depth, interfaces,
                                  interfaces_len, error);
    if (!subtree_paths)
    {
        g_hash_table_unref(assoc_set);
        return NULL;
    }

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));

    GVariantIter iter;
    const gchar *obj_path;
    g_variant_iter_init(&iter, subtree_paths);
    while (g_variant_iter_next(&iter, "&s", &obj_path))
    {
        if (g_hash_table_contains(assoc_set, obj_path))
            g_variant_builder_add(&builder, "s", obj_path);
    }
    g_variant_unref(subtree_paths);
    g_hash_table_unref(assoc_set);
    return g_variant_builder_end(&builder);
}

static GVariant *get_sub_tree_paths_by_id(InterfaceMapType *iface_map,
                                          const gchar *id,
                                          const gchar *object_path,
                                          gchar **interfaces,
                                          gsize interfaces_len,
                                          GError **error)
{
    gchar **sorted = sort_interfaces(interfaces, interfaces_len);

    gchar *local_path = g_strdup(object_path);
    if (!g_str_has_suffix(local_path, "/"))
    {
        gchar *tmp = g_strconcat(local_path, "/", NULL);
        g_free(local_path);
        local_path = tmp;
    }
    gchar *path_stripped = path_strip_trailing_slash(local_path);

    if (strlen(path_stripped) > 0 &&
        !g_hash_table_contains(iface_map, path_stripped))
    {
        g_free(local_path);
        g_free(path_stripped);
        g_strfreev(sorted);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "Path not found: %s", object_path);
        return NULL;
    }

    gchar *id_suffix = g_strconcat("/", id, NULL);
    gboolean valid_id = FALSE;

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));

    GHashTableIter path_iter;
    gpointer path_key, path_value;
    g_hash_table_iter_init(&path_iter, iface_map);
    while (g_hash_table_iter_next(&path_iter, &path_key, &path_value))
    {
        const gchar *this_path = (const gchar *)path_key;
        ConnectionNames *conn_map = (ConnectionNames *)path_value;

        if (!g_str_has_suffix(this_path, id_suffix))
            continue;

        valid_id = TRUE;

        if (strcmp(this_path, path_stripped) == 0)
            continue;

        if (!g_str_has_prefix(this_path, local_path))
            continue;

        GHashTableIter conn_iter;
        gpointer conn_key, conn_value;
        g_hash_table_iter_init(&conn_iter, conn_map);
        while (g_hash_table_iter_next(&conn_iter, &conn_key, &conn_value))
        {
            InterfaceNames *iface_set = (InterfaceNames *)conn_value;
            if (has_interface_intersection(sorted, interfaces_len, iface_set))
            {
                g_variant_builder_add(&builder, "s", this_path);
                break;
            }
        }
    }

    g_free(local_path);
    g_free(path_stripped);
    g_free(id_suffix);
    g_strfreev(sorted);

    if (!valid_id)
    {
        g_variant_builder_clear(&builder);
        g_set_error(error, G_DBUS_ERROR, G_DBUS_ERROR_FAILED,
                    "No path found with id: %s", id);
        return NULL;
    }
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_associated_sub_tree_by_id(
    InterfaceMapType *iface_map, AssociationMaps *assoc_maps,
    const gchar *id, const gchar *object_path, gchar **subtree_interfaces,
    gsize subtree_interfaces_len, const gchar *association,
    gchar **endpoint_interfaces, gsize endpoint_interfaces_len,
    GError **error)
{
    GVariant *subtree_paths = get_sub_tree_paths_by_id(
        iface_map, id, object_path, subtree_interfaces,
        subtree_interfaces_len, error);
    if (!subtree_paths)
        return NULL;

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sas}}"));

    GVariantIter iter;
    const gchar *subtree_path;
    g_variant_iter_init(&iter, subtree_paths);
    while (g_variant_iter_next(&iter, "&s", &subtree_path))
    {
        gchar *assoc_path_str = append_path_segment(subtree_path, association);

        GVariant *assoc_subtree = handle_get_associated_sub_tree(
            iface_map, assoc_maps, assoc_path_str, object_path, 0,
            endpoint_interfaces, endpoint_interfaces_len, NULL);

        if (assoc_subtree)
        {
            GVariantIter sub_iter;
            const gchar *sub_path;
            GVariant *sub_conn;
            g_variant_iter_init(&sub_iter, assoc_subtree);
            while (g_variant_iter_next(&sub_iter, "{&s@a{sas}}", &sub_path,
                                       &sub_conn))
            {
                g_variant_builder_add(&builder, "{s@a{sas}}", sub_path,
                                      sub_conn);
            }
            g_variant_unref(assoc_subtree);
        }
        g_free(assoc_path_str);
    }
    g_variant_unref(subtree_paths);
    return g_variant_builder_end(&builder);
}

GVariant *handle_get_associated_sub_tree_paths_by_id(
    InterfaceMapType *iface_map, AssociationMaps *assoc_maps,
    const gchar *id, const gchar *object_path, gchar **subtree_interfaces,
    gsize subtree_interfaces_len, const gchar *association,
    gchar **endpoint_interfaces, gsize endpoint_interfaces_len,
    GError **error)
{
    GVariant *subtree_paths = get_sub_tree_paths_by_id(
        iface_map, id, object_path, subtree_interfaces,
        subtree_interfaces_len, error);
    if (!subtree_paths)
        return NULL;

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("as"));

    GVariantIter iter;
    const gchar *subtree_path;
    g_variant_iter_init(&iter, subtree_paths);
    while (g_variant_iter_next(&iter, "&s", &subtree_path))
    {
        gchar *assoc_path_str = append_path_segment(subtree_path, association);

        GVariant *assoc_paths = handle_get_associated_sub_tree_paths(
            iface_map, assoc_maps, assoc_path_str, object_path, 0,
            endpoint_interfaces, endpoint_interfaces_len, NULL);

        if (assoc_paths)
        {
            GVariantIter sub_iter;
            const gchar *sub_path;
            g_variant_iter_init(&sub_iter, assoc_paths);
            while (g_variant_iter_next(&sub_iter, "&s", &sub_path))
            {
                g_variant_builder_add(&builder, "s", sub_path);
            }
            g_variant_unref(assoc_paths);
        }
        g_free(assoc_path_str);
    }
    g_variant_unref(subtree_paths);
    return g_variant_builder_end(&builder);
}
