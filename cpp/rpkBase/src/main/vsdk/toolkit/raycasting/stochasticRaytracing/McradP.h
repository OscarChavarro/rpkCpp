#ifndef __MCRAD_P__
#define __MCRAD_P__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Mcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Nondiff.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Coefficientsmcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"

class McradP final {
  public:
    static inline int numberOfVertices(const StochasticRadiosityElement *elem);

    static inline StochasticRadiosityElement *topLevelStochasticRadiosityElement(const Patch *patch);

    static inline ColorRgb *getTopLevelPatchRad(const Patch *patch);

    static inline ColorRgb *getTopLevelPatchUnShotRad(const Patch *patch);

    static inline ColorRgb *getTopLevelPatchReceivedRad(const Patch *patch);

    static inline StochasticRadiosityBasis *getTopLevelPatchBasis(const Patch *patch);
};

inline int
McradP::numberOfVertices(const StochasticRadiosityElement *elem) {
    return elem->patch->getNumberOfVertices();
}

inline StochasticRadiosityElement *
McradP::topLevelStochasticRadiosityElement(const Patch *patch) {
    return static_cast<StochasticRadiosityElement *>(
        ElementHierarchyState::activeState().getRadianceElements()->get(patch->getFaceIndex()));
}

inline ColorRgb *
McradP::getTopLevelPatchRad(const Patch *patch) {
    return topLevelStochasticRadiosityElement(patch)->getRadiance();
}

inline ColorRgb *
McradP::getTopLevelPatchUnShotRad(const Patch *patch) {
    return topLevelStochasticRadiosityElement(patch)->getUnShotRadiance();
}

inline ColorRgb *
McradP::getTopLevelPatchReceivedRad(const Patch *patch) {
    return topLevelStochasticRadiosityElement(patch)->getReceivedRadiance();
}

inline StochasticRadiosityBasis *
McradP::getTopLevelPatchBasis(const Patch *patch) {
    return topLevelStochasticRadiosityElement(patch)->basis;
}

#endif
