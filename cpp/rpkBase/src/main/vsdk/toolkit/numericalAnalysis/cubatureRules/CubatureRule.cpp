#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

// Definitions of the constants, needed when they are bound to a reference (C++11)
constexpr int CubatureRule::MAXIMUM_NODES;

CubatureRule::CubatureRule(): description(""), degree(0), numberOfNodes(0), u(), v(), t(), w() {
}

/**
Copies the first numberOfNodes nodes and weights; the rule keeps no pointer
to the given arrays
*/
CubatureRule::CubatureRule(
    const char *description,
    int degree,
    int numberOfNodes,
    const double nodeU[],
    const double nodeV[],
    const double nodeT[],
    const double weights[]):
    description(description), degree(degree), numberOfNodes(0), u(), v(), t(), w()
{
    copyNodes(description, degree, numberOfNodes, nodeU, nodeV, nodeT, weights);
}

void
CubatureRule::setNodes(const RuleTable &rule) {
    copyNodes(rule.description, rule.degree, rule.numberOfNodes, rule.u, rule.v, rule.t, rule.w);
}

void
CubatureRule::copyNodes(
    const char *inDescription,
    int inDegree,
    int inNumberOfNodes,
    const double nodeU[],
    const double nodeV[],
    const double nodeT[],
    const double weights[])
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
        u[k] = nodeU[k];
        v[k] = nodeV[k];
        t[k] = nodeT[k];
        w[k] = weights[k];
    }
}
