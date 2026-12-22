#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
RGBAImageUncompressed::RGBAImageUncompressed() :
    data(), xSize(0), ySize(0) {
}

RGBAImageUncompressed::~RGBAImageUncompressed() {
}

void RGBAImageUncompressed::detach() {
    data = ArrayList<char>();
}

int RGBAImageUncompressed::getSizeInBytes() const {
    return xSize * ySize * 4 + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void RGBAImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocator)
{
    Image::setArrayAllocator(inArrayAllocator);
    ArrayList<char> moved;
    getArrayAllocator()->allocateUint8Buffer(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

BOOLEAN RGBAImageUncompressed::init(int width, int height) {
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
    return TRUE;
}

BOOLEAN RGBAImageUncompressed::initNoFill(int width, int height) {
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
    return TRUE;
}

int RGBAImageUncompressed::pixelBaseIndex(int x, int y) const {
    return (ySize - 1 - y) * xSize * BYTES_PER_PIXEL + x * BYTES_PER_PIXEL;
}

void RGBAImageUncompressed::putPixel(int x, int y, char r, char g, char b, char a) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = r;
    data.get(index + 1) = g;
    data.get(index + 2) = b;
    data.get(index + 3) = a;
}

void RGBAImageUncompressed::putPixelA(int x, int y, char r, char g, char b, char a) {
    putPixel(x, y, r, g, b, a);
}

void RGBAImageUncompressed::putPixel(int x, int y, const RGBAPixel* p) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = p->r;
    data.get(index + 1) = p->g;
    data.get(index + 2) = p->b;
    data.get(index + 3) = p->a;
}

void RGBAImageUncompressed::putPixelRgb(int x, int y, RGBPixel* p) {
    int index = pixelBaseIndex(x, y);
    data.get(index) = p->r;
    data.get(index + 1) = p->g;
    data.get(index + 2) = p->b;
    data.get(index + 3) = (char)255;
}

RGBAPixel* RGBAImageUncompressed::getPixel(int x, int y) const {
    RGBAPixel* p = new RGBAPixel();
    int index = pixelBaseIndex(x, y);
    p->r = data.get(index);
    p->g = data.get(index + 1);
    p->b = data.get(index + 2);
    p->a = data.get(index + 3);
    return p;
}

RGBPixel* RGBAImageUncompressed::getPixelRgb(int x, int y) const {
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);
    p->r = data.get(index);
    p->g = data.get(index + 1);
    p->b = data.get(index + 2);
    return p;
}

RGBAPixel* RGBAImageUncompressed::getPixelRgba(int x, int y) const {
    return getPixel(x, y);
}

void RGBAImageUncompressed::getPixelRgb(int x, int y, RGBPixel* p) const {
    int index = pixelBaseIndex(x, y);
    p->r = data.get(index);
    p->g = data.get(index + 1);
    p->b = data.get(index + 2);
}

void RGBAImageUncompressed::getPixelRgba(int x, int y, RGBAPixel* p) const {
    int index = pixelBaseIndex(x, y);
    p->r = data.get(index);
    p->g = data.get(index + 1);
    p->b = data.get(index + 2);
    p->a = data.get(index + 3);
}

int RGBAImageUncompressed::getXSize() const {
    return xSize;
}

int RGBAImageUncompressed::getYSize() const {
    return ySize;
}

char* RGBAImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return NULL;
    }
    char* copy = new char[xSize * ySize * BYTES_PER_PIXEL];
    for (int i = 0; i < xSize * ySize * BYTES_PER_PIXEL; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

void RGBAImageUncompressed::setRawImage(int width, int height, char* imageData) {
    xSize = width;
    ySize = height;

    data = ArrayList<char>();
    if (imageData != NULL) {
        int size = width * height * BYTES_PER_PIXEL;
        getArrayAllocator()->allocateUint8Buffer(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageData[i];
        }
    } else {
        data = ArrayList<char>();
    }
}

RGBAImageUncompressed* RGBAImageUncompressed::clone() const {
    RGBAImageUncompressed* copy = new RGBAImageUncompressed();
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            RGBAPixel* pixel = getPixel(x, y);
            copy->putPixel(x, y, pixel);
            delete pixel;
        }
    }
    return copy;
}

void RGBAImageUncompressed::dispose() {
    Entity::dispose();
}

const Class RGBAImageUncompressed::CLASS = { "RGBAImageUncompressed", &Image::CLASS };

const Class *
RGBAImageUncompressed::getClass() const
{
    return &CLASS;
}
