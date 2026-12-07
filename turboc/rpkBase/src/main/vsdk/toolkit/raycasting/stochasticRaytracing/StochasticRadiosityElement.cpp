#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"

#ifdef RAYTRACING_ENABLED
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchVisitor.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/McradP.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Hierarchy.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

/**
Orientation and position of regular sub-elements is fully determined by the
transformations stored in StochasticRadiosityBasisState. A uniform mapping of
parameter domain to the elements is supposed (i.o.w. use uniformPoint() to map
(u,v) coordinates on the toplevel element to a 3D point on the patch). The
sub-elements have equal area. No explicit Jacobian stuff needed to compute
integrals etc.. etc.

Do not change the conventions below without knowing VERY well what
you are doing.
*/
int StochasticRadiosityElement::coefficientPoolsInitialized = false;

bool
StochasticRadiosityElement::coefficientPoolsAreInitialized() {
    return coefficientPoolsInitialized;
}

void
StochasticRadiosityElement::markCoefficientPoolsInitialized() {
    coefficientPoolsInitialized = true;
}

void
StochasticRadiosityElement::vertexAttachElement(RpkVertex *v, StochasticRadiosityElement *elem) {
    elem->setClassName(ELEMENT_STOCHASTIC_RADIOSITY);
    if ( v->radianceData == NULL ) {
        v->radianceData = new ArrayList<Element *>();
    }
    v->radianceData->add(elem);
}

/**
Basically sets rad to NULL
*/
void
Coefficientsmcrad::initCoefficients(StochasticRadiosityElement *elem) {
    if ( !StochasticRadiosityElement::coefficientPoolsAreInitialized() ) {
        StochasticRadiosityElement::markCoefficientPoolsInitialized();
    }

    elem->setRadiance(NULL);
    elem->setUnShotRadiance(NULL);
    elem->setReceivedRadiance(NULL);
    elem->basis = &StochasticRadiosityBasisState::activeState().dummyBasis;
}

StochasticRadiosityElement::StochasticRadiosityElement():
    patch(),
    geometry(),
    rayIndex(),
    quality(),
    samplingProbability(),
    ng(),
    basis(),
    importance(),
    unShotImportance(),
    receivedImportance(),
    sourceImportance(),
    importanceRayIndex(),
    vertices(),
    childNumber(),
    numberOfVertices()
{
    setClassName(ELEMENT_STOCHASTIC_RADIOSITY);
}

StochasticRadiosityElement *
StochasticRadiosityElement::createElement() {
    static long id = 1;
    StochasticRadiosityElement *elem = new StochasticRadiosityElement();

    elem->patch = NULL;
    elem->geometry = NULL;
    elem->setId(((int)(id)));
    id++;
    elem->setArea(0.0);
    Coefficientsmcrad::initCoefficients(elem); // Allocation of the coefficients is left until just before the first iteration
    // in Mcrad::monteCarloRadiosityReInit()

    ColorRgbMutable black = elem->getEd();
    black.clear();
    elem->setEd(black);
    elem->setRd(black);

    elem->rayIndex = 0;
    elem->quality = 0;
    elem->ng = 0.0;

    elem->importance = 0.0;
    elem->unShotImportance = 0.0;
    elem->sourceImportance = 0.0;
    elem->importanceRayIndex = 0;

    elem->midPoint = Vector3Dd(0.0, 0.0, 0.0);
    elem->vertices[0] = elem->vertices[1] = elem->vertices[2] = elem->vertices[3] = NULL;
    elem->setParent(NULL);
    elem->setRegularSubElements(NULL);
    elem->setIrregularSubElements(NULL);
    elem->setTransformToParent(NULL);
    elem->childNumber = -1;
    elem->numberOfVertices = 0;
    elem->setFlags(0x00);

    ElementHierarchyState::activeState().nr_elements++;

    return elem;
}

StochasticRadiosityElement *
StochasticRadiosityElement::stchsRadElemCreateFromPtch(Patch *patch) {
    StochasticRadiosityElement *elem = createElement();
    elem->patch = patch;
    elem->setFlags(0x00);
    elem->setArea(patch->area);
    elem->midPoint = patch->midPoint;
    elem->numberOfVertices = patch->numberOfVertices;
    for ( int i = 0; i < elem->numberOfVertices; i++ ) {
        elem->vertices[i] = patch->vertex[i];
        vertexAttachElement(elem->vertices[i], elem);
    }

    Coefficientsmcrad::allocCoefficients(elem); // May need reallocation before the start of the computations
    Coefficientsmcrad::stchsRadClearCoeff(elem->getRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getUnShotRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);

    elem->setEd(PatchVisitor::averageEmittance(patch, ScatteringComponent::DIFFUSE));
    ColorRgbMutable emittance = elem->getEd();
    emittance.scaleInverse(((double)(M_PI)), emittance);
    elem->setEd(emittance);
    elem->setRd(PatchVisitor::averageNormalAlbedo(patch, ScatteringComponent::REFLECTION_DIFFUSE));

    return elem;
}

StochasticRadiosityElement::~StochasticRadiosityElement() {
}

StochasticRadiosityElement *
StochasticRadiosityElement::mntCarloRadCreateClust(RpkGeometry *geometry) {
    StochasticRadiosityElement *elem = createElement();

    elem->geometry = geometry;
    elem->setFlags(IS_CLUSTER_MASK);

    elem->setRd(ColorRgbMutable(1.0, 1.0, 1.0));
    elem->setEd(ColorRgbMutable(0.0, 0.0, 0.0));

    // elem->area will be computed from the sub-elements in the cluster later
    elem->midPoint = geometry->boundingBox.centroid();

    Coefficientsmcrad::allocCoefficients(elem); // Always constant approx. so no need to delay allocating the coefficients
    Coefficientsmcrad::stchsRadClearCoeff(elem->getRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getUnShotRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);
    elem->importance = 0.0;
    elem->unShotImportance = 0.0;
    elem->receivedImportance = 0.0;

    ElementHierarchyState::activeState().nr_clusters++;

    return elem;
}

void
StochasticRadiosityElement::mntCarloRadCreateSurfElemChld(Patch *patch, StochasticRadiosityElement *parent) {
    StochasticRadiosityElement *elem = McradP::topLvlStochRadElem(patch); // Created before
    elem->setParent(parent);

    elem->setClassName(ELEMENT_STOCHASTIC_RADIOSITY);
    if ( parent->getIrregularSubElements() == NULL ) {
        parent->setIrregularSubElements(new ArrayList<Element *>());
    }
    parent->getIrregularSubElements()->add(elem);
}

void
StochasticRadiosityElement::mntCarloRadCreateClustChld(RpkGeometry *geom, StochasticRadiosityElement *parent) {
    StochasticRadiosityElement *subCluster = mntCarloRadCreateClustHierRec(geom);
    subCluster->setParent(parent);
    subCluster->setClassName(ELEMENT_STOCHASTIC_RADIOSITY);
    if ( parent->getIrregularSubElements() == NULL ) {
        parent->setIrregularSubElements(new ArrayList<Element *>());
    }
    parent->getIrregularSubElements()->add(subCluster);
}

/**
Initialises parent cluster radiance/importance/area for child voxelData
*/
void
StochasticRadiosityElement::mntCarloRadInitClustPull(StochasticRadiosityElement *parent, const StochasticRadiosityElement *child) {
    parent->setArea(parent->getArea() + (child->getArea()));
    StochasticRadiosityElement::stchsRadElemPullRadn(parent, child, parent->getRadiance(), child->getRadiance());
    StochasticRadiosityElement::stchsRadElemPullRadn(parent, child, parent->getUnShotRadiance(), child->getUnShotRadiance());
    StochasticRadiosityElement::stchsRadElemPullRadn(parent, child, parent->getReceivedRadiance(), child->getReceivedRadiance());
    StochasticRadiosityElement::stchsRadElemPullImp(parent, child, &parent->importance, &child->importance);
    StochasticRadiosityElement::stchsRadElemPullImp(parent, child, &parent->unShotImportance, &child->unShotImportance);
    StochasticRadiosityElement::stchsRadElemPullImp(parent, child, &parent->receivedImportance, &child->receivedImportance);

    // Needs division by parent->area once it is known after mntCarloRadInitClustPull for
    // all children elements
    ColorRgbMutable emittance = parent->getEd();
    emittance.addScaled(emittance, child->getArea(), child->getEd());
    parent->setEd(emittance);
}

void
StochasticRadiosityElement::mntCarloRadCreateClustChildren(StochasticRadiosityElement *parent) {
    RpkGeometry *geometry = parent->geometry;

    if ( geometry->isCompound() ) {
        ArrayList<RpkGeometry *> *geometryList = RpkGeometry::primitiveListCopy(geometry);
        for ( int i = 0; geometryList != NULL && i < geometryList->size(); i++ ) {
            mntCarloRadCreateClustChld(geometryList->get(i), parent);
        }
        delete geometryList;
    } else {
        const ArrayList<Patch *> *patchList = RpkGeometry::patchListReference(geometry);
        for ( int i = 0; patchList != NULL && i < patchList->size(); i++ ) {
            mntCarloRadCreateSurfElemChld(patchList->get(i), parent);
        }
    }

    for ( int i = 0; parent->getIrregularSubElements() != NULL && i < parent->getIrregularSubElements()->size(); i++ ) {
        mntCarloRadInitClustPull(parent, ((StochasticRadiosityElement *)(parent->getIrregularSubElements()->get(i))));
    }
    ColorRgbMutable emittance = parent->getEd();
    emittance.scaleInverse(parent->getArea(), emittance);
    parent->setEd(emittance);
}

StochasticRadiosityElement *
StochasticRadiosityElement::mntCarloRadCreateClustHierRec(RpkGeometry *world) {
    StochasticRadiosityElement *topCluster = mntCarloRadCreateClust(world);
    world->radianceData = topCluster;
    mntCarloRadCreateClustChildren(topCluster);
    return topCluster;
}

StochasticRadiosityElement *
StochasticRadiosityElement::stchsRadElemCreateFromGeom(RpkGeometry *world) {
    if ( !world ) {
        return NULL;
    } else {
        return mntCarloRadCreateClustHierRec(world);
    }
}

/**
Determine the (u, v) coordinate range of the element w.r.t. the patch to
which it belongs when using regular quadtree subdivision in
order to efficiently generate samples with Niederreiter31::getNextPointInRange(),
which creates a sample on a quadrilateral
subdomain, called a "dyadic box" in QMC literature. All samples in
such a dyadic box have the same most significant bits. This routine
basically computes what these most significant bits are. The computation
is based on the regular quadtree subdivision of a quadrilateral, as
shown above. If a triangular element is to be sampled, the quadrilateral
sample needs to be "folded" into the triangle: Niederreiter31::foldSample()
does this. The cpp port uses Niederreiter63 here: this port has the 31-bit
sequence only (no 64-bit integer in Turbo C++)
*/
void
StochasticRadiosityElement::stochasticRadiosityElementRange(
        StochasticRadiosityElement *elem,
        int *numberOfBits,
        Niederreiter31::Index *mostSignificantBits1,
        Niederreiter31::Index *rMostSignificantBits2)
{
    const Niederreiter31 niederreiter;
    int nb;
    Niederreiter31::Index b1;
    Niederreiter31::Index b2;

    nb = 0;
    b1 = 0;
    b2 = 0;
    while ( elem->childNumber >= 0 ) {
        nb++;
        b1 = (b1 << 1) | ((unsigned long)(elem->childNumber & 1));
        b2 = (b2 >> 1) | (((unsigned long)(elem->childNumber & 2)) << (niederreiter.getNumberOfBits() - 2));
        elem = ((StochasticRadiosityElement *)(elem->getParent()));
    }

    *numberOfBits = nb;
    *mostSignificantBits1 = b1;
    *rMostSignificantBits2 = b2;
}

/**
Determines the regular sub-element at point (u,v) of the given parent
element. Returns the parent element itself if there are no regular sub-elements.
The point is transformed to the corresponding point on the sub-element
*/
StochasticRadiosityElement *
StochasticRadiosityElement::stchsRadElemRegSubElemAPnt(
    const StochasticRadiosityElement *parent,
    double *u,
    double *v)
{
    StochasticRadiosityElement *child = NULL;
    const double _u = *u;
    const double _v = *v;

    if ( parent->isCluster() || !parent->getRegularSubElements() ) {
        return NULL;
    }

    // Have a look at the drawings above to understand what is done exactly
    switch ( parent->numberOfVertices ) {
        case 3:
            if ( _u + _v <= 0.5 ) {
                child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[0]));
                *u = _u * 2.0;
                *v = _v * 2.0;
            } else if ( _u > 0.5 ) {
                    child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[1]));
                    *u = (_u - 0.5) * 2.0;
                    *v = _v * 2.0;
                } else if ( _v > 0.5 ) {
                        child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[2]));
                        *u = _u * 2.0;
                        *v = (_v - 0.5) * 2.0;
                    } else {
                        child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[3]));
                        *u = (0.5 - _u) * 2.0;
                        *v = (0.5 - _v) * 2.0;
                    }
            break;
        case 4:
            if ( _v <= 0.5 ) {
                if ( _u < 0.5 ) {
                    child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[0]));
                    *u = _u * 2.0;
                } else {
                    child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[1]));
                    *u = (_u - 0.5) * 2.0;
                }
                *v = _v * 2.0;
            } else {
                if ( _u < 0.5 ) {
                    child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[2]));
                    *u = _u * 2.0;
                } else {
                    child = ((StochasticRadiosityElement *)(parent->getRegularSubElements()[3]));
                    *u = (_u - 0.5) * 2.0;
                }
                *v = (_v - 0.5) * 2.0;
            }
            break;
        default:
            Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "glrknElemRegSubElemAPnt", "Can handle only triangular or quadrilateral elements");
    }

    return child;
}

/**
Returns the leaf regular sub-element of 'top' at the point (u,v) (uniform
coordinates!). (u,v) is transformed to the coordinates of the corresponding
point on the leaf element. 'top' is a surface element, not a cluster
*/
StochasticRadiosityElement *
StochasticRadiosityElement::stchsRadElemRegLeafElemAPnt(StochasticRadiosityElement *top, double *u, double *v) {
    StochasticRadiosityElement *leaf;

    // Find leaf element of 'top' at (u,v)
    leaf = top;
    while ( leaf->getRegularSubElements() ) {
        leaf = StochasticRadiosityElement::stchsRadElemRegSubElemAPnt(leaf, u, v);
    }

    return leaf;
}

Vector3Dd *
StochasticRadiosityElement::mntCarloRadInstCoord(const Vector3Dd *coord) {
    Vector3Dd *v = new Vector3Dd(*coord);
    ElementHierarchyState::activeState().coords->add(v);
    return v;
}

Vector3Dd *
StochasticRadiosityElement::mntCarloRadInstNorm(const Vector3Dd *norm) {
    Vector3Dd *v = new Vector3Dd(*norm);
    ElementHierarchyState::activeState().normals->add(v);
    return v;
}

Vector3Dd *
StochasticRadiosityElement::mntCarloRadInstTexCoord(const Vector3Dd *texCoord) {
    Vector3Dd *t = new Vector3Dd(*texCoord);
    ElementHierarchyState::activeState().texCoords->add(t);
    return t;
}

RpkVertex *
StochasticRadiosityElement::mntCarloRadInstVtx(Vector3Dd *coord, Vector3Dd *norm, Vector3Dd *texCoord) {
    ArrayList<Patch *> *newPatchList = new ArrayList<Patch *>();
    RpkVertex *v = new RpkVertex(coord, norm, texCoord, newPatchList);
    ElementHierarchyState::activeState().vertices->add(v);
    return v;
}

RpkVertex *
StochasticRadiosityElement::mntCarloRadNewMidVtx(StochasticRadiosityElement *elem, const RpkVertex *v1, const RpkVertex *v2) {
    Vector3Dd coord;
    Vector3Dd norm;
    Vector3Dd texCoord;
    Vector3Dd *p;
    Vector3Dd *n;
    Vector3Dd *t;

    coord = (*(v1->point)).add(*(v2->point)).multiply(0.5);
    p = mntCarloRadInstCoord(&coord);

    if ( v1->normal && v2->normal ) {
        norm = (*(v1->normal)).add(*(v2->normal)).multiply(0.5);
        n = mntCarloRadInstNorm(&norm);
    } else {
        n = &elem->patch->normal;
    }

    if ( v1->textureCoordinates && v2->textureCoordinates ) {
        texCoord = (*(v1->textureCoordinates)).add(*(v2->textureCoordinates)).multiply(0.5);
        t = mntCarloRadInstTexCoord(&texCoord);
    } else {
        t = NULL;
    }

    return mntCarloRadInstVtx(p, n, t);
}

/**
Finds the surface element adjacent to 'elem' across the edge with index
'edgeNumber'. That edge is defined by:
  elem->vertices[edgeNumber]
  elem->vertices[(edgeNumber + 1) % elem->numberOfVertices]
The method searches the stochastic radiosity elements attached to the second
vertex and returns the first element (different from 'elem') that contains the
same edge with opposite orientation. Returns NULL when no neighbour is
found.
*/
StochasticRadiosityElement *
StochasticRadiosityElement::mntCarloRadElemNghbr(const StochasticRadiosityElement *elem, int edgeNumber) {
    const RpkVertex *from = elem->vertices[edgeNumber];
    const RpkVertex *to = elem->vertices[(edgeNumber + 1) % elem->numberOfVertices];

    for ( int i = 0; to->radianceData != NULL && i < to->radianceData->size(); i++ ) {
        Element *element = to->radianceData->get(i);
        if ( element->getClassName() != ELEMENT_STOCHASTIC_RADIOSITY ) {
            continue;
        }
        StochasticRadiosityElement *e = ((StochasticRadiosityElement *)(element));
        if ( e != elem &&
             ((e->numberOfVertices == 3 &&
               ((e->vertices[0] == to && e->vertices[1] == from) ||
                (e->vertices[1] == to && e->vertices[2] == from) ||
                (e->vertices[2] == to && e->vertices[0] == from)))
              || (e->numberOfVertices == 4 &&
                  ((e->vertices[0] == to && e->vertices[1] == from) ||
                   (e->vertices[1] == to && e->vertices[2] == from) ||
                   (e->vertices[2] == to && e->vertices[3] == from) ||
                   (e->vertices[3] == to && e->vertices[0] == from)))) ) {
            return e;
        }
    }

    return NULL;
}

RpkVertex *
StochasticRadiosityElement::stchsRadElemEdgeMidVtx(const StochasticRadiosityElement *elem, int edgeNumber) {
    RpkVertex *v = NULL;
    const RpkVertex *to = elem->vertices[(edgeNumber + 1) % elem->numberOfVertices];
    const StochasticRadiosityElement *neighbour = mntCarloRadElemNghbr(elem, edgeNumber);

    if ( neighbour && neighbour->getRegularSubElements() ) {
        // Elem has a neighbour at the edge from 'from' to 'to'. This neighbouring
        // element has been subdivided before, so the edge midpoint vertex already
        // exists: it is the midpoint of the neighbour's edge leading from 'to' to
        // 'from'. This midpoint is a vertex of a regular sub-element of 'neighbour'.
        // Which regular sub-element and which vertex is determined from the diagrams
        // above
        int index;

        if ( to == neighbour->vertices[0] ) {
            index = 0;
        } else if ( to == neighbour->vertices[1] ) {
            index = 1;
        } else if ( to == neighbour->vertices[2] ) {
            index = 2;
        } else if ( to == neighbour->vertices[3] ) {
            index = 3;
        } else {
            index = -1;
        }

        switch ( neighbour->numberOfVertices ) {
            case 3:
                switch ( index ) {
                    case 0:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[0]))->vertices[1];
                        break;
                    case 1:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[1]))->vertices[2];
                        break;

                    case 2:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[2]))->vertices[0];
                        break;
                    default:
                        Logger::reportMessage("StochasticRadiosityElement", Logger::ERROR, "EdgeMidpointVertex", LoggerFormat::format("Invalid vertex index %d", index));
                }
                break;
            case 4:
                switch ( index ) {
                    case 0:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[0]))->vertices[1];
                        break;
                    case 1:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[1]))->vertices[2];
                        break;
                    case 2:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[3]))->vertices[3];
                        break;
                    case 3:
                        v = ((StochasticRadiosityElement *)(neighbour->getRegularSubElements()[2]))->vertices[0];
                        break;
                    default:
                        Logger::reportMessage("StochasticRadiosityElement", Logger::ERROR, "EdgeMidpointVertex", LoggerFormat::format("Invalid vertex index %d", index));
                }
                break;
            default:
                Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "EdgeMidpointVertex", "only triangular and quadrilateral elements are supported");
        }
    }

    return v;
}

RpkVertex *
StochasticRadiosityElement::mntCarloRadNewEdgeMidVtx(StochasticRadiosityElement *elem, int edgeNumber) {
    RpkVertex *v = StochasticRadiosityElement::stchsRadElemEdgeMidVtx(elem, edgeNumber);
    if ( v == NULL ) {
        // First time we split the edge, create the midpoint vertex
        const RpkVertex *from = elem->vertices[edgeNumber];
        const RpkVertex *to = elem->vertices[(edgeNumber + 1) % elem->numberOfVertices];
        v = mntCarloRadNewMidVtx(elem, from, to);
    }
    return v;
}

Vector3Dd
StochasticRadiosityElement::galerkinElementMidpoint(StochasticRadiosityElement *elem, double epsilon) {
    elem->midPoint = Vector3Dd(0.0, 0.0, 0.0);
    for ( int i = 0; i < elem->numberOfVertices; i++ ) {
        elem->midPoint = elem->midPoint.add(*elem->vertices[i]->point);
    }
    elem->midPoint = elem->midPoint.multiplyByInverse(((double)(elem->numberOfVertices)), epsilon);

    return elem->midPoint;
}

/**
Only for surface elements
*/
bool
StochasticRadiosityElement::stchsRadElemITex(const StochasticRadiosityElement *elem) {
    if ( elem->isCluster() ) {
        Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "stchsRadElemITex", "this routine should not be called for cluster elements");
        return false;
    }
    const RpkMaterial *mat = elem->patch->material;
    return mat->getBsdf() != NULL && mat->getBsdf()->splitBsdfIsTextured();
}

/**
Uses elem->Rd for surface elements
*/
double
StochasticRadiosityElement::stchsRadElemSclrRefl(const StochasticRadiosityElement *elem, double epsilon) {
    double rd;

    if ( elem->isCluster() ) {
        return 1.0;
    }

    rd = elem->getRd().maximumComponent();
    if ( rd < epsilon ) {
        // Avoid divisions by zero
        rd = epsilon;
    }
    return rd;
}

/**
Computes average reflectance and emittance of a surface sub-element
*/
void
StochasticRadiosityElement::mntCarloRadElemCompAvgReflAEmit(StochasticRadiosityElement *elem, double epsilon) {
    Patch *patch = elem->patch;
    int numberOfSamples;
    bool isTextured;
    int nbits;
    Niederreiter31::Index msb1;
    Niederreiter31::Index rMostSignificantBit2;
    Niederreiter31::Index n;
    ColorRgbMutable albedo;
    ColorRgbMutable emittance;
    RpkRayHit hit;
    hit.init(patch, &patch->midPoint, &patch->normal, patch->material);

    isTextured = StochasticRadiosityElement::stchsRadElemITex(elem);
    numberOfSamples = isTextured ? 100 : 1;
    albedo.clear();
    emittance.clear();
    StochasticRadiosityElement::stochasticRadiosityElementRange(elem, &nbits, &msb1, &rMostSignificantBit2);

    const Niederreiter31 niederreiter;
    n = 1;
    for ( int i = 0; i < numberOfSamples; i++, n++ ) {
        ColorRgbMutable sample;
        Niederreiter31::Point xi;
        if ( !niederreiter.getNextPointInRange(&n, +1, nbits, msb1, rMostSignificantBit2, xi) ) {
            Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "mntCarloRadElemCompAvgReflAEmit",
                "Overflow in Niederreiter sequence: a 31-bit sequence is not enough");
            return;
        }
        hit.setUv(niederreiter.toUnitInterval(xi[0]), niederreiter.toUnitInterval(xi[1]));
        Vector3Dd position = hit.getPoint();
        patch->uniformPoint(hit.getUv().x, hit.getUv().y, &position);
        hit.setPoint(&position);
        if ( patch->material->getBsdf() ) {
            sample.clear();
            if ( patch->material->getBsdf() != NULL ) {
                bool shadingPointOk = false;
                SurfaceShadingPoint shadingPoint = hit.shadingPoint(&shadingPointOk, epsilon);
                if ( shadingPointOk ) {
                    sample = patch->material->getBsdf()->splitBsdfScatteredPower(shadingPoint, ScatteringComponent::REFLECTION_DIFFUSE);
                }
            }
            albedo.add(albedo, sample);
        }
        if ( patch->material->getEdf() ) {
            bool shadingPointOk = false;
            SurfaceShadingPoint shadingPoint = hit.shadingPoint(&shadingPointOk, epsilon);
            if ( shadingPointOk ) {
                sample = patch->material->getEdf()->phongEmittance(&shadingPoint, ScatteringComponent::DIFFUSE);
            } else {
                sample.clear();
            }

            emittance.add(emittance, sample);
        }
    }
    ColorRgbMutable averageAlbedo = elem->getRd();
    averageAlbedo.scaleInverse(((double)(numberOfSamples)), albedo);
    elem->setRd(averageAlbedo);
    ColorRgbMutable averageEmittance = elem->getEd();
    averageEmittance.scaleInverse(((double)(numberOfSamples)), emittance);
    elem->setEd(averageEmittance);
}

/**
Initial push operation for surface sub-elements
*/
void
StochasticRadiosityElement::mntCarloRadInitSurfPush(const StochasticRadiosityElement *parent, StochasticRadiosityElement *child, double epsilon) {
    child->sourceRad = parent->sourceRad;
    StochasticRadiosityElement::stchsRadElemPushRadn(parent, child, parent->getRadiance(), child->getRadiance());
    StochasticRadiosityElement::stchsRadElemPushRadn(parent, child, parent->getUnShotRadiance(), child->getUnShotRadiance());
    StochasticRadiosityElement::stchsRadElemPushImp(&parent->importance, &child->importance);
    StochasticRadiosityElement::stchsRadElemPushImp(&parent->sourceImportance, &child->sourceImportance);
    StochasticRadiosityElement::stchsRadElemPushImp(&parent->unShotImportance, &child->unShotImportance);
    child->rayIndex = parent->rayIndex;
    child->quality = parent->quality;
    child->samplingProbability = parent->samplingProbability * child->getArea() / parent->getArea();

    child->setRd(parent->getRd());
    child->setEd(parent->getEd());
    mntCarloRadElemCompAvgReflAEmit(child, epsilon);
}

/**
Creates a sub-element of the element "*parent", stores it as the
sub-element number "childNumber". Tha value of "v3" is unused in the
process of triangle subdivision.
*/
StochasticRadiosityElement *
StochasticRadiosityElement::mntCarloRadCreateSurfSubElem(
        StochasticRadiosityElement *parent,
        int childNumber,
        RpkVertex *v0,
        RpkVertex *v1,
        RpkVertex *v2,
        RpkVertex *v3,
        double epsilon)
{
    StochasticRadiosityBasisState &basisState = StochasticRadiosityBasisState::activeState();
    StochasticRadiosityElement *elem = createElement();
    parent->getRegularSubElements()[childNumber] = elem;

    elem->patch = parent->patch;
    elem->numberOfVertices = parent->numberOfVertices;
    elem->vertices[0] = v0;
    elem->vertices[1] = v1;
    elem->vertices[2] = v2;
    elem->vertices[3] = v3;
    for ( int i = 0; i < elem->numberOfVertices; i++ ) {
        vertexAttachElement(elem->vertices[i], elem);
    }

    elem->setArea(0.25 * parent->getArea()); // Regular elements, regular subdivision
    elem->midPoint = galerkinElementMidpoint(elem, epsilon);

    elem->setParent(parent);
    elem->childNumber = ((char)(childNumber));
    elem->setTransformToParent(elem->numberOfVertices == 3
                              ? &basisState.triangleUpTransform[childNumber]
                              : &basisState.quadUpTransform[childNumber]);

    Coefficientsmcrad::allocCoefficients(elem);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getUnShotRadiance(), elem->basis);
    Coefficientsmcrad::stchsRadClearCoeff(elem->getReceivedRadiance(), elem->basis);
    elem->importance = elem->unShotImportance = elem->receivedImportance = 0.0;
    mntCarloRadInitSurfPush(parent, elem, epsilon);

    return elem;
}

/**
Create sub-elements: regular subdivision, see drawings above
*/
StochasticRadiosityElement **
StochasticRadiosityElement::mntCarloRadRegSbdvdTri(StochasticRadiosityElement *element, double epsilon) {

    RpkVertex *v0 = element->vertices[0];
    RpkVertex *v1 = element->vertices[1];
    RpkVertex *v2 = element->vertices[2];
    RpkVertex *m0 = mntCarloRadNewEdgeMidVtx(element, 0);
    RpkVertex *m1 = mntCarloRadNewEdgeMidVtx(element, 1);
    RpkVertex *m2 = mntCarloRadNewEdgeMidVtx(element, 2);

    mntCarloRadCreateSurfSubElem(element, 0, v0, m0, m2, NULL, epsilon);
    mntCarloRadCreateSurfSubElem(element, 1, m0, v1, m1, NULL, epsilon);
    mntCarloRadCreateSurfSubElem(element, 2, m2, m1, v2, NULL, epsilon);
    mntCarloRadCreateSurfSubElem(element, 3, m1, m2, m0, NULL, epsilon);

    return ((StochasticRadiosityElement **)(element->getRegularSubElements()));
}

StochasticRadiosityElement **
StochasticRadiosityElement::mntCarloRadRegSbdvdQuad(StochasticRadiosityElement *element, double epsilon) {

    RpkVertex *v0 = element->vertices[0];
    RpkVertex *v1 = element->vertices[1];
    RpkVertex *v2 = element->vertices[2];
    RpkVertex *v3 = element->vertices[3];
    RpkVertex *m0 = mntCarloRadNewEdgeMidVtx(element, 0);
    RpkVertex *m1 = mntCarloRadNewEdgeMidVtx(element, 1);
    RpkVertex *m2 = mntCarloRadNewEdgeMidVtx(element, 2);
    RpkVertex *m3 = mntCarloRadNewEdgeMidVtx(element, 3);
    RpkVertex *mm = mntCarloRadNewMidVtx(element, m0, m2);

    mntCarloRadCreateSurfSubElem(element, 0, v0, m0, mm, m3, epsilon);
    mntCarloRadCreateSurfSubElem(element, 1, m0, v1, m1, mm, epsilon);
    mntCarloRadCreateSurfSubElem(element, 2, m3, mm, m2, v3, epsilon);
    mntCarloRadCreateSurfSubElem(element, 3, mm, m1, v2, m2, epsilon);

    return ((StochasticRadiosityElement **)(element->getRegularSubElements()));
}

/**
Subdivides given triangle or quadrangle into four sub-elements if not yet
done so before. Returns the list of created sub-elements
*/
StochasticRadiosityElement **
StochasticRadiosityElement::stchsRadElemRegSbdvdElem(
    StochasticRadiosityElement *element,
    double epsilon)
{
    if ( element->getRegularSubElements() ) {
        return ((StochasticRadiosityElement **)(element->getRegularSubElements()));
    }

    if ( element->isCluster() ) {
        Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "galerkinElementRegularSubDivide", "Cannot regularly subdivide cluster elements");
        return NULL;
    }

    if ( element->patch->jacobian ) {
        static bool flag = false;
        if ( !flag ) {
            Logger::reportMessage("StochasticRadiosityElement", Logger::WARNING, "galerkinElementRegularSubDivide", "irregular quadrilateral patches are not correctly handled (but you probably won't notice it)");
        }
        flag = true;
    }

    // Create the sub-elements
    element->setRegularSubElements(((Element **)(new StochasticRadiosityElement *[4])));
    switch ( element->numberOfVertices ) {
        case 3:
            mntCarloRadRegSbdvdTri(element, epsilon);
            break;
        case 4:
            mntCarloRadRegSbdvdQuad(element, epsilon);
            break;
        default:
            Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "galerkinElementRegularSubDivide", "invalid element: not 3 or 4 vertices");
    }
    return ((StochasticRadiosityElement **)(element->getRegularSubElements()));
}

void
StochasticRadiosityElement::mntCarloRadDestroyElem(StochasticRadiosityElement *elem) {
    if ( elem->isCluster() ) {
        ElementHierarchyState::activeState().nr_clusters--;
    }
    ElementHierarchyState::activeState().nr_elements--;

    if ( elem->getIrregularSubElements() ) {
        for ( int j = 0; elem->getIrregularSubElements() != NULL && j < elem->getIrregularSubElements()->size(); j++ ) {
            delete elem->getIrregularSubElements()->get(j);
        }
        delete elem->getIrregularSubElements();
        elem->setIrregularSubElements(NULL);
    }

    if ( elem->getRegularSubElements() ) {
        delete[] elem->getRegularSubElements();
    }
    for ( int i = 0; i < elem->numberOfVertices; i++ ) {
        for ( int j = 0; elem->vertices[i]->radianceData != NULL && j < elem->vertices[i]->radianceData->size(); j++ ) {
            delete elem->vertices[i]->radianceData->get(j);
        }
        delete elem->vertices[i]->radianceData;
        elem->vertices[i]->radianceData = NULL;
    }
    Coefficientsmcrad::disposeCoefficients(elem);
    delete elem;
}

void
StochasticRadiosityElement::mntCarloRadDestroySurfElem(StochasticRadiosityElement *elem) {
    if ( !elem ) {
        return;
    }
    if ( elem->getRegularSubElements() != NULL ) {
        for ( int i = 0; i < 4; i++ ) {
            mntCarloRadDestroySurfElem(((StochasticRadiosityElement *)(elem->getRegularSubElements()[i])));
        }
    }
    mntCarloRadDestroyElem(elem);
}

void
StochasticRadiosityElement::stchsRadElemDestroy(StochasticRadiosityElement *elem) {
    mntCarloRadDestroySurfElem(elem);
}

void
StochasticRadiosityElement::stchsRadElemDestroyClustHier(StochasticRadiosityElement *top) {
    if ( top == NULL || !top->isCluster() ) {
        return;
    }
    for ( int i = 0; top->getIrregularSubElements() != NULL && i < top->getIrregularSubElements()->size(); i++ ) {
        StochasticRadiosityElement *element = ((StochasticRadiosityElement *)(top->getIrregularSubElements()->get(i)));
        if ( element->isCluster() ) {
            StochasticRadiosityElement::stchsRadElemDestroyClustHier(element);
        }
    }
    mntCarloRadDestroyElem(top);
}

inline bool
StochasticRadiosityElement::regularChild(const StochasticRadiosityElement *child) {
    return (child->childNumber >= 0 && child->childNumber <= 3);
}

void
StochasticRadiosityElement::stchsRadElemPushRadn(
    const StochasticRadiosityElement *parent,
    StochasticRadiosityElement *child,
    const ColorRgbMutable *parentRadiance,
    ColorRgbMutable *childRadiance)
{
    if ( parent->isCluster() || child->basis->size == 1 ) {
        childRadiance[0].add(childRadiance[0], parentRadiance[0]);
    } else if ( regularChild(child) && child->basis == parent->basis ) {
        Basismcrad::filterColorDown(parentRadiance, &(*child->basis->regularFilter)[child->childNumber], childRadiance,
                        child->basis->size);
    } else {
        Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "stchsRadElemPushRadn", "Not implemented for higher order approximations on irregular child elements or for different parent and child basis");
    }
}

void
StochasticRadiosityElement::stchsRadElemPushImp(const double *parentImportance, double *childImportance) {
    *childImportance += *parentImportance;
}

void
StochasticRadiosityElement::stchsRadElemPullRadn(
    const StochasticRadiosityElement *parent,
    const StochasticRadiosityElement *child,
    ColorRgbMutable *parentRad,
    const ColorRgbMutable *childRad)
{
    double areaFactor = child->getArea() / parent->getArea();
    if ( parent->isCluster() || child->basis->size == 1 ) {
        parentRad[0].addScaled(parentRad[0], areaFactor, childRad[0]);
    } else if ( regularChild(child) && child->basis == parent->basis ) {
        Basismcrad::filterColorUp(childRad, &(*child->basis->regularFilter)[child->childNumber],
                      parentRad, child->basis->size, areaFactor);
    } else {
        Logger::reportMessage("StochasticRadiosityElement", Logger::FATAL_ERROR, "stchsRadElemPullRadn", "Not implemented for higher order approximations on irregular child elements or for different parent and child basis");
    }
}

void
StochasticRadiosityElement::stchsRadElemPullImp(const StochasticRadiosityElement *parent, const StochasticRadiosityElement *child, double *parent_imp, const double *child_imp) {
    *parent_imp += child->getArea() / parent->getArea() * (*child_imp);
}

#endif
