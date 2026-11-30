#ifndef __BINARY_MODEL_SERIALIZER__
#define __BINARY_MODEL_SERIALIZER__

#include "java/io/OutputStream.h"
#include "java/util/ArrayList.h"
#include "java/util/HashMap.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/io/bin/writer/BinaryModelSerializationGraph.h"
#include "vsdk/toolkit/io/context/ColorContext.h"
#include "vsdk/toolkit/io/context/ParseSnapshotContext.h"
#include "vsdk/toolkit/io/context/ReaderContext.h"
#include "vsdk/toolkit/io/context/TransformSequenceContext.h"
#include "vsdk/toolkit/io/context/TransformStackContext.h"
#include "vsdk/toolkit/material/RpkMaterial.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/skin/RpkGeometry.h"
#include "vsdk/toolkit/environment/geometry/elements/Patch.h"
#include "vsdk/toolkit/environment/geometry/elements/RpkVertex.h"

class BinaryModelSerializer {
  public:
    static bool write(const ParseSnapshotContext *model, const char *fileName);

  private:
    static const unsigned char BINARY_MODEL_MAGIC[16];
    static const int BINARY_MODEL_VERSION;
    static const char *safeLabel(const char *text);

    static bool writeBytesChunked(java::OutputStream &output, const unsigned char *data, long long length);
    static void writeTag(java::OutputStream &output, const char tag[4]);
    static bool checkedLongToInt32(long value, const char *what, int &result);
    static bool writeString(java::OutputStream &output, const char *text);
    // A text field of fixed width: the text (cut to width - 1 characters) padded with zeros
    static void writeFixedText(java::OutputStream &output, const java::String &text, int width);
    // As writeString, with an empty text written as a null one
    static bool writeOptionalString(java::OutputStream &output, const java::String &text);
    static void writeColor(java::OutputStream &output, const ColorRgb &color);
    static void writeVector(java::OutputStream &output, const Vector3Dd &vector);
    static void writeBoundingBox(java::OutputStream &output, const AxisAlignedBoundingBox &boundingBox);

    template <typename T>
    static bool indexOfPointer(const T *ptr, const java::HashMap<const T *, int> &indices, const char *what, int &result);

    template <typename T>
    static bool writeIndexList(
        java::OutputStream &output,
        const java::ArrayList<T *> *list,
        const java::HashMap<const T *, int> &indices,
        const char *what);

    static bool writeMaterialRecord(java::OutputStream &output, const RpkMaterial *material);
    static void writeColorContextRecord(java::OutputStream &output, const ColorContext *colorContext);
    static bool writeReaderContextRecord(
        java::OutputStream &output,
        const ReaderContext *readerContext,
        const BinaryModelSerializationGraph &context);
    static void writeTransformArrayRecord(java::OutputStream &output, const TransformSequenceContext *transformArray);
    static bool writeTransformContextRecord(
        java::OutputStream &output,
        const TransformStackContext *transformContext,
        const BinaryModelSerializationGraph &context);
    static bool writeVertexRecord(java::OutputStream &output, const RpkVertex *vertex, const BinaryModelSerializationGraph &context);
    static bool writePatchRecord(java::OutputStream &output, const Patch *patch, const BinaryModelSerializationGraph &context);
    static bool writeGeometryRecord(java::OutputStream &output, const RpkGeometry *geometry, const BinaryModelSerializationGraph &context);
    static bool writeModelRecord(java::OutputStream &output, const ParseSnapshotContext *model, const BinaryModelSerializationGraph &context);
};

#endif
