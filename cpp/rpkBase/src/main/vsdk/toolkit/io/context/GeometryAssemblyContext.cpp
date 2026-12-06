#include "vsdk/toolkit/io/context/GeometryAssemblyContext.h"

GeometryAssemblyContext::GeometryAssemblyContext():
    currentVertexName(),
    currentObjectName(),
    inSurface(false),
    inComplex(false),
    sceneBuilder(nullptr)
{
}
