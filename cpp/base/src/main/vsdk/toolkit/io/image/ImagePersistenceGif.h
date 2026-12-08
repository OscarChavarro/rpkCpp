#ifndef __IMAGE_PERSISTENCE_GIF__
#define __IMAGE_PERSISTENCE_GIF__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
The ImagePersistenceGif class reads GIF images (GIF87a and GIF89a, the image
files with .gif extension): the first image of the file, with its local
color table or the global one, interlaced or not, and the transparent color
of its graphic control extension. The pixels are decoded from their LZW
codes. As the Java `ImageIO` reader does, the image has the size of that
first image (not of the logical screen), and the pixels of the transparent
color are transparent in RGBA images and keep the color of their table entry
in RGB ones.

C++ port note: Java reads GIF images with `javax.imageio.ImageIO`, which the
C++ port does not have (nor the minimal kernel), so this class implements the
decoder. It is used through the `ImagePersistence` front end, as
`ImagePersistenceTarga`. The files that are not GIF images, or are
truncated, are reported to the `Logger` (as an error) and give null.
*/
class ImagePersistenceGif {
  private:
    /// The largest LZW code (codes are at most 12 bits long)
    static const int MAX_CODES = 4096;
    static const int EXTENSION_INTRODUCER = 0x21;
    static const int IMAGE_SEPARATOR = 0x2C;
    static const int TRAILER = 0x3B;
    static const int GRAPHIC_CONTROL_LABEL = 0xF9;
    /// Bit of the packed fields of a screen or image descriptor set when a color table follows
    static const int COLOR_TABLE_FLAG = 0x80;
    /// Bit of the packed fields of an image descriptor set when its rows are interlaced
    static const int INTERLACE_FLAG = 0x40;

    int xSize;
    int ySize;
    bool transparent;
    int transparentIndex;
    /// The red, green and blue bytes of the entries of the color table of the image
    java::ArrayList<unsigned char> palette;
    /// One color table index by pixel, from the top row
    java::ArrayList<unsigned char> indices;

    const char* open(const java::File& srcFile);
    static bool readByte(java::InputStream& dis, int* value);
    static bool readShortLE(java::InputStream& dis, int* value);
    static bool readColorTable(java::InputStream& dis, int packedFields,
                               java::ArrayList<unsigned char>& table);
    static bool readSubBlocks(java::InputStream& dis,
                              java::ArrayList<unsigned char>* data);
    bool readGraphicControl(java::InputStream& dis);
    void decode(const java::ArrayList<unsigned char>& codes, int minCodeSize,
                bool interlaced);
    int imageRow(int decodedRow, bool interlaced) const;
    bool openOrReport(const java::File& inFileFd);
    void colorOf(int x, int y, unsigned char* rgb) const;

  public:
    ImagePersistenceGif();

    bool rgbFormatSupported(const java::String& fileExtension) const;
    bool rgbaFormatSupported(const java::String& fileExtension) const;

    int getXSize() const;
    int getYSize() const;

    /**
    @return the image, owned by the caller, or null if the file is not a GIF
    image this class reads
    */
    RGBImageUncompressed* importRGB(const java::File& inFileFd);

    /**
    The pixels of the transparent color, if the image has one, have alpha 0;
    the others are opaque.
    @return the image, owned by the caller, or null if the file is not a GIF
    image this class reads
    */
    RGBAImageUncompressed* importRGBA(const java::File& inFileFd);
};

#endif
