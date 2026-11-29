#ifndef __MCRAD_P__
#define __MCRAD_P__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/scene/Scene.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Mcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Nondiff.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/Coefficientsmcrad.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/StochasticRadiosityElement.h"
#include "vsdk/toolkit/raycasting/stochasticRaytracing/ElementHierarchyState.h"

class McradP{ public:
    static inline int numberOfVertices(const StochasticRadiosityElement *elem){ return elem->patch->numberOfVertices;
    }

    static inline StochasticRadiosityElement *topLvlStochRadElem(const Patch *patch){ return ((StochasticRadiosityElement *)(
            ElementHierarchyState::activeState().getRadianceElements()->get(patch->getFaceIndex())));
    }

    static inline ColorRgbMutable *getTopLevelPatchRad(const Patch *patch){ return topLvlStochRadElem(patch)->getRadiance();
    }

    static inline ColorRgbMutable *getTopLevelPatchUnShotRad(const Patch *patch){ return topLvlStochRadElem(patch)->getUnShotRadiance();
    }

    static inline ColorRgbMutable *getTopLevelPatchReceivedRad(const Patch *patch){ return topLvlStochRadElem(patch)->getReceivedRadiance();
    }

    static inline GalerkinBasis *getTopLevelPatchBasis(const Patch *patch){ return topLvlStochRadElem(patch)->basis;
    }
};

#endif
