#ifndef __RPK_COMMAND_LINE__
#define __RPK_COMMAND_LINE__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParseResult.h"
#include "app/options/BatchOutputOptions.h"
#include "app/options/CameraOptions.h"
#include "app/options/DiscontinuityMeshingOptions.h"
#include "app/options/GalerkinOptions.h"
#include "app/options/GeneralOptions.h"
#include "app/options/RenderOptions.h"
#include "app/options/ToneMapOptions.h"

#ifdef RAYTRACING_ENABLED
    #include "app/options/BidirectionalPathTracingOptions.h"
    #include "app/options/PhotonMapOptions.h"
    #include "app/options/RandomWalkOptions.h"
    #include "app/options/RayMattingOptions.h"
    #include "app/options/StochasticJacobiOptions.h"
    #include "app/options/StochasticRaytracingOptions.h"
#endif


/**
RenderPark's command line: the option groups, the parser and the result
of the parse (doc/man.txt)
*/
class RpkCommandLine {
  private:
    static const char *const DESCRIPTION;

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
    BidirectionalPathTracingOptions bidirPathTracingOptions;
#endif
    CommandLineParseResult result;

    void checkValues(double epsilon);

  public:
    RpkCommandLine();

    // Not copyable: the parser points to the groups
    RpkCommandLine(const RpkCommandLine &);
    RpkCommandLine &operator=(const RpkCommandLine &);

    /**
    Parses the command line and prints what it asks for: the help, the
    configuration, or the errors (doc/commandLineOptions.md)
    @return true when the program must exit now with `*exitCode`
    */
    bool parse(int argc, char **argv, double epsilon, int *exitCode);

    /**
    The scene file, the only operand
    */
    const String &getSceneFile() const;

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
    // cpp names it getBidirectionalPathTracingOptions (34 characters): Turbo C++
    // keeps 31, so the getter and its attribute take the shorter name
    const BidirectionalPathTracingOptions &getBidirPathTracingOptions() const;
#endif
};

#endif
