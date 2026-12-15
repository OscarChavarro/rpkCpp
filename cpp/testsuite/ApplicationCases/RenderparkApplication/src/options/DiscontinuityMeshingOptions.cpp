#include "options/DiscontinuityMeshingOptions.h"

const CommandLineChoice DiscontinuityMeshingOptions::DISCONTINUITY_MODES[] = {
    {"none", DiscontinuityMeshingConfiguration::NO_DISCONTINUITIES, "Bisection only"},
    {"d0", DiscontinuityMeshingConfiguration::CONTACT_DISCONTINUITIES, "Contact lines only"},
    {"events", DiscontinuityMeshingConfiguration::EVENT_DISCONTINUITIES,
        "Contact lines and the EV and VE events of the sources"}
};

const CommandLineChoice DiscontinuityMeshingOptions::LOCAL_PASSES[] = {
    {"none", DiscontinuityMeshingConfiguration::NO_LOCAL_PASS, "No local pass: the radiance of the elements"},
    {"delaunay", DiscontinuityMeshingConfiguration::DELAUNAY_LOCAL_PASS, "Constrained Delaunay triangulation"},
    {"conforming", DiscontinuityMeshingConfiguration::CONFORMING_LOCAL_PASS, "Conforming Delaunay triangulation"},
    {"refined", DiscontinuityMeshingConfiguration::REFINED_LOCAL_PASS, "Delaunay refinement"}
};

const CommandLineChoice DiscontinuityMeshingOptions::SHADINGS[] = {
    {"a", DiscontinuityMeshingConfiguration::SHADING_A, "Radiance of the elements at the nodes"},
    {"b", DiscontinuityMeshingConfiguration::SHADING_B,
        "Point form factors to the sources of the links, times their visible fractions"},
    {"d", DiscontinuityMeshingConfiguration::SHADING_D,
        "As b, with the visibility of the discontinuity sources sampled at the nodes"}
};

DiscontinuityMeshingOptions::DiscontinuityMeshingOptions(
    const ChoiceOption &radianceMethod,
    int discontinuityMeshingValue,
    const DiscontinuityMeshingConfiguration &defaults):
    CommandLineOptionGroup("discontinuity-meshing", "Discontinuity meshing radiosity options"),
    linkErrorThreshold("discontinuity-meshing-link-error-threshold", "F",
        "Error threshold of the links, relative to the largest self-emitted power of a patch.",
        defaults.getLinkErrorThreshold()),
    minimumElementArea("discontinuity-meshing-min-element-area", "F",
        "Area of the smallest element that may be split, relative to the total area.",
        defaults.getMinimumElementArea()),
    discontinuities("discontinuity-meshing-discontinuities", "MODE",
        "Discontinuities located and followed by the element splits.", DISCONTINUITY_MODES,
        DISCONTINUITY_MODE_COUNT, defaults.getDiscontinuities()),
    localPass("discontinuity-meshing-local-pass", "METHOD",
        "Triangulation of the local pass, that interpolates the radiance with smooth shading.", LOCAL_PASSES,
        LOCAL_PASS_COUNT, defaults.getLocalPass()),
    shading("discontinuity-meshing-shading", "METHOD", "Radiance at the nodes of the local pass.", SHADINGS,
        SHADING_COUNT, defaults.getShading()),
    sourceLevels("discontinuity-meshing-source-levels", "N",
        "The sources up to this level cast discontinuities: 1, the emitters; 2, also the patches they light "
        "directly; and so on.", defaults.getSourceLevels()),
    segmentsOutput("discontinuity-meshing-segments-output",
        "Text file of the discontinuity segments of every patch, written after the location.",
        defaults.getSegmentsOutput().c_str()),
    elementsOutput("discontinuity-meshing-elements-output",
        "Text file of the leaf elements of every patch and their radiance, written after every iteration.",
        defaults.getElementsOutput().c_str()),
    memoryLimit("discontinuity-meshing-memory-limit", "GIB",
        "Resident memory of the process, in GiB, beyond which the solve stops with an error (exit status 3); "
        "0: half of the physical memory.", defaults.getMemoryLimit())
{
    linkErrorThreshold.setMinimum(0.0);
    minimumElementArea.setMinimum(0.0);
    sourceLevels.setMinimum(1);
    memoryLimit.setMinimum(0.0);
    addOption(linkErrorThreshold);
    addOption(minimumElementArea);
    addOption(discontinuities);
    addOption(sourceLevels);
    addOption(localPass);
    addOption(shading);
    addOption(segmentsOutput);
    addOption(elementsOutput);
    addOption(memoryLimit);
    setRequirement(radianceMethod, discontinuityMeshingValue);
}

DiscontinuityMeshingConfiguration
DiscontinuityMeshingOptions::createConfiguration(int numberOfThreads) const {
    return DiscontinuityMeshingConfiguration(
        numberOfThreads,
        linkErrorThreshold.getValue(),
        minimumElementArea.getValue(),
        static_cast<DiscontinuityMeshingConfiguration::DiscontinuityMode>(discontinuities.getValue()),
        sourceLevels.getValue(),
        static_cast<DiscontinuityMeshingConfiguration::LocalPass>(localPass.getValue()),
        static_cast<DiscontinuityMeshingConfiguration::Shading>(shading.getValue()),
        segmentsOutput.getValue(),
        elementsOutput.getValue(),
        memoryLimit.getValue());
}
