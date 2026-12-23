package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import vsdk.toolkit.common.color.ColorRgb;

/**
Class DensityBuffer : class for storing sample hits on screen
New samples are added with 'Add'. 'reconstruct' reconstructs
an approximation to the sampled function into a screen buffer
*/
public class DensityHit {
    public double x; // Screen/Polygon Coordinates
    public double y;
    public ColorRgb color; // Estimate of the function, NOT divided by number of samples

    public DensityHit() {
        color = new ColorRgb();
    }

    public void init(double inX, double inY, ColorRgb col) {
        x = inX;
        y = inY;
        color = new ColorRgb(col.getR(), col.getG(), col.getB());
    }

    public DensityHit(double inX, double inY, ColorRgb col) {
        this();
        init(inX, inY, col);
    }
}
