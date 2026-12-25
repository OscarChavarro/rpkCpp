// Copyright (c) 2000-2004
// Utrecht University (The Netherlands),
// ETH Zurich (Switzerland),
// INRIA Sophia-Antipolis (France),
// Max-Planck-Institute Saarbruecken (Germany),
// and Tel-Aviv University (Israel).  All rights reserved.
//
// This file is based on the 2D kernel of CGAL (www.cgal.org)
//
// SPDX-License-Identifier: LGPL-3.0-or-later
//
// Author(s) of the original code: Herve Bronnimann, Andreas Fabri,
// Geert-Jan Giezeman, Sylvain Pion, Stefan Schirra, Sven Schoenherr

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Double.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

// Point where two segments cross each other in their interiors. The segments
// p0p1 and q0q1 go from left to right, and p0 is not to the right of q0.
static Vector2Dd crossingPoint(const Vector2Dd& p0, const Vector2Dd& p1, const Vector2Dd& q0,
    const Vector2Dd& q1)
{
    if (p0.x() == p1.x() && q0.y() == q1.y()) {
        return Vector2Dd(p0.x(), q0.y());
    }
    if (p0.y() == p1.y() && q0.x() == q1.x()) {
        return Vector2Dd(q0.x(), p0.y());
    }
    const double px = p0.x() - p1.x();
    const double py = p0.y() - p1.y();
    const double qx = q1.x() - q0.x();
    const double qy = q1.y() - q0.y();
    const double lx = q1.x() - p1.x();
    const double ly = q1.y() - p1.y();
    double weight = Math::fma(lx, qy, -ly * qx) / Math::fma(px, qy, -py * qx);
    if (Double::isNaN(weight)) {
        weight = 0.5;
    } else if (weight < 0.0) {
        weight = 0.0;
    } else if (weight > 1.0) {
        weight = 1.0;
    }
    const double otherWeight = 1.0 - weight;
    return Vector2Dd(weight * p0.x() + otherWeight * p1.x(), weight * p0.y() + otherWeight * p1.y());
}

// Both segments go from left to right and p0 < q0 <= p1 in lexicographic order.
static BOOLEAN intersectOrdered(const Vector2Dd& p0, const Vector2Dd& p1, const Vector2Dd& q0,
    const Vector2Dd& q1, Vector2Dd& point)
{
    const int startSide = _PlanarPredicates::orientation(p0, p1, q0);
    if (_PlanarPredicates::compareXY(p1, q1) < 0) {
        // The left end of q is in the range of p, and the right end of p is in
        // the range of q.
        const int endSide = _PlanarPredicates::orientation(q0, q1, p1);
        if (startSide == 0) {
            if (endSide == 0) {
                return FALSE;
            }
            point = q0;
            return TRUE;
        }
        if (endSide == 0) {
            point = p1;
            return TRUE;
        }
        if (startSide != endSide) {
            return FALSE;
        }
    } else {
        // The whole q is in the range of p.
        const int endSide = _PlanarPredicates::orientation(p0, p1, q1);
        if (startSide == 0) {
            if (endSide == 0) {
                return FALSE;
            }
            point = q0;
            return TRUE;
        }
        if (endSide == 0) {
            point = q1;
            return TRUE;
        }
        if (startSide == endSide) {
            return FALSE;
        }
    }
    point = crossingPoint(p0, p1, q0, q1);
    return TRUE;
}

static void check(BOOLEAN succeeded)
{
    if (!succeeded) {
        throw VSDKFatalException("The coordinates of the points must be finite");
    }
}

// result = (a - b) * (c - d)
static void multiplyDifferences(double a, double b, double c, double d, CsgDyadic& result)
{
    CsgDyadic x;
    CsgDyadic y;
    CsgDyadic first;
    CsgDyadic second;
    check(CsgDyadic::fromDouble(a, x) && CsgDyadic::fromDouble(b, y) &&
        CsgDyadic::subtract(x, y, first));
    check(CsgDyadic::fromDouble(c, x) && CsgDyadic::fromDouble(d, y) &&
        CsgDyadic::subtract(x, y, second));
    check(CsgDyadic::multiply(first, second, result));
}

// result = determinant of the vectors from a to b and from c to d
static void exactDeterminant(const Vector2Dd& a, const Vector2Dd& b, const Vector2Dd& c,
    const Vector2Dd& d, CsgDyadic& result)
{
    CsgDyadic first;
    CsgDyadic second;
    multiplyDifferences(b.x(), a.x(), d.y(), c.y(), first);
    multiplyDifferences(b.y(), a.y(), d.x(), c.x(), second);
    check(CsgDyadic::subtract(first, second, result));
}

// Number closest to (firstWeight*first + secondWeight*second) / (firstWeight + secondWeight),
// for weights that are not negative and whose sum is positive.
static double closestToAverage(double first, const CsgDyadic& firstWeight, double second,
    const CsgDyadic& secondWeight)
{
    CsgDyadic numerator;
    CsgDyadic denominator;
    CsgDyadic number;
    CsgDyadic product;
    check(CsgDyadic::fromDouble(first, number) &&
        CsgDyadic::multiply(firstWeight, number, numerator) &&
        CsgDyadic::fromDouble(second, number) &&
        CsgDyadic::multiply(secondWeight, number, product) &&
        CsgDyadic::add(numerator, product, numerator) &&
        CsgDyadic::add(firstWeight, secondWeight, denominator));

    // Binary search between the two numbers, until there is not any other
    // number in between.
    double low = first < second ? first : second;
    double high = first < second ? second : first;
    CsgDyadic difference;
    while (TRUE) {
        const double gap = high - low;
        const double middle = Double::isFinite(gap) ?
            low + gap / 2.0 : low / 2.0 + high / 2.0;
        if (!(low < middle && middle < high)) {
            break;
        }
        check(CsgDyadic::fromDouble(middle, number) &&
            CsgDyadic::multiply(number, denominator, product) &&
            CsgDyadic::subtract(numerator, product, difference));
        if (difference.getSign() == 0) {
            return middle;
        }
        if (difference.getSign() > 0) {
            low = middle;
        } else {
            high = middle;
        }
    }

    // Compare twice the exact value with low + high.
    CsgDyadic sum;
    check(CsgDyadic::fromDouble(low, number) && CsgDyadic::fromDouble(high, sum) &&
        CsgDyadic::add(number, sum, sum) && CsgDyadic::multiply(sum, denominator, product) &&
        CsgDyadic::add(numerator, numerator, numerator) &&
        CsgDyadic::subtract(numerator, product, difference));
    return difference.getSign() > 0 ? high : low;
}

double _PlanarConstructions::determinant(double ux, double uy, double vx, double vy)
{
    return ux * vy - vx * uy;
}

double _PlanarConstructions::dotProduct(const Vector2Dd& u, const Vector2Dd& v)
{
    return u.x() * v.x() + u.y() * v.y();
}

double _PlanarConstructions::signedArea(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    return determinant(q.x() - p.x(), q.y() - p.y(), r.x() - p.x(), r.y() - p.y()) / 2.0;
}

double _PlanarConstructions::squaredDistance(const Vector2Dd& p, const Vector2Dd& q)
{
    return p.subtract(q).lengthSquared();
}

double _PlanarConstructions::squaredDistance(const Vector2Dd& point, const _PlanarLine& line)
{
    const double value = line.getXCoefficient() * point.x() + line.getYCoefficient() * point.y() +
        line.getConstantCoefficient();
    return value * value / (line.getXCoefficient() * line.getXCoefficient() +
        line.getYCoefficient() * line.getYCoefficient());
}

double _PlanarConstructions::squaredDistance(const Vector2Dd& point, const _PlanarSegment& segment)
{
    const Vector2Dd toPoint = point.subtract(segment.getSource());
    const Vector2Dd toTarget = segment.getTarget().subtract(segment.getSource());
    const double projection = dotProduct(toPoint, toTarget);
    if (projection <= 0.0) {
        return toPoint.lengthSquared();
    }
    if (projection > toTarget.lengthSquared()) {
        return squaredDistance(point, segment.getTarget());
    }
    return squaredDistance(point, _PlanarLine(segment.getSource(), segment.getTarget()));
}

Vector2Dd _PlanarConstructions::midpoint(const Vector2Dd& p, const Vector2Dd& q)
{
    return Vector2Dd((p.x() + q.x()) / 2.0, (p.y() + q.y()) / 2.0);
}

Vector2Dd _PlanarConstructions::centroid(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    return Vector2Dd((p.x() + q.x() + r.x()) / 3.0, (p.y() + q.y() + r.y()) / 3.0);
}

Vector2Dd _PlanarConstructions::circumcenter(const Vector2Dd& p, const Vector2Dd& q,
    const Vector2Dd& r)
{
    // Intersection of the bisectors, relative to p.
    const Vector2Dd pq = q.subtract(p);
    const Vector2Dd pr = r.subtract(p);
    const double q2 = pq.lengthSquared();
    const double r2 = pr.lengthSquared();
    const double denominator = 2.0 * determinant(pq.x(), pq.y(), pr.x(), pr.y());
    const double x = determinant(pr.y(), pq.y(), r2, q2) / denominator;
    const double y = -determinant(pr.x(), pq.x(), r2, q2) / denominator;
    return Vector2Dd(x + p.x(), y + p.y());
}

BOOLEAN _PlanarConstructions::intersect(const _PlanarLine& line, const _PlanarLine& other,
    Vector2Dd& point)
{
    const double denominator = line.getXCoefficient() * other.getYCoefficient() -
        other.getXCoefficient() * line.getYCoefficient();
    if (denominator == 0.0) {
        return FALSE;
    }
    const double x = (line.getYCoefficient() * other.getConstantCoefficient() -
        other.getYCoefficient() * line.getConstantCoefficient()) / denominator;
    const double y = (other.getXCoefficient() * line.getConstantCoefficient() -
        line.getXCoefficient() * other.getConstantCoefficient()) / denominator;
    if (!Double::isFinite(x) || !Double::isFinite(y)) {
        return FALSE;
    }
    point = Vector2Dd(x, y);
    return TRUE;
}

BOOLEAN _PlanarConstructions::intersect(const _PlanarSegment& segment, const _PlanarSegment& other,
    Vector2Dd& point)
{
    const BOOLEAN isForward = _PlanarPredicates::compareXY(segment.getSource(), segment.getTarget()) < 0;
    const Vector2Dd& p0 = isForward ? segment.getSource() : segment.getTarget();
    const Vector2Dd& p1 = isForward ? segment.getTarget() : segment.getSource();
    const BOOLEAN isOtherForward = _PlanarPredicates::compareXY(other.getSource(), other.getTarget()) < 0;
    const Vector2Dd& q0 = isOtherForward ? other.getSource() : other.getTarget();
    const Vector2Dd& q1 = isOtherForward ? other.getTarget() : other.getSource();

    // In the lexicographic order, the segments have to overlap.
    if (_PlanarPredicates::compareXY(p1, q0) < 0 || _PlanarPredicates::compareXY(q1, p0) < 0) {
        return FALSE;
    }
    const int startOrder = _PlanarPredicates::compareXY(p0, q0);
    const int endOrder = _PlanarPredicates::compareXY(p1, q1);
    if (startOrder == 0) {
        if (endOrder == 0 || _PlanarPredicates::orientation(p0, p1, q1) == 0) {
            return FALSE;
        }
        point = p0;
        return TRUE;
    }
    if (endOrder == 0) {
        if (_PlanarPredicates::orientation(p0, p1, q0) == 0) {
            return FALSE;
        }
        point = p1;
        return TRUE;
    }
    if (p1.equals(q0)) {
        point = p1;
        return TRUE;
    }
    if (q1.equals(p0)) {
        point = p0;
        return TRUE;
    }
    return startOrder < 0 ?
        intersectOrdered(p0, p1, q0, q1, point) : intersectOrdered(q0, q1, p0, p1, point);
}

Vector2Dd _PlanarConstructions::closestToCrossing(const _PlanarSegment& segment,
    const _PlanarSegment& other)
{
    // Each end is weighted by its side to the other segment.
    const Vector2Dd& p = segment.getSource();
    const Vector2Dd& q = segment.getTarget();
    CsgDyadic sourceWeight;
    CsgDyadic targetWeight;
    exactDeterminant(other.getSource(), other.getTarget(), other.getSource(), q, sourceWeight);
    exactDeterminant(other.getSource(), other.getTarget(), p, other.getSource(), targetWeight);
    if (sourceWeight.getSign() < 0 || targetWeight.getSign() < 0) {
        sourceWeight.negate();
        targetWeight.negate();
    }
    return Vector2Dd(closestToAverage(p.x(), sourceWeight, q.x(), targetWeight),
        closestToAverage(p.y(), sourceWeight, q.y(), targetWeight));
}
