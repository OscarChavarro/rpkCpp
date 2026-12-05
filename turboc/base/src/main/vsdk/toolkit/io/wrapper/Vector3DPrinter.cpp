#include <stddef.h>
#include "java/lang/Double.h"
#include "vsdk/toolkit/io/wrapper/Vector3DPrinter.h"

/**
Prints the coordinates of a vector, separated by spaces, as
`Double.toString` writes them (the same text in all the ports).
*/
void
Vector3DPrinter::print(const Vector3Dd &vector, PrintStream *stream) {
    if ( stream == NULL ) {
        return;
    }
    const String text = Double::toString(vector.x()) + " " +
        Double::toString(vector.y()) + " " +
        Double::toString(vector.z());
    stream->print(text.c_str());
}
