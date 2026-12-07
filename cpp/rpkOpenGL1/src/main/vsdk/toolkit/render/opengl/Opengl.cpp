#include "java/lang/Double.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/elements/Numeric.h"
#include "vsdk/toolkit/options/RpkConfiguration.h"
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
Opengl::openGlRenderClearWindow() {
    // The window background is black
    glClearColor(0.0, 0.0, 0.0, 0.0);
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
Opengl::openGlRenderSetColor(const ColorRgb *rgb, const RpkConfiguration *renderOptions) {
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
    const RpkConfiguration *renderOptions)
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
Opengl::viewportAxesInWorld(const Scene *scene, Vector3Dd *axisU, Vector3Dd *axisV, double /*epsilon*/) {
    if ( axisU == nullptr || axisV == nullptr ) {
        return;
    }

    *axisU = Vector3Dd(1.0, 0.0, 0.0);
    *axisV = Vector3Dd(0.0, 1.0, 0.0);

    if ( scene == nullptr || scene->camera == nullptr ) {
        return;
    }

    // Right and down in the window
    *axisU = scene->camera->getLeft().multiply(-1.0);
    *axisV = scene->camera->getUp().multiply(-1.0);
}

void
Opengl::openGlRenderPatchFlat(const Patch *patch, const ColorRgb &color, const RpkConfiguration *renderOptions) {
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
Opengl::openGlRenderPatchSmooth(const Patch *patch, const RpkConfiguration *renderOptions) {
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
Opengl::openGlRenderPatchCallBack(const Patch *patch, const Camera *camera, const RpkConfiguration *renderOptions, const FaceColorTable *faceColors) {
#ifdef OPEN_GL_ENABLED
    if ( renderOptions->getRendererConfiguration()->getShadingType() != RendererConfiguration::SHADING_TYPE_NOLIGHT ) {
        if ( renderOptions->isSmoothShading() ) {
            Opengl::openGlRenderPatchSmooth(patch, renderOptions);
        } else {
            Opengl::openGlRenderPatchFlat(patch, faceColors->get(patch->getFaceIndex()), renderOptions);
        }
    }

    if ( renderOptions->getRendererConfiguration()->isWiresSet() &&
         (patch->getNormal().dotProduct(camera->getPosition()) + patch->getPlaneConstant() > VSDK::EPSILON) ) {
        const ColorRgb &outlineColor = renderOptions->getRendererConfiguration()->getWireColor();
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
    Opengl::openGlRenderClearWindow();

    // Use the full viewport
    glViewport(0, 0, static_cast<int>(camera->getViewportXSize()), static_cast<int>(camera->getViewportYSize()));

    // Determine distance to front- and back-clipping plane
    Scene::fitCameraClippingPlanes(camera, sceneGeometries, epsilon);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(camera->getFov(),
                   camera->getViewportXSize() / camera->getViewportYSize(),
                   camera->getNearPlaneDistance() / 10,
                   camera->getFarPlaneDistance() * 10);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    const Vector3Dd eye = camera->getPosition();
    const Vector3Dd look = eye.add(camera->getFront());
    const Vector3Dd up = camera->getUp();
    gluLookAt(eye.x(), eye.y(), eye.z(), look.x(), look.y(), look.z(), up.x(), up.y(), up.z());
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
    const RpkConfiguration *renderOptions,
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
    const RpkConfiguration *renderOptions,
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

    if ( renderOptions->getRendererConfiguration()->isBoundingVolumeSet() ) {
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
    const RpkConfiguration *renderOptions,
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
