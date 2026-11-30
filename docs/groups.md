# Bus groups

Each group is declared by its capability bit and its revision ([versions](abi.md#versions)). Its channels share `channel_close`, `channel_wait`, `channel_wake` and `channel_flush` (drop what the hardware holds for sending; a frame or pattern dropped after it was accepted is given up). Every check function answers `vehiqlabs_VCI_OK` for a setup the hardware can run, `vehiqlabs_VCI_UNSUPPORTED` for a valid setup it cannot run, among them every rate outside the route's `lowest_rate` to `highest_rate`, and `vehiqlabs_VCI_INVALID` for a setup that breaks this contract; the matching open function answers the same and then opens. Unknown flag bits, unknown values and non-zero reserved fields are invalid everywhere. What `OK` of a sending function means, how echoes and faults confirm it and the difference between a `BUS` and a `TRANSMISSION` fault are stated once in [results](abi.md#results).

## CAN (`vehiqlabs_vci_can.h`)

Buses: high-speed CAN (ISO 11898-2), fault-tolerant CAN (ISO 11898-3), single-wire CAN (SAE J2411) and the truck and trailer CAN (ISO 11992-1). The truck and trailer CAN is a point-to-point link of two wires between a towing and a towed vehicle with classic frames; its bus levels follow the 12 V or 24 V supply of the vehicles, which the route names in `supplies`, each node carries its own bias network instead of a bus termination, and its transceiver can go on over one wire after a wire fault.

- `vehiqlabs_vci_can_setup`:
  - the nominal timing (bit rate in bit/s, sample point and jump width in thousandths of the bit, 1 or 3 samples) and, for CAN FD, the data-phase timing, which is zero otherwise;
  - the bus, the connector and the pins (`pin_high` is the single wire on single-wire CAN, where `pin_low` is 0);
  - flags: `LISTEN_ONLY` (never drive the bus, not even to acknowledge), `STOP_AT_OWN_ERROR` (leave the bus at the first error of an own frame), `ONE_SHOT` (never repeat an unacknowledged frame) and `FD`;
  - `termination`: `NONE`, `AC` (a split termination with a capacitor to ground), `60_OHM`, `120_OHM`, or `SINGLE_WIRE_LOAD` (the load resistor of single-wire CAN, valid only there; the others are invalid on single-wire CAN). On the truck and trailer CAN only `NONE` is valid, and 0 is no termination value;
  - the transmitter delay compensation of CAN FD: `delay_compensation` `OFF`, `MEASURED` (the secondary sample point lies `delay_offset_ns` after the measured transmitter delay) or `FIXED` (it lies `delay_offset_ns` after the start of the bit); `delay_offset_ns` is 0 exactly when the compensation is off, and a compensation without `FD` is invalid.
- `can_running` reports the setup a controller runs as set outside the host, for the bus, connector and pins the host names. When nothing runs there it answers `OK` and leaves every other field zero.
- `can_set_timing` changes the nominal and data-phase timing of an open channel (data zero on a classic channel), with the same rules as the setup. It applies to the frames accepted after it.
- `can_transmit` sends one `vehiqlabs_vci_can_frame`: identifier, flags `EXTENDED` (29-bit identifier, else 11-bit), `FD`, `BIT_RATE_SWITCH` (only with `FD`), `WAKE_UP` (single-wire CAN only: send at wake-up voltage), the length in bytes (0 to 8, or with `FD` 12, 16, 20, 24, 32, 48 or 64) and the data; bytes after the length are zero. `BUSY` means the hardware cannot take another frame now. Remote frames are never sent or delivered. A frame on a listen-only channel is invalid; a CAN FD frame on a classic channel is unsupported.
- `can_receive` returns `vehiqlabs_vci_can_event` records: `FRAME` (received), `ECHO` (an own frame completed on the bus), `FAULT` with `code` `BUS` (an error on the bus, also on an own frame that the controller repeats), `TRANSMISSION` (an own frame given up, carried in `frame`) or `LOST` (the hardware is gone), and `LINE` with `code` `NORMAL` or `ONE_WIRE` when the transceiver of a fault-tolerant or truck and trailer CAN changes between two-wire and one-wire operation. Echoes and given-up frames come in the order the frames were accepted. A frame sent with `ONE_SHOT` that nobody acknowledges is given up at once. `ERROR_PASSIVE` marks a received CAN FD frame whose sender was error passive; a given-up frame never has it. The `frame` of every other fault and of `LINE` is zero.
- `can_accept` hints the identifiers the host needs; the plug-in may deliver others. An empty list means none is needed. An 11-bit identifier above 0x7FF is invalid.

## UART (`vehiqlabs_vci_uart.h`)

Buses: the K-line with an optional L-line (ISO 9141-2, ISO 14230-1), J1708 and SCI (SAE J2610).

- `vehiqlabs_vci_uart_setup`: baud rate, bus, `flags` (none is defined; 0), data bits (5 to 9), parity, stop bits (1 or 2), `pull_up` of the line (`NONE`, `12_V` or `24_V`, where 0 is no value; on J1708 and SCI only `NONE`), connector and pins: `pin_primary` is K, A or transmit; `pin_secondary` is L, B or receive, or 0 on a K-line route without L.
- On a K-line with L, the L-line carries only the wake-up pulses and the 5 baud address: the low and high pulses of `WAKE_UP` and the address of `FIVE_BAUD` are driven on K and L together. Every character, the characters of `BYTES` and those after the pulses of `WAKE_UP` alike, and `BREAK` go on K alone, while L stays at its idle high level.
- `uart_send` executes one `vehiqlabs_vci_uart_pattern` in the hardware with the timing it states. A pattern first waits until the line has been idle, with no character and not held low, for `idle_ns` (0: start at once). Then:
  - `BYTES`: the characters of `data`, with `gap_ns` from the end of one character to the start of the next;
  - `WAKE_UP`: the line low for `low_ns`, high for `high_ns`, then the characters;
  - `FIVE_BAUD`: the byte `address` at 5 baud (2 s); with `AUTO_BAUD` the hardware then measures the baud rate of the answer, switches the channel to it before the next character and reports it with a `BAUD` event that comes before the `BYTE` events at the new rate;
  - `BREAK`: the line low for `low_ns`.

  `data` holds one character per element in its low `data_bits` bits; higher bits and the elements after `length` are zero; at most 256 characters.
- `uart_set_baud_rate` changes the baud rate of an open channel for the next pattern and the next character received; 0 is invalid, a rate the hardware cannot run is unsupported.
- `uart_receive` returns `vehiqlabs_vci_uart_event` records: `START` and `DONE` of each pattern with its kind in `value`, `ECHO` of each character sent with the character the line read back in `value` and `BYTE` of each character received with the character in `value` (`FIVE_BAUD_BYTE` when it came at 5 baud), `BREAK` when the line was held low longer than a character (its length in nanoseconds in `value` when known, else 1), `BAUD` with the measured baud rate in `value`, and `FAULT`: `BUS` with `value` 0 for framing, parity or noise errors and for an echo that differs from the character sent while the pattern goes on, `TRANSMISSION` with the kind of the pattern in `value` when the hardware gave up the pattern, which then ends without `DONE`, and `LOST` with `value` 0. Patterns end, with `DONE` or `TRANSMISSION`, in the order they were accepted. A character's timestamp is the end of its stop bit; `START` is stamped when the pattern begins on the line, after the idle wait; the first echo of a pattern lies at least the pulses and one character time after `START`, and consecutive echoes at least one character time plus `gap_ns` apart.

## J1850 (`vehiqlabs_vci_j1850.h`)

Buses: SAE J1850 VPW and PWM. Their bit rates are physical-layer facts that define the two buses, not settings: VPW runs at 10.4 kbit/s, or 41.6 kbit/s in its 4x mode, and PWM at 41.6 kbit/s. A route declares the rates its controller runs (`lowest_rate`, `highest_rate`).

- `vehiqlabs_vci_j1850_setup`: bus, bit rate, `flags` (none is defined; 0), `lines`, the node address with which the hardware answers in-frame responses, connector, `pin_plus` and `pin_minus` (0 when the route has no such line). `lines` selects the lines the channel drives: `LINE_PLUS`, `LINE_MINUS` or both. VPW runs on the plus line only. PWM runs on both lines or on one of them, the other line of the route left idle, and a route of PWM may have both lines, the plus line alone or the minus line alone. A line that the route does not have, no line and VPW on anything but the plus line are invalid.
- `j1850_set_bit_rate` changes the bit rate of an open channel, for example between VPW and its 4x mode; 0 is invalid.
- `j1850_transmit` sends one `vehiqlabs_vci_j1850_frame` of 1 to 12 bytes without its CRC, which the hardware adds. `IN_FRAME_RESPONSE` asks for an in-frame response; `BREAK` sends a break before the frame. Response bytes are reported in `response` with their length.
- `j1850_receive` returns `FRAME`, `ECHO`, `BREAK` and `FAULT` events as for CAN: a given-up frame is a `TRANSMISSION` fault that carries it, an error of a frame the hardware repeats is a `BUS` fault, and echoes and given-up frames come in the order the frames were accepted.

## Ethernet (`vehiqlabs_vci_ethernet.h`)

For hardware that owns an Ethernet port to the vehicle (100BASE-TX on the vehicle connector).

- `ethernet_open` switches the four pair pins and, with `ACTIVATE`, drives the activation line on `pin_activation`, and gives the channel information of the port. `ethernet_activation` switches that line later. `ethernet_state` reports `LINK_UP` and `ACTIVATED`.
- `ethernet_addresses` lists the port's own addresses, IPv4 and IPv6, as `vehiqlabs_vci_interface_address` records: family 4 or 6, prefix length (at most 32 or 128) and 4 or 16 bytes in network order, the rest zero. A port may have several of each. The rates of an Ethernet route are its link rate, 100 Mbit/s for 100BASE-TX.
- `ethernet_receive` returns `vehiqlabs_vci_ethernet_event` records: `LINK` with `code` `LINK_UP` or `LINK_DOWN` when the link changes, `ADDRESS` when the own addresses changed (read them again), and `FAULT` (`LOST` when the hardware is gone). `channel_wait` on the port waits for these events.
- `ip_open` opens a socket on an Ethernet channel: `DATAGRAM` (UDP; `BROADCAST` allows limited broadcasts) on `local_port` (0: any), or `STREAM` (TCP) to `remote`. Addresses are `vehiqlabs_vci_address` records: family 4 or 6, port, and 4 or 16 bytes in network order.
- `ip_send` sends one `vehiqlabs_vci_ip_packet` of at most 1536 bytes (to `remote` for a datagram); bytes after the length are zero.
- `ip_receive` returns `DATA` (with its sender in `source`, `TRUNCATED` when it did not fit), `CONNECTED`, `CLOSED` and `FAULT` events. A stream delivers its bytes in order, split freely into events.
