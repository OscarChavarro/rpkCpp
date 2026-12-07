#include "java/lang/Math.h"
#include "java/lang/System.h"
#include "vsdk/toolkit/common/color/toneMapping/ToneMap.h"
#include "vsdk/toolkit/render/Softids.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterateState.h"
#include "vsdk/toolkit/raycasting/raytracing/ScreenIterate.h"

unsigned char
ScreenIterate::wakeUpRender() {
    return static_cast<unsigned char>(1u << 1);
}

ScreenIterateState ScreenIterate::state;

/**
For counting how much CPU time was used for the computations
*/
void
ScreenIterate::updateCpuSecs() {
    const long long now = java::System::nanoTime();
    state.cpuSeconds += static_cast<double>(now - state.lastTime) / 1000000000.0;
    state.lastTime = now;
}

// ScreenIterateInit : initialise statistics and timers
void
ScreenIterate::init() {
#ifndef NO_EVENT_TIMER
    state.wakeUp = 0;
#endif

    // initialize the timer
    state.lastTime = java::System::nanoTime();
    state.cpuSeconds = 0.0;
    state.pixelCount = 0;
}

void
ScreenIterate::finish() {
    updateCpuSecs();
}

/**
Some utility routines for progressive tracing
*/
void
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
            rgb[y * static_cast<int>(camera->getViewportXSize()) + x] = col;
        }
    }
}
