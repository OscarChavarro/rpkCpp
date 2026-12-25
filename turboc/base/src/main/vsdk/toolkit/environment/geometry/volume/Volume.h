#ifndef __VOLUME__
#define __VOLUME__

#include "vsdk/toolkit/environment/geometry/Geometry.h"
class PolyhedralBoundedSolid;

class Volume : public Geometry {
public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    virtual ~Volume() {}
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();
};

#endif
