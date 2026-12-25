#ifndef __INDXD_CLR_IMG_UNCMPRSSD__
#define __INDXD_CLR_IMG_UNCMPRSSD__

#include <stddef.h>
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/image/Image.h"
class RGBColorPalette;
class RGBAImageUncompressed;
class RGBPixel;
class ColorRgb;

/**
This class represents an indexed color image, where each pixel is stored as
an index into a color palette.
*/
class IndexedColorImageUncompressed : public Image {

private:
    ArrayList<char> data;
    int xSize;
    int ySize;
    /// OWN: deleted in `setColorTable` and in the destructor.
    RGBColorPalette* colorTable;

    int pixelBaseIndex(int x, int y) const;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /// OWN: `colorTable`: ownership passes to this image; deleted in the destructor; null for a new
    /// gray palette.
    IndexedColorImageUncompressed(RGBColorPalette* colorTable = NULL);
    virtual ~IndexedColorImageUncompressed();

    virtual int getSizeInBytes() const;
    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image; never
    /// deleted here.
    virtual void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);

    virtual BOOLEAN init(int width, int height);

    virtual BOOLEAN initNoFill(int width, int height);

    void putPixel(int x, int y, char colorIndex);

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void putPixelRgb(int x, int y, RGBPixel* pRef);

    char getPixel(int x, int y) const;

    /// OWN (return): new object; the caller deletes it.
    virtual RGBPixel* getPixelRgb(int x, int y) const;

    /// BORROW: `pRef`: valid during the call; never deleted here.
    virtual void getPixelRgb(int x, int y, RGBPixel* pRef) const;

    virtual int getXSize() const;

    virtual int getYSize() const;

    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end; never
    /// deleted by the caller.
    RGBColorPalette* getColorTable() const;
    /// OWN: `colorTable`: ownership passes to this image, which deletes the previous one; deleted
    /// in the destructor.
    void setColorTable(RGBColorPalette* colorTable);

    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    char* getRawImage() const;

    /// BORROW: `dataRef`: valid during the call; never deleted here.
    void setRawImage(int xSize, int ySize, char* dataRef);

    /// OWN (return): new object; the caller deletes it.
    IndexedColorImageUncompressed* clone() const;

    /**
    @return a gray level, translucent (alpha 128) copy of this image, owned
    by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* exportToRgbaImage() const;
private:
    // Not copyable: declared and not defined
    IndexedColorImageUncompressed(const IndexedColorImageUncompressed&);
    IndexedColorImageUncompressed& operator=(const IndexedColorImageUncompressed&);
};

#endif
