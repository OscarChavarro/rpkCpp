#ifndef __RGB_IMAGE_UNCOMPRESSED__
#define __RGB_IMAGE_UNCOMPRESSED__

#if defined(__TURBOC__) && !defined(TURBO_C_286_ENABLED) && !defined(TURBO_C_8086_REAL_MODE_ENABLED)
#error Select TURBO_C_286_ENABLED or TURBO_C_8086_REAL_MODE_ENABLED
#endif
#if defined(TURBO_C_286_ENABLED) && defined(TURBO_C_8086_REAL_MODE_ENABLED)
#error The protected 286 and real-mode 8086 backends are mutually exclusive
#endif

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBPixel;
class RGBAImageUncompressed;
#if defined(TURBO_C_286_ENABLED)
class Protected286ModeRgbImage;
#elif defined(TURBO_C_8086_REAL_MODE_ENABLED)
class XmsRgbImage;
#endif

/**
Current class is a specific low level implementation of an uncompressed
24 bits per pixel RGB image over a byte array (ordered in a sequential array
of RGB bytes, row by row from upper left pixel, and left to right on each
row).
*/
class RGBImageUncompressed : public Image {

private:
    enum { BYTES_PER_PIXEL = 3 };

    ArrayList<char> data;
    int xSize;
    int ySize;
    int rowStride;
#if defined(TURBO_C_286_ENABLED)
    /// OWN: deleted in `RGBImageUncompressed::detach`.
    Protected286ModeRgbImage* dosImage;
#elif defined(TURBO_C_8086_REAL_MODE_ENABLED)
    /// OWN: deleted in `RGBImageUncompressed::detach`.
    XmsRgbImage* dosImage;
#endif

    int pixelBaseIndex(int x, int y) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBImageUncompressed();
    virtual ~RGBImageUncompressed();

    void detach();

    virtual int getSizeInBytes() const;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);

    virtual BOOLEAN init(int width, int height);

    virtual BOOLEAN initNoFill(int width, int height);

    void putPixel(int x, int y, char r, char g, char b);
    /// BORROW: `pRef`: valid during the call; never deleted here.
    void putPixel(int x, int y, const RGBPixel* pRef);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef);

    /// OWN (return): new object; the caller deletes it.
    RGBPixel* getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const;

    virtual int getXSize() const;

    virtual int getYSize() const;

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    // The pixels themselves (no copy), in the order of `getRawImage`: to read
    // or modify the image without copying it. Null if not initialized, or if
    // the pixels are kept out of the program memory (DOS images).
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    char* getRawImageDirectBuffer();

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    void setRawImage(int xSize, int ySize, char* dataRef);

    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* clone() const;

    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* cloneToRgba() const;

    virtual void dispose();
};

#endif
