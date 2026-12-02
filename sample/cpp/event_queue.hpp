#ifndef EXAMPLE_EVENT_QUEUE_HPP
#define EXAMPLE_EVENT_QUEUE_HPP

#include <vehiqlabs_vci.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <span>

namespace example {
	class EventQueue {
	public:
		EventQueue(std::mutex& shared_guard, std::condition_variable& shared_changed, std::size_t own_capacity) noexcept
			: guard{shared_guard}, changed{shared_changed}, capacity{own_capacity}
		{
		}

		bool has_room(std::size_t count) const noexcept
		{
			return events.size() + count <= capacity;
		}

		void push(const vehiqlabs_vci_can_event& event)
		{
			if (events.size() == capacity)
				is_overrun = true;
			else
				events.push_back(event);
		}

		std::size_t take(std::span<vehiqlabs_vci_can_event> taken, const vehiqlabs_vci_can_event& overrun)
		{
			std::size_t count = 0;
			while (count < taken.size())
				if (!events.empty()) {
					taken[count++] = events.front();
					events.pop_front();
				}
				else if (is_overrun) {
					is_overrun = false;
					taken[count++] = overrun;
				}
				else
					break;
			return count;
		}

		void wait(std::uint64_t timeout_ns, std::uint64_t longest_ns)
		{
			std::unique_lock lock{guard};
			const std::chrono::nanoseconds limit{static_cast<std::chrono::nanoseconds::rep>(std::min(timeout_ns, longest_ns))};
			if (timeout_ns > 0)
				(void)changed.wait_for(lock, limit, [this] { return !events.empty() || is_overrun || is_woken; });
			is_woken = false;
		}

		void wake()
		{
			const std::scoped_lock lock{guard};
			is_woken = true;
			changed.notify_all();
		}

	private:
		std::mutex& guard;
		std::condition_variable& changed;
		const std::size_t capacity;
		std::deque<vehiqlabs_vci_can_event> events;
		bool is_overrun = false;
		bool is_woken = false;
	};
}

#endif
