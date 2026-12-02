#ifndef vehiqlabs_VCI_BOUNDARY_HPP
#define vehiqlabs_VCI_BOUNDARY_HPP

#include "vehiqlabs_vci_channel_concepts.hpp"

#include <cstdint>
#include <memory>
#include <ranges>
#include <utility>

namespace vehiqlabs::vci::detail {
	template <class Object, class Handle>
	Object& object_of(Handle* handle) noexcept
	{
		return *reinterpret_cast<Object*>(handle);
	}

	template <class Handle, class Object>
	Handle* handle_of(Object* object) noexcept
	{
		return reinterpret_cast<Handle*>(object);
	}

	template <class F>
	result guarded(F&& call) noexcept
	{
#if defined(__cpp_exceptions) || defined(_CPPUNWIND)
		try {
			return std::forward<F>(call)();
		}
		catch (...) {
			return vehiqlabs_VCI_IO;
		}
#else
		return std::forward<F>(call)();
#endif
	}

	constexpr result failure_of(result error) noexcept
	{
		return error == vehiqlabs_VCI_OK ? vehiqlabs_VCI_IO : error;
	}

	template <class Record, class Listed>
	result list(const Listed& listed, Record* out, std::uint32_t capacity, std::uint32_t* count)
	{
		if constexpr (expected_of<std::remove_cvref_t<Listed>>::value) {
			if (!listed)
				return failure_of(listed.error());
			return list<Record>(*listed, out, capacity, count);
		}
		else {
			const auto total = std::ranges::size(listed);
			if (total > UINT32_MAX)
				return vehiqlabs_VCI_IO;
			std::uint32_t written = 0;
			for (auto&& record : listed) {
				if (written == capacity)
					break;
				out[written++] = record;
			}
			*count = static_cast<std::uint32_t>(total);
			return vehiqlabs_VCI_OK;
		}
	}

	template <class T>
	result give(answer<T> given, T* out)
	{
		if (!given)
			return failure_of(given.error());
		*out = *std::move(given);
		return vehiqlabs_VCI_OK;
	}

	inline result received(answer<std::size_t> taken, std::uint32_t capacity, std::uint32_t* count)
	{
		if (!taken)
			return failure_of(taken.error());
		if (*taken > capacity)
			return vehiqlabs_VCI_IO;
		*count = static_cast<std::uint32_t>(*taken);
		return vehiqlabs_VCI_OK;
	}

	class channel_box {
	public:
		using flusher = result (*)(channel_box& box) noexcept;

		channel_box(std::uint64_t granted, flusher flush_function) noexcept : capabilities{granted}, flush{flush_function}
		{
		}

		channel_box(const channel_box&) = delete;
		channel_box& operator=(const channel_box&) = delete;
		virtual ~channel_box() = default;

		virtual result close() noexcept = 0;
		virtual result wait(std::uint64_t timeout_ns) noexcept = 0;
		virtual void wake() noexcept = 0;

		const std::uint64_t capabilities;
		const flusher flush;
	};

	template <class C>
	class channel_of final : public channel_box {
	public:
		channel_of(std::unique_ptr<C> opened, std::uint64_t granted) noexcept : channel_box{granted, flusher_of()}, object{std::move(opened)}
		{
		}

		C& get() noexcept
		{
			return *object;
		}

		result close() noexcept override
		{
			if constexpr (has_close<C>)
				return guarded([this] { return object->close(); });
			else
				return vehiqlabs_VCI_OK;
		}

		result wait(std::uint64_t timeout_ns) noexcept override
		{
			return guarded([this, timeout_ns] { return object->wait(timeout_ns); });
		}

		void wake() noexcept override
		{
			(void)guarded([this] {
				object->wake();
				return vehiqlabs_VCI_OK;
			});
		}

	private:
		static result flush_object(channel_box& box) noexcept
		{
			return guarded([&box] { return static_cast<channel_of&>(box).object->flush(); });
		}

		static consteval flusher flusher_of() noexcept
		{
			if constexpr (has_flush<C>)
				return flush_object;
			else
				return nullptr;
		}

		std::unique_ptr<C> object;
	};

	template <class C>
	C& channel_from(vehiqlabs_vci_channel* handle) noexcept
	{
		return static_cast<channel_of<C>&>(object_of<channel_box>(handle)).get();
	}

	inline std::uint64_t capabilities_of(vehiqlabs_vci_channel* handle) noexcept
	{
		return object_of<channel_box>(handle).capabilities;
	}

	template <class Opened>
	result open_channel(Opened opened, std::uint64_t capabilities, const vehiqlabs_vci_channel_info& filled, vehiqlabs_vci_channel** channel,
						vehiqlabs_vci_channel_info* info)
	{
		if (!opened)
			return failure_of(opened.error());
		if (*opened == nullptr)
			return vehiqlabs_VCI_IO;
		using opened_class = typename opened_of<Opened>::type;
		std::unique_ptr<channel_box> box = std::make_unique<channel_of<opened_class>>(std::move(*opened), capabilities);
		*info = filled;
		*channel = handle_of<vehiqlabs_vci_channel>(box.release());
		return vehiqlabs_VCI_OK;
	}
}

#endif
