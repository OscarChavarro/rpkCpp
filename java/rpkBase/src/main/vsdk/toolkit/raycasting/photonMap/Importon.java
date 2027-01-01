package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

// Importon: identical to IrrPhoton, but with some extra functions
public class Importon extends IrrPhoton {
    public void
    SetAll(double imp, double pot, double foot) {
        // Abuse photonPower for importance estimates.
        // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
        photonPower = new ColorRgb(imp, imp, imp);
    }

    public void
    PSetAll(double imp, double pot, double foot) {
        // Abuse photonPower for importance estimates.
        // -- AT LEAST 3 COLOR components needed!  Watch out with compact photon repr.
        irradiance = new ColorRgb(imp, imp, imp);
    }

    public Importon() {
        super();
    }

    public Importon(
        Vector3Dd pos,
        double importance,
        double potential,
        double footprint,
        Vector3Dd dir)
    {
        super();
        position = new Vector3Dd(pos.x(), pos.y(), pos.z());
        photonDirection = new Vector3Dd(dir.x(), dir.y(), dir.z());

        SetAll(importance, potential, footprint);
    }

    public double
    Importance() {
        return (double)photonPower.getR();
    }

    public double
    PImportance() {
        return (double)irradiance.getR();
    }
}
