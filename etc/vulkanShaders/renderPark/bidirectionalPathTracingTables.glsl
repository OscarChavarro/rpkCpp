#ifndef RPK_BIDIRECTIONAL_PATH_TRACING_TABLES_GLSL
#define RPK_BIDIRECTIONAL_PATH_TRACING_TABLES_GLSL

#include "renderPark/stochasticRaytracingTables.glsl"

// The tables of the bidirectional path tracer of rpkBase on the device
// (RpkVulkanBidirectionalPathTracingTables of cpp/rpkVulkan): the ones of
// stochasticRaytracingTables.glsl, whose PATH_FACE_LIGHT_DENSITY chooses the
// light by its flux (LightList::evalPdf), with these header integers
// (PATH_LIGHT_SAMPLES to PATH_SCATTER_SAMPLES are 0, PATH_MAXIMUM_DEPTH is
// the longest path) and, from BPT_NUMBERS on, the BPT_* numbers then
// BPT_LIGHT_NUMBERS numbers of each light of the LightList (BPT_LIGHT_*)

const int BPT_MAXIMUM_EYE_DEPTH = 14;    // Nodes of an eye sub-path, at least 1
const int BPT_MAXIMUM_LIGHT_DEPTH = 15;  // Nodes of a light sub-path
const int BPT_IMPORTANT_LIGHTS = 16;     // Not 0: ImportantLightSampler for next event estimation
const int BPT_NUMBERS = 17;              // First number of the BPT_* numbers
const int BPT_SPLATS_PER_SAMPLE = 18;    // Paths with one eye node of each sample
const int BPT_HEADER_INTEGERS = 19;

const int BPT_TOTAL_SAMPLES = 0;         // Samples of the image
const int BPT_TOTAL_FLUX = 1;            // Of the lights: WeightedChoice total of LightList
const int BPT_VIEW_PLANE_WIDTH = 2;
const int BPT_VIEW_PLANE_HEIGHT = 3;
const int BPT_CAMERA_LEFT = 4;
const int BPT_CAMERA_UP = 7;
const int BPT_LIGHT_RECORDS = 10;

const int BPT_LIGHT_FLUX = 0;            // Average diffuse emittance times area
const int BPT_LIGHT_MIDPOINT = 1;
const int BPT_LIGHT_NORMAL = 4;
const int BPT_LIGHT_VERTEX_COUNT = 7;
const int BPT_LIGHT_VERTICES = 8;        // Four
const int BPT_LIGHT_VERTEX_NORMALS = 20; // Four, the normal of the light without one
const int BPT_LIGHT_NUMBERS = 32;

real bptNumber(int field)
{
    return shadingNumbers[shadingIntegers[BPT_NUMBERS] + field];
}

int bptLightNumbers(int light)
{
    return shadingIntegers[BPT_NUMBERS] + BPT_LIGHT_RECORDS + BPT_LIGHT_NUMBERS * light;
}

// The face of a light of the LightList
int bptLightFace(int light)
{
    return shadingIntegers[shadingIntegers[PATH_LIGHT_LIST] + light];
}

#endif
