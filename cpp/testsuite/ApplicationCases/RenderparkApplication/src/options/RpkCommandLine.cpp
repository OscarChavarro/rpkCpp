#include "java/util/ArrayList.txx"
#include "options/RpkCommandLine.h"

const char *const RpkCommandLine::DESCRIPTION =
    "Computes the global illumination of an MGF scene with a radiance (world space) method, optionally followed "
    "by a pixel-based raytracing method, and writes the images and models that the batch options ask for.";

const char *const RpkCommandLine::WINDOW_TITLE = "RPK";

RpkCommandLine::RpkCommandLine():
    parser("rpk", "[options] SCENE.mgf"),
    generalOptions(),
    cameraOptions(),
    renderOptions(),
    toneMapOptions(),
    batchOptions(),
    galerkinOptions(generalOptions.getRadianceMethodOption(), GeneralOptions::GALERKIN),
    discontinuityMeshingOptions(generalOptions.getRadianceMethodOption(), GeneralOptions::DISCONTINUITY_MESHING,
        DiscontinuityMeshingConfiguration()),
#ifdef RAYTRACING_ENABLED
    stochasticJacobiOptions(generalOptions.getRadianceMethodOption(), GeneralOptions::STOCHASTIC_JACOBI),
    randomWalkOptions(generalOptions.getRadianceMethodOption(), GeneralOptions::RANDOM_WALK),
    photonMapOptions(generalOptions.getRadianceMethodOption(), GeneralOptions::PHOTON_MAP),
    rayMattingOptions(generalOptions.getRaytracingMethodOption(), GeneralOptions::RAY_MATTING),
    stochasticRaytracingOptions(generalOptions.getRaytracingMethodOption(), GeneralOptions::STOCHASTIC_RAYTRACING),
    bidirectionalPathTracingOptions(generalOptions.getRaytracingMethodOption(), GeneralOptions::BIDIRECTIONAL_PATH_TRACING),
    gpuOptions(),
#endif
#ifdef OPEN_GL_ENABLED
    windowOptions(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, false),
#endif
    result()
{
    parser.setDescription(DESCRIPTION);
    parser.setOperandCount(1, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(generalOptions);
    parser.addGroup(cameraOptions);
    parser.addGroup(renderOptions);
    parser.addGroup(toneMapOptions);
    parser.addGroup(batchOptions);
    parser.addGroup(galerkinOptions);
    parser.addGroup(discontinuityMeshingOptions);
#ifdef RAYTRACING_ENABLED
    parser.addGroup(stochasticJacobiOptions);
    parser.addGroup(randomWalkOptions);
    parser.addGroup(photonMapOptions);
    parser.addGroup(rayMattingOptions);
    parser.addGroup(stochasticRaytracingOptions);
    parser.addGroup(bidirectionalPathTracingOptions);
    parser.addGroup(gpuOptions);
    GpuOptions::addRenamedOptions(parser);
#endif
#ifdef OPEN_GL_ENABLED
    parser.addGroup(windowOptions);
#endif
}

/**
The checks that need more than one option
*/
void
RpkCommandLine::checkValues(double epsilon) {
    CommandLineDiagnostics &diagnostics = result.getDiagnostics();
    const java::String cameraProblem = cameraOptions.checkView(epsilon);
    if ( !cameraProblem.isEmpty() ) {
        diagnostics.addError(cameraProblem);
    }
#ifdef RAYTRACING_ENABLED
    const java::String expressionProblem = bidirectionalPathTracingOptions.checkExpressions();
    if ( !expressionProblem.isEmpty() ) {
        diagnostics.addError(expressionProblem);
    }
    const java::String stagesProblem = gpuOptions.checkStages(
        generalOptions.getRaytracingMethod() != GeneralOptions::NO_RAYTRACING,
        generalOptions.getRadianceMethod() == GeneralOptions::GALERKIN, galerkinOptions.checkGpu());
    if ( !stagesProblem.isEmpty() ) {
        diagnostics.addError(stagesProblem);
    }
#endif
    if ( diagnostics.hasErrors() ) {
        result.setStatus(CommandLineParseResult::ERROR_FOUND);
    }
}

bool
RpkCommandLine::parse(int argc, char **argv, double epsilon, int *exitCode) {
    result = parser.parse(argc, argv);
    if ( result.getStatus() != CommandLineParseResult::HELP_REQUESTED ) {
        checkValues(epsilon);
    }
    return CommandLineParser::reportOutcome(parser, result, exitCode);
}

const java::String &
RpkCommandLine::getSceneFile() const {
    return result.getOperand(0);
}

const GeneralOptions &
RpkCommandLine::getGeneralOptions() const {
    return generalOptions;
}

const CameraOptions &
RpkCommandLine::getCameraOptions() const {
    return cameraOptions;
}

const RenderOptions &
RpkCommandLine::getRenderOptions() const {
    return renderOptions;
}

const ToneMapOptions &
RpkCommandLine::getToneMapOptions() const {
    return toneMapOptions;
}

const BatchOutputOptions &
RpkCommandLine::getBatchOptions() const {
    return batchOptions;
}

const GalerkinOptions &
RpkCommandLine::getGalerkinOptions() const {
    return galerkinOptions;
}

const DiscontinuityMeshingOptions &
RpkCommandLine::getDiscontinuityMeshingOptions() const {
    return discontinuityMeshingOptions;
}

#ifdef RAYTRACING_ENABLED
const StochasticJacobiOptions &
RpkCommandLine::getStochasticJacobiOptions() const {
    return stochasticJacobiOptions;
}

const RandomWalkOptions &
RpkCommandLine::getRandomWalkOptions() const {
    return randomWalkOptions;
}

const PhotonMapOptions &
RpkCommandLine::getPhotonMapOptions() const {
    return photonMapOptions;
}

const RayMattingOptions &
RpkCommandLine::getRayMattingOptions() const {
    return rayMattingOptions;
}

const StochasticRaytracingOptions &
RpkCommandLine::getStochasticRaytracingOptions() const {
    return stochasticRaytracingOptions;
}

const BidirectionalPathTracingOptions &
RpkCommandLine::getBidirectionalPathTracingOptions() const {
    return bidirectionalPathTracingOptions;
}

const GpuOptions &
RpkCommandLine::getGpuOptions() const {
    return gpuOptions;
}
#endif

#ifdef OPEN_GL_ENABLED
const WindowSystemOptions &
RpkCommandLine::getWindowOptions() const {
    return windowOptions;
}
#endif
