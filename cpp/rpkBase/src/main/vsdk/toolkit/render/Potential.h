#ifndef __POTENTIAL__
#define __POTENTIAL__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/RendererConfiguration.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/scene/Scene.h"

class Potential {
  private:
    static void softUpdateDirectVisibility(const Scene *scene, const RendererConfiguration *renderOptions, double epsilon);

  public:
    static void updateDirectPotential(const Scene *scene, const RendererConfiguration *renderOptions, double epsilon);
    static void updateDirectVisibility(const Scene *scene, const RendererConfiguration *renderOptions, double epsilon);
};

#endif
