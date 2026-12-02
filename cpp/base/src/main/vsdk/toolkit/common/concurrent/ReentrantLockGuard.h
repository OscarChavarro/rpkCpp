#ifndef __REENTRANT_LOCK_GUARD__
#define __REENTRANT_LOCK_GUARD__

#include "java/util/concurrent/locks/ReentrantLock.h"

/**
Holds a `java::ReentrantLock` during its lifetime, as the `synchronized`
blocks (or the `lock(); try { ... } finally { unlock(); }` idiom) of Java:
the lock is also released when an exception leaves the block.
*/
class ReentrantLockGuard {
  private:
    java::ReentrantLock &lock;

  public:
    explicit ReentrantLockGuard(java::ReentrantLock &inLock) : lock(inLock)
    {
        lock.lock();
    }

    ReentrantLockGuard(const ReentrantLockGuard &) = delete;
    ReentrantLockGuard &operator=(const ReentrantLockGuard &) = delete;

    ~ReentrantLockGuard()
    {
        lock.unlock();
    }
};

#endif
