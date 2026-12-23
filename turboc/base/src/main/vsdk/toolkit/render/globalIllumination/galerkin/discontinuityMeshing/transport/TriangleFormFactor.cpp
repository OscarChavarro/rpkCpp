#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinRayExclusions.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/PatchMesh.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"

BOOLEAN
TriangleFormFactor::unoccluded(
    const Vector3Dd &x,
    const Vector3Dd &y,
    const TriangleElement *receiver,
    const TriangleElement *source,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
    double epsilon)
{
    Vector3Dd direction = x.subtract(y);
    const double distance = direction.length();
    if ( distance < epsilon ) {
        return TRUE;
    }
    direction = direction.multiply(1.0 / distance);
    const PatchMesh *receiverMesh = receiver->getMesh();
    const PatchMesh *sourceMesh = source->getMesh();
    const GalerkinRayExclusions exclusions(
        receiverMesh->getFaceIndex(),
        receiverMesh->getTwinFaceIndex(),
        sourceMesh->getFaceIndex(),
        sourceMesh->getTwinFaceIndex(),
        -1, 0, -1,
        -1, 0, -1);
    Ray ray;
    ray.setOrigin(y);
    ray.setDirection(direction);
    double shortenedDistance = distance * (1.0 - epsilon);
    scratch->countShadowRay();
    return visibilityQuery->anyFrontFaceHit(
        &ray,
        epsilon * shortenedDistance,
        &shortenedDistance,
        exclusions,
        scratch->getVisibilityWorkspace()) < 0;
}

double
TriangleFormFactor::kernel(
    const Vector3Dd &x,
    const Vector3Dd &y,
    const TriangleElement *receiver,
    const TriangleElement *source,
    BOOLEAN sampleVisibility,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
    double epsilon,
    double *visibleKernel)
{
    *visibleKernel = 0.0;
    // From source to receiver (y to x), for the one-sided surfaces
    Vector3Dd direction = x.subtract(y);
    const double distance = direction.length();
    if ( distance < epsilon ) {
        return 0.0;
    }
    direction = direction.multiply(1.0 / distance);
    const double cosThetaY = direction.dotProduct(source->getMesh()->getFrame().getNormal());
    if ( cosThetaY <= 0.0 ) {
        return 0.0;
    }
    const double cosThetaX = -direction.dotProduct(receiver->getMesh()->getFrame().getNormal());
    if ( cosThetaX <= 0.0 ) {
        return 0.0;
    }
    const double value = cosThetaX * cosThetaY / (M_PI * distance * distance);
    if ( !sampleVisibility || unoccluded(x, y, receiver, source, visibilityQuery, scratch, epsilon) ) {
        *visibleKernel = value;
    }
    return value;
}

TriangleLink *
TriangleFormFactor::createLink(
    TriangleElement *receiver,
    TriangleElement *source,
    const CubatureRule &receiverRule,
    const CubatureRule &sourceRule,
    const VisibilityClassifier &classifier,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
    double epsilon)
{
    const ShadowRegions::Visibility visibility = classifier.classify(receiver, source);
    if ( visibility == ShadowRegions::OCCLUDED ) {
        return NULL;
    }
    const BOOLEAN sampleVisibility = visibility == ShadowRegions::PARTIAL;
    Vector3Dd sourceNode[MAXIMUM_NODES];
    const int numberOfSourceNodes = sourceRule.getNumberOfNodes();
    for ( int l = 0; l < numberOfSourceNodes; l++ ) {
        sourceNode[l] = source->spacePointAt(sourceRule.getU(l), sourceRule.getV(l));
    }

    double formFactor = 0.0;
    double unoccludedFormFactor = 0.0;
    double minimum = 0.0;
    double maximum = 0.0;
    for ( int k = 0; k < receiverRule.getNumberOfNodes(); k++ ) {
        const Vector3Dd x = receiver->spacePointAt(receiverRule.getU(k), receiverRule.getV(k));
        double pointFormFactor = 0.0;
        double unoccludedPointFormFactor = 0.0;
        for ( int l = 0; l < numberOfSourceNodes; l++ ) {
            double visible;
            unoccludedPointFormFactor += sourceRule.getWeight(l) * kernel(
                x, sourceNode[l], receiver, source, sampleVisibility, visibilityQuery, scratch, epsilon, &visible);
            pointFormFactor += sourceRule.getWeight(l) * visible;
        }
        pointFormFactor *= source->getArea();
        unoccludedPointFormFactor *= source->getArea();
        if ( unoccludedPointFormFactor > 1.0 ) {
            // The same scale for both, so that the visible fraction is kept
            pointFormFactor /= unoccludedPointFormFactor;
            unoccludedPointFormFactor = 1.0;
        }
        formFactor += receiverRule.getWeight(k) * pointFormFactor;
        unoccludedFormFactor += receiverRule.getWeight(k) * unoccludedPointFormFactor;
        if ( k == 0 || pointFormFactor < minimum ) {
            minimum = pointFormFactor;
        }
        if ( k == 0 || pointFormFactor > maximum ) {
            maximum = pointFormFactor;
        }
    }

    if ( maximum <= 0.0 ) {
        return NULL;
    }
    return new TriangleLink(receiver, source, formFactor, minimum, maximum, unoccludedFormFactor, visibility);
}
