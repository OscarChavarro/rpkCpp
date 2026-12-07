#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

/**
C++ port note: the arrays are zeroed in the bodies of the constructors, as
legacy compilers do not value-initialize arrays in a member initializer list
(`nodeU()`)
*/
CubatureRule::CubatureRule(): description(""), degree(0), numberOfNodes(0) {
    int k;
    for ( k = 0; k < MAXIMUM_NODES; k++ ) {
        nodeU[k] = 0.0;
        nodeV[k] = 0.0;
        nodeT[k] = 0.0;
        weights[k] = 0.0;
    }
}

/**
Copies the first numberOfNodes nodes and weights; the rule keeps no pointer
to the given arrays
*/
CubatureRule::CubatureRule(
    const char *description,
    int degree,
    int numberOfNodes,
    const double inNodeU[],
    const double inNodeV[],
    const double inNodeT[],
    const double inWeights[]):
    description(description), degree(degree), numberOfNodes(0)
{
    int k;
    for ( k = 0; k < MAXIMUM_NODES; k++ ) {
        nodeU[k] = 0.0;
        nodeV[k] = 0.0;
        nodeT[k] = 0.0;
        weights[k] = 0.0;
    }
    copyNodes(description, degree, numberOfNodes, inNodeU, inNodeV, inNodeT, inWeights);
}

void
CubatureRule::setNodes(const RuleTable &rule) {
    copyNodes(rule.description, rule.degree, rule.numberOfNodes, rule.nodeU, rule.nodeV, rule.nodeT, rule.weights);
}

void
CubatureRule::copyNodes(
    const char *inDescription,
    int inDegree,
    int inNumberOfNodes,
    const double inNodeU[],
    const double inNodeV[],
    const double inNodeT[],
    const double inWeights[])
{
    int k;

    description = inDescription;
    degree = inDegree;
    numberOfNodes = 0;
    if ( inNumberOfNodes < 1 || inNumberOfNodes > MAXIMUM_NODES ) {
        Logger::reportMessage("CubatureRule", Logger::FATAL_ERROR, "CubatureRule",
            String("Number of nodes ") + String::valueOf(inNumberOfNodes) + " outside [1, " +
            String::valueOf((int)MAXIMUM_NODES) + "]");
        return;
    }
    numberOfNodes = inNumberOfNodes;
    for ( k = 0; k < numberOfNodes; k++ ) {
        nodeU[k] = inNodeU[k];
        nodeV[k] = inNodeV[k];
        nodeT[k] = inNodeT[k];
        weights[k] = inWeights[k];
    }
}
