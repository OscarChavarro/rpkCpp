//= References:                                                             =
//= [STRO1971] Stroud, Arthur H. "Approximate Calculation of Multiple       =
//=     Integrals". Prentice-Hall, 1971.                                    =
//= [COOL1993] Cools, Ronald and Rabinowitz, Philip. "Monomial cubature     =
//=     rules since Stroud: a compilation". Journal of Computational and    =
//=     Applied Mathematics 48(3), 1993, pp. 309-326.                       =
//= [BEKA1996] Bekaert, Philippe and Willems, Yves D. "Error Control for    =
//=     Radiosity". 7th Eurographics Workshop on Rendering, Porto, June     =
//=     1996.                                                               =
//=     PDF: doc/references/[BEKA1996]_*.pdf                                =

package vsdk.toolkit.numericalAnalysis.cubatureRules;

import vsdk.toolkit.common.logging.Logger;

/**
An immutable cubature rule: a set of nodes and weights that approximates the
mean value of a function over a domain as sum over k of w_k f(node_k)
[STRO1971], [COOL1993]. Weights are normalized to sum 1 (mean value, not
integral), as [BEKA1996] uses them for the Galerkin coupling coefficients.
Nodes are (u, v) on 2D domains (t = 0) and (u, v, t) on 3D domains.

The degree is the degree of exactness: the rule integrates exactly every
polynomial of total degree up to it.

The node coordinates and weights are stored in nodeU, nodeV, nodeT and
weights, after the attribute naming rules of
doc/attributesGettersAndSettersNames.md.
*/
public class CubatureRule
{
    // Largest number of nodes of any rule
    private static final int MAXIMUM_NODES = 20;

    /**
    Nodes and weights of one tabulated rule, in the order of the public
    constructor. Subclasses keep their tables as private static constants
    */
    protected static final class RuleTable
    {
        private final String description;
        private final int degree;
        private final int numberOfNodes;
        private final double[] nodeU;
        private final double[] nodeV;
        private final double[] nodeT;
        private final double[] weights;

        /** Keeps the given arrays: they must not be changed afterwards */
        RuleTable(
            String description,
            int degree,
            int numberOfNodes,
            double[] nodeU,
            double[] nodeV,
            double[] nodeT,
            double[] weights)
        {
            this.description = description;
            this.degree = degree;
            this.numberOfNodes = numberOfNodes;
            this.nodeU = nodeU;
            this.nodeV = nodeV;
            this.nodeT = nodeT;
            this.weights = weights;
        }

        String getDescription()
        {
            return description;
        }

        int getDegree()
        {
            return degree;
        }

        int getNumberOfNodes()
        {
            return numberOfNodes;
        }

        double getU(int k)
        {
            return nodeU[k];
        }

        double getV(int k)
        {
            return nodeV[k];
        }

        double getT(int k)
        {
            return nodeT[k];
        }

        double getWeight(int k)
        {
            return weights[k];
        }
    }

    private String description;
    private int degree;
    private int numberOfNodes;
    private final double[] nodeU = new double[MAXIMUM_NODES];
    private final double[] nodeV = new double[MAXIMUM_NODES];
    private final double[] nodeT = new double[MAXIMUM_NODES];
    private final double[] weights = new double[MAXIMUM_NODES];

    /** Rule with no nodes, for subclasses that call setNodes in their constructor */
    protected CubatureRule()
    {
        description = "";
        degree = 0;
        numberOfNodes = 0;
    }

    /**
    Copies the first numberOfNodes nodes and weights; the rule keeps no
    reference to the given arrays
    */
    public CubatureRule(
        String description,
        int degree,
        int numberOfNodes,
        double[] nodeU,
        double[] nodeV,
        double[] nodeT,
        double[] weights)
    {
        this.description = description;
        this.degree = degree;
        this.numberOfNodes = 0;
        copyNodes(description, degree, numberOfNodes, nodeU, nodeV, nodeT, weights);
    }

    /** Copies the nodes and weights of rule. Called once, by subclass constructors */
    protected final void setNodes(RuleTable rule)
    {
        copyNodes(rule.description, rule.degree, rule.numberOfNodes, rule.nodeU, rule.nodeV, rule.nodeT,
            rule.weights);
    }

    private void copyNodes(
        String inDescription,
        int inDegree,
        int inNumberOfNodes,
        double[] inNodeU,
        double[] inNodeV,
        double[] inNodeT,
        double[] inWeights)
    {
        description = inDescription;
        degree = inDegree;
        numberOfNodes = 0;
        if ( inNumberOfNodes < 1 || inNumberOfNodes > MAXIMUM_NODES ) {
            Logger.reportMessage(this, Logger.FATAL_ERROR, "CubatureRule",
                String.format("Number of nodes %d outside [1, %d]", inNumberOfNodes, MAXIMUM_NODES));
            return;
        }
        numberOfNodes = inNumberOfNodes;
        for ( int k = 0; k < numberOfNodes; k++ ) {
            nodeU[k] = inNodeU[k];
            nodeV[k] = inNodeV[k];
            nodeT[k] = inNodeT[k];
            weights[k] = inWeights[k];
        }
    }

    public String getDescription()
    {
        return description;
    }

    public int getDegree()
    {
        return degree;
    }

    public int getNumberOfNodes()
    {
        return numberOfNodes;
    }

    public double getU(int k)
    {
        return nodeU[k];
    }

    public double getV(int k)
    {
        return nodeV[k];
    }

    public double getT(int k)
    {
        return nodeT[k];
    }

    public double getWeight(int k)
    {
        return weights[k];
    }

    /** Largest number of nodes a rule may have */
    public int getMaximumNumberOfNodes()
    {
        return MAXIMUM_NODES;
    }
}
