#ifndef vehiqlabs_VCI_TEXT_HPP
#define vehiqlabs_VCI_TEXT_HPP

#include <vehiqlabs_vci.h>

#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <memory>
#include <optional>
#include <span>
#include <string_view>

#if !defined(__cpp_lib_expected) || __cpp_lib_expected < 202202L
#error "vehiqlabs_vci.hpp needs C++23 with std::expected; Clang before 19 has it with libc++ only"
#endif

namespace vehiqlabs::vci {
	using result = std::int32_t;

	template <class T>
	using answer = std::expected<T, result>;

	template <class T>
	using opening = answer<std::unique_ptr<T>>;

	namespace detail {
		void a_text_holds_1_to_63_printable_ascii_characters_without_apostrophe() noexcept;
	}

	class text {
	public:
		template <std::convertible_to<std::string_view> Literal>
		consteval explicit text(const Literal& literal)
		{
			if (!fill(literal))
				detail::a_text_holds_1_to_63_printable_ascii_characters_without_apostrophe();
		}

		static constexpr std::optional<text> of(std::string_view value) noexcept
		{
			text made;
			if (!made.fill(value))
				return std::nullopt;
			return made;
		}

		constexpr std::string_view view() const noexcept
		{
			return {bytes.data(), static_cast<std::size_t>(std::ranges::find(bytes, '\0') - bytes.begin())};
		}

		constexpr void write(std::span<char, vehiqlabs_VCI_TEXT_SIZE> field) const noexcept
		{
			std::ranges::copy(bytes, field.begin());
		}

	private:
		constexpr text() noexcept = default;

		constexpr bool fill(std::string_view value) noexcept
		{
			const bool is_text = !value.empty() && value.size() < bytes.size() &&
								 std::ranges::all_of(value, [](char character) { return character >= 0x20 && character <= 0x7E && character != '\''; });
			if (is_text)
				std::ranges::copy(value, bytes.begin());
			return is_text;
		}

		std::array<char, vehiqlabs_VCI_TEXT_SIZE> bytes{};
	};

}

#endif
