#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string_view>
#include <vehiqlabs_vci.h>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dlfcn.h>
#endif

namespace {
	int failures = 0;

	void expect(bool is_met, const char* what)
	{
		if (!is_met) {
			std::fprintf(stderr, "FAIL %s\n", what);
			++failures;
		}
	}

	vehiqlabs_vci_entry_function entry_of(const char* path)
	{
#if defined(_WIN32)
		const HMODULE library = LoadLibraryA(path);
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(reinterpret_cast<void (*)()>(GetProcAddress(library, "vehiqlabs_vci_entry")));
#else
		void* const library = dlopen(path, RTLD_NOW | RTLD_LOCAL);
		if (library == nullptr)
			return nullptr;
		return reinterpret_cast<vehiqlabs_vci_entry_function>(dlsym(library, "vehiqlabs_vci_entry"));
#endif
	}

	vehiqlabs_vci_host host_of(std::string_view config)
	{
		vehiqlabs_vci_host host{};
		host.size = sizeof host;
		host.abi_major = vehiqlabs_VCI_ABI_MAJOR;
		host.abi_minor = vehiqlabs_VCI_ABI_MINOR;
		host.revisions[vehiqlabs_VCI_GROUP_CAN] = vehiqlabs_VCI_REVISION_CAN;
		host.revisions[vehiqlabs_VCI_GROUP_UART] = vehiqlabs_VCI_REVISION_UART;
		std::memcpy(host.config, config.data(), config.size());
		return host;
	}

	int32_t enter(vehiqlabs_vci_entry_function entry, std::string_view config, vehiqlabs_vci_table& table)
	{
		const vehiqlabs_vci_host host = host_of(config);
		table = vehiqlabs_vci_table{};
		table.size = sizeof table;
		return entry(&host, &table);
	}

	vehiqlabs_vci_device* open_device(const vehiqlabs_vci_table& table, std::uint64_t key)
	{
		vehiqlabs_vci_device* device = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, key, &device, &info) == vehiqlabs_VCI_OK, "a listed device opens");
		return device;
	}

	vehiqlabs_vci_can_setup can_setup(std::uint32_t pin_high, std::uint32_t pin_low)
	{
		vehiqlabs_vci_can_setup setup{};
		setup.nominal = {.bit_rate = 500'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		setup.bus = vehiqlabs_VCI_BUS_CAN_HIGH_SPEED;
		setup.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
		setup.pin_high = pin_high;
		setup.pin_low = pin_low;
		setup.termination = vehiqlabs_VCI_CAN_TERMINATION_NONE;
		return setup;
	}

	vehiqlabs_vci_uart_setup k_line_setup()
	{
		vehiqlabs_vci_uart_setup setup{};
		setup.baud_rate = 10'400;
		setup.bus = vehiqlabs_VCI_BUS_K_LINE;
		setup.data_bits = 8;
		setup.parity = vehiqlabs_VCI_UART_PARITY_NONE;
		setup.stop_bits = 1;
		setup.pull_up = vehiqlabs_VCI_UART_PULL_UP_12_V;
		setup.connector = vehiqlabs_VCI_CONNECTOR_VEHICLE;
		setup.pin_primary = 7;
		return setup;
	}

	vehiqlabs_vci_can_frame frame_of(std::uint32_t id, std::uint32_t length)
	{
		vehiqlabs_vci_can_frame frame{};
		frame.id = id;
		frame.length = length;
		for (std::uint32_t index = 0; index < length; ++index)
			frame.data[index] = static_cast<std::uint8_t>(index + 1);
		return frame;
	}

	void check_module_types(const vehiqlabs_vci_table& table, std::string_view full, std::string_view basic, std::uint64_t missing)
	{
		std::array<vehiqlabs_vci_module_type, 4> types{};
		std::uint32_t count = 0;
		expect(table.module_types(table.instance, types.data(), static_cast<std::uint32_t>(types.size()), &count) == vehiqlabs_VCI_OK && count == 2,
			   "two module types are listed");
		expect(std::string_view{types[0].name} == full && std::string_view{types[1].name} == basic, "the module types have their names");
		expect(std::string_view{types[0].vendor} == "Example", "the vendor is Example");
		expect((types[0].capabilities & missing) == missing && (types[1].capabilities & missing) == 0, "the basic type lacks its capabilities");
		expect((types[0].capabilities | types[1].capabilities) == table.capabilities, "the table declares every capability of a module type");
		std::array<vehiqlabs_vci_device_entry, 4> entries{};
		expect(table.devices(table.instance, entries.data(), static_cast<std::uint32_t>(entries.size()), &count) == vehiqlabs_VCI_OK && count == 2,
			   "two devices are listed");
		expect(std::string_view{entries[0].module_type} == full && std::string_view{entries[1].module_type} == basic,
			   "each device names its module type");
		std::array<vehiqlabs_vci_route, 4> routes{};
		expect(table.module_routes(table.instance, 2, routes.data(), static_cast<std::uint32_t>(routes.size()), &count) == vehiqlabs_VCI_INVALID,
			   "a third module type is invalid");
	}

	void check_c_can(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		vehiqlabs_vci_can_setup setup = can_setup(6, 14);
		vehiqlabs_vci_channel* sender = nullptr;
		vehiqlabs_vci_channel* receiver = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK, "a CAN channel opens");
		expect(info.flags == vehiqlabs_VCI_CHANNEL_FLAG_ECHO && info.time_source == vehiqlabs_VCI_TIME_HARDWARE && info.time_resolution_ns == 1'000 &&
				   info.delivery_latency_ns == 1'000'000,
			   "the channel information declares echoes, hardware time and a delivery latency of 1 ms");
		expect(table.can_open(full, &setup, &receiver, &info) == vehiqlabs_VCI_CONFLICT, "a second channel on the CAN controller conflicts");
		expect(table.can_open(basic, &setup, &receiver, &info) == vehiqlabs_VCI_OK, "the partner opens a CAN channel");

		std::uint32_t status = 0;
		vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 3);
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame is sent");
		std::array<vehiqlabs_vci_can_event, 8> events{};
		std::uint32_t count = 0;
		expect(table.can_receive(receiver, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 1 &&
				   events[0].kind == vehiqlabs_VCI_EVENT_FRAME && events[0].frame.id == 0x7E0 && events[0].frame.data[2] == 3 &&
				   (events[0].flags & vehiqlabs_VCI_EVENT_FLAG_TIMESTAMP) != 0,
			   "the partner receives the frame with a timestamp");
		expect(table.can_receive(sender, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 1 &&
				   events[0].kind == vehiqlabs_VCI_EVENT_ECHO,
			   "the sender receives the echo");

		frame.data[5] = 0xFF;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a byte after the length is invalid");
		frame = frame_of(0x7E0, 12);
		frame.flags = vehiqlabs_VCI_CAN_FRAME_FLAG_FD;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_UNSUPPORTED, "a CAN FD frame on a classic channel is unsupported");

		const vehiqlabs_vci_can_timing slower{.bit_rate = 250'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing too_slow{.bit_rate = 5'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing none{};
		expect(table.can_set_timing(sender, &too_slow, &none) == vehiqlabs_VCI_UNSUPPORTED, "a rate below the route is unsupported");
		expect(table.can_set_timing(sender, &too_slow, &slower) == vehiqlabs_VCI_INVALID,
			   "a data timing on a classic channel is invalid even when the rate is unsupported");
		expect(table.can_set_timing(sender, &slower, &none) == vehiqlabs_VCI_OK, "the full module type changes the timing");
		expect(table.can_set_timing(receiver, &slower, &none) == vehiqlabs_VCI_UNSUPPORTED, "the basic module type cannot change the timing");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK && table.channel_close(receiver) == vehiqlabs_VCI_OK, "the CAN channels close");

		setup = can_setup(3, 11);
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK, "the second CAN route opens");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK, "the second CAN route closes");
		setup = can_setup(6, 14);
		setup.flags = vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
		setup.data = {.bit_rate = 2'000'000, .sample_point = 750, .jump_width = 100, .samples = 1, .reserved = {}};
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK &&
				   info.flags == (vehiqlabs_VCI_CHANNEL_FLAG_ECHO | vehiqlabs_VCI_CAN_CHANNEL_FLAG_FD),
			   "a CAN FD channel declares it");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK, "the CAN FD channel closes");
		setup = can_setup(7, 0);
		setup.bus = vehiqlabs_VCI_BUS_K_LINE;
		expect(table.can_check(full, &setup) == vehiqlabs_VCI_INVALID, "CAN on the pin of the K-line route is invalid");
		setup = can_setup(6, 14);
		setup.nominal.bit_rate = 5'000;
		setup.data.bit_rate = 1;
		expect(table.can_check(full, &setup) == vehiqlabs_VCI_INVALID, "an invalid data timing comes before an unsupported rate");
	}

	void check_c_uart(const vehiqlabs_vci_table& table, vehiqlabs_vci_device* full, vehiqlabs_vci_device* basic)
	{
		const vehiqlabs_vci_uart_setup setup = k_line_setup();
		vehiqlabs_vci_channel* sender = nullptr;
		vehiqlabs_vci_channel* receiver = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.uart_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK && info.delivery_latency_ns == 1'000'000, "a K-line channel opens");
		expect(table.uart_open(basic, &setup, &receiver, &info) == vehiqlabs_VCI_OK, "the partner opens a K-line channel");

		auto pattern = std::make_unique<vehiqlabs_vci_uart_pattern>();
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD;
		pattern->address = 0x33;
		std::uint32_t status = 0;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK, "a 5 baud address is sent");
		std::array<vehiqlabs_vci_uart_event, 8> events{};
		std::uint32_t count = 0;
		expect(table.uart_receive(receiver, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 1 &&
				   events[0].kind == vehiqlabs_VCI_UART_EVENT_BYTE && events[0].value == 0x33 &&
				   (events[0].flags & vehiqlabs_VCI_UART_EVENT_FLAG_FIVE_BAUD) != 0,
			   "the partner receives the address at 5 baud");
		expect(table.uart_receive(sender, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 3 &&
				   events[0].kind == vehiqlabs_VCI_UART_EVENT_START && events[1].kind == vehiqlabs_VCI_EVENT_ECHO &&
				   events[2].kind == vehiqlabs_VCI_UART_EVENT_DONE && events[0].timestamp_ns <= events[1].timestamp_ns &&
				   events[1].timestamp_ns <= events[2].timestamp_ns,
			   "the sender receives start, echo and done in time order");

		pattern->flags = vehiqlabs_VCI_UART_PATTERN_FLAG_AUTO_BAUD;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_UNSUPPORTED, "baud rate detection is unsupported");
		*pattern = vehiqlabs_vci_uart_pattern{};
		pattern->kind = vehiqlabs_VCI_UART_PATTERN_BYTES;
		pattern->length = 2;
		pattern->data[0] = 0x81;
		pattern->data[1] = 0x1FF;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "a character wider than the data bits is invalid");
		pattern->data[1] = 0x11;
		pattern->data[2] = 0x01;
		expect(table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_INVALID, "a character after the length is invalid");
		pattern->data[2] = 0;

		bool is_sending = true;
		for (int index = 0; index < 200 && is_sending; ++index) {
			is_sending = table.uart_send(sender, pattern.get(), &status) == vehiqlabs_VCI_OK;
			while (table.uart_receive(sender, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count != 0) {
			}
		}
		expect(is_sending, "patterns are sent while the sender reads its own events");
		bool has_overrun = false;
		while (table.uart_receive(receiver, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count != 0)
			for (std::uint32_t index = 0; index < count; ++index)
				has_overrun = has_overrun || (events[index].kind == vehiqlabs_VCI_EVENT_FAULT && events[index].code == vehiqlabs_VCI_FAULT_BUS);
		expect(has_overrun, "a full queue of the partner ends in a bus fault");
		expect(table.uart_set_baud_rate(sender, 9'600) == vehiqlabs_VCI_OK, "the full module type changes the baud rate");
		expect(table.uart_set_baud_rate(receiver, 9'600) == vehiqlabs_VCI_UNSUPPORTED, "the basic module type cannot change the baud rate");

		expect(table.channel_wait(sender, 0) == vehiqlabs_VCI_OK, "a wait without timeout returns");
		table.channel_wake(sender);
		expect(table.channel_wait(sender, vehiqlabs_VCI_WAIT_FOREVER) == vehiqlabs_VCI_OK, "a wait after a wake returns");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK && table.channel_close(receiver) == vehiqlabs_VCI_OK, "the K-line channels close");
	}

	void check_c_sample(vehiqlabs_vci_entry_function entry)
	{
		vehiqlabs_vci_host short_host = host_of("");
		short_host.size = 4;
		vehiqlabs_vci_table table{};
		table.size = sizeof table;
		expect(entry(&short_host, &table) == vehiqlabs_VCI_INVALID, "a host record without its version is invalid");
		expect(enter(entry, "", table) == vehiqlabs_VCI_OK, "the entry opens an instance");
		vehiqlabs_vci_table second{};
		expect(enter(entry, "", second) == vehiqlabs_VCI_IN_USE, "a second instance is in use");
		expect(table.channel_flush == nullptr && (table.capabilities & vehiqlabs_VCI_CAP_FLUSH) == 0, "flush is not declared");
		check_module_types(table, "Example_Loopback", "Example_Loopback_Basic",
						   vehiqlabs_VCI_CAP_IDENTITY | vehiqlabs_VCI_CAP_CAN_RETIME | vehiqlabs_VCI_CAP_UART_RETIME);

		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		vehiqlabs_vci_device* again = nullptr;
		vehiqlabs_vci_device_info info{};
		expect(table.device_open(table.instance, 1, &again, &info) == vehiqlabs_VCI_IN_USE, "an open device is in use");
		expect(table.device_open(table.instance, 3, &again, &info) == vehiqlabs_VCI_INVALID, "an unknown key is invalid");
		vehiqlabs_vci_device_identity identity{};
		expect(table.device_identity(full, &identity) == vehiqlabs_VCI_OK && std::string_view{identity.serial} == "EXAMPLE-0001",
			   "the full module type gives its serial number");
		expect(table.device_identity(basic, &identity) == vehiqlabs_VCI_UNSUPPORTED, "the basic module type has no identity");

		check_c_can(table, full, basic);
		check_c_uart(table, full, basic);

		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
		expect(enter(entry, "", second) == vehiqlabs_VCI_OK && second.close(second.instance) == vehiqlabs_VCI_OK, "a new instance opens after close");
	}

	void check_unplug(vehiqlabs_vci_entry_function entry)
	{
		vehiqlabs_vci_table table{};
		expect(enter(entry, "unplug-after=2", table) == vehiqlabs_VCI_OK, "the entry accepts unplug-after");
		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		const vehiqlabs_vci_can_setup setup = can_setup(6, 14);
		vehiqlabs_vci_channel* sender = nullptr;
		vehiqlabs_vci_channel* receiver = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK && table.can_open(basic, &setup, &receiver, &info) == vehiqlabs_VCI_OK,
			   "both devices open a CAN channel");
		const vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 1);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "the first frame is sent");
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "the second frame is sent");
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_LOST, "a frame after the unplug is lost");
		std::array<vehiqlabs_vci_can_event, 8> events{};
		std::uint32_t count = 0;
		expect(table.can_receive(receiver, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 3 &&
				   events[2].kind == vehiqlabs_VCI_EVENT_FAULT && events[2].code == vehiqlabs_VCI_FAULT_LOST,
			   "the partner reports the lost device after its two frames");
		expect(table.devices(table.instance, nullptr, 0, &count) == vehiqlabs_VCI_OK && count == 0, "an unplugged device leaves the listing");
		vehiqlabs_vci_device* gone = nullptr;
		vehiqlabs_vci_device_info device_info{};
		expect(table.device_open(table.instance, 1, &gone, &device_info) == vehiqlabs_VCI_INVALID, "an unplugged device does not open");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK && table.channel_close(receiver) == vehiqlabs_VCI_OK, "closing a lost channel answers");
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "closing a lost device answers");
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");
	}

	void check_cpp_sample(vehiqlabs_vci_entry_function entry)
	{
		vehiqlabs_vci_table table{};
		expect(enter(entry, "unplug-after=x", table) == vehiqlabs_VCI_INVALID, "an unplug count that is no number is invalid");
		expect(enter(entry, "other", table) == vehiqlabs_VCI_INVALID, "an unknown configuration is invalid");
		expect(enter(entry, "", table) == vehiqlabs_VCI_OK, "the entry opens an instance");
		check_module_types(table, "Example_Can", "Example_Can_Basic", vehiqlabs_VCI_CAP_CAN_RETIME);

		vehiqlabs_vci_device* const full = open_device(table, 1);
		vehiqlabs_vci_device* const basic = open_device(table, 2);
		const vehiqlabs_vci_can_setup setup = can_setup(6, 14);
		vehiqlabs_vci_channel* sender = nullptr;
		vehiqlabs_vci_channel* receiver = nullptr;
		vehiqlabs_vci_channel_info info{};
		expect(table.can_open(full, &setup, &sender, &info) == vehiqlabs_VCI_OK && info.delivery_latency_ns == 1'000'000,
			   "a CAN channel opens with a delivery latency of 1 ms");
		expect(table.can_open(basic, &setup, &receiver, &info) == vehiqlabs_VCI_OK, "the partner opens a CAN channel");
		vehiqlabs_vci_can_frame frame = frame_of(0x7E0, 2);
		std::uint32_t status = 0;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_OK, "a frame is sent");
		std::array<vehiqlabs_vci_can_event, 8> events{};
		std::uint32_t count = 0;
		expect(table.can_receive(receiver, events.data(), static_cast<std::uint32_t>(events.size()), &count) == vehiqlabs_VCI_OK && count == 1 &&
				   events[0].kind == vehiqlabs_VCI_EVENT_FRAME,
			   "the partner receives the frame");
		frame.data[4] = 0xFF;
		expect(table.can_transmit(sender, &frame, &status) == vehiqlabs_VCI_INVALID, "a byte after the length is invalid");
		const vehiqlabs_vci_can_timing slower{.bit_rate = 250'000, .sample_point = 800, .jump_width = 100, .samples = 1, .reserved = {}};
		const vehiqlabs_vci_can_timing none{};
		expect(table.can_set_timing(sender, &slower, &none) == vehiqlabs_VCI_OK, "the full module type changes the timing");
		expect(table.can_set_timing(receiver, &slower, &none) == vehiqlabs_VCI_UNSUPPORTED, "the basic module type cannot change the timing");
		expect(table.channel_close(sender) == vehiqlabs_VCI_OK && table.channel_close(receiver) == vehiqlabs_VCI_OK, "the CAN channels close");
		expect(table.device_close(full) == vehiqlabs_VCI_OK && table.device_close(basic) == vehiqlabs_VCI_OK, "the devices close");
		expect(table.close(table.instance) == vehiqlabs_VCI_OK, "the instance closes");

		check_unplug(entry);
	}
}

int main(int argc, char** argv)
{
	if (argc != 3) {
		std::fprintf(stderr, "usage: %s <plug-in file> example_vci|example_cpp_vci\n", argv[0]);
		return 2;
	}
	const vehiqlabs_vci_entry_function entry = entry_of(argv[1]);
	if (entry == nullptr) {
		std::fprintf(stderr, "%s does not load or has no entry\n", argv[1]);
		return 2;
	}
	const std::string_view sample{argv[2]};
	if (sample == "example_vci")
		check_c_sample(entry);
	else if (sample == "example_cpp_vci")
		check_cpp_sample(entry);
	else
		expect(false, "the sample is example_vci or example_cpp_vci");
	if (failures != 0)
		return 1;
	std::printf("every check of %s passed\n", argv[2]);
	return 0;
}
