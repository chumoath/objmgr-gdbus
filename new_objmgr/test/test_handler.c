#include "handler.h"
#include "path_util.h"
#include "processing.h"
#include "types.h"
#include <glib.h>
#include <string.h>

static InterfaceMapType *create_test_map(void)
{
    InterfaceMapType *map = interface_map_new();

    ConnectionNames *conn_root = connection_names_new();
    InterfaceNames *ifaces_root = interface_names_new();
    g_hash_table_add(ifaces_root, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces_root, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces_root, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(conn_root, g_strdup("xyz.openbmc_project.InventoryService"), ifaces_root);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project"), conn_root);

    ConnectionNames *conn_inv = connection_names_new();
    InterfaceNames *ifaces_inv = interface_names_new();
    g_hash_table_add(ifaces_inv, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces_inv, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces_inv, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(conn_inv, g_strdup("xyz.openbmc_project.InventoryService"), ifaces_inv);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/inventory"), conn_inv);

    ConnectionNames *conn1 = connection_names_new();
    InterfaceNames *ifaces1 = interface_names_new();
    g_hash_table_add(ifaces1, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces1, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces1, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_insert(conn1, g_strdup("xyz.openbmc_project.InventoryService"), ifaces1);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/inventory/system"), conn1);

    ConnectionNames *conn_sensors = connection_names_new();
    InterfaceNames *ifaces_sensors = interface_names_new();
    g_hash_table_add(ifaces_sensors, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces_sensors, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces_sensors, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(conn_sensors, g_strdup("xyz.openbmc_project.SensorService"), ifaces_sensors);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/sensors"), conn_sensors);

    ConnectionNames *conn_temp = connection_names_new();
    InterfaceNames *ifaces_temp = interface_names_new();
    g_hash_table_add(ifaces_temp, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces_temp, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces_temp, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(conn_temp, g_strdup("xyz.openbmc_project.SensorService"), ifaces_temp);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/sensors/temperature"), conn_temp);

    ConnectionNames *conn2 = connection_names_new();
    InterfaceNames *ifaces2 = interface_names_new();
    g_hash_table_add(ifaces2, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces2, g_strdup("xyz.openbmc_project.Sensor.Value"));
    g_hash_table_insert(conn2, g_strdup("xyz.openbmc_project.SensorService"), ifaces2);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/sensors/temperature/cpu"), conn2);

    ConnectionNames *conn_volt = connection_names_new();
    InterfaceNames *ifaces_volt = interface_names_new();
    g_hash_table_add(ifaces_volt, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces_volt, g_strdup("org.freedesktop.DBus.Properties"));
    g_hash_table_add(ifaces_volt, g_strdup("org.freedesktop.DBus.Peer"));
    g_hash_table_insert(conn_volt, g_strdup("xyz.openbmc_project.SensorService"), ifaces_volt);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/sensors/voltage"), conn_volt);

    ConnectionNames *conn3 = connection_names_new();
    InterfaceNames *ifaces3 = interface_names_new();
    g_hash_table_add(ifaces3, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces3, g_strdup("xyz.openbmc_project.Sensor.Value"));
    g_hash_table_insert(conn3, g_strdup("xyz.openbmc_project.SensorService"), ifaces3);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/sensors/voltage/psu"), conn3);

    ConnectionNames *conn4 = connection_names_new();
    InterfaceNames *ifaces4 = interface_names_new();
    g_hash_table_add(ifaces4, g_strdup("org.freedesktop.DBus.Introspectable"));
    g_hash_table_add(ifaces4, g_strdup("xyz.openbmc_project.Inventory.Item"));
    g_hash_table_add(ifaces4, g_strdup("xyz.openbmc_project.Inventory.CPU"));
    g_hash_table_insert(conn4, g_strdup("xyz.openbmc_project.InventoryService"), ifaces4);
    g_hash_table_insert(map, g_strdup("/xyz/openbmc_project/inventory/system/cpu0"), conn4);

    return map;
}

static void test_get_object_basic(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    gchar *interfaces[] = {"xyz.openbmc_project.Inventory.Item", NULL};
    GVariant *result = handle_get_object(map, "/xyz/openbmc_project/inventory/system",
                                         interfaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    GVariantIter iter;
    const gchar *service;
    g_variant_iter_init(&iter, result);
    g_assert_true(g_variant_iter_next(&iter, "{&s*}", &service, NULL));
    g_assert_cmpstr(service, ==, "xyz.openbmc_project.InventoryService");

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_object_empty_interfaces(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_object(map, "/xyz/openbmc_project/inventory/system",
                                         NULL, 0, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_object_not_found(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_object(map, "/nonexistent/path",
                                         NULL, 0, &error);
    g_assert_null(result);
    g_assert_nonnull(error);
    g_clear_error(&error);

    interface_map_free(map);
}

static void test_get_object_no_matching_iface(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    gchar *interfaces[] = {"nonexistent.Interface", NULL};
    GVariant *result = handle_get_object(map, "/xyz/openbmc_project/inventory/system",
                                         interfaces, 1, &error);
    g_assert_null(result);
    g_assert_nonnull(error);
    g_clear_error(&error);

    interface_map_free(map);
}

static void test_get_sub_tree_basic(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    gchar *interfaces[] = {"xyz.openbmc_project.Sensor.Value", NULL};
    GVariant *result = handle_get_sub_tree(map, "/xyz/openbmc_project/sensors",
                                           0, interfaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n_children = g_variant_n_children(result);
    g_assert_cmpuint(n_children, ==, 2);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_sub_tree_with_depth(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_sub_tree(map, "/xyz/openbmc_project/inventory",
                                           1, NULL, 0, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_sub_tree_not_found(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_sub_tree(map, "/nonexistent",
                                           0, NULL, 0, &error);
    g_assert_null(result);
    g_assert_nonnull(error);
    g_clear_error(&error);

    interface_map_free(map);
}

static void test_get_sub_tree_paths_basic(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    gchar *interfaces[] = {"xyz.openbmc_project.Sensor.Value", NULL};
    GVariant *result = handle_get_sub_tree_paths(map, "/xyz/openbmc_project/sensors",
                                                 0, interfaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n = g_variant_n_children(result);
    g_assert_cmpuint(n, ==, 2);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_sub_tree_paths_empty_interfaces(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_sub_tree_paths(map, "/xyz/openbmc_project/sensors",
                                                 0, NULL, 0, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n = g_variant_n_children(result);
    g_assert_cmpuint(n, >=, 2);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_ancestors_basic(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    gchar *interfaces[] = {"xyz.openbmc_project.Inventory.Item", NULL};
    GVariant *result = handle_get_ancestors(map,
                                            "/xyz/openbmc_project/inventory/system/cpu0",
                                            interfaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n = g_variant_n_children(result);
    g_assert_cmpuint(n, >=, 1);

    g_variant_unref(result);
    interface_map_free(map);
}

static void test_get_ancestors_not_found(void)
{
    InterfaceMapType *map = create_test_map();
    GError *error = NULL;

    GVariant *result = handle_get_ancestors(map, "/nonexistent/path",
                                            NULL, 0, &error);
    g_assert_null(result);
    g_assert_nonnull(error);
    g_clear_error(&error);

    interface_map_free(map);
}

static void test_get_associated_sub_tree_no_assoc(void)
{
    InterfaceMapType *map = create_test_map();
    AssociationMaps *assoc_maps = association_maps_new();
    GError *error = NULL;

    GVariant *result = handle_get_associated_sub_tree(
        map, assoc_maps, "/xyz/openbmc_project/inventory/system/association",
        "/xyz/openbmc_project/inventory", 0, NULL, 0, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n = g_variant_n_children(result);
    g_assert_cmpuint(n, ==, 0);

    g_variant_unref(result);
    association_maps_free(assoc_maps);
    interface_map_free(map);
}

static void test_get_associated_sub_tree_paths_no_assoc(void)
{
    InterfaceMapType *map = create_test_map();
    AssociationMaps *assoc_maps = association_maps_new();
    GError *error = NULL;

    GVariant *result = handle_get_associated_sub_tree_paths(
        map, assoc_maps, "/xyz/openbmc_project/inventory/system/association",
        "/xyz/openbmc_project/inventory", 0, NULL, 0, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    gsize n = g_variant_n_children(result);
    g_assert_cmpuint(n, ==, 0);

    g_variant_unref(result);
    association_maps_free(assoc_maps);
    interface_map_free(map);
}

static void test_get_associated_sub_tree_by_id_no_assoc(void)
{
    InterfaceMapType *map = create_test_map();
    AssociationMaps *assoc_maps = association_maps_new();
    GError *error = NULL;

    gchar *subtree_ifaces[] = {"xyz.openbmc_project.Inventory.Item", NULL};
    gchar *endpoint_ifaces[] = {"xyz.openbmc_project.Sensor.Value", NULL};

    GVariant *result = handle_get_associated_sub_tree_by_id(
        map, assoc_maps, "cpu0", "/xyz/openbmc_project/inventory",
        subtree_ifaces, 1, "association", endpoint_ifaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    g_variant_unref(result);
    association_maps_free(assoc_maps);
    interface_map_free(map);
}

static void test_get_associated_sub_tree_paths_by_id_no_assoc(void)
{
    InterfaceMapType *map = create_test_map();
    AssociationMaps *assoc_maps = association_maps_new();
    GError *error = NULL;

    gchar *subtree_ifaces[] = {"xyz.openbmc_project.Inventory.Item", NULL};
    gchar *endpoint_ifaces[] = {"xyz.openbmc_project.Sensor.Value", NULL};

    GVariant *result = handle_get_associated_sub_tree_paths_by_id(
        map, assoc_maps, "cpu0", "/xyz/openbmc_project/inventory",
        subtree_ifaces, 1, "association", endpoint_ifaces, 1, &error);
    g_assert_no_error(error);
    g_assert_nonnull(result);

    g_variant_unref(result);
    association_maps_free(assoc_maps);
    interface_map_free(map);
}

int main(int argc, char **argv)
{
    g_test_init(&argc, &argv, NULL);

    g_test_add_func("/handler/get_object_basic", test_get_object_basic);
    g_test_add_func("/handler/get_object_empty_interfaces", test_get_object_empty_interfaces);
    g_test_add_func("/handler/get_object_not_found", test_get_object_not_found);
    g_test_add_func("/handler/get_object_no_matching_iface", test_get_object_no_matching_iface);
    g_test_add_func("/handler/get_sub_tree_basic", test_get_sub_tree_basic);
    g_test_add_func("/handler/get_sub_tree_with_depth", test_get_sub_tree_with_depth);
    g_test_add_func("/handler/get_sub_tree_not_found", test_get_sub_tree_not_found);
    g_test_add_func("/handler/get_sub_tree_paths_basic", test_get_sub_tree_paths_basic);
    g_test_add_func("/handler/get_sub_tree_paths_empty_interfaces", test_get_sub_tree_paths_empty_interfaces);
    g_test_add_func("/handler/get_ancestors_basic", test_get_ancestors_basic);
    g_test_add_func("/handler/get_ancestors_not_found", test_get_ancestors_not_found);
    g_test_add_func("/handler/get_associated_sub_tree_no_assoc", test_get_associated_sub_tree_no_assoc);
    g_test_add_func("/handler/get_associated_sub_tree_paths_no_assoc", test_get_associated_sub_tree_paths_no_assoc);
    g_test_add_func("/handler/get_associated_sub_tree_by_id_no_assoc", test_get_associated_sub_tree_by_id_no_assoc);
    g_test_add_func("/handler/get_associated_sub_tree_paths_by_id_no_assoc", test_get_associated_sub_tree_paths_by_id_no_assoc);

    return g_test_run();
}
