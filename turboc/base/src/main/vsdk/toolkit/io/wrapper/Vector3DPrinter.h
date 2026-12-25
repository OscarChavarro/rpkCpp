#ifndef __VECTOR_3_D_PRINTER__
#define __VECTOR_3_D_PRINTER__

#include "java/io/PrintStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
class Vector3DPrinter {
  public:
    /// BORROW: `streamRef`: valid during the call; never deleted here.
    static void print(const Vector3Dd &vector, PrintStream *streamRef);
};

#endif
