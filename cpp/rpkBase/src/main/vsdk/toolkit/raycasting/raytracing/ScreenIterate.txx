#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/render/Softids.h"
#include "vsdk/toolkit/environment/camera/CameraRaySampler.h"

template<typename T>
void
ScreenIterate::sequential(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    ScreenIterateCallback<T> callback,
    T *data,
    const ToneMappingContext &toneMapOptions)
{
    int width;
    int height;
    ColorRgb col(0.0, 0.0, 0.0);
    ColorRgb *rgb;

    init();

    width = static_cast<int>(camera->getViewportXSize());
    height = static_cast<int>(camera->getViewportYSize());
    rgb = new ColorRgb[width];

    // Shoot rays through all the pixels
    for ( int i = 0; i < height; i++ ) {
        for ( int j = 0; j < width; j++ ) {
            col = callback(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, j, i, data);
            rgb[j] = ToneMap::radianceToRgb(col, toneMapOptions);
            state.pixelCount++;
        }

        SoftIds::softRenderPixels(width, 1, rgb, toneMapOptions);
    }

    delete[] rgb;

    finish();
}

template<typename T>
void
ScreenIterate::progressive(
    const CameraRaySampler *camera,
    const SceneQuery *sceneQuery,
    SceneQueryWorkspace *sceneSceneQueryWorkspace,
    RpkBackground *sceneBackground,
    ScreenIterateCallback<T> callback,
    T *data,
    const ToneMappingContext &toneMapOptions)
{
    int width;
    int height;
    ColorRgb col(0.0, 0.0, 0.0);
    ColorRgb pixelRGB{};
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

    width = static_cast<int>(camera->getViewportXSize());
    height = static_cast<int>(camera->getViewportYSize());
    rgb = new ColorRgb[width * height]; // We need a full screen!

    ColorRgb white = {1.0, 1.0, 1.0};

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

            yMin = java::Math::min(y0, yMin);
            yMax = java::Math::max(y1, yMax);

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
                    col = callback(camera, sceneQuery, sceneSceneQueryWorkspace, sceneBackground, x0, height - y0 - 1, data);
                    pixelRGB = ToneMap::radianceToRgb(col, toneMapOptions);
                    fillRect(camera, x0, y0, x1, y1, pixelRGB, rgb);

                    state.pixelCount++;

                    if ( state.wakeUp & wakeUpRender() ) {
                        state.wakeUp &= static_cast<unsigned char>(~wakeUpRender());
                        if ( (yMax > 0) && (yMax > yMin) ) {
                            SoftIds::softRenderPixels(width, yMax - yMin, rgb + yMin * width, toneMapOptions);
                        }
                        yMin = java::Math::max(0, yMax - stepSize);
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
