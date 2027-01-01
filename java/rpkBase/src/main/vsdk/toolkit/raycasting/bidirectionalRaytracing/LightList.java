/**
Definition of the light list class
this class can be used for sampling lights
*/

package vsdk.toolkit.raycasting.bidirectionalRaytracing;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.logging.Logger;
import vsdk.toolkit.environment.geometry.elements.Numeric;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.material.ScatteringComponent;
import vsdk.toolkit.environment.geometry.elements.PatchRadiometry;
import vsdk.toolkit.environment.geometry.elements.Patch;
import vsdk.toolkit.environment.geometry.elements.RpkRayHit;
import vsdk.toolkit.render.sampling.WeightedChoice;

public class LightList {
    // Lights in insertion order (the order in which they are sampled). The
    // virtual ones are there only when they are included.
    private final ArrayList<Patch> lights;

    private final WeightedChoice flux; // By emitted flux (L * A * PI)
    private final WeightedChoice importance; // By importance at lastPoint
    private boolean includeVirtual;

    // Iteration over lights, not multi-thread!

    // Discrete sampling of light sources

    // A getPatchList must be supplied for building a light list.
    // Non emitting patches (edf == nullptr) are NOT put in the list.
    public LightList(ArrayList<Patch> list, boolean includeVirtualPatches) {
        lights = new ArrayList<>();
        flux = new WeightedChoice();
        importance = new WeightedChoice();
        ColorRgb lightColor;

        includeVirtual = includeVirtualPatches;

        for ( int i = 0; list != null && i < list.size(); i++ ) {
            Patch light = list.get(i);
            if ( (!light.hasZeroVertices() || includeVirtual)
                && ( light.getMaterial() != null && light.getMaterial().hasEmission() ) ) {
                // calc emittedFlux
                if ( light.hasZeroVertices() ) {
                    ColorRgb e;
                    if ( light.getMaterial() == null || !light.getMaterial().hasEmission() ) {
                        e = new ColorRgb();
                    } else {
                        e = new ColorRgb(light.getMaterial().emittance(ScatteringComponent.DIFFUSE));
                    }
                    flux.add(e.average());
                } else {
                    lightColor = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);
                    flux.add(lightColor.average() * light.getArea());
                }

                lights.add(light);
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
        return lights.get((int)index);
    }

    /**
    The light that a choice samples; scales x_1 back to a random in 0..1
    */
    private Patch sampleFrom(WeightedChoice choice, double[] x1, double[] pdf) {
        final int index = choice.sample(x1, pdf);
        if ( index < 0 ) {
            Logger.reportMessage(this, Logger.WARNING, "CLightList::sample", "No lights available");
            return null;
        }
        return lights.get(index);
    }

    public Patch sample(double[] x1, double[] pdf) {
        return sampleFrom(flux, x1, pdf);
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
        probabilityDensityFunction = e.average() / flux.getTotal();

        return probabilityDensityFunction;
    }

    private double evalPdfReal(Patch light, Vector3Dd point) {
        // Eval PDF for normal patches (see EvalPDF)
        ColorRgb color;
        double pdf;

        color = PatchRadiometry.averageEmittance(light, ScatteringComponent.DIFFUSE);

        // Prob for choosing this light
        pdf = color.average() * light.getArea() / flux.getTotal();

        return pdf;
    }

    public double evalPdf(Patch light, Vector3Dd point, double epsilon) {
        // TODO!!!  1) patch should become class
        //          2) virtual patch should become child-class
        //          3) this method should be handled by specialisation
        if ( flux.getTotal() < epsilon ) {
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

        importance.clear();
        for ( int i = 0; i < lights.size(); i++ ) {
            importance.add(computeOneLightImportance(lights.get(i), point, normal, flux.getWeight(i)));
        }
    }

    public Patch sampleImportant(Vector3Dd point, Vector3Dd normal, double[] x1, double[] pdf, double epsilon) {
        computeLightImportance(point, normal, epsilon);

        if ( importance.getTotal() == 0 ) {
            // No light is important, but we must return one (->optimize ?)
            return sample(x1, pdf);
        }

        return sampleFrom(importance, x1, pdf);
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
        while ( index < count && lights.get(index) != light ) {
            index++;
        }

        if ( index >= count ) {
            Logger.reportMessage(this, Logger.WARNING, "CLightList::evalPdfImportant", "Could not find light");
            return 0.0;
        }

        // Prob for choosing this light
        if ( importance.getTotal() < epsilon ) {
            pdf = 0.0;
        } else {
            pdf = importance.getWeight(index) / importance.getTotal();
        }

        return pdf;
    }
}
