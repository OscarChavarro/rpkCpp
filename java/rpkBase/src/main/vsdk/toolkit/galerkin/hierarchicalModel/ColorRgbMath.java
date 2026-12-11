package vsdk.toolkit.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgbCell;

/**
Operations over contiguous arrays of colors (Galerkin basis coefficients).
Single-color arithmetic lives in ColorRgb. Java: the arrays are views over
colour cells (ColorRgbCell), and the C++ `dest + first` pointer offset is the
first index argument.
*/
public final class ColorRgbMath {
    private ColorRgbMath() {
    }

    public static void arrayCopy(ColorRgbCell[] dest, ColorRgbCell[] src, int count) {
        for ( int i = 0; i < count; i++ ) {
            dest[i].set(src[i]);
        }
    }

    public static void arrayAdd(ColorRgbCell[] dest, ColorRgbCell[] src, int count) {
        for ( int i = 0; i < count; i++ ) {
            dest[i].set(dest[i].add(src[i]));
        }
    }

    public static void arrayClear(ColorRgbCell[] dest, int count) {
        arrayClear(dest, 0, count);
    }

    public static void arrayClear(ColorRgbCell[] dest, int first, int count) {
        for ( int i = 0; i < count; i++ ) {
            dest[first + i].clear();
        }
    }
}
