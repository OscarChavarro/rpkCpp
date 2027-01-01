package vsdk.toolkit.scene;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.elements.Patch;

public class RpkBackground {
    public Patch bkgPatch; // Virtual patch for background

    public RpkBackground() {
        bkgPatch = null;
    }

    /*
    Evaluate background radiance coming in from direction (direction
    positions towards the background). If probabilityDensityFunction is non-null, also fills
    in the probability of sampling this direction with sample()
    */
    public ColorRgb radiance(
        Vector3Dd position,
        Vector3Dd direction,
        double[] probabilityDensityFunction) {
        if (probabilityDensityFunction != null && probabilityDensityFunction.length > 0) {
            probabilityDensityFunction[0] = 0.0;
        }
        return new ColorRgb(0.0, 0.0, 0.0);
    }

    /*
    Samples a direction to the background, taking into account the
    radiance coming in from the background. The returned direction
    is unique for given xi1, xi2 (in the range [0,1), including 0 but
    excluding 1). Directions on a full sphere may be returned. If a
    direction is inappropriate, a new direction (with new numbers xi1, xi2)
    needs to be sampled. If value or pdf is non-null, the radiance coming
    in from the sampled direction or the probability of sampling the
    direction are computed on the fly.
    */
    public Vector3Dd sample(
        Vector3Dd position,
        double xi1,
        double xi2,
        ColorRgb radianceValue,
        double[] probabilityDensityFunction) {
        if (probabilityDensityFunction != null && probabilityDensityFunction.length > 0) {
            probabilityDensityFunction[0] = 0.0;
        }
        return new Vector3Dd();
    }

    /*
    Computes total power emitted by the background (= integral over
    the full sphere of the background radiance.
    */
    public ColorRgb power(Vector3Dd position) {
        return new ColorRgb(0.0, 0.0, 0.0);
    }

    public static ColorRgb backgroundRadiance(
        RpkBackground bkg,
        Vector3Dd position,
        Vector3Dd direction,
        double[] probabilityDensityFunction) {
        if (bkg == null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        else {
            return bkg.radiance(position, direction, probabilityDensityFunction);
        }
    }

    public static ColorRgb backgroundPower(RpkBackground bkg, Vector3Dd position) {
        if (bkg == null) {
            return new ColorRgb(0.0, 0.0, 0.0);
        }
        else {
            return bkg.power(position);
        }
    }
}
