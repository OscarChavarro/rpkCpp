#ifndef __ATOMIC_LONG__
#define __ATOMIC_LONG__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"


/**
Emulation of `java.util.concurrent.atomic.AtomicLong`. C++98 has no atomic
operations, so the value is protected by a lock.
*/
class AtomicLong {
private:
    ReentrantLock lock;
    long long value;

    AtomicLong(const AtomicLong &other);
    AtomicLong &operator=(const AtomicLong &other);

public:
    AtomicLong() : lock(), value(0) {}
    explicit AtomicLong(long long initialValue) : lock(), value(initialValue) {}

    long long get() const
    {
        // Locking changes the lock (no `mutable` in Turbo C++ 3.0)
        ((ReentrantLock *)&lock)->lock();
        long long result = value;
        ((ReentrantLock *)&lock)->unlock();
        return result;
    }

    void set(long long newValue)
    {
        lock.lock();
        value = newValue;
        lock.unlock();
    }

    long long addAndGet(long long delta)
    {
        lock.lock();
        value += delta;
        long long result = value;
        lock.unlock();
        return result;
    }

    long long incrementAndGet()
    {
        lock.lock();
        value++;
        long long result = value;
        lock.unlock();
        return result;
    }
};


#endif
