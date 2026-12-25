#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

void
LinkShader::collectLeaves(
    const TriangleElement *elementRef,
    const Vector2Dd &point,
    double tolerance,
    ArrayList<const TriangleElement *> *leavesRef)
{
    if ( !elementRef->contains(point, tolerance) ) {
        return;
    }
    if ( elementRef->isLeaf() ) {
        leavesRef->add(elementRef);
        return;
    }
    for ( int i = 0; i < elementRef->getNumberOfChildren(); i++ ) {
        collectLeaves(elementRef->getChild(i), point, tolerance, leavesRef);
    }
}

double
LinkShader::nodeVisibility(
    const Vector3Dd &point,
    const TriangleElement *receiverRef,
    const TriangleElement *sourceRef,
    const GalerkinVisibilityQuery *visibilityQueryRef,
    WorkerScratch *scratchRef,
    double epsilon)
{
    int visible = 0;
    int total = 0;
    const double step = 1.0 / STRATIFICATION;
    for ( int i = 0; i < STRATIFICATION; i++ ) {
        for ( int j = 0; i + j < STRATIFICATION; j++ ) {
            // Upward sub-triangle (i, j), (i + 1, j), (i, j + 1) and, but on the last diagonal, its downward neighbor
            for ( int k = 0; k < 2; k++ ) {
                if ( k == 1 && i + j == STRATIFICATION - 1 ) {
                    continue;
                }
                const double u = k == 0 ? (i + 1.0 / 3.0) * step : (i + 2.0 / 3.0) * step;
                const double v = k == 0 ? (j + 1.0 / 3.0) * step : (j + 2.0 / 3.0) * step;
                total++;
                if ( TriangleFormFactor::unoccluded(
                        point, sourceRef->spacePointAt(u, v), receiverRef, sourceRef, visibilityQueryRef, scratchRef, epsilon) ) {
                    visible++;
                }
            }
        }
    }
    return total > 0 ? ((double)(visible)) / total : 1.0;
}

ColorRgb
LinkShader::radianceAt(
    Method method,
    const PatchMesh *meshRef,
    const TriangleElement *leafRef,
    const Vector2Dd &point,
    BOOLEAN recomputeVisibility,
    const GalerkinVisibilityQuery *visibilityQueryRef,
    WorkerScratch *scratchRef,
    double epsilon)
{
    if ( method == METHOD_A ) {
        ArrayList<const TriangleElement *> leaves;
        int i;
        for ( i = 0; i < meshRef->getNumberOfRoots(); i++ ) {
            collectLeaves(meshRef->getRoot(i), point, meshRef->getLengthTolerance(), &leaves);
        }
        if ( leaves.size() == 0 ) {
            return leafRef->getRadiance();
        }
        ColorRgb sum(0.0, 0.0, 0.0);
        for ( i = 0; i < leaves.size(); i++ ) {
            sum = sum.add(leaves.get(i)->getRadiance());
        }
        return sum.multiply(1.0 / ((double)(leaves.size())));
    }

    const Vector3Dd spacePoint = meshRef->getFrame().toSpace(point);
    const Vector3Dd &normal = meshRef->getFrame().getNormal();
    // Method D: the class of the node in the shadow regions of each source
    // polygon met, so that only a node in a penumbra traces shadow rays
    int classifiedPolygon[NODE_CLASS_CACHE];
    ShadowRegions::Visibility polygonClass[NODE_CLASS_CACHE];
    int classifiedPolygons = 0;
    ColorRgb received;
    if ( meshRef->getClusterNode() != NULL ) {
        received = meshRef->getClusterNode()->getAccumulatedReceived();
    }
    /// BORROW: parameter `leafRef`, result of `TriangleElement::getParent`; valid in this function;
    /// never deleted here.
    for ( const TriangleElement *elementRef = leafRef; elementRef != NULL; elementRef = elementRef->getParent() ) {
        received = received.add(elementRef->getClusterReceived());
        for ( int i = 0; i < elementRef->getNumberOfLinks(); i++ ) {
            /// BORROW: result of `TriangleElement::getLink`; valid in this function; never deleted
            /// here.
            const TriangleLink *linkRef = elementRef->getLink(i);
            /// BORROW: result of `TriangleLink::getSource`; valid in this function; never deleted
            /// here.
            const TriangleElement *sourceRef = linkRef->getSource();
            Vector3Dd corners[3];
            for ( int k = 0; k < 3; k++ ) {
                corners[k] = sourceRef->getSpaceVertex(k);
            }
            const double formFactor = PointFormFactor::toTriangle(
                spacePoint, normal, corners, sourceRef->getMesh()->getFrame().getNormal());
            if ( formFactor <= 0.0 ) {
                continue;
            }
            double visibility = linkRef->getVisibleFraction();
            if ( linkRef->getVisibility() == ShadowRegions::VISIBLE ) {
                visibility = 1.0;
            } else if ( method == METHOD_D && recomputeVisibility && sourceRef->getMesh()->getSourcePolygonIndex() >= 0 ) {
                const int sourcePolygon = sourceRef->getMesh()->getSourcePolygonIndex();
                int c = 0;
                while ( c < classifiedPolygons && classifiedPolygon[c] != sourcePolygon ) {
                    c++;
                }
                ShadowRegions::Visibility nodeClass;
                if ( c < classifiedPolygons ) {
                    nodeClass = polygonClass[c];
                } else {
                    nodeClass = VisibilityClassifier::classifyPoint(meshRef, sourceRef->getMesh(), point);
                    if ( classifiedPolygons < NODE_CLASS_CACHE ) {
                        classifiedPolygon[classifiedPolygons] = sourcePolygon;
                        polygonClass[classifiedPolygons] = nodeClass;
                        classifiedPolygons++;
                    }
                }
                if ( nodeClass == ShadowRegions::VISIBLE ) {
                    visibility = 1.0;
                } else if ( nodeClass == ShadowRegions::OCCLUDED ) {
                    continue;
                } else {
                    visibility = nodeVisibility(spacePoint, elementRef, sourceRef, visibilityQueryRef, scratchRef, epsilon);
                }
            }
            received = received.addScaled(formFactor * visibility, sourceRef->getRadiance());
        }
    }
    return meshRef->getSelfEmittedRadiance().add(meshRef->getReflectance().multiply(received));
}
