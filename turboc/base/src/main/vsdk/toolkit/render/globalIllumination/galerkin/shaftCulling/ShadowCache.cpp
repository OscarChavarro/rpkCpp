#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/ShadowCache.h"

/**
Initialize/empty the shadow cache
*/
ShadowCache::ShadowCache(): faceCache() {
    numberOfCachedFaces = 0;
    for ( int i = 0; i < MAX_CACHE; i++ ) {
        faceCache[i] = -1;
    }
}

ShadowCache::~ShadowCache() {
    numberOfCachedFaces = 0;
}

/**
Test ray against faces in the shadow cache. Returns -1 if the ray hits
no faces in the shadow cache, or the first hit face otherwise
*/
int
ShadowCache::cacheHit(const GalerkinFaceTable &faces, const Ray *rayRef, double *distanceRef, const GalerkinRayExclusions &exclusions, double epsilon) const {
    for ( int i = 0; i < numberOfCachedFaces; i++ ) {
        if ( GalerkinOccluderTest::faceHit(faces, faceCache[i], rayRef, TRUE, FALSE, epsilon * (*distanceRef), distanceRef, exclusions) ) {
            return faceCache[i];
        }
    }
    return -1;
}

/**
Replace least recently added face
*/
void
ShadowCache::addToShadowCache(const int face) {
    faceCache[numberOfCachedFaces % MAX_CACHE] = face;
    if ( numberOfCachedFaces < MAX_CACHE ) {
        numberOfCachedFaces++;
    }
}
