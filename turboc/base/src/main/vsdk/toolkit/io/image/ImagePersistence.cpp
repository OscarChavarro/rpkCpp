#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "java/io/BufferedInputStream.h"
#include "java/io/BufferedOutputStream.h"
#include "java/io/File.h"
#include "java/io/FileInputStream.h"
#include "java/io/FileOutputStream.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/palette/GrayScalePalette.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageCompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/io/image/ImagePersistence.h"
#include "vsdk/toolkit/io/image/ImagePersistenceRgbe.h"
#include "vsdk/toolkit/io/image/ImagePersistenceTarga.h"
#include "vsdk/toolkit/media/image/RGBImageFloatUncompressed.h"
/// BORROW: `dataRef`: valid during the call; never deleted here.
int readIntLE(const unsigned char* dataRef, int offset) {
    return (dataRef[offset] & 0xFF) |
           ((dataRef[offset + 1] & 0xFF) << 8) |
           ((dataRef[offset + 2] & 0xFF) << 16) |
           ((dataRef[offset + 3] & 0xFF) << 24);
}

/// BORROW: `fourCCRef`: valid during the call; never deleted here.
int ddsFourCCToCompressionFormat(const char fourCCRef[5]) {
    if (strncmp(fourCCRef, "DXT1", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT1;
    }
    if (strncmp(fourCCRef, "DXT3", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT3;
    }
    if (strncmp(fourCCRef, "DXT5", 4) == 0) {
        return RGBAImageCompressed::COMPRESSION_DXT5;
    }
    return RGBAImageCompressed::COMPRESSION_UNKNOWN;
}

/// BORROW: `pRef`: valid during the call; never deleted here.
unsigned short readU16BE(const unsigned char* pRef) {
    return (unsigned short)((pRef[0] << 8) | pRef[1]);
}

/// BORROW: `pRef`: valid during the call; never deleted here.
unsigned int readU32BE(const unsigned char* pRef) {
    return ((unsigned int)pRef[0] << 24) |
           ((unsigned int)pRef[1] << 16) |
           ((unsigned int)pRef[2] << 8) |
           ((unsigned int)pRef[3]);
}

/// OWN (return): new object; the caller deletes it.
IndexedColorImageUncompressed* importSgiIndexed(const File& inImageFd)
{
    String filePath = inImageFd.getPath();
    const String platformName = File::toPlatformName(filePath);
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fRef = fopen(platformName.c_str(), "rb");
    if (fRef == NULL) return NULL;

    unsigned char header[512];
    if (fread(header, 1, sizeof(header), fRef) != sizeof(header)) {
        fclose(fRef);
        return NULL;
    }

    const unsigned short magic = readU16BE(&header[0]);
    const unsigned char storageFormat = header[2];
    const unsigned char bytesPerChannel = header[3];
    const unsigned short dimensions = readU16BE(&header[4]);
    const unsigned short xSize = readU16BE(&header[6]);
    const unsigned short ySize = readU16BE(&header[8]);
    const unsigned short channels = readU16BE(&header[10]);
    const unsigned int colormapId = readU32BE(&header[104]);

    if (magic != 474 || storageFormat != 0x01 || bytesPerChannel != 1 ||
        dimensions < 2 || channels != 1 || colormapId != 0 || xSize == 0 || ySize == 0) {
        fclose(fRef);
        return NULL;
    }

    const int tables = (int)ySize * (int)channels;
    ArrayList<unsigned int> starts;
    starts.ensureCapacity((long int)tables);
    long i;
    for (i = 0; i < (long int)tables; i++) starts.add(0u);
    ArrayList<unsigned int> lengths;
    lengths.ensureCapacity((long int)tables);
    for (i = 0; i < (long int)tables; i++) lengths.add(0u);
    ArrayList<unsigned char> tmp;
    tmp.ensureCapacity((long int)tables * 4);
    for (i = 0; i < (long int)tables * 4; i++) tmp.add(0u);
    if (fread(ArrayListStorage<unsigned char>::data(tmp), 1, (size_t)tmp.size(), fRef) != (size_t)tmp.size()) {
        fclose(fRef);
        return NULL;
    }
    for (i = 0; i < tables; i++) starts.get((long int)i) = readU32BE(&tmp.get((long int)i * 4));
    if (fread(ArrayListStorage<unsigned char>::data(tmp), 1, (size_t)tmp.size(), fRef) != (size_t)tmp.size()) {
        fclose(fRef);
        return NULL;
    }
    for (i = 0; i < tables; i++) lengths.get((long int)i) = readU32BE(&tmp.get((long int)i * 4));

    /// OWN: deleted in this function, returned to the caller.
    IndexedColorImageUncompressed* img = new IndexedColorImageUncompressed(new GrayScalePalette());
    if (!img->init((int)xSize, (int)ySize)) {
        delete img;
        fclose(fRef);
        return NULL;
    }

    for (int y = 0; y < (int)ySize; y++) {
        const unsigned int start = starts.get((long int)y);
        const unsigned int length = lengths.get((long int)y);
        if (length == 0) continue;
        if (fseek(fRef, (long)start, SEEK_SET) != 0) continue;
        ArrayList<unsigned char> line;
        line.ensureCapacity((long int)length);
        for (long int li = 0; li < (long int)length; li++) line.add(0u);
        if (fread(ArrayListStorage<unsigned char>::data(line), 1, length, fRef) != length) continue;

        int x = 0;
        for (unsigned int pos = 0; pos < length && x < (int)xSize; pos++) {
            BOOLEAN literal = (line.get((long int)pos) & 0x80) != 0;
            int count = (line.get((long int)pos) & 0x7F);
            if (count == 0) break;

            if (literal) {
                for (i = 0; i < count && x < (int)xSize; i++) {
                    pos++;
                    if (pos >= length) break;
                    img->putPixel(x, (int)ySize - y - 1, (char)line.get((long int)pos));
                    x++;
                }
            }
            else {
                pos++;
                if (pos >= length) break;
                char v = (char)line.get((long int)pos);
                for (i = 0; i < count && x < (int)xSize; i++) {
                    img->putPixel(x, (int)ySize - y - 1, v);
                    x++;
                }
            }
        }
    }

    fclose(fRef);
    return img;
}

/// OWN (return): new object; the caller deletes it.
RGBAImageCompressed* importDDSCompressed(const File& inImageFd) {
    String filePath = inImageFd.getPath();
    const String platformName = File::toPlatformName(filePath);
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fRef = fopen(platformName.c_str(), "rb");
    if (fRef == NULL) {
        fprintf(stderr, "Error: could not open DDS file \"%s\"\\n", filePath.c_str());
        return NULL;
    }

    fseek(fRef, 0, SEEK_END);
    long fileSize = ftell(fRef);
    fseek(fRef, 0, SEEK_SET);
    if (fileSize < 128) {
        fclose(fRef);
        fprintf(stderr, "Error: DDS file too short\\n");
        return NULL;
    }

    ArrayList<unsigned char> fileData;
    fileData.ensureCapacity((long int)fileSize);
    for (long int i = 0; i < (long int)fileSize; i++) fileData.add(0u);
    size_t readCount = fread(ArrayListStorage<unsigned char>::data(fileData), 1, (size_t)fileData.size(), fRef);
    fclose(fRef);
    if (readCount != (size_t)fileData.size()) {
        fprintf(stderr, "Error: could not read complete DDS file\\n");
        return NULL;
    }

    if (fileData.get(0) != 'D' || fileData.get(1) != 'D' ||
        fileData.get(2) != 'S' || fileData.get(3) != (unsigned char)' ') {
        fprintf(stderr, "Error: DDS signature not recognized\\n");
        return NULL;
    }

    int headerSize = readIntLE(ArrayListStorage<unsigned char>::data(fileData), 4);
    if (headerSize != 124) {
        fprintf(stderr, "Error: DDS header size not recognized\\n");
        return NULL;
    }

    int height = readIntLE(ArrayListStorage<unsigned char>::data(fileData), 12);
    int width = readIntLE(ArrayListStorage<unsigned char>::data(fileData), 16);
    int pixelFormatFlags = readIntLE(ArrayListStorage<unsigned char>::data(fileData), 80);
    char fourCC[5] = {0, 0, 0, 0, 0};
    memcpy(fourCC, ArrayListStorage<unsigned char>::data(fileData) + 84, 4);

    if ((pixelFormatFlags & 0x04) == 0) {
        fprintf(stderr, "Error: DDS file does not use a FourCC compressed format\\n");
        return NULL;
    }

    int compressionFormat = ddsFourCCToCompressionFormat(fourCC);
    if (compressionFormat == RGBAImageCompressed::COMPRESSION_UNKNOWN) {
        fprintf(stderr, "Error: DDS compressed format not supported: %.4s\\n", fourCC);
        return NULL;
    }

    int dataOffset = 128;
    int dataSize = ((int)(fileData.size())) - dataOffset;
    if (dataSize <= 0) {
        fprintf(stderr, "Error: DDS has no payload data\\n");
        return NULL;
    }

    /// OWN: deleted in this function, returned to the caller.
    RGBAImageCompressed* image = new RGBAImageCompressed();
    if (!image->initCompressed(width, height, compressionFormat,
                               ((char*)(ArrayListStorage<unsigned char>::data(fileData) + dataOffset)),
                               dataSize)) {
        delete image;
        fprintf(stderr, "Error: could not initialize compressed DDS image\\n");
        return NULL;
    }

    return image;
}

// The headers of libjpeg up to 6b have no C++ guards
#ifdef VITRAL_WITH_JPEG
extern "C" {
#include <jpeglib.h>
}
#endif

#ifdef VITRAL_WITH_PNG
#include <png.h>
// libpng before 1.0.6 (i.e. 1.0.3 of Tru64 UNIX 5.1) has no png_jmpbuf
#ifndef png_jmpbuf
#define png_jmpbuf(png_ptr) ((png_ptr)->jmpbuf)
#endif
// Before 1.2.9 the expansions of palettes, gray levels of 1, 2 or 4 bits and
// tRNS chunks are all done by png_set_expand (its newer, specific names are
// missing in 1.0.x)
#if defined(PNG_LIBPNG_VER) && PNG_LIBPNG_VER < 10209
#define png_set_palette_to_rgb(png_ptr) png_set_expand(png_ptr)
#define png_set_expand_gray_1_2_4_to_8(png_ptr) png_set_expand(png_ptr)
#define png_set_tRNS_to_alpha(png_ptr) png_set_expand(png_ptr)
#endif
#endif

BOOLEAN ImagePersistence::isTextComment(const String& line) {
    if (line.isEmpty()) {
        return FALSE;
    }

    // The leading spaces and tabs are skipped
    int i = 0;
    while (i < line.length() &&
           (line.charAt(i) == ' ' || line.charAt(i) == '\t')) {
        i++;
    }

    return i < line.length() && line.charAt(i) == '#';
}

String* ImagePersistence::extractExtensionFromFile(const File& fd) {
    String path = fd.getName();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* pathStrRef = path.c_str();

    /// BORROW: result of `strrchr`; valid in this function; never deleted here.
    const char* lastDotRef = strrchr(pathStrRef, '.');
    if (lastDotRef != NULL && lastDotRef != pathStrRef) {
        /// OWN: deleted in this function.
        String* ext = new String(lastDotRef + 1);
        char extBuffer[256];
        strcpy(extBuffer, ext->c_str());
        for (int i = 0; i < (int)strlen(extBuffer); i++) {
            extBuffer[i] = tolower(extBuffer[i]);
        }
        delete ext;
        /// OWN: returned to the caller.
        String* result = new String(extBuffer);
        return result;
    }
    return new String("");
}

RGBImageUncompressed* ImagePersistence::importRGB(const File& inImageFd) {
    /// OWN: deleted in this function.
    String* type = extractExtensionFromFile(inImageFd);
    /// OWN: deleted in this function, returned to the caller.
    RGBImageUncompressed* retImage = NULL;

    ImagePersistenceTarga targa;
    if (targa.rgbFormatSupported(*type)) {
        delete type;
        retImage = targa.importRGB(inImageFd);
        return retImage;
    }

#ifdef VITRAL_WITH_JPEG
    if (type->equals("jpg") || type->equals("jpeg")) {
        String nameStr = inImageFd.getPath();
        /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
        const char* filenameRef = nameStr.c_str();
        const String platformName = File::toPlatformName(filenameRef);
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* infileRef = fopen(platformName.c_str(), "rb");
        if (infileRef == NULL) {
            fprintf(stderr, "Cannot open JPEG file: %s\n", filenameRef);
            delete type;
            return new RGBImageUncompressed();
        }

        struct jpeg_decompress_struct cinfo;
        struct jpeg_error_mgr jerr;
        cinfo.err = jpeg_std_error(&jerr);
        jpeg_create_decompress(&cinfo);
        jpeg_stdio_src(&cinfo, infileRef);
        jpeg_read_header(&cinfo, TRUE);

        cinfo.out_color_space = JCS_RGB;
        jpeg_start_decompress(&cinfo);

        int xSize = (int)cinfo.output_width;
        int ySize = (int)cinfo.output_height;
        int channels = (int)cinfo.output_components;

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(xSize, ySize)) {
            fprintf(stderr, "Failed to allocate image memory for JPEG\n");
            jpeg_destroy_decompress(&cinfo);
            fclose(infileRef);
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        /// OWN: deleted in this function.
        unsigned char* rowBuffer = new unsigned char[xSize * channels];
        for (int y = 0; y < ySize; y++) {
            /// BORROW: the buffer of a row of this function; valid in this loop; never deleted
            /// through it.
            JSAMPROW rowPtrRef = rowBuffer;
            jpeg_read_scanlines(&cinfo, &rowPtrRef, 1);
            for (int x = 0; x < xSize; x++) {
                unsigned char r = rowBuffer[x * channels + 0];
                unsigned char g = (channels >= 3) ? rowBuffer[x * channels + 1] : r;
                unsigned char b = (channels >= 3) ? rowBuffer[x * channels + 2] : r;
                retImage->putPixel(x, y, (char)r, (char)g, (char)b);
            }
        }
        delete[] rowBuffer;

        jpeg_finish_decompress(&cinfo);
        jpeg_destroy_decompress(&cinfo);
        fclose(infileRef);

        delete type;
        return retImage;
    }
#endif

#ifdef VITRAL_WITH_PNG
    if (type->equals("png")) {
        String pngNameStr = inImageFd.getPath();
        /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
        const char* filenameRef = pngNameStr.c_str();
        const String platformName = File::toPlatformName(filenameRef);
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* fpRef = fopen(platformName.c_str(), "rb");
        if (fpRef == NULL) {
            delete type;
            return new RGBImageUncompressed();
        }

        /// BORROW: result of `png_create_read_struct`; valid in this function; never deleted here.
        png_structp png_ptrRef = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
        if (!png_ptrRef) {
            fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }
        /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
        png_infop info_ptrRef = png_create_info_struct(png_ptrRef);
        if (!info_ptrRef) {
            png_destroy_read_struct(&png_ptrRef, NULL, NULL);
            fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }

        if (setjmp(png_jmpbuf(png_ptrRef))) {
            png_destroy_read_struct(&png_ptrRef, &info_ptrRef, NULL);
            fclose(fpRef);
            delete type;
            return new RGBImageUncompressed();
        }

        png_init_io(png_ptrRef, fpRef);
        png_read_info(png_ptrRef, info_ptrRef);

        int width = (int)png_get_image_width(png_ptrRef, info_ptrRef);
        int height = (int)png_get_image_height(png_ptrRef, info_ptrRef);
        int color_type = png_get_color_type(png_ptrRef, info_ptrRef);
        int bit_depth = png_get_bit_depth(png_ptrRef, info_ptrRef);

        if (bit_depth == 16) png_set_strip_16(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptrRef);
        if (png_get_valid(png_ptrRef, info_ptrRef, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_RGB_ALPHA || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_strip_alpha(png_ptrRef);

        png_read_update_info(png_ptrRef, info_ptrRef);

        ArrayList<unsigned char> pixels;
        pixels.ensureCapacity((long int)width * (long int)height * 3);
        long int i;
        for (i = 0; i < (long int)width * (long int)height * 3; i++) pixels.add(0u);
        ArrayList<png_bytep> row_ptrs;
        row_ptrs.ensureCapacity((long int)height);
        for (i = 0; i < (long int)height; i++) row_ptrs.add(NULL);
        int y;
        for (y = 0; y < height; y++) {
            row_ptrs.get((long int)y) = ((png_bytep)(&pixels.get((long int)y * (long int)width * 3)));
        }
        png_read_image(png_ptrRef, ArrayListStorage<png_bytep>::data(row_ptrs));

        png_destroy_read_struct(&png_ptrRef, &info_ptrRef, NULL);
        fclose(fpRef);

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(width, height)) {
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        long int pos = 0;
        for (y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                retImage->putPixel(x, y,
                    (char)pixels.get(pos + 0),
                    (char)pixels.get(pos + 1),
                    (char)pixels.get(pos + 2));
                pos += 3;
            }
        }

        delete type;
        return retImage;
    }
#endif

    if (type->equals("ppm")) {
        String ppmNameStr = inImageFd.getPath();
        FileInputStream fis(ppmNameStr.c_str());
        BufferedInputStream bis(&fis);

        BOOLEAN exit = FALSE;
        /// OWN: deleted in this function.
        char* lineStr = NULL;
        int stage = 1;
        int xSize = 0, ySize = 0;
        int i = 0;

        do {
            if (lineStr != NULL) {
                free(lineStr);
            }
            lineStr = FilePersistenceElement::readAsciiLine(bis);

            if (lineStr == NULL) {
                break;
            }

            if (strcmp(lineStr, "255") == 0) {
                exit = TRUE;
            }

            if (isTextComment(String(lineStr))) {
                continue;
            }

            switch (stage) {
                case 1:
                    if (strncmp(lineStr, "P6", 2) != 0) {
                        delete type;
                        free(lineStr);
                        fprintf(stderr, "Error reading internal PPM file subformat\n");
                        return new RGBImageUncompressed();
                    }
                    stage++;
                    break;

                case 2:
                    if (lineStr[0] == '#') {
                    } else {
                        char lineCopy[256];
                        strncpy(lineCopy, lineStr, sizeof(lineCopy) - 1);
                        lineCopy[sizeof(lineCopy) - 1] = '\0';

                        /// BORROW: result of `strtok`; valid in this function; never deleted here.
                        char* tokenRef = strtok(lineCopy, " \t");
                        if (tokenRef != NULL) {
                            xSize = atoi(tokenRef);
                            tokenRef = strtok(NULL, " \t");
                            if (tokenRef != NULL) {
                                ySize = atoi(tokenRef);
                            }
                        }
                        stage++;
                    }
                    break;
            }
        } while (!exit);

        if (lineStr != NULL) {
            free(lineStr);
        }

        if (xSize <= 0 || ySize <= 0) {
            fprintf(stderr, "Invalid image dimensions\n");
            delete type;
            return new RGBImageUncompressed();
        }

        retImage = new RGBImageUncompressed();
        if (!retImage->initNoFill(xSize, ySize)) {
            fprintf(stderr, "Failed to allocate image memory\n");
            delete retImage;
            delete type;
            return new RGBImageUncompressed();
        }

        // The rows of the file start at the top one (y = 0)
        /// OWN: deleted in this function.
        char* barr = new char[xSize * 3];
        for (i = 0; i < ySize; i++) {
            /// BORROW: the buffer of a row of this function, as unsigned bytes; valid in this loop;
            /// never deleted through it.
            unsigned char* ubarrRef = (unsigned char*)barr;
            FilePersistenceElement::readBytes(bis, ubarrRef, xSize * 3);
            for (int x = 0; x < xSize; x++) {
                retImage->putPixel(x, i, barr[x*3], barr[x*3+1], barr[x*3+2]);
            }
        }

        delete[] barr;

        delete type;
        return retImage;
    }

    delete type;
    return new RGBImageUncompressed();
}

IndexedColorImageUncompressed* ImagePersistence::importIndexedColor(const File& inImageFd)
{
    /// OWN: deleted in this function.
    String* type = extractExtensionFromFile(inImageFd);
    if (type->equals("bw") || type->equals("sgi")) {
        // Not named sgi: IRIX compilers predefine sgi (as mips and unix)
        /// OWN: returned to the caller.
        IndexedColorImageUncompressed* sgiImage = importSgiIndexed(inImageFd);
        delete type;
        if (sgiImage != NULL) {
            return sgiImage;
        }
        return new IndexedColorImageUncompressed(new GrayScalePalette());
    }
    delete type;

    /// OWN: deleted in this function.
    RGBImageUncompressed* rgb = importRGB(inImageFd);
    /// OWN: returned to the caller.
    IndexedColorImageUncompressed* indexed = new IndexedColorImageUncompressed();
    if (rgb == NULL || rgb->getXSize() <= 0 || rgb->getYSize() <= 0) {
        if (rgb != NULL) delete rgb;
        return indexed;
    }

    indexed->init(rgb->getXSize(), rgb->getYSize());
    for (int y = 0; y < rgb->getYSize(); y++) {
        for (int x = 0; x < rgb->getXSize(); x++) {
            /// OWN: deleted in this function.
            RGBPixel* p = rgb->getPixelRgb(x, y);
            if (p != NULL) {
                int r = (unsigned char)p->getR();
                int g = (unsigned char)p->getG();
                int b = (unsigned char)p->getB();
                int luma = (299 * r + 587 * g + 114 * b) / 1000;
                indexed->putPixel(x, y, (char)luma);
                delete p;
            }
        }
    }

    delete rgb;
    return indexed;
}

RGBAImageUncompressed* ImagePersistence::importRGBA(const File& inImageFd) {
    {
        /// OWN: deleted in this function.
        String* type = extractExtensionFromFile(inImageFd);
        ImagePersistenceTarga targa;
        BOOLEAN isTarga = targa.rgbaFormatSupported(*type);
        delete type;
        if (isTarga) {
            /// OWN: returned to the caller.
            RGBAImageUncompressed* image = targa.importRGBA(inImageFd);
            return image;
        }
    }
#ifdef VITRAL_WITH_PNG
    /// OWN: deleted in this function.
    String* type = extractExtensionFromFile(inImageFd);
    BOOLEAN isPng = type->equals("png");
    delete type;
    if (isPng) {
        String pngNameStr = inImageFd.getPath();
        const String platformName = File::toPlatformName(pngNameStr);
        /// BORROW: result of `fopen`; valid in this function; never deleted here.
        FILE* fpRef = fopen(platformName.c_str(), "rb");
        if (!fpRef) {
            fprintf(stderr, "Cannot open PNG file: %s\n", pngNameStr.c_str());
            return NULL;
        }
        /// BORROW: result of `png_create_read_struct`; valid in this function; never deleted here.
        png_structp png_ptrRef = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
        /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
        png_infop info_ptrRef = png_ptrRef ? png_create_info_struct(png_ptrRef) : NULL;
        if (!png_ptrRef || !info_ptrRef) {
            png_destroy_read_struct(&png_ptrRef, NULL, NULL);
            fclose(fpRef);
            return NULL;
        }
        if (setjmp(png_jmpbuf(png_ptrRef))) {
            png_destroy_read_struct(&png_ptrRef, &info_ptrRef, NULL);
            fclose(fpRef);
            return NULL;
        }
        png_init_io(png_ptrRef, fpRef);
        png_read_info(png_ptrRef, info_ptrRef);

        int width = (int)png_get_image_width(png_ptrRef, info_ptrRef);
        int height = (int)png_get_image_height(png_ptrRef, info_ptrRef);
        int color_type = png_get_color_type(png_ptrRef, info_ptrRef);
        int bit_depth = png_get_bit_depth(png_ptrRef, info_ptrRef);

        // Everything to 8 bits RGBA: files without alpha are opaque
        if (bit_depth == 16) png_set_strip_16(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_PALETTE) png_set_palette_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY && bit_depth < 8) png_set_expand_gray_1_2_4_to_8(png_ptrRef);
        if (png_get_valid(png_ptrRef, info_ptrRef, PNG_INFO_tRNS)) png_set_tRNS_to_alpha(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_GRAY || color_type == PNG_COLOR_TYPE_GRAY_ALPHA) png_set_gray_to_rgb(png_ptrRef);
        if (color_type == PNG_COLOR_TYPE_RGB || color_type == PNG_COLOR_TYPE_GRAY ||
            color_type == PNG_COLOR_TYPE_PALETTE) {
            png_set_filler(png_ptrRef, 0xFF, PNG_FILLER_AFTER);
        }
        png_read_update_info(png_ptrRef, info_ptrRef);

        /// OWN: deleted in this function.
        unsigned char* pixels =
            new unsigned char[(size_t)width * (size_t)height * 4];
        /// OWN: deleted in this function.
        png_bytep* rows = new png_bytep[(size_t)height];
        int y;
        for (y = 0; y < height; y++) {
            rows[y] = &pixels[(size_t)y * (size_t)width * 4];
        }
        png_read_image(png_ptrRef, rows);
        png_destroy_read_struct(&png_ptrRef, &info_ptrRef, NULL);
        fclose(fpRef);
        delete[] rows;

        /// OWN: deleted in this function, returned to the caller.
        RGBAImageUncompressed* retImage = new RGBAImageUncompressed();
        if (!retImage->init(width, height)) {
            delete retImage;
            delete[] pixels;
            return NULL;
        }
        size_t pos = 0;
        for (y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                retImage->putPixel(x, y, (char)pixels[pos], (char)pixels[pos + 1],
                                   (char)pixels[pos + 2], (char)pixels[pos + 3]);
                pos += 4;
            }
        }
        delete[] pixels;
        return retImage;
    }
#endif

    // Formats without transparency: an opaque image
    /// OWN: deleted in this function.
    RGBImageUncompressed* rgb = importRGB(inImageFd);
    if (rgb == NULL) {
        return NULL;
    }
    /// OWN: returned to the caller.
    RGBAImageUncompressed* retImage = new RGBAImageUncompressed();
    retImage->init(rgb->getXSize(), rgb->getYSize());
    RGBPixel pixel;
    for (int y = 0; y < rgb->getYSize(); y++) {
        for (int x = 0; x < rgb->getXSize(); x++) {
            rgb->getPixelRgb(x, y, &pixel);
            retImage->putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB(), (char)255);
        }
    }
    delete rgb;
    return retImage;
}

Image* ImagePersistence::importImage(const File& inImageFd) {
    /// OWN: deleted in this function.
    String* type = extractExtensionFromFile(inImageFd);
    if (type->equals("dds")) {
        /// OWN: returned to the caller.
        RGBAImageCompressed* ddsImage = importDDSCompressed(inImageFd);
        delete type;
        return ddsImage;
    }

    delete type;
    return importRGB(inImageFd);
}

BOOLEAN ImagePersistence::exportPPM(const File& fd, Image* imgRef) {
    if (imgRef == NULL) {
        return FALSE;
    }

    String ppmExportName = fd.getPath();
    FileOutputStream fos(ppmExportName.c_str());
    BufferedOutputStream writer(&fos);
    return exportPPM(writer, imgRef);
}

BOOLEAN ImagePersistence::exportPPM(OutputStream& os, Image* imgRef) {
    if (imgRef == NULL) {
        return FALSE;
    }

    String line1("P6\n");
    String line2("# Image generated by VitralSDK (https://github.com/OscarChavarro/vitral)\n");

    char sizeStr[256];
    snprintf(sizeStr, sizeof(sizeStr), "%d %d\n", imgRef->getXSize(), imgRef->getYSize());
    String line3(sizeStr);

    String line4("255\n");

    // Use raw ASCII writes (without trailing NUL bytes) for valid PPM header text lines.
    FilePersistenceElement::writeBytes(
        os,
        ((const unsigned char*)(line1.c_str())),
        ((int)(strlen(line1.c_str()))));
    FilePersistenceElement::writeBytes(
        os,
        ((const unsigned char*)(line2.c_str())),
        ((int)(strlen(line2.c_str()))));
    FilePersistenceElement::writeBytes(
        os,
        ((const unsigned char*)(line3.c_str())),
        ((int)(strlen(line3.c_str()))));
    FilePersistenceElement::writeBytes(
        os,
        ((const unsigned char*)(line4.c_str())),
        ((int)(strlen(line4.c_str()))));

    // One row at a time, without allocating a pixel per sample
    const int xSize = imgRef->getXSize();
    /// OWN: deleted in this function.
    unsigned char* row = new unsigned char[xSize > 0 ? 3 * xSize : 1];
    if (row == NULL) {
        // new without exceptions (Turbo C++)
        return FALSE;
    }
    RGBPixel pixel;
    int x;
    int y;
    for (y = 0; y < imgRef->getYSize(); y++) {
        for (x = 0; x < xSize; x++) {
            imgRef->getPixelRgb(x, y, &pixel);
            row[3 * x] = (unsigned char)pixel.getR();
            row[3 * x + 1] = (unsigned char)pixel.getG();
            row[3 * x + 2] = (unsigned char)pixel.getB();
        }
        FilePersistenceElement::writeBytes(os, row, 3 * xSize);
    }
    delete[] row;

    return TRUE;
}

BOOLEAN ImagePersistence::exportRGBE(const File& fd, const RGBImageFloatUncompressed* imgRef) {
    if (imgRef == NULL) {
        return FALSE;
    }

    String rgbeExportName = fd.getPath();
    FileOutputStream fos(rgbeExportName.c_str());
    BufferedOutputStream writer(&fos);
    return exportRGBE(writer, imgRef);
}

BOOLEAN ImagePersistence::exportRGBE(OutputStream& os, const RGBImageFloatUncompressed* imgRef) {
    return ImagePersistenceRgbe::exportRgbe(os, imgRef);
}

RGBImageFloatUncompressed* ImagePersistence::importRGBE(const File& inImageFd) {
    String rgbeImportName = inImageFd.getPath();
    if (!inImageFd.exists()) {
        Logger::reportMessage("ImagePersistence", Logger::ERROR, "importRGBE",
            String("Cannot open RGBE file ") + rgbeImportName);
        return NULL;
    }
    FileInputStream fis(rgbeImportName.c_str());
    BufferedInputStream reader(&fis);
    /// OWN: returned to the caller.
    RGBImageFloatUncompressed* image = ImagePersistenceRgbe::importRgbe(reader);
    if (image == NULL) {
        Logger::reportMessage("ImagePersistence", Logger::ERROR, "importRGBE",
            String("Not a readable RGBE image: ") + rgbeImportName);
    }
    return image;
}


BOOLEAN ImagePersistence::exportJPEG(const File& fd, Image* imgRef, int quality) {
#ifndef VITRAL_WITH_JPEG
    (void)fd;
    (void)imgRef;
    (void)quality;
    fprintf(stderr, "ERROR: ImagePersistence: JPEG support not compiled in.\n");
    fprintf(stderr, "       Recompile with -DWITH_JPEG=ON to enable JPEG support.\n");
    return FALSE;
#else
    if (imgRef == NULL) {
        return FALSE;
    }

    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* outfileRef = NULL;

    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    String jpegExportName = fd.getPath();
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* filenameRef = jpegExportName.c_str();
    const String platformName = File::toPlatformName(filenameRef);
    if ((outfileRef = fopen(platformName.c_str(), "wb")) == NULL) {
        fprintf(stderr, "Cannot open file %s for writing\n", filenameRef);
        jpeg_destroy_compress(&cinfo);
        return FALSE;
    }

    jpeg_stdio_dest(&cinfo, outfileRef);

    cinfo.image_width = imgRef->getXSize();
    cinfo.image_height = imgRef->getYSize();
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;

    jpeg_set_defaults(&cinfo);
    if (quality < 0) quality = 0;
    if (quality > 100) quality = 100;
    jpeg_set_quality(&cinfo, quality, TRUE);

    jpeg_start_compress(&cinfo, TRUE);

    /// BORROW: the buffer of a row of this function; valid in this loop; never deleted through it.
    JSAMPROW row_pointerRef;
    /// OWN: deleted in this function.
    unsigned char* row_buffer = new unsigned char[imgRef->getXSize() * 3];
    if (row_buffer == NULL) {
        fprintf(stderr, "Failed to allocate row buffer\n");
        fclose(outfileRef);
        jpeg_destroy_compress(&cinfo);
        return FALSE;
    }

    for (int y = 0; y < imgRef->getYSize(); y++) {
        for (int x = 0; x < imgRef->getXSize(); x++) {
            /// OWN: deleted in this function.
            RGBPixel* p = imgRef->getPixelRgb(x, y);
            if (p == NULL) {
                fprintf(stderr, "Failed to get pixel at (%d, %d)\n", x, y);
                delete[] row_buffer;
                fclose(outfileRef);
                jpeg_destroy_compress(&cinfo);
                return FALSE;
            }
            row_buffer[x * 3 + 0] = (unsigned char)p->getR();
            row_buffer[x * 3 + 1] = (unsigned char)p->getG();
            row_buffer[x * 3 + 2] = (unsigned char)p->getB();
            delete p;
        }
        row_pointerRef = row_buffer;
        jpeg_write_scanlines(&cinfo, &row_pointerRef, 1);
    }

    delete[] row_buffer;

    jpeg_finish_compress(&cinfo);
    fclose(outfileRef);
    jpeg_destroy_compress(&cinfo);

    return TRUE;
#endif
}

BOOLEAN ImagePersistence::isPngExportAvailable() {
#ifdef VITRAL_WITH_PNG
    return TRUE;
#else
    return FALSE;
#endif
}

#ifdef VITRAL_WITH_PNG
const int PNG_MAXIMUM_COLORS = 256;

/// BORROW: `pngPtrRef`, `dataRef`: valid during the call; never deleted here.
static void writePngData(png_structp pngPtrRef, png_bytep dataRef, png_size_t length) {
    /// BORROW: result of `png_get_io_ptr`; valid in this function; never deleted here.
    OutputStream* osRef = (OutputStream*)png_get_io_ptr(pngPtrRef);
    FilePersistenceElement::writeBytes(*osRef, dataRef, (int)length);
}

/// BORROW: `pngPtrRef`: valid during the call; never deleted here.
static void flushPngData(png_structp pngPtrRef) {
    /// BORROW: result of `png_get_io_ptr`; valid in this function; never deleted here.
    OutputStream* osRef = (OutputStream*)png_get_io_ptr(pngPtrRef);
    osRef->flush();
}

// The colors that an index of 8 bits can reach, and their count
/// BORROW: `colorTableRef`, `paletteRef`: valid during the call; never deleted here.
static int readPngPalette(const RGBColorPalette* colorTableRef, png_color* paletteRef) {
    if (colorTableRef == NULL) {
        return 0;
    }
    const int colors = colorTableRef->size() < PNG_MAXIMUM_COLORS ? colorTableRef->size() : PNG_MAXIMUM_COLORS;
    int i;
    for (i = 0; i < colors; i++) {
        /// OWN: deleted in this function.
        ColorRgb* color = colorTableRef->getColorAt(i);
        paletteRef[i].red = (png_byte)(int)(color->r() * 255.0 + 0.5);
        paletteRef[i].green = (png_byte)(int)(color->g() * 255.0 + 0.5);
        paletteRef[i].blue = (png_byte)(int)(color->b() * 255.0 + 0.5);
        delete color;
    }
    return colors;
}

// Writes img with 24 bits per pixel, or the indexes and the palette of
// indexed, which is then the same image, when it is not null
/// BORROW: `imgRef`, `indexedRef`: valid during the call; never deleted here.
static BOOLEAN writePng(OutputStream& os, Image* imgRef, IndexedColorImageUncompressed* indexedRef) {
    if (imgRef == NULL || imgRef->getXSize() <= 0 || imgRef->getYSize() <= 0) {
        return FALSE;
    }

    png_color palette[PNG_MAXIMUM_COLORS];
    const int colors = indexedRef != NULL ? readPngPalette(indexedRef->getColorTable(), palette) : 0;
    if (indexedRef != NULL && colors == 0) {
        return FALSE;
    }

    /// BORROW: result of `png_create_write_struct`; valid in this function; never deleted here.
    png_structp png_ptrRef = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    if (!png_ptrRef) {
        return FALSE;
    }

    /// BORROW: result of `png_create_info_struct`; valid in this function; never deleted here.
    png_infop info_ptrRef = png_create_info_struct(png_ptrRef);
    if (!info_ptrRef) {
        png_destroy_write_struct(&png_ptrRef, NULL);
        return FALSE;
    }

    // One row at a time, without allocating a pixel per sample
    const int xSize = imgRef->getXSize();
    /// OWN: deleted in this function.
    unsigned char* row = new unsigned char[(indexedRef != NULL ? 1 : 3) * xSize];
    if (row == NULL) {
        // new without exceptions (Turbo C++)
        png_destroy_write_struct(&png_ptrRef, &info_ptrRef);
        return FALSE;
    }

    // libpng reports its errors by jumping back here
    if (setjmp(png_jmpbuf(png_ptrRef))) {
        delete[] row;
        png_destroy_write_struct(&png_ptrRef, &info_ptrRef);
        return FALSE;
    }

    png_set_write_fn(png_ptrRef, &os, writePngData, flushPngData);

    png_set_IHDR(png_ptrRef, info_ptrRef,
                 imgRef->getXSize(), imgRef->getYSize(),
                 8, indexedRef != NULL ? PNG_COLOR_TYPE_PALETTE : PNG_COLOR_TYPE_RGB,
                 PNG_INTERLACE_NONE,
                 PNG_COMPRESSION_TYPE_DEFAULT,
                 PNG_FILTER_TYPE_DEFAULT);
    if (indexedRef != NULL) {
        png_set_PLTE(png_ptrRef, info_ptrRef, palette, colors);
    }

    png_write_info(png_ptrRef, info_ptrRef);

    RGBPixel pixel;
    int x;
    int y;
    for (y = 0; y < imgRef->getYSize(); y++) {
        for (x = 0; x < xSize; x++) {
            if (indexedRef != NULL) {
                // Indexes beyond the palette take its last color
                const int index = (unsigned char)indexedRef->getPixel(x, y);
                row[x] = (unsigned char)(index < colors ? index : colors - 1);
                continue;
            }
            imgRef->getPixelRgb(x, y, &pixel);
            row[x * 3 + 0] = (unsigned char)pixel.getR();
            row[x * 3 + 1] = (unsigned char)pixel.getG();
            row[x * 3 + 2] = (unsigned char)pixel.getB();
        }
        png_write_row(png_ptrRef, row);
    }

    png_write_end(png_ptrRef, NULL);

    delete[] row;
    png_destroy_write_struct(&png_ptrRef, &info_ptrRef);

    return TRUE;
}

/// BORROW: `imgRef`, `indexedRef`: valid during the call; never deleted here.
static BOOLEAN writePngFile(const File& fd, Image* imgRef, IndexedColorImageUncompressed* indexedRef) {
    if (imgRef == NULL) {
        return FALSE;
    }

    String pngExportName = fd.getPath();
    // As Java, a file that does not exist is created: only a directory or a
    // file that can not be opened are rejected
    File file(pngExportName.c_str());
    if (file.isDirectory()) {
        fprintf(stderr, "Cannot open file %s for writing\n", pngExportName.c_str());
        return FALSE;
    }
    FileOutputStream fos(pngExportName.c_str());
    if (!fos.getFD().valid()) {
        fprintf(stderr, "Cannot open file %s for writing\n", pngExportName.c_str());
        return FALSE;
    }
    BufferedOutputStream writer(&fos);
    return writePng(writer, imgRef, indexedRef);
}
#else
static BOOLEAN reportPngNotCompiled() {
    fprintf(stderr, "ERROR: ImagePersistence: PNG support not compiled in.\n");
    fprintf(stderr, "       Recompile with -DWITH_PNG=ON to enable PNG support.\n");
    return FALSE;
}
#endif

BOOLEAN ImagePersistence::exportPNG(const File& fd, Image* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)fd;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePngFile(fd, imgRef, NULL);
#endif
}

BOOLEAN ImagePersistence::exportPNG(OutputStream& os, Image* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)os;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePng(os, imgRef, NULL);
#endif
}

BOOLEAN ImagePersistence::exportPNG_8bitIndexed(const File& fd, IndexedColorImageUncompressed* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)fd;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePngFile(fd, imgRef, imgRef);
#endif
}

BOOLEAN ImagePersistence::exportPNG_8bitIndexed(OutputStream& os, IndexedColorImageUncompressed* imgRef) {
#ifndef VITRAL_WITH_PNG
    (void)os;
    (void)imgRef;
    return reportPngNotCompiled();
#else
    return writePng(os, imgRef, imgRef);
#endif
}
