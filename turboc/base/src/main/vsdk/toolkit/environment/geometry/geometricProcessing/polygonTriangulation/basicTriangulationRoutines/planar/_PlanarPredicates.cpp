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

// References:
// [MELQ2007] Melquiond, G. and Pion, S. "Formally certified floating-point
//     filters for homogeneous geometric predicates". RAIRO Theoretical
//     Informatics and Applications 41(1), 2007, pp. 57-69.
// [BRON2001] Bronnimann, H., Burnikel, C. and Pion, S. "Interval arithmetic
//     yields efficient dynamic filters for computational geometry". Discrete
//     Applied Mathematics 109(1-2), 2001, pp. 25-47.
// [TOUR2010b] Tournois, J., Alliez, P. and Devillers, O. "2D Centroidal Voronoi
//     Tessellations with Constraints". Numerical Mathematics: Theory, Methods
//     and Applications 3(2), 2010, pp. 212-222.

#include <math.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/numerics/FloatingInterval.h"
#include "vsdk/toolkit/environment/scene/csg/CsgDyadic.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.h"

/*
Each predicate is the sign of a polynomial, that is found by the first evaluation that can certify
it. It is a cascade of filters as described in section [BRON2001].2, from the cheapest one to the
exact computation:
- semi-static filter: plain double precision with a bound of its error, that depends on the
  magnitude of the coordinates. Only for the predicates used the most, `orientation` and
  `sideOfOrientedCircle`, following algorithm [MELQ2007].2 and section [MELQ2007].4.1.
- dynamic filter: interval arithmetic, with `_IntervalNumber`, as described in sections
  [BRON2001].3.1 and [BRON2001].3.2.
- exact arithmetic, with `_ExactNumber`.

The polynomials are written once, in `_PlanarPolynomials`, as a template on the type of the number,
for the two last steps.
The same three steps are the combination "our filter + interval + exact" of section [MELQ2007].4.4,
whose measures show the advantage of the first one.

C++ port note (turboc): the polynomials are static functions of a class template, as the legacy
compilers have neither static function templates nor explicit template arguments for functions. The
bounds of the first step also hold on the x87 (Turbo C++ 3.0, gcc 2.7.2): only the differences of
coordinates are rounded there as in binary64 (with an additional error of 2^-12 ulp, of the double
rounding), and the products and their sums have the error of the extended precision, smaller than
the one the bounds are for. Under Turbo C++, `CsgDyadic` has a smaller capacity (384 bits): the
points of a predicate that needs the last step must be of a similar order of magnitude.
*/

/**
 * Number known to be inside of an interval: dynamic filter of section [BRON2001].3.1. With respect
 * to the article, that changes the rounding mode of the processor, `FloatingInterval` keeps it and
 * moves each bound to the next double precision number.
 */
class _IntervalNumber {
private:
    FloatingInterval interval;

    explicit _IntervalNumber(const FloatingInterval& value) : interval(value) {}

public:
    explicit _IntervalNumber(double value) : interval(FloatingInterval::exact(value)) {}

    _IntervalNumber operator+(const _IntervalNumber& other) const
    {
        return _IntervalNumber(interval.add(other.interval));
    }

    _IntervalNumber operator-(const _IntervalNumber& other) const
    {
        return _IntervalNumber(interval.subtract(other.interval));
    }

    _IntervalNumber operator*(const _IntervalNumber& other) const
    {
        return _IntervalNumber(interval.multiply(other.interval));
    }

    /**
     * Returns false when the interval does not determine the sign, that is the answer "NO IDEA"
     * of section [BRON2001].3.2. A zero is only certified by the interval that has a single point.
     */
    BOOLEAN findSign(int& sign) const
    {
        if (!interval.isValid()) {
            return FALSE;
        }
        if (interval.getLower() > 0.0) {
            sign = 1;
        } else if (interval.getUpper() < 0.0) {
            sign = -1;
        } else if (interval.getLower() == 0.0 && interval.getUpper() == 0.0) {
            sign = 0;
        } else {
            return FALSE;
        }
        return TRUE;
    }
};

/**
 * Number without rounding errors: last step of the cascade of section [BRON2001].2. Its capacity
 * is enough for the polynomials of this file with any finite coordinates.
 */
class _ExactNumber {
private:
    CsgDyadic number;

    _ExactNumber() {}

    static void check(BOOLEAN succeeded)
    {
        if (!succeeded) {
            throw VSDKFatalException("The coordinates of the points must be finite");
        }
    }

public:
    explicit _ExactNumber(double value)
    {
        check(CsgDyadic::fromDouble(value, number));
    }

    _ExactNumber operator+(const _ExactNumber& other) const
    {
        _ExactNumber result;
        check(CsgDyadic::add(number, other.number, result.number));
        return result;
    }

    _ExactNumber operator-(const _ExactNumber& other) const
    {
        _ExactNumber result;
        check(CsgDyadic::subtract(number, other.number, result.number));
        return result;
    }

    _ExactNumber operator*(const _ExactNumber& other) const
    {
        _ExactNumber result;
        check(CsgDyadic::multiply(number, other.number, result.number));
        return result;
    }

    BOOLEAN findSign(int& sign) const
    {
        sign = number.getSign();
        return TRUE;
    }
};

// Coordinates of a point, or of the vector between two points.
template <class Number>
class _Coordinates {
private:
    Number x;
    Number y;

public:
    explicit _Coordinates(const Vector2Dd& point) : x(point.x()), y(point.y()) {}

    _Coordinates(const _Coordinates& from, const _Coordinates& to)
        : x(to.x - from.x), y(to.y - from.y) {}

    Number getX() const { return x; }
    Number getY() const { return y; }
};

// The polynomials of the predicates. Each `find...` function returns false when the number does not
// determine the sign.
template <class Number>
class _PlanarPolynomials {
public:
    static Number determinant(const _Coordinates<Number>& u, const _Coordinates<Number>& v)
    {
        return u.getX() * v.getY() - u.getY() * v.getX();
    }

    static Number dotProduct(const _Coordinates<Number>& u, const _Coordinates<Number>& v)
    {
        return u.getX() * v.getX() + u.getY() * v.getY();
    }

    static BOOLEAN findOrientation(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r, int& sign)
    {
        const _Coordinates<Number> origin(p);
        const _Coordinates<Number> pq(origin, _Coordinates<Number>(q));
        const _Coordinates<Number> pr(origin, _Coordinates<Number>(r));
        return determinant(pq, pr).findSign(sign);
    }

    static BOOLEAN findSideOfOrientedCircle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r,
        const Vector2Dd& t, int& sign)
    {
        const _Coordinates<Number> origin(p);
        const _Coordinates<Number> other(q);
        const _Coordinates<Number> pq(origin, other);
        const _Coordinates<Number> pr(origin, _Coordinates<Number>(r));
        const _Coordinates<Number> pt(origin, _Coordinates<Number>(t));
        const _Coordinates<Number> qr(other, _Coordinates<Number>(r));
        const _Coordinates<Number> qt(other, _Coordinates<Number>(t));
        const Number result = determinant(pq, pt) * dotProduct(pr, qr) -
            determinant(pq, pr) * dotProduct(pt, qt);
        return result.findSign(sign);
    }

    static BOOLEAN findAngle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r, int& sign)
    {
        const _Coordinates<Number> apex(q);
        const _Coordinates<Number> qp(apex, _Coordinates<Number>(p));
        const _Coordinates<Number> qr(apex, _Coordinates<Number>(r));
        return dotProduct(qp, qr).findSign(sign);
    }

    static BOOLEAN findDistanceOrder(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r, int& sign)
    {
        const _Coordinates<Number> origin(p);
        const _Coordinates<Number> pq(origin, _Coordinates<Number>(q));
        const _Coordinates<Number> pr(origin, _Coordinates<Number>(r));
        return (dotProduct(pq, pq) - dotProduct(pr, pr)).findSign(sign);
    }

    /**
     * Predicate P from section [TOUR2010b].2, that does not construct the circumcenter. The article
     * does not give its polynomial: it is the orientation of the ends of the segment and the
     * circumcenter, multiplied by the denominator of the circumcenter, that is positive.
     */
    static BOOLEAN findSideOfCircumcenter(const _PlanarSegment& segment, const _PlanarTriangle& triangle, int& sign)
    {
        // Everything is relative to the first corner of the triangle, where the
        // circumcenter is (q2*r.y - r2*q.y, r2*q.x - q2*r.x) / (2*determinant(q, r)),
        // with q2 and r2 the squared lengths of q and r.
        const _Coordinates<Number> origin(triangle.getCorners()[0]);
        const _Coordinates<Number> q(origin, _Coordinates<Number>(triangle.getCorners()[1]));
        const _Coordinates<Number> r(origin, _Coordinates<Number>(triangle.getCorners()[2]));
        const _Coordinates<Number> source(segment.getSource());
        const _Coordinates<Number> start(origin, source);
        const _Coordinates<Number> direction(source, _Coordinates<Number>(segment.getTarget()));
        const Number doubleArea = determinant(q, r);
        const Number result =
            dotProduct(r, r) * dotProduct(direction, q) -
            dotProduct(q, q) * dotProduct(direction, r) -
            (doubleArea + doubleArea) * determinant(direction, start);
        return result.findSign(sign);
    }
};

static int compare(double a, double b)
{
    return a < b ? -1 : (a > b ? 1 : 0);
}

static double smaller(double a, double b)
{
    return b < a ? b : a;
}

static double larger(double a, double b)
{
    return a < b ? b : a;
}

int _PlanarPredicates::compareX(const Vector2Dd& p, const Vector2Dd& q)
{
    return compare(p.x(), q.x());
}

int _PlanarPredicates::compareY(const Vector2Dd& p, const Vector2Dd& q)
{
    return compare(p.y(), q.y());
}

int _PlanarPredicates::compareXY(const Vector2Dd& p, const Vector2Dd& q)
{
    const int order = compare(p.x(), q.x());
    return order != 0 ? order : compare(p.y(), q.y());
}

/**
 * Its first step is the semi-static filter of section [MELQ2007].2.3, following algorithm
 * [MELQ2007].2:
 * - `xExtent` and `yExtent` are the maximum differences in x and in y.
 * - `smallest` equal to 0 certifies that the points are collinear (section [MELQ2007].3.1).
 * - The limits of `smallest` and `largest` discard the underflows and the overflows (sections
 *   [MELQ2007].3.2.3 and [MELQ2007].3.4).
 * - `errorBound` is the bound delta of the rounding errors (sections [MELQ2007].3.2 and
 *   [MELQ2007].3.3).
 *
 * The factor of the bound is the one of CGAL, 8.8872057372592798e-16. It is slightly larger than
 * the one that the article proves, 8.8872057372592758e-16, so the filter is still valid.
 */
int _PlanarPredicates::orientation(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    const double pqx = q.x() - p.x();
    const double pqy = q.y() - p.y();
    const double prx = r.x() - p.x();
    const double pry = r.y() - p.y();
    const double xExtent = larger(fabs(pqx), fabs(prx));
    const double yExtent = larger(fabs(pqy), fabs(pry));
    const double smallest = smaller(xExtent, yExtent);
    const double largest = larger(xExtent, yExtent);
    if (smallest == 0.0) {
        return 0;
    }

    // The limits avoid underflows and overflows.
    if (smallest >= 1e-146 && largest < 1e153) {
        const double determinant = pqx * pry - prx * pqy;
        const double errorBound = 8.8872057372592798e-16 * smallest * largest;
        if (determinant > errorBound) {
            return 1;
        }
        if (determinant < -errorBound) {
            return -1;
        }
    }

    int sign = 0;
    if (!_PlanarPolynomials<_IntervalNumber>::findOrientation(p, q, r, sign)) {
        _PlanarPolynomials<_ExactNumber>::findOrientation(p, q, r, sign);
    }
    return sign;
}

/**
 * The same filter for the incircle predicate, that is one of the homogeneous polynomials to which
 * section [MELQ2007].4.1 extends the one of the orientation. The article does not give its
 * constants: they are the ones of CGAL.
 */
int _PlanarPredicates::sideOfOrientedCircle(const Vector2Dd& p, const Vector2Dd& q,
    const Vector2Dd& r, const Vector2Dd& t)
{
    const double pqx = q.x() - p.x();
    const double pqy = q.y() - p.y();
    const double prx = r.x() - p.x();
    const double pry = r.y() - p.y();
    const double ptx = t.x() - p.x();
    const double pty = t.y() - p.y();
    const double qtx = t.x() - q.x();
    const double qty = t.y() - q.y();
    const double qrx = r.x() - q.x();
    const double qry = r.y() - q.y();
    double xExtent = larger(fabs(pqx), fabs(prx));
    xExtent = larger(xExtent, larger(fabs(ptx), larger(fabs(qtx), fabs(qrx))));
    double yExtent = larger(fabs(pqy), fabs(pry));
    yExtent = larger(yExtent, larger(fabs(pty), larger(fabs(qty), fabs(qry))));
    const double smallest = smaller(xExtent, yExtent);
    const double largest = larger(xExtent, yExtent);
    if (smallest == 0.0) {
        return 0;
    }

    // The limits avoid underflows and overflows.
    if (smallest >= 1e-73 && largest < 1e76) {
        const double determinant =
            (pqx * pty - pqy * ptx) * (prx * qrx + pry * qry) -
            (pqx * pry - pqy * prx) * (ptx * qtx + pty * qty);
        const double errorBound =
            8.8878565762001373e-15 * smallest * largest * (largest * largest);
        if (determinant > errorBound) {
            return 1;
        }
        if (determinant < -errorBound) {
            return -1;
        }
    }

    int sign = 0;
    if (!_PlanarPolynomials<_IntervalNumber>::findSideOfOrientedCircle(p, q, r, t, sign)) {
        _PlanarPolynomials<_ExactNumber>::findSideOfOrientedCircle(p, q, r, t, sign);
    }
    return sign;
}

int _PlanarPredicates::angle(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    int sign = 0;
    if (!_PlanarPolynomials<_IntervalNumber>::findAngle(p, q, r, sign)) {
        _PlanarPolynomials<_ExactNumber>::findAngle(p, q, r, sign);
    }
    return sign;
}

int _PlanarPredicates::compareDistance(const Vector2Dd& p, const Vector2Dd& q, const Vector2Dd& r)
{
    int sign = 0;
    if (!_PlanarPolynomials<_IntervalNumber>::findDistanceOrder(p, q, r, sign)) {
        _PlanarPolynomials<_ExactNumber>::findDistanceOrder(p, q, r, sign);
    }
    return sign;
}

int _PlanarPredicates::sideOfCircumcenter(const _PlanarSegment& segment, const _PlanarTriangle& triangle)
{
    int sign = 0;
    if (!_PlanarPolynomials<_IntervalNumber>::findSideOfCircumcenter(segment, triangle, sign)) {
        _PlanarPolynomials<_ExactNumber>::findSideOfCircumcenter(segment, triangle, sign);
    }
    return sign;
}

BOOLEAN _PlanarPredicates::intersects(const _PlanarBox& box, const _PlanarSegment& segment)
{
    const Vector2Dd& p = segment.getSource();
    const Vector2Dd& q = segment.getTarget();
    if (larger(p.x(), q.x()) < box.getXMin() || smaller(p.x(), q.x()) > box.getXMax() ||
        larger(p.y(), q.y()) < box.getYMin() || smaller(p.y(), q.y()) > box.getYMax()) {
        return FALSE;
    }

    // The line of the segment only misses the box when it leaves the four
    // corners strictly on the same side.
    const int side = orientation(p, q, Vector2Dd(box.getXMin(), box.getYMin()));
    return side == 0 ||
        side != orientation(p, q, Vector2Dd(box.getXMax(), box.getYMin())) ||
        side != orientation(p, q, Vector2Dd(box.getXMax(), box.getYMax())) ||
        side != orientation(p, q, Vector2Dd(box.getXMin(), box.getYMax()));
}
