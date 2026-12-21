#include <ctime>

#include "java/lang/Thread.h"

namespace java {

namespace {

/**
Startup data of a new thread: the thread waits until `started` is unlocked,
i.e. until `Thread::start` knows it, as its task may destroy the `Thread`.
*/
struct ThreadStartup {
    Runnable *task;
    pthread_mutex_t started;
};

void *
runThreadStartup(void *data)
{
    ThreadStartup *startup = static_cast<ThreadStartup *>(data);
    pthread_mutex_lock(&startup->started);
    pthread_mutex_unlock(&startup->started);
    Runnable *task = startup->task;
    pthread_mutex_destroy(&startup->started);
    delete startup;
    if ( task != nullptr ) {
        task->run();
    }
    return nullptr;
}

}

Thread::Thread(Runnable *target) : Thread(nullptr, target, "Thread", 0)
{
}

Thread::Thread(ThreadGroup * /*group*/, Runnable *target, const java::String &name, long long stackSize)
    : target(target), name(name), stackSize(stackSize), thread(), joinable(false)
{
}

Thread::~Thread()
{
    if ( joinable ) {
        pthread_detach(thread);
        joinable = false;
    }
}

void
Thread::setName(const java::String &name)
{
    this->name = name;
}

const java::String &
Thread::getName() const
{
    return name;
}

void
Thread::start()
{
    // The new thread waits until this object knows it: then its task may
    // destroy this object
    ThreadStartup *startup = new ThreadStartup();
    startup->task = target;
    pthread_mutex_init(&startup->started, nullptr);
    pthread_mutex_lock(&startup->started);
    pthread_attr_t attributes;
    pthread_attr_init(&attributes);
    if ( stackSize > 0 ) {
        // Ignored, as Java allows, when the system does not accept it
        pthread_attr_setstacksize(&attributes, static_cast<size_t>(stackSize));
    }
    pthread_t newThread;
    const int error = pthread_create(&newThread, &attributes, runThreadStartup, startup);
    pthread_attr_destroy(&attributes);
    if ( error != 0 ) {
        pthread_mutex_unlock(&startup->started);
        pthread_mutex_destroy(&startup->started);
        delete startup;
        return;
    }
    thread = newThread;
    joinable = true;
    pthread_mutex_unlock(&startup->started);
}

void
Thread::join()
{
    if ( joinable && !pthread_equal(thread, pthread_self()) ) {
        pthread_join(thread, nullptr);
        joinable = false;
    }
}

void
Thread::sleep(long long millis)
{
    if ( millis <= 0 ) {
        return;
    }
    struct timespec duration;
    duration.tv_sec = static_cast<time_t>(millis / 1000);
    duration.tv_nsec = static_cast<long>((millis % 1000) * 1000000);
    while ( nanosleep(&duration, &duration) != 0 ) {
    }
}

}
