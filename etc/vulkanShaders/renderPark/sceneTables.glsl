#ifndef RPK_SCENE_TABLES_GLSL
#define RPK_SCENE_TABLES_GLSL

#include "geometry/geometryTables.glsl"

// The scene of RenderPark on the device (cpp/rpkVulkan, RpkVulkanSceneTables),
// in the tables of VITRAL's geometryTables.glsl:
//
//   numbers[0 .. CAMERA_NUMBERS)  the camera of the image (CAMERA_* below)
//   numbers[FACE_NUMBERS + FACE_STRIDE * f ...]  face f, as the row of
//       VITRAL's PlanarFaceTable: normal (3), plane constant, then the two
//       projected coordinates of four vertices (the fourth is 0 0 in a
//       triangle)
//   integers[f]                   kind of face f (FACE_TRIANGLE_YZ ...)
//   hierarchyNodes[]              the binned SAH hierarchy of SceneQuery,
//       root 0; a leaf is a range of faces
//
// The faces are in the order of the leaves of the hierarchy, as the
// PlanarFaceTable of SceneQuery.

const int CAMERA_EYE = 0;
const int CAMERA_FRONT = 3;
const int CAMERA_RIGHT_WITH_SCALE = 6;
const int CAMERA_UP_WITH_SCALE = 9;
const int CAMERA_DEPTH = 12;  // Length of the scaled front vector
const int CAMERA_VIEWPORT_X_SIZE = 13;
const int CAMERA_VIEWPORT_Y_SIZE = 14;
const int CAMERA_EPSILON = 15; // Tolerance of the normalization of a ray
const int CAMERA_NUMBERS = 16;

const int FACE_NUMBERS = CAMERA_NUMBERS;
const int FACE_STRIDE = 12;
const int FACE_PLANE_VALUES = 4;

const int FACE_TRIANGLE_YZ = 0;
const int FACE_QUADRILATERAL_YZ = 3;

#endif
