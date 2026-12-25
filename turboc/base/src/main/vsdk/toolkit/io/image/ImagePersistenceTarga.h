#ifndef __IMAGE_PERSISTENCE_TARGA__
#define __IMAGE_PERSISTENCE_TARGA__

#include "vsdk/toolkit/common/VSDK.h"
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

    /// BORROW: `messageRef`: buffer of the caller for the text of the problem; it may be the
    /// returned value; never deleted here.
    /// BORROW (return): null when it was read, else a string constant or the given buffer; never
    /// deleted by the caller.
    const char* open(const File& srcFile, char* messageRef, int messageSize);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static BOOLEAN readByte(InputStream& dis, int* valueRef);
    /// BORROW: `valueRef`: valid during the call; never deleted here.
    static BOOLEAN readShortLE(InputStream& dis, int* valueRef);
    int bytesPerPixel() const;
    /// BORROW: `pixelRef`: valid during the call; never deleted here.
    static BOOLEAN readPixel(InputStream& dis, unsigned char* pixelRef,
                          int length);
    BOOLEAN readUncompressed(InputStream& dis);
    BOOLEAN readRunLength(InputStream& dis);
    int imageRow(int fileRow) const;
    BOOLEAN openOrReport(const File& inFileFd);

  private:
    /// The pixels as red, green, blue (and alpha) bytes, in the order of the file
    ArrayList<unsigned char> pixels;

  public:
    ImagePersistenceTarga();

    BOOLEAN rgbFormatSupported(const String& fileExtension) const;
    BOOLEAN rgbaFormatSupported(const String& fileExtension) const;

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
    const ArrayList<unsigned char>& getTexture() const;

    /**
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* importRGB(const File& inFileFd);

    /**
    The images of 24 bits by pixel are opaque.
    @return the image, owned by the caller, or null if the file is not a
    targa image this class reads
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* importRGBA(const File& inFileFd);

    const ArrayList<unsigned char> &getPixels() const { return pixels; }
};

#endif
