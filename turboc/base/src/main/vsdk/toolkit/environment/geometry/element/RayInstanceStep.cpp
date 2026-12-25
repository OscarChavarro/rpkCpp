#include "vsdk/toolkit/environment/geometry/element/RayInstanceStep.h"
RayInstanceStep::RayInstanceStep() : instanceRef(NULL), childToParent(), parentToChild() {}
RayInstanceStep::RayInstanceStep(const Entity* valueRef, const Matrix4x4d& forward,
    const Matrix4x4d& inverse) : instanceRef(valueRef), childToParent(forward), parentToChild(inverse) {}
