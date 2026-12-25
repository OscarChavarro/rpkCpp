#ifndef __RGBA_IMAGE_UNCOMPRESSED__
#define __RGBA_IMAGE_UNCOMPRESSED__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBAPixel;

/**
Current class is a specific low level implementation of an uncompressed
32 bits per pixel RGBA image over a byte array.

Pixel coordinates have their origin on the upper left corner: `getPixel(x, 0)`
is on the top row. In memory, rows are ordered from the bottom one to the top
one, and from left to right on each row, which is the order OpenGL expects:
`getRawImage` and `setRawImage` use that order.
*/
class RGBAImageUncompressed : public Image {

private:
    enum { BYTES_PER_PIXEL = 4 };

    ArrayList<char> data;
    int xSize;
    int ySize;

    int pixelBaseIndex(int x, int y) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBAImageUncompressed();
    virtual ~RGBAImageUncompressed();

    void detach();

    virtual int getSizeInBytes() const;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);

    virtual BOOLEAN init(int width, int height);

    virtual BOOLEAN initNoFill(int width, int height);

    void putPixel(int x, int y, char r, char g, char b, char a);
    void putPixelA(int x, int y, char r, char g, char b, char a);
    /// BORROW: `pRef`: valid during the call; never deleted here.
    void putPixel(int x, int y, const RGBAPixel* pRef);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef);

    /// OWN (return): new object; the caller deletes it.
    RGBAPixel* getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    RGBAPixel* getPixelRgba(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    void getPixelRgba(int x, int y, RGBAPixel* pRef) const;

    virtual int getXSize() const;

    virtual int getYSize() const;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    void setRawImage(int xSize, int ySize, char* dataRef);

    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* clone() const;

    virtual void dispose();
};

#endif
