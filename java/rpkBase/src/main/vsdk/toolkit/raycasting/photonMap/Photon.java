package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.mathCore.linealAlgebra.CoordinateSystem;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;

// Non-compact photon representation
public class Photon {
    protected Vector3Dd position;  // Position: 3 floats, MUST COME FIRST for kd tree storage
    protected ColorRgb photonPower;  // power represented by this photon
    //  double m_dcWeight; // Weight for density control
    protected Vector3Dd photonDirection;  // Direction

    public Photon() {
        position = new Vector3Dd();
        photonPower = new ColorRgb();
        photonDirection = new Vector3Dd();
    }

    public Photon(Vector3Dd pos, ColorRgb power, Vector3Dd dir) {
        position = new Vector3Dd(pos.x(), pos.y(), pos.z());
        photonPower = new ColorRgb(power.getR(), power.getG(), power.getB());
        photonDirection = new Vector3Dd(dir.x(), dir.y(), dir.z());
    }

    public Vector3Dd
    pos() {
        return position;
    }

    public ColorRgb
    power() {
        return photonPower;
    }

    public void
    addPower(ColorRgb col) {
        photonPower = photonPower.add(col);
    }

    public Vector3Dd
    dir() {
        return photonDirection;
    }

    // Importance sampling utility functions

    // Find the r,s values in a [0,1[^2 square corresponding to the photon
    public void findRS(double[] r, double[] s, CoordinateSystem coord, int flag, double n, double epsilon) {
        // Determine angles
        double[] phi = new double[1];
        double[] theta = new double[1];
        // Equation [ARVO1995b](6): rectangularToSphericalCoord projects onto the
        // plane orthogonal to the local Z-axis before recovering (phi, theta).
        coord.rectangularToSphericalCoord(photonDirection, phi, theta, epsilon);

        // Compute r, s
        if ( flag == ScatteringComponent.REFLECTION_DIFFUSE ) {
            s[0] = phi[0] / (2.0 * Math.PI);
            double tmp = Math.cos(theta[0]);
            r[0] = -tmp * tmp + 1.0;
        } else if ( flag == ScatteringComponent.REFLECTION_GLOSSY ) {
            s[0] = phi[0] / (2.0 * Math.PI);
            r[0] = Math.pow(Math.cos(theta[0]), (double)n + 1.0);
        } else {
            Logger.reportMessage(this, Logger.ERROR, "Photon::findRS", String.format("Component %d not implemented yet", flag));
        }
    }
}
