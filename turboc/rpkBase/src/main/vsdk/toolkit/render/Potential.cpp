/**
Routines dealing with view potential
*/

#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"
#include "vsdk/toolkit/common/logging/LoggerFormat.h"
#include "vsdk/toolkit/render/Canvas.h"
#include "vsdk/toolkit/render/Potential.h"
#include "vsdk/toolkit/render/Softids.h"

/**
In analogy with [SMIT1992] Smits, "Importance-driven Radiosity", SIGGRAPH '92, we
call the integral of potential over surface area "importance"
*/

/**
Updates directly received potential for all patches
*/
void
Potential::updateDirectPotential(const Scene *scene, bool backfaceCulling, double epsilon) {
    Canvas::canvasPushMode();

    const CameraRaySampler raySampler(*scene->camera);
    FaceVisibilityBuffer target(((int)(scene->camera->getViewportXSize())), ((int)(scene->camera->getViewportYSize())), FaceIndexSample());
    SoftIds::renderVisibleFaces(*scene, backfaceCulling, target, epsilon);
    const long x = target.getWidth();
    const long y = target.getHeight();

    Canvas::canvasPullMode();

    long lostPixels = 0;

    // Build a table to convert a patch ID to the corresponding Patch
    const int nextPatchId = Patch::getNextId();
    if ( nextPatchId <= 0 ) {
        return;
    }
    unsigned long maximumPatchId = ((unsigned long)(nextPatchId - 1));
    Patch **id2patch = new Patch *[maximumPatchId + 1];
    for ( unsigned long i = 0; i <= maximumPatchId; i++ ) {
        id2patch[i] = NULL;
    }
    for ( int i = 0; scene->patchList != NULL && i < scene->patchList->size(); i++ ) {
        Patch *patch = scene->patchList->get(i);
        id2patch[patch->getId()] = patch;
    }

    // Allocate space for an array to hold the new direct potential of the patches
    double *newDirectImportance = new double[maximumPatchId + 1];
    for ( unsigned long i = 0; i <= maximumPatchId; i++ ) {
        newDirectImportance[i] = 0.0;
    }

    // h and v are the horizontal resp. vertical distance between two
    // neighboring pixels on the screen at distance 1 from the eye
    const double h = raySampler.getViewPlaneWidth() / ((double)(x));
    const double v = raySampler.getViewPlaneHeight() / ((double)(y));
    const double pixelArea = h * v;

    // Row j of the target counts from the bottom of the image
    for ( long j = y - 1; j >= 0; j-- ) {
        const double viewportY = ((double)(y - 1 - j)) + 0.5;
        for ( long i = 0; i < x; i++ ) {
            const FaceIndexSample face = target.getSample((int)i, (int)j);
            const unsigned long the_id = face.isBackground() ? 0 :
                scene->getFace(face.getIndex())->getId() & 0xffffffUL;

            if ( the_id > 0 && the_id <= maximumPatchId ) {
                Vector3Dd pixDir;

                // Compute direction to center of pixel
                pixDir = raySampler.generateDirection(((double)(i)) + 0.5, viewportY);

                // Delta_importance = (cosine of the angle between the direction to
                // the pixel and the viewing direction, over the distance from the
                // eye point to the pixel) squared, times area of the pixel
                double deltaImportance = raySampler.getFront().dotProduct(pixDir) / pixDir.dotProduct(pixDir);
                deltaImportance *= deltaImportance * pixelArea;
                newDirectImportance[the_id] += deltaImportance;
            } else if ( the_id > maximumPatchId ) {
                lostPixels++;
            }
        }
    }

    if ( lostPixels > 0 ) {
        Logger::reportMessage("Potential", Logger::WARNING, "", LoggerFormat::format("%d lost pixels", lostPixels));
    }

    DirectPotentialTable * const directPotentials = scene->getDirectPotentials();
    double maximumPotential = 0.0;
    double maximumImportance = 0.0;
    for ( unsigned long i = 1; i <= maximumPatchId; i++ ) {
        Patch *patch = id2patch[i];

        if ( patch != NULL ) {
            const int faceIndex = patch->getFaceIndex();
            directPotentials->set(faceIndex, ((double)(newDirectImportance[i] / patch->getArea())));

            if ( directPotentials->get(faceIndex) > maximumPotential ) {
                maximumPotential = directPotentials->get(faceIndex);
            }
            if ( newDirectImportance[i] > maximumImportance ) {
                maximumImportance = newDirectImportance[i];
            }
        }
    }
    directPotentials->setMaximums(maximumPotential, maximumImportance);

    delete[] newDirectImportance;
    delete[] id2patch;
}

void
Potential::softUpdateDirectVisibility(const Scene *scene, bool backfaceCulling, double epsilon) {
    const long long t = System::nanoTime();

    FaceVisibilityBuffer target(((int)(scene->camera->getViewportXSize())), ((int)(scene->camera->getViewportYSize())), FaceIndexSample());
    SoftIds::renderVisibleFaces(*scene, backfaceCulling, target, epsilon);

    FaceVisibilityTable *const faceVisibility = scene->getFaceVisibility();
    for ( int i = 0; i < faceVisibility->getNumberOfFaces(); i++ ) {
        faceVisibility->setVisible(i, false);
    }
    for ( int y = 0; y < target.getHeight(); y++ ) {
        for ( int x = 0; x < target.getWidth(); x++ ) {
            const FaceIndexSample face = target.getSample(x, y);
            if ( !face.isBackground() ) {
                faceVisibility->setVisible(face.getIndex(), true);
            }
        }
    }

    System::err.printf("Determining visible patches in software took %g sec\n",
        ((double)(((double)(System::nanoTime() - t)) / 1000000000.0)));
}

/**
Updates view visibility status of all patches
*/
void
Potential::updateDirectVisibility(const Scene *scene, bool backfaceCulling, double epsilon) {
    Canvas::canvasPushMode();
    Potential::softUpdateDirectVisibility(scene, backfaceCulling, epsilon);
    Canvas::canvasPullMode();
}
