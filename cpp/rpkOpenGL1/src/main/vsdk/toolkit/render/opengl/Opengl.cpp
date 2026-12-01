#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/material/RendererConfiguration.h"
#include "vsdk/toolkit/common/logging/Logger.h"

#ifdef OPEN_GL_ENABLED
    #ifdef __APPLE__
        #include <OpenGL/glu.h>
    #else
        #include <GL/glu.h>
    #endif

    #include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#endif

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/render/opengl/RadianceHierarchyOpenGLRenderer.h"
#include "vsdk/toolkit/render/opengl/Opengl.h"
#include "vsdk/toolkit/render/opengl/RenderOpenGL.h"
#include "java/lang/System.h"

const ToneMappingContext *Opengl::activeToneMapOptions = nullptr;
static bool openGlMissingToneMapWarningShown = false;

#ifdef OPEN_GL_ENABLED
/**
Sends one vertex to OpenGL in double precision
*/
static inline void
openGlVertex(const Vector3Dd &point) {
    glVertex3d(point.x(), point.y(), point.z());
}
#endif

#ifdef OPEN_GL_ENABLED
void
Opengl::openGlRenderClearWindow(const Camera *camera) {
    glClearColor(camera->background.getR(), camera->background.getG(), camera->background.getB(), 0.0);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
#endif

/**
Renders a line from point p to point q, for example debugging
*/
void
Opengl::openGlRenderLine(Vector3Dd *x, Vector3Dd *y) {
#ifdef OPEN_GL_ENABLED
    glDisable(GL_POLYGON_OFFSET_FILL);

    glBegin(GL_LINES);
        openGlVertex(*x);
        openGlVertex(*y);
    glEnd();

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0, 1.0);
#endif
}

/**
Sets the current color for line or outline drawing
*/
void
Opengl::openGlRenderSetColor(const ColorRgb *rgb, const RendererConfiguration *renderOptions) {
    (void) renderOptions;
    ColorRgb correctedRgb = *rgb;
    if ( Opengl::activeToneMapOptions != nullptr ) {
        correctedRgb = ToneMap::toneMappingGammaCorrection(correctedRgb, *Opengl::activeToneMapOptions);
    } else if ( !openGlMissingToneMapWarningShown ) {
        Logger::reportMessage("Opengl", Logger::WARNING, "Opengl::openGlRenderSetColor", "Tone mapping context not set in active scene, using uncorrected color");
        openGlMissingToneMapWarningShown = true;
    }
#ifdef OPEN_GL_ENABLED
    glColor3d(correctedRgb.getR(), correctedRgb.getG(), correctedRgb.getB());
#endif
}

/**
Renders a convex polygon flat shaded in the current color
*/
void
Opengl::openGlRenderPolygonFlat(int numberOfVertices, Vector3Dd *vertices) {
#ifdef OPEN_GL_ENABLED
    glBegin(GL_POLYGON);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        openGlVertex(vertices[i]);
    }
    glEnd();
#endif
}

/**
Renders a convex polygon with Gouraud shading
*/
void
Opengl::openGlRenderPolygonGouraud(
    int numberOfVertices,
    Vector3Dd *vertices,
    const ColorRgb *verticesColors,
    const RendererConfiguration *renderOptions)
{
#ifdef OPEN_GL_ENABLED
    glBegin(GL_POLYGON);
    for ( int i = 0; i < numberOfVertices; i++ ) {
        Opengl::openGlRenderSetColor(&verticesColors[i], renderOptions);
        openGlVertex(vertices[i]);
    }
    glEnd();
#endif
}

#ifdef OPEN_GL_ENABLED

Vector3Dd
Opengl::sceneRotationPivot(const Scene *scene) {
    if ( scene == nullptr ) {
        return Vector3Dd(0.0, 0.0, 0.0);
    }

    if ( scene->clusteredRootGeometry != nullptr && scene->clusteredRootGeometry->bounded ) {
        return scene->clusteredRootGeometry->boundingBox.centroid();
    }

    if ( scene->geometryList != nullptr && scene->geometryList->size() > 0 ) {
        AxisAlignedBoundingBox sceneBounds = AxisAlignedBoundingBox::empty();
        RpkGeometry::listBounds(scene->geometryList, &sceneBounds);
        return sceneBounds.centroid();
    }

    return Vector3Dd(0.0, 0.0, 0.0);
}

void
Opengl::viewportAxesInWorld(const Scene *scene, Vector3Dd *axisU, Vector3Dd *axisV, double epsilon) {
    if ( axisU == nullptr || axisV == nullptr ) {
        return;
    }

    *axisU = Vector3Dd(1.0, 0.0, 0.0);
    *axisV = Vector3Dd(0.0, 1.0, 0.0);

    if ( scene == nullptr || scene->camera == nullptr ) {
        return;
    }

    const Camera *camera = scene->camera;

    Vector3Dd cameraU;
    cameraU = camera->X;
    Vector3Dd cameraV;
    cameraV = camera->Y;

    if ( cameraU.lengthSquared() < epsilon || cameraV.lengthSquared() < epsilon ) {
        Vector3Dd viewDirection;
        viewDirection = camera->lookPosition.subtract(camera->eyePosition);
        if ( viewDirection.lengthSquared() < epsilon ) {
            return;
        }
        viewDirection = viewDirection.normalized(epsilon);

        Vector3Dd upDirection;
        upDirection = camera->upDirection;
        if ( upDirection.lengthSquared() < epsilon ) {
            upDirection = Vector3Dd(0.0, 0.0, 1.0);
        } else {
            upDirection = upDirection.normalized(epsilon);
        }

        cameraU = viewDirection.crossProduct(upDirection);
        if ( cameraU.lengthSquared() < epsilon ) {
            upDirection = Vector3Dd(0.0, 1.0, 0.0);
            cameraU = viewDirection.crossProduct(upDirection);
        }
        if ( cameraU.lengthSquared() < epsilon ) {
            return;
        }
        cameraU = cameraU.normalized(epsilon);
        cameraV = viewDirection.crossProduct(cameraU);
    }

    if ( cameraU.lengthSquared() < epsilon || cameraV.lengthSquared() < epsilon ) {
        return;
    }

    cameraU = cameraU.normalized(epsilon);
    cameraV = cameraV.normalized(epsilon);

    *axisU = cameraU;
    *axisV = cameraV;
}

void
Opengl::openGlRenderPatchFlat(const Patch *patch, const ColorRgb &color, const RendererConfiguration *renderOptions) {
    Opengl::openGlRenderSetColor(&color, renderOptions);
    switch ( patch->getNumberOfVertices() ) {
        case 3:
            glBegin(GL_TRIANGLES);
            openGlVertex(*patch->getVertices()[0]->point);
            openGlVertex(*patch->getVertices()[1]->point);
            openGlVertex(*patch->getVertices()[2]->point);
            glEnd();
            break;
        case 4:
            glBegin(GL_QUADS);
            openGlVertex(*patch->getVertices()[0]->point);
            openGlVertex(*patch->getVertices()[1]->point);
            openGlVertex(*patch->getVertices()[2]->point);
            openGlVertex(*patch->getVertices()[3]->point);
            glEnd();
            break;
        default:
            glBegin(GL_POLYGON);
            for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
                openGlVertex(*patch->getVertices()[i]->point);
            }
            glEnd();
    }
}

void
Opengl::openGlRenderPatchSmooth(const Patch *patch, const RendererConfiguration *renderOptions) {
    switch ( patch->getNumberOfVertices() ) {
        case 3:
            glBegin(GL_TRIANGLES);
            Opengl::openGlRenderSetColor(&patch->getVertices()[0]->color, renderOptions);
            openGlVertex(*patch->getVertices()[0]->point);
            Opengl::openGlRenderSetColor(&patch->getVertices()[1]->color, renderOptions);
            openGlVertex(*patch->getVertices()[1]->point);
            Opengl::openGlRenderSetColor(&patch->getVertices()[2]->color, renderOptions);
            openGlVertex(*patch->getVertices()[2]->point);
            glEnd();
            break;
        case 4:
            glBegin(GL_QUADS);
            Opengl::openGlRenderSetColor(&patch->getVertices()[0]->color, renderOptions);
            openGlVertex(*patch->getVertices()[0]->point);
            Opengl::openGlRenderSetColor(&patch->getVertices()[1]->color, renderOptions);
            openGlVertex(*patch->getVertices()[1]->point);
            Opengl::openGlRenderSetColor(&patch->getVertices()[2]->color, renderOptions);
            openGlVertex(*patch->getVertices()[2]->point);
            Opengl::openGlRenderSetColor(&patch->getVertices()[3]->color, renderOptions);
            openGlVertex(*patch->getVertices()[3]->point);
            glEnd();
            break;
        default:
            glBegin(GL_POLYGON);
            for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
                Opengl::openGlRenderSetColor(&patch->getVertices()[i]->color, renderOptions);
                openGlVertex(*patch->getVertices()[i]->point);
            }
            glEnd();
    }
}
#endif

/**
Renders the patch outline in the current color
*/
void
Opengl::openGlRenderPatchOutline(const Patch *patch) {
#ifdef OPEN_GL_ENABLED
    glBegin(GL_LINE_LOOP);
    for ( int i = 0; i < patch->getNumberOfVertices(); i++ ) {
        openGlVertex(*patch->getVertices()[i]->point);
    }
    glEnd();
#endif
}

/**
Renders the all the patches using default colors
*/
void
Opengl::openGlRenderPatchCallBack(const Patch *patch, const Camera *camera, const RendererConfiguration *renderOptions, const FaceColorTable *faceColors) {
#ifdef OPEN_GL_ENABLED
    if ( !renderOptions->isNoShading() ) {
        if ( renderOptions->isSmoothShading() ) {
            Opengl::openGlRenderPatchSmooth(patch, renderOptions);
        } else {
            Opengl::openGlRenderPatchFlat(patch, faceColors->get(patch->getFaceIndex()), renderOptions);
        }
    }

    if ( renderOptions->isDrawOutlines() &&
         (patch->getNormal().dotProduct(camera->eyePosition) + patch->getPlaneConstant() > VSDK::EPSILON) ) {
        const ColorRgb &outlineColor = renderOptions->getOutlineColor();
        Opengl::openGlRenderSetColor(&outlineColor, renderOptions);
        Opengl::openGlRenderPatchOutline(patch);
    }
#endif
}

#ifdef OPEN_GL_ENABLED
/**
Sets line width for outlines, etc
*/
void
Opengl::openGlRenderSetLineWidth(double width) {
    glLineWidth(static_cast<GLfloat>(width)); // OpenGL has no double line width
}

void
Opengl::openGlRenderSetCamera(Camera *camera, const java::ArrayList<RpkGeometry *> *sceneGeometries, double epsilon) {
    Opengl::openGlRenderClearWindow(camera);

    // Use the full viewport
    glViewport(0, 0, camera->xSize, camera->ySize);

    // Determine distance to front- and back-clipping plane
    RenderOpenGL::renderGetNearFar(camera, sceneGeometries, epsilon);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(camera->verticalFov * 2.0,
                   static_cast<double>(camera->xSize) / static_cast<double>(camera->ySize),
                   camera->near / 10,
                   camera->far * 10);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    gluLookAt(camera->eyePosition.x(), camera->eyePosition.y(), camera->eyePosition.z(),
              camera->lookPosition.x(), camera->lookPosition.y(), camera->lookPosition.z(),
              camera->upDirection.x(), camera->upDirection.y(), camera->upDirection.z());
}

void
Opengl::openGlApplyDebugSceneRotation(const Scene *scene, const GlutDebugState *debugState, double epsilon) {
    if ( debugState == nullptr ) {
        return;
    }

    const bool hasRotation =
        debugState->angleAroundViewportU != 0.0 ||
        debugState->angleAroundViewportV != 0.0;
    if ( !hasRotation ) {
        return;
    }

    const Vector3Dd pivot = Opengl::sceneRotationPivot(scene);
    Vector3Dd axisU;
    Vector3Dd axisV;
    Opengl::viewportAxesInWorld(scene, &axisU, &axisV, epsilon);

    glTranslated(pivot.x(), pivot.y(), pivot.z());
    glRotated(debugState->angleAroundViewportU, axisU.x(), axisU.y(), axisU.z());
    glRotated(debugState->angleAroundViewportV, axisV.x(), axisV.y(), axisV.z());
    glTranslated(-pivot.x(), -pivot.y(), -pivot.z());
}

void
Opengl::openGlReallyRender(
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RendererConfiguration *renderOptions,
    const GlutDebugState *debugState,
    double epsilon)
{
    glPushMatrix();
    Opengl::openGlApplyDebugSceneRotation(scene, debugState, epsilon);
    if ( radianceMethod != nullptr ) {
        if ( RadianceHierarchyOpenGLRenderer::hierarchyView(scene) != nullptr ) {
            RadianceHierarchyOpenGLRenderer::renderScene(scene, renderOptions, debugState);
        } else {
            java::System::err.println("OpenGL supports only rendering of radiance methods with an element hierarchy view");
            java::System::exit(1);
        }
    } else {
        for ( int i = 0; scene->patchList != nullptr && i < scene->patchList->size(); i++ ) {
            Opengl::openGlRenderPatchCallBack(scene->patchList->get(i), scene->camera, renderOptions, scene->getFaceColors());
        }
    }
    glPopMatrix();
}

void
Opengl::openGlRenderRadiance(
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const RendererConfiguration *renderOptions,
    const GlutDebugState *debugState,
    double epsilon)
{
    if ( renderOptions->isSmoothShading() ) {
        glShadeModel(GL_SMOOTH);
    } else {
        glShadeModel(GL_FLAT);
    }

    Opengl::openGlRenderSetCamera(scene->camera, scene->geometryList, epsilon);

    if ( renderOptions->isBackfaceCulling() ) {
        glEnable(GL_CULL_FACE);
    } else {
        glDisable(GL_CULL_FACE);
    }

    Opengl::openGlReallyRender(scene, radianceMethod, renderOptions, debugState, epsilon);

    if ( renderOptions->isDrawBoundingBoxes() ) {
        RenderOpenGL::renderBoundingBoxHierarchy(scene->camera, scene->geometryList, renderOptions);
    }

    if ( renderOptions->isDrawClusters() ) {
        RenderOpenGL::renderClusterHierarchy(scene->camera, scene->clusteredGeometryList, renderOptions);
    }
}
#endif

/**
Renders the whole scene
*/
void
Opengl::openGlRenderScene(
    const Scene *scene,
    const RadianceMethod *radianceMethod,
    const ToneMappingContext *toneMapOptions,
    const RendererConfiguration *renderOptions,
    double epsilon,
    const GlutDebugState *debugState)
{
#ifdef OPEN_GL_ENABLED
    if ( scene == nullptr ) {
        Logger::reportMessage("Opengl", Logger::FATAL_ERROR, "Opengl::openGlRenderScene", "Scene not provided");
    }
    Opengl::activeToneMapOptions = toneMapOptions;
    if ( toneMapOptions == nullptr && !openGlMissingToneMapWarningShown ) {
        Logger::reportMessage("Opengl", Logger::WARNING, "Opengl::openGlRenderScene", "Tone mapping context not provided, using uncorrected color");
        openGlMissingToneMapWarningShown = true;
    }

    Opengl::openGlRenderSetLineWidth(renderOptions->getLineWidth());

    if ( !renderOptions->isRenderRayTracedImage() ) {
        Opengl::openGlRenderRadiance(scene, radianceMethod, renderOptions, debugState, epsilon);
    }

    glFinish();

    Opengl::activeToneMapOptions = nullptr;
#endif
}
