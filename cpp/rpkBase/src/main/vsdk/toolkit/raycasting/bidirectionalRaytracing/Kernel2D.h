/**
Many routines borrowed from Density Estimation master thesis by Olivier Ceulemans.
*/

#ifndef __KERNEL_2_D__
#define __KERNEL_2_D__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/scene/builder/ScreenBuffer.h"

class Kernel2D final {
  private:
    double kernelSize; // Kernel size.
    double squaredKernelSize; // h2=h*h.
    double inverseSquaredKernelSize; // h2inv=1/h2.
    double weight; // The weight of the kernel

  public:
    Kernel2D();

    void Init(double h, double w);
    void SetH(double newH);
    double Evaluate(const Vector2Dd &point, const Vector2Dd &center) const;
    void cover(const Vector2Dd &point, double scale, const ColorRgb &col, ScreenBuffer *screen) const;

    void
    varCover(
        const Vector2Dd &center,
        const ColorRgb &color,
        const ScreenBuffer *ref,
        ScreenBuffer *dest,
        int totalSamples,
        int scaleSamples,
        double epsilon,
        double baseSize = 4.0);
};

#endif
