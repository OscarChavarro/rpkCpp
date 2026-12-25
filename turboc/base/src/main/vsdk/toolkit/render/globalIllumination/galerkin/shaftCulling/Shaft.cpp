#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/GalerkinOccluderTest.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/shaftCulling/Shaft.h"

inline void
Shaft::lowerBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlagRef, BOOLEAN *otherFlagRef) {
    if ( own < other ) {
        *ownFlagRef = TRUE;
    } else {
        const double difference = own - other;
        if ( !(difference > -epsilon && difference < epsilon) ) {
            *otherFlagRef = TRUE;
        }
    }
}

inline void
Shaft::upperBoundContribution(double own, double other, double epsilon, BOOLEAN *ownFlagRef, BOOLEAN *otherFlagRef) {
    if ( own > other ) {
        *ownFlagRef = TRUE;
    } else {
        const double difference = own - other;
        if ( !(difference > -epsilon && difference < epsilon) ) {
            *otherFlagRef = TRUE;
        }
    }
}

/**
Returns one of the six bounds of a box: bounds 0, 1 and 2 are the x, y and z
components of its minimum corner, bounds 3, 4 and 5 those of its maximum corner
*/
inline double
Shaft::boundValue(const AxisAlignedBoundingBox &box, int bound) {
    return bound < NUMBER_OF_AXES ? box.getMin().component(bound) : box.getMax().component(bound - NUMBER_OF_AXES);
}

/**
Evaluates n . c + d for the corner c of the box nearest to the negative side of
the plane: on each axis, the minimum bound where the normal is positive and the
maximum bound elsewhere
*/
inline double
Shaft::nearestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box) {
    const Vector3Dd &min = box.getMin();
    const Vector3Dd &max = box.getMax();
    return plane.getNormal()[0] * (plane.getNormal()[0] > 0.0 ? min.x() : max.x()) +
           plane.getNormal()[1] * (plane.getNormal()[1] > 0.0 ? min.y() : max.y()) +
           plane.getNormal()[2] * (plane.getNormal()[2] > 0.0 ? min.z() : max.z()) +
           plane.getConstantCoefficient();
}

/**
Evaluates n . c + d for the corner c of the box farthest from the negative side
of the plane, the one opposite to the nearest corner
*/
inline double
Shaft::farthestCornerValue(const ShaftPlane &plane, const AxisAlignedBoundingBox &box) {
    const Vector3Dd &min = box.getMin();
    const Vector3Dd &max = box.getMax();
    return plane.getNormal()[0] * (plane.getNormal()[0] > 0.0 ? max.x() : min.x()) +
           plane.getNormal()[1] * (plane.getNormal()[1] > 0.0 ? max.y() : min.y()) +
           plane.getNormal()[2] * (plane.getNormal()[2] > 0.0 ? max.z() : min.z()) +
           plane.getConstantCoefficient();
}

/**
For each of the six bounds of the boxes (indexed as in boundValue), flags in
hasMinMax1 when box1 extends further than box2, and in hasMinMax2 when box2
extends further by more than epsilon. These flags mark the culled edges of the
extent box [HAIN1991]
*/
inline void
Shaft::computeContributionFlags(
    const AxisAlignedBoundingBox &box1,
    const AxisAlignedBoundingBox &box2,
    BOOLEAN *hasMinMax1Ref,
    BOOLEAN *hasMinMax2Ref,
    double epsilon) {
    const Vector3Dd &min1 = box1.getMin();
    const Vector3Dd &min2 = box2.getMin();
    const Vector3Dd &max1 = box1.getMax();
    const Vector3Dd &max2 = box2.getMax();
    for ( int axis = 0; axis < NUMBER_OF_AXES; axis++ ) {
        const int upper = axis + NUMBER_OF_AXES;
        lowerBoundContribution(min1.component(axis), min2.component(axis), epsilon, &hasMinMax1Ref[axis], &hasMinMax2Ref[axis]);
        upperBoundContribution(max1.component(axis), max2.component(axis), epsilon, &hasMinMax1Ref[upper], &hasMinMax2Ref[upper]);
    }
}

Shaft::Shaft(const GalerkinFaceTable *inFacesRef, const GalerkinGeometryTable *inGeometriesRef):
    facesRef(inFacesRef),
    geometriesRef(inGeometriesRef),
    referenceItem1Ref(),
    referenceItem2Ref(),
    extentBoundingBox(AxisAlignedBoundingBox::empty()),
    planeSet(),
    numberOfPlanesInSet(),
    facesToOmit(),
    numberOfFacesToOmit(),
    nodesToAvoidOpening(),
    numberOfNodesToAvoidOpen(),
    center1(),
    center2(),
    cut()
{
}

BOOLEAN
Shaft::isCut() const {
    return cut;
}

/**
Marks a face as to be omitted during shaft culling (the source or receiver of
the interaction): cullFace will not add it to the culled faces, even if
it overlaps or is inside the shaft
*/
void
Shaft::setShaftOmit(const int face) {
    facesToOmit[numberOfFacesToOmit++] = face;
}

/**
Marks a node as one not to be opened during shaft culling
*/
void
Shaft::setShaftDontOpen(const int node) {
    nodesToAvoidOpening[numberOfNodesToAvoidOpen++] = node;
}

/**
Constructs a shaft for two given bounding boxes
*/
void
Shaft::constructFromBoundingBoxes(AxisAlignedBoundingBox *boundingBox1Ref, AxisAlignedBoundingBox *boundingBox2Ref, double epsilon) {
    numberOfFacesToOmit = 0;
    numberOfNodesToAvoidOpen = 0;
    cut = FALSE;

    // 1. Obtain the bounding boxes for the reference items [HAIN1991]
    referenceItem1Ref = boundingBox1Ref;
    referenceItem2Ref = boundingBox2Ref;

    // Midpoints of the reference boxes define a line that is guaranteed
    // to lay within the shaft
    center1 = boundingBox1Ref->centroid();
    center2 = boundingBox2Ref->centroid();

    // 2. Compute the extent bounding box containing both reference items [HAIN1991]
    BOOLEAN hasMinMax1[MIN_MAX_DIMENSIONS]; // Representation of culled edges for the extent bounding box
    BOOLEAN hasMinMax2[MIN_MAX_DIMENSIONS];

    int i;
    for ( i = 0; i < MIN_MAX_DIMENSIONS; i++ ) {
        hasMinMax1[i] = FALSE;
        hasMinMax2[i] = FALSE;
    }

    extentBoundingBox = referenceItem1Ref->enclosing(*referenceItem2Ref);
    computeContributionFlags(*referenceItem1Ref, *referenceItem2Ref, hasMinMax1, hasMinMax2, epsilon);

    // 3. Create the plane set between the two reference items' boxes [HAIN1991]
    int localPlaneIndex = 0;
    for ( i = 0; i < MIN_MAX_DIMENSIONS; i++ ) {
        if ( !hasMinMax1[i] ) {
            continue;
        }

        for ( int j = 0; j < MIN_MAX_DIMENSIONS; j++ ) {
            // 3.1. Compute plane normal for marked borders
            int a = (i % NUMBER_OF_AXES); // Directions
            int b = (j % NUMBER_OF_AXES);

            if ( !hasMinMax2[j] || a == b ) {
                // Same direction
                continue;
            }

            double u1 = boundValue(*referenceItem1Ref, i);
            double v1 = boundValue(*referenceItem1Ref, j);
            double u2 = boundValue(*referenceItem2Ref, i);
            double v2 = boundValue(*referenceItem2Ref, j);

            double du = 0.0;
            double dv = 0.0;

            if ( (i < NUMBER_OF_AXES) == (j < NUMBER_OF_AXES) ) {
                // Both bounds on the minimum corner, or both on the maximum one
                du = v2 - v1;
                dv = u1 - u2;
            } else {
                // Normal must point outwards shaft
                du = v1 - v2;
                dv = u2 - u1;
            }

            // 3.2. Build the new identified plane
            ShaftPlane &localPlane = planeSet[localPlaneIndex];
            localPlane.getNormal()[a] = du;
            localPlane.getNormal()[b] = dv;
            localPlane.getNormal()[3 - a - b] = 0.0;
            localPlane.setConstantCoefficient(-(du * u1 + dv * v1));

            localPlaneIndex++;
        }
    }
    numberOfPlanesInSet = localPlaneIndex;
}

/**
Tests a polygon with respect to the plane defined by the given normal and plane
constant. Returns INSIDE if the polygon is totally on the negative side of
the plane, OUTSIDE if the polygon on all on the positive side, OVERLAP
if the polygon is cut by the plane and COPLANAR if the polygon lay on the
plane within tolerance distance d*epsilon
*/
ShaftPlanePosition
Shaft::testPolygonWithRespectToPlane(const ShaftPolygon *polygonRef, const Vector3Dd *normalRef, const double d, double epsilon) {
    BOOLEAN out = FALSE; // out = there are positions on the positive side of the plane
    BOOLEAN in = FALSE; // in  = there are positions on the negative side of the plane

    for ( int i = 0; i < polygonRef->getNumberOfVertices(); i++ ) {
        double e = normalRef->dotProduct(polygonRef->getVertex(i)) + d;
        double tolerance = Math::abs(d) * epsilon + (epsilon) * polygonRef->getVertex(i).manhattanLength();
        out |= (e > tolerance);
        in |= (e < -tolerance);
        if ( out && in ) {
            return OVERLAP;
        }
    }

    if ( out ) {
        return OUTSIDE;
    } else {
        return in ? INSIDE : COPLANAR;
    }
}

/**
Verifies whether the polygon is on the given side of the plane. Returns true if
so, and false if not
*/
BOOLEAN
Shaft::verifyPolygonWithRespectToPlane(
    const ShaftPolygon *polygonRef,
    const Vector3Dd *normalRef,
    const double d,
    const ShaftPlanePosition side,
    double epsilon)
{
    BOOLEAN out = FALSE;
    BOOLEAN in = FALSE;

    for ( int i = 0; i < polygonRef->getNumberOfVertices(); i++ ) {
        double e = normalRef->dotProduct(polygonRef->getVertex(i)) + d;
        double tolerance = Math::abs(d) * epsilon + (epsilon) * polygonRef->getVertex(i).manhattanLength();
        out |= e > tolerance;
        if ( out && (side == INSIDE) ) {
            return FALSE;
        }
        in |= e < -tolerance;
        if ( in && (side == OUTSIDE) ) {
            return FALSE;
        }
    }

    if ( in ) {
        if ( side == INSIDE ) {
            return TRUE;
        }
    } else {
        if ( out ) {
            if ( side == OUTSIDE ) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

/**
Tests the position of a point with respect to a plane. Returns OUTSIDE if the point is
on the positive side of the plane, INSIDE if on the negative side, and COPLANAR
if the point is on the plane within tolerance distance d*epsilon
*/
ShaftPlanePosition
Shaft::testPointWithRespectToPlane(const Vector3Dd *pRef, const Vector3Dd *normalRef, double d, double epsilon) {
    double tolerance = Math::abs(d * epsilon) + (epsilon) * pRef->manhattanLength();
    double e = normalRef->dotProduct(*pRef) + d;
    if ( e < -tolerance ) {
        return INSIDE;
    }
    if ( e > +tolerance ) {
        return OUTSIDE;
    }
    return COPLANAR;
}

/**
Compare to shaft planes. Returns 0 if they are the same and -1 or +1
if not (can be used for sorting the planes). It is assumed that the plane normals
are normalized!
*/
int
Shaft::compareShaftPlanes(const ShaftPlane *plane1Ref, const ShaftPlane *plane2Ref, double epsilon) {
    // Compare components of plane normal (normalized vector, so components
    // are in the range [-1,1]
    if ( plane1Ref->getNormal()[0] < plane2Ref->getNormal()[0] - epsilon ) {
        return -1;
    } else if ( plane1Ref->getNormal()[0] > plane2Ref->getNormal()[0] + epsilon ) {
        return +1;
    }

    if ( plane1Ref->getNormal()[1] < plane2Ref->getNormal()[1] - epsilon ) {
        return -1;
    } else if ( plane1Ref->getNormal()[1] > plane2Ref->getNormal()[1] + epsilon ) {
        return +1;
    }

    if ( plane1Ref->getNormal()[2] < plane2Ref->getNormal()[2] - epsilon ) {
        return -1;
    } else if ( plane1Ref->getNormal()[2] > plane2Ref->getNormal()[2] + epsilon ) {
        return +1;
    }

    // Compare plane constants
    double tolerance = Math::abs(Math::max(plane1Ref->getConstantCoefficient(), plane2Ref->getConstantCoefficient()) * epsilon);
    if ( plane1Ref->getConstantCoefficient() < plane2Ref->getConstantCoefficient() - tolerance ) {
        return -1;
    } else if ( plane1Ref->getConstantCoefficient() > plane2Ref->getConstantCoefficient() + tolerance ) {
        return +1;
    }
    return 0;
}

/**
Plane is a pointer to the shaft plane defined in shaft. This routine will return
true if the plane differs from all previous defined planes
*/
int
Shaft::uniqueShaftPlane(const ShaftPlane *parameterPlaneRef, double epsilon) const {
    for ( int i = 0; &planeSet[i] != parameterPlaneRef; i++ ) {
        if ( compareShaftPlanes(&planeSet[i], parameterPlaneRef, epsilon) == 0 ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
Fills in normal and plane constant
*/
void
Shaft::fillInPlane(ShaftPlane *planeRef, double nx, double ny, double nz, double d) {
    planeRef->getNormal()[0] = nx;
    planeRef->getNormal()[1] = ny;
    planeRef->getNormal()[2] = nz;
    planeRef->setConstantCoefficient(d);
}

/**
Construct the planes determining the shaft that use edges of p1 and vertices of p2
*/
void
Shaft::constructPolygonToPolygonPlanes(const ShaftPolygon *polygon1Ref, const ShaftPolygon *polygon2Ref, double epsilon) {
    Vector3Dd normal;
    int localPlaneIndex = numberOfPlanesInSet;
    int maxPlanesPerEdge;

    // Test p2 wrt plane of p1
    normal = polygon1Ref->getNormal(); // Convert to double precision
    switch ( testPolygonWithRespectToPlane(polygon2Ref, &normal, polygon1Ref->getPlaneConstant(), epsilon) ) {
        case INSIDE:
            // Polygon p2 is on the negative side of the plane of p1. The plane of p1 is
            // a shaft plane and there will be at most one shaft plane per edge of p1
            fillInPlane(
                &planeSet[localPlaneIndex], polygon1Ref->getNormal().x(), polygon1Ref->getNormal().y(), polygon1Ref->getNormal().z(), polygon1Ref->getPlaneConstant());
            if ( uniqueShaftPlane(&planeSet[localPlaneIndex], epsilon) ) {
                localPlaneIndex++;
            }
            maxPlanesPerEdge = 1;
            break;
        case OUTSIDE:
            // Like above, except that p2 is on the positive side of the plane of p1, so
            // we have to invert normal and plane constant
            fillInPlane(
                &planeSet[localPlaneIndex], -polygon1Ref->getNormal().x(), -polygon1Ref->getNormal().y(), -polygon1Ref->getNormal().z(), -polygon1Ref->getPlaneConstant());
            if ( uniqueShaftPlane(&planeSet[localPlaneIndex], epsilon) ) {
                localPlaneIndex++;
            }
            maxPlanesPerEdge = 1;
            break;
        case OVERLAP:
            // The plane of p1 cuts p2. It is not a shaft plane and there may be up to two
            // shaft planes for each edge of p1
            maxPlanesPerEdge = 2;
            break;
        default:
            // COPLANAR
            // Degenerate case that should never happen. If it does, it will result
            // in a shaft with no planes and just a thin bounding box containing the coplanar
            // faces
            return;
    }

    for ( int i = 0; i < polygon1Ref->getNumberOfVertices(); i++ ) {
        // For each edge of p1
        /// BORROW: `getVertex`; valid in this function; never deleted here.
        const Vector3Dd *currentRef = &polygon1Ref->getVertex(i);
        /// BORROW: `getVertex`; valid in this function; never deleted here.
        const Vector3Dd *nextRef = &polygon1Ref->getVertex((i + 1) % polygon1Ref->getNumberOfVertices());
        int planesFoundForEdge = 0;

        for ( int j = 0; j < polygon2Ref->getNumberOfVertices() && planesFoundForEdge < maxPlanesPerEdge; j++ ) {
            // For each vertex of p2
            /// BORROW: `getVertex`; valid in this function; never deleted here.
            const Vector3Dd *otherRef = &polygon2Ref->getVertex(j);

            // Compute normal and plane constant of the plane formed by cur, next and other
            normal = (*otherRef).subtract(*nextRef).crossProduct((*currentRef).subtract(*nextRef));
            double localNorm = normal.length();
            if ( localNorm < epsilon ) {
                continue;
            }
            // Co-linear vertices, try next vertex on p2
            normal = normal.multiplyByInverse(localNorm, epsilon);
            double d = -normal.dotProduct(*currentRef);

            // Test position of p1 with respect to the constructed plane. Skip the vertices
            // that were used to construct the plane
            ShaftPlanePosition side = testPointWithRespectToPlane(&polygon1Ref->getVertex((i + 2) % polygon1Ref->getNumberOfVertices()), &normal, d, epsilon);
            for ( int k = (i + 3) % polygon1Ref->getNumberOfVertices(); k != i; k = (k + 1) % polygon1Ref->getNumberOfVertices() ) {
                ShaftPlanePosition nSide = testPointWithRespectToPlane(&polygon1Ref->getVertex(k), &normal, d, epsilon);
                if ( side == COPLANAR ) {
                    side = nSide;
                } else if ( nSide != COPLANAR && side != nSide ) {
                    // side==INSIDE and nSide==OUTSIDE or vice versa
                    side = OVERLAP;
                }
                // Or side==OVERLAP already. May happen due to round
            } // Off error e.g.
            if ( side != INSIDE && side != OUTSIDE ) {
                continue;
            } // Not a valid candidate shaft plane

            // Verify whether p2 is on the same side of the constructed plane. If so,
            // the plane is a candidate shaft plane and will be added to the list if
            // it is unique
            if ( verifyPolygonWithRespectToPlane(polygon2Ref, &normal, d, side, epsilon) ) {
                if ( side == INSIDE ) {
                    // p1 and p2 are on the negative side as it should be
                    fillInPlane(&planeSet[localPlaneIndex], normal.x(), normal.y(), normal.z(), d);
                } else {
                    fillInPlane(&planeSet[localPlaneIndex], -normal.x(), -normal.y(), -normal.z(), -d);
                }
                if ( uniqueShaftPlane(&planeSet[localPlaneIndex], epsilon) ) {
                    localPlaneIndex++;
                }
                planesFoundForEdge++;
            }
        }
    }

    numberOfPlanesInSet = localPlaneIndex;
}

/**
Constructs a shaft enclosing the two given polygons
*/
void
Shaft::constructFromPolygonToPolygon(const ShaftPolygon *polygon1Ref, const ShaftPolygon *polygon2Ref, double epsilon) {
    // No "reference" bounding boxes to test with
    referenceItem1Ref = NULL;
    referenceItem2Ref = NULL;

    // Shaft extent: bounding box containing the bounding boxes of the patches
    extentBoundingBox = polygon1Ref->getBounds();
    extentBoundingBox = extentBoundingBox.enclosing(polygon2Ref->getBounds());

    // Nothing (yet) to omit
    facesToOmit[0] = NONE;
    facesToOmit[1] = NONE;
    nodesToAvoidOpening[0] = NONE;
    nodesToAvoidOpening[1] = NONE;
    numberOfFacesToOmit = 0;
    numberOfNodesToAvoidOpen = 0;
    cut = FALSE;

    // Center positions of polygons define a line that is guaranteed to lay inside the shaft
    center1 = polygon1Ref->getVertex(0);
    int i;
    for ( i = 1; i < polygon1Ref->getNumberOfVertices(); i++ ) {
        center1 = center1.add(polygon1Ref->getVertex(i));
    }
    center1 = center1.multiplyByInverse(((double)(polygon1Ref->getNumberOfVertices())), epsilon);

    center2 = polygon2Ref->getVertex(0);
    for ( i = 1; i < polygon2Ref->getNumberOfVertices(); i++ ) {
        center2 = center2.add(polygon2Ref->getVertex(i));
    }
    center2 = center2.multiplyByInverse(((double)(polygon2Ref->getNumberOfVertices())), epsilon);

    // Determine the shaft planes
    numberOfPlanesInSet = 0;
    constructPolygonToPolygonPlanes(polygon1Ref, polygon2Ref, epsilon);
    constructPolygonToPolygonPlanes(polygon2Ref, polygon1Ref, epsilon);
}

/**
Tests a bounding volume against the shaft: returns INSIDE if the bounding volume
is inside the shaft, OVERLAP if it overlaps, OUTSIDE if it is outside the shaft
*/
ShaftPlanePosition
Shaft::boundingBoxTest(const AxisAlignedBoundingBox *parameterBoundingBoxRef, double epsilon) const {
    // Test against extent box
    if ( parameterBoundingBoxRef->isDisjointFrom(extentBoundingBox) ) {
        return OUTSIDE;
    }

    // Test against plane set: if nearest corner of the bounding box is on or
    // outside any shaft plane, the object is outside the shaft
    int i;
    for ( i = 0; i < numberOfPlanesInSet; i++ ) {
        /// BORROW: a member; valid in this function; never deleted here.
        const ShaftPlane *localPlaneRef = &planeSet[i];

        if ( nearestCornerValue(*localPlaneRef, *parameterBoundingBoxRef) > -Math::abs(localPlaneRef->getConstantCoefficient() * epsilon) ) {
            return OUTSIDE;
        }
    }

    // Test against reference volumeListsOfItems
    if ((referenceItem1Ref && !parameterBoundingBoxRef->isDisjointFrom(*referenceItem1Ref)) ||
        (referenceItem2Ref && !parameterBoundingBoxRef->isDisjointFrom(*referenceItem2Ref)) ) {
        return OVERLAP;
    }

    // If the bounding box survives all previous tests, it must overlap or be inside the
    // shaft. If the farthest corner of the bounding box is outside any shaft-plane, it
    // overlaps the shaft, otherwise it is inside the shaft
    for ( i = 0; i < numberOfPlanesInSet; i++ ) {
        /// BORROW: a member; valid in this function; never deleted here.
        const ShaftPlane *localPlaneRef = &planeSet[i];
        if ( farthestCornerValue(*localPlaneRef, *parameterBoundingBoxRef) > Math::abs(localPlaneRef->getConstantCoefficient() * epsilon) ) {
            return OVERLAP;
        }
    }

    return INSIDE;
}

/**
Tests the patch against the shaft: returns INSIDE, OVERLAP or OUTSIDE according
to whether the patch is fully inside the shaft, overlapping it, or fully outside.
If it is detected that the patch fully occludes the shaft, shaft->cut is
set to true, indicating that there is full occlusion due to one patch and
that as such no further shaft culling is necessary
*/
ShaftPlanePosition
Shaft::shaftFaceTest(const int faceIndex, double epsilon) {
    int inAll[MAXIMUM_FACE_VERTICES];
    double tMin[MAXIMUM_FACE_VERTICES];
    double tMax[MAXIMUM_FACE_VERTICES];
    double pTol[MAXIMUM_FACE_VERTICES];
    Ray ray;
    double dist;

    const PlanarFace &face = facesRef->getFace(faceIndex);

    // Start by assuming that all vertices are on the negative side ("inside") all shaft planes
    int someOut = FALSE;
    int j;
    for ( j = 0; j < face.getNumberOfVertices(); j++ ) {
        inAll[j] = TRUE;
        tMin[j] = 0.0;  // Defines the segment of the edge that lays within the shaft
        tMax[j] = 1.0;
        pTol[j] = (epsilon) * face.getPosition(j).manhattanLength(); // Vertex tolerance
    }

    for ( int i = 0; i < numberOfPlanesInSet; i++ ) {
        // Test patch against i-th plane of the shaft
        const ShaftPlane &localPlane = planeSet[i];
        Vector3Dd planeNormal;
        double e[MAXIMUM_FACE_VERTICES];
        int side[MAXIMUM_FACE_VERTICES];
        int in = FALSE;
        int out = FALSE;

        planeNormal = Vector3Dd(localPlane.getNormal()[0], localPlane.getNormal()[1], localPlane.getNormal()[2]);

        for ( int j = 0; j < face.getNumberOfVertices(); j++ ) {
            e[j] = planeNormal.dotProduct(face.getPosition(j)) + localPlane.getConstantCoefficient();
            double tolerance = Math::abs(localPlane.getConstantCoefficient()) * epsilon + pTol[j];
            side[j] = COPLANAR;
            if ( e[j] > tolerance ) {
                side[j] = OUTSIDE;
                out = TRUE;
            } else if ( e[j] < -tolerance ) {
                side[j] = INSIDE;
                in = TRUE;
            }
            if ( side[j] != INSIDE ) {
                inAll[j] = FALSE;
            }
        }

        if ( !in ) {
            // Face contains no vertices on the inside of the plane
            return OUTSIDE;
        }

        if ( out ) {
            // Face contains at least one vertex inside and one
            someOut = TRUE; // Outside the plane. A point is inside the shaft
			 // if it is inside *all* planes, but it is outside
			 // as soon it is outside *one* plane

            for ( int j = 0; j < face.getNumberOfVertices(); j++ ) {
                // Reduce segment of edge that can lay within the shaft
                int k = (j + 1) % face.getNumberOfVertices();
                if ( side[j] != side[k] ) {
                    if ( side[k] == OUTSIDE ) {
                        // Decrease tMax[j]
                        if ( side[j] == INSIDE ) {
                            // Find intersection
                            if ( tMax[j] > tMin[j] ) {
                                double t = e[j] / (e[j] - e[k]);
                                if ( t < tMax[j] ) {
                                    tMax[j] = t;
                                }
                            }
                        } else { // side[j] == COPLANAR
                            // Whole edge lays outside
                            tMax[j] = -epsilon;
                        }
                    } else if ( side[j] == OUTSIDE ) {
                        // increase tMin[j]
                        if ( side[k] == INSIDE ) {
                            // Find intersection
                            if ( tMin[j] < tMax[j] ) {
                                double t = e[j] / (e[j] - e[k]);
                                if ( t > tMin[j] ) {
                                    tMin[j] = t;
                                }
                            }
                        } else { // side[k] == COPLANAR
                            // Whole edge lays outside
                            tMin[j] = 1. + epsilon;
                        }
                    }
                } else if ( side[j] == OUTSIDE ) {
                    // Whole edge lays outside
                    tMax[j] = -epsilon;
                }
            }
        }
    }

    // The remaining tests only work if the shaft planes alone determine the shaft
    if ( referenceItem1Ref || referenceItem2Ref ) {
        return OVERLAP;
    }

    if ( !someOut ) {
        // No patch vertices are outside the shaft
        return INSIDE;
    }

    for ( j = 0; j < face.getNumberOfVertices(); j++ ) {
        if ( inAll[j] ) {
            // At least one patch vertex is really inside the shaft and
            return OVERLAP;
        }
    }
    // At least one vertex is really outside => overlap

    // All vertices are outside or on the shaft. Check whether there are edges
    // intersecting the shaft
    for ( j = 0; j < face.getNumberOfVertices(); j++ ) {
        if ( tMin[j] + epsilon < tMax[j] - epsilon ) {
            return OVERLAP;
        }
    }

    // All vertices and edges of the patch are outside the shaft. Either the
    // patch is totally outside the shaft, either, the patch cuts the shaft.
    // If the line segment connecting the midpoints of the polygons defining
    // the shaft intersects the patch, the patch cuts the shaft. If not,
    // the patch lays fully outside
    ray.setOrigin(center1);
    ray.setDirection(center2.subtract(center1));
    dist = 1.0 - epsilon;
    const GalerkinRayExclusions noExclusions;
    if ( GalerkinOccluderTest::faceHit(*facesRef, faceIndex, &ray, TRUE, TRUE, epsilon, &dist, noExclusions) ) {
        cut = TRUE;
        return OVERLAP;
    }

    return OUTSIDE;
}

/**
Returns true if the face is not to be enclosed in the shaft
*/
BOOLEAN
Shaft::faceIsOnOmitSet(const int face) const {
    for ( int i = 0; i < numberOfFacesToOmit && i < MAX_SKIP_ELEMENTS; i++ ) {
        if ( facesToOmit[i] == face ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
Returns true if the node is not to be opened during shaft culling
*/
BOOLEAN
Shaft::closedNode(const int node) const {
    for ( int i = 0; i < numberOfNodesToAvoidOpen && i < MAX_SKIP_ELEMENTS; i++ ) {
        if ( nodesToAvoidOpening[i] == node ) {
            return TRUE;
        }
    }
    return FALSE;
}

/**
Checks whether the face is inside, outside or overlapping the shaft. An inside
or overlapping face is appended to culledFaces
*/
void
Shaft::cullFace(const int face, ArrayList<int> *culledFacesRef, double epsilon) {
    if ( faceIsOnOmitSet(face) ) {
        return;
    }

    ShaftPlanePosition boundingBoxSide = boundingBoxTest(&facesRef->getBounds(face), epsilon);
    // Face bounding box is inside the shaft, or overlaps with it. If it
    // overlaps, do a more expensive, but definitive, test to see whether
    // the face itself is inside, outside or overlapping the shaft
    if ( boundingBoxSide != OUTSIDE &&
         ( boundingBoxSide == INSIDE
         || shaftFaceTest(face, epsilon) != OUTSIDE ) ) {
        culledFacesRef->add(face);
    }
}

/**
Appends the culled faces, when there are some, as a face set
*/
void
Shaft::addFaceSet(const ArrayList<int> &culledFaces, GalerkinCandidateList *candidateListRef, double epsilon) const {
    if ( culledFaces.size() > 0 ) {
        candidateListRef->addFaceSet(culledFaces, GalerkinOccluderTest::faceSetBounds(*facesRef, culledFaces, epsilon));
    }
}

/**
Breaks the node into its components and does shaft culling on the components:
the children of an aggregate, the faces of a primitive
*/
void
Shaft::shaftCullOpenNode(const int node, GalerkinCandidateList *candidateListRef, ShaftCullStrategy strategy, double epsilon) {
    if ( geometriesRef->isAggregate(node) ) {
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node) && !cut; i++ ) {
            cullNode(geometriesRef->getItem(node, i), candidateListRef, strategy, epsilon);
        }
    } else {
        ArrayList<int> culledFaces;
        for ( int i = 0; i < geometriesRef->getNumberOfItems(node) && !cut; i++ ) {
            cullFace(geometriesRef->getItem(node, i), &culledFaces, epsilon);
        }
        addFaceSet(culledFaces, candidateListRef, epsilon);
    }
}

/**
Tests the node with respect to the shaft: if the node is inside or overlaps
the shaft, it is kept or broken open depending on the current shaft culling
strategy
*/
void
Shaft::cullNode(
    const int node,
    GalerkinCandidateList *candidateListRef,
    const ShaftCullStrategy strategy,
    double epsilon)
{
    // Unbounded nodes always overlap the shaft
    switch ( geometriesRef->isBounded(node) ? boundingBoxTest(&geometriesRef->getBounds(node), epsilon) : OVERLAP ) {
        case INSIDE:
            if ( strategy == ALWAYS_OPEN && !closedNode(node) ) {
                shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
            } else {
                candidateListRef->addNode(node);
            }
            break;
        case OVERLAP:
            if ( closedNode(node) ) {
                candidateListRef->addNode(node);
            } else {
                shaftCullOpenNode(node, candidateListRef, strategy, epsilon);
            }
            break;
        default:
            break;
    }
}

/**
Tests a face set of an earlier culling with respect to the shaft, as cullNode
a primitive node that is never closed: kept whole, or broken open into the
faces inside or overlapping the shaft
*/
void
Shaft::cullFaceSet(
    const GalerkinCandidateList &world,
    const int entry,
    GalerkinCandidateList *candidateListRef,
    const ShaftCullStrategy strategy,
    double epsilon)
{
    const ShaftPlanePosition side = boundingBoxTest(&world.getBounds(entry), epsilon);
    if ( side == INSIDE && strategy != ALWAYS_OPEN ) {
        candidateListRef->addEntryOf(world, entry);
    } else if ( side == INSIDE || side == OVERLAP ) {
        ArrayList<int> culledFaces;
        for ( int i = 0; i < world.getNumberOfFaces(entry) && !cut; i++ ) {
            cullFace(world.getFace(entry, i), &culledFaces, epsilon);
        }
        addFaceSet(culledFaces, candidateListRef, epsilon);
    }
}

/**
Adds all entries from world that overlap or lay inside the shaft to
candidateList
*/
void
Shaft::doCulling(
    const GalerkinCandidateList *worldRef,
    GalerkinCandidateList *candidateListRef,
    const ShaftCullStrategy strategy,
    double epsilon)
{
    for ( int i = 0; worldRef != NULL && i < worldRef->size() && !cut; i++ ) {
        if ( worldRef->isFaceSet(i) ) {
            cullFaceSet(*worldRef, i, candidateListRef, strategy, epsilon);
        } else {
            cullNode(worldRef->getNode(i), candidateListRef, strategy, epsilon);
        }
    }
}
