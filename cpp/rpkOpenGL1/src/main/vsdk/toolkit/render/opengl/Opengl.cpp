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

    #include "vsdk/toolkit/render/RenderHookList.h"
    #include "vsdk/toolkit/render/opengl/visualDebugTools/GlutDebugState.h"
#endif

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/scene/RadianceMethod.h"
#include "vsdk/toolkit/tonemap/ToneMap.h"
#include "vsdk/toolkit/render/Canvas.h"
#include "vsdk/toolkit/render/opengl/GalerkinOpenGLRenderer.h"
#include "vsdk/toolkit/render/OctreeChild.h"
#include "vsdk/toolkit/render/opengl/OpenGlRenderTraversalCallback.h"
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

#ifdef OPEN_GL_ENABLED
void
Opengl::openGlInvokeRenderPatch(
    const OpenGlRenderTraversalCallback &renderPatch,
    const Patch *patch,
    const Camera *camera,
    const RendererConfiguration *renderOptions)
{
    if ( renderPatch.callbackWithData != nullptr ) {
        renderPatch.callbackWithData(patch, camera, renderOptions, renderPatch.callbackData);
    } else if ( renderPatch.callbackWithoutData != nullptr ) {
        renderPatch.callbackWithoutData(patch, camera, renderOptions);
    }
}

void
Opengl::openGlReallyRenderOctreeLeaf(
    const Camera *camera,
    const RpkGeometry *geometry,
    const OpenGlRenderTraversalCallback &renderPatch,
    const RendererConfiguration *renderOptions)
{
    const java::ArrayList<Patch *> *patchList = RpkGeometry::patchListReference(geometry);
    for ( int i = 0; patchList != nullptr && i < patchList->size(); i++ ) {
        Opengl::openGlInvokeRenderPatch(renderPatch, patchList->get(i), camera, renderOptions);
    }
}

void
Opengl::openGlRenderOctreeLeaf(
    const Camera *camera,
    const RpkGeometry *geometry,
    const OpenGlRenderTraversalCallback &renderPatchCallback,
    const RendererConfiguration *renderOptions)
{
    Opengl::openGlReallyRenderOctreeLeaf(camera, geometry, renderPatchCallback, renderOptions);
}

bool
Opengl::openGlViewCullBounds(const Camera *camera, const AxisAlignedBoundingBox *bounds) {
    for ( int i = 0; i < Camera::NUMBER_OF_VIEW_PLANES; i++ ) {
        if ( bounds->isBehindPlane(camera->viewPlanes[i].normal, camera->viewPlanes[i].d) ) {
            return true;
        }
    }
    return false;
}

/**
Squared distance to midpoint (avoid taking square root)
*/
double
Opengl::openGlBoundsDistance2(Vector3Dd p, const AxisAlignedBoundingBox *boundingBox) {
    Vector3Dd mid = boundingBox->centroid();
    Vector3Dd d;
    d = mid.subtract(p);

    return d.lengthSquared();
}

/**
Geometry is a surface or a compound with 1 surface and up to 8 compound children geometries,
clusteredWorldGeom is such a geometry e.g.
*/
void
Opengl::openGlRenderOctreeNonLeaf(
    Camera *camera,
    const RpkGeometry *geometry,
    const OpenGlRenderTraversalCallback &renderPatchCallback,
    const RendererConfiguration *renderOptions)
{
    OctreeChild octree_children[8];
    java::ArrayList<RpkGeometry *> *children = RpkGeometry::primitiveListCopy(geometry);

    int i = 0;
    for ( int j = 0; children != nullptr && j < children->size(); j++ ) {
        RpkGeometry *child = children->get(j);
        if ( child->isCompound() ) {
            if ( i >= 8 ) {
                Logger::reportMessage("Opengl", Logger::ERROR, "openGlRenderOctreeNonLeaf", "Invalid octree geometry node (more than 8 compound children)");
                delete children;
                return;
            }
            octree_children[i++].geometry = child;
        } else {
            // Render the patches associated with the octree node right away
            Opengl::openGlRenderOctreeLeaf(camera, child, renderPatchCallback, renderOptions);
        }
    }
    int n = i; // Number of compound children

    // cull the non-leaf octree children geoms
    for ( i = 0; i < n; i++ ) {
        if ( Opengl::openGlViewCullBounds(camera, &octree_children[i].geometry->boundingBox) ) {
            octree_children[i].geometry = nullptr; // culled
            octree_children[i].distance = java::Double::MAX_VALUE;
        } else {
            // Not culled, compute distance from eye to midpoint of child
            octree_children[i].distance = Opengl::openGlBoundsDistance2(
                camera->eyePosition, &octree_children[i].geometry->boundingBox);
        }
    }

    // Render children geometries, front to back order
    int remaining = n;
    while ( remaining > 0 ) {
        // Find the closest remaining child
        int closest = 0;
        for ( i = 1; i < n; i++ ) {
            if ( octree_children[i].distance < octree_children[closest].distance ) {
                closest = i;
            }
        }

        if ( !octree_children[closest].geometry ) {
            break;
        }

        // render it
        Opengl::openGlRenderOctreeNonLeaf(camera, octree_children[closest].geometry, renderPatchCallback, renderOptions);

        // remove it from the list
        octree_children[closest].geometry = nullptr;
        octree_children[closest].distance = java::Double::MAX_VALUE;
        remaining--;
    }
    delete children;
}
#endif

/**
Traverses the patches in the scene in such a way to obtain
hierarchical view frustum culling + sorted (large patches first +
near to far) rendering. For every patch that is not culled,
renderPatchCallback is called
*/
void
Opengl::openGlRenderWorldOctree(
    const Scene *scene,
    OpenGlRenderPatchCallback renderPatchCallback,
    const RendererConfiguration *renderOptions)
{
    if ( scene->clusteredRootGeometry == nullptr ) {
        return;
    }
#ifdef OPEN_GL_ENABLED
    const OpenGlRenderTraversalCallback callbackContext(
        renderPatchCallback,
        renderPatchCallback == nullptr ? Opengl::openGlRenderPatchCallBack : nullptr,
        renderPatchCallback == nullptr ? scene->getFaceColors() : nullptr);
    if ( scene->clusteredRootGeometry->isCompound() ) {
        Opengl::openGlRenderOctreeNonLeaf(scene->camera, scene->clusteredRootGeometry, callbackContext, renderOptions);
    } else {
        Opengl::openGlRenderOctreeLeaf(scene->camera, scene->clusteredRootGeometry, callbackContext, renderOptions);
    }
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
        if ( radianceMethod->className == GALERKIN ) {
            GalerkinOpenGLRenderer::renderScene(scene, renderOptions, debugState);
        } else {
            java::System::err.println("OpenGL supports only rendering of Galerkin patches");
            java::System::exit(1);
        }
    } else if ( renderOptions->isFrustumCulling() ) {
        Opengl::openGlRenderWorldOctree(scene, nullptr, renderOptions);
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

    Canvas::canvasPushMode();

    if ( !renderOptions->isRenderRayTracedImage() ) {
        Opengl::openGlRenderRadiance(scene, radianceMethod, renderOptions, debugState, epsilon);
    }

    // Call installed render hooks, that want to render something in the scene
    RenderHookList::renderHooks();

    glFinish();

    Canvas::canvasPullMode();
    Opengl::activeToneMapOptions = nullptr;
#endif
}
