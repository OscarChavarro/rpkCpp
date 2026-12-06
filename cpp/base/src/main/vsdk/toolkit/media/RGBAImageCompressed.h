#ifndef __RGBA_IMAGE_COMPRESSED__
#define __RGBA_IMAGE_COMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/Image.h"
class RGBPixel;

/**
Compressed RGBA image storage. Pixel-level access is intentionally unsupported
because the contents remain in GPU-ready compressed blocks.
*/
class RGBAImageCompressed : public Image {

public:
    static const int COMPRESSION_UNKNOWN = 0;
    static const int COMPRESSION_DXT1 = 1;
    static const int COMPRESSION_DXT3 = 3;
    static const int COMPRESSION_DXT5 = 5;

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

    virtual int getSizeInBytes() const override;

    virtual bool init(int width, int height) override;

    virtual bool initNoFill(int width, int height) override;

    bool initCompressed(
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

    virtual void putPixelRgb(int x, int y, RGBPixel* p) override;

    virtual RGBPixel* getPixelRgb(int x, int y) const override;

    virtual void getPixelRgb(int x, int y, RGBPixel* p) const override;

    virtual int getXSize() const override;

    virtual int getYSize() const override;

    /**
    Decodes the DXT1, DXT3 or DXT5 data (i.e. for renderers without S3TC
    texture support).
    @return r, g, b, a bytes of each pixel, row by row from the first row of
    the data (as uploaded to a texture), or an empty list (Java's null) if
    there is no data or the format is not one of them
    */
    java::ArrayList<unsigned char> decompressToRgba() const;

private:
    static int calculateTopLevelDataSize(int width, int height, int compressionFormat);
    static int readUShort(const unsigned char* data, int offset);
    static int readInt(const unsigned char* data, int offset);
    static unsigned long long readAlphaBits(const unsigned char* data,
                                            int offset);
    static void decodeRgb565(int packed, int r[4], int g[4], int b[4],
                             int index);
    static void buildAlphaTable(int a0, int a1, int outTable[8]);
    void reportUnsupportedPixelAccess(const char* method) const;
};

#endif
