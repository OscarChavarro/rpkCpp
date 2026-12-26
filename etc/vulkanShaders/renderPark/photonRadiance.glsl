#ifndef RPK_PHOTON_RADIANCE_GLSL
#define RPK_PHOTON_RADIANCE_GLSL

#include "renderPark/planarFaces.glsl"
#include "renderPark/shadingTables.glsl"
#include "renderPark/scatteringArithmetic.glsl"

// The radiance of a photon map solution at a point of a face: the global
// radiance of PhotonMapRadianceMethod::getRadiance of rpkBase
// (PhotonMap::reconstruct), over the tables of cpp/rpkVulkan
// (RpkVulkanPhotonTables):
//
//   integers: header (PHOTON_*), then for each face of the face table its
//       material (-1 without one, or with zero albedo) and whether its
//       vertices have normals, then the discriminator of each node of the
//       balanced kd-tree (KDTree of VITRAL, children of node i at 2 i + 1
//       and 2 i + 2), then the records of the unbalanced part of the tree
//   numbers: the maximum squared radius of an estimate and the traced paths,
//       then for each face its 4 vertices, 4 vertex normals and normal, then
//       the materials (MATERIAL_*), then the nodes of the balanced part:
//       position, power, direction, normal and precomputed irradiance, then
//       those of the unbalanced part

const int PHOTON_NODES = 0;
const int PHOTON_FIRST_LEAF = 1;
const int PHOTON_IRRADIANCE = 2;           // Precomputed irradiance on diffuse surfaces
const int PHOTON_ESTIMATE = 3;             // Photons of an estimate
const int PHOTON_NODE_INTEGERS = 4;        // First integer of the discriminators
const int PHOTON_MATERIAL_NUMBERS = 5;     // First number of the materials
const int PHOTON_NODE_NUMBERS = 6;         // First number of the nodes
const int PHOTON_UNBALANCED_NODES = 7;     // Nodes of the unbalanced part of the tree
const int PHOTON_UNBALANCED_INTEGERS = 8;  // First integer of its records
const int PHOTON_UNBALANCED_NUMBERS = 9;   // First number of its nodes
const int PHOTON_HEADER_INTEGERS = 10;
// A record of the unbalanced part (KDTreeNode): discriminator, low and high
// child (-1 for none), in the order of a depth first walk from the root
const int UNBALANCED_RECORD_INTEGERS = 3;
const int PHOTON_MAXIMUM_RADIUS2 = 0;
const int PHOTON_TOTAL_PATHS = 1;
const int PHOTON_HEADER_NUMBERS = 2;
const int PHOTON_FACE_NUMBERS = 27;
const int PHOTON_NODE_STRIDE = 15;
const int PHOTON_NODE_POWER = 3;
const int PHOTON_NODE_DIRECTION = 6;
const int PHOTON_NODE_NORMAL = 9;
const int PHOTON_NODE_IRRADIANCE = 12;

// A material: diffuse albedo (REFLECTION_DIFFUSE), its average, the average
// of the glossy albedo (TRANSMISSION_DIFFUSE | SCATTERING_GLOSSY), the
// refraction index, then the reflection and the transmission lobes
const int MATERIAL_DIFFUSE_ALBEDO = 0;
const int MATERIAL_DIFFUSE_AVERAGE = 3;
const int MATERIAL_GLOSSY_AVERAGE = 4;
const int MATERIAL_REFRACTION_INDEX = 5;
const int MATERIAL_REFLECTION = 6;
const int MATERIAL_TRANSMISSION = 17;
const int MATERIAL_NUMBERS = 28;
// A Phong lobe (PhongLobe of VITRAL): present, diffuse, its average,
// non-diffuse, its average, exponent, specular
const int LOBE_PRESENT = 0;
const int LOBE_DIFFUSE = 1;
const int LOBE_DIFFUSE_AVERAGE = 4;
const int LOBE_NON_DIFFUSE = 5;
const int LOBE_NON_DIFFUSE_AVERAGE = 8;
const int LOBE_EXPONENT = 9;
const int LOBE_SPECULAR = 10;

// The capacity of the heap of an estimate; the host refuses larger ones
const int PHOTON_ESTIMATE_CAPACITY = 256;
const int PHOTON_STACK_SIZE = 64;
// The deepest unbalanced part that a query walks; the host refuses deeper ones
const int PHOTON_UNBALANCED_STACK_SIZE = 128;
const real PHOTON_NORMAL_THRESHOLD = real(0.8LF);

int photonNode(int i)
{
    return shadingIntegers[PHOTON_NODE_NUMBERS] + PHOTON_NODE_STRIDE * i;
}

rvec3 photonPosition(int i)
{
    return readNumbers3Shading(photonNode(i));
}

real photonCoordinate(int i, int axis)
{
    return shadingNumbers[photonNode(i) + axis];
}

int photonDiscriminator(int i)
{
    return shadingIntegers[shadingIntegers[PHOTON_NODE_INTEGERS] + i];
}

// KDTree::sqrDistance3D and PhotonKDTree::sqrDistance3D
real photonSquaredDistance(int i, rvec3 point)
{
    rvec3 a = photonPosition(i);
    precise real t = a.x - point.x;
    precise real result = t * t;
    t = a.y - point.y;
    result += t * t;
    t = a.z - point.z;
    result += t * t;
    return result;
}

// PhotonKDTree::normalPhotonQuery: the nearest node whose normal is within the
// threshold, or -1; the traversal of normalQueryRec (near child, far child,
// then the node itself) with an explicit stack
int photonNormalQuery(rvec3 point, rvec3 normal)
{
    int count = shadingIntegers[PHOTON_NODES];
    int firstLeaf = shadingIntegers[PHOTON_FIRST_LEAF];
    if ( count <= 0 ) {
        return -1;
    }
    real maximumDistance = REAL_MAX;
    int found = -1;
    int nodes[PHOTON_STACK_SIZE];
    int stages[PHOTON_STACK_SIZE];
    int top = 0;
    nodes[0] = 0;
    stages[0] = 0;
    while ( top >= 0 ) {
        int index = nodes[top];
        if ( stages[top] < 2 && index < firstLeaf ) {
            precise real distance = photonCoordinate(index, photonDiscriminator(index)) -
                point[photonDiscriminator(index)];
            int nearIndex = (index << 1) + 1;
            int farIndex = nearIndex + 1;
            if ( distance < real(0.0) ) {
                nearIndex = farIndex;
                farIndex = nearIndex - 1;
            }
            if ( stages[top] == 0 ) {
                stages[top] = 1;
                if ( nearIndex < count ) {
                    top++;
                    nodes[top] = nearIndex;
                    stages[top] = 0;
                }
                continue;
            }
            stages[top] = 2;
            precise real squared = distance * distance;
            if ( farIndex < count && squared < maximumDistance ) {
                top++;
                nodes[top] = farIndex;
                stages[top] = 0;
            }
            continue;
        }
        real squared = photonSquaredDistance(index, point);
        int n = photonNode(index) + PHOTON_NODE_NORMAL;
        precise real cosine = shadingNumbers[n] * normal.x + shadingNumbers[n + 1] * normal.y +
            shadingNumbers[n + 2] * normal.z;
        if ( squared < maximumDistance && cosine > PHOTON_NORMAL_THRESHOLD ) {
            maximumDistance = squared;
            found = index;
        }
        top--;
    }
    return found;
}

// The state of a KDTree::query (KDQuery): the max-heap of the nearest photons,
// as the first numbers of their nodes, and their squared distances
real photonHeapDistance[PHOTON_ESTIMATE_CAPACITY];
int photonHeapNode[PHOTON_ESTIMATE_CAPACITY];
int photonFoundN;
int photonWantedN;
bool photonNotFilled;
real photonMaximumDistance;
real photonSquaredRadius;

void photonHeapSwap(int a, int b)
{
    real d = photonHeapDistance[a];
    int n = photonHeapNode[a];
    photonHeapDistance[a] = photonHeapDistance[b];
    photonHeapNode[a] = photonHeapNode[b];
    photonHeapDistance[b] = d;
    photonHeapNode[b] = n;
}

// The test of a node of a query: mhInsert (fixUp) or mhReplaceMax (fixDown)
void photonHeapOffer(int node, real squared)
{
    if ( !(squared < photonMaximumDistance) ) {
        return;
    }
    if ( photonNotFilled ) {
        photonHeapDistance[photonFoundN] = squared;
        photonHeapNode[photonFoundN] = node;
        int son = photonFoundN;
        int parent = (son - 1) >> 1;
        while ( son > 0 && photonHeapDistance[parent] < photonHeapDistance[son] ) {
            photonHeapSwap(parent, son);
            son = parent;
            parent = (son - 1) >> 1;
        }
        photonFoundN++;
        if ( photonFoundN == photonWantedN ) {
            photonMaximumDistance = photonHeapDistance[0];
            photonNotFilled = false;
        }
        return;
    }
    photonHeapDistance[0] = squared;
    photonHeapNode[0] = node;
    int parent = 0;
    int son = 1;
    while ( son < photonFoundN ) {
        if ( photonHeapDistance[son] <= photonHeapDistance[parent] ) {
            son++;
            if ( son >= photonFoundN || photonHeapDistance[son] <= photonHeapDistance[parent] ) {
                break;
            }
        } else if ( son + 1 < photonFoundN && photonHeapDistance[son + 1] > photonHeapDistance[son] ) {
            son++;
        }
        photonHeapSwap(parent, son);
        parent = son;
        son = (parent << 1) + 1;
    }
    photonMaximumDistance = photonHeapDistance[0];
}

real photonSquaredDistanceAt(int node, rvec3 point)
{
    precise real t = shadingNumbers[node] - point.x;
    precise real result = t * t;
    t = shadingNumbers[node + 1] - point.y;
    result += t * t;
    t = shadingNumbers[node + 2] - point.z;
    result += t * t;
    return result;
}

// KDTree::balancedQueryRec: near child, far child, then the node
void photonBalancedQuery(rvec3 point)
{
    int count = shadingIntegers[PHOTON_NODES];
    int firstLeaf = shadingIntegers[PHOTON_FIRST_LEAF];
    if ( count <= 0 ) {
        return;
    }
    int nodes[PHOTON_STACK_SIZE];
    int stages[PHOTON_STACK_SIZE];
    int top = 0;
    nodes[0] = 0;
    stages[0] = 0;
    while ( top >= 0 ) {
        int index = nodes[top];
        if ( stages[top] < 2 && index < firstLeaf ) {
            int discriminator = photonDiscriminator(index);
            precise real distance = photonCoordinate(index, discriminator) - point[discriminator];
            int nearIndex;
            int farIndex;
            if ( distance >= real(0.0) ) {
                nearIndex = (index << 1) + 1;
                farIndex = nearIndex + 1;
            } else {
                farIndex = (index << 1) + 1;
                nearIndex = farIndex + 1;
            }
            if ( stages[top] == 0 ) {
                stages[top] = 1;
                if ( nearIndex < count ) {
                    top++;
                    nodes[top] = nearIndex;
                    stages[top] = 0;
                }
                continue;
            }
            stages[top] = 2;
            precise real squared = distance * distance;
            if ( farIndex < count &&
                 ((photonNotFilled && squared < photonSquaredRadius) || squared < photonMaximumDistance) ) {
                top++;
                nodes[top] = farIndex;
                stages[top] = 0;
            }
            continue;
        }
        photonHeapOffer(photonNode(index), photonSquaredDistance(index, point));
        top--;
    }
}

// KDTree::queryRec over the unbalanced part: the node, near child, far child
void photonUnbalancedQuery(rvec3 point)
{
    if ( shadingIntegers[PHOTON_UNBALANCED_NODES] <= 0 ) {
        return;
    }
    int records = shadingIntegers[PHOTON_UNBALANCED_INTEGERS];
    int numbers0 = shadingIntegers[PHOTON_UNBALANCED_NUMBERS];
    int nodes[PHOTON_UNBALANCED_STACK_SIZE];
    int stages[PHOTON_UNBALANCED_STACK_SIZE];
    int top = 0;
    nodes[0] = 0;
    stages[0] = 0;
    while ( top >= 0 ) {
        int index = nodes[top];
        int record = records + UNBALANCED_RECORD_INTEGERS * index;
        int node = numbers0 + PHOTON_NODE_STRIDE * index;
        int discriminator = shadingIntegers[record];
        if ( stages[top] == 0 ) {
            photonHeapOffer(node, photonSquaredDistanceAt(node, point));
        }
        precise real distance = shadingNumbers[node + discriminator] - point[discriminator];
        int nearIndex = distance >= real(0.0) ? shadingIntegers[record + 1] : shadingIntegers[record + 2];
        int farIndex = distance >= real(0.0) ? shadingIntegers[record + 2] : shadingIntegers[record + 1];
        if ( stages[top] == 0 ) {
            stages[top] = 1;
            if ( nearIndex >= 0 ) {
                top++;
                nodes[top] = nearIndex;
                stages[top] = 0;
            }
            continue;
        }
        if ( stages[top] == 1 ) {
            stages[top] = 2;
            precise real squared = distance * distance;
            if ( farIndex >= 0 &&
                 ((photonFoundN < photonWantedN && squared < photonSquaredRadius) || squared < photonMaximumDistance) ) {
                top++;
                nodes[top] = farIndex;
                stages[top] = 0;
            }
            continue;
        }
        top--;
    }
}

// KDTree::query with no exclusion flags: the balanced part, then the
// unbalanced one
int photonEstimateQuery(rvec3 point, int wanted, real radius)
{
    photonFoundN = 0;
    photonWantedN = wanted;
    photonNotFilled = true;
    photonMaximumDistance = radius;
    photonSquaredRadius = radius;
    if ( wanted <= 0 ) {
        return 0;
    }
    photonBalancedQuery(point);
    photonUnbalancedQuery(point);
    return photonFoundN;
}

// The glossy term of a lobe around an ideal direction: cos^Ns (Ns + 2) / 2 pi
rvec3 lobeGlossyTerm(int lobe, rvec3 ideal, rvec3 outgoing)
{
    precise real cosAlpha = scatteringDot(ideal, outgoing);
    if ( cosAlpha <= real(0.0) ) {
        return rvec3(real(0.0));
    }
    real exponent = shadingNumbers[lobe + LOBE_EXPONENT];
    precise real factor = rpow(cosAlpha, exponent);
    factor *= (exponent + real(2.0)) / (real(2.0) * REAL_PI);
    return factor * readNumbers3Shading(lobe + LOBE_NON_DIFFUSE);
}

// PhongLobe::reflectionEvaluate with DIFFUSE | GLOSSY
rvec3 lobeReflection(int lobe, rvec3 incoming, rvec3 outgoing, rvec3 normal)
{
    precise rvec3 value = rvec3(real(0.0));
    if ( scatteringDot(outgoing, normal) < real(0.0) ) {
        return value;
    }
    if ( shadingNumbers[lobe + LOBE_DIFFUSE_AVERAGE] > real(0.0) ) {
        value += ONE_OVER_PI * readNumbers3Shading(lobe + LOBE_DIFFUSE);
    }
    if ( shadingNumbers[lobe + LOBE_SPECULAR] == real(0.0) && shadingNumbers[lobe + LOBE_NON_DIFFUSE_AVERAGE] > real(0.0) ) {
        value += lobeGlossyTerm(lobe, idealReflection(-incoming, normal), outgoing);
    }
    return value;
}

// PhongLobe::transmissionEvaluate with DIFFUSE | GLOSSY
rvec3 lobeTransmission(int lobe, real inIndex, real outIndex, rvec3 incoming, rvec3 outgoing, rvec3 normal)
{
    precise rvec3 value = rvec3(real(0.0));
    if ( shadingNumbers[lobe + LOBE_DIFFUSE_AVERAGE] > real(0.0) && scatteringDot(normal, outgoing) < real(0.0) ) {
        value += ONE_OVER_PI * readNumbers3Shading(lobe + LOBE_DIFFUSE);
    }
    if ( shadingNumbers[lobe + LOBE_SPECULAR] == real(0.0) && shadingNumbers[lobe + LOBE_NON_DIFFUSE_AVERAGE] > real(0.0) ) {
        value += lobeGlossyTerm(lobe, idealRefraction(-incoming, normal, inIndex, outIndex), outgoing);
    }
    return value;
}

// PhongMaterial::scatteringEvaluate with SCATTERING_DIFFUSE | SCATTERING_GLOSSY,
// no incoming medium and the material as the outgoing one
rvec3 materialScattering(int material, rvec3 incoming, rvec3 outgoing, rvec3 normal)
{
    precise rvec3 value = rvec3(real(0.0));
    int reflection = material + MATERIAL_REFLECTION;
    int transmission = material + MATERIAL_TRANSMISSION;
    if ( shadingNumbers[reflection + LOBE_PRESENT] != real(0.0) ) {
        value += lobeReflection(reflection, incoming, outgoing, normal);
        if ( shadingNumbers[transmission + LOBE_PRESENT] != real(0.0) ) {
            value += lobeTransmission(transmission, real(0.0), shadingNumbers[material + MATERIAL_REFRACTION_INDEX],
                incoming, outgoing, normal);
        }
    }
    return value;
}

// PhotonMapRadianceMethod::getRadiance, global radiance
rvec3 photonRadianceAt(int face, real u, real v, rvec3 outDirection)
{
    int faceRecord = PHOTON_HEADER_INTEGERS + 2 * face;
    int materialIndex = shadingIntegers[faceRecord];
    if ( materialIndex < 0 ) {
        return rvec3(real(0.0));
    }
    int material = shadingIntegers[PHOTON_MATERIAL_NUMBERS] + MATERIAL_NUMBERS * materialIndex;
    int faceNumbers = PHOTON_HEADER_NUMBERS + PHOTON_FACE_NUMBERS * face;
    int vertices = faceVertexCount(face);
    // Patch::pointBarycentricMapping (PlanarFace::pointAt)
    if ( vertices == 3 && u + v > real(1.0) ) {
        u = real(1.0) - u;
        v = real(1.0) - v;
    }
    precise rvec3 point = vertexInterpolation(vertices, faceNumbers, u, v);
    // RpkRayHit::shadingNormal: the vertex normals at the parameters of the point
    rvec3 normal = readNumbers3Shading(faceNumbers + 24);
    if ( shadingIntegers[faceRecord + 1] != 0 ) {
        real pointU = real(0.0);
        real pointV = real(0.0);
        faceParameters(face, point, pointU, pointV);
        precise rvec3 interpolated = vertexInterpolation(vertices, faceNumbers + 12, pointU, pointV);
        precise real length = sqrt(interpolated.x * interpolated.x + interpolated.y * interpolated.y +
            interpolated.z * interpolated.z);
        real epsilon = numbers[CAMERA_EPSILON];
        precise real factor = length < -epsilon || length > epsilon ? real(1.0) / length : real(1.0);
        normal = rvec3(factor * interpolated.x, factor * interpolated.y, factor * interpolated.z);
    }
    real epsilon = numbers[CAMERA_EPSILON];

    // PhotonMap::reconstruct
    if ( shadingNumbers[material + MATERIAL_GLOSSY_AVERAGE] < epsilon ) {
        if ( shadingNumbers[material + MATERIAL_DIFFUSE_AVERAGE] < epsilon ) {
            return rvec3(real(0.0));
        }
        if ( shadingIntegers[PHOTON_IRRADIANCE] != 0 ) {
            int photon = photonNormalQuery(point, normal);
            if ( photon >= 0 ) {
                rvec3 irradiance = readNumbers3Shading(photonNode(photon) + PHOTON_NODE_IRRADIANCE);
                rvec3 albedo = readNumbers3Shading(material + MATERIAL_DIFFUSE_ALBEDO);
                precise rvec3 value = irradiance * albedo;
                return value;
            }
        }
    }
    int found = photonEstimateQuery(point, shadingIntegers[PHOTON_ESTIMATE], shadingNumbers[PHOTON_MAXIMUM_RADIUS2]);
    if ( found < 3 ) {
        return rvec3(real(0.0));
    }
    precise real red = real(0.0);
    precise real green = real(0.0);
    precise real blue = real(0.0);
    for ( int i = 0; i < found; i++ ) {
        int node = photonHeapNode[i];
        rvec3 evaluation = materialScattering(material, outDirection,
            readNumbers3Shading(node + PHOTON_NODE_DIRECTION), normal);
        rvec3 power = readNumbers3Shading(node + PHOTON_NODE_POWER);
        precise real r = evaluation.x * power.x;
        precise real g = evaluation.y * power.y;
        precise real b = evaluation.z * power.z;
        red = red + r;
        green = green + g;
        blue = blue + b;
    }
    precise real factor = real(1.0) / (REAL_PI * photonHeapDistance[0] * shadingNumbers[PHOTON_TOTAL_PATHS]);
    return rvec3(red * factor, green * factor, blue * factor);
}

#endif
