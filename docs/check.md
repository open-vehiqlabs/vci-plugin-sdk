# The conformance kit

`vehiqlabs-vci-check` loads a plug-in, drives it through every function of this contract and reports each check as `PASS`, `FAIL` with the first fault it saw, or `SKIP` with the reason it could not run. It ends with the counts and exits with 0 when no check failed, 1 when one failed and 2 when the plug-in could not be loaded or the options are wrong. It contains no protocol and judges only this contract. It is delivered as a built program to registered developers only ([getting the kit](README.md#getting-the-kit)); the commands on this page run only with it. What this SDK itself offers is the contract test in `tests/`, which checks a part of the same contract and runs on any plug-in ([quick start](quickstart.md#5-check)). Every value the kit sets up is neutral: the rates it uses come from the routes the plug-in declares, and no value is a default of a diagnostic protocol.

```
vehiqlabs-vci-check <plug-in file> [--config <text>] [--device <key>] [--partner <key>] [--acknowledged] [--operator]
```

| Option | Meaning |
| --- | --- |
| `--config` | the configuration text passed to the plug-in in the host record: UTF-8, at most 4095 bytes |
| `--device` | the key of the device to test (decimal or `0x` hexadecimal); default: the first available device |
| `--partner` | the key of another device of the plug-in, wired bus to bus to the tested device: the kit opens on it a route with the same bus, connector and pins as the tested route, with the same setup, and frames, characters and datagrams sent by one must arrive at the other. The partner cannot be the tested device, so the kit cannot pair two controllers of one device, such as the two ports of an adapter looped to each other; the contract test of this SDK can, with `--partner-controller` |
| `--acknowledged` | another node on the CAN bus acknowledges frames, so every frame sent must come back as an echo |
| `--operator` | a person is present to unplug and replug the device when asked |

Run it on a bench, never on a vehicle: it sends frames, characters and line patterns and applies programming voltage.

## Checks

| Check | Contract |
| --- | --- |
| `entry.other-major`, `entry.other-minor`, `entry.own-version`, `entry.repeat` | the entry refuses another major version with `vehiqlabs_VCI_UNSUPPORTED`; while the major version is 0 it also refuses another minor version, and from 1.0 on it accepts a newer minor with a larger host record; it accepts its own version and starts again after `close` |
| `entry.capacity` | the entry writes nothing beyond the table size the host gave |
| `table.version`, `table.size`, `table.instance`, `table.mandatory` | the table has a version the kit can use, the full size of that version, an instance and every function that is always present |
| `table.capabilities`, `table.revisions`, `revision.<group>` | capabilities match functions and dependencies; undeclared groups have revision 0; declared groups have the revision of the kit (otherwise their checks do not run) |
| `module-types.call`, `module-types.total`, `module-types.record`, `module-types.unique` | at least one module type; the listing reports the total and writes nothing beyond the room it was given; each type is valid (name, vendor, capabilities, device pins) and named once |
| `routes.call`, `routes.total`, `routes.record`, `routes.unknown-type` | each module type lists its routes with the total; every route is valid (bus, connector, rates, supplies, roles and pins within the connector) and the routing capability matches them; an index that is no module type is `vehiqlabs_VCI_INVALID` |
| `devices.call`, `devices.total`, `devices.record`, `devices.keys`, `devices.stable`, `devices.present`, `devices.chosen`, `devices.partner` | the listing works and reports the total, entries are valid, keys unique and stable, a usable device exists and the named devices are listed |
| `device-open.call`, `device-open.info`, `device-open.unknown-key`, `device-open.twice` | a device opens with valid release data; an unlisted key is `vehiqlabs_VCI_INVALID`; a second open is `vehiqlabs_VCI_IN_USE` |
| `battery.*`, `ignition.*`, `reset.*` | device values are plausible, a pin that is no ignition pin is `vehiqlabs_VCI_INVALID`, and features the module type lacks answer `vehiqlabs_VCI_UNSUPPORTED`; `reset.open-channel` checks that a reset while a channel is open is `vehiqlabs_VCI_INVALID` |
| `programming.value`, `programming.pin`, `programming.refuses`, `programming.range`, `programming.set`, `programming.readback`, `programming.ground`, `programming.off`, `programming.unsupported` | the voltage reads plausibly; a pin that carries no programming voltage, an unknown mode and a voltage that does not fit the mode are `vehiqlabs_VCI_INVALID`; a voltage just outside the declared range is `vehiqlabs_VCI_UNSUPPORTED`; the middle of the declared range is applied and read back within 0.5 V; shorting to ground works or is `vehiqlabs_VCI_UNSUPPORTED`; switching off works and reads back 0 V; without the capability the function is `vehiqlabs_VCI_UNSUPPORTED` |
| `identity.*` | the identity is valid and stable |
| `sign.*` | a signing device has a secure element and gives two signatures for two challenges that have the form of a P-256 signature (r and s non-zero and below the group order) and differ; `sign.context` verifies each signature with the identity's public key over the signing context and the challenge; `sign.unsupported` checks a module type without signing |
| `route.open`, `route.refuses`, `route.conflict`, `route.parallel` | every route opens; a pin that no route of the device uses is `vehiqlabs_VCI_INVALID`; a second channel on a used controller or pin is `vehiqlabs_VCI_CONFLICT`; channels on free controllers and pins open together |
| `channel-info.record`, `close.channel`, `close.device`, `close.instance` | channel information is valid; closes succeed |
| `setup.*`, `running.*` | CAN setups, including the terminations and the transmitter delay compensation, are checked and opened consistently; invalid setups are `vehiqlabs_VCI_INVALID`; `setup.range` checks that the route's lowest and highest rate are accepted and the rates just outside them are `vehiqlabs_VCI_UNSUPPORTED`; a running setup is valid or, when nothing runs, zero; `setup.retime` changes the timing of an open channel and refuses invalid timings, and `setup.retime-unsupported` checks a module type without it |
| `traffic.*`, `transmit.*`, `receive.*`, `events.*`, `echo.order`, `partner.receives`, `filter.*` | frames go out and complete, as echoes or given-up frames, in the order they were accepted, the partner receives them, events and timestamps follow the contract (a `vehiqlabs_VCI_FAULT_TRANSMISSION` fault carries the frame it gave up), invalid frames are refused |
| `transmission.given-up` | without an acknowledging node, a frame sent on a one-shot channel comes back as a `vehiqlabs_VCI_FAULT_TRANSMISSION` fault that carries it; skipped with `--acknowledged` or when the controller cannot send without repetition |
| `uart.*` | line setups and patterns are checked, including the pull-up, 9 data bits, the idle wait and invalid characters; `uart.range` checks the route's baud rates as `setup.range` does; patterns give a start, echoes and an end (`vehiqlabs_VCI_UART_EVENT_DONE` or a given-up pattern) with the stated timing; the partner receives the characters; `uart.retime` changes the baud rate of an open channel |
| `j1850.*` | J1850 frames are sent and complete as echoes or given-up frames in order and are received; `j1850.lines` checks the line selection: one line or both are a choice of PWM, VPW runs on its plus line only, and no line, an unknown line or a line the route lacks is `vehiqlabs_VCI_INVALID`; the bit rate of an open channel changes to the route's highest rate and back; invalid setups and frames are refused |
| `ethernet.*`, `ip.*` | the port reports its state, its own addresses (`ethernet.addresses.call`, `.total` and the records), valid link and address events and its activation line; sockets open, send and refuse invalid packets and setups |
| `channel.open`, `channel.flush`, `channel.flush-unsupported`, `wait.zero`, `wait.wake-before`, `wait.wake-during` | flushing works, or answers `vehiqlabs_VCI_UNSUPPORTED` for a module type without it; waits return at once without timeout, after an earlier wake and on a wake from another thread |
| `unplug.listing`, `unplug.lost`, `unplug.close`, `unplug.return`, `unplug.reopen` | with `--operator`: an unplugged device leaves the listing, its open channel reports the loss, closing still answers, and the replugged device returns and opens |

The kit does not measure how long each call takes and does not run reader, writer and wake threads against one channel at once; vehiqlabs runs these in its own tests before signing.
