#ifndef __REENTRANT_LOCK__
#define __REENTRANT_LOCK__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/PosixThreads.h"
#include "java/util/concurrent/locks/Condition.h"


/**
A condition of a `ReentrantLock` (internal to it), over its mutex.

C++ port note: legacy compilers do not let a nested class use the private
members of the lock, so it takes the mutex.
*/
class _LockCondition : public Condition {
  private:
    /// BORROW: mutex of the lock that made this condition; must outlive the condition; never
    /// deleted here.
    pthread_mutex_t *mutexRef;
    pthread_cond_t condition;

  public:
    /// BORROW: `inMutexRef`: kept in attribute `mutexRef` (see its owner); never deleted here.
    explicit _LockCondition(pthread_mutex_t *inMutexRef) : mutexRef(inMutexRef)
    {
        pthread_cond_init(&condition, NULL);
    }

    virtual ~_LockCondition()
    {
        pthread_cond_destroy(&condition);
    }

    virtual void await()
    {
        pthread_cond_wait(&condition, mutexRef);
    }

    virtual void signal()
    {
        pthread_cond_signal(&condition);
    }

    virtual void signalAll()
    {
        pthread_cond_broadcast(&condition);
    }
};

/**
Emulation of `java.util.concurrent.locks.ReentrantLock` over a recursive
POSIX mutex.
*/
class ReentrantLock {
  private:
    pthread_mutex_t mutex;

    ReentrantLock(const ReentrantLock &other);
    ReentrantLock &operator=(const ReentrantLock &other);

  public:
    ReentrantLock()
    {
        pthread_mutexattr_t attributes;
        pthread_mutexattr_init(&attributes);
        pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&mutex, &attributes);
        pthread_mutexattr_destroy(&attributes);
    }

    ~ReentrantLock()
    {
        pthread_mutex_destroy(&mutex);
    }

    void lock()
    {
        pthread_mutex_lock(&mutex);
    }

    void unlock()
    {
        pthread_mutex_unlock(&mutex);
    }

    /**
    As Java `ReentrantLock.newCondition`: a new condition bound to this lock.
    The caller owns it (deletes it before the lock is destroyed).
    */
    /// OWN (return): new object; the caller deletes it.
    Condition *newCondition()
    {
        return new _LockCondition(&mutex);
    }
};

#endif
