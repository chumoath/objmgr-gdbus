#include "types.h"
#include <string.h>

InterfaceNames *interface_names_new(void)
{
    return g_hash_table_new_full(g_str_hash, g_str_equal, g_free, NULL);
}

void interface_names_free(InterfaceNames *set)
{
    if (set)
        g_hash_table_unref(set);
}

InterfaceNames *interface_names_copy(const InterfaceNames *src)
{
    if (!src)
        return NULL;
    InterfaceNames *dst = interface_names_new();
    GHashTableIter iter;
    gpointer key;
    g_hash_table_iter_init(&iter, (GHashTable *)src);
    while (g_hash_table_iter_next(&iter, &key, NULL))
    {
        g_hash_table_add(dst, g_strdup((const gchar *)key));
    }
    return dst;
}

ConnectionNames *connection_names_new(void)
{
    return g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                 (GDestroyNotify)connection_names_free);
}

void connection_names_free(ConnectionNames *map)
{
    if (map)
        g_hash_table_unref(map);
}

InterfaceMapType *interface_map_new(void)
{
    return g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                 (GDestroyNotify)connection_names_free);
}

void interface_map_free(InterfaceMapType *map)
{
    if (map)
        g_hash_table_unref(map);
}

Association association_copy(const Association *src)
{
    Association dst;
    dst.forward_type = g_strdup(src->forward_type);
    dst.reverse_type = g_strdup(src->reverse_type);
    dst.endpoint_path = g_strdup(src->endpoint_path);
    return dst;
}

void association_free(Association *assoc)
{
    if (!assoc)
        return;
    g_free(assoc->forward_type);
    g_free(assoc->reverse_type);
    g_free(assoc->endpoint_path);
}

ExistingEndpoint *existing_endpoint_new(const gchar *owner,
                                       const Association *assoc)
{
    ExistingEndpoint *ee = g_new0(ExistingEndpoint, 1);
    ee->owner = g_strdup(owner);
    ee->assoc = association_copy(assoc);
    return ee;
}

void existing_endpoint_free(ExistingEndpoint *ee)
{
    if (!ee)
        return;
    g_free(ee->owner);
    association_free(&ee->assoc);
    g_free(ee);
}

AssocIfaceEntry *assoc_iface_entry_new(void)
{
    AssocIfaceEntry *entry = g_new0(AssocIfaceEntry, 1);
    entry->endpoints = g_ptr_array_new_with_free_func(g_free);
    return entry;
}

static void assoc_iface_entry_free_internal(AssocIfaceEntry *entry)
{
    if (!entry)
        return;
    if (entry->endpoints)
        g_ptr_array_unref(entry->endpoints);
    g_free(entry);
}

AssociationMaps *association_maps_new(void)
{
    AssociationMaps *maps = g_new0(AssociationMaps, 1);
    maps->ifaces = g_hash_table_new_full(g_str_hash, g_str_equal, g_free,
                                         (GDestroyNotify)assoc_iface_entry_free_internal);
    maps->owners = g_hash_table_new_full(
        g_str_hash, g_str_equal, g_free,
        (GDestroyNotify)g_hash_table_unref);
    maps->pending = g_hash_table_new_full(
        g_str_hash, g_str_equal, g_free,
        (GDestroyNotify)g_ptr_array_unref);
    return maps;
}

void association_maps_free(AssociationMaps *maps)
{
    if (!maps)
        return;
    if (maps->ifaces)
        g_hash_table_unref(maps->ifaces);
    if (maps->owners)
        g_hash_table_unref(maps->owners);
    if (maps->pending)
        g_hash_table_unref(maps->pending);
    g_free(maps);
}
