#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/render/Softids.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterateState.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterate.h"

inline unsigned char
ScreenIterate::wakeUpRender() {
    return ((unsigned char)(1u << 1));
}

ScreenIterateState ScreenIterate::state;

/**
For counting how much CPU time was used for the computations
*/
void
ScreenIterate::updateCpuSecs() {
    const long long now = System::nanoTime();
    state.cpuSeconds += ((double)(now - state.lastTime)) / 1000000000.0;
    state.lastTime = now;
}

// ScreenIterateInit : initialise statistics and timers
void
ScreenIterate::init() {
#ifndef NO_EVENT_TIMER
    state.wakeUp = 0;
#endif

    // initialize the timer
    state.lastTime = System::nanoTime();
    state.cpuSeconds = 0.0;
    state.pixelCount = 0;
}

void
ScreenIterate::finish() {
    updateCpuSecs();
}

void
ScreenIterate::sequential(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    const ScreenPixelCallback &callback,
    const ToneMappingContext &toneMapOptions)
{
    int width;
    int height;
    ColorRgb col;
    ColorRgb *rgb;

    init();

    width = ((int)(camera->getViewportXSize()));
    height = ((int)(camera->getViewportYSize()));
    rgb = new ColorRgb[width];

    // Shoot rays through all the pixels
    for ( int i = 0; i < height; i++ ) {
        for ( int j = 0; j < width; j++ ) {
            col = callback.call(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, j, i);
            rgb[j] = ToneMap::radianceToRgb(col, toneMapOptions);
            state.pixelCount++;
        }

        SoftIds::softRenderPixels(width, 1, rgb, toneMapOptions);
    }

    delete[] rgb;

    finish();
}

/**
Some utility routines for progressive tracing
*/
inline void
ScreenIterate::fillRect(
    const CameraRaySampler *camera,
    int x0,
    int y0,
    int x1,
    int y1,
    ColorRgb col,
    ColorRgb *rgb)
{
    for ( int x = x0; x < x1; x++ ) {
        for ( int y = y0; y < y1; y++ ) {
            rgb[y * ((int)(camera->getViewportXSize())) + x] = col;
        }
    }
}

void
ScreenIterate::progressive(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    const ScreenPixelCallback &callback,
    const ToneMappingContext &toneMapOptions)
{
    int width;
    int height;
    ColorRgb col;
    ColorRgb pixelRGB = ColorRgb();
    ColorRgb *rgb;
    int x0;
    int y0;
    int x1;
    int y1;
    int stepSize;
    int xSteps;
    int ySteps;
    int xStepDone;
    int yStepDone;
    int skip;
    int yMin;
    int yMax;

    init();

    width = ((int)(camera->getViewportXSize()));
    height = ((int)(camera->getViewportYSize()));
    rgb = new ColorRgb[width * height]; // We need a full screen!

    ColorRgb white(1.0, 1.0, 1.0);

    for ( int i = 0; i < width * height; i++ ) {
        rgb[i] = white;
    }

    stepSize = 64;
    skip = false;  // First iteration all squares need to be filled
    yMin = height + 1;
    yMax = -1;

    while ( stepSize > 0 ) {
        y0 = 0;
        ySteps = 0;
        yStepDone = false;

        while ( !yStepDone ) {
            y1 = y0 + stepSize;
            if ( y1 >= height ) {
                y1 = height;
                yStepDone = true;
            }

            yMin = Math::min(y0, yMin);
            yMax = Math::max(y1, yMax);

            x0 = 0;
            xSteps = 0;
            xStepDone = false;

            while ( !xStepDone ) {
                x1 = x0 + stepSize;

                if ( x1 >= width ) {
                    x1 = width;
                    xStepDone = true;
                }

                if ( !skip || (ySteps & 1) || (xSteps & 1) ) {
                    col = callback.call(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, x0, height - y0 - 1);
                    pixelRGB = ToneMap::radianceToRgb(col, toneMapOptions);
                    fillRect(camera, x0, y0, x1, y1, pixelRGB, rgb);

                    state.pixelCount++;

                    if ( state.wakeUp & wakeUpRender() ) {
                        state.wakeUp &= ((unsigned char)(~wakeUpRender()));
                        if ( (yMax > 0) && (yMax > yMin) ) {
                            SoftIds::softRenderPixels(width, yMax - yMin, rgb + yMin * width, toneMapOptions);
                        }
                        yMin = Math::max(0, yMax - stepSize);
                    }
                }

                x0 = x1;
                xSteps++;
            }

            if ( yMax >= height ) {
                if ( yMax > yMin ) {
                    SoftIds::softRenderPixels(width, yMax - yMin, rgb + yMin * width, toneMapOptions);
                }
                yMax = -1;
            }

            y0 = y1;
            ySteps++;
        }

        skip = true;
        stepSize /= 2;

    }

    delete[] rgb;

    finish();
}
