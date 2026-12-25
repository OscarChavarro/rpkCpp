#include <stdio.h>
#include <string.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
RGBAImageCompressed::RGBAImageCompressed() :
    data(NULL), xSize(0), ySize(0),
    compressionFormat(COMPRESSION_UNKNOWN), compressedDataSize(0) {
}

RGBAImageCompressed::~RGBAImageCompressed() {
    if (data != NULL) {
        delete[] data;
        data = NULL;
    }
}

void RGBAImageCompressed::detach() {
    if (data != NULL) {
        delete[] data;
        data = NULL;
    }
}

int RGBAImageCompressed::getSizeInBytes() const {
    int dataSize = (data == NULL) ? 0 : compressedDataSize;
    return dataSize + 4 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

BOOLEAN RGBAImageCompressed::init(int width, int height) {
    xSize = width;
    ySize = height;
    compressionFormat = COMPRESSION_UNKNOWN;
    compressedDataSize = 0;
    if (data != NULL) {
        delete[] data;
    }
    data = new char[0];
    return TRUE;
}

BOOLEAN RGBAImageCompressed::initNoFill(int width, int height) {
    return init(width, height);
}

int RGBAImageCompressed::calculateTopLevelDataSize(
    int width,
    int height,
    int compressionFormat) {
    int blockSize;

    if (compressionFormat == COMPRESSION_DXT1) {
        blockSize = 8;
    } else if (compressionFormat == COMPRESSION_DXT3 ||
               compressionFormat == COMPRESSION_DXT5) {
        blockSize = 16;
    } else {
        return 0;
    }

    int blockWidth = Math::max(1, (width + 3) / 4);
    int blockHeight = Math::max(1, (height + 3) / 4);
    return blockWidth * blockHeight * blockSize;
}

BOOLEAN RGBAImageCompressed::initCompressed(
    int width,
    int height,
    int compressionFormat_,
    char* compressedDataRef,
    int dataSize) {
    if (width <= 0 || height <= 0 || compressedDataRef == NULL) {
        data = NULL;
        xSize = 0;
        ySize = 0;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
        return FALSE;
    }

    xSize = width;
    ySize = height;
    compressionFormat = compressionFormat_;
    compressedDataSize = calculateTopLevelDataSize(width, height, compressionFormat_);
    if (dataSize < compressedDataSize) {
        data = NULL;
        xSize = 0;
        ySize = 0;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
        return FALSE;
    }

    if (data != NULL) {
        delete[] data;
    }
    data = new char[dataSize];
    memcpy(data, compressedDataRef, dataSize);
    return TRUE;
}

void RGBAImageCompressed::setRawImage(
    int width,
    int height,
    int compressionFormat_,
    char* compressedDataRef,
    int dataSize) {
    initCompressed(width, height, compressionFormat_, compressedDataRef, dataSize);
}

int RGBAImageCompressed::getCompressionFormat() const {
    return compressionFormat;
}

int RGBAImageCompressed::getCompressedDataSize() const {
    return compressedDataSize;
}

char* RGBAImageCompressed::getRawImage() const {
    if (data == NULL) {
        return NULL;
    }
    /// OWN: returned to the caller.
    char* copy = new char[compressedDataSize];
    memcpy(copy, data, compressedDataSize);
    return copy;
}

const char* RGBAImageCompressed::getRawImageDirectBuffer() const {
    return data;
}

void RGBAImageCompressed::reportUnsupportedPixelAccess(const char* methodRef) const {
    fprintf(stderr, "FATAL_ERROR in %s: Pixel access is not implemented for RGBAImageCompressed.\n", methodRef);
}

void RGBAImageCompressed::putPixelRgb(int /*x*/, int /*y*/, RGBPixel* /*p*/) {
    reportUnsupportedPixelAccess("putPixelRgb");
}

RGBPixel* RGBAImageCompressed::getPixelRgb(int /*x*/, int /*y*/) const {
    reportUnsupportedPixelAccess("getPixelRgb");
    return new RGBPixel();
}

void RGBAImageCompressed::getPixelRgb(int /*x*/, int /*y*/, RGBPixel* /*p*/) const {
    reportUnsupportedPixelAccess("getPixelRgb");
}

int RGBAImageCompressed::getXSize() const {
    return xSize;
}

int RGBAImageCompressed::getYSize() const {
    return ySize;
}

const Class RGBAImageCompressed::CLASS = { "RGBAImageCompressed", &Image::CLASS };

const Class *
RGBAImageCompressed::getClass() const
{
    return &CLASS;
}

ArrayList<unsigned char> RGBAImageCompressed::decompressToRgba() const
{
    ArrayList<unsigned char> rgba;
    int fmt = compressionFormat;
    if ( data == NULL ) {
        return rgba;
    }
    if ( fmt != COMPRESSION_DXT1 &&
         fmt != COMPRESSION_DXT3 &&
         fmt != COMPRESSION_DXT5 ) {
        Logger::reportMessage(String(), Logger::ERROR,
            "decompressToRgba",
            String("Cannot decompress format: ") +
            String::valueOf(fmt));
        return rgba;
    }

    int width = xSize;
    int height = ySize;
    /// BORROW: `data`; valid in this function; never deleted here.
    const unsigned char* srcRef = (const unsigned char*)(data);
    long rgbaSize = (long)width * (long)height * 4L;
    long k;
    int by;
    int bx;
    int py;
    int px;

    rgba.ensureCapacity(rgbaSize);
    for ( k = 0; k < rgbaSize; k++ ) {
        rgba.add(0);
    }

    int blockSize = (fmt == COMPRESSION_DXT1) ? 8 : 16;
    int blockCountX = Math::max(1, (width + 3) / 4);
    int blockCountY = Math::max(1, (height + 3) / 4);
    long srcOffset = 0;

    for ( by = 0; by < blockCountY; by++ ) {
        for ( bx = 0; bx < blockCountX; bx++ ) {
            long alphaOffset = srcOffset;
            long colorOffset = (fmt == COMPRESSION_DXT1)
                ? srcOffset
                : srcOffset + 8;

            // Decode the 4x4 colour block (DXT1 core)
            long c0 = readUShort(srcRef, colorOffset);
            long c1 = readUShort(srcRef, colorOffset + 2);
            long lookup = readInt(srcRef, colorOffset + 4);

            int cr[4];
            int cg[4];
            int cb[4];
            int ca[4];
            decodeRgb565(c0, cr, cg, cb, 0);
            decodeRgb565(c1, cr, cg, cb, 1);
            ca[0] = 255; ca[1] = 255; ca[2] = 255; ca[3] = 255;

            if ( fmt == COMPRESSION_DXT1 ) {
                if ( c0 > c1 ) {
                    cr[2] = (2*cr[0] + cr[1]) / 3;
                    cg[2] = (2*cg[0] + cg[1]) / 3;
                    cb[2] = (2*cb[0] + cb[1]) / 3;
                    cr[3] = (cr[0] + 2*cr[1]) / 3;
                    cg[3] = (cg[0] + 2*cg[1]) / 3;
                    cb[3] = (cb[0] + 2*cb[1]) / 3;
                }
                else {
                    cr[2] = (cr[0] + cr[1]) / 2;
                    cg[2] = (cg[0] + cg[1]) / 2;
                    cb[2] = (cb[0] + cb[1]) / 2;
                    cr[3] = 0; cg[3] = 0; cb[3] = 0; ca[3] = 0;
                }
            }
            else {
                cr[2] = (2*cr[0] + cr[1]) / 3;
                cg[2] = (2*cg[0] + cg[1]) / 3;
                cb[2] = (2*cb[0] + cb[1]) / 3;
                cr[3] = (cr[0] + 2*cr[1]) / 3;
                cg[3] = (cg[0] + 2*cg[1]) / 3;
                cb[3] = (cb[0] + 2*cb[1]) / 3;
            }

            for ( py = 0; py < 4; py++ ) {
                for ( px = 0; px < 4; px++ ) {
                    int pixX = bx * 4 + px;
                    int pixY = by * 4 + py;
                    if ( pixX >= width || pixY >= height ) {
                        continue;
                    }
                    int idx = (int)((lookup >> (2 * (py * 4 + px))) & 0x3L);
                    long dstBase = ((long)pixY * width + pixX) * 4;

                    rgba.get(dstBase + 0) = (unsigned char)cr[idx];
                    rgba.get(dstBase + 1) = (unsigned char)cg[idx];
                    rgba.get(dstBase + 2) = (unsigned char)cb[idx];

                    if ( fmt == COMPRESSION_DXT1 ) {
                        rgba.get(dstBase + 3) = (unsigned char)ca[idx];
                    }
                    else if ( fmt == COMPRESSION_DXT3 ) {
                        // 4-bit alpha per pixel packed in first 8 bytes
                        int alphaShift = (py * 4 + px) * 4;
                        int alphaVal = (srcRef[alphaOffset + alphaShift / 8] >>
                            (alphaShift % 8)) & 0xF;
                        rgba.get(dstBase + 3) =
                            (unsigned char)((alphaVal << 4) | alphaVal);
                    }
                    else {
                        // DXT5: interpolated alpha
                        int a0 = srcRef[alphaOffset] & 0xFF;
                        int a1 = srcRef[alphaOffset + 1] & 0xFF;
                        int aTable[8];
                        buildAlphaTable(a0, a1, aTable);
                        int aIdx = readAlphaIndex(srcRef, alphaOffset + 2,
                            py * 4 + px);
                        rgba.get(dstBase + 3) = (unsigned char)aTable[aIdx];
                    }
                }
            }

            srcOffset += blockSize;
        }
    }

    return rgba;
}

long RGBAImageCompressed::readUShort(const unsigned char* dataRef, long offset)
{
    return (long)(dataRef[offset] & 0xFF) | ((long)(dataRef[offset + 1] & 0xFF) << 8);
}

long RGBAImageCompressed::readInt(const unsigned char* dataRef, long offset)
{
    return (long)((unsigned long)(dataRef[offset] & 0xFF)
        | ((unsigned long)(dataRef[offset + 1] & 0xFF) << 8)
        | ((unsigned long)(dataRef[offset + 2] & 0xFF) << 16)
        | ((unsigned long)(dataRef[offset + 3] & 0xFF) << 24));
}

/** The 3 bit alpha index of the pixel, from the 6 bytes from offset, little
endian */
int RGBAImageCompressed::readAlphaIndex(const unsigned char* dataRef,
    long offset, int pixel)
{
    int bit = 3 * pixel;
    int byteIndex = bit / 8;
    unsigned int pair = (unsigned int)(dataRef[offset + byteIndex] & 0xFF);

    if ( byteIndex + 1 < 6 ) {
        pair |= (unsigned int)(dataRef[offset + byteIndex + 1] & 0xFF) << 8;
    }
    return (int)((pair >> (bit % 8)) & 0x7);
}

void RGBAImageCompressed::decodeRgb565(long packed, int rRef[4], int gRef[4],
                                       int bRef[4], int index)
{
    // C++ port note: long products (31 * 255 overflows a 16 bit int)
    rRef[index] = (int)(((packed >> 11) & 0x1FL) * 255L / 31L);
    gRef[index] = (int)(((packed >> 5) & 0x3FL) * 255L / 63L);
    bRef[index] = (int)((packed & 0x1FL) * 255L / 31L);
}

void RGBAImageCompressed::buildAlphaTable(int a0, int a1, int outTableRef[8])
{
    outTableRef[0] = a0;
    outTableRef[1] = a1;
    if ( a0 > a1 ) {
        outTableRef[2] = (6 * a0 + 1 * a1) / 7;
        outTableRef[3] = (5 * a0 + 2 * a1) / 7;
        outTableRef[4] = (4 * a0 + 3 * a1) / 7;
        outTableRef[5] = (3 * a0 + 4 * a1) / 7;
        outTableRef[6] = (2 * a0 + 5 * a1) / 7;
        outTableRef[7] = (1 * a0 + 6 * a1) / 7;
    }
    else {
        outTableRef[2] = (4 * a0 + 1 * a1) / 5;
        outTableRef[3] = (3 * a0 + 2 * a1) / 5;
        outTableRef[4] = (2 * a0 + 3 * a1) / 5;
        outTableRef[5] = (1 * a0 + 4 * a1) / 5;
        outTableRef[6] = 0;
        outTableRef[7] = 255;
    }
}
