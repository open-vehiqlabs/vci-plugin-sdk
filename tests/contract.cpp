#include "contract.hpp"

#include <array>
#include <charconv>
#include <cstdint>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>

namespace contract_test {
	namespace {
		struct step {
			const char* name;
			outcome (*run)(session& tested);
			bool (*applies)(const session& tested);
		};

		bool always(const session&)
		{
			return true;
		}

		bool has_identity(const session& tested)
		{
			return tested.table.device_identity != nullptr;
		}

		bool has_can(const session& tested)
		{
			return has(tested.usable_groups & type_of(tested).capabilities, vehiqlabs_VCI_CAP_CAN);
		}

		bool has_uart(const session& tested)
		{
			return has(tested.usable_groups & type_of(tested).capabilities, vehiqlabs_VCI_CAP_UART);
		}

		constexpr std::array steps{
			step{"entry", check_entry, always},
			step{"table", check_table, always},
			step{"module types and routes", check_module_types, always},
			step{"devices", check_devices, always},
			step{"device open", open_devices, always},
			step{"identity", check_identity, has_identity},
			step{"CAN setups", check_can_setups, has_can},
			step{"CAN channels", check_can, has_can},
			step{"UART setups", check_uart_setups, has_uart},
			step{"UART channels", check_uart, has_uart},
			step{"close", close_all, always},
		};

		template <class Number>
		std::optional<Number> number_of(std::string_view text)
		{
			const bool is_hex = text.starts_with("0x");
			const std::string_view digits = is_hex ? text.substr(2) : text;
			Number value{};
			const auto [end, error] = std::from_chars(digits.data(), digits.data() + digits.size(), value, is_hex ? 16 : 10);
			if (digits.empty() || error != std::errc{} || end != digits.data() + digits.size())
				return std::nullopt;
			return value;
		}

		std::optional<options> options_of(int argc, char** argv)
		{
			if (argc < 2)
				return std::nullopt;
			options chosen;
			chosen.plugin = argv[1];
			for (int index = 2; index < argc; ++index) {
				const std::string_view option = argv[index];
				if (option == "--acknowledged") {
					chosen.is_acknowledged = true;
					continue;
				}
				if (index + 1 == argc)
					return std::nullopt;
				const std::string_view value = argv[++index];
				if (option == "--config")
					chosen.config = value;
				else if (option == "--device" && number_of<std::uint64_t>(value))
					chosen.device = number_of<std::uint64_t>(value);
				else if (option == "--partner" && number_of<std::uint64_t>(value))
					chosen.partner_device = number_of<std::uint64_t>(value);
				else if (option == "--partner-controller" && number_of<std::uint32_t>(value))
					chosen.partner_controller = number_of<std::uint32_t>(value);
				else
					return std::nullopt;
			}
			if (chosen.partner_device && chosen.partner_controller)
				return std::nullopt;
			return chosen;
		}

		int run_with(const options& chosen)
		{
			session tested;
			tested.chosen = chosen;
			tested.entry = entry_of(chosen.plugin);
			if (tested.entry == nullptr) {
				std::cerr << chosen.plugin << " does not load or exports no vehiqlabs_vci_entry\n";
				return 2;
			}
			for (const step& next : steps) {
				if (!next.applies(tested)) {
					std::cout << "SKIP " << next.name << ": the tested module type does not declare it\n";
					continue;
				}
				const int before = failures();
				const outcome result = next.run(tested);
				if (result == outcome::failed || failures() != before) {
					std::cout << "stopped at the step that failed: " << next.name << '\n';
					(void)close_all(tested);
					return 1;
				}
				std::cout << (result == outcome::passed ? "PASS " : "SKIP ") << next.name << '\n';
			}
			std::cout << "the plug-in keeps every part of the contract that this test checks\n";
			return 0;
		}

		int run(int argc, char** argv)
		{
			const std::optional<options> chosen = options_of(argc, argv);
			if (!chosen) {
				std::cerr << "usage: contract <plug-in file> [--config <text>] [--device <key>] [--partner <key> | --partner-controller <controller>] "
							 "[--acknowledged]\n";
				return 2;
			}
			return run_with(*chosen);
		}
	}
}

int main(int argc, char** argv)
{
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
	try {
		return contract_test::run(argc, argv);
	}
	catch (...) {
		std::cerr << "an exception left the test\n";
		return 1;
	}
#else
	return contract_test::run(argc, argv);
#endif
}
