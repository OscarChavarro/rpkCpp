/**
Higher order approximations for Galerkin radiosity
*/

package vsdk.toolkit.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.ColorRgbCell;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.common.linealAlgebra.Matrix2x2;
import vsdk.toolkit.common.linealAlgebra.Vector2Dd;
import vsdk.toolkit.numericalAnalysis.cubatureRules.CubatureRule;
import vsdk.toolkit.galerkin.configuration.GalerkinIterationMethod;

/**
All bases are orthonormal on their standard domain
*/
public class GalerkinBasis {
    public static final int MAX_BASIS_SIZE = 10;

    public interface BasisFunction {
        double evaluate(double u, double v);
    }

    public String description; // For debugging
    public int size; // Number of basis functions

    // function[alpha](u,v) evaluates phi_\alpha at (u, v)
    public BasisFunction[] function = new BasisFunction[MAX_BASIS_SIZE];

    // Push-pull filter coefficients for regular subdivision.
    // regular_filter[sigma][alpha][beta] is the filter coefficient
    // relating basis function alpha on the parent element with
    // basis function beta on the regular sub-element with index
    // sigma. See PushRadiance() and PullRadiance() in basis.c
    public double[][][] regularFilter = new double[4][MAX_BASIS_SIZE][MAX_BASIS_SIZE];

    public static ColorRgb radianceAtPoint(
        GalerkinElement element,
        ColorRgbCell[] coefficients,
        double u,
        double v)
    {
        GalerkinBasis basis = GalerkinBasis.basisForVertexCount(element.getPatch().getNumberOfVertices());

        double radR = 0.0;
        double radG = 0.0;
        double radB = 0.0;
        if ( coefficients == null ) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }

        for ( int i = 0; i < element.getBasisSize(); i++ ) {
            double evaluatedTerm = (double)basis.function[i].evaluate(u, v);
            radR += evaluatedTerm * coefficients[i].getR();
            radG += evaluatedTerm * coefficients[i].getG();
            radB += evaluatedTerm * coefficients[i].getB();
        }
        return new ColorRgb(radR, radG, radB);
    }

    public static void push(
        GalerkinElement element,
        ColorRgbCell[] parentCoefficients,
        GalerkinElement child,
        ColorRgbCell[] childCoefficients,
        double epsilon)
    {
        int sigma = child.getChildNumber() & 0xFF;

        if ( element.isCluster() ) {
            // Clusters have only irregular sub-elements and a constant
            // approximation is used on them
            ColorRgbMath.arrayClear(childCoefficients, child.getBasisSize());
            childCoefficients[0].set(parentCoefficients[0]);
            return;
        }

        if ( sigma < 0 || sigma > 3 ) {
            Logger.reportMessage(null, Logger.ERROR, "stochasticJacobiPush", "Not yet implemented for non-regular subdivision");
            ColorRgbMath.arrayClear(childCoefficients, child.getBasisSize());
            childCoefficients[0].set(parentCoefficients[0]);
            return;
        }

        // Parent and child basis should be the same
        GalerkinBasis basis = GalerkinBasis.basisForVertexCount(child.getPatch().getNumberOfVertices());
        for ( int beta = 0; beta < child.getBasisSize(); beta++ ) {
            childCoefficients[beta].clear();
            for ( int alpha = 0; alpha < element.getBasisSize(); alpha++ ) {
                double f = basis.regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon ) {
                    childCoefficients[beta].set(childCoefficients[beta].addScaled((double)f, parentCoefficients[alpha]));
                }
            }
        }
    }

    public static void pushPullRadiance(GalerkinElement top, GalerkinState galerkinState, double epsilon) {
        ColorRgbCell[] bdown = ColorRgbCell.newArray(MAX_BASIS_SIZE);
        ColorRgbCell[] bup = ColorRgbCell.newArray(MAX_BASIS_SIZE);
        ColorRgbMath.arrayClear(bdown, top.getBasisSize());
        pushPullRadianceRecursive(top, bdown, bup, galerkinState, epsilon);
    }

    public static void computeRegularFilterCoefficients(
        GalerkinBasis basis,
        Matrix2x2[] upTransform,
        CubatureRule cubaRule)
    {
        for ( int sigma = 0; sigma < 4; sigma++ ) {
            computeFilterCoefficients(
                basis,
                basis.size,
                basis,
                basis.size,
                upTransform[sigma],
                cubaRule,
                basis.regularFilter[sigma]);
        }
    }

    public static GalerkinBasis basisForVertexCount(int numberOfVertices) {
        if ( numberOfVertices == 3 ) {
            return BasisTriGalerkin.instance();
        }
        return BasisQuadGalerkin.instance();
    }

    public static GalerkinBasis mutableBasisForVertexCount(int numberOfVertices) {
        return basisForVertexCount(numberOfVertices);
    }

    private static void pull(
        GalerkinElement parent,
        ColorRgbCell[] parentCoefficients,
        GalerkinElement child,
        ColorRgbCell[] childCoefficients,
        double epsilon)
    {
        int sigma = child.getChildNumber() & 0xFF;

        if ( parent.isCluster() ) {
            // Clusters only have irregular sub-elements and a constant
            // radiance approximation is used on them
            ColorRgbMath.arrayClear(parentCoefficients, parent.getBasisSize());
            parentCoefficients[0].set(childCoefficients[0].multiply(child.getArea() / parent.getArea()));
            return;
        }

        if ( sigma < 0 || sigma > 3 ) {
            Logger.reportMessage(null, Logger.ERROR, "stochasticJacobiPull", "Not yet implemented for non-regular subdivision");
            ColorRgbMath.arrayClear(parentCoefficients, parent.getBasisSize());
            parentCoefficients[0].set(childCoefficients[0]);
            return;
        }

        // Parent and child basis should be the same
        GalerkinBasis basis = GalerkinBasis.basisForVertexCount(child.getPatch().getNumberOfVertices());
        for ( int alpha = 0; alpha < parent.getBasisSize(); alpha++ ) {
            parentCoefficients[alpha].clear();
            for ( int beta = 0; beta < child.getBasisSize(); beta++ ) {
                double f = basis.regularFilter[sigma][alpha][beta];
                if ( f < -epsilon || f > epsilon ) {
                    parentCoefficients[alpha].set(parentCoefficients[alpha].addScaled((double)f, childCoefficients[beta]));
                }
            }
            parentCoefficients[alpha].set(parentCoefficients[alpha].multiply(0.25));
        }
    }

    private static void pushPullRadianceRecursive(
        GalerkinElement element,
        ColorRgbCell[] bdown,
        ColorRgbCell[] bup,
        GalerkinState galerkinState,
        double epsilon)
    {
        // Re-normalize the received radiance at this level and add to Bdown
        for ( int i = 0; i < element.getBasisSize(); i++ ) {
            bdown[i].set(bdown[i].addScaled(1.0 / element.getArea(), element.getReceivedRadiance()[i]));
            element.getReceivedRadiance()[i].clear();
        }

        ColorRgbMath.arrayClear(bup, element.getBasisSize());

        if ( element.getRegularSubElements() == null && element.getIrregularSubElements() == null ) {
            // Leaf-element, multiply with reflectivity at the lowest level
            ColorRgb rho = element.getGalerkinState().topLevelElement(element.getPatch()).getRd().toColorRgb();
            for ( int i = 0; i < element.getBasisSize(); i++ ) {
                bup[i].set(rho.multiply(bdown[i].toColorRgb()));
            }

            if ( galerkinState.isJacobi()
                || galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ) {
                // Add self-emitted radiance. Bup is a new approximation of the total radiance
                // add this leaf element
                ColorRgb Ed = element.getGalerkinState().topLevelElement(element.getPatch()).getEd().toColorRgb();
                bup[0].set(bup[0].add(Ed));
            }
        }

        if ( element.getRegularSubElements() != null ) {
            // Regularly subdivided surface element
            for ( int i = 0; i < 4; i++ ) {
                GalerkinElement child = (GalerkinElement)element.getRegularSubElements()[i];
                ColorRgbCell[] btmp = freshColorArray();
                ColorRgbCell[] bdown2 = freshColorArray();
                ColorRgbCell[] bup2 = freshColorArray();

                // 1. Push B-down to the i-th sub-element
                push(element, bdown, child, bdown2, epsilon);

                // 2. Recursive call the push-pull for the sub-element
                pushPullRadianceRecursive(child, bdown2, btmp, galerkinState, epsilon);

                // 3. Pull the radiance of the sub-element up to this level again
                pull(element, bup2, child, btmp, epsilon);

                // 4. Add to Bup
                ColorRgbMath.arrayAdd(bup, bup2, element.getBasisSize());
            }
        }

        if ( element.getIrregularSubElements() != null ) {
            // A cluster or irregularly subdivided surface element
            for ( int i = 0; element.getIrregularSubElements() != null && i < element.getIrregularSubElements().size(); i++ ) {
                GalerkinElement subElement = (GalerkinElement)element.getIrregularSubElements().get(i);
                ColorRgbCell[] btmp = freshColorArray();
                ColorRgbCell[] bdown2 = freshColorArray();
                ColorRgbCell[] bup2 = freshColorArray();

                // 1. Push Bdown to the sub-element if a cluster (don't push to irregular
                // surface sub-elements)
                if ( element.isCluster() ) {
                    push(element, bdown, subElement, bdown2, epsilon);
                }
                else {
                    ColorRgbMath.arrayClear(bdown2, element.getBasisSize());
                }

                // 2. Recursive call the push-pull for the sub-element
                pushPullRadianceRecursive(subElement, bdown2, btmp, galerkinState, epsilon);

                // 3. Pull the radiance of the sub-element up to this level again
                pull(element, bup2, subElement, btmp, epsilon);

                // 4. Add to Bup
                ColorRgbMath.arrayAdd(bup, bup2, element.getBasisSize());
            }
        }

        if ( galerkinState.isJacobi()
            || galerkinState.galerkinIterationMethod == GalerkinIterationMethod.GAUSS_SEIDEL ) {
            // Gathering method: Bup is new approximation of the total radiance at this level of detail
            ColorRgbMath.arrayCopy(element.getRadiance(), bup, element.getBasisSize());
        }
        else {
            // Shooting: add Bup to the total and un-shot radiance at this level
            ColorRgbMath.arrayAdd(element.getRadiance(), bup, element.getBasisSize());
            ColorRgbMath.arrayAdd(element.getUnShotRadiance(), bup, element.getBasisSize());
        }
    }

    private static void computeFilterCoefficients(
        GalerkinBasis parentBasis,
        int parentSize,
        GalerkinBasis childBasis,
        int childSize,
        Matrix2x2 upTransform,
        CubatureRule cubatureRule,
        double[][] filter)
    {
        for ( int alpha = 0; alpha < parentSize; alpha++ ) {
            for ( int beta = 0; beta < childSize; beta++ ) {
                double x = 0.0;
                for ( int k = 0; k < cubatureRule.getNumberOfNodes(); k++ ) {
                    Vector2Dd up = new Vector2Dd((double)cubatureRule.getU(k), (double)cubatureRule.getV(k));
                    up = upTransform.transformPoint(up);
                    x += cubatureRule.getWeight(k)
                        * parentBasis.function[alpha].evaluate(up.x(), up.y())
                        * childBasis.function[beta].evaluate(cubatureRule.getU(k), cubatureRule.getV(k));
                }
                filter[alpha][beta] = x;
            }
        }
    }

    private static ColorRgbCell[] freshColorArray() {
        return ColorRgbCell.newArray(MAX_BASIS_SIZE);
    }
}
