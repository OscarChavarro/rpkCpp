#ifndef __REENTRANT_LOCK_GUARD__
#define __REENTRANT_LOCK_GUARD__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Holds a `ReentrantLock` during its lifetime, as the `synchronized` blocks (or
the `lock(); try { ... } finally { unlock(); }` idiom) of Java: the lock is
also released when an exception leaves the block.
*/
class ReentrantLockGuard {
  private:
    ReentrantLock &lock;

    ReentrantLockGuard(const ReentrantLockGuard &other);
    ReentrantLockGuard &operator=(const ReentrantLockGuard &other);

  public:
    explicit ReentrantLockGuard(ReentrantLock &inLock) : lock(inLock)
    {
        lock.lock();
    }

    ~ReentrantLockGuard()
    {
        lock.unlock();
    }
};

#endif
