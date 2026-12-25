#include <stdio.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/BufferedInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

ImagePersistenceTarga::ImagePersistenceTarga() :
    idLength(0), colorMapType(0), imageType(0), cMapStart(0), cMapLength(0),
    cMapDepth(0), xOffset(0), yOffset(0), xSize(0), ySize(0), pixelDepth(0),
    imageDescriptor(0)
{
}

BOOLEAN
ImagePersistenceTarga::rgbFormatSupported(const String& fileExtension) const
{
    return fileExtension.equals("tga");
}

BOOLEAN
ImagePersistenceTarga::rgbaFormatSupported(const String& fileExtension) const
{
    return fileExtension.equals("tga");
}

/**
@return null if the file is a targa image this class reads, and otherwise
why it is not (an `ImageNotRecognizedException` in Java)

turboc port note: the message (of up to 64 characters) is written with
sprintf, as legacy C libraries have no snprintf.
*/
const char*
ImagePersistenceTarga::open(const File& srcFile, char* messageRef,
                            int /*messageSize*/)
{
    /// BORROW: string constant; valid in this function; never deleted here.
    static const char* const IO_ERROR = "I/O Error while reading the image";
    FileInputStream input(srcFile.getPath().c_str());
    BufferedInputStream dis(&input);
    int value;

    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    idLength = (short)(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    colorMapType = (short)(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    imageType = (short)(value);
    if ( !readShortLE(dis, &cMapStart) || !readShortLE(dis, &cMapLength) ) {
        return IO_ERROR;
    }
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    cMapDepth = (short)(value);
    if ( !readShortLE(dis, &xOffset) || !readShortLE(dis, &yOffset) ||
         !readShortLE(dis, &xSize) || !readShortLE(dis, &ySize) ) {
        return IO_ERROR;
    }
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    pixelDepth = (short)(value);
    if ( !readByte(dis, &value) ) { return IO_ERROR; }
    imageDescriptor = (short)(value);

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
        sprintf(messageRef,
                      "Image type not recognized: %d", imageType);
        return messageRef;
    }
    if ( pixelDepth != 24 && pixelDepth != 32 ) {
        sprintf(messageRef,
                      "Cannot load images of %d bits by pixel", pixelDepth);
        return messageRef;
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
    for ( long b = 0; b < (long)xSize * ySize * bytesPerPixel(); b++ ) {
        pixels.add(0);
    }
    BOOLEAN read = imageType == TYPE_TRUE_COLOR ?
        readUncompressed(dis) : readRunLength(dis);
    return read ? NULL : IO_ERROR;
}

/**
@return false at the end of the stream (an `EOFException` in Java)
*/
BOOLEAN
ImagePersistenceTarga::readByte(InputStream& dis, int* valueRef)
{
    *valueRef = dis.read();
    return *valueRef >= 0;
}

BOOLEAN
ImagePersistenceTarga::readShortLE(InputStream& dis, int* valueRef)
{
    int low;
    int high;
    if ( !readByte(dis, &low) || !readByte(dis, &high) ) {
        return FALSE;
    }
    *valueRef = low | (high << 8);
    return TRUE;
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
BOOLEAN
ImagePersistenceTarga::readPixel(InputStream& dis, unsigned char* pixelRef,
                                 int length)
{
    for ( int i = 0; i < length; i++ ) {
        int value;
        if ( !readByte(dis, &value) ) {
            return FALSE;
        }
        pixelRef[i] = (unsigned char)(value);
    }
    unsigned char blue = pixelRef[0];
    pixelRef[0] = pixelRef[2];
    pixelRef[2] = blue;
    return TRUE;
}

BOOLEAN
ImagePersistenceTarga::readUncompressed(InputStream& dis)
{
    unsigned char pixel[4];
    int length = bytesPerPixel();
    for ( long p = 0; p < (long)xSize * ySize; p++ ) {
        if ( !readPixel(dis, pixel, length) ) {
            return FALSE;
        }
        for ( int i = 0; i < length; i++ ) {
            pixels.set(p * length + i, pixel[i]);
        }
    }
    return TRUE;
}

/**
Reads packets of up to 128 pixels, given by a header byte with the count
minus one, followed by a pixel that is repeated or by its pixels.
*/
BOOLEAN
ImagePersistenceTarga::readRunLength(InputStream& dis)
{
    unsigned char pixel[4];
    int length = bytesPerPixel();
    long count = (long)xSize * ySize;
    long p = 0;
    while ( p < count ) {
        int header;
        if ( !readByte(dis, &header) ) {
            return FALSE;
        }
        int packetLength = (header & ~REPEATED_PACKET) + 1;
        BOOLEAN repeated = (header & REPEATED_PACKET) != 0;
        if ( repeated && !readPixel(dis, pixel, length) ) {
            return FALSE;
        }
        for ( int i = 0; i < packetLength && p < count; i++, p++ ) {
            if ( !repeated && !readPixel(dis, pixel, length) ) {
                return FALSE;
            }
            for ( int j = 0; j < length; j++ ) {
                pixels.set(p * length + j, pixel[j]);
            }
        }
    }
    return TRUE;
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
    printf("idLength: %d\n", idLength);
    printf("colorMapType: %d\n", colorMapType);
    printf("imageType: %d\n", imageType);
    printf("cMapStart: %d\n", cMapStart);
    printf("cMapLength: %d\n", cMapLength);
    printf("cMapDepth: %d\n", cMapDepth);
    printf("xOffset: %d\n", xOffset);
    printf("yOffset: %d\n", yOffset);
    printf("xSize: %d\n", xSize);
    printf("ySize: %d\n", ySize);
    printf("pixelDepth: %d\n", pixelDepth);
    printf("imageDescriptor: %d\n", imageDescriptor);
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

const ArrayList<unsigned char>&
ImagePersistenceTarga::getTexture() const
{
    return pixels;
}

BOOLEAN
ImagePersistenceTarga::openOrReport(const File& inFileFd)
{
    char message[64];
    /// BORROW: result of `ImagePersistenceTarga::open`, string constant; valid in this function;
    /// never deleted here.
    const char* problemRef;
    try {
        problemRef = open(inFileFd, message, (int)(sizeof(message)));
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch ( const IOException& ) {
        problemRef = "I/O Error while reading the image";
    }
#endif
    if ( problemRef != NULL ) {
        Logger::reportMessage("ImagePersistenceTarga", Logger::ERROR,
            "openOrReport", String(problemRef) + ": " + inFileFd.getPath());
        return FALSE;
    }
    return TRUE;
}

RGBImageUncompressed*
ImagePersistenceTarga::importRGB(const File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return NULL;
    }

    /// OWN: returned to the caller.
    RGBImageUncompressed* img = new RGBImageUncompressed();
    img->init(xSize, ySize);
    long i = 0;
    for ( int row = 0; row < ySize; row++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            img->putPixel(x, imageRow(row), (char)(pixels.get(i)),
                          (char)(pixels.get(i + 1)),
                          (char)(pixels.get(i + 2)));
            i += bytesPerPixel();
        }
    }
    return img;
}

RGBAImageUncompressed*
ImagePersistenceTarga::importRGBA(const File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return NULL;
    }

    /// OWN: returned to the caller.
    RGBAImageUncompressed* img = new RGBAImageUncompressed();
    img->init(xSize, ySize);
    long i = 0;
    for ( int row = 0; row < ySize; row++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            char alpha = pixelDepth == 32 ?
                (char)(pixels.get(i + 3)) : (char)(255);
            img->putPixel(x, imageRow(row), (char)(pixels.get(i)),
                          (char)(pixels.get(i + 1)),
                          (char)(pixels.get(i + 2)), alpha);
            i += bytesPerPixel();
        }
    }
    return img;
}
