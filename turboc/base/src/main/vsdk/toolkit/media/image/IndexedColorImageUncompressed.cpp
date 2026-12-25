#include <stddef.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/memoryManagement/ArrayAllocator.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
IndexedColorImageUncompressed::IndexedColorImageUncompressed(RGBColorPalette* colorTable_) :
    data(), xSize(0), ySize(0) {
    if (colorTable_ != NULL) {
        colorTable = colorTable_;
    } else {
        colorTable = new RGBColorPalette();
    }
}

IndexedColorImageUncompressed::~IndexedColorImageUncompressed() {
    if (colorTable != NULL) {
        delete colorTable;
        colorTable = NULL;
    }
}

int IndexedColorImageUncompressed::getSizeInBytes() const {
    return xSize * ySize + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
}

void IndexedColorImageUncompressed::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    Image::setArrayAllocator(inArrayAllocatorRef);
    ArrayList<char> moved;
    getArrayAllocator()->allocateUint8(moved, data.size());
    for (long int i = 0; i < data.size(); i++) {
        moved.get(i) = data.get(i);
    }
    data = moved;
}

BOOLEAN IndexedColorImageUncompressed::init(int width, int height) {
    try {
        data = ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
        if (data.size() < (long int)(width * height)) {
            // Not allocated (Turbo C++ new without exceptions)
            return FALSE;
        }
        for (int i = 0; i < width * height; i++) {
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

BOOLEAN IndexedColorImageUncompressed::initNoFill(int width, int height) {
    try {
        data = ArrayList<char>();
        getArrayAllocator()->allocateUint8(data, width * height);
        if (data.size() < (long int)(width * height)) {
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

int IndexedColorImageUncompressed::pixelBaseIndex(int x, int y) const {
    return xSize * y + x;
}

void IndexedColorImageUncompressed::putPixel(int x, int y, char colorIndex) {
    int index = pixelBaseIndex(x, y);
    if (index >= 0 && index < xSize * ySize) {
        data.get(index) = colorIndex;
    }
}

void IndexedColorImageUncompressed::putPixelRgb(int x, int y, RGBPixel* pRef) {
    int ur = (int)(unsigned char)pRef->getR();
    int ug = (int)(unsigned char)pRef->getG();
    int ub = (int)(unsigned char)pRef->getB();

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
    /// OWN: returned to the caller.
    RGBPixel* p = new RGBPixel();
    getPixelRgb(x, y, p);
    return p;
}

void IndexedColorImageUncompressed::getPixelRgb(int x, int y, RGBPixel* pRef) const {
    // Indexes beyond the palette take its last color
    int index = (int)(unsigned char)data.get(pixelBaseIndex(x, y));
    if (index > colorTable->size() - 1) {
        index = colorTable->size() - 1;
    }
    /// OWN: deleted in this function.
    ColorRgb* color = colorTable->getColorAt(index);

    pRef->setR((char)((int)(color->r() * 255.0 + 0.5)));
    pRef->setG((char)((int)(color->g() * 255.0 + 0.5)));
    pRef->setB((char)((int)(color->b() * 255.0 + 0.5)));
    delete color;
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
    if ( colorTable != colorTable_ ) {
        delete colorTable;
    }
    colorTable = colorTable_;
}

char* IndexedColorImageUncompressed::getRawImage() const {
    if (data.size() == 0) {
        return NULL;
    }
    /// OWN: returned to the caller.
    char* copy = new char[xSize * ySize];
    for (int i = 0; i < xSize * ySize; i++) {
        copy[i] = data.get(i);
    }
    return copy;
}

void IndexedColorImageUncompressed::setRawImage(int width, int height, char* imageDataRef) {
    xSize = width;
    ySize = height;

    data = ArrayList<char>();
    if (imageDataRef != NULL) {
        int size = width * height;
        getArrayAllocator()->allocateUint8(data, size);
        for (int i = 0; i < size; i++) {
            data.get(i) = imageDataRef[i];
        }
    } else {
        data = ArrayList<char>();
    }
}

IndexedColorImageUncompressed* IndexedColorImageUncompressed::clone() const {
    /// OWN: returned to the caller.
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
    /// OWN: returned to the caller.
    RGBAImageUncompressed* copy;
    int xxSize = getXSize();
    int yySize = getYSize();
    int x;
    int y;
    char source;
    RGBAPixel target;

    copy = new RGBAImageUncompressed();
    copy->init(xxSize, yySize);
    target.setA((char)128);
    for ( x = 0; x < xxSize; x++ ) {
        for ( y = 0; y < yySize; y++ ) {
            source = getPixel(x, y);
            target.setR(source);
            target.setG(source);
            target.setB(source);
            copy->putPixel(x, y, &target);
        }
    }

    return copy;
}

const Class IndexedColorImageUncompressed::CLASS = { "IndexedColorImageUncompressed", &Image::CLASS };

const Class *
IndexedColorImageUncompressed::getClass() const
{
    return &CLASS;
}
