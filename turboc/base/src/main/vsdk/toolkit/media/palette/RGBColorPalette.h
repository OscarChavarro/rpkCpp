#ifndef __RGB_COLOR_PALETTE__
#define __RGB_COLOR_PALETTE__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ColorRgb;

/**
This class represents a color palette, as an indexed set of colors.
*/
class RGBColorPalette : public MediaEntity {

protected:
    /// OWN: elements deleted in the destructor and in `init`, and in `setColorAt` when they are
    /// replaced.
    ArrayList<ColorRgb*> colors;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    RGBColorPalette();
    virtual ~RGBColorPalette();

    void init(int size);

    int size() const;

    void buildGrayLevelsTable();

    /**
    C++ port note: a copy of the color, which the caller deletes, as the ones
    of evalNearest and evalLinear
    */
    /// OWN (return): new object; the caller deletes it.
    ColorRgb* getColorAt(int i) const;

    /// BORROW: `cRef`: valid during the call; never deleted here.
    virtual void setColorAt(int i, ColorRgb* cRef);
    virtual void setColorAt(int i, double r, double g, double b);

    /// BORROW: `cRef`: valid during the call; never deleted here.
    virtual void addColor(ColorRgb* cRef);
    virtual void addColor(double r, double g, double b);

    /// OWN (return): new object; the caller deletes it.
    ColorRgb* evalNearest(double t) const;

    /// OWN (return): new object; the caller deletes it.
    ColorRgb* evalLinear(double t) const;

    int selectNearestIndexToRgb(const ColorRgb& c) const;
private:
    // Not copyable: declared and not defined
    RGBColorPalette(const RGBColorPalette&);
    RGBColorPalette& operator=(const RGBColorPalette&);
};

#endif
