#ifndef __INDIRECT_ILLUMINATION_QUERY__
#define __INDIRECT_ILLUMINATION_QUERY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"

class Image;
class Light;
class RayHit;
class SimpleMaterial;

/**
What an `IndirectIlluminationProvider` reads about the surface point being
shaded: the lights of the scene, the hit (point, texture coordinate, mesh
and triangle identifiers), the shading normal (after the bump map), the
material and the texture, if any. The caller owns all of them; the query only points to them.

Immutable value.
*/
class IndirectIlluminationQuery {
  private:
    const ArrayList<Light*>* lights;
    const RayHit* hit;
    Vector3Dd shadingNormal;
    const SimpleMaterial* material;
    Image* texture;

  public:
    IndirectIlluminationQuery(
        const ArrayList<Light*>& inLights,
        const RayHit* inHit,
        const Vector3Dd& inShadingNormal,
        const SimpleMaterial* inMaterial,
        Image* inTexture = 0) :
        lights(&inLights),
        hit(inHit),
        shadingNormal(inShadingNormal),
        material(inMaterial),
        texture(inTexture)
    {
    }

    const ArrayList<Light*>& getLights() const { return *lights; }
    const RayHit* getHit() const { return hit; }
    const Vector3Dd& getShadingNormal() const { return shadingNormal; }
    const SimpleMaterial* getMaterial() const { return material; }
    Image* getTexture() const { return texture; }
};

#endif
