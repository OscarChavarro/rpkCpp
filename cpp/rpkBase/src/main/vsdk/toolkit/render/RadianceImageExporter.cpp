#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/render/ImageOutputTarget.h"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/render/RadianceImageExporter.h"
#include "vsdk/toolkit/render/ScreenBuffer.h"
#include "vsdk/toolkit/render/SoftIdsWrapper.h"

void
RadianceImageExporter::exportImage(
    const char *fileName,
    java::OutputStream *outputStream,
    const int isPipe,
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    ToneMappingContext *toneMapOptions,
    const RendererConfiguration *renderOptions,
    double epsilon)
{
    if ( outputStream == nullptr || scene == nullptr || scene->camera == nullptr ) {
        return;
    }

    if ( toneMapOptions == nullptr ) {
        Logger::reportMessage("RadianceImageExporter", Logger::ERROR, "RadianceImageExporter::exportImage", "Tone mapping context not provided for image export");
        return;
    }

    const CameraRaySampler raySampler(*scene->camera);
    ScreenBuffer screenBuffer(nullptr, &raySampler, toneMapOptions);
    SoftIdsWrapper idRenderer(scene, renderOptions, epsilon);

    long width;
    long height;
    idRenderer.getSize(&width, &height);
    if ( width != screenBuffer.getHRes() || height != screenBuffer.getVRes() ) {
        Logger::reportMessage("RadianceImageExporter", Logger::ERROR, "RadianceImageExporter::exportImage", "ID buffer size does not match screen size");
        return;
    }

    for ( int y = 0; y < height; y++ ) {
        for ( int x = 0; x < width; x++ ) {
            const Patch *patch = idRenderer.getPatchAtPixel(x, y);
            if ( patch != nullptr ) {
                const ColorRgb radiance = RadianceImageExporter::getRadianceAtPixel(
                    &screenBuffer,
                    &raySampler,
                    x,
                    y,
                    patch,
                    radianceMethod,
                    renderOptions,
                    epsilon);
                screenBuffer.add(x, y, radiance);
            }
        }
    }

    ImageOutputTarget *imageOutputTarget = ImageOutputTarget::create(fileName, outputStream, isPipe);
    if ( imageOutputTarget == nullptr ) {
        return;
    }

    screenBuffer.writeFile(imageOutputTarget);
    delete imageOutputTarget;
}

void
RadianceImageExporter::clipUv(int numberOfVertices, double *u, double *v, double epsilon) {
    if ( *u > 1.0 - epsilon ) {
        *u = 1.0 - epsilon;
    }
    if ( *v > 1.0 - epsilon ) {
        *v = 1.0 - epsilon;
    }
    if ( numberOfVertices == 3 && (*u + *v) > 1.0 - epsilon ) {
        if ( *u > *v ) {
            *u = 1.0 - *v - epsilon;
        } else {
            *v = 1.0 - *u - epsilon;
        }
    }
    if ( *u < epsilon ) {
        *u = epsilon;
    }
    if ( *v < epsilon ) {
        *v = epsilon;
    }
}

ColorRgb
RadianceImageExporter::getRadianceAtPixel(
    const ScreenBuffer *screenBuffer,
    const CameraRaySampler *camera,
    int x,
    int y,
    const Patch *patch,
    const RadianceMethod *radianceMethod,
    const RendererConfiguration *renderOptions,
    double epsilon)
{
    const ColorRgb radiance{};

    if ( screenBuffer == nullptr || camera == nullptr || patch == nullptr || radianceMethod == nullptr || renderOptions == nullptr ) {
        return radiance;
    }

    Vector3Dd rayDirection = screenBuffer->getPixelVector(x, y);
    rayDirection = rayDirection.normalized(epsilon);

    const double denominator = patch->getNormal().dotProduct(rayDirection);
    if ( denominator <= epsilon && denominator >= -epsilon ) {
        return radiance;
    }

    const double distance =
        -(patch->getNormal().dotProduct(camera->getEyePosition()) + patch->getPlaneConstant()) / denominator;
    Vector3Dd hitPoint;
    hitPoint = camera->getEyePosition().add(rayDirection.multiply(static_cast<double>(distance)));

    double u;
    double v;
    patch->uv(&hitPoint, &u, &v);
    RadianceImageExporter::clipUv(patch->getNumberOfVertices(), &u, &v, epsilon);

    const Vector3Dd eyeDirection(-rayDirection.x(), -rayDirection.y(), -rayDirection.z());
    return radianceMethod->getRadiance(camera, patch, u, v, eyeDirection, renderOptions, epsilon);
}
