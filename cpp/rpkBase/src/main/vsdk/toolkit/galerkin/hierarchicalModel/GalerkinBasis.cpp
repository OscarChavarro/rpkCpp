/**
Higher order approximations for Galerkin radiosity
*/

#include "vsdk/toolkit/galerkin/hierarchicalModel/ColorRgbMath.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/BasisQuadGalerkin.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/BasisTriGalerkin.h"
#include "vsdk/toolkit/galerkin/hierarchicalModel/GalerkinBasis.h"

/**
Pulls radiance up: reverse of the above: the radiance coefficients on the
child element are given, determine the radiance coefficients on the parent
element.

With the notations of above:

L_\alpha = \sum_\sigma {A^\sigma \over A}
		\sum_\beta L_{\beta,\sigma} H_{\alpha,\beta}^\sigma

For regular subdivision, the ratio of the area of the child element and
the area of the parent element is always 0.25 for surface elements and
regular (quadtree) subdivision.
*/
void
GalerkinBasis::pull(
    const GalerkinElement *parent,
    ColorRgb *parentCoefficients,
    const GalerkinElement *child,
    const ColorRgb *childCoefficients,
    double epsilon)
{
    const GalerkinBasis *basis;
    int sigma = static_cast<unsigned char>(child->getChildNumber());

    if ( parent->isCluster() ) {
        // Clusters only have irregular sub-elements and a constant
        // radiance approximation is used on them
        ColorRgbMath::arrayClear(parentCoefficients, parent->getBasisSize());
        parentCoefficients[0] = childCoefficients[0].multiply(child->getArea() / parent->getArea());
    } else {
        if ( sigma < 0 || sigma > 3 ) {
            Logger::reportMessage("GalerkinBasis", Logger::ERROR, "stochasticJacobiPull", "Not yet implemented for non-regular subdivision");
            ColorRgbMath::arrayClear(parentCoefficients, parent->getBasisSize());
            parentCoefficients[0] = childCoefficients[0];
            return;
        }

        // Parent and child basis should be the same
        basis = GalerkinBasis::basisForVertexCount(child->getPatch()->getNumberOfVertices());
        for ( int alpha = 0; alpha < parent->getBasisSize(); alpha++ ) {
            parentCoefficients[alpha] = ColorRgb(0.0, 0.0, 0.0);
            for ( int beta = 0; beta < child->getBasisSize(); beta++ ) {
                double f = basis->regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon )
                    parentCoefficients[alpha] = parentCoefficients[alpha].addScaled(static_cast<double>(f), childCoefficients[beta]);
            }
            parentCoefficients[alpha] = parentCoefficients[alpha].multiply(0.25);
        }
    }
}

/**
Modifies Bdown!
*/
void
GalerkinBasis::pushPullRadianceRecursive(
    GalerkinElement *element,
    ColorRgb *Bdown,
    ColorRgb *Bup,
    GalerkinState *galerkinState,
    double epsilon)
{
    // Re-normalize the received radiance at this level and add to Bdown
    for ( int i = 0; i < element->getBasisSize(); i++ ) {
        Bdown[i] = Bdown[i].addScaled(1.0 / element->getArea(), element->getReceivedRadiance()[i]);
        element->getReceivedRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }

    ColorRgbMath::arrayClear(Bup, element->getBasisSize());

    if ( !element->getRegularSubElements() && !element->getIrregularSubElements() ) {
        // Leaf-element, multiply with reflectivity at the lowest level
        ColorRgb rho = element->getGalerkinState()->topLevelElement(element->getPatch())->getRd();
        for ( int i = 0; i < element->getBasisSize(); i++ ) {
            Bup[i] = rho.multiply(Bdown[i]);
        }

        if ( galerkinState->isJacobi()
          || galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ) {
            // Add self-emitted radiance. Bup is a new approximation of the total radiance
            // add this leaf element
            ColorRgb Ed = element->getGalerkinState()->topLevelElement(element->getPatch())->getEd();
            Bup[0] = Bup[0].add(Ed);
        }
    }

    if ( element->getRegularSubElements() != nullptr ) {
        // Regularly subdivided surface element
        for ( int i = 0; i < 4; i++ ) {
            ColorRgb Btmp[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bdown2[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bup2[GalerkinBasis::MAX_BASIS_SIZE];

            // 1. Push B-down to the i-th sub-element
            push(element, Bdown, static_cast<GalerkinElement *>(element->getRegularSubElements()[i]), Bdown2, epsilon);

            // 2. Recursive call the push-pull for the sub-element
            pushPullRadianceRecursive(static_cast<GalerkinElement *>(element->getRegularSubElements()[i]), Bdown2, Btmp, galerkinState, epsilon);

            // 3. Pull the radiance of the sub-element up to this level again
            pull(element, Bup2, static_cast<GalerkinElement *>(element->getRegularSubElements()[i]), Btmp, epsilon);

            // 4. Add to Bup
            ColorRgbMath::arrayAdd(Bup, Bup2, element->getBasisSize());
        }
    }

    if ( element->getIrregularSubElements() ) {
        // A cluster or irregularly subdivided surface element
        for ( int i = 0; element->getIrregularSubElements() != nullptr && i < element->getIrregularSubElements()->size(); i++ ) {
            GalerkinElement *subElement = static_cast<GalerkinElement *>(element->getIrregularSubElements()->get(i));
            ColorRgb Btmp[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bdown2[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bup2[GalerkinBasis::MAX_BASIS_SIZE];

            // 1. Push Bdown to the sub-element if a cluster (don't push to irregular
            // surface sub-elements)
            if ( element->isCluster() ) {
                push(element, Bdown, subElement, Bdown2, epsilon);
            } else {
                ColorRgbMath::arrayClear(Bdown2, element->getBasisSize());
            }

            // 2. Recursive call the push-pull for the sub-element
            pushPullRadianceRecursive(subElement, Bdown2, Btmp, galerkinState, epsilon);

            // 3. Pull the radiance of the sub-element up to this level again
            pull(element, Bup2, subElement, Btmp, epsilon);

            // 4. Add to Bup
            ColorRgbMath::arrayAdd(Bup, Bup2, element->getBasisSize());
        }
    }

    if ( galerkinState->isJacobi()
      || galerkinState->galerkinIterationMethod == GalerkinIterationMethod::GAUSS_SEIDEL ) {
        // Gathering method: Bup is new approximation of the total radiance at this level of detail
        ColorRgbMath::arrayCopy(element->getRadiance(), Bup, element->getBasisSize());
    } else {
        // Shooting: add Bup to the total and un-shot radiance at this level
        ColorRgbMath::arrayAdd(element->getRadiance(), Bup, element->getBasisSize());
        ColorRgbMath::arrayAdd(element->getUnShotRadiance(), Bup, element->getBasisSize());
    }
}

/**
Computes the filter coefficients for push-pull operations between a
parent and child with given basis and nr of basis functions. 'up transform' is
the transform to be used to find the point on the parent corresponding
to a given point on the child. 'cr' is the cubature rule to be used
for computing the coefficients. The order should be at least the highest
product of the order of a parent and a child basis function. The filter
coefficients are filled in in the table 'filter'. The filter coefficients are:

H_{\alpha\,\beta} = int _S phi_\alpha(u',v') phi_\beta(u,v) du dv

with S the domain on which the basis functions are defined (unit square or
standard triangle), and (u', v') the result of "up-transforming" (u, v).
*/
void
GalerkinBasis::computeFilterCoefficients(
    const GalerkinBasis *parentBasis,
    const int parentSize,
    const GalerkinBasis *childBasis,
    const int childSize,
    const Matrix2x2 *upTransform,
    const CubatureRule *cubatureRule,
    double filter[GalerkinBasis::MAX_BASIS_SIZE][GalerkinBasis::MAX_BASIS_SIZE])
{
    double x;

    for ( int alpha = 0; alpha < parentSize; alpha++ ) {
        for ( int beta = 0; beta < childSize; beta++ ) {
            x = 0.0;
            for ( int k = 0; k < cubatureRule->getNumberOfNodes(); k++ ) {
                Vector2Dd up;
                up = Vector2Dd(static_cast<double>(cubatureRule->getU(k)), static_cast<double>(cubatureRule->getV(k)));
                up = upTransform->transformPoint(up);
                x += cubatureRule->getWeight(k) * parentBasis->function[alpha](up.x, up.y) *
                     childBasis->function[beta](cubatureRule->getU(k), cubatureRule->getV(k));
            }
            filter[alpha][beta] = x;
        }
    }
}

/**
Computes the push-pull filter coefficients for regular subdivision for
elements with given basis and up transform. The cubature rule 'cr' is used
to compute the coefficients. The coefficients are filled in the
basis->regular_filter table
*/
void
GalerkinBasis::computeRegularFilterCoefficients(
    GalerkinBasis *basis,
    const Matrix2x2 upTransform[],
    const CubatureRule *cubaRule)
{
    for ( int sigma = 0; sigma < 4; sigma++ ) {
        computeFilterCoefficients(
            basis,
            basis->size,
            basis,
            basis->size,
            &upTransform[sigma],
            cubaRule,
            basis->regularFilter[sigma]);
    }
}

/**
Pushes radiance down in the element hierarchy from the parent element to the
child element.

Be x a point in 3D space located on the child element \sigma. x is also located
on the parent element. Then, the radiance L(x) at x on the parent element
can be written as \sum _\alpha L_\alpha \phi_\alpha(x), with L_\alpha the
radiance coefficients (given) on the parent element and \phi_\alpha the basis
functions on the parent. The same radiance is also approximated as
\sum_\beta L_\beta^\sigma \phi_\beta^\sigma(x) with L_\beta^\sigma the radiance
coefficients on the child element (to be determined) and \phi_\beta^\sigma the
basis functions on the sub-element (index \sigma).

The radiance coefficients L_\beta^\sigma on the child element are

 L_\beta^\sigma = \sum _\alpha L_\alpha H_{\alpha,\beta}^\sigma

with

H_{\alpha,\beta}^\sigma = {1\over A^\sigma} \times
	\int _{A^\sigma} \phi_\beta^\sigma(x) \phi_\alpha(x) dA_x.

The H_{\alpha,\beta}^\sigma coefficients are precomputed once for all
regular sub-elements. They depend only on the type of domain, the basis functions,
and the up transforms to relate sub-elements with the parent element
*/
void
GalerkinBasis::push(
    const GalerkinElement *element,
    const ColorRgb *parentCoefficients,
    const GalerkinElement *child,
    ColorRgb *childCoefficients,
    double epsilon)
{
    int sigma = static_cast<unsigned char>(child->getChildNumber());

    if ( element->isCluster() ) {
        // Clusters have only irregular sub-elements and a constant
        // approximation is used on them
        ColorRgbMath::arrayClear(childCoefficients, child->getBasisSize());
        childCoefficients[0] = parentCoefficients[0];
    } else {
        if ( sigma < 0 || sigma > 3 ) {
            Logger::reportMessage("GalerkinBasis", Logger::ERROR, "stochasticJacobiPush", "Not yet implemented for non-regular subdivision");
            ColorRgbMath::arrayClear(childCoefficients, child->getBasisSize());
            childCoefficients[0] = parentCoefficients[0];
            return;
        }

        // Parent and child basis should be the same
        const GalerkinBasis *basis = GalerkinBasis::basisForVertexCount(child->getPatch()->getNumberOfVertices());
        for ( int beta = 0; beta < child->getBasisSize(); beta++ ) {
            childCoefficients[beta] = ColorRgb(0.0, 0.0, 0.0);
            for ( int alpha = 0; alpha < element->getBasisSize(); alpha++ ) {
                double f = basis->regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon )
                    childCoefficients[beta] = childCoefficients[beta].addScaled(static_cast<double>(f), parentCoefficients[alpha]);
            }
        }
    }
}

/**
Converts the received radiance of a patch into exit
radiance, making a consistent hierarchical representation
*/
void
GalerkinBasis::pushPullRadiance(GalerkinElement *top, GalerkinState *galerkinState, double epsilon) {
    ColorRgb bDown[GalerkinBasis::MAX_BASIS_SIZE];
    ColorRgb Bup[GalerkinBasis::MAX_BASIS_SIZE];
    ColorRgbMath::arrayClear(bDown, top->getBasisSize());
    pushPullRadianceRecursive(top, bDown, Bup, galerkinState, epsilon);
}

/**
Generic interpolator. Note that this traverses the needed terms to contribute for the interpolated
approximation of the solution over CONSTANT (1 term), LINEAR (3 terms), QUADRATIC (6 terms) or
CUBIC (10 terms) degree polynomial.
Given the radiance coefficients, this routine computes the radiance
at the given point on the element
*/
ColorRgb
GalerkinBasis::radianceAtPoint(
    const GalerkinElement *element,
    const ColorRgb *coefficients,
    const double u,
    const double v)
{
    const GalerkinBasis *basis = GalerkinBasis::basisForVertexCount(element->getPatch()->getNumberOfVertices());

    double rad[3] = {0.0, 0.0, 0.0};
    if ( coefficients == nullptr ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    for ( int i = 0; i < element->getBasisSize(); i++ ) {
        double evaluatedTerm = static_cast<double>(basis->function[i](u, v));
        rad[0] += evaluatedTerm * coefficients[i].getR();
        rad[1] += evaluatedTerm * coefficients[i].getG();
        rad[2] += evaluatedTerm * coefficients[i].getB();
    }

    return ColorRgb(rad[0], rad[1], rad[2]);
}

const GalerkinBasis *
GalerkinBasis::basisForVertexCount(const int numberOfVertices) {
    return numberOfVertices == 3 ? &BasisTriGalerkin::instance() : &BasisQuadGalerkin::instance();
}

GalerkinBasis *
GalerkinBasis::mutableBasisForVertexCount(const int numberOfVertices) {
    return numberOfVertices == 3 ? &BasisTriGalerkin::instance() : &BasisQuadGalerkin::instance();
}
