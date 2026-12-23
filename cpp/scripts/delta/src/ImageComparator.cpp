#include "ImageComparator.h"
#include "Stats.h"

double ImageComparator::absd(double v) {
    if (v < 0) {
        return -v;
    }
    return v;
}

double ImageComparator::sqrt_approx(double x) {
    if (x <= 0) {
        return 0;
    }

    double guess = x;
    for (int i = 0; i < 10; i++) {
        guess = 0.5 * (guess + x / guess);
    }
    return guess;
}

double ImageComparator::distance(PixelRGB a, PixelRGB b) {
    double dr = static_cast<double>(a.red) - static_cast<double>(b.red);
    double dg = static_cast<double>(a.green) - static_cast<double>(b.green);
    double db = static_cast<double>(a.blue) - static_cast<double>(b.blue);
    return sqrt_approx(dr * dr + dg * dg + db * db);
}

int ImageComparator::compare(ImagePPM& a, ImagePPM& b, ImagePPM& out, double threshold) {
    if (a.width != b.width || a.height != b.height) {
        return 0;
    }

    if (!out.allocate(a.width, a.height)) {
        return 0;
    }

    Stats stats;

    for (int y = 0; y < a.height; y++) {
        for (int x = 0; x < a.width; x++) {
            PixelRGB pa = a.get(x, y);
            PixelRGB pb = b.get(x, y);
            stats.trackPixel(pa);
            stats.trackPixel(pb);
            double d = distance(pa, pb);
            stats.trackDifference(d);

            PixelRGB result;

            if (d > threshold) {
                result.red = 255;
                result.green = 0;
                result.blue = 0;
            } else {
                result.red = 0;
                result.green = 0;
                result.blue = 0;
            }

            out.set(x, y, result);
        }
    }

    stats.printReport();

    return 1;
}
