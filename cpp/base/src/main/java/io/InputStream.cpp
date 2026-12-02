#include "java/io/InputStream.h"
namespace java {

void
InputStream::dispose() {
    close();
}

InputStream::~InputStream() = default;

long
InputStream::skip(long count) {
    unsigned char discarded[256];
    long skipped = 0;
    while ( skipped < count ) {
        long chunk = count - skipped;
        if ( chunk > static_cast<long>(sizeof(discarded)) ) {
            chunk = static_cast<long>(sizeof(discarded));
        }
        const int n = read(discarded, 0, static_cast<int>(chunk));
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

}
