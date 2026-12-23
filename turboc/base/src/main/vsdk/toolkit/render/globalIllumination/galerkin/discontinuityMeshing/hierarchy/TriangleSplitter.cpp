#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/hierarchy/TriangleSplitter.h"

const double TriangleSplitter::MINIMUM_SHAPE = 1.0e-3;

double
TriangleSplitter::signedDistance(const Vector2Dd &point, const Vector2Dd &origin, const Vector2Dd &direction) {
    const Vector2Dd p = point.subtract(origin);
    return direction.x * p.y - direction.y * p.x;
}

double
TriangleSplitter::triangleArea(const Vector2Dd &a, const Vector2Dd &b, const Vector2Dd &c) {
    const Vector2Dd ab = b.subtract(a);
    const Vector2Dd ac = c.subtract(a);
    return 0.5 * (ab.x * ac.y - ab.y * ac.x);
}

BOOLEAN
TriangleSplitter::acceptable(const Vector2Dd &a, const Vector2Dd &b, const Vector2Dd &c, double minimumArea) {
    const double area = triangleArea(a, b, c);
    double longest = b.subtract(a).lengthSquared();
    longest = Math::max(longest, c.subtract(b).lengthSquared());
    longest = Math::max(longest, a.subtract(c).lengthSquared());
    return area >= minimumArea && area >= MINIMUM_SHAPE * longest;
}

/**
Children of the cut along the line, or 0 when the line does not cut the
element in acceptable children. The direction is a unit vector
*/
int
TriangleSplitter::cutAlongLine(
    const TriangleElement *element,
    const Vector2Dd &origin,
    const Vector2Dd &direction,
    double minimumArea,
    double tolerance,
    Vector2Dd children[][3])
{
    Vector2Dd v[3];
    double s[3];
    int i;
    for ( i = 0; i < 3; i++ ) {
        v[i] = element->getPlaneVertex(i);
        s[i] = signedDistance(v[i], origin, direction);
        if ( Math::abs(s[i]) <= tolerance ) {
            s[i] = 0.0;
        }
    }
    // Make the vertex order counter clockwise
    if ( triangleArea(v[0], v[1], v[2]) < 0.0 ) {
        const Vector2Dd t = v[1];
        v[1] = v[2];
        v[2] = t;
        const double d = s[1];
        s[1] = s[2];
        s[2] = d;
    }
    int count = 0;
    for ( int k = 0; k < 3; k++ ) {
        const int k1 = (k + 1) % 3;
        const int k2 = (k + 2) % 3;
        if ( s[k] == 0.0 && s[k1] * s[k2] < 0.0 ) {
            // Through vertex k: two triangles
            const Vector2Dd x = v[k1].add(v[k2].subtract(v[k1]).multiply(s[k1] / (s[k1] - s[k2])));
            children[0][0] = v[k]; children[0][1] = v[k1]; children[0][2] = x;
            children[1][0] = v[k]; children[1][1] = x; children[1][2] = v[k2];
            count = 2;
            break;
        }
        if ( s[k] != 0.0 && s[k] * s[k1] < 0.0 && s[k] * s[k2] < 0.0 ) {
            // Vertex k alone on its side: a triangle and a quadrilateral
            const Vector2Dd x1 = v[k].add(v[k1].subtract(v[k]).multiply(s[k] / (s[k] - s[k1])));
            const Vector2Dd x2 = v[k].add(v[k2].subtract(v[k]).multiply(s[k] / (s[k] - s[k2])));
            children[0][0] = v[k]; children[0][1] = x1; children[0][2] = x2;
            if ( v[k2].subtract(x1).lengthSquared() <= x2.subtract(v[k1]).lengthSquared() ) {
                children[1][0] = x1; children[1][1] = v[k1]; children[1][2] = v[k2];
                children[2][0] = x1; children[2][1] = v[k2]; children[2][2] = x2;
            } else {
                children[1][0] = x1; children[1][1] = v[k1]; children[1][2] = x2;
                children[2][0] = v[k1]; children[2][1] = v[k2]; children[2][2] = x2;
            }
            count = 3;
            break;
        }
    }
    for ( i = 0; i < count; i++ ) {
        if ( !acceptable(children[i][0], children[i][1], children[i][2], minimumArea) ) {
            return 0;
        }
    }
    return count;
}

/**
How unevenly the line of the segment splits the area: |1/2 - the fraction of
the area on its left|; 1 when it does not cut the element
*/
double
TriangleSplitter::balanceOf(const TriangleElement *element, const DiscontinuitySegment &segment, double tolerance) {
    const Vector2Dd origin = segment.getStart();
    const Vector2Dd direction = segment.getEnd().subtract(origin).multiply(
        1.0 / segment.getEnd().subtract(origin).length());
    Vector2Dd children[MAXIMUM_CHILDREN][3];
    const int count = cutAlongLine(element, origin, direction, 0.0, tolerance, children);
    if ( count == 0 ) {
        return 1.0;
    }
    double left = 0.0;
    for ( int i = 0; i < count; i++ ) {
        const Vector2Dd centroid = children[i][0].add(children[i][1]).add(children[i][2]).multiply(1.0 / 3.0);
        if ( signedDistance(centroid, origin, direction) > 0.0 ) {
            left += triangleArea(children[i][0], children[i][1], children[i][2]);
        }
    }
    return Math::abs(0.5 - left / element->getArea());
}

int
TriangleSplitter::bisect(const TriangleElement *element, Vector2Dd children[][3]) {
    int longest = 0;
    double longestLength = -1.0;
    for ( int i = 0; i < 3; i++ ) {
        const double length =
            element->getPlaneVertex((i + 1) % 3).subtract(element->getPlaneVertex(i)).lengthSquared();
        if ( length > longestLength ) {
            longestLength = length;
            longest = i;
        }
    }
    const Vector2Dd &a = element->getPlaneVertex(longest);
    const Vector2Dd &b = element->getPlaneVertex((longest + 1) % 3);
    const Vector2Dd &c = element->getPlaneVertex((longest + 2) % 3);
    const Vector2Dd middle = a.add(b).multiply(0.5);
    children[0][0] = a; children[0][1] = middle; children[0][2] = c;
    children[1][0] = middle; children[1][1] = b; children[1][2] = c;
    return 2;
}

void
TriangleSplitter::split(TriangleElement *element, int *nextElementId, double minimumArea, double tolerance) {
    if ( !element->isLeaf() ) {
        return;
    }
    Vector2Dd corners[MAXIMUM_CHILDREN][3];
    int count = 0;

    // The segment: contact lines first, then ascending level, then the most even cut, then the index
    int best = -1;
    int bestClass = 0;
    int bestLevel = 0;
    double bestBalance = 0.0;
    int i;
    for ( i = 0; i < element->getNumberOfSegments(); i++ ) {
        const DiscontinuitySegment &segment = element->getSegment(i);
        const int segmentClass = segment.getType() == DiscontinuitySegment::D0 ? 0 : 1;
        const double balance = balanceOf(element, segment, tolerance);
        if ( balance >= 1.0 ) {
            continue;
        }
        if ( best < 0
          || segmentClass < bestClass
          || (segmentClass == bestClass && segment.getLevel() < bestLevel)
          || (segmentClass == bestClass && segment.getLevel() == bestLevel && balance < bestBalance) ) {
            best = i;
            bestClass = segmentClass;
            bestLevel = segment.getLevel();
            bestBalance = balance;
        }
    }
    if ( best >= 0 ) {
        const DiscontinuitySegment &segment = element->getSegment(best);
        const Vector2Dd origin = segment.getStart();
        const Vector2Dd direction = segment.getEnd().subtract(origin).multiply(
            1.0 / segment.getEnd().subtract(origin).length());
        count = cutAlongLine(element, origin, direction, minimumArea, tolerance, corners);
    }
    if ( count == 0 ) {
        count = bisect(element, corners);
    }

    ArrayList<DiscontinuitySegment> parentSegments;
    for ( i = 0; i < element->getNumberOfSegments(); i++ ) {
        parentSegments.add(element->getSegment(i));
    }
    TriangleElement *children[MAXIMUM_CHILDREN];
    for ( i = 0; i < count; i++ ) {
        children[i] = new TriangleElement(
            (*nextElementId)++, element->getMesh(), element, corners[i][0], corners[i][1], corners[i][2]);
        children[i]->setRadiance(element->getRadiance());
        children[i]->setSegments(parentSegments, tolerance);
    }
    element->setChildren(children, count);
}
