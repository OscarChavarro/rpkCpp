#ifndef __BATCH_OUTPUT_OPTIONS__
#define __BATCH_OUTPUT_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

/**
Iterations of the radiance method and the files written in batch mode
*/
class BatchOutputOptions : public CommandLineOptionGroup {
  private:
    IntegerOption iterations;
    StringOption radianceImageOutput;
    StringOption radianceModelOutput;
    FileOption raytracingImageOutput;
    IntegerOption saveEvery;
    FlagOption saveLastOnly;
    FlagOption timings;

  public:
    BatchOutputOptions();

    int getIterations() const;

    /**
    The printf format of the radiance image file; empty: no image
    */
    const char *getRadianceImageOutput() const;

    /**
    The printf format of the radiance model file; empty: no model
    */
    const char *getRadianceModelOutput() const;

    /**
    The raytracing image file; empty: no image
    */
    const char *getRaytracingImageOutput() const;

    int getSaveEvery() const;
    bool isSaveLastOnly() const;
    bool isTimingsEnabled() const;
};

#endif
