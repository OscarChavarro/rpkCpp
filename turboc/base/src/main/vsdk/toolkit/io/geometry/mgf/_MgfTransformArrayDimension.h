#ifndef __MGF_TRANSFORM_ARRAY_DIM__
#define __MGF_TRANSFORM_ARRAY_DIM__

#include "vsdk/toolkit/common/VSDK.h"
/**
One dimension "-a n" of an "xf" array: its size and the counter that runs
from 0 to n - 1, with the text the counter is given to the transform and to
the instance name
*/
class _MgfTransformArrayDimension {
  private:
    enum { COUNTER_TEXT_SIZE = 8 };

    short counter;
    short size;
    char counterText[COUNTER_TEXT_SIZE];

  public:
    _MgfTransformArrayDimension();

    // Starts the counter at 0
    void start(short inSize);

    // Increments the counter; false when it reached the size
    BOOLEAN advance();
    // Back to 0, text included
    void restart();
    // Writes the counter into its text
    void updateCounterText();

    /// BORROW (return): character array inside this object; valid while it lives; never deleted by
    /// the caller.
    const char *getCounterText() const;
};

#endif
