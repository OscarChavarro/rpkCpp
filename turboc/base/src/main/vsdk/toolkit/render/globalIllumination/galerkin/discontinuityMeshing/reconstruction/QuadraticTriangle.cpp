#include "vsdk/toolkit/render/globalIllumination/galerkin/discontinuityMeshing/reconstruction/QuadraticTriangle.h"

QuadraticTriangle::QuadraticTriangle(
    const Vector2Dd &a,
    const Vector2Dd &b,
    const Vector2Dd &c,
    const ColorRgb valuesRef[6]):
    doubleArea((b.x() - a.x()) * (c.y() - a.y()) - (c.x() - a.x()) * (b.y() - a.y()))
{
    vertex[0] = a;
    vertex[1] = b;
    vertex[2] = c;
    for ( int i = 0; i < NUMBER_OF_NODES; i++ ) {
        node[i] = valuesRef[i];
    }
}

const Vector2Dd &
QuadraticTriangle::getVertex(int i) const {
    return vertex[i];
}

double
QuadraticTriangle::barycentric(const Vector2Dd &point, double lambdaRef[3]) const {
    if ( doubleArea <= 0.0 ) {
        lambdaRef[0] = lambdaRef[1] = lambdaRef[2] = 1.0 / 3.0;
        return -1.0;
    }
    double smallest = 1.0;
    for ( int i = 0; i < 3; i++ ) {
        const Vector2Dd &p = vertex[(i + 1) % 3];
        const Vector2Dd &q = vertex[(i + 2) % 3];
        lambdaRef[i] = ((q.x() - p.x()) * (point.y() - p.y()) - (point.x() - p.x()) * (q.y() - p.y())) / doubleArea;
        if ( lambdaRef[i] < smallest ) {
            smallest = lambdaRef[i];
        }
    }
    return smallest;
}

ColorRgb
QuadraticTriangle::valueAt(const double lambdaRef[3]) const {
    ColorRgb value(0.0, 0.0, 0.0);
    for ( int i = 0; i < 3; i++ ) {
        value = value.addScaled(lambdaRef[i] * (2.0 * lambdaRef[i] - 1.0), node[i]);
        value = value.addScaled(4.0 * lambdaRef[i] * lambdaRef[(i + 1) % 3], node[3 + i]);
    }
    return ColorRgb(
        value.getR() > 0.0 ? value.getR() : 0.0,
        value.getG() > 0.0 ? value.getG() : 0.0,
        value.getB() > 0.0 ? value.getB() : 0.0);
}
