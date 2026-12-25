#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

CubatureRule::RuleTable::RuleTable(
    const char *descriptionRef,
    int degree,
    int numberOfNodes,
    const double inNodeURef[],
    const double inNodeVRef[],
    const double inNodeTRef[],
    const double inWeightsRef[]):
    descriptionRef(descriptionRef), degree(degree), numberOfNodes(numberOfNodes),
    nodeURef(inNodeURef), nodeVRef(inNodeVRef), nodeTRef(inNodeTRef), weightsRef(inWeightsRef)
{
}

/**
C++ port note: the arrays are zeroed in the bodies of the constructors, as
legacy compilers do not value-initialize arrays in a member initializer list
(`nodeU()`)
*/
CubatureRule::CubatureRule(): descriptionRef(""), degree(0), numberOfNodes(0) {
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
    const char *descriptionRef,
    int degree,
    int numberOfNodes,
    const double inNodeURef[],
    const double inNodeVRef[],
    const double inNodeTRef[],
    const double inWeightsRef[]):
    descriptionRef(descriptionRef), degree(degree), numberOfNodes(0)
{
    int k;
    for ( k = 0; k < MAXIMUM_NODES; k++ ) {
        nodeU[k] = 0.0;
        nodeV[k] = 0.0;
        nodeT[k] = 0.0;
        weights[k] = 0.0;
    }
    copyNodes(descriptionRef, degree, numberOfNodes, inNodeURef, inNodeVRef, inNodeTRef, inWeightsRef);
}

void
CubatureRule::setNodes(const RuleTable &rule) {
    copyNodes(rule.getDescription(), rule.getDegree(), rule.getNumberOfNodes(),
        rule.getNodeU(), rule.getNodeV(), rule.getNodeT(), rule.getWeights());
}

void
CubatureRule::copyNodes(
    const char *inDescriptionRef,
    int inDegree,
    int inNumberOfNodes,
    const double inNodeURef[],
    const double inNodeVRef[],
    const double inNodeTRef[],
    const double inWeightsRef[])
{
    int k;

    descriptionRef = inDescriptionRef;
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
        nodeU[k] = inNodeURef[k];
        nodeV[k] = inNodeVRef[k];
        nodeT[k] = inNodeTRef[k];
        weights[k] = inWeightsRef[k];
    }
}
