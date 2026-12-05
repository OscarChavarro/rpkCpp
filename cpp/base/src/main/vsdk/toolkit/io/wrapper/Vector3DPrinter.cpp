#include "java/lang/Double.h"
#include "vsdk/toolkit/io/wrapper/Vector3DPrinter.h"

/**
Prints the coordinates of a vector, separated by spaces, as
`Double.toString` writes them (the same text in all the ports).
*/
void
Vector3DPrinter::print(const Vector3Dd &vector, java::PrintStream *stream) {
    if ( stream == nullptr ) {
        return;
    }
    const java::String text = java::Double::toString(vector.x()) + " " +
        java::Double::toString(vector.y()) + " " +
        java::Double::toString(vector.z());
    stream->print(text.c_str());
}
