#ifndef __RAY_INSTANCE_STEP__
#define __RAY_INSTANCE_STEP__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
class Entity;

// Identity is borrowed; transforms are owned snapshots from child to parent and back.
class RayInstanceStep {
private:
    /// BORROW: instance of the scene; valid while the scene lives; never deleted here.
    const Entity* instanceRef;
    Matrix4x4d childToParent;
    Matrix4x4d parentToChild;

public:
    RayInstanceStep();
    /// BORROW: `instanceRef`: kept in attribute `instanceRef` (see its owner); never deleted here.
    RayInstanceStep(const Entity* instanceRef, const Matrix4x4d& childToParent,
        const Matrix4x4d& parentToChild);

    /// BORROW (return): attribute `instanceRef`; never deleted by the caller.
    const Entity *getInstance() const { return instanceRef; }
    const Matrix4x4d &getChildToParent() const { return childToParent; }
    const Matrix4x4d &getParentToChild() const { return parentToChild; }
};
#endif
