#include "example_vci.h"

#include <stddef.h>
#include <string.h>

#define EXAMPLE_CAPABILITIES                                                                                                                               \
	(vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_FLUSH | vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_FD |                \
	 vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_UART_FIVE_BAUD | vehiqlabs_VCI_CAP_UART_RETIME)

struct vehiqlabs_vci_instance example_instance;

static void copy_text(char* target, const char* text)
{
	size_t length = 0;
	while (length < vehiqlabs_VCI_TEXT_SIZE - 1u && text[length] != '\0')
		++length;
	memcpy(target, text, length);
	memset(target + length, 0, vehiqlabs_VCI_TEXT_SIZE - length);
}

static vehiqlabs_vci_route route_of(uint32_t bus, uint32_t controller, uint32_t first_role, uint32_t first_pin, uint32_t second_role, uint32_t second_pin)
{
	vehiqlabs_vci_route route;
	memset(&route, 0, sizeof route);
	route.bus = bus;
	route.controller = controller;
	route.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
	route.pin_count = second_role == 0 ? 1u : 2u;
	route.lowest_rate = controller == EXAMPLE_CAN ? EXAMPLE_CAN_LOWEST : EXAMPLE_UART_LOWEST;
	route.highest_rate = controller == EXAMPLE_CAN ? EXAMPLE_CAN_HIGHEST : EXAMPLE_UART_HIGHEST;
	route.pins[0].role = first_role;
	route.pins[0].pin = first_pin;
	route.pins[1].role = second_role;
	route.pins[1].pin = second_pin;
	return route;
}

void example_routes(vehiqlabs_vci_route* routes)
{
	routes[0] = route_of(vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, EXAMPLE_CAN, vehiqlabs_VCI_PIN_CAN_HIGH, 6, vehiqlabs_VCI_PIN_CAN_LOW, 14);
	routes[1] = route_of(vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, EXAMPLE_CAN, vehiqlabs_VCI_PIN_CAN_HIGH, 3, vehiqlabs_VCI_PIN_CAN_LOW, 11);
	routes[2] = route_of(vehiqlabs_VCI_BUS_K_LINE, EXAMPLE_UART, vehiqlabs_VCI_PIN_K, EXAMPLE_K_PIN, 0, 0);
}

int example_is_routed(uint32_t bus, uint32_t connector, uint32_t first, uint32_t second)
{
	vehiqlabs_vci_route routes[EXAMPLE_ROUTES];
	example_routes(routes);
	int is_routed = 0;
	for (uint32_t index = 0; index < EXAMPLE_ROUTES; ++index)
		is_routed |= (routes[index].bus == bus) & (routes[index].connector == connector) & (routes[index].pins[0].pin == first) &
					 (routes[index].pins[1].pin == second);
	return is_routed;
}

void example_module_type(vehiqlabs_vci_module_type* type)
{
	memset(type, 0, sizeof *type);
	type->capabilities = EXAMPLE_CAPABILITIES;
	copy_text(type->name, "Example_Loopback");
	copy_text(type->vendor, "Example");
}

static int32_t vehiqlabs_VCI_CALL close_instance(vehiqlabs_vci_instance* instance)
{
	example_lock();
	for (uint32_t index = 0; index < EXAMPLE_DEVICES; ++index) {
		for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLERS; ++controller)
			example_close_channel(&instance->devices[index].channels[controller]);
		instance->devices[index].is_open = 0;
	}
	instance->is_live = 0;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL module_types(vehiqlabs_vci_instance* instance, vehiqlabs_vci_module_type* types, uint32_t capacity, uint32_t* count)
{
	(void)instance;
	*count = 1;
	if (capacity != 0)
		example_module_type(types);
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL module_routes(vehiqlabs_vci_instance* instance, uint32_t type, vehiqlabs_vci_route* routes, uint32_t capacity,
												uint32_t* count)
{
	(void)instance;
	if (type != 0)
		return vehiqlabs_VCI_INVALID;
	vehiqlabs_vci_route all[EXAMPLE_ROUTES];
	example_routes(all);
	*count = EXAMPLE_ROUTES;
	for (uint32_t index = 0; index < EXAMPLE_ROUTES && index < capacity; ++index)
		routes[index] = all[index];
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL devices(vehiqlabs_vci_instance* instance, vehiqlabs_vci_device_entry* entries, uint32_t capacity, uint32_t* count)
{
	static const char* const names[EXAMPLE_DEVICES] = {"loop-a", "loop-b"};
	*count = EXAMPLE_DEVICES;
	for (uint32_t index = 0; index < EXAMPLE_DEVICES && index < capacity; ++index) {
		memset(&entries[index], 0, sizeof entries[index]);
		entries[index].key = instance->devices[index].key;
		entries[index].flags = vehiqlabs_VCI_DEVICE_FLAG_AVAILABLE;
		copy_text(entries[index].module_type, "Example_Loopback");
		copy_text(entries[index].name, names[index]);
	}
	return vehiqlabs_VCI_OK;
}

static void release_of(vehiqlabs_vci_release* release)
{
	*release = (vehiqlabs_vci_release){.major = 1, .minor = 0, .patch = 0, .year = 2026, .month = 11, .day = 25};
}

static int32_t vehiqlabs_VCI_CALL device_open(vehiqlabs_vci_instance* instance, uint64_t key, vehiqlabs_vci_device** device,
											  vehiqlabs_vci_device_info* info)
{
	example_lock();
	struct vehiqlabs_vci_device* const found = key >= 1 && key <= EXAMPLE_DEVICES ? &instance->devices[key - 1] : NULL;
	int32_t result = vehiqlabs_VCI_OK;
	if (found == NULL)
		result = vehiqlabs_VCI_INVALID;
	else if (found->is_open)
		result = vehiqlabs_VCI_IN_USE;
	if (result == vehiqlabs_VCI_OK) {
		found->is_open = 1;
		*device = found;
		memset(info, 0, sizeof *info);
		release_of(&info->hardware);
		release_of(&info->firmware);
		copy_text(info->hardware_name, "Example loopback");
		copy_text(info->firmware_name, "Example firmware");
	}
	example_unlock();
	return result;
}

static int32_t vehiqlabs_VCI_CALL device_close(vehiqlabs_vci_device* device)
{
	example_lock();
	for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLERS; ++controller)
		example_close_channel(&device->channels[controller]);
	device->is_open = 0;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL device_identity(vehiqlabs_vci_device* device, vehiqlabs_vci_device_identity* identity)
{
	memset(identity, 0, sizeof *identity);
	identity->key_algorithm = vehiqlabs_VCI_KEY_NONE;
	copy_text(identity->serial, device->key == 1 ? "EXAMPLE-0001" : "EXAMPLE-0002");
	return vehiqlabs_VCI_OK;
}

static void start_instance(void)
{
	memset(&example_instance, 0, sizeof example_instance);
	example_instance.is_live = 1;
	for (uint32_t index = 0; index < EXAMPLE_DEVICES; ++index) {
		struct vehiqlabs_vci_device* const device = &example_instance.devices[index];
		device->key = index + 1u;
		for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLERS; ++controller) {
			device->channels[controller].device = device;
			device->channels[controller].controller = controller;
		}
	}
}

static void fill_table(vehiqlabs_vci_table* table)
{
	table->abi_major = vehiqlabs_VCI_ABI_MAJOR;
	table->abi_minor = vehiqlabs_VCI_ABI_MINOR;
	table->capabilities = EXAMPLE_CAPABILITIES;
	table->revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
	table->revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
	table->instance = &example_instance;
	table->close = close_instance;
	table->module_types = module_types;
	table->module_routes = module_routes;
	table->devices = devices;
	table->device_open = device_open;
	table->device_close = device_close;
	table->device_identity = device_identity;
	example_fill_channels(table);
	example_fill_can(table);
	example_fill_uart(table);
}

vehiqlabs_VCI_ENTRY(example_vci_entry)
{
	if (host == NULL || table == NULL || host->size < offsetof(vehiqlabs_vci_host, reserved) || table->size < offsetof(vehiqlabs_vci_table, close))
		return vehiqlabs_VCI_INVALID;
	if (!vehiqlabs_VCI_ABI_COMPATIBLE(host->abi_major, host->abi_minor))
		return vehiqlabs_VCI_UNSUPPORTED;
	example_lock();
	const uint32_t is_live = example_instance.is_live;
	if (!is_live)
		start_instance();
	example_unlock();
	if (is_live)
		return vehiqlabs_VCI_IN_USE;
	vehiqlabs_vci_table own;
	memset(&own, 0, sizeof own);
	fill_table(&own);
	const uint32_t capacity = table->size;
	memcpy(table, &own, capacity < sizeof own ? capacity : sizeof own);
	table->size = (uint32_t)sizeof own;
	return vehiqlabs_VCI_OK;
}
