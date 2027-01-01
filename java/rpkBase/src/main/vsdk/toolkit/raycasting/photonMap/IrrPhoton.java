package vsdk.toolkit.raycasting.photonMap;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

// IrrPhoton: photon with extra irradiance info
public class IrrPhoton extends Photon {
    public Vector3Dd normal;
    public ColorRgb irradiance;

    public IrrPhoton() {
        super();
        normal = new Vector3Dd();
        irradiance = new ColorRgb();
    }

    public Vector3Dd Normal() {
        return normal;
    }

    public void setNormal(Vector3Dd inNormal) {
        normal = new Vector3Dd(inNormal.x(), inNormal.y(), inNormal.z());
    }

    public void SetIrradiance(ColorRgb irr) {
        irradiance = new ColorRgb(irr.getR(), irr.getG(), irr.getB());
    }

    public void
    copy(Photon photon) {
        position = new Vector3Dd(photon.pos().x(), photon.pos().y(), photon.pos().z());
        photonPower = new ColorRgb(photon.power().getR(), photon.power().getG(), photon.power().getB());
        photonDirection = new Vector3Dd(photon.dir().x(), photon.dir().y(), photon.dir().z());
    }
}
