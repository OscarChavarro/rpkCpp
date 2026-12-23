#ifndef __MCRAD_P__
#define __MCRAD_P__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Mcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Nondiff.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Coefficientsmcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"

class McradP{
  public:
    static int numberOfVertices(const StochasticRadiosityElement *elem);

    static StochasticRadiosityElement *topLvlStochRadElem(const Patch *patch);

    static ColorRgbMutable *getTopLevelPatchRad(const Patch *patch);

    static ColorRgbMutable *getTopLevelPatchUnShotRad(const Patch *patch);

    static ColorRgbMutable *getTopLevelPatchReceivedRad(const Patch *patch);

    static StochasticRadiosityBasis *getTopLevelPatchBasis(const Patch *patch);
};

inline int
McradP::numberOfVertices(const StochasticRadiosityElement *elem) {
    return elem->patch->getNumberOfVertices();
}

inline StochasticRadiosityElement *
McradP::topLvlStochRadElem(const Patch *patch) {
    return ((StochasticRadiosityElement *)(
    ElementHierarchyState::activeState().getRadianceElements()->get(patch->getFaceIndex())));
}

inline ColorRgbMutable *
McradP::getTopLevelPatchRad(const Patch *patch) {
    return topLvlStochRadElem(patch)->getRadiance();
}

inline ColorRgbMutable *
McradP::getTopLevelPatchUnShotRad(const Patch *patch) {
    return topLvlStochRadElem(patch)->getUnShotRadiance();
}

inline ColorRgbMutable *
McradP::getTopLevelPatchReceivedRad(const Patch *patch) {
    return topLvlStochRadElem(patch)->getReceivedRadiance();
}

inline StochasticRadiosityBasis *
McradP::getTopLevelPatchBasis(const Patch *patch) {
    return topLvlStochRadElem(patch)->basis;
}

#endif
