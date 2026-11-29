package vsdk.toolkit.common.color;

import vsdk.toolkit.common.VSDK;

/**
A colour whose three components are cells of a double column (r, g and b at
offset, offset + 1 and offset + 2): the Java counterpart of the C++ ColorRgb
objects placed over the double columns of the Galerkin element table (step 11
of `doc/typeScriptSharedMemoryAllocationPlan.md`), and of ColorRgbCell in the
TypeScript port. VITRAL's Java ColorRgb is final and immutable, so a view
cannot be one: where C++ assigns a colour through a pointer or reference
(`c[i] = value`), Java calls `c[i].set(value)`, which writes the cells.

The arithmetic methods have the names and the formulas of ColorRgb (the same
operations on the same doubles, in the same order) and return a new ColorRgb,
as ColorRgb's do. Views are meant to be made once and kept (one per
coefficient of a handle), not made per access.
*/
public final class ColorRgbCell {
    private final double[] cells;
    private final int offset;

    public ColorRgbCell(double[] inCells, int inOffset) {
        cells = inCells;
        offset = inOffset;
    }

    /**
    Views over a new cleared column of count colours: the Java counterpart of
    a local `ColorRgb array[count]` of C++
    */
    public static ColorRgbCell[] newArray(int count) {
        double[] column = new double[3 * count];
        ColorRgbCell[] views = new ColorRgbCell[count];
        for ( int i = 0; i < count; i++ ) {
            views[i] = new ColorRgbCell(column, 3 * i);
        }
        return views;
    }

    public double[] getCells() {
        return cells;
    }

    public int getOffset() {
        return offset;
    }

    public double getR() {
        return cells[offset];
    }

    public double getG() {
        return cells[offset + 1];
    }

    public double getB() {
        return cells[offset + 2];
    }

    public double r() {
        return cells[offset];
    }

    public double g() {
        return cells[offset + 1];
    }

    public double b() {
        return cells[offset + 2];
    }

    /** @return the value of the cells as a ColorRgb */
    public ColorRgb toColorRgb() {
        return new ColorRgb(cells[offset], cells[offset + 1], cells[offset + 2]);
    }

    /** Copies the colour into the cells (C++ `*this = value`) */
    public void set(ColorRgb value) {
        cells[offset] = value.getR();
        cells[offset + 1] = value.getG();
        cells[offset + 2] = value.getB();
    }

    /** Copies the colour of the other cells into these cells */
    public void set(ColorRgbCell value) {
        final double r = value.getR();
        final double g = value.getG();
        final double b = value.getB();
        cells[offset] = r;
        cells[offset + 1] = g;
        cells[offset + 2] = b;
    }

    public void set(double r, double g, double b) {
        cells[offset] = r;
        cells[offset + 1] = g;
        cells[offset + 2] = b;
    }

    /** Sets the cells to black (C++ `*this = ColorRgb()`) */
    public void clear() {
        cells[offset] = 0.0;
        cells[offset + 1] = 0.0;
        cells[offset + 2] = 0.0;
    }

    public ColorRgb add(ColorRgb other) {
        return new ColorRgb(getR() + other.getR(), getG() + other.getG(), getB() + other.getB());
    }

    public ColorRgb add(ColorRgbCell other) {
        return new ColorRgb(getR() + other.getR(), getG() + other.getG(), getB() + other.getB());
    }

    public ColorRgb addScaled(double scalar, ColorRgb other) {
        return new ColorRgb(getR() + scalar * other.getR(),
                            getG() + scalar * other.getG(),
                            getB() + scalar * other.getB());
    }

    public ColorRgb addScaled(double scalar, ColorRgbCell other) {
        return new ColorRgb(getR() + scalar * other.getR(),
                            getG() + scalar * other.getG(),
                            getB() + scalar * other.getB());
    }

    public ColorRgb subtract(ColorRgb other) {
        return new ColorRgb(getR() - other.getR(), getG() - other.getG(), getB() - other.getB());
    }

    public ColorRgb subtract(ColorRgbCell other) {
        return new ColorRgb(getR() - other.getR(), getG() - other.getG(), getB() - other.getB());
    }

    public ColorRgb multiply(double scalar) {
        return new ColorRgb(getR() * scalar, getG() * scalar, getB() * scalar);
    }

    public ColorRgb multiply(ColorRgb other) {
        return new ColorRgb(getR() * other.getR(), getG() * other.getG(), getB() * other.getB());
    }

    public ColorRgb multiply(ColorRgbCell other) {
        return new ColorRgb(getR() * other.getR(), getG() * other.getG(), getB() * other.getB());
    }

    public ColorRgb scaleInverse(double scalar) {
        final double a = scalar != 0.0 ? 1.0 / scalar : 1.0;
        return new ColorRgb(a * getR(), a * getG(), a * getB());
    }

    public ColorRgb divide(ColorRgb other) {
        return new ColorRgb(other.getR() != 0.0 ? getR() / other.getR() : getR(),
                            other.getG() != 0.0 ? getG() / other.getG() : getG(),
                            other.getB() != 0.0 ? getB() / other.getB() : getB());
    }

    public ColorRgb absolute() {
        return new ColorRgb(Math.abs(getR()), Math.abs(getG()), Math.abs(getB()));
    }

    public ColorRgb minimum(ColorRgb other) {
        return new ColorRgb(getR() < other.getR() ? getR() : other.getR(),
                            getG() < other.getG() ? getG() : other.getG(),
                            getB() < other.getB() ? getB() : other.getB());
    }

    public ColorRgb maximum(ColorRgb other) {
        return new ColorRgb(getR() > other.getR() ? getR() : other.getR(),
                            getG() > other.getG() ? getG() : other.getG(),
                            getB() > other.getB() ? getB() : other.getB());
    }

    public double sumAbsComponents() {
        return Math.abs(getR()) + Math.abs(getG()) + Math.abs(getB());
    }

    public double maximumComponent() {
        final double r = getR();
        final double g = getG();
        final double b = getB();
        return r > g ? (r > b ? r : b) : (g > b ? g : b);
    }

    public double average() {
        return (getR() + getG() + getB()) / 3.0;
    }

    public boolean isBlack() {
        final double r = getR();
        final double g = getG();
        final double b = getB();
        return r > -VSDK.EPSILON && r < VSDK.EPSILON &&
               g > -VSDK.EPSILON && g < VSDK.EPSILON &&
               b > -VSDK.EPSILON && b < VSDK.EPSILON;
    }

    @Override
    public String toString() {
        return toColorRgb().toString();
    }
}
