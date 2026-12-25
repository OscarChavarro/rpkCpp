#ifndef __HALF_SPACE__
#define __HALF_SPACE__

#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class HalfSpace : public Surface {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~HalfSpace() {}
};

#endif
