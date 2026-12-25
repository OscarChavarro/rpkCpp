#include <stddef.h>
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/palette/RGBColorPalette.h"
RGBColorPalette::RGBColorPalette() {
    init(256);
}

RGBColorPalette::~RGBColorPalette() {
    for (long int i = 0; i < colors.size(); i++) {
        if (colors.get(i) != NULL) {
            delete colors.get(i);
            colors.get(i) = NULL;
        }
    }
    colors.clear();
}

void RGBColorPalette::init(int size) {
    long i;
    for (i = 0; i < colors.size(); i++) {
        if (colors.get(i) != NULL) {
            delete colors.get(i);
            colors.get(i) = NULL;
        }
    }
    colors.clear();

    for (i = 0; i < size; i++) {
        colors.add(new ColorRgb(0, 0, 0));
    }
    buildGrayLevelsTable();
}

int RGBColorPalette::size() const {
    return (int)colors.size();
}

void RGBColorPalette::buildGrayLevelsTable() {
    for (long int i = 0; i < colors.size(); i++) {
        if (colors.get(i) != NULL) {
            delete colors.get(i);
        }
        double val = i == 0 ? 0.0 : ((double)i) / ((double)(colors.size() - 1));
        colors.get(i) = new ColorRgb(val, val, val);
    }
}

ColorRgb* RGBColorPalette::getColorAt(int i) const {
    if (i < 0 || i >= (int)colors.size()) {
        return NULL;
    }
    if (colors.get(i) != NULL) {
        return new ColorRgb(*colors.get(i));
    }
    return NULL;
}

void RGBColorPalette::setColorAt(int i, ColorRgb* cRef) {
    if (i < 0 || i >= (int)colors.size()) {
        return;
    }
    if (colors.get(i) != NULL) {
        delete colors.get(i);
    }
    if (cRef != NULL) {
        colors.get(i) = new ColorRgb(*cRef);
    } else {
        colors.get(i) = NULL;
    }
}

void RGBColorPalette::setColorAt(int i, double r, double g, double b) {
    if (i < 0 || i >= (int)colors.size()) {
        return;
    }
    if (colors.get(i) != NULL) {
        delete colors.get(i);
    }
    colors.get(i) = new ColorRgb(r, g, b);
}

void RGBColorPalette::addColor(ColorRgb* cRef) {
    if (cRef != NULL) {
        colors.add(new ColorRgb(*cRef));
    } else {
        colors.add(new ColorRgb(0, 0, 0));
    }
}

void RGBColorPalette::addColor(double r, double g, double b) {
    colors.add(new ColorRgb(r, g, b));
}

ColorRgb* RGBColorPalette::evalNearest(double t) const {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    int N = (int)colors.size();
    int i = (int)(t * ((double)N));

    if (i < 0) i = 0;
    if (i >= N) i = N - 1;

    if (colors.get(i) != NULL) {
        return new ColorRgb(*colors.get(i));
    }
    return new ColorRgb(0, 0, 0);
}

ColorRgb* RGBColorPalette::evalLinear(double t) const {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;

    int N = (int)colors.size() - 1;
    if (N == 0) {
        return getColorAt(0);
    }
    int inf = (int)(t * ((double)N));
    int sup = inf + 1;

    double delta = 1.0 / ((double)N);
    double r = t - inf * delta;
    double p = r / delta;

    if (inf < 0) inf = 0;
    if (inf > N) inf = N;
    if (sup < 0) sup = 0;
    if (sup > N) sup = N;

    /// BORROW: element of `colors`; valid in this function; never deleted here.
    ColorRgb* aRef = colors.get(inf);
    /// BORROW: element of `colors`; valid in this function; never deleted here.
    ColorRgb* bRef = colors.get(sup);

    double cr = aRef->r() + (bRef->r() - aRef->r()) * p;
    double cg = aRef->g() + (bRef->g() - aRef->g()) * p;
    double cb = aRef->b() + (bRef->b() - aRef->b()) * p;

    return new ColorRgb(cr, cg, cb);
}

int RGBColorPalette::selectNearestIndexToRgb(const ColorRgb& c) const {
    double minDistance = 1e308;
    int index = 0;

    for (long int i = 0; i < colors.size(); i++) {
        if (colors.get(i) != NULL) {
            double currentDistance = colors.get(i)->distance(c);
            if (currentDistance < minDistance) {
                minDistance = currentDistance;
                index = (int)i;
            }
        }
    }
    return index;
}

const Class RGBColorPalette::CLASS = { "RGBColorPalette", &MediaEntity::CLASS };

const Class *
RGBColorPalette::getClass() const
{
    return &CLASS;
}
