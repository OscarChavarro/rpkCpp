#include <math.h>

#include "vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"

Image::Image() : arrayAllocatorRef(HeapArrayAllocator::getInstance())
{
}

void Image::setArrayAllocator(ArrayAllocator *inArrayAllocatorRef)
{
    arrayAllocatorRef = inArrayAllocatorRef;
}

ArrayAllocator *Image::getArrayAllocator() const
{
    return arrayAllocatorRef;
}
int Image::positiveMod(int value, int modulus) {
    int result = value % modulus;
    if (result < 0) {
        result += modulus;
    }
    return result;
}

char Image::getPixel8bitGrayScale(int x, int y) const {
    /// OWN: deleted in this function.
    RGBPixel* rgb = getPixelRgb(x, y);

    int ur = (int)(unsigned char)rgb->getR();
    int ug = (int)(unsigned char)rgb->getG();
    int ub = (int)(unsigned char)rgb->getB();
    int sum = ur + ug + ub;

    delete rgb;
    return (char)((sum / 3) & 0xFF);
}

ColorRgb* Image::getColorRgbNearest(double x, double y) const {
    double u = x - floor(x);
    double v = y - floor(y);

    int i = (int)floor(u * ((double)getXSize()));
    int j = (int)floor(v * ((double)getYSize()));
    if (i > getXSize() - 1) i = getXSize() - 1;
    if (j > getYSize() - 1) j = getYSize() - 1;

    /// OWN: deleted in this function.
    RGBPixel* p = getPixelRgb(i, j);
    int ur = (int)(unsigned char)p->getR();
    int ug = (int)(unsigned char)p->getG();
    int ub = (int)(unsigned char)p->getB();

    /// OWN: returned to the caller.
    ColorRgb* result = new ColorRgb(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);

    delete p;
    return result;
}

ColorRgb* Image::getColorRgbBiLinear(double x, double y) const {
    double u = x - floor(x);
    double v = y - floor(y);
    int width = getXSize();
    int height = getYSize();
    double U = u * ((double)width);
    double V = v * ((double)height);
    int i0 = positiveMod((int)floor(U), width);
    int j0 = positiveMod((int)floor(V), height);
    int i1 = positiveMod(i0 + 1, width);
    int j1 = positiveMod(j0 + 1, height);
    double du = U - floor(U);
    double dv = V - floor(V);

    /// OWN: deleted in this function.
    RGBPixel* p = getPixelRgb(i0, j0);
    int ur = (int)(unsigned char)p->getR();
    int ug = (int)(unsigned char)p->getG();
    int ub = (int)(unsigned char)p->getB();
    /// OWN: deleted in this function.
    ColorRgb* F00 = new ColorRgb(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);
    delete p;

    p = getPixelRgb(i1, j0);
    ur = (int)(unsigned char)p->getR();
    ug = (int)(unsigned char)p->getG();
    ub = (int)(unsigned char)p->getB();
    /// OWN: deleted in this function.
    ColorRgb* F10 = new ColorRgb(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);
    delete p;

    p = getPixelRgb(i0, j1);
    ur = (int)(unsigned char)p->getR();
    ug = (int)(unsigned char)p->getG();
    ub = (int)(unsigned char)p->getB();
    /// OWN: deleted in this function.
    ColorRgb* F01 = new ColorRgb(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);
    delete p;

    p = getPixelRgb(i1, j1);
    ur = (int)(unsigned char)p->getR();
    ug = (int)(unsigned char)p->getG();
    ub = (int)(unsigned char)p->getB();
    /// OWN: deleted in this function.
    ColorRgb* F11 = new ColorRgb(
        ((double)ur) / 255.0,
        ((double)ug) / 255.0,
        ((double)ub) / 255.0);
    delete p;

    /// OWN: deleted in this function.
    ColorRgb* FU0 = new ColorRgb(
        F00->r() + du * (F10->r() - F00->r()),
        F00->g() + du * (F10->g() - F00->g()),
        F00->b() + du * (F10->b() - F00->b()));

    /// OWN: deleted in this function.
    ColorRgb* FU1 = new ColorRgb(
        F01->r() + du * (F11->r() - F01->r()),
        F01->g() + du * (F11->g() - F01->g()),
        F01->b() + du * (F11->b() - F01->b()));

    /// OWN: returned to the caller.
    ColorRgb* result = new ColorRgb(
        FU0->r() + dv * (FU1->r() - FU0->r()),
        FU0->g() + dv * (FU1->g() - FU0->g()),
        FU0->b() + dv * (FU1->b() - FU0->b()));

    delete F00;
    delete F10;
    delete F01;
    delete F11;
    delete FU0;
    delete FU1;

    return result;
}

void Image::createTestPattern() {
    int i;
    int j;
    RGBPixel p;

    for (i = 0; i < getXSize(); i++) {
        for (j = 0; j < getYSize(); j++) {
            if (((i % 2 != 0) && (j % 2 == 0)) ||
                ((j % 2 != 0) && (i % 2 == 0))) {
                p.setR((char)255);
                p.setG((char)255);
                p.setB((char)255);
            } else {
                p.setR(0);
                p.setG(0);
                p.setB(0);
            }
            if (j == getYSize() / 2) {
                p.setR((char)255);
                p.setG(0);
                p.setB(0);
            }
            if (i == getXSize() / 2) {
                p.setR(0);
                p.setG((char)255);
                p.setB(0);
            }
            putPixelRgb(i, j, &p);
        }
    }
}

const Class Image::CLASS = { "Image", &MediaEntity::CLASS };

const Class *
Image::getClass() const
{
    return &CLASS;
}
