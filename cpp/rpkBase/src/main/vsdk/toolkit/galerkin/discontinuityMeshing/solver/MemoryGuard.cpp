#include <fcntl.h>
#include <unistd.h>

#include "java/lang/System.h"
#include "vsdk/toolkit/galerkin/discontinuityMeshing/solver/MemoryGuard.h"

MemoryGuard::MemoryGuard(long long inLimitBytes):
    limitBytes(inLimitBytes),
    trippedBytes(0),
    nextCheck(0)
{
}

/**
The second field of /proc/self/statm, in pages
*/
long long
MemoryGuard::residentBytes() {
    const int file = open("/proc/self/statm", O_RDONLY | O_CLOEXEC);
    if ( file < 0 ) {
        return 0;
    }
    char text[128];
    const ssize_t length = read(file, text, sizeof(text) - 1);
    close(file);
    if ( length <= 0 ) {
        return 0;
    }
    text[length] = '\0';
    int position = 0;
    while ( position < length && text[position] != ' ' ) {
        position++;
    }
    long long pages = 0;
    for ( position++; position < length && text[position] >= '0' && text[position] <= '9'; position++ ) {
        pages = 10 * pages + (text[position] - '0');
    }
    return pages * sysconf(_SC_PAGESIZE);
}

long long
MemoryGuard::physicalBytes() {
    return static_cast<long long>(sysconf(_SC_PHYS_PAGES)) * sysconf(_SC_PAGESIZE);
}

bool
MemoryGuard::check() {
    if ( limitBytes <= 0 ) {
        return false;
    }
    if ( trippedBytes.get() != 0 ) {
        return true;
    }
    // One worker reads: the one that moves the next check time forward
    const long long now = java::System::nanoTime();
    const long long due = nextCheck.get();
    if ( now < due || nextCheck.getAndSet(now + CHECK_INTERVAL_NANOSECONDS) != due ) {
        return false;
    }
    return checkNow();
}

bool
MemoryGuard::checkNow() {
    if ( limitBytes <= 0 ) {
        return false;
    }
    if ( trippedBytes.get() != 0 ) {
        return true;
    }
    const long long resident = residentBytes();
    if ( resident > limitBytes ) {
        trippedBytes.set(resident);
        return true;
    }
    return false;
}

bool
MemoryGuard::isTripped() const {
    return trippedBytes.get() != 0;
}

long long
MemoryGuard::getTrippedBytes() const {
    return trippedBytes.get();
}

long long
MemoryGuard::getLimitBytes() const {
    return limitBytes;
}
