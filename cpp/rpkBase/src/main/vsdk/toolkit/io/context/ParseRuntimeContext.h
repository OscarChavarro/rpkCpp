#ifndef __PARSE_RUNTIME_CONTEXT__
#define __PARSE_RUNTIME_CONTEXT__

#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/context/TransformStackContext.h"
#include "vsdk/toolkit/io/context/ColorContext.h"
#include "vsdk/toolkit/io/context/ParseContext.h"
#include "vsdk/toolkit/io/context/ReaderContext.h"
#include "vsdk/toolkit/io/context/EntityNamingContext.h"

#include "vsdk/toolkit/io/context/ParseOptionsContext.h"
#include "vsdk/toolkit/io/context/ReaderDispatchContext.h"
#include "vsdk/toolkit/io/context/GeometryAssemblyContext.h"
#include "vsdk/toolkit/io/context/MaterialSelectionContext.h"
#include "vsdk/toolkit/io/context/ColorRegistryContext.h"
#include "vsdk/toolkit/io/context/MaterialRegistryContext.h"
#include "vsdk/toolkit/io/context/VertexRegistryContext.h"
#include "vsdk/toolkit/io/context/ObjectScopeContext.h"
#include "vsdk/toolkit/io/context/TransformScopeContext.h"

class ParseRuntimeContext final : public ParseContext {
  private:

    // Not copyable: declared, not defined
    ParseRuntimeContext(const ParseRuntimeContext &);
    ParseRuntimeContext &operator=(const ParseRuntimeContext &);

  public:
    ParseOptionsContext parserConfig;
    ReaderDispatchContext readerStackState;
    GeometryAssemblyContext geometryBuildState;
    MaterialSelectionContext materialState;
    ColorRegistryContext colorRepository;
    MaterialRegistryContext materialRepository;
    VertexRegistryContext vertexRepository;
    ObjectScopeContext objectHierarchyState;
    TransformScopeContext transformStack;

    // Transitional aliases to keep current code building while the call sites
    // migrate to explicit sub-state access.
    using EntityNamesArray = char[TOTAL_NUMBER_OF_ENTITIES][EntityNamingContext::MGF_MAXIMUM_ENTITY_NAME_LENGTH];
    using ErrorMessagesArray = const char *[ParseErrorContext::MGF_NUMBER_OF_ERRORS];

    bool &singleSided;
    java::String &currentVertexName;
    int &numberOfQuarterCircleDivisions;
    bool &monochrome;
    const MgfMaterialDefinition *&currentMaterial;
    EntityNamesArray &entityNames;
    ErrorMessagesArray &errorCodeMessages;
    int &nextFileContextId;
    ReaderContext *&readerContext;
    java::String &currentMaterialName;
    java::String &currentObjectName;
    TransformStackContext *&transformContext;
    ColorContext *&unNamedColorContext;
    ColorContext *&currentColor;
    bool &inSurface;
    bool &inComplex;
    java::ArrayList<MgfMaterialDefinition *> *&materials;

    ParseRuntimeContext();
};

#endif
