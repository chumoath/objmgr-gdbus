#include "associations.h"
#include "handler.h"
#include "path_util.h"
#include "processing.h"
#include "types.h"
#include <glib.h>
#include <string.h>

static void test_add_pending_association_basic(void)
{
    AssociationMaps *maps = association_maps_new();

    add_pending_association("/xyz/openbmc_project/inventory/system",
                            "fault", "/logging/entry/1",
                            "callout", "xyz.openbmc_project.Logging", maps);

    GPtrArray *ee_list = g_hash_table_lookup(maps->pending,
                                              "/xyz/openbmc_project/inventory/system");
    g_assert_nonnull(ee_list);
    g_assert_cmpuint(ee_list->len, ==, 1);

    ExistingEndpoint *ee = (ExistingEndpoint *)g_ptr_array_index(ee_list, 0);
    g_assert_cmpstr(ee->owner, ==, "xyz.openbmc_project.Logging");
    g_assert_cmpstr(ee->assoc.forward_type, ==, "fault");
    g_assert_cmpstr(ee->assoc.reverse_type, ==, "callout");
    g_assert_cmpstr(ee->assoc.endpoint_path, ==, "/logging/entry/1");

    association_maps_free(maps);
}

static void test_add_pending_association_multiple(void)
{
    AssociationMaps *maps = association_maps_new();

    add_pending_association("/xyz/openbmc_project/inventory/system",
                            "fault", "/logging/entry/1",
                            "callout", "xyz.openbmc_project.Logging", maps);
    add_pending_association("/xyz/openbmc_project/inventory/system",
                            "error", "/logging/entry/2",
                            "leakage", "xyz.openbmc_project.Logging", maps);

    GPtrArray *ee_list = g_hash_table_lookup(maps->pending,
                                              "/xyz/openbmc_project/inventory/system");
    g_assert_nonnull(ee_list);
    g_assert_cmpuint(ee_list->len, ==, 2);

    association_maps_free(maps);
}

static void test_remove_from_pending_associations(void)
{
    AssociationMaps *maps = association_maps_new();

    add_pending_association("/xyz/openbmc_project/inventory/system",
                            "fault", "/logging/entry/1",
                            "callout", "xyz.openbmc_project.Logging", maps);

    remove_from_pending_associations("/logging/entry/1",
                                     "xyz.openbmc_project.Logging", maps);

    GPtrArray *ee_list = g_hash_table_lookup(maps->pending,
                                              "/xyz/openbmc_project/inventory/system");
    if (ee_list)
    {
        g_assert_cmpuint(ee_list->len, ==, 0);
    }

    association_maps_free(maps);
}

static void test_check_if_pending_association(void)
{
    AssociationMaps *maps = association_maps_new();
    InterfaceMapType *iface_map = interface_map_new();

    add_pending_association("/xyz/openbmc_project/inventory/system",
                            "fault", "/logging/entry/1",
                            "callout", "xyz.openbmc_project.Logging", maps);

    ConnectionNames *conn1 = connection_names_new();
    InterfaceNames *ifaces1 = interface_names_new();
    g_hash_table_add(ifaces1, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_insert(conn1, g_strdup("xyz.openbmc_project.InventoryService"), ifaces1);
    g_hash_table_insert(iface_map, g_strdup("/xyz/openbmc_project/inventory/system"), conn1);

    ConnectionNames *conn2 = connection_names_new();
    InterfaceNames *ifaces2 = interface_names_new();
    g_hash_table_add(ifaces2, g_strdup("xyz.openbmc_project.Logging.Entry"));
    g_hash_table_insert(conn2, g_strdup("xyz.openbmc_project.Logging"), ifaces2);
    g_hash_table_insert(iface_map, g_strdup("/logging/entry/1"), conn2);

    check_if_pending_association("/xyz/openbmc_project/inventory/system",
                                 iface_map, maps, NULL);

    GPtrArray *ee_list = g_hash_table_lookup(maps->pending,
                                              "/xyz/openbmc_project/inventory/system");
    if (ee_list)
    {
        g_assert_cmpuint(ee_list->len, ==, 0);
    }

    association_maps_free(maps);
    interface_map_free(iface_map);
}

static void test_association_changed_basic(void)
{
    InterfaceMapType *iface_map = interface_map_new();
    AssociationMaps *assoc_maps = association_maps_new();

    ConnectionNames *conn = connection_names_new();
    InterfaceNames *ifaces = interface_names_new();
    g_hash_table_add(ifaces, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_insert(conn, g_strdup("xyz.openbmc_project.InventoryService"), ifaces);
    g_hash_table_insert(iface_map, g_strdup("/xyz/openbmc_project/inventory/system"), conn);

    GPtrArray *associations = g_ptr_array_new_with_free_func((GDestroyNotify)association_free);
    Association *a = g_new0(Association, 1);
    a->forward_type = g_strdup("fault");
    a->reverse_type = g_strdup("callout");
    a->endpoint_path = g_strdup("/xyz/openbmc_project/inventory/system");
    g_ptr_array_add(associations, a);

    association_changed(associations, "/logging/entry/1",
                        "xyz.openbmc_project.Logging", iface_map,
                        assoc_maps, NULL);

    g_ptr_array_unref(associations);
    association_maps_free(assoc_maps);
    interface_map_free(iface_map);
}

static void test_association_changed_pending(void)
{
    InterfaceMapType *iface_map = interface_map_new();
    AssociationMaps *assoc_maps = association_maps_new();

    GPtrArray *associations = g_ptr_array_new_with_free_func((GDestroyNotify)association_free);
    Association *a = g_new0(Association, 1);
    a->forward_type = g_strdup("fault");
    a->reverse_type = g_strdup("callout");
    a->endpoint_path = g_strdup("/xyz/openbmc_project/inventory/nonexistent");
    g_ptr_array_add(associations, a);

    association_changed(associations, "/logging/entry/1",
                        "xyz.openbmc_project.Logging", iface_map,
                        assoc_maps, NULL);

    GPtrArray *ee_list = g_hash_table_lookup(assoc_maps->pending,
                                              "/xyz/openbmc_project/inventory/nonexistent");
    g_assert_nonnull(ee_list);
    g_assert_cmpuint(ee_list->len, ==, 1);

    g_ptr_array_unref(associations);
    association_maps_free(assoc_maps);
    interface_map_free(iface_map);
}

static void test_remove_association_no_owners(void)
{
    AssociationMaps *assoc_maps = association_maps_new();

    remove_association("/nonexistent/path", "test.Service", assoc_maps, NULL);

    association_maps_free(assoc_maps);
}

static void test_move_association_to_pending_no_assoc(void)
{
    AssociationMaps *assoc_maps = association_maps_new();

    move_association_to_pending("/nonexistent/path", assoc_maps, NULL);

    association_maps_free(assoc_maps);
}

static void test_association_free_null(void)
{
    association_free(NULL);
}

static void test_association_copy_basic(void)
{
    Association src;
    src.forward_type = g_strdup("fault");
    src.reverse_type = g_strdup("callout");
    src.endpoint_path = g_strdup("/some/path");

    Association dst = association_copy(&src);
    g_assert_cmpstr(dst.forward_type, ==, "fault");
    g_assert_cmpstr(dst.reverse_type, ==, "callout");
    g_assert_cmpstr(dst.endpoint_path, ==, "/some/path");

    association_free(&src);
    association_free(&dst);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);

    g_test_add_func("/associations/add_pending_basic", test_add_pending_association_basic);
    g_test_add_func("/associations/add_pending_multiple", test_add_pending_association_multiple);
    g_test_add_func("/associations/remove_from_pending", test_remove_from_pending_associations);
    g_test_add_func("/associations/check_if_pending", test_check_if_pending_association);
    g_test_add_func("/associations/changed_basic", test_association_changed_basic);
    g_test_add_func("/associations/changed_pending", test_association_changed_pending);
    g_test_add_func("/associations/remove_no_owners", test_remove_association_no_owners);
    g_test_add_func("/associations/move_to_pending_no_assoc", test_move_association_to_pending_no_assoc);
    g_test_add_func("/associations/free_null", test_association_free_null);
    g_test_add_func("/associations/copy_basic", test_association_copy_basic);

    return g_test_run();
}
