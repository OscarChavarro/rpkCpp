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
    virtual const Class *getClass() const;

    enum {
        COMPRESSION_UNKNOWN = 0,
        COMPRESSION_DXT1 = 1,
        COMPRESSION_DXT3 = 3,
        COMPRESSION_DXT5 = 5
    };

private:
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

    BOOLEAN initCompressed(
        int width,
        int height,
        int compressionFormat,
        char* compressedData,
        int dataSize);

    void setRawImage(
        int width,
        int height,
        int compressionFormat,
        char* compressedData,
        int dataSize);

    int getCompressionFormat() const;

    int getCompressedDataSize() const;

    char* getRawImage() const;
    const char* getRawImageDirectBuffer() const;

    virtual void putPixelRgb(int x, int y, RGBPixel* p);

    virtual RGBPixel* getPixelRgb(int x, int y) const;

    virtual void getPixelRgb(int x, int y, RGBPixel* p) const;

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
    void reportUnsupportedPixelAccess(const char* method) const;
    // C++ port note: offsets and 16 and 32 bit words are long (int has 16
    // bits in Turbo C++ 3.0)
    static long readUShort(const unsigned char* data, long offset);
    static long readInt(const unsigned char* data, long offset);
    // C++ port note: the 3 bit alpha index of a pixel is read from the 6
    // alpha bytes without a 48 bit integer (Turbo C++ 3.0 has no 64 bit
    // type): Java's (readAlphaBits(data, offset) >> (3 * pixel)) & 7
    static int readAlphaIndex(const unsigned char* data, long offset,
                              int pixel);
    static void decodeRgb565(long packed, int r[4], int g[4], int b[4],
                             int index);
    static void buildAlphaTable(int a0, int a1, int outTable[8]);
};

#endif
