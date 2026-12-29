# Storage work built and not merged

One record of storage mechanisms that were implemented, measured and left
out of `main`, with the measurement that decided each and the condition
that would reopen it. `archive/rp2040-free-list-sweep` at `2c35eff2` carries
the experiments. The seven-commit trim-at-free series ends at its
ancestor `2d154315`, seven commits from `df48d76d`. The deferred sweep and
collector experiments extend that history to eleven commits. Trim at free
itself is on `main` by the owner's ruling of 2026-12-29.

## What reached main from those branches

Six of the eleven commits are on `main` in later revisions, through other
pull requests: the Dhara checkpoint on sync and group fill (fd5c5e6b), its
policy tests over a NOR model (e30f1f17, now
`tests/rp2040/flash_checkpoint`), the checkpoint policy text in
`sys/arch/rp2040/doc/STORAGE.md` (7da13433), the forced root checkpoint at
shutdown (6b839f10), the trim cost record (1e273f42, now
`trim-cost-model.md`) and the later Dhara collector trigger with its bound
(2c35eff2, now `sys/arch/rp2040/doc/research/dhara-gc-trigger.md` and
`tests/rp2040/dhara_trigger`).

Four further mechanisms are on `main`, rebuilt on its later sources:

| Item | Commit | On `main` | Measurement |
|---|---|---|---|
| Inode before the frees | 8aa41175 | `itrunc()` in `sys/kern/ufs_inode.c`, landed on its own as 3564fa377; `check-itrunc-order-mutants` | It changes no wear figure in the host model |
| Trim at free | 8aa41175 | `options TRIM_ON_FREE` in the flash-root kernels; the two SD-root kernels leave it out (`sys/arch/rp2040/doc/STORAGE.md`, "Trim at free") | Bare Pico, November 2026, 8 compiles: 1,592 root erase sectors with trim, 1,374 without, both under the upstream collector trigger, and 1,128 without trim under `capacity - 64 - live/4`; `main` carries that trigger less 8 pages, without an 8-compile figure (`trim-cost-model.md`) |
| Lookup before trim | 00f5c04d | `dhara_map_find()` in `fl_trim()`, held by `check-flash-checkpoint` | Removes the cost of trimming unmapped sectors, not the 4.4 pages a mapped trim costs |
| Reset-cut tests of truncate trims | b28daef4 | `check-trim-order` | Gate |

The owner ruled on 2026-12-29 to land trim at free with that measurement in
view. The measurement stands as recorded: trim at free cost more root erases
on the measured compiles. Trim together with the present collector trigger
has not been measured on a board.

## Unimplemented items

| Item | Commit | What it does | Deciding measurement | Reopens when |
|---|---|---|---|---|
| Deferred free-list sweep and trim cost by arm | bf1f3981 | Sweeps the free list at sync and trims blocks that stayed free; arms A, B, C and D(K) in the host model | In the bursty workloads (W1, W2, W4) no sweep depth beat leaving freed blocks mapped. After a large delete followed by long-lived free space (W3), trim at free and D(0) cost 1.23 pages per rewrite against 1.42 and break even near 2,600 rewrites; D(64) and D(128) cost about twice the baseline there, and the model cannot rank depths reliably (`trim-cost-model.md`) | A measured workload of the W3 kind: freed blocks that stay free across thousands of root rewrites |
| Trim-on-free document section | 2d154315 | Per-caller audit of `free()` and the model cost | Superseded by `trim-cost-model.md` | -- |

## Related records

- `log-structured-store-scope.md`: an F2FS-inspired store for the NOR root
  and an SPI SD card, scoped and not built; SPI mode offers no discard,
  so a trim cannot reach the PicoCalc card.
- `trim-survey/`: the survey reports and board captures behind the rows
  above.

## Reproducing a row

`check-trim-order` runs on `main`. For the cost arms, in a worktree of
`archive/rp2040-free-list-sweep`, build the host tools
(`bmake MACHINE=rp2040 tools`), then run the cost report:
`bmake -C tests/kernel trim-cost-report FSUTIL=<tools bin>/fsutil`
(`trim-cost-model.md`, Method). Use `git worktree add --detach <path> 2d154315`
for the trim-at-free version after fetching the sweep ref. Both revisions
predate later `main` changes to `flash.c` and need adaptation before reuse.
