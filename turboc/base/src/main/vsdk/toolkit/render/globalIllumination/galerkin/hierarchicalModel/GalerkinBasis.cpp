/**
Higher order approximations for Galerkin radiosity
*/

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/ColorRgbMath.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/BasisQuadGalerkin.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/BasisTriGalerkin.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinBasis.h"

/**
C++ port note: `inFunctionRef` holds MAX_BASIS_SIZE functions; the arrays are
filled in the body of the constructor, as legacy compilers do not
value-initialize arrays in a member initializer list
*/
GalerkinBasis::GalerkinBasis(const char *descriptionRef, int size, const BasisFunction inFunctionRef[]):
    descriptionRef(descriptionRef), size(size)
{
    int alpha;
    for ( alpha = 0; alpha < MAX_BASIS_SIZE; alpha++ ) {
        function[alpha] = inFunctionRef[alpha];
        for ( int sigma = 0; sigma < 4; sigma++ ) {
            for ( int beta = 0; beta < MAX_BASIS_SIZE; beta++ ) {
                regularFilter[sigma][alpha][beta] = 0.0;
            }
        }
    }
}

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
    const GalerkinElement *parentRef,
    ColorRgb *parentCoefficientsRef,
    const GalerkinElement *childRef,
    const ColorRgb *childCoefficientsRef,
    double epsilon)
{
    /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
    /// deleted here.
    const GalerkinBasis *basisRef;
    int sigma = ((unsigned char)(childRef->getChildNumber()));

    if ( parentRef->isCluster() ) {
        // Clusters only have irregular sub-elements and a constant
        // radiance approximation is used on them
        ColorRgbMath::arrayClear(parentCoefficientsRef, parentRef->getBasisSize());
        parentCoefficientsRef[0] = childCoefficientsRef[0].multiply(childRef->getArea() / parentRef->getArea());
    } else {
        if ( sigma < 0 || sigma > 3 ) {
            Logger::reportMessage("GalerkinBasis", Logger::ERROR, "stochasticJacobiPull", "Not yet implemented for non-regular subdivision");
            ColorRgbMath::arrayClear(parentCoefficientsRef, parentRef->getBasisSize());
            parentCoefficientsRef[0] = childCoefficientsRef[0];
            return;
        }

        // Parent and child basis should be the same
        basisRef = GalerkinBasis::basisForVertexCount(childRef->getFace().getNumberOfVertices());
        for ( int alpha = 0; alpha < parentRef->getBasisSize(); alpha++ ) {
            parentCoefficientsRef[alpha] = ColorRgb(0.0, 0.0, 0.0);
            for ( int beta = 0; beta < childRef->getBasisSize(); beta++ ) {
                double f = basisRef->regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon )
                    parentCoefficientsRef[alpha] = parentCoefficientsRef[alpha].addScaled(((double)(f)), childCoefficientsRef[beta]);
            }
            parentCoefficientsRef[alpha] = parentCoefficientsRef[alpha].multiply(0.25);
        }
    }
}

/**
Modifies Bdown!
*/
void
GalerkinBasis::pushPullRadianceRecursive(
    GalerkinElement *elementRef,
    ColorRgb *BdownRef,
    ColorRgb *BupRef,
    GalerkinState *galerkinStateRef,
    double epsilon)
{
    // Re-normalize the received radiance at this level and add to Bdown
    for ( int i = 0; i < elementRef->getBasisSize(); i++ ) {
        BdownRef[i] = BdownRef[i].addScaled(1.0 / elementRef->getArea(), elementRef->getReceivedRadiance()[i]);
        elementRef->getReceivedRadiance()[i] = ColorRgb(0.0, 0.0, 0.0);
    }

    ColorRgbMath::arrayClear(BupRef, elementRef->getBasisSize());

    if ( !elementRef->getRegularSubElements() && !elementRef->getIrregularSubElements() ) {
        // Leaf-element, multiply with reflectivity at the lowest level
        ColorRgb rho = elementRef->getGalerkinState()->topLevelElement(elementRef->getFaceIndex())->getRd();
        for ( int i = 0; i < elementRef->getBasisSize(); i++ ) {
            BupRef[i] = rho.multiply(BdownRef[i]);
        }

        if ( galerkinStateRef->isJacobi()
          || galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ) {
            // Add self-emitted radiance. Bup is a new approximation of the total radiance
            // add this leaf element
            ColorRgb Ed = elementRef->getGalerkinState()->topLevelElement(elementRef->getFaceIndex())->getEd();
            BupRef[0] = BupRef[0].add(Ed);
        }
    }

    if ( elementRef->getRegularSubElements() != NULL ) {
        // Regularly subdivided surface element
        for ( int i = 0; i < 4; i++ ) {
            ColorRgb Btmp[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bdown2[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bup2[GalerkinBasis::MAX_BASIS_SIZE];

            // 1. Push B-down to the i-th sub-element
            push(elementRef, BdownRef, ((GalerkinElement *)(elementRef->getRegularSubElements()[i])), Bdown2, epsilon);

            // 2. Recursive call the push-pull for the sub-element
            pushPullRadianceRecursive(((GalerkinElement *)(elementRef->getRegularSubElements()[i])), Bdown2, Btmp, galerkinStateRef, epsilon);

            // 3. Pull the radiance of the sub-element up to this level again
            pull(elementRef, Bup2, ((GalerkinElement *)(elementRef->getRegularSubElements()[i])), Btmp, epsilon);

            // 4. Add to Bup
            ColorRgbMath::arrayAdd(BupRef, Bup2, elementRef->getBasisSize());
        }
    }

    if ( elementRef->getIrregularSubElements() ) {
        // A cluster or irregularly subdivided surface element
        for ( int i = 0; elementRef->getIrregularSubElements() != NULL && i < elementRef->getIrregularSubElements()->size(); i++ ) {
            /// BORROW: element of a list; valid in this function; never deleted here.
            GalerkinElement *subElementRef = ((GalerkinElement *)(elementRef->getIrregularSubElements()->get(i)));
            ColorRgb Btmp[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bdown2[GalerkinBasis::MAX_BASIS_SIZE];
            ColorRgb Bup2[GalerkinBasis::MAX_BASIS_SIZE];

            // 1. Push Bdown to the sub-element if a cluster (don't push to irregular
            // surface sub-elements)
            if ( elementRef->isCluster() ) {
                push(elementRef, BdownRef, subElementRef, Bdown2, epsilon);
            } else {
                ColorRgbMath::arrayClear(Bdown2, elementRef->getBasisSize());
            }

            // 2. Recursive call the push-pull for the sub-element
            pushPullRadianceRecursive(subElementRef, Bdown2, Btmp, galerkinStateRef, epsilon);

            // 3. Pull the radiance of the sub-element up to this level again
            pull(elementRef, Bup2, subElementRef, Btmp, epsilon);

            // 4. Add to Bup
            ColorRgbMath::arrayAdd(BupRef, Bup2, elementRef->getBasisSize());
        }
    }

    if ( galerkinStateRef->isJacobi()
      || galerkinStateRef->getGalerkinIterationMethod() == GAUSS_SEIDEL ) {
        // Gathering method: Bup is new approximation of the total radiance at this level of detail
        ColorRgbMath::arrayCopy(elementRef->getRadiance(), BupRef, elementRef->getBasisSize());
    } else {
        // Shooting: add Bup to the total and un-shot radiance at this level
        ColorRgbMath::arrayAdd(elementRef->getRadiance(), BupRef, elementRef->getBasisSize());
        ColorRgbMath::arrayAdd(elementRef->getUnShotRadiance(), BupRef, elementRef->getBasisSize());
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
    const GalerkinBasis *parentBasisRef,
    const int parentSize,
    const GalerkinBasis *childBasisRef,
    const int childSize,
    const Matrix2x2 *upTransformRef,
    const CubatureRule *cubatureRuleRef,
    double filterRef[GalerkinBasis::MAX_BASIS_SIZE][GalerkinBasis::MAX_BASIS_SIZE])
{
    double x;

    for ( int alpha = 0; alpha < parentSize; alpha++ ) {
        for ( int beta = 0; beta < childSize; beta++ ) {
            x = 0.0;
            for ( int k = 0; k < cubatureRuleRef->getNumberOfNodes(); k++ ) {
                Vector2Dd up;
                up = Vector2Dd(((double)(cubatureRuleRef->getU(k))), ((double)(cubatureRuleRef->getV(k))));
                up = upTransformRef->transformPoint(up);
                x += cubatureRuleRef->getWeight(k) * parentBasisRef->function[alpha](up.x(), up.y()) *
                     childBasisRef->function[beta](cubatureRuleRef->getU(k), cubatureRuleRef->getV(k));
            }
            filterRef[alpha][beta] = x;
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
GalerkinBasis::cmptRegFiltCoeff(
    GalerkinBasis *basisRef,
    const Matrix2x2 upTransformRef[],
    const CubatureRule *cubaRuleRef)
{
    for ( int sigma = 0; sigma < 4; sigma++ ) {
        computeFilterCoefficients(
            basisRef,
            basisRef->size,
            basisRef,
            basisRef->size,
            &upTransformRef[sigma],
            cubaRuleRef,
            basisRef->regularFilter[sigma]);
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
    const GalerkinElement *elementRef,
    const ColorRgb *parentCoefficientsRef,
    const GalerkinElement *childRef,
    ColorRgb *childCoefficientsRef,
    double epsilon)
{
    int sigma = ((unsigned char)(childRef->getChildNumber()));

    if ( elementRef->isCluster() ) {
        // Clusters have only irregular sub-elements and a constant
        // approximation is used on them
        ColorRgbMath::arrayClear(childCoefficientsRef, childRef->getBasisSize());
        childCoefficientsRef[0] = parentCoefficientsRef[0];
    } else {
        if ( sigma < 0 || sigma > 3 ) {
            Logger::reportMessage("GalerkinBasis", Logger::ERROR, "stochasticJacobiPush", "Not yet implemented for non-regular subdivision");
            ColorRgbMath::arrayClear(childCoefficientsRef, childRef->getBasisSize());
            childCoefficientsRef[0] = parentCoefficientsRef[0];
            return;
        }

        // Parent and child basis should be the same
        /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
        /// deleted here.
        const GalerkinBasis *basisRef = GalerkinBasis::basisForVertexCount(childRef->getFace().getNumberOfVertices());
        for ( int beta = 0; beta < childRef->getBasisSize(); beta++ ) {
            childCoefficientsRef[beta] = ColorRgb(0.0, 0.0, 0.0);
            for ( int alpha = 0; alpha < elementRef->getBasisSize(); alpha++ ) {
                double f = basisRef->regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon )
                    childCoefficientsRef[beta] = childCoefficientsRef[beta].addScaled(((double)(f)), parentCoefficientsRef[alpha]);
            }
        }
    }
}

/**
Converts the received radiance of a patch into exit
radiance, making a consistent hierarchical representation
*/
void
GalerkinBasis::pushPullRadiance(GalerkinElement *topRef, GalerkinState *galerkinStateRef, double epsilon) {
    ColorRgb bDown[GalerkinBasis::MAX_BASIS_SIZE];
    ColorRgb Bup[GalerkinBasis::MAX_BASIS_SIZE];
    ColorRgbMath::arrayClear(bDown, topRef->getBasisSize());
    pushPullRadianceRecursive(topRef, bDown, Bup, galerkinStateRef, epsilon);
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
    const GalerkinElement *elementRef,
    const ColorRgb *coefficientsRef,
    const double u,
    const double v)
{
    /// BORROW: result of `GalerkinBasis::basisForVertexCount`; valid in this function; never
    /// deleted here.
    const GalerkinBasis *basisRef = GalerkinBasis::basisForVertexCount(elementRef->getFace().getNumberOfVertices());

    double rad[3] = {0.0, 0.0, 0.0};
    if ( coefficientsRef == NULL ) {
        return ColorRgb(0.0, 0.0, 0.0);
    }

    for ( int i = 0; i < elementRef->getBasisSize(); i++ ) {
        double evaluatedTerm = ((double)(basisRef->function[i](u, v)));
        rad[0] += evaluatedTerm * coefficientsRef[i].getR();
        rad[1] += evaluatedTerm * coefficientsRef[i].getG();
        rad[2] += evaluatedTerm * coefficientsRef[i].getB();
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
