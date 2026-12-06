#include <cstdio>
#include <cstring>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/RGBPixel.h"
RGBAImageCompressed::RGBAImageCompressed() :
    data(nullptr), xSize(0), ySize(0),
    compressionFormat(COMPRESSION_UNKNOWN), compressedDataSize(0) {
}

RGBAImageCompressed::~RGBAImageCompressed() {
    if (data != nullptr) {
        delete[] data;
        data = nullptr;
    }
}

void RGBAImageCompressed::detach() {
    if (data != nullptr) {
        delete[] data;
        data = nullptr;
    }
}

int RGBAImageCompressed::getSizeInBytes() const {
    int dataSize = (data == nullptr) ? 0 : compressedDataSize;
    return dataSize + 4 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

bool RGBAImageCompressed::init(int width, int height) {
    xSize = width;
    ySize = height;
    compressionFormat = COMPRESSION_UNKNOWN;
    compressedDataSize = 0;
    if (data != nullptr) {
        delete[] data;
    }
    data = new char[0];
    return true;
}

bool RGBAImageCompressed::initNoFill(int width, int height) {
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

    int blockWidth = java::Math::max(1, (width + 3) / 4);
    int blockHeight = java::Math::max(1, (height + 3) / 4);
    return blockWidth * blockHeight * blockSize;
}

bool RGBAImageCompressed::initCompressed(
    int width,
    int height,
    int compressionFormat_,
    char* compressedData,
    int dataSize) {
    if (width <= 0 || height <= 0 || compressedData == nullptr) {
        data = nullptr;
        xSize = 0;
        ySize = 0;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
        return false;
    }

    xSize = width;
    ySize = height;
    compressionFormat = compressionFormat_;
    compressedDataSize = calculateTopLevelDataSize(width, height, compressionFormat_);
    if (dataSize < compressedDataSize) {
        data = nullptr;
        xSize = 0;
        ySize = 0;
        compressionFormat = COMPRESSION_UNKNOWN;
        compressedDataSize = 0;
        return false;
    }

    if (data != nullptr) {
        delete[] data;
    }
    data = new char[dataSize];
    std::memcpy(data, compressedData, dataSize);
    return true;
}

void RGBAImageCompressed::setRawImage(
    int width,
    int height,
    int compressionFormat_,
    char* compressedData,
    int dataSize) {
    initCompressed(width, height, compressionFormat_, compressedData, dataSize);
}

int RGBAImageCompressed::getCompressionFormat() const {
    return compressionFormat;
}

int RGBAImageCompressed::getCompressedDataSize() const {
    return compressedDataSize;
}

char* RGBAImageCompressed::getRawImage() const {
    if (data == nullptr) {
        return nullptr;
    }
    char* copy = new char[compressedDataSize];
    std::memcpy(copy, data, compressedDataSize);
    return copy;
}

const char* RGBAImageCompressed::getRawImageDirectBuffer() const {
    return data;
}

void RGBAImageCompressed::reportUnsupportedPixelAccess(const char* method) const {
    fprintf(stderr, "FATAL_ERROR in %s: Pixel access is not implemented for RGBAImageCompressed.\n", method);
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

java::ArrayList<unsigned char> RGBAImageCompressed::decompressToRgba() const
{
    java::ArrayList<unsigned char> rgba;
    int fmt = compressionFormat;
    if ( data == nullptr ) {
        return rgba;
    }
    if ( fmt != COMPRESSION_DXT1 &&
         fmt != COMPRESSION_DXT3 &&
         fmt != COMPRESSION_DXT5 ) {
        Logger::reportMessage(java::String(), Logger::ERROR,
            "decompressToRgba",
            java::String("Cannot decompress format: ") +
            java::String::valueOf(fmt));
        return rgba;
    }

    int width = xSize;
    int height = ySize;
    const unsigned char* src = reinterpret_cast<const unsigned char*>(data);
    long rgbaSize = (long)width * (long)height * 4L;
    rgba.ensureCapacity(rgbaSize);
    for ( long k = 0; k < rgbaSize; k++ ) {
        rgba.add(0);
    }

    int blockSize = (fmt == COMPRESSION_DXT1) ? 8 : 16;
    int blockCountX = java::Math::max(1, (width + 3) / 4);
    int blockCountY = java::Math::max(1, (height + 3) / 4);
    int srcOffset = 0;

    for ( int by = 0; by < blockCountY; by++ ) {
        for ( int bx = 0; bx < blockCountX; bx++ ) {
            int alphaOffset = srcOffset;
            int colorOffset = (fmt == COMPRESSION_DXT1)
                ? srcOffset
                : srcOffset + 8;

            // Decode the 4x4 colour block (DXT1 core)
            int c0 = readUShort(src, colorOffset);
            int c1 = readUShort(src, colorOffset + 2);
            int lookup = readInt(src, colorOffset + 4);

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

            for ( int py = 0; py < 4; py++ ) {
                for ( int px = 0; px < 4; px++ ) {
                    int pixX = bx * 4 + px;
                    int pixY = by * 4 + py;
                    if ( pixX >= width || pixY >= height ) {
                        continue;
                    }
                    int idx = (lookup >> (2 * (py * 4 + px))) & 0x3;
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
                        int alphaVal = (src[alphaOffset + alphaShift / 8] >>
                            (alphaShift % 8)) & 0xF;
                        rgba.get(dstBase + 3) =
                            (unsigned char)((alphaVal << 4) | alphaVal);
                    }
                    else {
                        // DXT5: interpolated alpha
                        int a0 = src[alphaOffset] & 0xFF;
                        int a1 = src[alphaOffset + 1] & 0xFF;
                        int aTable[8];
                        buildAlphaTable(a0, a1, aTable);
                        unsigned long long alphaBits =
                            readAlphaBits(src, alphaOffset + 2);
                        int aIdx = (int)((alphaBits >> (3 * (py * 4 + px))) &
                            0x7ULL);
                        rgba.get(dstBase + 3) = (unsigned char)aTable[aIdx];
                    }
                }
            }

            srcOffset += blockSize;
        }
    }

    return rgba;
}

int RGBAImageCompressed::readUShort(const unsigned char* data, int offset)
{
    return (data[offset] & 0xFF) | ((data[offset + 1] & 0xFF) << 8);
}

int RGBAImageCompressed::readInt(const unsigned char* data, int offset)
{
    return (int)((unsigned int)(data[offset] & 0xFF)
        | ((unsigned int)(data[offset + 1] & 0xFF) << 8)
        | ((unsigned int)(data[offset + 2] & 0xFF) << 16)
        | ((unsigned int)(data[offset + 3] & 0xFF) << 24));
}

/** The 6 bytes from offset, little endian */
unsigned long long RGBAImageCompressed::readAlphaBits(
    const unsigned char* data, int offset)
{
    unsigned long long v = 0;
    for ( int i = 0; i < 6; i++ ) {
        v |= ((unsigned long long)(data[offset + i] & 0xFF)) << (8 * i);
    }
    return v;
}

void RGBAImageCompressed::decodeRgb565(int packed, int r[4], int g[4],
                                       int b[4], int index)
{
    r[index] = ((packed >> 11) & 0x1F) * 255 / 31;
    g[index] = ((packed >> 5) & 0x3F) * 255 / 63;
    b[index] = (packed & 0x1F) * 255 / 31;
}

void RGBAImageCompressed::buildAlphaTable(int a0, int a1, int outTable[8])
{
    outTable[0] = a0;
    outTable[1] = a1;
    if ( a0 > a1 ) {
        outTable[2] = (6 * a0 + 1 * a1) / 7;
        outTable[3] = (5 * a0 + 2 * a1) / 7;
        outTable[4] = (4 * a0 + 3 * a1) / 7;
        outTable[5] = (3 * a0 + 4 * a1) / 7;
        outTable[6] = (2 * a0 + 5 * a1) / 7;
        outTable[7] = (1 * a0 + 6 * a1) / 7;
    }
    else {
        outTable[2] = (4 * a0 + 1 * a1) / 5;
        outTable[3] = (3 * a0 + 2 * a1) / 5;
        outTable[4] = (2 * a0 + 3 * a1) / 5;
        outTable[5] = (1 * a0 + 4 * a1) / 5;
        outTable[6] = 0;
        outTable[7] = 255;
    }
}
