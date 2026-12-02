#ifndef __JAVA_REENTRANT_LOCK__
#define __JAVA_REENTRANT_LOCK__

#include <pthread.h>

#include "java/util/concurrent/locks/Condition.h"

namespace java {

/**
Emulation of `java.util.concurrent.locks.ReentrantLock` over a recursive
POSIX mutex.
*/
class ReentrantLock {
  private:
    pthread_mutex_t mutex;

    // The conditions of this lock, over its mutex
    class LockCondition : public Condition {
      private:
        ReentrantLock &lock;
        pthread_cond_t condition;

      public:
        explicit LockCondition(ReentrantLock &inLock) : lock(inLock)
        {
            pthread_cond_init(&condition, nullptr);
        }

        ~LockCondition() override
        {
            pthread_cond_destroy(&condition);
        }

        void
        await() override
        {
            pthread_cond_wait(&condition, &lock.mutex);
        }

        void
        signal() override
        {
            pthread_cond_signal(&condition);
        }

        void
        signalAll() override
        {
            pthread_cond_broadcast(&condition);
        }
    };

  public:
    ReentrantLock()
    {
        pthread_mutexattr_t attributes;
        pthread_mutexattr_init(&attributes);
        pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&mutex, &attributes);
        pthread_mutexattr_destroy(&attributes);
    }

    ReentrantLock(const ReentrantLock &) = delete;
    ReentrantLock &operator=(const ReentrantLock &) = delete;

    ~ReentrantLock()
    {
        pthread_mutex_destroy(&mutex);
    }

    void
    lock()
    {
        pthread_mutex_lock(&mutex);
    }

    void
    unlock()
    {
        pthread_mutex_unlock(&mutex);
    }

    /**
    As Java `ReentrantLock.newCondition`: a new condition bound to this lock.
    The caller owns it (deletes it before the lock is destroyed).
    */
    Condition *
    newCondition()
    {
        return new LockCondition(*this);
    }
};

}

#endif
