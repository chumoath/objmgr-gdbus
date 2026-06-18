#include "processing.h"
#include "associations.h"
#include "types.h"
#include <glib.h>
#include <string.h>

static void test_get_well_known_already_well_known(void)
{
    GHashTable *owners = g_hash_table_new(g_str_hash, g_str_equal);
    gchar *well_known = NULL;

    gboolean result = get_well_known(owners, "xyz.openbmc_project.Test", &well_known);
    g_assert_true(result);
    g_assert_cmpstr(well_known, ==, "xyz.openbmc_project.Test");
    g_free(well_known);

    g_hash_table_unref(owners);
}

static void test_get_well_known_unique_name_found(void)
{
    GHashTable *owners = g_hash_table_new_full(g_str_hash, g_str_equal, g_free, g_free);
    g_hash_table_insert(owners, g_strdup(":1.42"), g_strdup("xyz.openbmc_project.Test"));

    gchar *well_known = NULL;
    gboolean result = get_well_known(owners, ":1.42", &well_known);
    g_assert_true(result);
    g_assert_cmpstr(well_known, ==, "xyz.openbmc_project.Test");
    g_free(well_known);

    g_hash_table_unref(owners);
}

static void test_get_well_known_unique_name_not_found(void)
{
    GHashTable *owners = g_hash_table_new(g_str_hash, g_str_equal);
    gchar *well_known = NULL;

    gboolean result = get_well_known(owners, ":1.99", &well_known);
    g_assert_false(result);

    g_hash_table_unref(owners);
}

static void test_need_to_introspect_normal(void)
{
    g_assert_true(need_to_introspect("xyz.openbmc_project.Test"));
}

static void test_need_to_introspect_freedesktop(void)
{
    g_assert_false(need_to_introspect("org.freedesktop.DBus"));
}

static void test_need_to_introspect_unique_name(void)
{
    g_assert_false(need_to_introspect(":1.42"));
}

static void test_need_to_introspect_empty(void)
{
    g_assert_false(need_to_introspect(""));
}

static void test_need_to_introspect_null(void)
{
    g_assert_false(need_to_introspect(NULL));
}

static void test_process_interface_added_basic(void)
{
    InterfaceMapType *iface_map = interface_map_new();
    AssociationMaps *assoc_maps = association_maps_new();

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sv}}"));

    GVariantBuilder props_builder;
    g_variant_builder_init(&props_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&builder, "{sa{sv}}",
                          "xyz.openbmc_project.Inventory.Item",
                          &props_builder);

    GVariant *interfaces_added = g_variant_builder_end(&builder);

    process_interface_added(iface_map, "/xyz/openbmc_project/inventory/system",
                            interfaces_added, "xyz.openbmc_project.InventoryService",
                            assoc_maps, NULL);

    ConnectionNames *conn_map = g_hash_table_lookup(iface_map,
                                                     "/xyz/openbmc_project/inventory/system");
    g_assert_nonnull(conn_map);

    InterfaceNames *ifaces = g_hash_table_lookup(conn_map,
                                                  "xyz.openbmc_project.InventoryService");
    g_assert_nonnull(ifaces);
    g_assert_true(g_hash_table_contains(ifaces, "xyz.openbmc_project.Inventory.Item"));

    g_variant_unref(interfaces_added);
    association_maps_free(assoc_maps);
    interface_map_free(iface_map);
}

static void test_process_interface_added_with_parents(void)
{
    InterfaceMapType *iface_map = interface_map_new();
    AssociationMaps *assoc_maps = association_maps_new();

    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sa{sv}}"));

    GVariantBuilder props_builder;
    g_variant_builder_init(&props_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&builder, "{sa{sv}}",
                          "xyz.openbmc_project.Sensor.Value",
                          &props_builder);

    GVariant *interfaces_added = g_variant_builder_end(&builder);

    process_interface_added(iface_map,
                            "/xyz/openbmc_project/sensors/temperature/cpu1",
                            interfaces_added, "xyz.openbmc_project.SensorService",
                            assoc_maps, NULL);

    g_assert_true(g_hash_table_contains(iface_map,
                                         "/xyz/openbmc_project/sensors/temperature/cpu1"));
    g_assert_true(g_hash_table_contains(iface_map,
                                         "/xyz/openbmc_project/sensors/temperature"));
    g_assert_true(g_hash_table_contains(iface_map,
                                         "/xyz/openbmc_project/sensors"));

    g_variant_unref(interfaces_added);
    association_maps_free(assoc_maps);
    interface_map_free(iface_map);
}

static void test_process_interface_removed_basic(void)
{
    InterfaceMapType *iface_map = interface_map_new();
    GHashTable *name_owners = g_hash_table_new(g_str_hash, g_str_equal);
    AssociationMaps *assoc_maps = association_maps_new();

    ConnectionNames *conn_map = connection_names_new();
    InterfaceNames *ifaces = interface_names_new();
    g_hash_table_add(ifaces, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_add(ifaces, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_insert(conn_map, g_strdup("xyz.openbmc_project.InventoryService"), ifaces);
    g_hash_table_insert(iface_map, g_strdup("/xyz/openbmc_project/inventory/system"), conn_map);

    gchar *removed_ifaces[] = {"xyz.openbmc_project.Inventory.Item", NULL};
    process_interface_removed(iface_map, name_owners,
                              "/xyz/openbmc_project/inventory/system",
                              removed_ifaces, 1,
                              "xyz.openbmc_project.InventoryService",
                              assoc_maps, NULL);

    ConnectionNames *updated_conn = g_hash_table_lookup(iface_map,
                                                         "/xyz/openbmc_project/inventory/system");
    if (updated_conn)
    {
        InterfaceNames *updated_ifaces = g_hash_table_lookup(updated_conn,
                                                              "xyz.openbmc_project.InventoryService");
        if (updated_ifaces)
        {
            g_assert_false(g_hash_table_contains(updated_ifaces,
                                                  "xyz.openbmc_project.Inventory.Item"));
        }
    }

    g_hash_table_unref(name_owners);
    association_maps_free(assoc_maps);
    interface_map_free(iface_map);
}

static void test_remove_unneeded_parents(void)
{
    InterfaceMapType *iface_map = interface_map_new();

    ConnectionNames *parent_conn = connection_names_new();
    InterfaceNames *parent_ifaces = interface_names_new();
    g_hash_table_add(parent_ifaces, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(parent_ifaces, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(parent_ifaces, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(parent_conn, g_strdup("test.Service"), parent_ifaces);
    g_hash_table_insert(iface_map, g_strdup("/xyz/openbmc_project/inventory"), parent_conn);

    ConnectionNames *child_conn = connection_names_new();
    InterfaceNames *child_ifaces = interface_names_new();
    g_hash_table_add(child_ifaces, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_insert(child_conn, g_strdup("test.Service"), child_ifaces);
    g_hash_table_insert(iface_map, g_strdup("/xyz/openbmc_project/inventory/system"), child_conn);

    g_assert_true(g_hash_table_contains(iface_map, "/xyz/openbmc_project/inventory"));

    remove_unneeded_parents("/xyz/openbmc_project/inventory/system",
                            "test.Service", iface_map);

    interface_map_free(iface_map);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);

    g_test_add_func("/processing/get_well_known_already_well_known", test_get_well_known_already_well_known);
    g_test_add_func("/processing/get_well_known_unique_name_found", test_get_well_known_unique_name_found);
    g_test_add_func("/processing/get_well_known_unique_name_not_found", test_get_well_known_unique_name_not_found);
    g_test_add_func("/processing/need_to_introspect_normal", test_need_to_introspect_normal);
    g_test_add_func("/processing/need_to_introspect_freedesktop", test_need_to_introspect_freedesktop);
    g_test_add_func("/processing/need_to_introspect_unique_name", test_need_to_introspect_unique_name);
    g_test_add_func("/processing/need_to_introspect_empty", test_need_to_introspect_empty);
    g_test_add_func("/processing/need_to_introspect_null", test_need_to_introspect_null);
    g_test_add_func("/processing/interface_added_basic", test_process_interface_added_basic);
    g_test_add_func("/processing/interface_added_with_parents", test_process_interface_added_with_parents);
    g_test_add_func("/processing/interface_removed_basic", test_process_interface_removed_basic);
    g_test_add_func("/processing/remove_unneeded_parents", test_remove_unneeded_parents);

    return g_test_run();
}
