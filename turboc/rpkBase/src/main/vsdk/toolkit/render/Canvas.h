#ifndef CONSTEXPR
#define CONSTEXPR const
#endif

#ifndef __CANVAS__
#define __CANVAS__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"

class Canvas {
    #define CANVAS_MODE_STACK_SIZE 5

  private:
    static int modeStackIndex;

  public:
    static void canvasPushMode();
    static void canvasPullMode();
};

#endif
