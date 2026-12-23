#include <cmath>

#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinFaceTable.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinRadiometry.h"

GalerkinRadiometry::GalerkinRadiometry():
    totalArea(0.0),
    maxSelfEmittedRadiance(0.0, 0.0, 0.0),
    maxSelfEmittedPower(0.0, 0.0, 0.0),
    estimatedAverageRadiance(0.0, 0.0, 0.0)
{
}

GalerkinRadiometry::GalerkinRadiometry(
    const double inTotalArea,
    const ColorRgb &inMaxSelfEmittedRadiance,
    const ColorRgb &inMaxSelfEmittedPower,
    const ColorRgb &inEstimatedAverageRadiance):
    totalArea(inTotalArea),
    maxSelfEmittedRadiance(inMaxSelfEmittedRadiance),
    maxSelfEmittedPower(inMaxSelfEmittedPower),
    estimatedAverageRadiance(inEstimatedAverageRadiance)
{
}

GalerkinRadiometry
GalerkinRadiometry::fromFaces(const GalerkinFaceTable &faces) {
    double area = 0.0;
    double power[3] = {0.0, 0.0, 0.0};
    double reflectivity[3] = {0.0, 0.0, 0.0};
    ColorRgb maxRadiance(0.0, 0.0, 0.0);
    ColorRgb maxPower(0.0, 0.0, 0.0);
    for ( int k = 0; k < faces.getNumberOfOrderedFaces(); k++ ) {
        const int face = faces.getFaceInOrder(k);
        const double faceArea = faces.getFace(face).getArea();
        const ColorRgb ed = faces.isLightSource(face) ? faces.getEd(face) : ColorRgb(0.0, 0.0, 0.0);
        const ColorRgb &rd = faces.getRd(face);
        const ColorRgb facePower(faceArea * ed.getR(), faceArea * ed.getG(), faceArea * ed.getB());
        area += faceArea;
        power[0] += facePower.getR();
        power[1] += facePower.getG();
        power[2] += facePower.getB();
        reflectivity[0] += faceArea * rd.getR();
        reflectivity[1] += faceArea * rd.getG();
        reflectivity[2] += faceArea * rd.getB();
        maxRadiance = ed.multiply(1.0 / M_PI).maximum(maxRadiance);
        maxPower = facePower.maximum(maxPower);
    }
    if ( area <= 0.0 ) {
        return GalerkinRadiometry();
    }
    const ColorRgb averageAbsorption(
        1.0 - reflectivity[0] / area, 1.0 - reflectivity[1] / area, 1.0 - reflectivity[2] / area);
    const ColorRgb averageRadiance = ColorRgb(power[0], power[1], power[2])
        .scaleInverse(M_PI * area).divide(averageAbsorption);
    return GalerkinRadiometry(area, maxRadiance, maxPower, averageRadiance);
}

double
GalerkinRadiometry::getTotalArea() const {
    return totalArea;
}

const ColorRgb &
GalerkinRadiometry::getMaxSelfEmittedRadiance() const {
    return maxSelfEmittedRadiance;
}

const ColorRgb &
GalerkinRadiometry::getMaxSelfEmittedPower() const {
    return maxSelfEmittedPower;
}

const ColorRgb &
GalerkinRadiometry::getEstimatedAverageRadiance() const {
    return estimatedAverageRadiance;
}
