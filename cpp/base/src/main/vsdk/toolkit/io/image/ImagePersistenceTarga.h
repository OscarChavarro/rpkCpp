#ifndef __IMAGE_PERSISTENCE_TARGA__
#define __IMAGE_PERSISTENCE_TARGA__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"

class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
The ImagePersistenceTarga class reads targa images (the image files with .tga
extension) of true color, with 24 or 32 bits by pixel, uncompressed or run
length encoded. Their rows are stored from the bottom of the image, unless
the image descriptor tells that they start at its top. The images with color
maps (in their true color images, the map is skipped) and the gray scale
ones are not supported.

C++ port note: it is used through the `ImagePersistence` front end (the C++
port has no `ImagePersistenceHelper`). The images that Java rejects with an
`ImageNotRecognizedException` are reported to the `Logger` (as an error)
and give null.
*/
class ImagePersistenceTarga : public FilePersistenceElement {
  private:
    static const int TYPE_COLOR_MAPPED = 1;
    static const int TYPE_TRUE_COLOR = 2;
    static const int TYPE_GRAY_SCALE = 3;
    static const int TYPE_RLE_COLOR_MAPPED = 9;
    static const int TYPE_RLE_TRUE_COLOR = 10;
    static const int TYPE_RLE_GRAY_SCALE = 11;
    /// Bit of the image descriptor set when the first row is the top one
    static const int TOP_ORIGIN = 0x20;
    /// Bit of a run length packet header set when its pixel is repeated
    static const int REPEATED_PACKET = 0x80;

    short idLength;
    short colorMapType;
    short imageType;
    int cMapStart;
    int cMapLength;
    short cMapDepth;
    int xOffset;
    int yOffset;
    int xSize;
    int ySize;
    short pixelDepth;
    short imageDescriptor;

    const char* open(const java::File& srcFile, char* message, int messageSize);
    static bool readByte(java::InputStream& dis, int* value);
    static bool readShortLE(java::InputStream& dis, int* value);
    int bytesPerPixel() const;
    static bool readPixel(java::InputStream& dis, unsigned char* pixel,
                          int length);
    bool readUncompressed(java::InputStream& dis);
    bool readRunLength(java::InputStream& dis);
    int imageRow(int fileRow) const;
    bool openOrReport(const java::File& inFileFd);

  public:
    /// The pixels as red, green, blue (and alpha) bytes, in the order of the file
    java::ArrayList<unsigned char> pixels;

    ImagePersistenceTarga();

    bool rgbFormatSupported(const java::String& fileExtension) const;
    bool rgbaFormatSupported(const java::String& fileExtension) const;

    /**
    This method returns the pixel depth, which can be 24 (a red green and
    blue component per pixel each consisting of 8 bits) or 32 (a red green,
    blue and alpha component per pixel each consisting of 8 bits).

    @return the pixel depth of this targa image
    */
    int getPixelDepth() const;

    void printInfo() const;

    /**
    Returns the ySize in pixels of this targa image
    @return The ySize of this tagra image
    */
    int getYSize() const;

    /**
    Returns the xSize in pixels of this targa image
    @return The xSize of this tagra image
    */
    int getXSize() const;

    /**
    This method returns an array of bytes that represents the raw pixel data
    of this image. If the image's ySize is 32, the xSize is 64 and the depth
    value is 32, it returns an array of 32*64*4 bytes, because it has 32*64
    pixels and 32 bits (4 bytes) of data per pixel.

    @return The pixel data for this targa image
    */
    const java::ArrayList<unsigned char>& getTexture() const;

    /**
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    RGBImageUncompressed* importRGB(const java::File& inFileFd);

    /**
    The images of 24 bits by pixel are opaque.
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    RGBAImageUncompressed* importRGBA(const java::File& inFileFd);
};

#endif
