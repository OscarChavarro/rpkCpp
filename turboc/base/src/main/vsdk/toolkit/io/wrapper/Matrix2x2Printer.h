#ifndef __MATRIX_2_X_2_PRINTER__
#define __MATRIX_2_X_2_PRINTER__

#include "java/io/PrintStream.h"
#include "vsdk/toolkit/common/linealAlgebra/Matrix2x2.h"
class Matrix2x2Printer {
  public:
    /// BORROW: `streamRef`: valid during the call; never deleted here.
    static void print(const Matrix2x2 &matrix, PrintStream *streamRef);
};

#endif
