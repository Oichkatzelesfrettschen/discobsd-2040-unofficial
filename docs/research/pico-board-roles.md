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
roles separately. A role list alone establishes no physical count.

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
