#ifndef __MGF_READER_STATE__
#define __MGF_READER_STATE__

#include "vsdk/toolkit/io/geometry/mgf/_MgfColorRegistry.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfEntity.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfError.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfGeometryAssembly.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfInputStack.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialRegistry.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfMaterialSelection.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfObjectContexts.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfReaderConfiguration.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfTransformStack.h"
#include "vsdk/toolkit/io/geometry/mgf/_MgfVertexRegistry.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfWarningReporter.h"

/**
Everything the MGF reader keeps while it reads one scene: the inputs, the
MGF contexts (colors, materials, vertices, transforms, objects) and where
the geometry goes. It reports warnings at the position of the input being
read.
*/
class _MgfReaderState final : public MgfWarningReporter {
  private:
    const MgfReaderConfiguration configuration;
    _MgfInputStack inputs;
    _MgfGeometryAssembly geometry;
    _MgfMaterialSelection materialSelection;
    _MgfColorRegistry colors;
    _MgfMaterialRegistry materials;
    _MgfVertexRegistry vertices;
    _MgfObjectContexts objects;
    _MgfTransformStack transforms;

    // Not copyable: declared, not defined
    _MgfReaderState(const _MgfReaderState &);
    _MgfReaderState &operator=(const _MgfReaderState &);

  public:
    _MgfReaderState(const MgfReaderConfiguration &inConfiguration, MgfIncludeResolver *includes, MgfSceneBuilder *builder);

    const MgfReaderConfiguration &getConfiguration() const;
    _MgfInputStack &getInputs();
    const _MgfInputStack &getInputs() const;
    _MgfGeometryAssembly &getGeometry();
    const _MgfGeometryAssembly &getGeometry() const;
    _MgfMaterialSelection &getMaterialSelection();
    const _MgfMaterialSelection &getMaterialSelection() const;
    _MgfColorRegistry &getColors();
    const _MgfColorRegistry &getColors() const;
    _MgfMaterialRegistry &getMaterials();
    const _MgfMaterialRegistry &getMaterials() const;
    _MgfVertexRegistry &getVertices();
    const _MgfVertexRegistry &getVertices() const;
    _MgfObjectContexts &getObjects();
    const _MgfObjectContexts &getObjects() const;
    _MgfTransformStack &getTransforms();
    const _MgfTransformStack &getTransforms() const;

    void warning(const char *message) override;
};

#endif
