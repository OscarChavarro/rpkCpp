#ifndef __RGBA_IMAGE_COMPRESSED__
#define __RGBA_IMAGE_COMPRESSED__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "java/util/ArrayList.h"
class RGBPixel;

/**
Compressed RGBA image storage. Pixel-level access is intentionally unsupported
because the contents remain in GPU-ready compressed blocks.
*/
class RGBAImageCompressed : public Image {

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    enum {
        COMPRESSION_UNKNOWN = 0,
        COMPRESSION_DXT1 = 1,
        COMPRESSION_DXT3 = 3,
        COMPRESSION_DXT5 = 5
    };

private:
    /// OWN: array deleted in the destructor and in `detach`, and in the `init` methods when it is
    /// replaced.
    char* data;
    int xSize;
    int ySize;
    int compressionFormat;
    int compressedDataSize;

public:
    RGBAImageCompressed();
    virtual ~RGBAImageCompressed();

    void detach();

    virtual int getSizeInBytes() const;

    virtual BOOLEAN init(int width, int height);

    virtual BOOLEAN initNoFill(int width, int height);

    /// BORROW: `compressedDataRef`: valid during the call; never deleted here.
    BOOLEAN initCompressed(
        int width,
        int height,
        int compressionFormat,
        char* compressedDataRef,
        int dataSize);

    /// BORROW: `compressedDataRef`: valid during the call; never deleted here.
    void setRawImage(
        int width,
        int height,
        int compressionFormat,
        char* compressedDataRef,
        int dataSize);

    int getCompressionFormat() const;

    int getCompressedDataSize() const;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;
    /// BORROW (return): array of this image; valid until it changes or ends; never deleted by the
    /// caller.
    const char* getRawImageDirectBuffer() const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef);

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const;

    virtual int getXSize() const;

    virtual int getYSize() const;

    /**
    Decodes the DXT1, DXT3 or DXT5 data (i.e. for renderers without S3TC
    texture support).
    @return r, g, b, a bytes of each pixel, row by row from the first row of
    the data (as uploaded to a texture), or an empty list (Java's null) if
    there is no data or the format is not one of them
    */
    ArrayList<unsigned char> decompressToRgba() const;

private:
    static int calculateTopLevelDataSize(int width, int height, int compressionFormat);
    /// BORROW: `methodRef`: valid during the call; never deleted here.
    void reportUnsupportedPixelAccess(const char* methodRef) const;
    // C++ port note: offsets and 16 and 32 bit words are long (int has 16
    // bits in Turbo C++ 3.0)
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static long readUShort(const unsigned char* dataRef, long offset);
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static long readInt(const unsigned char* dataRef, long offset);
    // C++ port note: the 3 bit alpha index of a pixel is read from the 6
    // alpha bytes without a 48 bit integer (Turbo C++ 3.0 has no 64 bit
    // type): Java's (readAlphaBits(data, offset) >> (3 * pixel)) & 7
    /// BORROW: `dataRef`: valid during the call; never deleted here.
    static int readAlphaIndex(const unsigned char* dataRef, long offset,
                              int pixel);
    /// BORROW: `rRef`, `gRef`, `bRef`: valid during the call; never deleted here.
    static void decodeRgb565(long packed, int rRef[4], int gRef[4], int bRef[4],
                             int index);
    /// BORROW: `outTableRef`: valid during the call; never deleted here.
    static void buildAlphaTable(int a0, int a1, int outTableRef[8]);
private:
    // Not copyable: declared and not defined
    RGBAImageCompressed(const RGBAImageCompressed&);
    RGBAImageCompressed& operator=(const RGBAImageCompressed&);
};

#endif
