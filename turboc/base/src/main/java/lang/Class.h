#ifndef __CLASS__
#define __CLASS__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"

/**
Emulation of `java.lang.Class`, the run time description of a class of the
port: its simple name and its superclass.

Each class of a described hierarchy declares
<pre>
    static const Class CLASS;
    virtual const Class *getClass() const;
</pre>
and defines them in its implementation file, i.e.
<pre>
    const Class Sphere::CLASS = { "Sphere", &Solid::CLASS };

    const Class *
    Sphere::getClass() const
    {
        return &CLASS;
    }
</pre>
so `instanceof` tests are written as `geometry->instanceOf(Sphere::CLASS)`,
followed by a conventional cast `(Sphere *)geometry`.

C++ port note: the members are public so the descriptors are aggregates,
initialized at compile time (independent of the order of initialization of
the static objects of each module). Only the first superclass is
described: interfaces (as `Material`) are not part of the chain.
*/
class Class {
  public:
    /// BORROW: string constant; never deleted.
    const char *simpleNameRef;
    /// BORROW: static descriptor of the superclass, or null at the root; never deleted.
    const Class *superclassRef;

    /**
    @return the name of the class, without namespaces
    */
    /// BORROW (return): attribute `simpleNameRef`; never deleted by the caller.
    const char *getSimpleName() const
    {
        return simpleNameRef;
    }

    /**
    @return the superclass, or NULL for the root of a hierarchy
    */
    /// BORROW (return): attribute `superclassRef`; never deleted by the caller.
    const Class *getSuperclass() const
    {
        return superclassRef;
    }

    /**
    @return true if `otherRef` is this class or one of its subclasses
    */
    /// BORROW: `otherRef`: valid during the call; never deleted here.
    BOOLEAN isAssignableFrom(const Class *otherRef) const
    {
        /// BORROW: `superclassRef`, parameter `otherRef`; valid in this function; never deleted
        /// here.
        for ( const Class *cRef = otherRef; cRef != NULL; cRef = cRef->superclassRef ) {
            if ( cRef == this ) {
                return TRUE;
            }
        }
        return FALSE;
    }
};

#endif
