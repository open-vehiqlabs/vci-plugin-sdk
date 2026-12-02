#include "example_cpp_vci.hpp"

#include <charconv>
#include <system_error>

namespace example {
	namespace {
		struct module_type {
			text name;
			text hardware_name;
			std::uint64_t capabilities;
		};

		struct device {
			text name;
			std::uint32_t module_type;
		};

		constexpr std::array<module_type, EXAMPLE_MODULE_TYPE_COUNT> module_types_of{{
			{text{"Example_Can"}, text{"Example CAN"}, full_capabilities},
			{text{"Example_Can_Basic"}, text{"Example CAN basic"}, basic_capabilities},
		}};

		constexpr std::array<device, EXAMPLE_DEVICE_COUNT> devices_of{{
			{text{EXAMPLE_FIRST_DEVICE_NAME}, EXAMPLE_FULL_TYPE},
			{text{EXAMPLE_SECOND_DEVICE_NAME}, EXAMPLE_BASIC_TYPE},
		}};

		constexpr std::string_view unplug_option = "unplug-after=";

		answer<std::optional<std::uint64_t>> frames_until_unplug(std::string_view config)
		{
			if (config.empty())
				return std::optional<std::uint64_t>{};
			if (!config.starts_with(unplug_option))
				return std::unexpected{vehiqlabs_VCI_INVALID};
			const std::string_view digits = config.substr(unplug_option.size());
			std::uint64_t frames = 0;
			const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), frames);
			if (error != std::errc{} || end != digits.data() + digits.size() || frames == 0)
				return std::unexpected{vehiqlabs_VCI_INVALID};
			return std::optional<std::uint64_t>{frames};
		}

		std::array<vehiqlabs_vci_route, 1> list_routes() noexcept
		{
			vehiqlabs_vci_route route{};
			route.bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
			route.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
			route.pin_count = 2;
			route.lowest_rate = EXAMPLE_CAN_LOWEST_RATE;
			route.highest_rate = EXAMPLE_CAN_HIGHEST_RATE;
			route.pins[0] = {.role = vehiqlabs_VCI_PIN_CAN_HIGH, .pin = EXAMPLE_CAN_HIGH_PIN, .reserved = {}};
			route.pins[1] = {.role = vehiqlabs_VCI_PIN_CAN_LOW, .pin = EXAMPLE_CAN_LOW_PIN, .reserved = {}};
			return {route};
		}

		vehiqlabs_vci_release release_of() noexcept
		{
			return {.major = EXAMPLE_RELEASE_MAJOR,
					.minor = EXAMPLE_RELEASE_MINOR,
					.patch = EXAMPLE_RELEASE_PATCH,
					.year = EXAMPLE_RELEASE_YEAR,
					.month = EXAMPLE_RELEASE_MONTH,
					.day = EXAMPLE_RELEASE_DAY,
					.reserved = {}};
		}

		std::mutex& instance_guard()
		{
			static std::mutex guard;
			return guard;
		}

		bool& is_instance_open()
		{
			static bool is_open = false;
			return is_open;
		}
	}

	Device::Device(Bus& shared, std::size_t own_port) noexcept : bus{shared}, port{own_port}
	{
	}

	result Device::close()
	{
		const std::scoped_lock lock{bus.guard};
		bus.is_device_open.at(port) = false;
		return vehiqlabs_VCI_OK;
	}

	std::uint64_t Device::capabilities() const noexcept
	{
		return module_types_of[devices_of[port].module_type].capabilities;
	}

	opening<Instance> Instance::open(const vehiqlabs_vci_host&, std::string_view config)
	{
		const answer<std::optional<std::uint64_t>> unplug_after = frames_until_unplug(config);
		if (!unplug_after)
			return std::unexpected{unplug_after.error()};
		const std::scoped_lock lock{instance_guard()};
		if (is_instance_open())
			return std::unexpected{vehiqlabs_VCI_IN_USE};
		auto instance = std::make_unique<Instance>();
		instance->bus.frames_until_unplug = *unplug_after;
		is_instance_open() = true;
		return instance;
	}

	Instance::~Instance()
	{
		const std::scoped_lock lock{instance_guard()};
		is_instance_open() = false;
	}

	std::array<vehiqlabs_vci_module_type, EXAMPLE_MODULE_TYPE_COUNT> Instance::module_types() noexcept
	{
		std::array<vehiqlabs_vci_module_type, EXAMPLE_MODULE_TYPE_COUNT> types{};
		for (std::size_t index = 0; index < types.size(); ++index) {
			types[index].capabilities = module_types_of[index].capabilities;
			module_types_of[index].name.write(types[index].name);
			text{EXAMPLE_VENDOR}.write(types[index].vendor);
		}
		return types;
	}

	answer<std::array<vehiqlabs_vci_route, 1>> Instance::module_routes(std::uint32_t type) noexcept
	{
		if (type >= EXAMPLE_MODULE_TYPE_COUNT)
			return std::unexpected{vehiqlabs_VCI_INVALID};
		return list_routes();
	}

	std::vector<vehiqlabs_vci_device_entry> Instance::devices()
	{
		const std::scoped_lock lock{bus.guard};
		std::vector<vehiqlabs_vci_device_entry> entries;
		if (bus.is_unplugged)
			return entries;
		for (std::size_t index = 0; index < EXAMPLE_DEVICE_COUNT; ++index) {
			vehiqlabs_vci_device_entry& entry = entries.emplace_back();
			entry.key = index + 1;
			entry.flags = vehiqlabs_VCI_DEVICE_ENTRY_FLAG_AVAILABLE;
			module_types_of.at(devices_of.at(index).module_type).name.write(entry.module_type);
			devices_of.at(index).name.write(entry.name);
		}
		return entries;
	}

	opening<Device> Instance::device_open(std::uint64_t key, vehiqlabs_vci_device_info& info)
	{
		const std::scoped_lock lock{bus.guard};
		if (bus.is_unplugged || key < 1 || key > EXAMPLE_DEVICE_COUNT)
			return std::unexpected{vehiqlabs_VCI_INVALID};
		const std::size_t port = key - 1;
		if (bus.is_device_open.at(port))
			return std::unexpected{vehiqlabs_VCI_IN_USE};
		auto device = std::make_unique<Device>(bus, port);
		bus.is_device_open.at(port) = true;
		info.hardware = release_of();
		info.firmware = release_of();
		module_types_of.at(devices_of.at(port).module_type).hardware_name.write(info.hardware_name);
		text{EXAMPLE_FIRMWARE_NAME}.write(info.firmware_name);
		return device;
	}
}

vehiqlabs_VCI_ENTRY(example_cpp_vci_entry)
{
	return vehiqlabs::vci::enter<example::Instance>(host, table);
}
