#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/RGBAPixel.h"
#include "vsdk/toolkit/media/RGBColorPalette.h"
#include "vsdk/toolkit/media/RGBPixel.h"
IndexedColorImageUncompressed::IndexedColorImageUncompressed(RGBColorPalette* colorTable_) :
    data(), xSize(0), ySize(0), staticColor(nullptr) {
    if (colorTable_ != nullptr) {
        colorTable = colorTable_;
    } else {
        colorTable = new RGBColorPalette();
    }
}

IndexedColorImageUncompressed::~IndexedColorImageUncompressed() {
    if (colorTable != nullptr) {
        delete colorTable;
        colorTable = nullptr;
    }
    if (staticColor != nullptr) {
        delete staticColor;
        staticColor = nullptr;
    }
}

int IndexedColorImageUncompressed::getSizeInBytes() const {
    return xSize * ySize + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void IndexedColorImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocator)
{
    Image::setArrayAllocator(inArrayAllocator);
    java::ArrayList<char> moved;
    getArrayAllocator()->allocateUint8(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

bool IndexedColorImageUncompressed::init(int width, int height) {
    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
        for (int i = 0; i < width * height; i++) {
            data.get(i) = 0;
        }
    } catch (...) {
        data = java::ArrayList<char>();
        return false;
    }
    xSize = width;
    ySize = height;
    return true;
}

bool IndexedColorImageUncompressed::initNoFill(int width, int height) {
    try {
        data = java::ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
    } catch (...) {
        data = java::ArrayList<char>();
        return false;
    }
    xSize = width;
    ySize = height;
    return true;
}

int IndexedColorImageUncompressed::pixelBaseIndex(int x, int y) const {
    return xSize * y + x;
}

void IndexedColorImageUncompressed::putPixel(int x, int y, char colorIndex) {
    int index = pixelBaseIndex(x, y);
    if (index >= 0 && index < xSize * ySize) {
        data.get(index) = colorIndex;
    }
}

void IndexedColorImageUncompressed::putPixelRgb(int x, int y, RGBPixel* p) {
    int ur = (int)(unsigned char)p->r;
    int ug = (int)(unsigned char)p->g;
    int ub = (int)(unsigned char)p->b;

    ColorRgb c(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);

    int index = colorTable->selectNearestIndexToRgb(c);
    putPixel(x, y, (char)index);
}

char IndexedColorImageUncompressed::getPixel(int x, int y) const {
    int index = pixelBaseIndex(x, y);
    if (index >= 0 && index < xSize * ySize) {
        return data.get(index);
    }
    return 0;
}

RGBPixel* IndexedColorImageUncompressed::getPixelRgb(int x, int y) const {
    RGBPixel* p = new RGBPixel();
    int index = pixelBaseIndex(x, y);

    double val = ((double)(unsigned char)data.get(index)) / 255.0;

    if (staticColor != nullptr) {
        delete staticColor;
    }
    staticColor = colorTable->evalLinear(val);

    p->r = (char)((int)(staticColor->r() * 255.0));
    p->g = (char)((int)(staticColor->g() * 255.0));
    p->b = (char)((int)(staticColor->b() * 255.0));

    return p;
}

void IndexedColorImageUncompressed::getPixelRgb(int x, int y, RGBPixel* p) const {
    int index = pixelBaseIndex(x, y);

    double val = ((double)(unsigned char)data.get(index)) / 255.0;

    if (staticColor != nullptr) {
        delete staticColor;
    }
    staticColor = colorTable->evalLinear(val);

    p->r = (char)((int)(staticColor->r() * 255.0));
    p->g = (char)((int)(staticColor->g() * 255.0));
    p->b = (char)((int)(staticColor->b() * 255.0));
}

int IndexedColorImageUncompressed::getXSize() const {
    return xSize;
}

int IndexedColorImageUncompressed::getYSize() const {
    return ySize;
}

RGBColorPalette* IndexedColorImageUncompressed::getColorTable() const {
    return colorTable;
}

void IndexedColorImageUncompressed::setColorTable(RGBColorPalette* colorTable_) {
    colorTable = colorTable_;
}

char* IndexedColorImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return nullptr;
    }
    char* copy = new char[xSize * ySize];
    for (int i = 0; i < xSize * ySize; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

void IndexedColorImageUncompressed::setRawImage(int width, int height, char* imageData) {
    xSize = width;
    ySize = height;

    data = java::ArrayList<char>();
    if (imageData != nullptr) {
        int size = width * height;
        getArrayAllocator()->allocateUint8(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageData[i];
        }
    } else {
        data = java::ArrayList<char>();
    }
}

IndexedColorImageUncompressed* IndexedColorImageUncompressed::clone() const {
    IndexedColorImageUncompressed* copy = new IndexedColorImageUncompressed(colorTable);
    int xxSize = getXSize();
    int yySize = getYSize();
    copy->init(xxSize, yySize);

    for (int x = 0; x < xxSize; x++) {
        for (int y = 0; y < yySize; y++) {
            copy->putPixel(x, y, getPixel(x, y));
        }
    }
    return copy;
}

RGBAImageUncompressed* IndexedColorImageUncompressed::exportToRgbaImage() const
{
    RGBAImageUncompressed* copy;
    int xxSize = getXSize();
    int yySize = getYSize();
    int x;
    int y;
    char source;
    RGBAPixel target;

    copy = new RGBAImageUncompressed();
    copy->init(xxSize, yySize);
    target.a = (char)128;
    for ( x = 0; x < xxSize; x++ ) {
        for ( y = 0; y < yySize; y++ ) {
            source = getPixel(x, y);
            target.r = target.g = target.b = source;
            copy->putPixel(x, y, &target);
        }
    }

    return copy;
}
