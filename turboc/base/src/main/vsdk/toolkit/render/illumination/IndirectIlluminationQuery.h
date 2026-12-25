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
    /// BORROW: of the shader that makes the query; valid during the shading call; never deleted
    /// here.
    const ArrayList<Light*>* lightsRef;
    /// BORROW: of the shader that makes the query; valid during the shading call; never deleted
    /// here.
    const RayHit* hitRef;
    Vector3Dd shadingNormal;
    /// BORROW: of the shader that makes the query; valid during the shading call; never deleted
    /// here.
    const SimpleMaterial* materialRef;
    /// BORROW: of the shader that makes the query; valid during the shading call; never deleted
    /// here.
    Image* textureRef;

  public:
    /// BORROW: `inHitRef`: kept in attribute `hitRef` (see its owner); never deleted here.
    /// BORROW: `inMaterialRef`: kept in attribute `materialRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inTextureRef`: kept in attribute `textureRef` (see its owner); never deleted here.
    IndirectIlluminationQuery(
        const ArrayList<Light*>& inLights,
        const RayHit* inHitRef,
        const Vector3Dd& inShadingNormal,
        const SimpleMaterial* inMaterialRef,
        Image* inTextureRef = 0) :
        lightsRef(&inLights),
        hitRef(inHitRef),
        shadingNormal(inShadingNormal),
        materialRef(inMaterialRef),
        textureRef(inTextureRef)
    {
    }

    const ArrayList<Light*>& getLights() const { return *lightsRef; }
    /// BORROW (return): attribute `hitRef`; never deleted by the caller.
    const RayHit* getHit() const { return hitRef; }
    const Vector3Dd& getShadingNormal() const { return shadingNormal; }
    /// BORROW (return): attribute `materialRef`; never deleted by the caller.
    const SimpleMaterial* getMaterial() const { return materialRef; }
    /// BORROW (return): attribute `textureRef`; never deleted by the caller.
    Image* getTexture() const { return textureRef; }
};

#endif
