#!/bin/sh
set -eu

work=${1:-build-variants}
rm -rf "$work"
mkdir -p "$work"
c++ -std=c++23 -Iinclude tests/contract*.cpp -o "$work/contract" -ldl -pthread

patch() {
	python3 - "$1" "$2" "$3" <<'PYTHON'
import sys

path, old, new = sys.argv[1:4]
text = open(path).read()
if old not in text:
	sys.exit('the variant no longer applies to ' + path)
open(path, 'w').write(text.replace(old, new, 1))
PYTHON
}

copy_sample() {
	rm -rf "$work/$1"
	cp -r sample "$work/$1"
}

build_sample() {
	cc -std=c11 -fPIC -shared -fvisibility=hidden -Iinclude "$work/$1"/*.c -o "$work/$1.so" -lpthread
}

failed=0
expect_pass() {
	name=$1
	shift
	if "$work/contract" "$work/$name.so" "$@" > "$work/$name.log"; then
		echo "$name: passes, as the contract allows"
	else
		echo "$name: fails, although the contract allows it"
		cat "$work/$name.log"
		failed=1
	fi
}

expect_failure() {
	name=$1
	message=$2
	shift 2
	if ! "$work/contract" "$work/$name.so" "$@" > "$work/$name.log" && grep -q "FAIL $message" "$work/$name.log"; then
		echo "$name: fails with \"$message\", as the contract requires"
	else
		echo "$name: does not fail with \"$message\""
		cat "$work/$name.log"
		failed=1
	fi
}

copy_sample one_at_a_time
patch "$work/one_at_a_time/can.c" 'else if (channel->count + EXAMPLE_OWN_EVENTS_PER_FRAME > EXAMPLE_QUEUE_CAPACITY)' 'else if (channel->count != 0)'
patch "$work/one_at_a_time/uart.c" 'channel->count + own_events_of(pattern) > EXAMPLE_QUEUE_CAPACITY ?' 'channel->count != 0 ?'
build_sample one_at_a_time
expect_pass one_at_a_time --partner 2

rm -rf "$work/late_events"
mkdir -p "$work/late_events"
cp tests/two_port.hpp tests/two_port.cpp tests/two_port_instance.cpp "$work/late_events/"
late="$work/late_events/two_port.cpp"
patch "$late" '	void Can::deliver(' '	namespace {
		std::chrono::steady_clock::time_point delivered_at;
	}

	void Can::deliver('
patch "$late" '		hardware.changed.notify_all();
	}' '		delivered_at = std::chrono::steady_clock::now();
		hardware.changed.notify_all();
	}'
patch "$late" '		const std::scoped_lock lock{hardware.guard};
		return queue.take(' '		const std::scoped_lock lock{hardware.guard};
		if (std::chrono::steady_clock::now() - delivered_at < std::chrono::milliseconds{5})
			return std::size_t{0};
		return queue.take('
patch "$late" '		queue.wait(timeout_ns, longest_wait_ns);' '		if (timeout_ns == 1)
			queue.wait(timeout_ns, longest_wait_ns);'
patch "$late" '		info.time_resolution_ns = 1;' '		info.time_resolution_ns = 1;
		info.delivery_latency_ns = 10000000;'
c++ -std=c++23 -fPIC -shared -fvisibility=hidden -Iinclude -Isample/cpp "$work/late_events"/*.cpp -o "$work/late_events.so" -pthread
expect_pass late_events --partner-controller 1

copy_sample fd_refused_first
patch "$work/fd_refused_first/can.c" '{
	const uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED' '{
	if ((frame->flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0 && (channel->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) == 0)
		return vehiqlabs_VCI_UNSUPPORTED;
	const uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED'
build_sample fd_refused_first
expect_failure fd_refused_first "a CAN FD length that does not exist is invalid" --partner 2

copy_sample five_baud_refused_first
patch "$work/five_baud_refused_first/uart.c" '{
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES' '{
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD && !example_has(channel->device, vehiqlabs_VCI_CAP_UART_FIVE_BAUD))
		return vehiqlabs_VCI_UNSUPPORTED;
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES'
build_sample five_baud_refused_first
expect_failure five_baud_refused_first "a 5 baud address above 0xFF is invalid" --device 2 --partner 1

copy_sample timing_judged_first
patch "$work/timing_judged_first/can.c" '	if (!example_has(channel->device, vehiqlabs_VCI_CAP_CAN_RETIME))
		return vehiqlabs_VCI_UNSUPPORTED;
	const int32_t checked = timings_check(channel->can.flags, nominal, data);
	if (checked != vehiqlabs_VCI_OK)
		return checked;' '	const int32_t checked = timings_check(channel->can.flags, nominal, data);
	if (checked != vehiqlabs_VCI_OK)
		return checked;
	if (!example_has(channel->device, vehiqlabs_VCI_CAP_CAN_RETIME))
		return vehiqlabs_VCI_UNSUPPORTED;'
build_sample timing_judged_first
expect_failure timing_judged_first "a module type without retiming answers unsupported without judging the timing" --device 2 --partner 1

exit $failed
