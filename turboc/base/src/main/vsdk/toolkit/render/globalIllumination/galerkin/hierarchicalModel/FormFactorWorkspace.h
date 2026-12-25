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
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *lastReceiverRef;
    /// ARENA: element of the `GalerkinElementTable` of the state; deleted with its tree by the
    /// solver.
    const GalerkinElement *lastSourceRef;
    /// BORROW: cubature rule of the state; outlives this workspace; never deleted here.
    const CubatureRule *receiverCubatureRuleRef;
    /// BORROW: cubature rule of the state; outlives this workspace; never deleted here.
    const CubatureRule *sourceCubatureRuleRef;
    Vector3Dd receiverNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    Vector3Dd sourceNodes[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    double kernel[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES][FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    double maximumKernelValue;
    unsigned visibilityCount; // Number of rays that "pass" occluders
    /// BORROW: counters of the state or of a worker; must outlive this workspace; never deleted
    /// here.
    RenderRayStatistics *shadowStatisticsRef; // Not owned

    // Not copyable: declared, not defined
    FormFactorWorkspace(const FormFactorWorkspace &);
    FormFactorWorkspace &operator=(const FormFactorWorkspace &);

  public:
    /// BORROW: `inShadowStatisticsRef`: kept in attribute `shadowStatisticsRef` (see its owner);
    /// never deleted here.
    explicit FormFactorWorkspace(RenderRayStatistics *inShadowStatisticsRef);

    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    inline const GalerkinElement *getLastReceiver() const;
    /// ARENA (return): element of the `GalerkinElementTable` of the state; deleted with its tree by
    /// the solver.
    inline const GalerkinElement *getLastSource() const;
    /// ARENA: `receiverRef`, `sourceRef`: element of the `GalerkinElementTable` of the state;
    /// deleted with its tree by the solver.
    inline void setLastPair(const GalerkinElement *receiverRef, const GalerkinElement *sourceRef);

    /// BORROW (return): attribute `receiverCubatureRuleRef`; never deleted by the caller.
    inline const CubatureRule *getReceiverCubatureRule() const;
    /// BORROW (return): attribute `sourceCubatureRuleRef`; never deleted by the caller.
    inline const CubatureRule *getSourceCubatureRule() const;
    /// BORROW: `ruleRef`: kept in attribute `receiverCubatureRuleRef` (see its owner); never
    /// deleted here.
    inline void setReceiverCubatureRule(const CubatureRule *ruleRef);
    /// BORROW: `ruleRef`: kept in attribute `sourceCubatureRuleRef` (see its owner); never deleted
    /// here.
    inline void setSourceCubatureRule(const CubatureRule *ruleRef);
    /// BORROW (return): array `receiverNodes`; never deleted by the caller.
    inline Vector3Dd *getReceiverNodes();
    /// BORROW (return): array `sourceNodes`; never deleted by the caller.
    inline Vector3Dd *getSourceNodes();

    /// BORROW (return): array `kernel`; never deleted by the caller.
    inline double (*getKernel())[FormFactorWorkspace::MAXIMUM_CUBATURE_NODES];
    inline double getMaximumKernelValue() const;
    inline void setMaximumKernelValue(double value);
    inline unsigned getVisibilityCount() const;
    inline void setVisibilityCount(unsigned value);
    /// BORROW (return): attribute `shadowStatisticsRef`; never deleted by the caller.
    inline RenderRayStatistics *getShadowStatistics() const;
};

inline const GalerkinElement *
FormFactorWorkspace::getLastReceiver() const {
    return lastReceiverRef;
}

inline const GalerkinElement *
FormFactorWorkspace::getLastSource() const {
    return lastSourceRef;
}

inline void
FormFactorWorkspace::setLastPair(const GalerkinElement *receiverRef, const GalerkinElement *sourceRef) {
    lastReceiverRef = receiverRef;
    lastSourceRef = sourceRef;
}

inline const CubatureRule *
FormFactorWorkspace::getReceiverCubatureRule() const {
    return receiverCubatureRuleRef;
}

inline const CubatureRule *
FormFactorWorkspace::getSourceCubatureRule() const {
    return sourceCubatureRuleRef;
}

inline void
FormFactorWorkspace::setReceiverCubatureRule(const CubatureRule *ruleRef) {
    receiverCubatureRuleRef = ruleRef;
}

inline void
FormFactorWorkspace::setSourceCubatureRule(const CubatureRule *ruleRef) {
    sourceCubatureRuleRef = ruleRef;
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
    return shadowStatisticsRef;
}

#endif
