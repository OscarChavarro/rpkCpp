#ifndef __DISCONTINUITY_MEMORY_GUARD__
#define __DISCONTINUITY_MEMORY_GUARD__

#include "java/util/concurrent/atomic/AtomicLong.h"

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
*/
class MemoryGuard {
  private:
    static constexpr long long CHECK_INTERVAL_NANOSECONDS = 10000000;

    const long long limitBytes;
    java::AtomicLong trippedBytes; // 0, or the resident size that tripped the guard
    java::AtomicLong nextCheck; // System::nanoTime of the next read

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

    /** The physical memory of the machine, in bytes */
    static long long physicalBytes();

    /** True when the resident size is (or was once) over the budget; reads it at most once per interval */
    bool check();

    /** As check, reading the resident size now */
    bool checkNow();

    bool isTripped() const;
    long long getTrippedBytes() const;
    long long getLimitBytes() const;
};

#endif
