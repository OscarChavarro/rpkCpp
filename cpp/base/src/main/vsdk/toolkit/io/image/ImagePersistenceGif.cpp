#include "java/io/BufferedInputStream.h"
#include "java/io/FileInputStream.h"
#include "java/io/IOException.h"
#include "java/util/ArrayList.txx"
#include "java/util/Collections.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/image/ImagePersistenceGif.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBImageUncompressed.h"

ImagePersistenceGif::ImagePersistenceGif() :
    xSize(0), ySize(0), transparent(false), transparentIndex(0)
{
}

bool
ImagePersistenceGif::rgbFormatSupported(const java::String& fileExtension) const
{
    return fileExtension.equals("gif");
}

bool
ImagePersistenceGif::rgbaFormatSupported(const java::String& fileExtension) const
{
    return fileExtension.equals("gif");
}

int
ImagePersistenceGif::getXSize() const
{
    return xSize;
}

int
ImagePersistenceGif::getYSize() const
{
    return ySize;
}

bool
ImagePersistenceGif::readByte(java::InputStream& dis, int* value)
{
    *value = dis.read();
    return *value >= 0;
}

bool
ImagePersistenceGif::readShortLE(java::InputStream& dis, int* value)
{
    int low;
    int high;
    if ( !readByte(dis, &low) || !readByte(dis, &high) ) {
        return false;
    }
    *value = low | (high << 8);
    return true;
}

/**
Reads the color table announced by the packed fields of a logical screen or
image descriptor (2 to 256 entries of red, green and blue), if any.
*/
bool
ImagePersistenceGif::readColorTable(java::InputStream& dis, int packedFields,
                                    java::ArrayList<unsigned char>& table)
{
    if ( (packedFields & COLOR_TABLE_FLAG) == 0 ) {
        return true;
    }
    int entries = 1 << ((packedFields & 0x07) + 1);
    table.clear();
    table.ensureCapacity(entries * 3);
    for ( int i = 0; i < entries * 3; i++ ) {
        int value;
        if ( !readByte(dis, &value) ) {
            return false;
        }
        table.add(static_cast<unsigned char>(value));
    }
    return true;
}

/**
Reads a sequence of data sub-blocks up to its terminator (a block of size 0),
appending their bytes to data, or skipping them if data is null.
*/
bool
ImagePersistenceGif::readSubBlocks(java::InputStream& dis,
                                   java::ArrayList<unsigned char>* data)
{
    int size;
    while ( readByte(dis, &size) ) {
        if ( size == 0 ) {
            return true;
        }
        for ( int i = 0; i < size; i++ ) {
            int value;
            if ( !readByte(dis, &value) ) {
                return false;
            }
            if ( data != nullptr ) {
                data->add(static_cast<unsigned char>(value));
            }
        }
    }
    return false;
}

/**
The graphic control extension (GIF89a) tells the transparent color of the
image that follows it.
*/
bool
ImagePersistenceGif::readGraphicControl(java::InputStream& dis)
{
    java::ArrayList<unsigned char> fields;
    if ( !readSubBlocks(dis, &fields) ) {
        return false;
    }
    if ( fields.size() >= 4 ) {
        transparent = (fields.get(0) & 0x01) != 0;
        transparentIndex = fields.get(3);
    }
    return true;
}

/**
The row of the image of the n-th decoded row: interlaced images send every
8th row from 0, every 8th row from 4, every 4th row from 2 and then the odd
rows.
*/
int
ImagePersistenceGif::imageRow(int decodedRow, bool interlaced) const
{
    if ( !interlaced ) {
        return decodedRow;
    }
    static const int START[4] = {0, 4, 2, 1};
    static const int STEP[4] = {8, 8, 4, 2};
    for ( int pass = 0; pass < 4; pass++ ) {
        int rows = ySize > START[pass] ?
            (ySize - START[pass] + STEP[pass] - 1) / STEP[pass] : 0;
        if ( decodedRow < rows ) {
            return START[pass] + decodedRow * STEP[pass];
        }
        decodedRow -= rows;
    }
    return decodedRow;
}

/**
Decodes the variable length LZW codes (least significant bit first) of the
image into its color indices. Pixels the data lacks keep index 0, as codes
beyond the end of the image are ignored.
*/
void
ImagePersistenceGif::decode(const java::ArrayList<unsigned char>& codes,
                            int minCodeSize, bool interlaced)
{
    long pixelCount = static_cast<long>(xSize) * ySize;
    indices = java::Collections::nCopies<unsigned char>(
        static_cast<size_t>(pixelCount), static_cast<unsigned char>(0));
    java::ArrayList<short> prefix = java::Collections::nCopies<short>(
        static_cast<size_t>(MAX_CODES), static_cast<short>(0));
    java::ArrayList<unsigned char> suffix =
        java::Collections::nCopies<unsigned char>(
            static_cast<size_t>(MAX_CODES), static_cast<unsigned char>(0));
    java::ArrayList<unsigned char> stack =
        java::Collections::nCopies<unsigned char>(
            static_cast<size_t>(MAX_CODES + 1), static_cast<unsigned char>(0));

    int clearCode = 1 << minCodeSize;
    int endCode = clearCode + 1;
    for ( int i = 0; i < clearCode; i++ ) {
        suffix.get(i) = static_cast<unsigned char>(i);
    }
    int codeSize = minCodeSize + 1;
    int nextCode = clearCode + 2;
    int previous = -1;
    int first = 0;

    long pixel = 0;
    long bitBuffer = 0;
    int bitCount = 0;
    long position = 0;
    while ( pixel < pixelCount ) {
        while ( bitCount < codeSize && position < codes.size() ) {
            bitBuffer |= static_cast<long>(codes.get(position++)) << bitCount;
            bitCount += 8;
        }
        if ( bitCount < codeSize ) {
            break;
        }
        int code = static_cast<int>(bitBuffer & ((1L << codeSize) - 1));
        bitBuffer >>= codeSize;
        bitCount -= codeSize;

        if ( code == clearCode ) {
            codeSize = minCodeSize + 1;
            nextCode = clearCode + 2;
            previous = -1;
            continue;
        }
        if ( code == endCode ) {
            break;
        }
        if ( previous < 0 ) {
            if ( code >= clearCode ) {
                break;
            }
            first = code;
            previous = code;
            indices.get(pixel++) = static_cast<unsigned char>(code);
            continue;
        }

        // The string of the code, from its last byte to its first one
        int incoming = code;
        int top = 0;
        if ( code > nextCode || (code == nextCode && nextCode >= MAX_CODES) ) {
            break;
        }
        if ( code == nextCode ) {
            // Not yet in the table: the previous string and its first byte
            stack.get(top++) = static_cast<unsigned char>(first);
            code = previous;
        }
        while ( code >= clearCode ) {
            stack.get(top++) = suffix.get(code);
            code = prefix.get(code);
        }
        first = code;
        stack.get(top++) = static_cast<unsigned char>(first);
        while ( top > 0 && pixel < pixelCount ) {
            indices.get(pixel++) = stack.get(--top);
        }

        if ( nextCode < MAX_CODES ) {
            prefix.get(nextCode) = static_cast<short>(previous);
            suffix.get(nextCode) = static_cast<unsigned char>(first);
            nextCode++;
            if ( nextCode == (1 << codeSize) && codeSize < 12 ) {
                codeSize++;
            }
        }
        previous = incoming;
    }

    if ( interlaced ) {
        java::ArrayList<unsigned char> decoded = indices;
        for ( int row = 0; row < ySize; row++ ) {
            long source = static_cast<long>(row) * xSize;
            long target = static_cast<long>(imageRow(row, true)) * xSize;
            for ( int x = 0; x < xSize; x++ ) {
                indices.get(target + x) = decoded.get(source + x);
            }
        }
    }
}

/**
@return null if the file is a GIF image this class reads, and otherwise why
it is not
*/
const char*
ImagePersistenceGif::open(const java::File& srcFile)
{
    static const char* const IO_ERROR = "I/O Error while reading the image";
    java::FileInputStream input(srcFile.getPath().c_str());
    java::BufferedInputStream dis(&input);

    char signature[7];
    for ( int i = 0; i < 6; i++ ) {
        int value;
        if ( !readByte(dis, &value) ) {
            return IO_ERROR;
        }
        signature[i] = static_cast<char>(value);
    }
    signature[6] = '\0';
    if ( !java::String(signature).equals("GIF87a") &&
         !java::String(signature).equals("GIF89a") ) {
        return "Not a GIF image";
    }

    int screenWidth;
    int screenHeight;
    int packedFields;
    int value;
    if ( !readShortLE(dis, &screenWidth) || !readShortLE(dis, &screenHeight) ||
         !readByte(dis, &packedFields) || !readByte(dis, &value) ||
         !readByte(dis, &value) ) {
        return IO_ERROR;
    }
    java::ArrayList<unsigned char> globalTable;
    if ( !readColorTable(dis, packedFields, globalTable) ) {
        return IO_ERROR;
    }

    transparent = false;
    int introducer;
    while ( readByte(dis, &introducer) ) {
        if ( introducer == TRAILER ) {
            return "GIF file without images";
        }
        if ( introducer == EXTENSION_INTRODUCER ) {
            int label;
            if ( !readByte(dis, &label) ) {
                return IO_ERROR;
            }
            bool read = label == GRAPHIC_CONTROL_LABEL ?
                readGraphicControl(dis) : readSubBlocks(dis, nullptr);
            if ( !read ) {
                return IO_ERROR;
            }
            continue;
        }
        if ( introducer != IMAGE_SEPARATOR ) {
            return "Unknown GIF block";
        }

        int left;
        int top;
        if ( !readShortLE(dis, &left) || !readShortLE(dis, &top) ||
             !readShortLE(dis, &xSize) || !readShortLE(dis, &ySize) ||
             !readByte(dis, &packedFields) ) {
            return IO_ERROR;
        }
        if ( xSize <= 0 || ySize <= 0 ) {
            return "GIF image without pixels";
        }
        palette = globalTable;
        if ( !readColorTable(dis, packedFields, palette) ) {
            return IO_ERROR;
        }
        int minCodeSize;
        if ( !readByte(dis, &minCodeSize) ) {
            return IO_ERROR;
        }
        if ( minCodeSize < 1 || minCodeSize > 11 ) {
            return "Wrong LZW code size in GIF image";
        }
        java::ArrayList<unsigned char> codes;
        if ( !readSubBlocks(dis, &codes) ) {
            return IO_ERROR;
        }
        decode(codes, minCodeSize, (packedFields & INTERLACE_FLAG) != 0);
        return nullptr;
    }
    return IO_ERROR;
}

bool
ImagePersistenceGif::openOrReport(const java::File& inFileFd)
{
    const char* problem;
    try {
        problem = open(inFileFd);
    }
    catch ( const java::IOException& ) {
        problem = "I/O Error while reading the image";
    }
    if ( problem != nullptr ) {
        Logger::reportMessage("ImagePersistenceGif", Logger::ERROR,
            "openOrReport", java::String(problem) + ": " + inFileFd.getPath());
        return false;
    }
    return true;
}

/**
The color of a pixel: black if its index is outside of the color table.
*/
void
ImagePersistenceGif::colorOf(int x, int y, unsigned char* rgb) const
{
    long entry = static_cast<long>(
        indices.get(static_cast<long>(y) * xSize + x)) * 3;
    for ( int i = 0; i < 3; i++ ) {
        rgb[i] = entry + 2 < palette.size() ? palette.get(entry + i) : 0;
    }
}

RGBImageUncompressed*
ImagePersistenceGif::importRGB(const java::File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return nullptr;
    }

    RGBImageUncompressed* img = new RGBImageUncompressed();
    img->init(xSize, ySize);
    unsigned char rgb[3];
    for ( int y = 0; y < ySize; y++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            colorOf(x, y, rgb);
            img->putPixel(x, y, static_cast<char>(rgb[0]),
                          static_cast<char>(rgb[1]),
                          static_cast<char>(rgb[2]));
        }
    }
    return img;
}

RGBAImageUncompressed*
ImagePersistenceGif::importRGBA(const java::File& inFileFd)
{
    if ( !openOrReport(inFileFd) ) {
        return nullptr;
    }

    RGBAImageUncompressed* img = new RGBAImageUncompressed();
    img->init(xSize, ySize);
    unsigned char rgb[3];
    for ( int y = 0; y < ySize; y++ ) {
        for ( int x = 0; x < xSize; x++ ) {
            colorOf(x, y, rgb);
            bool clear = transparent && indices.get(
                static_cast<long>(y) * xSize + x) == transparentIndex;
            img->putPixel(x, y, static_cast<char>(rgb[0]),
                          static_cast<char>(rgb[1]),
                          static_cast<char>(rgb[2]),
                          static_cast<char>(clear ? 0 : 255));
        }
    }
    return img;
}
