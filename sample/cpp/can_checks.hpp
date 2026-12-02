#ifndef EXAMPLE_CAN_CHECKS_HPP
#define EXAMPLE_CAN_CHECKS_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vehiqlabs_vci.hpp>

namespace example {
	struct can_rates {
		std::uint32_t lowest;
		std::uint32_t highest;
		std::uint32_t data_highest;
	};

	template <class T>
	bool is_zero(const T& value) noexcept
	{
		return std::ranges::all_of(std::as_bytes(std::span{&value, 1}), [](std::byte byte) { return byte == std::byte{}; });
	}

	inline bool is_frame_length(std::uint32_t length, bool is_fd) noexcept
	{
		constexpr std::array fd_lengths{12u, 16u, 20u, 24u, 32u, 48u, 64u};
		if (length <= 8)
			return true;
		return is_fd && std::ranges::find(fd_lengths, length) != fd_lengths.end();
	}

	inline vehiqlabs::vci::result timing_check(const vehiqlabs_vci_can_timing& timing, std::uint32_t lowest, std::uint32_t highest) noexcept
	{
		if (timing.bit_rate == 0 || timing.sample_point == 0 || timing.sample_point >= 1000 || timing.jump_width == 0 || timing.jump_width >= 1000 ||
			(timing.samples != 1 && timing.samples != 3) || !is_zero(timing.reserved))
			return vehiqlabs_VCI_INVALID;
		return timing.bit_rate < lowest || timing.bit_rate > highest ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
	}

	inline vehiqlabs::vci::result timings_check(std::uint32_t setup_flags, const vehiqlabs_vci_can_timing& nominal, const vehiqlabs_vci_can_timing& data,
												const can_rates& rates) noexcept
	{
		const vehiqlabs::vci::result nominal_result = timing_check(nominal, rates.lowest, rates.highest);
		vehiqlabs::vci::result data_result = is_zero(data) ? vehiqlabs_VCI_OK : vehiqlabs_VCI_INVALID;
		if ((setup_flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0)
			data_result = timing_check(data, nominal.bit_rate, rates.data_highest);
		if (nominal_result == vehiqlabs_VCI_INVALID || data_result == vehiqlabs_VCI_INVALID)
			return vehiqlabs_VCI_INVALID;
		return nominal_result != vehiqlabs_VCI_OK ? nominal_result : data_result;
	}

	inline bool has_valid_fields(const vehiqlabs_vci_can_setup& setup) noexcept
	{
		constexpr std::uint32_t known = vehiqlabs_VCI_CAN_SETUP_FLAG_LISTEN_ONLY | vehiqlabs_VCI_CAN_SETUP_FLAG_STOP_AT_OWN_ERROR |
										vehiqlabs_VCI_CAN_SETUP_FLAG_ONE_SHOT | vehiqlabs_VCI_CAN_SETUP_FLAG_FD;
		const bool is_termination = setup.termination >= vehiqlabs_VCI_CAN_TERMINATION_NONE && setup.termination <= vehiqlabs_VCI_CAN_TERMINATION_120_OHM;
		const bool is_compensation = setup.delay_compensation == vehiqlabs_VCI_CAN_DELAY_COMPENSATION_OFF
										 ? setup.delay_offset_ns == 0
										 : setup.delay_compensation <= vehiqlabs_VCI_CAN_DELAY_COMPENSATION_FIXED &&
											   (setup.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) != 0 && setup.delay_offset_ns != 0;
		return (setup.flags & ~known) == 0 && is_zero(setup.reserved) && is_termination && is_compensation;
	}

	inline vehiqlabs::vci::result frame_check(const vehiqlabs_vci_can_frame& frame) noexcept
	{
		constexpr std::uint32_t known =
			vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED | vehiqlabs_VCI_CAN_FRAME_FLAG_FD | vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH;
		const bool is_fd = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0;
		const std::uint32_t highest_id = (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED) != 0 ? 0x1FFFFFFFu : 0x7FFu;
		if ((frame.flags & ~known) != 0 || frame.reserved != 0 || frame.id > highest_id || !is_frame_length(frame.length, is_fd) ||
			(!is_fd && (frame.flags & vehiqlabs_VCI_CAN_FRAME_FLAG_BIT_RATE_SWITCH) != 0) ||
			!std::ranges::all_of(std::span{frame.data}.subspan(frame.length), [](std::uint8_t byte) { return byte == 0; }))
			return vehiqlabs_VCI_INVALID;
		return is_fd ? vehiqlabs_VCI_UNSUPPORTED : vehiqlabs_VCI_OK;
	}
}

#endif
