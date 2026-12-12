#include "java/util/ArrayList.txx"
#include "options/RpkCommandLine.h"

const char *const RpkCommandLine::DESCRIPTION =
    "Computes the global illumination of an MGF scene with a radiance (world space) method, optionally followed "
    "by a pixel-based raytracing method, and writes the images and models that the batch options ask for.";

const char *const RpkCommandLine::WINDOW_TITLE = "RPK";

RpkCommandLine::RpkCommandLine():
    parser("rpk", "[options] SCENE.mgf"),
    general(),
    camera(),
    render(),
    toneMap(),
    batch(),
    galerkin(general.getRadianceMethodOption(), GeneralOptions::GALERKIN),
    discontinuityMeshing(general.getRadianceMethodOption(), GeneralOptions::DISCONTINUITY_MESHING,
        DiscontinuityMeshingConfiguration()),
#ifdef RAYTRACING_ENABLED
    stochasticJacobi(general.getRadianceMethodOption(), GeneralOptions::STOCHASTIC_JACOBI),
    randomWalk(general.getRadianceMethodOption(), GeneralOptions::RANDOM_WALK),
    photonMap(general.getRadianceMethodOption(), GeneralOptions::PHOTON_MAP),
    rayMatting(general.getRaytracingMethodOption(), GeneralOptions::RAY_MATTING),
    stochasticRaytracing(general.getRaytracingMethodOption(), GeneralOptions::STOCHASTIC_RAYTRACING),
    bidirectionalPathTracing(general.getRaytracingMethodOption(), GeneralOptions::BIDIRECTIONAL_PATH_TRACING),
#endif
#ifdef OPEN_GL_ENABLED
    window(WINDOW_WIDTH, WINDOW_HEIGHT, WINDOW_TITLE, false),
#endif
    result()
{
    parser.setDescription(DESCRIPTION);
    parser.setOperandCount(1, 1);
    parser.enablePrintConfiguration();
    parser.addGroup(general);
    parser.addGroup(camera);
    parser.addGroup(render);
    parser.addGroup(toneMap);
    parser.addGroup(batch);
    parser.addGroup(galerkin);
    parser.addGroup(discontinuityMeshing);
#ifdef RAYTRACING_ENABLED
    parser.addGroup(stochasticJacobi);
    parser.addGroup(randomWalk);
    parser.addGroup(photonMap);
    parser.addGroup(rayMatting);
    parser.addGroup(stochasticRaytracing);
    parser.addGroup(bidirectionalPathTracing);
#endif
#ifdef OPEN_GL_ENABLED
    parser.addGroup(window);
#endif
}

/**
The checks that need more than one option
*/
void
RpkCommandLine::checkValues(double epsilon) {
    CommandLineDiagnostics &diagnostics = result.getDiagnostics();
    const java::String cameraProblem = camera.checkView(epsilon);
    if ( !cameraProblem.isEmpty() ) {
        diagnostics.addError(cameraProblem);
    }
#ifdef RAYTRACING_ENABLED
    const java::String expressionProblem = bidirectionalPathTracing.checkExpressions();
    if ( !expressionProblem.isEmpty() ) {
        diagnostics.addError(expressionProblem);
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
    return general;
}

const CameraOptions &
RpkCommandLine::getCameraOptions() const {
    return camera;
}

const RenderOptions &
RpkCommandLine::getRenderOptions() const {
    return render;
}

const ToneMapOptions &
RpkCommandLine::getToneMapOptions() const {
    return toneMap;
}

const BatchOutputOptions &
RpkCommandLine::getBatchOptions() const {
    return batch;
}

const GalerkinOptions &
RpkCommandLine::getGalerkinOptions() const {
    return galerkin;
}

const DiscontinuityMeshingOptions &
RpkCommandLine::getDiscontinuityMeshingOptions() const {
    return discontinuityMeshing;
}

#ifdef RAYTRACING_ENABLED
const StochasticJacobiOptions &
RpkCommandLine::getStochasticJacobiOptions() const {
    return stochasticJacobi;
}

const RandomWalkOptions &
RpkCommandLine::getRandomWalkOptions() const {
    return randomWalk;
}

const PhotonMapOptions &
RpkCommandLine::getPhotonMapOptions() const {
    return photonMap;
}

const RayMattingOptions &
RpkCommandLine::getRayMattingOptions() const {
    return rayMatting;
}

const StochasticRaytracingOptions &
RpkCommandLine::getStochasticRaytracingOptions() const {
    return stochasticRaytracing;
}

const BidirectionalPathTracingOptions &
RpkCommandLine::getBidirectionalPathTracingOptions() const {
    return bidirectionalPathTracing;
}
#endif

#ifdef OPEN_GL_ENABLED
const WindowSystemOptions &
RpkCommandLine::getWindowOptions() const {
    return window;
}
#endif
