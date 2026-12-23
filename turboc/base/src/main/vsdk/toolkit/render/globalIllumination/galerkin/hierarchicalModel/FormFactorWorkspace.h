#ifndef __FORM_FACTOR_WORKSPACE__
#define __FORM_FACTOR_WORKSPACE__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/statistics/RenderRayStatistics.h"
#include "vsdk/toolkit/numericalAnalysis/cubatureRules/CubatureRule.h"

class GalerkinElement;

/**
Scratch of the area to area form factor computation. Very often the source or
receiver element is the same as in the previous computation, so the cubature
rules, nodes and kernel values of the last element pair are kept here and
reused.

Workspace: mutable, owned by the solver and passed explicitly to
FormFactorStrategy.
It also tells where the shadow rays are counted (the global statistics).

Turbo C++ port note: the cpp port's parallel Jacobi workers count their
shadow rays apart and keep their "nodes too close" warnings for a later
report in the serial order (setDeferredNodesTooClose, deferNodesTooClose);
this serial port has no workers, so that part is left out and the warning is
always reported at once.
*/
class FormFactorWorkspace {
  public:
    // Capacity of the per-node arrays: the largest number of nodes of a
    // cubature rule the solver may use (GalerkinState checks its rules)
    static const int MAXIMUM_CUBATURE_NODES = 20;

  private:
    const GalerkinElement *lastReceiver;
    const GalerkinElement *lastSource;
    const CubatureRule *receiverCubatureRule;
    const CubatureRule *sourceCubatureRule;
    Vector3Dd receiverNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    Vector3Dd sourceNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    double kernel[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    double maximumKernelValue;
    unsigned visibilityCount; // Number of rays that "pass" occluders
    RenderRayStatistics *shadowStatistics; // Not owned

    // Not copyable: declared, not defined
    FormFactorWorkspace(const FormFactorWorkspace &);
    FormFactorWorkspace &operator=(const FormFactorWorkspace &);

  public:
    explicit FormFactorWorkspace(RenderRayStatistics *inShadowStatistics);

    inline const GalerkinElement *getLastReceiver() const;
    inline const GalerkinElement *getLastSource() const;
    inline void setLastPair(const GalerkinElement *receiver, const GalerkinElement *source);

    inline const CubatureRule *getReceiverCubatureRule() const;
    inline const CubatureRule *getSourceCubatureRule() const;
    inline void setReceiverCubatureRule(const CubatureRule *rule);
    inline void setSourceCubatureRule(const CubatureRule *rule);
    inline Vector3Dd *getReceiverNodes();
    inline Vector3Dd *getSourceNodes();

    inline double (*getKernel())[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    inline double getMaximumKernelValue() const;
    inline void setMaximumKernelValue(double value);
    inline unsigned getVisibilityCount() const;
    inline void setVisibilityCount(unsigned value);
    inline RenderRayStatistics *getShadowStatistics() const;
};

inline const GalerkinElement *
FormFactorWorkspace::getLastReceiver() const {
    return lastReceiver;
}

inline const GalerkinElement *
FormFactorWorkspace::getLastSource() const {
    return lastSource;
}

inline void
FormFactorWorkspace::setLastPair(const GalerkinElement *receiver, const GalerkinElement *source) {
    lastReceiver = receiver;
    lastSource = source;
}

inline const CubatureRule *
FormFactorWorkspace::getReceiverCubatureRule() const {
    return receiverCubatureRule;
}

inline const CubatureRule *
FormFactorWorkspace::getSourceCubatureRule() const {
    return sourceCubatureRule;
}

inline void
FormFactorWorkspace::setReceiverCubatureRule(const CubatureRule *rule) {
    receiverCubatureRule = rule;
}

inline void
FormFactorWorkspace::setSourceCubatureRule(const CubatureRule *rule) {
    sourceCubatureRule = rule;
}

inline Vector3Dd *
FormFactorWorkspace::getReceiverNodes() {
    return receiverNodes;
}

inline Vector3Dd *
FormFactorWorkspace::getSourceNodes() {
    return sourceNodes;
}

inline double (*FormFactorWorkspace::getKernel())[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES] {
    return kernel;
}

inline double
FormFactorWorkspace::getMaximumKernelValue() const {
    return maximumKernelValue;
}

inline void
FormFactorWorkspace::setMaximumKernelValue(const double value) {
    maximumKernelValue = value;
}

inline unsigned
FormFactorWorkspace::getVisibilityCount() const {
    return visibilityCount;
}

inline void
FormFactorWorkspace::setVisibilityCount(const unsigned value) {
    visibilityCount = value;
}

inline RenderRayStatistics *
FormFactorWorkspace::getShadowStatistics() const {
    return shadowStatistics;
}

#endif
