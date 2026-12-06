/**
Some bsdf component stuff.
*/

package vsdk.toolkit.raycasting.common;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.material.BsdfComponentInfo;

public class BsdfComp {

    public ColorRgb[] comp;

    public BsdfComp() {
        comp = new ColorRgb[BsdfComponentInfo.BSDF_COMPONENTS];
        for (int i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
            comp[i] = new ColorRgb();
        }
    }

    /** Copy of the components of other */
    public BsdfComp(BsdfComp other) {
        comp = new ColorRgb[BsdfComponentInfo.BSDF_COMPONENTS];
        for (int i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
            comp[i] = other.comp[i];
        }
    }

        public ColorRgb get(int index) {
        return comp[index];
    }

    public ColorRgb[] asArray() {
        return comp;
    }

    public void Clear() {
        Clear(BsdfComponentInfo.BSDF_ALL_COMPONENTS);
    }

    public void Clear(int flags) {
        for (int i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
            if ((flags & ((1 << i))) != 0) {
                comp[i] = new ColorRgb();
            }
        }
    }

    public void Fill(ColorRgb col) {
        Fill(col, BsdfComponentInfo.BSDF_ALL_COMPONENTS);
    }

    public void Fill(ColorRgb col, int flags) {
        for (int i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
            if ((flags & ((1 << i))) != 0) {
                comp[i] = new ColorRgb(col.getR(), col.getG(), col.getB());
            }
        }
    }

    public ColorRgb Sum() {
        return Sum(BsdfComponentInfo.BSDF_ALL_COMPONENTS);
    }

    public ColorRgb Sum(int flags) {
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;

        for (int i = 0; i < BsdfComponentInfo.BSDF_COMPONENTS; i++) {
            if ((flags & ((1 << i))) != 0) {
                r += comp[i].getR();
                g += comp[i].getG();
                b += comp[i].getB();
            }
        }

        return new ColorRgb(r, g, b);
    }
}
