#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/numericalAnalysis/PatchVisitor.h"
#include "vsdk/toolkit/raycasting/bidirectionalRaytracing/LightList.h"

LightListIterator::LightListIterator(LightList &list):
    iterator(list.entries())
{
}

Patch *
LightListIterator::First(LightList &list) {
    iterator.init(list.entries());

    LightInfo *li = iterator.nextOnSequence();
    if ( li != nullptr ) {
        return li->light;
    } else {
        return nullptr;
    }
}

Patch *
LightListIterator::Next() {
    LightInfo *li = iterator.nextOnSequence();
    if ( li ) {
        return li->light;
    } else {
        return nullptr;
    }
}

LightList::LightList(const java::ArrayList<Patch *> *list, bool includeVirtualPatches) {
    LightInfo info{};
    ColorRgb lightColor(0.0, 0.0, 0.0);

    totalFlux = 0.0;
    lightCount = 0;
    includeVirtual = includeVirtualPatches;
    totalImp = 0.0;

    for ( int i = 0; list != nullptr && i < list->size(); i++ ) {
        Patch *light = list->get(i);
        if ( (!light->hasZeroVertices() || includeVirtual)
            && ( light->getMaterial()->getEdf() != nullptr ) ) {
            info.light = light;

            // calc emittedFlux
            if ( light->hasZeroVertices() ) {
                ColorRgb e(0.0, 0.0, 0.0);
                if ( light->getMaterial()->getEdf() == nullptr ) {
                    e = ColorRgb(0.0, 0.0, 0.0);
                } else {
                    e = light->getMaterial()->getEdf()->phongEmittance(nullptr, DIFFUSE_COMPONENT);
                }
                info.emittedFlux = e.average();
            } else {
                lightColor = PatchVisitor::averageEmittance(light, DIFFUSE_COMPONENT);
                info.emittedFlux = lightColor.average() * light->getArea();
            }

            totalFlux += info.emittedFlux;
            lightCount++;
            append(info);
        }
    }
}

LightList::~LightList() {
    removeAll();
}

CircularList<LightInfo> &
LightList::entries() {
    return *this;
}

/**
Returns sampled patch, scales x_1 back to a random in 0..1
*/
Patch *
LightList::sample(double *x1, double *pdf) {
    LightInfo *info;
    LightInfo *lastInfo;
    CircularListIterator<LightInfo> iterator(*this);

    double rnd = *x1 * totalFlux;
    double currentSum;

    info = iterator.nextOnSequence();
    while ( (info != nullptr) && (info->light->hasZeroVertices()) && (!includeVirtual) ) {
        info = iterator.nextOnSequence();
    }

    if ( info == nullptr ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::sample", "No lights available");
        return nullptr;
    }

    currentSum = info->emittedFlux;

    while ( (rnd > currentSum) && (info != nullptr) ) {
        lastInfo = info;
        info = iterator.nextOnSequence();
        while ((info != nullptr) && (info->light->hasZeroVertices()) && (!includeVirtual) ) {
            info = iterator.nextOnSequence();
        }

        if ( info != nullptr ) {
            currentSum += info->emittedFlux;
        } else {
            info = lastInfo;
            rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
        }
    }

    if ( info != nullptr ) {
        *x1 = ((*x1 - ((currentSum - info->emittedFlux) / totalFlux)) /
               (info->emittedFlux / totalFlux));
        *pdf = info->emittedFlux / totalFlux;
        return (info->light);
    }

    return nullptr;
}

double
LightList::evalPdfVirtual(const Patch *light, const Vector3Dd */*point*/) const {
    // EvalPDF for virtual patches (see EvalPDF)
    double probabilityDensityFunction;

    // Prob for choosing this light
    char all = DIFFUSE_COMPONENT | GLOSSY_COMPONENT | SPECULAR_COMPONENT;

    ColorRgb e(0.0, 0.0, 0.0);
    if ( light->getMaterial()->getEdf() == nullptr) {
        e = ColorRgb(0.0, 0.0, 0.0);
    } else {
        e = light->getMaterial()->getEdf()->phongEmittance(nullptr, all);
    }
    probabilityDensityFunction = e.average() / totalFlux;

    return probabilityDensityFunction;
}

double
LightList::evalPdfReal(const Patch *light, const Vector3Dd */*point*/) const {
    // Eval PDF for normal patches (see EvalPDF)
    ColorRgb color(0.0, 0.0, 0.0);
    double pdf;

    color = PatchVisitor::averageEmittance(light, DIFFUSE_COMPONENT);

    // Prob for choosing this light
    pdf = color.average() * light->getArea() / totalFlux;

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
LightList::computeOneLightImportanceVirtual(
    const Patch *light,
    const Vector3Dd *,
    const Vector3Dd *,
    double) {
    // ComputeOneLightImportance for virtual patches
    char all = DIFFUSE_COMPONENT | GLOSSY_COMPONENT | SPECULAR_COMPONENT;

    ColorRgb e(0.0, 0.0, 0.0);

    if ( light->getMaterial()->getEdf() == nullptr ) {
        e = ColorRgb(0.0, 0.0, 0.0);
    } else {
        e = light->getMaterial()->getEdf()->phongEmittance(nullptr, all);
    }
    return e.average();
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
            if ( light->getVertices()[tried - 1]->normal != nullptr ) {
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
        return computeOneLightImportanceVirtual(light, point, normal, emittedFlux);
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


    LightInfo *info;
    CircularListIterator<LightInfo> iterator(*this);
    double imp;

    totalImp = 0.0;

    // next
    info = iterator.nextOnSequence();
    while ((info != nullptr) && (info->light->hasZeroVertices()) && (!includeVirtual) ) {
        info = iterator.nextOnSequence();
    }

    while ( info ) {
        imp = computeOneLightImportance(info->light, point, normal,
                                        info->emittedFlux);
        totalImp += static_cast<double>(imp);
        info->importance = static_cast<double>(imp);

        // next
        info = iterator.nextOnSequence();
        while ( (info != nullptr) && (info->light->hasZeroVertices()) && (!includeVirtual) ) {
            info = iterator.nextOnSequence();
        }
    }
}

Patch *
LightList::sampleImportant(const Vector3Dd *point, const Vector3Dd *normal, double *x1, double *pdf, double epsilon) {
    const LightInfo *info;
    const LightInfo *lastInfo;
    CircularListIterator<LightInfo> iterator(*this);
    double rnd;
    double currentSum;

    computeLightImportance(point, normal, epsilon);

    if ( totalImp == 0 ) {
        // No light is important, but we must return one (->optimize ?)
        return (sample(x1, pdf));
    }

    rnd = *x1 * totalImp;

    // Next
    info = iterator.nextOnSequence();
    while ( (info != nullptr) && (info->light->hasZeroVertices()) && (!includeVirtual) ) {
        info = iterator.nextOnSequence();
    }

    if ( info == nullptr ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::sample", "No lights available");
        return nullptr;
    }

    currentSum = info->importance;

    while ( (rnd > currentSum) && (info != nullptr) ) {
        lastInfo = info;

        // next
        info = iterator.nextOnSequence();
        while ( info != nullptr && info->light->hasZeroVertices() && !includeVirtual ) {
            info = iterator.nextOnSequence();
        }

        if ( info != nullptr ) {
            currentSum += info->importance;
        } else {
            info = lastInfo;
            rnd = currentSum - 1.0; // :-(  Damn double inaccuracies
        }
    }

    if ( info != nullptr ) {
        *x1 = ((*x1 - ((currentSum - info->importance) / totalImp)) /
               (info->importance / totalImp));
        *pdf = info->importance / totalImp;
        return (info->light);
    }

    return nullptr;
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
    const LightInfo *info;
    CircularListIterator<LightInfo> iterator(*this);

    computeLightImportance(litPoint, normal, epsilon);

    // Search the light in the list :-(

    while ( (info = iterator.nextOnSequence()) && info->light != light );

    if ( info == nullptr ) {
        Logger::reportMessage("LightList", Logger::WARNING, "CLightList::evalPdfImportant", "Could not find light");
        return 0.0;
    }

    // Prob for choosing this light
    if ( totalImp < epsilon ) {
        pdf = 0.0;
    } else {
        pdf = info->importance / totalImp;
    }

    return pdf;
}
