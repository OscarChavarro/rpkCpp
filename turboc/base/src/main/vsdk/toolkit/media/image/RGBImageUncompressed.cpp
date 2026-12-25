#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#if defined(TURBO_C_286_ENABLED)
#include "svgalib/Protected286ModeRgbImage.h"
#define VITRAL_DOS_RGB_STORAGE Protected286ModeRgbImage
#elif defined(TURBO_C_8086_REAL_MODE_ENABLED)
#include "vsdk/toolkit/media/XmsRgbImage.h"
#define VITRAL_DOS_RGB_STORAGE XmsRgbImage
#endif
RGBImageUncompressed::RGBImageUncompressed() :
    data(), xSize(0), ySize(0), rowStride(0)
#ifdef __TURBOC__
    , dosImage(NULL)
#endif
{
}

RGBImageUncompressed::~RGBImageUncompressed() {
#ifdef __TURBOC__
    detach();
#else
    data = ArrayList<char>();
#endif
}

void RGBImageUncompressed::detach() {
#ifdef __TURBOC__
    if (dosImage != NULL) { delete dosImage; dosImage = NULL; }
#else
    data = ArrayList<char>();
#endif
}

int RGBImageUncompressed::getSizeInBytes() const {
    return xSize * ySize * 3 + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void RGBImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    ArrayList<char> moved;
    getArrayAllocator()->allocateUint8Buffer(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

BOOLEAN RGBImageUncompressed::init(int width, int height) {
#ifdef __TURBOC__
    detach(); dosImage = new VITRAL_DOS_RGB_STORAGE();
    if (dosImage == NULL || !dosImage->init(width, height)) { detach(); return FALSE; }
    xSize = width; ySize = height; rowStride = width * BYTES_PER_PIXEL; return TRUE;
#else
    try {
        data = ArrayList<char>();
        getArrayAllocator()->allocateUint8Buffer(data, width * height * BYTES_PER_PIXEL);
        if (data.size() < (long int)(width * height * BYTES_PER_PIXEL)) {
            // Not allocated (Turbo C++ new without exceptions)
            return FALSE;
        }
        for (int i = 0; i < width * height * BYTES_PER_PIXEL; i++) {
            data.get(i) = 0;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (...) {
        data = ArrayList<char>();
        return FALSE;
    }
#endif
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;
    return TRUE;
#endif
}

BOOLEAN RGBImageUncompressed::initNoFill(int width, int height) {
#ifdef __TURBOC__
    detach(); dosImage = new VITRAL_DOS_RGB_STORAGE();
    if (dosImage == NULL || !dosImage->initNoFill(width, height)) { detach(); return FALSE; }
    xSize = width; ySize = height; rowStride = width * BYTES_PER_PIXEL; return TRUE;
#else
    if (data.size() > 0 && width == xSize && height == ySize) {
        return TRUE;
    }

    try {
        data = ArrayList<char>();
        getArrayAllocator()->allocateUint8Buffer(data, width * height * BYTES_PER_PIXEL);
        if (data.size() < (long int)(width * height * BYTES_PER_PIXEL)) {
            // Not allocated (Turbo C++ new without exceptions)
            return FALSE;
        }
    }
#ifndef VSDK_WITHOUT_EXCEPTIONS
    catch (...) {
        data = ArrayList<char>();
        return FALSE;
    }
#endif
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;
    return TRUE;
#endif
}

int RGBImageUncompressed::pixelBaseIndex(int x, int y) const {
    return (ySize - 1 - y) * rowStride + x * BYTES_PER_PIXEL;
}

void RGBImageUncompressed::putPixel(int x, int y, char r, char g, char b) {
#ifdef __TURBOC__
    if (dosImage != NULL) dosImage->putPixel(x, y, r, g, b);
#else
    int index = pixelBaseIndex(x, y);
    data.get(index) = r;
    data.get(index + 1) = g;
    data.get(index + 2) = b;
#endif
}

void RGBImageUncompressed::putPixel(int x, int y, const RGBPixel* pRef) {
#ifdef __TURBOC__
    if (dosImage != NULL) dosImage->putPixelRgb(x, y, (RGBPixel*)pRef);
#else
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
#endif
}

void RGBImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
#ifdef __TURBOC__
    if (dosImage != NULL) dosImage->putPixelRgb(x, y, pRef);
#else
    int index = pixelBaseIndex(x, y);
    data.get(index) = pRef->getR();
    data.get(index + 1) = pRef->getG();
    data.get(index + 2) = pRef->getB();
#endif
}

RGBPixel* RGBImageUncompressed::getPixel(int x, int y) const {
#ifdef __TURBOC__
    return dosImage == NULL ? new RGBPixel() : dosImage->getPixelRgb(x, y);
#else
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    return p;
#endif
}

RGBPixel* RGBImageUncompressed::getPixelRgb(int x, int y) const {
#ifdef __TURBOC__
    return dosImage == NULL ? new RGBPixel() : dosImage->getPixelRgb(x, y);
#else
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->setR(data.get(index));
    p->setG(data.get(index + 1));
    p->setB(data.get(index + 2));
    return p;
#endif
}

void RGBImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
#ifdef __TURBOC__
    if (dosImage != NULL) dosImage->getPixelRgb(x, y, pRef);
#else
    int index = pixelBaseIndex(x, y);
    pRef->setR(data.get(index));
    pRef->setG(data.get(index + 1));
    pRef->setB(data.get(index + 2));
#endif
}

int RGBImageUncompressed::getXSize() const {
    return xSize;
}

int RGBImageUncompressed::getYSize() const {
    return ySize;
}

char* RGBImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return NULL;
    }
    /// OWN: returned to the caller.
    char* copy = new char[xSize * ySize * BYTES_PER_PIXEL];
    for (int i = 0; i < xSize * ySize * BYTES_PER_PIXEL; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

char* RGBImageUncompressed::getRawImageDirectBuffer() {
    return data.size() > 0 ? ArrayListStorage<char>::data(data) : NULL;
}

void RGBImageUncompressed::setRawImage(int width, int height, char* imageDataRef) {
    xSize = width;
    ySize = height;
    rowStride = width * BYTES_PER_PIXEL;

    data = ArrayList<char>();
    if (imageDataRef != NULL) {
        int size = width * height * BYTES_PER_PIXEL;
        getArrayAllocator()->allocateUint8Buffer(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageDataRef[i];
        }
    } else {
        data = ArrayList<char>();
    }
}

RGBImageUncompressed* RGBImageUncompressed::clone() const {
    /// OWN: returned to the caller.
    RGBImageUncompressed* copy = new RGBImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            /// OWN: deleted in this function.
            RGBPixel* pixel = getPixel(x, y);
            copy->putPixel(x, y, pixel);
            delete pixel;
        }
    }
    return copy;
}

RGBAImageUncompressed* RGBImageUncompressed::cloneToRgba() const {
    /// OWN: returned to the caller.
    RGBAImageUncompressed* copy = new RGBAImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            /// OWN: deleted in this function.
            RGBPixel* source = getPixel(x, y);
            copy->putPixelA(x, y, source->getR(), source->getG(), source->getB(), (char)255);
            delete source;
        }
    }
    return copy;
}

void RGBImageUncompressed::dispose() {
    Entity::dispose();
}

const Class RGBImageUncompressed::CLASS = { "RGBImageUncompressed", &Image::CLASS };

const Class *
RGBImageUncompressed::getClass() const
{
    return &CLASS;
}
