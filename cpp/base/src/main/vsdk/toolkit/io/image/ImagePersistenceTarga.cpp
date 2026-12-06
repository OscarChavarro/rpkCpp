#include <cstdio>

#include "java/io/BufferedInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

ImagePersistenceTarga::ImagePersistenceTarga() :
    idLength(0), colorMapType(0), imageType(0), cMapStart(0), cMapLength(0),
    cMapDepth(0), xOffset(0), yOffset(0), xSize(0), ySize(0), pixelDepth(0),
    imageDescriptor(0)
{
}

bool
ImagePersistenceTarga::rgbFormatSupported(const java::String& fileExtension) const
{
    return fileExtension.equals("tga");
}

bool
ImagePersistenceTarga::rgbaFormatSupported(const java::String& fileExtension) const
{
    return fileExtension.equals("tga");
}

/**
@return null if the file is a targa image this class reads, and otherwise
why it is not (an `ImageNotRecognizedException` in Java)
*/
const char*
ImagePersistenceTarga::open(const java::File& srcFile, char* message,
                            int messageSize)
{
    static const char* const IO_ERROR = "I/O Error while reading the image";
    java::FileInputStream input(srcFile.getPath().c_str());
    java::BufferedInputStream dis(&input);
    int value;

    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    idLength = static_cast<short>(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    colorMapType = static_cast<short>(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    imageType = static_cast<short>(value);
    if ( !readShortLE(dis, &cMapStart) || !readShortLE(dis, &cMapLength) ) {
        return IO_ERROR;
    }
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    cMapDepth = static_cast<short>(value);
    if ( !readShortLE(dis, &xOffset) || !readShortLE(dis, &yOffset) ||
         !readShortLE(dis, &xSize) || !readShortLE(dis, &ySize) ) {
        return IO_ERROR;
    }
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    pixelDepth = static_cast<short>(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    imageDescriptor = static_cast<short>(value);

    switch ( imageType ) {
      case TYPE_TRUE_COLOR:
      case TYPE_RLE_TRUE_COLOR:
        break;
      case TYPE_COLOR_MAPPED:
      case TYPE_RLE_COLOR_MAPPED:
        return "Cannot load images with color map";
      case TYPE_GRAY_SCALE:
      case TYPE_RLE_GRAY_SCALE:
        return "Cannot load gray scale images";
      default:
        std::snprintf(message, messageSize,
                      "Image type not recognized: %d", imageType);
        return message;
    }
    if ( pixelDepth != 24 && pixelDepth != 32 ) {
        std::snprintf(message, messageSize,
                      "Cannot load images of %d bits by pixel", pixelDepth);
        return message;
    }

    // The identification text and the color map are skipped
    int colorMapBytes = colorMapType == 0 ? 0 :
        cMapLength * ((cMapDepth + 7) / 8);
    for ( int skipped = 0; skipped < idLength + colorMapBytes; skipped++ ) {
        if ( !readByte(dis, &value) ) {
            return IO_ERROR;
        }
    }

    pixels.clear();
    for ( int b = 0; b < xSize * ySize * bytesPerPixel(); b++ ) {
        pixels.add(0);
    }
    bool read = imageType == TYPE_TRUE_COLOR ?
        readUncompressed(dis) : readRunLength(dis);
    return read ? nullptr : IO_ERROR;
}

/**
@return false at the end of the stream (an `EOFException` in Java)
*/
bool
ImagePersistenceTarga::readByte(java::InputStream& dis, int* value)
{
    *value = dis.read();
    return *value >= 0;
}

bool
ImagePersistenceTarga::readShortLE(java::InputStream& dis, int* value)
{
    int low;
    int high;
    if ( !readByte(dis, &low) || !readByte(dis, &high) ) {
        return false;
    }
    *value = low | (high << 8);
    return true;
}

int
ImagePersistenceTarga::bytesPerPixel() const
{
    return pixelDepth / 8;
}

/**
Reads a pixel, stored as blue, green, red (and alpha) bytes, as red,
green, blue (and alpha).
*/
bool
ImagePersistenceTarga::readPixel(java::InputStream& dis, unsigned char* pixel,
                                 int length)
{
    for ( int i = 0; i < length; i++ ) {
        int value;
        if ( !readByte(dis, &value) ) {
            return false;
        }
        pixel[i] = static_cast<unsigned char>(value);
    }
    unsigned char blue = pixel[0];
    pixel[0] = pixel[2];
    pixel[2] = blue;
    return true;
}

bool
ImagePersistenceTarga::readUncompressed(java::InputStream& dis)
{
    unsigned char pixel[4];
    int length = bytesPerPixel();
    for ( int p = 0; p < xSize * ySize; p++ ) {
        if ( !readPixel(dis, pixel, length) ) {
            return false;
        }
        for ( int i = 0; i < length; i++ ) {
            pixels.set(p * length + i, pixel[i]);
        }
    }
    return true;
}

/**
Reads packets of up to 128 pixels, given by a header byte with the count
minus one, followed by a pixel that is repeated or by its pixels.
*/
bool
ImagePersistenceTarga::readRunLength(java::InputStream& dis)
{
    unsigned char pixel[4];
    int length = bytesPerPixel();
    int count = xSize * ySize;
    int p = 0;
    while ( p < count ) {
        int header;
        if ( !readByte(dis, &header) ) {
            return false;
        }
        int packetLength = (header & ~REPEATED_PACKET) + 1;
        bool repeated = (header & REPEATED_PACKET) != 0;
        if ( repeated && !readPixel(dis, pixel, length) ) {
            return false;
        }
        for ( int i = 0; i < packetLength && p < count; i++, p++ ) {
            if ( !repeated && !readPixel(dis, pixel, length) ) {
                return false;
            }
            for ( int j = 0; j < length; j++ ) {
                pixels.set(p * length + j, pixel[j]);
            }
        }
    }
    return true;
}

/**
@return the row of the image with the row of the file
*/
int
ImagePersistenceTarga::imageRow(int fileRow) const
{
    if ( (imageDescriptor & TOP_ORIGIN) != 0 ) {
        return fileRow;
    }
    return ySize - 1 - fileRow;
}

int
ImagePersistenceTarga::getPixelDepth() const
{
    return pixelDepth;
}

void
ImagePersistenceTarga::printInfo() const
{
    std::printf("idLength: %d\n", idLength);
    std::printf("colorMapType: %d\n", colorMapType);
    std::printf("imageType: %d\n", imageType);
    std::printf("cMapStart: %d\n", cMapStart);
    std::printf("cMapLength: %d\n", cMapLength);
    std::printf("cMapDepth: %d\n", cMapDepth);
    std::printf("xOffset: %d\n", xOffset);
    std::printf("yOffset: %d\n", yOffset);
    std::printf("xSize: %d\n", xSize);
    std::printf("ySize: %d\n", ySize);
    std::printf("pixelDepth: %d\n", pixelDepth);
    std::printf("imageDescriptor: %d\n", imageDescriptor);
}

int
ImagePersistenceTarga::getYSize() const
{
    return ySize;
}

int
ImagePersistenceTarga::getXSize() const
{
    return xSize;
}

const java::ArrayList<unsigned char>&
ImagePersistenceTarga::getTexture() const
{
    return pixels;
}

bool
ImagePersistenceTarga::openOrReport(const java::File& inFileFd)
{
    char message[64];
    const char* problem;
    try {
        problem = open(inFileFd, message, static_cast<int>(sizeof(message)));
    }
    catch ( const java::IOException& ) {
        problem = "I/O Error while reading the image";
    }
    if ( problem != nullptr ) {
        Logger::reportMessage("ImagePersistenceTarga", Logger::ERROR,
            "openOrReport", java::String(problem) + ": " + inFileFd.getPath());
        return false;
    }
    return true;
}

RGBImageUncompressed*
ImagePersistenceTarga::importRGB(const java::File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return nullptr;
    }

    RGBImageUncompressed* img = new RGBImageUncompressed();
    img->init(xSize, ySize);
    int i = 0;
    for ( int row = 0; row < ySize; row++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            img->putPixel(x, imageRow(row), static_cast<char>(pixels.get(i)),
                          static_cast<char>(pixels.get(i + 1)),
                          static_cast<char>(pixels.get(i + 2)));
            i += bytesPerPixel();
        }
    }
    return img;
}

RGBAImageUncompressed*
ImagePersistenceTarga::importRGBA(const java::File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return nullptr;
    }

    RGBAImageUncompressed* img = new RGBAImageUncompressed();
    img->init(xSize, ySize);
    int i = 0;
    for ( int row = 0; row < ySize; row++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            char alpha = pixelDepth == 32 ?
                static_cast<char>(pixels.get(i + 3)) : static_cast<char>(255);
            img->putPixel(x, imageRow(row), static_cast<char>(pixels.get(i)),
                          static_cast<char>(pixels.get(i + 1)),
                          static_cast<char>(pixels.get(i + 2)), alpha);
            i += bytesPerPixel();
        }
    }
    return img;
}
