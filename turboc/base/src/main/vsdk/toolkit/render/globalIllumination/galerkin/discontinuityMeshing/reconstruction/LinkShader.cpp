#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/linking/TriangleLink.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/clustering/ClusterNode.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/LinkShader.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/PointFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/TriangleFormFactor.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/transport/VisibilityClassifier.h"

void
LinkShader::collectLeaves(
    const TriangleElement *element,
    const Vector2Dd &point,
    double tolerance,
    ArrayList<const TriangleElement *> *leaves)
{
    if ( !element->contains(point, tolerance) ) {
        return;
    }
    if ( element->isLeaf() ) {
        leaves->add(element);
        return;
    }
    for ( int i = 0; i < element->getNumberOfChildren(); i++ ) {
        collectLeaves(element->getChild(i), point, tolerance, leaves);
    }
}

double
LinkShader::nodeVisibility(
    const Vector3Dd &point,
    const TriangleElement *receiver,
    const TriangleElement *source,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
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
                        point, source->spacePointAt(u, v), receiver, source, visibilityQuery, scratch, epsilon) ) {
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
    const PatchMesh *mesh,
    const TriangleElement *leaf,
    const Vector2Dd &point,
    BOOLEAN recomputeVisibility,
    const GalerkinVisibilityQuery *visibilityQuery,
    WorkerScratch *scratch,
    double epsilon)
{
    if ( method == METHOD_A ) {
        ArrayList<const TriangleElement *> leaves;
        int i;
        for ( i = 0; i < mesh->getNumberOfRoots(); i++ ) {
            collectLeaves(mesh->getRoot(i), point, mesh->getLengthTolerance(), &leaves);
        }
        if ( leaves.size() == 0 ) {
            return leaf->getRadiance();
        }
        ColorRgb sum(0.0, 0.0, 0.0);
        for ( i = 0; i < leaves.size(); i++ ) {
            sum = sum.add(leaves.get(i)->getRadiance());
        }
        return sum.multiply(1.0 / ((double)(leaves.size())));
    }

    const Vector3Dd spacePoint = mesh->getFrame().toSpace(point);
    const Vector3Dd &normal = mesh->getFrame().getNormal();
    // Method D: the class of the node in the shadow regions of each source
    // polygon met, so that only a node in a penumbra traces shadow rays
    int classifiedPolygon[NODE_CLASS_CACHE];
    ShadowRegions::Visibility polygonClass[NODE_CLASS_CACHE];
    int classifiedPolygons = 0;
    ColorRgb received;
    if ( mesh->getClusterNode() != NULL ) {
        received = mesh->getClusterNode()->getAccumulatedReceived();
    }
    for ( const TriangleElement *element = leaf; element != NULL; element = element->getParent() ) {
        received = received.add(element->getClusterReceived());
        for ( int i = 0; i < element->getNumberOfLinks(); i++ ) {
            const TriangleLink *link = element->getLink(i);
            const TriangleElement *source = link->getSource();
            Vector3Dd corners[3];
            for ( int k = 0; k < 3; k++ ) {
                corners[k] = source->getSpaceVertex(k);
            }
            const double formFactor = PointFormFactor::toTriangle(
                spacePoint, normal, corners, source->getMesh()->getFrame().getNormal());
            if ( formFactor <= 0.0 ) {
                continue;
            }
            double visibility = link->getVisibleFraction();
            if ( link->getVisibility() == ShadowRegions::VISIBLE ) {
                visibility = 1.0;
            } else if ( method == METHOD_D && recomputeVisibility && source->getMesh()->getSourcePolygonIndex() >= 0 ) {
                const int sourcePolygon = source->getMesh()->getSourcePolygonIndex();
                int c = 0;
                while ( c < classifiedPolygons && classifiedPolygon[c] != sourcePolygon ) {
                    c++;
                }
                ShadowRegions::Visibility nodeClass;
                if ( c < classifiedPolygons ) {
                    nodeClass = polygonClass[c];
                } else {
                    nodeClass = VisibilityClassifier::classifyPoint(mesh, source->getMesh(), point);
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
                    visibility = nodeVisibility(spacePoint, element, source, visibilityQuery, scratch, epsilon);
                }
            }
            received = received.addScaled(formFactor * visibility, source->getRadiance());
        }
    }
    return mesh->getSelfEmittedRadiance().add(mesh->getReflectance().multiply(received));
}
