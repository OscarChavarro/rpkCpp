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

LightList::LightList(const ArrayList<Patch *> *list, bool includeVirtualPatches): lights() {
    LightInfo info = LightInfo();
    ColorRgb lightColor;

    totalFlux = 0.0;
    lightCount = 0;
    includeVirtual = includeVirtualPatches;
    totalImp = 0.0;

    for ( int i = 0; list != NULL && i < list->size(); i++ ) {
        Patch *light = list->get(i);
        if ( (!light->hasZeroVertices() || includeVirtual)
            && ( light->getMaterial() != NULL && light->getMaterial()->hasEmission() ) ) {
            info.light = light;

            // calc emittedFlux
            if ( light->hasZeroVertices() ) {
                ColorRgb e;
                if ( light->getMaterial() == NULL || !light->getMaterial()->hasEmission() ) {
                    e = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    e = light->getMaterial()->emittance(ScatteringComponent::DIFFUSE);
                }
                info.emittedFlux = ColorRgbMutable(e).average();
            } else {
                lightColor = PatchRadiometry::averageEmittance(light, ScatteringComponent::DIFFUSE);
                info.emittedFlux = ColorRgbMutable(lightColor).average() * light->getArea();
            }

            totalFlux += info.emittedFlux;
            lightCount++;
            lights.add(info);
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
    return lights.get(index).light;
}

/**
Index of the first light at or after `from` that the sampling routines
consider (virtual lights only when they are included), or size() when none
*/
long
LightList::nextSampledIndex(long from) const {
    const long count = lights.size();
    long index = from;
    while ( index < count && lights.get(index).light->hasZeroVertices() && !includeVirtual ) {
        index++;
    }
    return index;
}

/**
Returns sampled patch, scales x_1 back to a random in 0..1
*/
Patch *
LightList::sample(double *x1, double *pdf) {
    const long count = lights.size();
    double rnd = *x1 * totalFlux;
    double currentSum;

    long index = nextSampledIndex(0);
    if ( index >= count ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::sample", "No lights available");
        return NULL;
    }
    const LightInfo *info = &lights.get(index);

    currentSum = info->emittedFlux;

    while ( rnd > currentSum ) {
        const LightInfo *lastInfo = info;
        index = nextSampledIndex(index + 1);

        if ( index < count ) {
            info = &lights.get(index);
            currentSum += info->emittedFlux;
        } else {
            info = lastInfo;
            rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
        }
    }

    *x1 = ((*x1 - ((currentSum - info->emittedFlux) / totalFlux)) /
           (info->emittedFlux / totalFlux));
    *pdf = info->emittedFlux / totalFlux;
    return info->light;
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
    probabilityDensityFunction = ColorRgbMutable(e).average() / totalFlux;

    return probabilityDensityFunction;
}

double
LightList::evalPdfReal(const Patch *light, const Vector3Dd */*point*/) const {
    // Eval PDF for normal patches (see EvalPDF)
    ColorRgb color;
    double pdf;

    color = PatchRadiometry::averageEmittance(light, ScatteringComponent::DIFFUSE);

    // Prob for choosing this light
    pdf = ColorRgbMutable(color).average() * light->getArea() / totalFlux;

    return pdf;
}

double
LightList::evalPdf(const Patch *light, const Vector3Dd *point, double epsilon) const {
    // TODO!!!  1) patch should become class
    //          2) virtual patch should become child-class
    //          3) this method should be handled by specialisation
    if ( totalFlux < epsilon ) {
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

    const long count = lights.size();

    totalImp = 0.0;

    for ( long index = nextSampledIndex(0); index < count; index = nextSampledIndex(index + 1) ) {
        LightInfo &info = lights.get(index);
        const double imp = computeOneLightImportance(info.light, point, normal, info.emittedFlux);
        totalImp += imp;
        info.importance = imp;
    }
}

Patch *
LightList::sampleImportant(const Vector3Dd *point, const Vector3Dd *normal, double *x1, double *pdf, double epsilon) {
    computeLightImportance(point, normal, epsilon);

    if ( totalImp == 0 ) {
        // No light is important, but we must return one (->optimize ?)
        return (sample(x1, pdf));
    }

    const long count = lights.size();
    double rnd = *x1 * totalImp;

    long index = nextSampledIndex(0);
    if ( index >= count ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::sample", "No lights available");
        return NULL;
    }
    const LightInfo *info = &lights.get(index);

    double currentSum = info->importance;

    while ( rnd > currentSum ) {
        const LightInfo *lastInfo = info;
        index = nextSampledIndex(index + 1);

        if ( index < count ) {
            info = &lights.get(index);
            currentSum += info->importance;
        } else {
            info = lastInfo;
            rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
        }
    }

    *x1 = ((*x1 - ((currentSum - info->importance) / totalImp)) /
           (info->importance / totalImp));
    *pdf = info->importance / totalImp;
    return info->light;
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
    while ( index < count && lights.get(index).light != light ) {
        index++;
    }

    if ( index >= count ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::evalPdfImportant", "Could not find light");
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
