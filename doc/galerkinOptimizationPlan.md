# Galerkin parallel Jacobi: system time plan

Status: findings only, 2026-12-15. No change to the Galerkin engine is
planned in the current session; this document is meant for a later session,
possibly by another agent, after the owner's approval. While the
discontinuity meshing work goes on (`doc/discontinuityMeshing.md`), the
Galerkin engine stays unchanged, so this plan must not be mixed with it.

## Finding

With `--galerkin-iteration-method parallel-jacobi --threads 72`, the
Galerkin engine spends more time in the kernel than in its own code:

| Run | Elapsed | User | System |
|---|---|---|---|
| Scene 08 soda, 11 iterations (DM13, 2026-12-15) | | 3189 s | 4209 s |
| Scene 02 corridor, 3 iterations | 21.7 s | 352 s | 464 s |

The machine: 72 logical CPUs on two Skylake-SP sockets (two NUMA nodes),
196.7 GB RAM, no swap, kernel 6.2.16, `kernel.numa_balancing = 1`.

## Measurements (corridor, 3 iterations, 72 threads)

All runs under a cgroup scope (MemoryMax 8 GiB, no swap), `prlimit --as`
and a timeout, recorded with mcpOsview (`/usr/local/src/mcpOsview`).
Command: `rpk etc/corridor.mgf --raytracing-method none --radiance-method
galerkin --galerkin-iteration-method parallel-jacobi --threads 72
--quarter-circle-divisions-lights 18 --quarter-circle-divisions-reflectors 18 --no-force-one-sided --iterations 3`.

| Counter | Value | How |
|---|---|---|
| `futex` system calls | 2,829,878 (961,577 EAGAIN), 99.8 % of the system call time | `strace -f -c` |
| Threads created (`clone3`) | 864 (12 `runWorkers` calls x 72) | `strace -f -c` |
| `mmap` / `munmap` / `madvise` / `mprotect` | 1,030 / 893 / 864 / 2,537 | `strace -f -c` |
| TLB shootdowns | 400,336 and 268,887 (two runs) | `/proc/interrupts` TLB line, before and after |
| Function call IPIs (CAL) | 2,546,797 | `/proc/interrupts` CAL line |
| NUMA balancing | 600k PTE updates, 410k hinting faults, 141k pages migrated (about 550 MB) | `/proc/vmstat` `numa_*` |

The same run under `numactl --interleave=all` (the kernel then does not
scan the process for NUMA balancing): TLB shootdowns 35,421, NUMA counters
nearly unchanged, but **system time 461 s and 2,295,715 CAL IPIs, as
before**. NUMA balancing causes the TLB shootdowns, but not the system time.

Scene 01 cube, 11 iterations: 48,868 `futex` calls (90.6 % of the system
call time) and 2,952 `clone3`.

### Where the futex calls come from

`strace -f -k -e trace=futex` on the cube (a sample of the stacks; the
first frame outside libc):

| Share | Caller | Lock |
|---|---|---|
| about 66 % | `HierarchicalRefinementStrategy::refineInteractionsInParallel` (inlined `RefinementScheduler::fork`, `takeForked`, `finish`) and `refineOrForkSubInteraction` | the single `ReentrantLock` + `Condition` of `RefinementScheduler` (`galerkin/refinement/RefinementWorkspace.h`) |
| about 12 % | `GalerkinLinkTable::allocate` / `release` | the table lock (`galerkin/hierarchicalModel/GalerkinLinkTable.cpp`) |
| about 5 % | `HierarchicalRefinementStrategy::regularSubDivide`, `refineSubInteraction` | element creation (`GalerkinElementTable`) |

### Diagnosis

The system time is kernel time spent on contended futexes. 72 threads on
two sockets fight over a few global locks: the futex hash bucket spin locks,
and the remote wake-ups, which this kernel sends as call-function IPIs
(the CAL counter). It is not thread creation (864 threads in 22 s) and not
NUMA balancing (removing it does not change the system time). The
discontinuity meshing solver hands out its work through per-phase atomic
counters in blocks, with no lock on the hot path. On the cube it makes 71
threads, 7,750 TLB shootdowns and 2.5 s of system time
(`doc/discontinuityMeshing.md`, decision 15).

## Proposed steps (each measured, owner approval first)

1. **Scheduler without a shared lock on the hot path.** Give each worker its
   own stack of forked sub-interactions, with stealing from the others only
   when its own stack is empty. A lock-free or per-worker-locked stack
   replaces the single lock + condition. Idle workers spin briefly, then
   park on the condition. The commit stays serial and in the serial order,
   so the results must remain byte-identical.
2. **Per-worker allocation in `GalerkinLinkTable` and `GalerkinElementTable`.**
   Each worker takes blocks of slots (or ids) from the table under the lock
   (one lock per block, not per link or element). The serial commit already
   fixes the final element ids ("Element ids out of the serial order"
   check), which must keep holding.
3. **A persistent worker pool: done in VITRAL** (793f83de1, 2026-12-31). The
   refinement no longer creates and joins 72 threads per call: its loops are
   `java::IntStream` parallel loops, which run in the persistent threads of
   the common pool. Its effect on the times of this plan is not measured.
4. **One `RefinementTask` array per iteration** instead of a `new` per
   interaction (millions per iteration on large scenes).
5. **NUMA:** decide whether the runners use `numactl --interleave=all`. It
   cuts the TLB shootdowns by 8 to 11 times, with the same images. Or make
   the allocation first-touch friendly.

## Gate

- Determinism: images byte-identical at 1 and 72 threads, and to the
  previous version (the parallel Jacobi is deterministic by construction).
- The compare-based corpus gate, one port at a time: `cpp/scripts/runAllParallel.sh
  --threads 72`, then `scripts/testReviewResults.sh`. Owner order of
  2026-12-15: scene 08 (soda) and scenes 03 to 07 are not run until the
  machine freezes are understood. Until then, measure on scenes 01 and 02.
- Measurements: `strace -f -c`, the TLB and CAL lines of `/proc/interrupts`
  before and after, the user/system time of `/usr/bin/time`, and an mcpOsview
  recording with a mark per run.
- Ground rules: no `friend`, private attributes with getters, private static
  constants, IEEE floating point (`-fno-fast-math -ffp-contract=off`), C++
  first, ports afterwards (`doc/vitralAlignmentPlan.md`).
