# RP2040 board roles and measurement scope

A Pico can drive a peripheral, run a storage experiment or sit inside a
PicoCalc. A role describes the workload. A board label identifies the asset.
An experiment records both and the time of the assignment.

| Role | Record with the observation | Evidence boundary |
|---|---|---|
| GPIO and SPI controller | Board revision, firmware build, pin ownership and attached peripherals | A controller assignment reserves its pins. A build alone establishes neither pin timing nor a free board for storage tests. |
| PicoCalc console | Carrier revision, installed board, kernel configuration and root medium | A working display or keyboard describes that carrier and build. Identify the SD card separately from onboard flash. |
| Spare Pico for storage measurements | Board label, flash part, geometry, workload, root and swap targets, and counter interval | Keep root writes, swap writes and erase counts separate. A replacement board starts its own wear history. |

## Identity and reassignment

A USB product ID identifies a device class. A generic console serial can recur
on multiple boards. An attachment port identifies a connection for the current
session. Compare a physical board label and a recorded flash identity before
joining sessions. A changed flash part breaks continuity of the wear counters
even when the carrier stays the same.

When a spare moves into the PicoCalc, close the spare assignment and open the
installed assignment on the same board record. A controller active at the same
time needs its own board. Count distinct verified boards, and report unbound
roles separately. A role list counts assignments.

## Evidence sources

- [PicoCalc interfaces](../../sys/arch/rp2040/doc/PICOCALC.md) identifies the
  carrier connections and boot path.
- [Storage geometry](../../sys/arch/rp2040/doc/STORAGE.md) defines the
  bare-board layout.
- [Flash traffic per workload](../../sys/arch/rp2040/doc/research/flash-traffic-per-workload.md)
  separates board counters from modeled traffic.
- [Flash wear integration](flash-wear-integration.md) identifies the retained
  measurements and the experimental branches they supersede.

These assignments document evidence. Board access and destructive wear tests
require separate authorization.

## Third-party board reports

Reports from users on boards the maintainers do not hold. Each row is a user
report, not a maintainer measurement.

| Board | Source | Observation | Open points |
|---|---|---|---|
| Vicharak Shrike Lite (RP2040, Renesas SLG47910 FPGA, W25Q32 4 MB flash, JEDEC ef4016) | Issue 988: `picofetch` output at 03:20:21 and 00:40:31 of uptime | The PICO USB-console kernel and flash root built from commit dacfcd1 with `MACHINE=rp2040`; login, the shell, the C compiler and file writes reported working. | The LED is on GPIO4 and `hw.model` is empty on a stock kernel, so `picofetch` prints `rp2040` on its Board line. Two configuration lines cover both: `options "LED_GPIO=4"` and `options BOARD_MODEL="Vicharak Shrike Lite"` (`sys/arch/rp2040/rp2040/machdep.c`). Compiled with arm-none-eabi-gcc 16.2.0 from a `config`-generated Makefile, they move the LED mask from bit 25 to bit 4 and set the model string; a kernel built that way has not run on the board. `picofetch` reports a watchdog timeout as the reset reason after a UF2 load; hypothesis, unverified: the boot ROM restarts the chip through the watchdog after it writes a UF2. The report also describes console input stalling after about 3 KB a process during a paste; `sys/arch/rp2040/doc/BOARD-CONSOLE.md` records console input limits measured on a Pico (a 126-byte command line, a stall after 42 typed commands), and whether the reported stall is one of them is undetermined. |
