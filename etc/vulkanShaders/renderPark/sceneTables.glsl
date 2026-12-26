#ifndef RPK_SCENE_TABLES_GLSL
#define RPK_SCENE_TABLES_GLSL

// The scene of RenderPark on the device (cpp/rpkVulkan, RpkVulkanSceneTables),
// in the tables of VITRAL's geometryTables.glsl:
//
//   numbers[0 .. CAMERA_NUMBERS)  the camera of the image, as VITRAL's
//       cameraRays.glsl says
//   numbers[CAMERA_NUMBERS ...], integers[0 ...]  the faces, as VITRAL's
//       planarFaces.glsl says
//   hierarchyNodes[]              the binned SAH hierarchy of SceneQuery,
//       root 0; a leaf is a range of faces
//
// The faces are in the order of the leaves of the hierarchy, as the
// PlanarFaceTable of SceneQuery.

#include "camera/cameraRays.glsl"

// The table of faces is after the camera
#define PLANAR_FACE_NUMBERS CAMERA_NUMBERS
// RpkVulkanDevice::ACCELERATION_STRUCTURE_BINDING
#define PLANAR_FACE_STRUCTURE_BINDING 15
#include "geometry/planarFaces.glsl"

#endif
