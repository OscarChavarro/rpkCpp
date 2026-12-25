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

#ifndef PLANAR_LINE_H
#define PLANAR_LINE_H

#include "vsdk/toolkit/common/linealAlgebra/Vector2Dd.h"

// Line xCoefficient*x + yCoefficient*y + constantCoefficient = 0 through two points.
// Its coefficients are rounded.
class _PlanarLine {
private:
    double xCoefficient;
    double yCoefficient;
    double constantCoefficient;

public:
    _PlanarLine(const Vector2Dd& p, const Vector2Dd& q);

    double getXCoefficient() const { return xCoefficient; }
    double getYCoefficient() const { return yCoefficient; }
    double getConstantCoefficient() const { return constantCoefficient; }
};

#endif
