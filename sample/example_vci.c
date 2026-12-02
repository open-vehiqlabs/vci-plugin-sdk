#include "example_vci.h"

#include <stddef.h>
#include <string.h>

#define EXAMPLE_BASIC_CAPABILITIES                                                                                                                        \
	(vehiqlabs_VCI_CAP_ROUTING | vehiqlabs_VCI_CAP_CAN | vehiqlabs_VCI_CAP_CAN_FD | vehiqlabs_VCI_CAP_UART | vehiqlabs_VCI_CAP_UART_FIVE_BAUD)
#define EXAMPLE_FULL_CAPABILITIES (EXAMPLE_BASIC_CAPABILITIES | vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART_RETIME)

typedef char example_text[vehiqlabs_VCI_TEXT_SIZE];

typedef struct example_module_type {
	example_text name;
	example_text hardware_name;
	uint64_t capabilities;
} example_module_type;

typedef struct example_device {
	example_text name;
	example_text serial;
	uint32_t module_type;
} example_device;

static const example_text vendor = EXAMPLE_VENDOR;
static const example_text firmware_name = EXAMPLE_FIRMWARE_NAME;

static const example_module_type module_types_of[EXAMPLE_MODULE_TYPE_COUNT] = {
	{"Example_Loopback", "Example loopback", EXAMPLE_FULL_CAPABILITIES},
	{"Example_Loopback_Basic", "Example loopback basic", EXAMPLE_BASIC_CAPABILITIES},
};

static const example_device devices_of[EXAMPLE_DEVICE_COUNT] = {
	{EXAMPLE_FIRST_DEVICE_NAME, EXAMPLE_FIRST_DEVICE_SERIAL, EXAMPLE_FULL_TYPE},
	{EXAMPLE_SECOND_DEVICE_NAME, EXAMPLE_SECOND_DEVICE_SERIAL, EXAMPLE_BASIC_TYPE},
};

static struct vehiqlabs_vci_instance example_instance;

static void copy_text(char* target, const example_text text)
{
	memcpy(target, text, sizeof(example_text));
}

static vehiqlabs_vci_route route_of(uint32_t bus, uint32_t controller, uint32_t first_role, uint32_t first_pin, uint32_t second_role, uint32_t second_pin)
{
	vehiqlabs_vci_route route;
	memset(&route, 0, sizeof route);
	route.bus = bus;
	route.controller = controller;
	route.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
	route.pin_count = second_role == 0 ? 1u : 2u;
	route.lowest_rate = controller == EXAMPLE_CAN_CONTROLLER ? EXAMPLE_CAN_LOWEST_RATE : EXAMPLE_UART_LOWEST_RATE;
	route.highest_rate = controller == EXAMPLE_CAN_CONTROLLER ? EXAMPLE_CAN_HIGHEST_RATE : EXAMPLE_UART_HIGHEST_RATE;
	route.pins[0].role = first_role;
	route.pins[0].pin = first_pin;
	route.pins[1].role = second_role;
	route.pins[1].pin = second_pin;
	return route;
}

static void list_routes(vehiqlabs_vci_route* routes)
{
	routes[0] = route_of(vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, EXAMPLE_CAN_CONTROLLER, vehiqlabs_VCI_PIN_CAN_HIGH, EXAMPLE_CAN_HIGH_PIN,
						 vehiqlabs_VCI_PIN_CAN_LOW, EXAMPLE_CAN_LOW_PIN);
	routes[1] = route_of(vehiqlabs_VCI_BUS_CAN_HIGH_SPEED, EXAMPLE_CAN_CONTROLLER, vehiqlabs_VCI_PIN_CAN_HIGH, EXAMPLE_SECOND_CAN_HIGH_PIN,
						 vehiqlabs_VCI_PIN_CAN_LOW, EXAMPLE_SECOND_CAN_LOW_PIN);
	routes[2] = route_of(vehiqlabs_VCI_BUS_K_LINE, EXAMPLE_UART_CONTROLLER, vehiqlabs_VCI_PIN_K, EXAMPLE_K_PIN, 0, 0);
}

int example_is_routed(uint32_t controller, uint32_t bus, uint32_t connector, uint32_t first_pin, uint32_t second_pin)
{
	vehiqlabs_vci_route routes[EXAMPLE_ROUTE_COUNT];
	list_routes(routes);
	for (uint32_t index = 0; index < EXAMPLE_ROUTE_COUNT; ++index) {
		const vehiqlabs_vci_route* const route = &routes[index];
		if (route->controller == controller && route->bus == bus && route->connector == connector && route->pins[0].pin == first_pin &&
			route->pins[1].pin == second_pin)
			return 1;
	}
	return 0;
}

int example_has(const struct vehiqlabs_vci_device* device, uint64_t capability)
{
	return (module_types_of[device->module_type].capabilities & capability) == capability;
}

static int32_t vehiqlabs_VCI_CALL close_instance(vehiqlabs_vci_instance* instance)
{
	example_lock();
	for (uint32_t index = 0; index < EXAMPLE_DEVICE_COUNT; ++index) {
		for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLER_COUNT; ++controller)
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
	*count = EXAMPLE_MODULE_TYPE_COUNT;
	for (uint32_t index = 0; index < EXAMPLE_MODULE_TYPE_COUNT && index < capacity; ++index) {
		memset(&types[index], 0, sizeof types[index]);
		types[index].capabilities = module_types_of[index].capabilities;
		copy_text(types[index].name, module_types_of[index].name);
		copy_text(types[index].vendor, vendor);
	}
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL module_routes(vehiqlabs_vci_instance* instance, uint32_t type, vehiqlabs_vci_route* routes, uint32_t capacity,
												uint32_t* count)
{
	(void)instance;
	if (type >= EXAMPLE_MODULE_TYPE_COUNT)
		return vehiqlabs_VCI_INVALID;
	vehiqlabs_vci_route all[EXAMPLE_ROUTE_COUNT];
	list_routes(all);
	*count = EXAMPLE_ROUTE_COUNT;
	for (uint32_t index = 0; index < EXAMPLE_ROUTE_COUNT && index < capacity; ++index)
		routes[index] = all[index];
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL devices(vehiqlabs_vci_instance* instance, vehiqlabs_vci_device_entry* entries, uint32_t capacity, uint32_t* count)
{
	*count = EXAMPLE_DEVICE_COUNT;
	for (uint32_t index = 0; index < EXAMPLE_DEVICE_COUNT && index < capacity; ++index) {
		const struct vehiqlabs_vci_device* const device = &instance->devices[index];
		memset(&entries[index], 0, sizeof entries[index]);
		entries[index].key = device->key;
		entries[index].flags = vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE;
		copy_text(entries[index].module_type, module_types_of[device->module_type].name);
		copy_text(entries[index].name, devices_of[index].name);
	}
	return vehiqlabs_VCI_OK;
}

static void release_of(vehiqlabs_vci_release* release)
{
	*release = (vehiqlabs_vci_release){.major = EXAMPLE_RELEASE_MAJOR,
									   .minor = EXAMPLE_RELEASE_MINOR,
									   .patch = EXAMPLE_RELEASE_PATCH,
									   .year = EXAMPLE_RELEASE_YEAR,
									   .month = EXAMPLE_RELEASE_MONTH,
									   .day = EXAMPLE_RELEASE_DAY};
}

static int32_t vehiqlabs_VCI_CALL device_open(vehiqlabs_vci_instance* instance, uint64_t key, vehiqlabs_vci_device** device,
											  vehiqlabs_vci_device_info* info)
{
	example_lock();
	struct vehiqlabs_vci_device* const found = key >= 1 && key <= EXAMPLE_DEVICE_COUNT ? &instance->devices[key - 1] : NULL;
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
		copy_text(info->hardware_name, module_types_of[found->module_type].hardware_name);
		copy_text(info->firmware_name, firmware_name);
	}
	example_unlock();
	return result;
}

static int32_t vehiqlabs_VCI_CALL device_close(vehiqlabs_vci_device* device)
{
	example_lock();
	for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLER_COUNT; ++controller)
		example_close_channel(&device->channels[controller]);
	device->is_open = 0;
	example_unlock();
	return vehiqlabs_VCI_OK;
}

static int32_t vehiqlabs_VCI_CALL device_identity(vehiqlabs_vci_device* device, vehiqlabs_vci_device_identity* identity)
{
	if (!example_has(device, vehiqlabs_VCI_CAP_IDENTITY))
		return vehiqlabs_VCI_UNSUPPORTED;
	memset(identity, 0, sizeof *identity);
	identity->key_algorithm = vehiqlabs_VCI_KEY_NONE;
	copy_text(identity->serial, devices_of[device->key - 1].serial);
	return vehiqlabs_VCI_OK;
}

static void start_instance(struct vehiqlabs_vci_instance* instance)
{
	memset(instance, 0, sizeof *instance);
	instance->is_live = 1;
	for (uint32_t index = 0; index < EXAMPLE_DEVICE_COUNT; ++index) {
		struct vehiqlabs_vci_device* const device = &instance->devices[index];
		device->instance = instance;
		device->key = index + 1u;
		device->module_type = devices_of[index].module_type;
		for (uint32_t controller = 0; controller < EXAMPLE_CONTROLLER_COUNT; ++controller) {
			device->channels[controller].device = device;
			device->channels[controller].controller = controller;
		}
	}
}

static void give_table(vehiqlabs_vci_table* table, struct vehiqlabs_vci_instance* instance)
{
	vehiqlabs_vci_table own = {.size = (uint32_t)sizeof(vehiqlabs_vci_table)};
	own.abi_major = vehiqlabs_VCI_ABI_MAJOR;
	own.abi_minor = vehiqlabs_VCI_ABI_MINOR;
	own.capabilities = EXAMPLE_FULL_CAPABILITIES;
	own.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
	own.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
	own.instance = instance;
	own.close = close_instance;
	own.module_types = module_types;
	own.module_routes = module_routes;
	own.devices = devices;
	own.device_open = device_open;
	own.device_close = device_close;
	own.device_identity = device_identity;
	example_fill_channels(&own);
	example_fill_can(&own);
	example_fill_uart(&own);
	const uint32_t capacity = table->size;
	memcpy(table, &own, capacity < sizeof own ? capacity : sizeof own);
	table->size = own.size;
}

vehiqlabs_VCI_ENTRY(example_vci_entry)
{
	if (host == NULL || table == NULL || host->size < offsetof(vehiqlabs_vci_host, reserved) || table->size < offsetof(vehiqlabs_vci_table, close))
		return vehiqlabs_VCI_INVALID;
	if (!vehiqlabs_VCI_ABI_COMPATIBLE(host->abi_major, host->abi_minor))
		return vehiqlabs_VCI_UNSUPPORTED;
	example_lock();
	int32_t result = vehiqlabs_VCI_IN_USE;
	if (!example_instance.is_live) {
		start_instance(&example_instance);
		give_table(table, &example_instance);
		result = vehiqlabs_VCI_OK;
	}
	example_unlock();
	return result;
}
