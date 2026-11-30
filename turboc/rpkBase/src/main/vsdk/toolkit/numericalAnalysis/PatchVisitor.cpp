#include "vsdk/toolkit/numericalAnalysis/quasiMonteCarlo/Niederreiter31.h"
#include "vsdk/toolkit/numericalAnalysis/PatchVisitor.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkRayHit.h"

int
PatchVisitor::getNumberOfSamples(const Patch *patch) {
    int numberOfSamples = 1;
    if ( patch->material->getBsdf() != NULL && patch->material->getBsdf()->splitBsdfIsTextured() ) {
        if ( patch->vertex[0]->textureCoordinates == patch->vertex[1]->textureCoordinates &&
             patch->vertex[0]->textureCoordinates == patch->vertex[2]->textureCoordinates &&
             (patch->numberOfVertices == 3 || patch->vertex[0]->textureCoordinates == patch->vertex[3]->textureCoordinates) &&
             patch->vertex[0]->textureCoordinates != NULL ) {
            // All vertices have same texture coordinates (important special case)
            numberOfSamples = 1;
        } else {
            numberOfSamples = 100;
        }
    }
    return numberOfSamples;
}

/**
Use next function (with PatchListIterate) to close any open files of the patch use for recording
Computes average scattered power and emittance of the Patch
*/
ColorRgb
PatchVisitor::averageNormalAlbedo(const Patch *patch, char components) {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    RpkRayHit hit;

    hit.init(patch, &patch->midPoint, &patch->normal, patch->material);

    const int numberOfSamples = getNumberOfSamples(patch);
    for ( int i = 0; i < numberOfSamples; i++ ) {
        ColorRgb sample(0.0, 0.0, 0.0);
        const unsigned *xi = Niederreiter31::niederreiter31(i);
        hit.setUv(xi[0] * Niederreiter31::RECIP, xi[1] * Niederreiter31::RECIP);
        Vector3Dd position = hit.getPoint();
        patch->pointBarycentricMapping(hit.getUv().x, hit.getUv().y, &position);
        if ( patch->material->getBsdf() != NULL ) {
            sample = patch->material->getBsdf()->splitBsdfScatteredPower(hit.shadingContext(NULL, VSDK::EPSILON), components);
        }
        r += sample.getR();
        g += sample.getG();
        b += sample.getB();
    }
    const double inv = 1.0 / ((double)(numberOfSamples));
    return ColorRgb(r * inv, g * inv, b * inv);
}

ColorRgb
PatchVisitor::averageEmittance(const Patch *patch, char components) {
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    RpkRayHit hit;
    hit.init(patch, &patch->midPoint, &patch->normal, patch->material);

    const int numberOfSamples = getNumberOfSamples(patch);
    for ( int i = 0; i < numberOfSamples; i++ ) {
        ColorRgb sample(0.0, 0.0, 0.0);
        const unsigned *xi = Niederreiter31::niederreiter31(i);
        hit.setUv(xi[0] * Niederreiter31::RECIP, xi[1] * Niederreiter31::RECIP);
        Vector3Dd position = hit.getPoint();
        patch->pointBarycentricMapping(hit.getUv().x, hit.getUv().y, &position);

        if ( patch->material->getEdf() != NULL ) {
            ShadingContext context = hit.shadingContext(NULL, VSDK::EPSILON);
            sample = patch->material->getEdf()->phongEmittance(&context, components);
        }
        r += sample.getR();
        g += sample.getG();
        b += sample.getB();
    }
    const double inv = 1.0 / ((double)(numberOfSamples));
    return ColorRgb(r * inv, g * inv, b * inv);
}
