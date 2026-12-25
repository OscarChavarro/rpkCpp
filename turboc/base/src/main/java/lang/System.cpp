#include <stdlib.h>
#ifdef __TURBOC__
#include <sys/timeb.h>
#else
#include <sys/time.h>
#endif

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "java/util/TreeMap.h"

#include "java/lang/System.h"

// The C standard streams, shared with `printf` and `fprintf(stderr, ...)`
// (opening "/dev/stdout" again would give a second file position that
// overwrites the output redirected to a regular file). Not private static
// members, as Turbo C++ 3.0 does not let the initializers of out and err
// use them
static FileOutputStream standardOutput(stdout);
static FileOutputStream standardError(stderr);
PrintStream System::out(&standardOutput);
PrintStream System::err(&standardError);

void
System::exit(int status) {
    ::exit(status);
}

#ifdef __TURBOC__
// DOS has no gettimeofday: millisecond resolution wall clock (its 32 bit
// long long holds milliseconds since 1970 until 1994 only, so the times
// count from the first call)
static long long
millisecondsSinceFirstCall() {
    static long firstSecond = -1;
    struct timeb now;
    ftime(&now);
    if ( firstSecond < 0 ) {
        firstSecond = (long)now.time;
    }
    return ((long long)now.time - firstSecond) * 1000 + now.millitm;
}

long long
System::nanoTime() {
    return millisecondsSinceFirstCall() * 1000000;
}

long long
System::currentTimeMillis() {
    return millisecondsSinceFirstCall();
}
#else
long long
System::nanoTime() {
    // C++98 has no monotonic clock: microsecond resolution wall clock
    struct timeval now;
    gettimeofday(&now, NULL);
    return (long long)now.tv_sec * VSDK_LL(1000000000) + (long long)now.tv_usec * VSDK_LL(1000);
}

long long
System::currentTimeMillis() {
    struct timeval now;
    gettimeofday(&now, NULL);
    return (long long)now.tv_sec * VSDK_LL(1000) + (long long)now.tv_usec / VSDK_LL(1000);
}
#endif


static TreeMap<String, String>& properties()
{
    static TreeMap<String, String> table;
    return table;
}

static ReentrantLock& propertiesLock()
{
    static ReentrantLock lock;
    return lock;
}


String
System::getProperty(const String& key) {
    return getProperty(key, "");
}

String
System::getProperty(const String& key, const String& defaultValue) {
    String value(defaultValue);
    propertiesLock().lock();
    try {
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const String *foundRef = properties().get(key);
        if ( foundRef != NULL ) {
            value = *foundRef;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        propertiesLock().unlock();
        throw;
    }
#endif
    propertiesLock().unlock();
    return value;
}

String
System::setProperty(const String& key, const String& value) {
    String previous;
    propertiesLock().lock();
    try {
        /// BORROW: result of `TreeMap::get`; valid in this function; never deleted here.
        const String *foundRef = properties().get(key);
        if ( foundRef != NULL ) {
            previous = *foundRef;
        }
        properties().put(key, value);
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( ... ) {
        propertiesLock().unlock();
        throw;
    }
#endif
    propertiesLock().unlock();
    return previous;
}
