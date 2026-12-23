#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ColorRgbMath.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/TriangleCubatureRule.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElement.h"

int GalerkinElement::numberOfElements = 0;
int GalerkinElement::numberOfClusters = 0;

/**
Orientation and position of regular sub-elements is fully determined by the following transformations.
A uniform mapping of parameter domain to the elements is supposed (in other words use uniformPoint() to map
(u,v) coordinates on the toplevel element to a 3D point on the patch). The sub-elements
have equal area. No explicit Jacobian stuff needed to compute integrals etc.
*/

/**
Up-transforms for regular quadrilateral sub-elements:

  (v)

   1 +---------+---------+
     |         |         |
     |         |         |
     | 3       | 4       |
 0.5 +---------+---------+
     |         |         |
     |         |         |
     | 1       | 2       |
   0 +---------+---------+
     0        0.5        1   (u)
*/
const Matrix2x2 GalerkinElement::quadToParentTransformMatrix[4] = {
    // 1: South-west [0, 0.5] x [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),

    // 2: South-east [0.5, 1] x [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),

    // 3: North-west [0, 0.5] x [0.5, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),

    // 4: North-east [0.5, 1] x [0.5, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.5)
};

/**
Up-transforms for regular triangular sub-elements:

 (v)

  1 +
    | \
    |   \
    |     \
    | 3     \
0.5 +---------+
    | \     4 | \
    |   \     |   \
    |     \   |     \
    | 1     \ | 2     \
  0 +---------+---------+
    0        0.5        1  (u)
*/
const Matrix2x2 GalerkinElement::triangleToParentTransformMatrix[4] = {
    // 1: Left [0, 0], [0.5, 0], [0, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.0),

    // 2: Right [0.5, 0], [1, 0], [0.5, 0.5]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0),

    // 3: Top [0, 0.5], [0.5, 0.5], [0, 1]
    Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5),

    // 4: Middle [0.5, 0.5], [0, 0.5], [0.5, 0]
    Matrix2x2(-0.5, 0.0, 0.0, -0.5, 0.5, 0.5)
};

/**
Private inner constructor, Use either galerkinElementCreateTopLevel() or CreateRegularSubElement().
The row (number) is reserved in the element table of the state by the caller
*/
GalerkinElement::GalerkinElement(GalerkinState *inGalerkinState, int inNumber):
    faceIndex(-1),
    node(-1),
    galerkinState(inGalerkinState),
    table(inGalerkinState->getElements()),
    number(inNumber),
    linkLists(inGalerkinState->getLinkLists()),
    id(0),
    parent(NULL),
    regularSubElements(NULL),
    irregularSubElements(NULL),
    transformToParent(NULL)
{

    linkLists->prepare(number);
    table->attach(number, this);

    setId(numberOfElements + 1); // Let the IDs start from 1, not 0
    setPotential(0.0);
    setReceivedPotential(0.0);
    setUnShotPotential(0.0);
    setDirectPotential(0.0);
    setParent(NULL);
    setRegularSubElements(NULL);
    setIrregularSubElements(NULL); // New list
    setTransformToParent(NULL);
    setArea(0.0);
    setChildNumber(NOT_A_REGULAR_SUB_ELEMENT);
    setBasisSize(0);
    setBasisUsed(0);
    setNumberOfPatches(1); // Correct for surface elements, it will be computed later for clusters
    setMinimumArea(Double::MAX_VALUE);
    setBlockerSize(0.0); // Correct eq. blocker size will be computer later on

    numberOfElements++;
}

/**
Creates the toplevel element for the face
*/
GalerkinElement *
GalerkinElement::createTopLevel(GalerkinState *inGalerkinState, const int inFaceIndex) {
    GalerkinElement *element = new GalerkinElement(inGalerkinState, inGalerkinState->prepareElements()->reserve(1));
    element->initTopLevel(inFaceIndex);
    return element;
}

void
GalerkinElement::initTopLevel(const int inFaceIndex) {
    faceIndex = inFaceIndex;
    const GalerkinFaceTable *faces = galerkinState->getFaces();
    setArea(faces->getFace(faceIndex).getArea());
    setMinimumArea(getArea());
    setBlockerSize(2.0 * ((double)(Math::sqrt(getArea() / M_PI))));
    setDirectPotential(0.0); // Every face starts without direct potential (GalerkinDirectPotentials)

    setRd(faces->getRd(faceIndex));
    if ( faces->isLightSource(faceIndex) ) {
        setFlags(getFlags() | (GalerkinElementFlags::IS_LIGHT_SOURCE_MASK));
        setEd(faces->getEd(faceIndex));
        setEd(getEd().scaleInverse(M_PI));
    }

    reAllocCoefficients();
}

/**
Creates a cluster element for the given node
The average projected area still needs to be determined
*/
GalerkinElement *
GalerkinElement::createCluster(GalerkinState *inGalerkinState, const int inNode) {
    GalerkinElement *element = new GalerkinElement(inGalerkinState, inGalerkinState->prepareElements()->reserve(1));
    element->initCluster(inNode);
    return element;
}

void
GalerkinElement::initCluster(const int inNode) {
    node = inNode;
    setArea(0.0); // Needs to be computed after the whole cluster hierarchy has been constructed
    setFlags(getFlags() | (GalerkinElementFlags::IS_CLUSTER_MASK));
    reAllocCoefficients();

    setRd(ColorRgb(1.0, 1.0, 1.0));

    // Whether the cluster contains light sources or not is also determined after the hierarchy is constructed
    numberOfClusters++;
}

GalerkinElement::~GalerkinElement() {
    for ( int i = 0; i < getNumberOfInteractions(); i++ ) {
        Interaction::release(getInteraction(i));
    }
    linkLists->release(number);

    if ( getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++) {
            delete getRegularSubElements()[i];
        }
        delete[] getRegularSubElements();
    }

    const BOOLEAN cluster = isCluster();
    table->release(number);
    numberOfElements--;
    if ( cluster ) {
        numberOfClusters--;
    }
}

void
GalerkinElement::setParent(GalerkinElement *value) {
    parent = value;
    table->setParent(number, value == NULL ? -1 : value->getNumber());
}

void
GalerkinElement::setRegularSubElements(GalerkinElement **value) {
    regularSubElements = value;
    table->setFirstRegularChild(number, value == NULL ? -1 : value[0]->getNumber());
}

/**
Computes the transform relating a surface element to the top-level element of
its face by concatenating the up-transforms of the element and of all its
parent elements. A top-level element needs no transform: nullptr is returned
and nothing is written in transform. Otherwise the composed transform is
written in transform, which is returned
*/
Matrix2x2 *
GalerkinElement::topTransform(Matrix2x2 *transform) const {
    if ( transformToParent == NULL ) {
        return NULL;
    }
    const GalerkinElement *window = this;
    *transform = *window->transformToParent;
    do {
        window = window->parent;
        if ( window != NULL && window->transformToParent != NULL ) {
            *transform = window->transformToParent->multiply(*transform);
        }
    } while ( window != NULL && window->transformToParent != NULL );
    return transform;
}

/**
Returns the total number of elements in use
*/
int
GalerkinElement::getNumberOfElements() {
    return numberOfElements;
}

int
GalerkinElement::getNumberOfClusters() {
    return numberOfClusters;
}

int
GalerkinElement::getNumberOfSurfaceElements() {
    return numberOfElements - numberOfClusters;
}

GalerkinElement *
GalerkinElement::fromFaceIndex(const GalerkinState *galerkinState, const int faceIndex) {
    GalerkinElement *element = galerkinState->topLevelElementOrNull(faceIndex);
    if ( element == NULL ) {
        System::err.printf("Fatal: Trying to access as GalerkinElement on a face without element\n");
        System::exit(1);
    }
    return element;
}

/**
Re-sizes the coefficients that represent radiance, received radiance and
un-shot radiance on the element. They live in the element table, with room
for the largest basis of the basis type: the coefficients of the previous size
are kept, the new ones are cleared
*/
void
GalerkinElement::reAllocCoefficients() {
    char localBasisSize = 0;

    if ( isCluster() ) {
        // We always use a constant basis on cluster elements
        localBasisSize = 1;
    } else {
        switch ( galerkinState->basisType ) {
            case GALERKIN_CONSTANT:
                localBasisSize = 1;
                break;
            case GALERKIN_LINEAR:
                localBasisSize = 3;
                break;
            case GALERKIN_QUADRATIC:
                localBasisSize = 6;
                break;
            case GALERKIN_CUBIC:
                localBasisSize = 10;
                break;
            default:
                Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementReAllocCoefficients", String("Invalid basis type ") + String::valueOf((int)galerkinState->basisType));
        }
    }
    if ( localBasisSize > table->getCoefficientsPerElement() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "reAllocCoefficients", "More radiance coefficients than the element table holds");
    }

    const char keptBasisSize = Math::min(getBasisSize(), localBasisSize);

    ColorRgb *radiance = getRadiance();
    ColorRgbMath::arrayClear(radiance + keptBasisSize, localBasisSize - keptBasisSize);

    ColorRgb *receivedRadiance = getReceivedRadiance();
    ColorRgbMath::arrayClear(receivedRadiance + keptBasisSize, localBasisSize - keptBasisSize);

    if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
        if ( isCluster() ) {
            // A new cleared array, as the previous one was replaced by a cleared one
            table->setHasUnShotRadiance(number, FALSE);
            table->setHasUnShotRadiance(number, TRUE);
        } else if ( getUnShotRadiance() != NULL ) {
            ColorRgbMath::arrayClear(getUnShotRadiance() + keptBasisSize, localBasisSize - keptBasisSize);
        } else {
            table->setHasUnShotRadiance(number, TRUE);
            // While a top-level element is being constructed it is not in the
            // scene's element table yet, and it is its face's top-level element
            // (a patch without material has a black Ed)
            const GalerkinElement *topLevelElement = getParent() == NULL ? this : galerkinState->topLevelElement(faceIndex);
            getUnShotRadiance()[0] = topLevelElement->getEd();
        }
    } else {
        table->setHasUnShotRadiance(number, FALSE);
    }

    setBasisSize(localBasisSize);
    if ( getBasisUsed() > getBasisSize() ) {
        setBasisUsed(getBasisSize());
    }
}

/**
Regularly subdivides the given element. A pointer to an array of 4 pointers to sub-elements is returned.

Only applicable to surface elements.
*/
void
GalerkinElement::regularSubDivide(double epsilon) {
    if ( isCluster() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
    }

    if ( getRegularSubElements() != NULL ) {
        return;
    }

    GalerkinElement **new4ChildrenSet = new GalerkinElement *[4];
    // The four children have consecutive numbers
    const int firstChildNumber = table->reserve(4);

    for ( int i = 0; i < 4; i++ ) {
        GalerkinElement *child = new GalerkinElement(galerkinState, firstChildNumber + i);
        child->faceIndex = faceIndex;
        child->setParent(this);
        child->setTransformToParent(
            getFace().getNumberOfVertices() == 3 ?
            &triangleToParentTransformMatrix[i] :
            &quadToParentTransformMatrix[i]);
        child->setArea(0.25 * getArea());  // Uniform mapping is always used
        child->setBlockerSize(2.0 * ((double)(Math::sqrt(child->getArea() / M_PI))));
        child->setChildNumber(((GalerkinElementRenderMode)(i)));
        child->reAllocCoefficients();

        GalerkinBasis::push(this, getRadiance(), child, child->getRadiance(), epsilon);

        child->setPotential(getPotential());
        child->setDirectPotential(getDirectPotential());

        if ( galerkinState->galerkinIterationMethod == SOUTH_WELL ) {
            GalerkinBasis::push(this, getUnShotRadiance(), child, child->getUnShotRadiance(), epsilon);
            child->setUnShotPotential(getUnShotPotential());
        }

        child->setFlags(child->getFlags() | ((getFlags() & GalerkinElementFlags::IS_LIGHT_SOURCE_MASK)));

        child->setRd(getRd());
        child->setEd(getEd());

        new4ChildrenSet[i] = child;
    }

    setRegularSubElements(new4ChildrenSet);
}

/**
Determines the regular sub-element at point (u,v) of the given element.
Returns the element itself if there are no regular sub-elements.
The point is transformed to the corresponding point on the sub-element
*/
GalerkinElement *
GalerkinElement::regularSubElementAtPoint(double *u, double *v) {
    if ( isCluster() || !getRegularSubElements() ) {
        return this;
    }

    // Have a look at the drawings above to understand what is done exactly
    GalerkinElement *childElement = NULL;
    double _u = *u;
    double _v = *v;
    switch ( getFace().getNumberOfVertices() ) {
        case 3:
            if ( _u + _v <= 0.5 ) {
                childElement = getRegularSubElements()[0];
                *u = _u * 2.0;
                *v = _v * 2.0;
            } else if ( _u > 0.5 ) {
                childElement = getRegularSubElements()[1];
                *u = (_u - 0.5) * 2.0;
                *v = _v * 2.0;
            } else if ( _v > 0.5 ) {
                childElement = getRegularSubElements()[2];
                *u = _u * 2.0;
                *v = (_v - 0.5) * 2.0;
            } else {
                childElement = getRegularSubElements()[3];
                *u = (0.5 - _u) * 2.0;
                *v = (0.5 - _v) * 2.0;
            }
            break;
        case 4:
            if ( _v <= 0.5 ) {
                if ( _u < 0.5 ) {
                    childElement = getRegularSubElements()[0];
                    *u = _u * 2.0;
                } else {
                    childElement = getRegularSubElements()[1];
                    *u = (_u - 0.5) * 2.0;
                }
                *v = _v * 2.0;
            } else {
                if ( _u < 0.5 ) {
                    childElement = getRegularSubElements()[2];
                    *u = _u * 2.0;
                } else {
                    childElement = getRegularSubElements()[3];
                    *u = (_u - 0.5) * 2.0;
                }
                *v = (_v - 0.5) * 2.0;
            }
            break;
        default:
            Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementRegularSubElementAtPoint", "Can handle only triangular or quadrilateral elements");
    }

    return dynamic_cast<GalerkinElement *>(childElement);
}

/**
Returns the leaf regular sub-element of 'element' at the point (u,v) (uniform
coordinates!). (u,v) is transformed to the coordinates of the corresponding
point on the leaf element. 'element' is a surface element, not a cluster
*/
GalerkinElement *
GalerkinElement::regularLeafAtPoint(double *u, double *v) {
    // Find leaf element of 'element' at (u, v)
    GalerkinElement *leaf = this;
    while ( leaf->getRegularSubElements() ) {
        leaf = leaf->regularSubElementAtPoint(u, v);
    }
    return leaf;
}

/**
Computes the vertices of a surface element (3 or 4 vertices) or
cluster element (8 vertices). The number of vertices is returned
*/
int
GalerkinElement::vertices(Vector3Dd *p) const {
    if ( isCluster() ) {
        AxisAlignedBoundingBox boundingBox = AxisAlignedBoundingBox::empty();
        bounds(&boundingBox);

        boundingBox.corners(p);

        return 8;
    } else {
        const PlanarFace &face = getFace();
        Matrix2x2 topTrans;
        Vector2Dd uv;

        if ( getTransformToParent() != NULL ) {
            topTransform(&topTrans);
        }

        uv = Vector2Dd(0.0, 0.0);
        if ( getTransformToParent() != NULL ) {
            uv = topTrans.transformPoint(uv);
        }
        p[0] = face.uniformPointAt(uv.x, uv.y);

        uv = Vector2Dd(1.0, 0.0);
        if ( getTransformToParent() != NULL ) {
            uv = topTrans.transformPoint(uv);
        }
        p[1] = face.uniformPointAt(uv.x, uv.y);

        if ( face.getNumberOfVertices() == 4 ) {
            uv = Vector2Dd(1.0, 1.0);
            if ( getTransformToParent() != NULL ) {
                uv = topTrans.transformPoint(uv);
            }
            p[2] = face.uniformPointAt(uv.x, uv.y);

            uv = Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != NULL ) {
                uv = topTrans.transformPoint(uv);
            }
            p[3] = face.uniformPointAt(uv.x, uv.y);
        } else {
            uv = Vector2Dd(0.0, 1.0);
            if ( getTransformToParent() != NULL ) {
                uv = topTrans.transformPoint(uv);
            }
            p[2] = face.uniformPointAt(uv.x, uv.y);
            p[3] = Vector3Dd(0.0, 0.0, 0.0);
        }

        return face.getNumberOfVertices();
    }
}

/**
Evaluates the radiance of a surface element at its vertices, in the order of
vertices(), adding the ambient term when the state uses ambient radiance.
Returns the number of vertices: 3 or 4
*/
int
GalerkinElement::vertexRadiances(ColorRgb *radiances) const {
    const int numberOfVertices = getFace().getNumberOfVertices();

    if ( numberOfVertices == 3 ) {
        radiances[0] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 0.0);
        radiances[1] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 0.0);
        radiances[2] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 1.0);
    } else {
        radiances[0] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 0.0);
        radiances[1] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 0.0);
        radiances[2] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 1.0, 1.0);
        radiances[3] = GalerkinBasis::radianceAtPoint(this, getRadiance(), 0.0, 1.0);
    }

    if ( galerkinState->useAmbientRadiance ) {
        const ColorRgb &reflectivity = galerkinState->getFaces()->getRd(faceIndex);
        const ColorRgb &ambientRadiance = galerkinState->ambientRadiance;
        const ColorRgb ambient(reflectivity.getR() * ambientRadiance.getR(),
                               reflectivity.getG() * ambientRadiance.getG(),
                               reflectivity.getB() * ambientRadiance.getB());
        for ( int i = 0; i < numberOfVertices; i++ ) {
            radiances[i] = radiances[i].add(ambient);
        }
    }

    return numberOfVertices;
}

/**
Computes the midpoint of the element
*/
Vector3Dd
GalerkinElement::midPoint() const {
    if ( isCluster() ) {
        return getClusterBounds().centroid();
    } else {
        Vector3Dd p[8];
        int numberOfVertices = vertices(p);

        Vector3Dd c(0.0, 0.0, 0.0);

        for ( int i = 0; i < numberOfVertices; i++ ) {
            c = c.add(p[i]);
        }

        c = c.multiply(1.0 / ((double)(numberOfVertices)));
        return c;
    }
}

/**
Computes a bounding box for the element
*/
AxisAlignedBoundingBox *
GalerkinElement::bounds(AxisAlignedBoundingBox *boundingBox) const {
    if ( isCluster() ) {
        *boundingBox = getClusterBounds();
    } else {
        Vector3Dd p[4];

        const int numberOfVertices = vertices(p);

        for ( int i = 0; i < numberOfVertices; i++ ) {
            *boundingBox = boundingBox->expandedBy(p[i]);
        }
    }

    return boundingBox;
}

/**
Computes a polygon description for shaft culling for the surface
element. Cannot be used for clusters
*/
void
GalerkinElement::initPolygon(ShaftPolygon *polygon) const {
    if ( isCluster() ) {
        Logger::reportMessage("GalerkinElement", Logger::FATAL_ERROR, "galerkinElementPolygon", "Cannot use this function for cluster elements");
    }

    const PlanarFace &face = getFace();
    polygon->setPlane(face.getNormal(), face.getPlaneConstant());
    Vector3Dd p[4];
    const int numberOfVertices = vertices(p);
    polygon->setVertices(p, numberOfVertices);
}

void
GalerkinElement::initializeBasis() {
    const QuadrilateralCubatureRule quadrilateralRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    const TriangleCubatureRule triangleRule(CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT);
    GalerkinBasis::cmptRegFiltCoeff(
        GalerkinBasis::mutableBasisForVertexCount(4),
        quadToParentTransformMatrix,
        &quadrilateralRule);
    GalerkinBasis::cmptRegFiltCoeff(
        GalerkinBasis::mutableBasisForVertexCount(3),
        triangleToParentTransformMatrix,
        &triangleRule);
}
