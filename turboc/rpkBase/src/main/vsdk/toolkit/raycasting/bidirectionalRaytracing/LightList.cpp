#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/PatchRadiometry.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"

LightListIterator::LightListIterator(const LightList &list):
    lightList(&list),
    nextIndex(0)
{
}

Patch *
LightListIterator::First(const LightList &list) {
    lightList = &list;
    nextIndex = 0;
    return Next();
}

Patch *
LightListIterator::Next() {
    if ( nextIndex >= lightList->size() ) {
        return NULL;
    }
    return lightList->lightAt(nextIndex++);
}

LightList::LightList(const ArrayList<Patch *> *list, bool includeVirtualPatches):
    lights(), flux(), importance()
{
    ColorRgb lightColor;

    includeVirtual = includeVirtualPatches;

    for ( int i = 0; list != NULL && i < list->size(); i++ ) {
        Patch *light = list->get(i);
        if ( (!light->hasZeroVertices() || includeVirtual)
            && ( light->getMaterial() != NULL && light->getMaterial()->hasEmission() ) ) {
            // calc emittedFlux
            if ( light->hasZeroVertices() ) {
                ColorRgb e;
                if ( light->getMaterial() == NULL || !light->getMaterial()->hasEmission() ) {
                    e = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    e = light->getMaterial()->emittance(ScatteringComponent::DIFFUSE);
                }
                flux.add(ColorRgbMutable(e).average());
            } else {
                lightColor = PatchRadiometry::averageEmittance(light, ScatteringComponent::DIFFUSE);
                flux.add(ColorRgbMutable(lightColor).average() * light->getArea());
            }

            lights.add(light);
        }
    }
}

LightList::~LightList() {
}

long
LightList::size() const {
    return lights.size();
}

Patch *
LightList::lightAt(long index) const {
    return lights.get(index);
}

/**
The light that a choice samples; scales x_1 back to a random in 0..1
*/
Patch *
LightList::sampleFrom(const WeightedChoice &choice, double *x1, double *pdf) const {
    const int index = choice.sample(x1, pdf);
    if ( index < 0 ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::sample", "No lights available");
        return NULL;
    }
    return lights.get(index);
}

Patch *
LightList::sample(double *x1, double *pdf) {
    return sampleFrom(flux, x1, pdf);
}

double
LightList::evalPdfVirtual(const Patch *light, const Vector3Dd */*point*/) const {
    // EvalPDF for virtual patches (see EvalPDF)
    double probabilityDensityFunction;

    // Prob for choosing this light
    int all = ScatteringComponent::DIFFUSE | ScatteringComponent::GLOSSY | ScatteringComponent::SPECULAR;

    ColorRgb e;
    if ( light->getMaterial() == NULL || !light->getMaterial()->hasEmission()) {
        e = ColorRgb(0.0, 0.0, 0.0);
    } else {
        e = light->getMaterial()->emittance(all);
    }
    probabilityDensityFunction = ColorRgbMutable(e).average() / flux.getTotal();

    return probabilityDensityFunction;
}

double
LightList::evalPdfReal(const Patch *light, const Vector3Dd */*point*/) const {
    // Eval PDF for normal patches (see EvalPDF)
    ColorRgb color;
    double pdf;

    color = PatchRadiometry::averageEmittance(light, ScatteringComponent::DIFFUSE);

    // Prob for choosing this light
    pdf = ColorRgbMutable(color).average() * light->getArea() / flux.getTotal();

    return pdf;
}

double
LightList::evalPdf(const Patch *light, const Vector3Dd *point, double epsilon) const {
    // TODO!!!  1) patch should become class
    //          2) virtual patch should become child-class
    //          3) this method should be handled by specialisation
    if ( flux.getTotal() < epsilon ) {
        return 0.0;
    }
    if ( light->hasZeroVertices() ) {
        return evalPdfVirtual(light, point);
    } else {
        return evalPdfReal(light, point);
    }
}

/* Important light sampling */

double
LightList::cmptOneLightImpVrtl(
    const Patch *light,
    const Vector3Dd *,
    const Vector3Dd *,
    double) {
    // ComputeOneLightImportance for virtual patches
    int all = ScatteringComponent::DIFFUSE | ScatteringComponent::GLOSSY | ScatteringComponent::SPECULAR;

    ColorRgb e;

    if ( light->getMaterial() == NULL || !light->getMaterial()->hasEmission() ) {
        e = ColorRgb(0.0, 0.0, 0.0);
    } else {
        e = light->getMaterial()->emittance(all);
    }
    return ColorRgbMutable(e).average();
}

double
LightList::computeOneLightImportanceReal(
    const Patch *light,
    const Vector3Dd *point,
    const Vector3Dd *normal,
    double emittedFlux)
{
    // ComputeOneLightImportance for real patches
    int tried = 0;  // No positions on the patch are tried yet
    int done = false;
    double contribution = 0.0;
    Vector3Dd lightPoint;
    Vector3Dd lightNormal;
    Vector3Dd dir;
    double cosRayPatch;
    double cosRayLight;
    double dist2;

    while ( !done && tried <= light->getNumberOfVertices() ) {
        // Choose a point on the patch according to 'tried'

        if ( tried == 0 ) {
            lightPoint = light->midPoint();
            lightNormal = light->getNormal();
        } else {
            lightPoint = *(light->getVertices()[tried - 1]->point);
            if ( light->getVertices()[tried - 1]->normal != NULL ) {
                lightNormal = *(light->getVertices()[tried - 1]->normal);
            } else {
                lightNormal = light->getNormal();
            }
        }

        // Estimate the contribution

        // Ray direction (but no ray is shot of course)
        Vector3Dd copy(point->x(), point->y(), point->z());

        dir = lightPoint.subtract(copy);
        dist2 = dir.lengthSquared();

        // Cosines have an addition distance length in them
        cosRayLight = -dir.dotProduct(lightNormal);
        cosRayPatch = dir.dotProduct(*normal);

        if ( cosRayLight > 0 && cosRayPatch > 0 ) {
            // Orientation of surfaces ok.
            // BRDF is not taken into account since
            // we're expecting diffuse/glossy surfaces here.

            contribution = (cosRayPatch * cosRayLight * emittedFlux / (M_PI * dist2));
            done = true;
        }

        tried++; // Try next point on light
    }

    return contribution;
}

double
LightList::computeOneLightImportance(
    const Patch *light,
    const Vector3Dd *point,
    const Vector3Dd *normal,
    double emittedFlux)
{
    // TODO!!!  1) patch should become class
    //          2) virtual patch should become child-class
    //          3) this method should be handled by specialisation
    if ( light->hasZeroVertices() ) {
        return cmptOneLightImpVrtl(light, point, normal, emittedFlux);
    } else {
        return computeOneLightImportanceReal(light, point, normal, emittedFlux);
    }
}

void
LightList::computeLightImportance(const Vector3Dd *point, const Vector3Dd *normal, double epsilon) {
    if ((Numeric::vectorsEqual(*point, lastPoint, epsilon)) &&
        (Numeric::vectorsEqual(*normal, lastNormal, epsilon)) ) {
        return; // Still ok !!
    }

    importance.clear();
    for ( int i = 0; i < lights.size(); i++ ) {
        importance.add(computeOneLightImportance(lights.get(i), point, normal, flux.getWeight(i)));
    }
}

Patch *
LightList::sampleImportant(const Vector3Dd *point, const Vector3Dd *normal, double *x1, double *pdf, double epsilon) {
    computeLightImportance(point, normal, epsilon);

    if ( importance.getTotal() == 0 ) {
        // No light is important, but we must return one (->optimize ?)
        return (sample(x1, pdf));
    }

    return sampleFrom(importance, x1, pdf);
}

double
LightList::evalPdfImportant(
    const Patch *light,
    const Vector3Dd */*lightPoint*/,
    const Vector3Dd *litPoint,
    const Vector3Dd *normal,
    double epsilon)
{
    double pdf;

    computeLightImportance(litPoint, normal, epsilon);

    // Search the light in the list :-(
    const long count = lights.size();
    long index = 0;
    while ( index < count && lights.get(index) != light ) {
        index++;
    }

    if ( index >= count ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::evalPdfImportant", "Could not find light");
        return 0.0;
    }

    // Prob for choosing this light
    if ( importance.getTotal() < epsilon ) {
        pdf = 0.0;
    } else {
        pdf = importance.getWeight((int)index) / importance.getTotal();
    }

    return pdf;
}
