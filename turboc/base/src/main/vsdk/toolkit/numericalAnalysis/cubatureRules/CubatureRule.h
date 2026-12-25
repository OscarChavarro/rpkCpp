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

#ifndef __CUBATURE_RULE__
#define __CUBATURE_RULE__

#include "vsdk/toolkit/common/VSDK.h"

/**
An immutable cubature rule: a set of nodes and weights that approximates the
mean value of a function over a domain as sum over k of w_k f(node_k)
[STRO1971], [COOL1993]. Weights are normalized to sum 1 (mean value, not
integral), as [BEKA1996] uses them for the Galerkin coupling coefficients.
Nodes are (u, v) on 2D domains (t = 0) and (u, v, t) on 3D domains.

The degree is the degree of exactness: the rule integrates exactly every
polynomial of total degree up to it.
*/
class CubatureRule {
  protected:
    // Largest number of nodes of any rule
    enum { MAXIMUM_NODES = 20 };

    // Nodes and weights of one tabulated rule, in the order of the public
    // constructor. Subclasses keep their tables as private static constants
    // C++ port note: the table refers to the arrays given to its constructor
    // (numberOfNodes values each) instead of holding copies, so that the
    // values take the near data segment of Turbo C++ 3.0 (64 KB) only once
    class RuleTable {
      private:
        /// BORROW: string constant; never deleted.
        const char *descriptionRef;
        int degree;
        int numberOfNodes;
        /// BORROW: static table of the rule; never deleted.
        const double *nodeURef;
        /// BORROW: static table of the rule; never deleted.
        const double *nodeVRef;
        /// BORROW: static table of the rule; never deleted.
        const double *nodeTRef;
        /// BORROW: static table of the rule; never deleted.
        const double *weightsRef;

      public:
        /// BORROW: `descriptionRef`: string constant; never deleted here.
        /// BORROW: `inNodeURef`: kept in attribute `nodeURef` (see its owner); never deleted here.
        /// BORROW: `inNodeVRef`: kept in attribute `nodeVRef` (see its owner); never deleted here.
        /// BORROW: `inNodeTRef`: kept in attribute `nodeTRef` (see its owner); never deleted here.
        /// BORROW: `inWeightsRef`: kept in attribute `weightsRef` (see its owner); never deleted
        /// here.
        RuleTable(
            const char *descriptionRef,
            int degree,
            int numberOfNodes,
            const double inNodeURef[],
            const double inNodeVRef[],
            const double inNodeTRef[],
            const double inWeightsRef[]);

        /// BORROW (return): string constant; never deleted here.
        const char *getDescription() const { return descriptionRef; }
        int getDegree() const { return degree; }
        int getNumberOfNodes() const { return numberOfNodes; }
        /// BORROW (return): attribute `nodeURef`; never deleted by the caller.
        const double *getNodeU() const { return nodeURef; }
        /// BORROW (return): attribute `nodeVRef`; never deleted by the caller.
        const double *getNodeV() const { return nodeVRef; }
        /// BORROW (return): attribute `nodeTRef`; never deleted by the caller.
        const double *getNodeT() const { return nodeTRef; }
        /// BORROW (return): attribute `weightsRef`; never deleted by the caller.
        const double *getWeights() const { return weightsRef; }
        double getU(int k) const { return nodeURef[k]; }
        double getV(int k) const { return nodeVRef[k]; }
        double getT(int k) const { return nodeTRef[k]; }
        double getWeight(int k) const { return weightsRef[k]; }
    };

    /** Rule with no nodes, for subclasses that call setNodes in their constructor */
    CubatureRule();

    /** Copies the nodes and weights of rule. Called once, by subclass constructors */
    void setNodes(const RuleTable &rule);

  public:
    /// BORROW: `descriptionRef`: string constant; never deleted here.
    /// BORROW: `inNodeURef`, `inNodeVRef`, `inNodeTRef`, `inWeightsRef`: valid during the call;
    /// never deleted here.
    CubatureRule(
        const char *descriptionRef,
        int degree,
        int numberOfNodes,
        const double inNodeURef[],
        const double inNodeVRef[],
        const double inNodeTRef[],
        const double inWeightsRef[]);

    /// BORROW (return): string constant; never deleted here.
    const char *getDescription() const;
    int getDegree() const;
    int getNumberOfNodes() const;
    double getU(int k) const;
    double getV(int k) const;
    double getT(int k) const;
    double getWeight(int k) const;

    /** Largest number of nodes a rule may have */
    int getMaximumNumberOfNodes() const;

  private:
    /// BORROW: string constant; never deleted.
    const char *descriptionRef;
    int degree;
    int numberOfNodes;
    double nodeU[MAXIMUM_NODES];
    double nodeV[MAXIMUM_NODES];
    double nodeT[MAXIMUM_NODES];
    double weights[MAXIMUM_NODES];

    /// BORROW: `inDescriptionRef`: string constant; never deleted here.
    /// BORROW: `inNodeURef`, `inNodeVRef`, `inNodeTRef`, `inWeightsRef`: valid during the call;
    /// never deleted here.
    void copyNodes(
        const char *inDescriptionRef,
        int inDegree,
        int inNumberOfNodes,
        const double inNodeURef[],
        const double inNodeVRef[],
        const double inNodeTRef[],
        const double inWeightsRef[]);
};

inline const char *
CubatureRule::getDescription() const {
    return descriptionRef;
}

inline int
CubatureRule::getDegree() const {
    return degree;
}

inline int
CubatureRule::getNumberOfNodes() const {
    return numberOfNodes;
}

inline double
CubatureRule::getU(int k) const {
    return nodeU[k];
}

inline double
CubatureRule::getV(int k) const {
    return nodeV[k];
}

inline double
CubatureRule::getT(int k) const {
    return nodeT[k];
}

inline double
CubatureRule::getWeight(int k) const {
    return weights[k];
}

inline int
CubatureRule::getMaximumNumberOfNodes() const {
    return MAXIMUM_NODES;
}

#endif
