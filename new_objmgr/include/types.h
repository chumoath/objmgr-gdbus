#ifndef OBJMGR_TYPES_H
#define OBJMGR_TYPES_H

#include <glib.h>

typedef GHashTable InterfaceNames;
typedef GHashTable ConnectionNames;
typedef GHashTable InterfaceMapType;

typedef struct {
    gchar *forward_type;
    gchar *reverse_type;
    gchar *endpoint_path;
} Association;

typedef struct {
    GPtrArray *endpoints;
} AssocIfaceEntry;

typedef struct {
    gchar *owner;
    Association assoc;
} ExistingEndpoint;

typedef struct {
    GHashTable *ifaces;
    GHashTable *owners;
    GHashTable *pending;
    gpointer mapper_ctx;
    void (*register_assoc_cb)(gpointer ctx, const gchar *path);
    void (*unregister_assoc_cb)(gpointer ctx, const gchar *path);
} AssociationMaps;

#define ASSOC_DEFS_INTERFACE "xyz.openbmc_project.Association.Definitions"
#define ASSOC_DEFS_PROPERTY "Associations"
#define XYZ_ASSOCIATION_INTERFACE "xyz.openbmc_project.Association"
#define MAPPER_SERVICE_NAME "xyz.openbmc_project.ObjectMapper"
#define MAPPER_OBJECT_PATH "/xyz/openbmc_project/object_mapper"
#define ENDPOINTS_COUNT_TIMER_THRESHOLD 100
#define ENDPOINT_UPDATE_DELAY_SECONDS 1

InterfaceNames *interface_names_new(void);
void interface_names_free(InterfaceNames *set);
InterfaceNames *interface_names_copy(const InterfaceNames *src);

ConnectionNames *connection_names_new(void);
void connection_names_free(ConnectionNames *map);

InterfaceMapType *interface_map_new(void);
void interface_map_free(InterfaceMapType *map);

Association association_copy(const Association *src);
void association_free(Association *assoc);

ExistingEndpoint *existing_endpoint_new(const gchar *owner,
                                        const Association *assoc);
void existing_endpoint_free(ExistingEndpoint *ee);

AssocIfaceEntry *assoc_iface_entry_new(void);
void assoc_iface_entry_free(AssocIfaceEntry *entry);

AssociationMaps *association_maps_new(void);
void association_maps_free(AssociationMaps *maps);

#endif
