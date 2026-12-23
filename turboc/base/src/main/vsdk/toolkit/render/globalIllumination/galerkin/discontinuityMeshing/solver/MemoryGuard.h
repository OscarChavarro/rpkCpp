#ifndef __DISCONTINUITY_MEMORY_GUARD__
#define __DISCONTINUITY_MEMORY_GUARD__

#include "vsdk/toolkit/common/VSDK.h"

/**
The resident memory budget of a solve (doc/discontinuityMeshing.md,
decision 15). On a machine without swap a process that keeps allocating
past the free memory does not fail: the kernel reclaims the page cache,
then thrashes, and the machine stops responding long before the out of
memory killer acts. The solver checks the resident size of the process
(/proc/self/statm) per patch and per block of its phases, and stops once it
is over the budget, with an error, while the machine still has room. The
size is read at most once per CHECK_INTERVAL_NANOSECONDS among all the
workers (a read per check cost more system time than the solve of a small
scene). The first check over the budget trips the guard; afterwards every
check reports it, without reading again. Shared by the workers.

Unlike the cpp port: the solver of this port is serial, so the resident
size that tripped the guard and the time of the next read are plain fields
(no atomics). Under DOS (`__TURBOC__`) there is no /proc/self/statm nor
`sysconf`: the resident and physical sizes are 0, so the default limit is 0
and the guard never trips there, as in Vitral's minimal kernel.
*/
class MemoryGuard {
  private:
    static const long long CHECK_INTERVAL_NANOSECONDS = 10000000;

    const long long limitBytes;
    long long trippedBytes; // 0, or the resident size that tripped the guard
    long long nextCheck; // System::nanoTime of the next read

    // Not copyable: declared, not defined
    MemoryGuard(const MemoryGuard &);
    MemoryGuard &operator=(const MemoryGuard &);

  public:
    /**
    @param inLimitBytes the budget; 0 or less: none
    */
    explicit MemoryGuard(long long inLimitBytes);

    /** The resident size of the process, in bytes; 0 when unknown */
    static long long residentBytes();

    /** The physical memory of the machine, in bytes; 0 when the system does not tell */
    static long long physicalBytes();

    /** True when the resident size is (or was once) over the budget; reads it at most once per interval */
    BOOLEAN check();

    /** As check, reading the resident size now */
    BOOLEAN checkNow();

    BOOLEAN isTripped() const;
    long long getTrippedBytes() const;
    long long getLimitBytes() const;
};

#endif
