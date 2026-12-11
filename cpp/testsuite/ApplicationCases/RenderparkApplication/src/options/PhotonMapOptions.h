#ifndef __PHOTON_MAP_OPTIONS__
#define __PHOTON_MAP_OPTIONS__

#ifdef RAYTRACING_ENABLED

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/LongOption.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMapState.h"

/**
The options of --radiance-method photon-map
*/
class PhotonMapOptions : public CommandLineOptionGroup {
  private:
    FlagOption global;
    LongOption globalPaths;
    FlagOption globalPreirradiance;
    FlagOption caustic;
    LongOption causticPaths;
    FlagOption renderHits;
    IntegerOption globalReconstructionPhotons;
    IntegerOption causticReconstructionPhotons;
    IntegerOption importanceReconstructionPhotons;
    FlagOption kdTreeBalancing;

  public:
    PhotonMapOptions(const ChoiceOption &radianceMethod, int photonMapValue);

    /**
    Writes the options given into the state of the method
    */
    void applyTo(PhotonMapState &state) const;
};

#endif

#endif
