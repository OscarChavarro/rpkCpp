#ifndef __MGF_FACE_WITH_HOLES_ENTITY_EXPANDER__
#define __MGF_FACE_WITH_HOLES_ENTITY_EXPANDER__

#include "vsdk/toolkit/io/context/ParseRuntimeContext.h"

class MgfFaceWithHolesEntityExpander final {
  public:
    static int handleEntity(const java::ArrayList<java::String> &argumentValues, ParseRuntimeContext *context);
};

#endif
