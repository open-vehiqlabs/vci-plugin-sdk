#!/bin/sh
set -eu

work=${1:-build-variants}
rm -rf "$work"
mkdir -p "$work"
c++ -std=c++23 -Iinclude tests/contract*.cpp -o "$work/contract" -ldl -pthread

patch_sample() {
	rm -rf "$work/$1"
	cp -r sample "$work/$1"
	python3 - "$work/$1/$2" "$3" "$4" <<'PYTHON'
import sys

path, old, new = sys.argv[1:4]
text = open(path).read()
if old not in text:
	sys.exit('the variant no longer applies to ' + path)
open(path, 'w').write(text.replace(old, new, 1))
PYTHON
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

patch_sample one_at_a_time can.c 'else if (channel->count + EXAMPLE_OWN_EVENTS_PER_FRAME > EXAMPLE_QUEUE_CAPACITY)' 'else if (channel->count != 0)'
python3 - "$work/one_at_a_time/uart.c" <<'PYTHON'
import sys

path = sys.argv[1]
text = open(path).read()
old = 'channel->count + own_events_of(pattern) > EXAMPLE_QUEUE_CAPACITY ?'
if old not in text:
	sys.exit('the variant no longer applies to ' + path)
open(path, 'w').write(text.replace(old, 'channel->count != 0 ?', 1))
PYTHON
build_sample one_at_a_time
expect_pass one_at_a_time --partner 2

patch_sample fd_refused_first can.c '{
	const uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED' '{
	if ((frame->flags & vehiqlabs_VCI_CAN_FRAME_FLAG_FD) != 0 && (channel->can.flags & vehiqlabs_VCI_CAN_SETUP_FLAG_FD) == 0)
		return vehiqlabs_VCI_UNSUPPORTED;
	const uint32_t known = vehiqlabs_VCI_CAN_FRAME_FLAG_EXTENDED'
build_sample fd_refused_first
expect_failure fd_refused_first "a CAN FD length that does not exist is invalid" --partner 2

patch_sample five_baud_refused_first uart.c '{
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES' '{
	if (pattern->kind == vehiqlabs_VCI_UART_PATTERN_FIVE_BAUD && !example_has(channel->device, vehiqlabs_VCI_CAP_UART_FIVE_BAUD))
		return vehiqlabs_VCI_UNSUPPORTED;
	if (pattern->kind < vehiqlabs_VCI_UART_PATTERN_BYTES'
build_sample five_baud_refused_first
expect_failure five_baud_refused_first "a 5 baud address above 0xFF is invalid" --device 2 --partner 1

exit $failed
