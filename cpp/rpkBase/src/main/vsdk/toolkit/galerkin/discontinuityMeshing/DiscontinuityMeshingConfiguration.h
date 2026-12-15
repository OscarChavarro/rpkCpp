#ifndef __DISCONTINUITY_MESHING_CONFIGURATION__
#define __DISCONTINUITY_MESHING_CONFIGURATION__

#include "java/lang/String.h"

/**
The option values of the discontinuity meshing radiance method
(doc/discontinuityMeshing.md). Immutable: a new configuration replaces the
old one between solves, never during a solve.
*/
class DiscontinuityMeshingConfiguration {
  public:
    /** Which discontinuities are located and drive the splitting */
    enum DiscontinuityMode {
        // Bisection only: triangle hierarchical radiosity
        NO_DISCONTINUITIES = 0,
        // Contact lines only
        CONTACT_DISCONTINUITIES = 1,
        // Contact lines and the EV and VE events of the sources up to the source levels
        EVENT_DISCONTINUITIES = 2
    };

    /** The triangulation of the local pass */
    enum LocalPass {
        // No local pass: the leaf radiance, also with smooth shading
        NO_LOCAL_PASS = 0,
        DELAUNAY_LOCAL_PASS = 1,
        CONFORMING_LOCAL_PASS = 2,
        REFINED_LOCAL_PASS = 3
    };

    /** The node values of the local pass ([LISC1993] section 6) */
    enum Shading {
        SHADING_A = 0,
        SHADING_B = 1,
        SHADING_D = 2
    };

  private:
    // 0: one thread per online processor
    static constexpr int DEFAULT_NUMBER_OF_THREADS = 0;
    // As the Galerkin engine's defaults
    static constexpr double DEFAULT_LINK_ERROR_THRESHOLD = 1e-5;
    static constexpr double DEFAULT_MINIMUM_ELEMENT_AREA = 1e-6;
    static constexpr DiscontinuityMode DEFAULT_DISCONTINUITIES = EVENT_DISCONTINUITIES;
    // Decision 6: the primary sources only
    static constexpr int DEFAULT_SOURCE_LEVELS = 1;
    static constexpr LocalPass DEFAULT_LOCAL_PASS = DELAUNAY_LOCAL_PASS;
    static constexpr Shading DEFAULT_SHADING = SHADING_D;
    // 0: a fraction of the physical memory
    static constexpr double DEFAULT_MEMORY_LIMIT = 0.0;
    static constexpr double DEFAULT_MEMORY_FRACTION = 0.5;
    static constexpr double BYTES_PER_GIB = 1024.0 * 1024.0 * 1024.0;

    int numberOfThreads;
    double linkErrorThreshold;
    double minimumElementArea;
    DiscontinuityMode discontinuities;
    int sourceLevels;
    LocalPass localPass;
    Shading shading;
    java::String segmentsOutput;
    java::String elementsOutput;
    double memoryLimit;

  public:
    /** The defaults */
    DiscontinuityMeshingConfiguration();

    /**
    @param inNumberOfThreads threads of the solver; 0 or less: one per online
    processor
    @param inLinkErrorThreshold link error threshold, relative to the largest
    self-emitted power of a patch (power error norm, as Galerkin's default)
    @param inMinimumElementArea area of the smallest element that may be
    split, relative to the total area of the scene
    @param inDiscontinuities the discontinuities located
    @param inSourceLevels the sources up to this level cast discontinuities
    (1: the emitters only)
    @param inLocalPass the triangulation of the local pass
    @param inShading the node values of the local pass
    @param inSegmentsOutput file for the segments of every patch, empty for none
    @param inElementsOutput file for the leaf elements and their radiance after
    every iteration, empty for none
    @param inMemoryLimit resident memory of the process, in GiB, beyond which
    the solve stops with an error; 0 or less: half of the physical memory
    */
    DiscontinuityMeshingConfiguration(
        int inNumberOfThreads,
        double inLinkErrorThreshold,
        double inMinimumElementArea,
        DiscontinuityMode inDiscontinuities,
        int inSourceLevels,
        LocalPass inLocalPass,
        Shading inShading,
        const java::String &inSegmentsOutput,
        const java::String &inElementsOutput,
        double inMemoryLimit);

    int getNumberOfThreads() const;
    double getLinkErrorThreshold() const;
    double getMinimumElementArea() const;
    DiscontinuityMode getDiscontinuities() const;
    int getSourceLevels() const;
    LocalPass getLocalPass() const;
    Shading getShading() const;
    const java::String &getSegmentsOutput() const;
    const java::String &getElementsOutput() const;
    double getMemoryLimit() const;

    /** The threads to run: getNumberOfThreads(), or the online processors when it is 0 or less */
    int resolveNumberOfThreads() const;

    /** The memory limit in bytes: getMemoryLimit(), or the default fraction of the physical memory */
    long long resolveMemoryLimitBytes(long long physicalBytes) const;
};

#endif
