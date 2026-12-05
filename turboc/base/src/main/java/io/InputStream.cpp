#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/InputStream.h"

const Class InputStream::CLASS = { "InputStream", NULL };

const Class *
InputStream::getClass() const {
    return &CLASS;
}

BOOLEAN
InputStream::instanceOf(const Class &type) const {
    return type.isAssignableFrom(getClass());
}

void
InputStream::dispose() {
    close();
}

InputStream::~InputStream() {}

long
InputStream::skip(long count) {
    unsigned char discarded[256];
    long skipped = 0;
    while ( skipped < count ) {
        long chunk = count - skipped;
        if ( chunk > ((long)(sizeof(discarded))) ) {
            chunk = ((long)(sizeof(discarded)));
        }
        const int n = read(discarded, 0, ((int)(chunk)));
        if ( n <= 0 ) {
            break;
        }
        skipped += n;
    }
    return skipped;
}

int
InputStream::available() {
    return 0;
}
