#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int CubatureRule::MAXIMUM_NODES;

CubatureRule::CubatureRule(): description(""), degree(0), numberOfNodes(0), nodeU(), nodeV(), nodeT(), weights() {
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
    description(description), degree(degree), numberOfNodes(0), nodeU(), nodeV(), nodeT(), weights()
{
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
    description = inDescription;
    degree = inDegree;
    numberOfNodes = 0;
    if ( inNumberOfNodes < 1 || inNumberOfNodes > MAXIMUM_NODES ) {
        Logger::reportMessage("CubatureRule", Logger::FATAL_ERROR, "CubatureRule",
            java::String::format("Number of nodes %d outside [1, %d]", inNumberOfNodes, MAXIMUM_NODES));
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
