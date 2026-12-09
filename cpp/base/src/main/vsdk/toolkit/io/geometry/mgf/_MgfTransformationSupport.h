#ifndef __MGF_TRANSFORMATION_SUPPORT__
#define __MGF_TRANSFORMATION_SUPPORT__

#include "vsdk/toolkit/common/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfReaderState.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformArray.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransform.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformContext.h"

/**
The transformation handler should do most of the work that needs
doing. Just pass it any xf entities, then use the associated
functions to transform and translate positions, transform vectors
(without translation), rotate vectors (without scaling) and scale
values appropriately.

The routines mgfTransformPoint and mgfTransformVector takes two
3-D vectors (which may be identical), transforms the second and
puts the result into the first.
*/

class _MgfTransformationSupport {
  private:
    static long computeUniqueId(const Matrix4x4d *xfm);
    static double d2r(double a);
    static int checkForBadArguments(const java::ArrayList<java::String> &av, int first, const char *fl);
    static bool checkArgument(int a, const char *l, const java::ArrayList<java::String> &av, int i);
    static int transformName(const _MgfTransformArray *ap, _MgfReaderState *state);
    static int arrayDimensions(const java::ArrayList<java::String> &av);
    static _MgfTransformContext *newTransform(const java::ArrayList<java::String> &av, _MgfReaderState *state);
    static java::ArrayList<java::String> appliedArguments(const _MgfTransformContext *spec);
    static void finish(int count, _MgfTransform *ret, const Matrix4x4d *transformMatrix, double scaTransform);
    static int xf(_MgfTransform *ret, const java::ArrayList<java::String> &av);

  public:
    static int handleTransformationEntity(const java::ArrayList<java::String> &av, _MgfReaderState *state);
    static void mgfTransformPoint(Vector3Dd *v1, const Vector3Dd *v2, const _MgfReaderState *state); // Transform point
    static void mgfTransformVector(Vector3Dd *v1, const Vector3Dd *v2, const _MgfReaderState *state); // Transform vector
};

#endif
