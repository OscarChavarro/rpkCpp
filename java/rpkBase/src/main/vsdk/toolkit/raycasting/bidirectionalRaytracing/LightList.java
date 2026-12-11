/**
Definition of the light list class
this class can be used for sampling lights
*/

package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.geometry.elements.PatchRadiometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;

public class LightList {
    // Lights in insertion order (the order in which they are sampled)
    private final ArrayList<LightInfo> lights;

    // Total flux ( sum(L * A * PI))
    private double totalFlux;
    private double totalImp;
    private boolean includeVirtual;
    private int lightCount;

    // Iteration over lights, not multi-thread!

    // Discrete sampling of light sources

    // A getPatchList must be supplied for building a light list.
    // Non emitting patches (edf == nullptr) are NOT put in the list.
    public LightList(ArrayList<Patch> list, boolean includeVirtualPatches) {
        lights = new ArrayList<>();
        LightInfo info = new LightInfo();
        ColorRgb lightColor;

        totalFlux = 0.0;
        lightCount = 0;
        includeVirtual = includeVirtualPatches;
        totalImp = 0.0;

        for ( int i = 0; list != null && i < list.size(); i++ ) {
            Patch light = list.get(i);
            if ( (!light.hasZeroVertices() || includeVirtual)
                && ( light.getMaterial() != null && light.getMaterial().hasEmission() ) ) {
                info = new LightInfo();
                info.light = light;

                // calc emittedFlux
                if ( light.hasZeroVertices() ) {
                    ColorRgb e;
                    if ( light.getMaterial() == null || !light.getMaterial().hasEmission() ) {
                        e = new ColorRgb();
                    } else {
                        e = new ColorRgb(light.getMaterial().emittance(ScatteringComponent.DIFFUSE));
                    }
                    info.emittedFlux = (double)e.average();
                } else {
                    lightColor = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);
                    info.emittedFlux = (double)(lightColor.average() * light.getArea());
                }

                totalFlux += info.emittedFlux;
                lightCount++;
                lights.add(info);
            }
        }
    }

    public LightList(ArrayList<Patch> list) {
        this(list, false);
    }

    public long size() {
        return lights.size();
    }

    public Patch lightAt(long index) {
        return lights.get((int)index).light;
    }

    /**
    Index of the first light at or after `from` that the sampling routines
    consider (virtual lights only when they are included), or size() when none
    */
    private int nextSampledIndex(int from) {
        final int count = lights.size();
        int index = from;
        while ( index < count && lights.get(index).light.hasZeroVertices() && !includeVirtual ) {
            index++;
        }
        return index;
    }

    /**
    Returns sampled patch, scales x_1 back to a random in 0..1
    */
    public Patch sample(double[] x1, double[] pdf) {
        final int count = lights.size();
        double rnd = x1[0] * totalFlux;
        double currentSum;

        int index = nextSampledIndex(0);
        if ( index >= count ) {
            Logger.reportMessage(this, Logger.WARNING, "CLightList::sample", "No lights available");
            return null;
        }
        LightInfo info = lights.get(index);

        currentSum = info.emittedFlux;

        while ( rnd > currentSum ) {
            final LightInfo lastInfo = info;
            index = nextSampledIndex(index + 1);

            if ( index < count ) {
                info = lights.get(index);
                currentSum += info.emittedFlux;
            } else {
                info = lastInfo;
                rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
            }
        }

        x1[0] = ((x1[0] - ((currentSum - info.emittedFlux) / totalFlux)) /
            (info.emittedFlux / totalFlux));
        if ( pdf != null && pdf.length > 0 ) {
            pdf[0] = info.emittedFlux / totalFlux;
        }
        return info.light;
    }

    private double evalPdfVirtual(Patch light, Vector3Dd point) {
        // EvalPDF for virtual patches (see EvalPDF)
        double probabilityDensityFunction;

        // Prob for choosing this light
        int all = ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR;

        ColorRgb e;
        if ( light.getMaterial() == null || !light.getMaterial().hasEmission() ) {
            e = new ColorRgb();
        } else {
            e = new ColorRgb(light.getMaterial().emittance(all));
        }
        probabilityDensityFunction = e.average() / totalFlux;

        return probabilityDensityFunction;
    }

    private double evalPdfReal(Patch light, Vector3Dd point) {
        // Eval PDF for normal patches (see EvalPDF)
        ColorRgb color;
        double pdf;

        color = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);

        // Prob for choosing this light
        pdf = color.average() * light.getArea() / totalFlux;

        return pdf;
    }

    public double evalPdf(Patch light, Vector3Dd point, double epsilon) {
        // TODO!!!  1) patch should become class
        //          2) virtual patch should become child-class
        //          3) this method should be handled by specialisation
        if ( totalFlux < epsilon ) {
            return 0.0;
        }
        if ( light.hasZeroVertices() ) {
            return evalPdfVirtual(light, point);
        } else {
            return evalPdfReal(light, point);
        }
    }

    /* Important light sampling */

    public static double
    computeOneLightImportanceVirtual(
        Patch light,
        Vector3Dd point,
        Vector3Dd normal,
        double emittedFlux)
    {
        // ComputeOneLightImportance for virtual patches
        int all = ScatteringComponent.DIFFUSE | ScatteringComponent.GLOSSY | ScatteringComponent.SPECULAR;

        ColorRgb e;

        if ( light.getMaterial() == null || !light.getMaterial().hasEmission() ) {
            e = new ColorRgb();
        } else {
            e = new ColorRgb(light.getMaterial().emittance(all));
        }
        return e.average();
    }

    public static double
    computeOneLightImportanceReal(
        Patch light,
        Vector3Dd point,
        Vector3Dd normal,
        double emittedFlux)
    {
        // ComputeOneLightImportance for real patches
        int tried = 0;  // No positions on the patch are tried yet
        boolean done = false;
        double contribution = 0.0;
        Vector3Dd lightPoint = new Vector3Dd();
        Vector3Dd lightNormal = new Vector3Dd();
        Vector3Dd dir = new Vector3Dd();
        double cosRayPatch;
        double cosRayLight;
        double dist2;

        while ( !done && tried <= light.getNumberOfVertices() ) {
            // Choose a point on the patch according to 'tried'

            if ( tried == 0 ) {
                lightPoint = light.midPoint();
                lightNormal = light.getNormal();
            } else {
                lightPoint = light.getVertices()[tried - 1].point;
                if ( light.getVertices()[tried - 1].normal != null ) {
                    lightNormal = light.getVertices()[tried - 1].normal;
                } else {
                    lightNormal = light.getNormal();
                }
            }

            // Estimate the contribution

            // Ray direction (but no ray is shot of course)
            Vector3Dd copy = new Vector3Dd(point.x(), point.y(), point.z());

            dir = lightPoint.subtract(copy);
            dist2 = dir.lengthSquared();

            // Cosines have an addition distance length in them
            cosRayLight = -dir.dotProduct(lightNormal);
            cosRayPatch = dir.dotProduct(normal);

            if ( cosRayLight > 0 && cosRayPatch > 0 ) {
                // Orientation of surfaces ok.
                // BRDF is not taken into account since
                // we're expecting diffuse/glossy surfaces here.

                contribution = (cosRayPatch * cosRayLight * emittedFlux / (Math.PI * dist2));
                done = true;
            }

            tried++; // Try next point on light
        }

        return contribution;
    }

    public static double
    computeOneLightImportance(
        Patch light,
        Vector3Dd point,
        Vector3Dd normal,
        double emittedFlux)
    {
        // TODO!!!  1) patch should become class
        //          2) virtual patch should become child-class
        //          3) this method should be handled by specialisation
        if ( light.hasZeroVertices() ) {
            return computeOneLightImportanceVirtual(light, point, normal, emittedFlux);
        } else {
            return computeOneLightImportanceReal(light, point, normal, emittedFlux);
        }
    }

    private Vector3Dd lastPoint = new Vector3Dd();
    private Vector3Dd lastNormal = new Vector3Dd();

    private void computeLightImportance(Vector3Dd point, Vector3Dd normal, double epsilon) {
        if ( (Numeric.vectorsEqual(point, lastPoint, epsilon)) &&
            (Numeric.vectorsEqual(normal, lastNormal, epsilon)) ) {
            return; // Still ok !!
        }

        final int count = lights.size();

        totalImp = 0.0;

        for ( int index = nextSampledIndex(0); index < count; index = nextSampledIndex(index + 1) ) {
            LightInfo info = lights.get(index);
            final double imp = computeOneLightImportance(info.light, point, normal, info.emittedFlux);
            totalImp += imp;
            info.importance = imp;
        }
    }

    public Patch sampleImportant(Vector3Dd point, Vector3Dd normal, double[] x1, double[] pdf, double epsilon) {
        computeLightImportance(point, normal, epsilon);

        if ( totalImp == 0 ) {
            // No light is important, but we must return one (->optimize ?)
            return sample(x1, pdf);
        }

        final int count = lights.size();
        double rnd = x1[0] * totalImp;

        int index = nextSampledIndex(0);
        if ( index >= count ) {
            Logger.reportMessage(this, Logger.WARNING, "CLightList::sample", "No lights available");
            return null;
        }
        LightInfo info = lights.get(index);

        double currentSum = info.importance;

        while ( rnd > currentSum ) {
            final LightInfo lastInfo = info;
            index = nextSampledIndex(index + 1);

            if ( index < count ) {
                info = lights.get(index);
                currentSum += info.importance;
            } else {
                info = lastInfo;
                rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
            }
        }

        x1[0] = ((x1[0] - ((currentSum - info.importance) / totalImp)) /
            (info.importance / totalImp));
        if ( pdf != null && pdf.length > 0 ) {
            pdf[0] = info.importance / totalImp;
        }
        return info.light;
    }

    public double
    evalPdfImportant(
        Patch light,
        Vector3Dd lightPoint,
        Vector3Dd litPoint,
        Vector3Dd normal,
        double epsilon)
    {
        double pdf;

        computeLightImportance(litPoint, normal, epsilon);

        // Search the light in the list :-(
        final int count = lights.size();
        int index = 0;
        while ( index < count && lights.get(index).light != light ) {
            index++;
        }

        if ( index >= count ) {
            Logger.reportMessage(this, Logger.WARNING, "CLightList::evalPdfImportant", "Could not find light");
            return 0.0;
        }

        // Prob for choosing this light
        if ( totalImp < epsilon ) {
            pdf = 0.0;
        } else {
            pdf = lights.get(index).importance / totalImp;
        }

        return pdf;
    }
}
