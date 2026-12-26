#ifndef __RPK_COMMAND_LINE__
#define __RPK_COMMAND_LINE__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"
#include "options/BatchOutputOptions.h"
#include "options/CameraOptions.h"
#include "options/DiscontinuityMeshingOptions.h"
#include "options/GalerkinOptions.h"
#include "options/GeneralOptions.h"
#include "options/RenderOptions.h"
#include "options/ToneMapOptions.h"

#ifdef RAYTRACING_ENABLED
    #include "options/BidirectionalPathTracingOptions.h"
    #include "options/PhotonMapOptions.h"
    #include "options/RandomWalkOptions.h"
    #include "options/RayMattingOptions.h"
    #include "options/StochasticJacobiOptions.h"
    #include "options/StochasticRaytracingOptions.h"
    #include "options/VulkanOptions.h"
#endif

#ifdef OPEN_GL_ENABLED
    #include "vsdk/toolkit/gui/WindowSystemOptions.h"
#endif

/**
RenderPark's command line: the option groups, the parser and the result
of the parse (doc/man.txt)
*/
class RpkCommandLine {
  private:
    static const char *const DESCRIPTION;
    static const char *const WINDOW_TITLE;
    static const int WINDOW_WIDTH = 1920;
    static const int WINDOW_HEIGHT = 1200;

    CommandLineParser parser;
    GeneralOptions generalOptions;
    CameraOptions cameraOptions;
    RenderOptions renderOptions;
    ToneMapOptions toneMapOptions;
    BatchOutputOptions batchOptions;
    GalerkinOptions galerkinOptions;
    DiscontinuityMeshingOptions discontinuityMeshingOptions;
#ifdef RAYTRACING_ENABLED
    StochasticJacobiOptions stochasticJacobiOptions;
    RandomWalkOptions randomWalkOptions;
    PhotonMapOptions photonMapOptions;
    RayMattingOptions rayMattingOptions;
    StochasticRaytracingOptions stochasticRaytracingOptions;
    BidirectionalPathTracingOptions bidirectionalPathTracingOptions;
    VulkanOptions vulkanOptions;
#endif
#ifdef OPEN_GL_ENABLED
    WindowSystemOptions windowOptions;
#endif
    CommandLineParseResult result;

    void checkValues(double epsilon);

  public:
    RpkCommandLine();

    // Not copyable: the parser points to the groups
    RpkCommandLine(const RpkCommandLine &) = delete;
    RpkCommandLine &operator=(const RpkCommandLine &) = delete;

    /**
    Parses the command line and prints what it asks for: the help, the
    configuration, or the errors (doc/commandLineOptions.md)
    @return true when the program must exit now with `*exitCode`
    */
    bool parse(int argc, char **argv, double epsilon, int *exitCode);

    /**
    The scene file, the only operand
    */
    const java::String &getSceneFile() const;

    const GeneralOptions &getGeneralOptions() const;
    const CameraOptions &getCameraOptions() const;
    const RenderOptions &getRenderOptions() const;
    const ToneMapOptions &getToneMapOptions() const;
    const BatchOutputOptions &getBatchOptions() const;
    const GalerkinOptions &getGalerkinOptions() const;
    const DiscontinuityMeshingOptions &getDiscontinuityMeshingOptions() const;
#ifdef RAYTRACING_ENABLED
    const StochasticJacobiOptions &getStochasticJacobiOptions() const;
    const RandomWalkOptions &getRandomWalkOptions() const;
    const PhotonMapOptions &getPhotonMapOptions() const;
    const RayMattingOptions &getRayMattingOptions() const;
    const StochasticRaytracingOptions &getStochasticRaytracingOptions() const;
    const BidirectionalPathTracingOptions &getBidirectionalPathTracingOptions() const;
    const VulkanOptions &getVulkanOptions() const;
#endif
#ifdef OPEN_GL_ENABLED
    const WindowSystemOptions &getWindowOptions() const;
#endif
};

#endif
