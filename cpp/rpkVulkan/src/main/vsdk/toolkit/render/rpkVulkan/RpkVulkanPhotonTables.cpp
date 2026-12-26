#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/raycasting/photonMap/PhotonMap.h"
#include "vsdk/toolkit/scene/SceneQuery.h"
#include "vsdk/toolkit/render/rpkVulkan/RpkVulkanPhotonTables.h"

RpkVulkanPhotonTables::RpkVulkanPhotonTables():
    numbers(), integers(), materials(), numberOfPhotons(0), problem()
{
}

void
RpkVulkanPhotonTables::addVector(const Vector3Dd &vector) {
    numbers.add(vector.x());
    numbers.add(vector.y());
    numbers.add(vector.z());
}

void
RpkVulkanPhotonTables::addColor(const ColorRgb &color) {
    numbers.add(color.getR());
    numbers.add(color.getG());
    numbers.add(color.getB());
}

/** A Phong lobe in the order of LOBE_* of photonRadiance.glsl */
void
RpkVulkanPhotonTables::addLobe(const PhongLobe *lobeRef) {
    if ( lobeRef == nullptr ) {
        for ( int i = 0; i < 11; i++ ) {
            numbers.add(0.0);
        }
        return;
    }
    const ColorRgb &diffuse = lobeRef->getDiffuse();
    const ColorRgb &nonDiffuse = lobeRef->getNonDiffuse();
    numbers.add(1.0);
    addColor(diffuse);
    // The averages of PhongLobe
    numbers.add((diffuse.getR() + diffuse.getG() + diffuse.getB()) / 3.0);
    addColor(nonDiffuse);
    numbers.add((nonDiffuse.getR() + nonDiffuse.getG() + nonDiffuse.getB()) / 3.0);
    numbers.add(lobeRef->getExponent());
    numbers.add(lobeRef->isSpecular() ? 1.0 : 0.0);
}

/**
The index of a material in the material list, or -1 when getRadiance gives
black on it (PhotonMap::zeroAlbedo)
*/
int
RpkVulkanPhotonTables::materialIndex(const PhongMaterial *materialRef, const double epsilon) {
    if ( materialRef == nullptr ||
         materialRef->scatteredPower(ScatteringComponent::SCATTERING_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY, nullptr).average() < epsilon ) {
        return -1;
    }
    for ( int i = 0; i < materials.size(); i++ ) {
        if ( materials.get(i) == materialRef ) {
            return i;
        }
    }
    materials.add(materialRef);
    return (int)materials.size() - 1;
}

/** The numbers of a node: position, power, direction, normal, irradiance */
template<typename T>
void
RpkVulkanPhotonTables::addPhoton(const T *photonRef, const bool irradiance) {
    addVector(photonRef->getKDPosition());
    addColor(photonRef->power());
    addVector(photonRef->dir());
    if ( irradiance ) {
        const IrrPhoton *irradiancePhotonRef = static_cast<const IrrPhoton *>(photonRef);
        addVector(irradiancePhotonRef->Normal());
        addColor(irradiancePhotonRef->irradiance);
    } else {
        addVector(Vector3Dd(0.0, 0.0, 0.0));
        addColor(ColorRgb(0.0, 0.0, 0.0));
    }
}

/** The balanced part of the tree */
template<typename T>
void
RpkVulkanPhotonTables::addNodes(const KDTree<T> &tree, const bool irradiance) {
    integers.set(0, tree.getBalancedCount());
    integers.set(1, tree.getFirstLeaf());
    integers.set(4, (int32_t)integers.size());
    integers.set(6, (int32_t)numbers.size());
    numberOfPhotons += tree.getBalancedCount();
    for ( int i = 0; i < tree.getBalancedCount(); i++ ) {
        integers.add(tree.getBalancedNode(i).discriminator());
    }
    for ( int i = 0; i < tree.getBalancedCount(); i++ ) {
        addPhoton(tree.getBalancedNode(i).getData(), irradiance);
    }
}

/**
The unbalanced part of the tree, numbered breadth first
@return false when it is deeper than the walk of the shader takes
*/
template<typename T>
bool
RpkVulkanPhotonTables::addUnbalancedNodes(const KDTree<T> &tree, const bool irradiance) {
    /// BORROW: result of `getUnbalancedRoot`; valid in this function; never deleted here.
    const KDTreeNode<T> *rootRef = tree.getUnbalancedRoot();
    integers.set(8, (int32_t)integers.size());
    if ( rootRef == nullptr ) {
        integers.set(7, 0);
        integers.set(9, (int32_t)numbers.size());
        return true;
    }
    java::ArrayList<const KDTreeNode<T> *> order;
    java::ArrayList<int> depths;
    order.add(rootRef);
    depths.add(1);
    int deepest = 1;
    for ( int i = 0; i < order.size(); i++ ) {
        /// BORROW: element of `order`; valid in this function; never deleted here.
        const KDTreeNode<T> *nodeRef = order.get(i);
        integers.add(nodeRef->discriminator());
        const KDTreeNode<T> *const childrenRef[2] = {nodeRef->getLoson(), nodeRef->getHison()};
        for ( int k = 0; k < 2; k++ ) {
            if ( childrenRef[k] == nullptr ) {
                integers.add(-1);
            } else {
                order.add(childrenRef[k]);
                depths.add(depths.get(i) + 1);
                deepest = depths.get(i) + 1 > deepest ? depths.get(i) + 1 : deepest;
                integers.add((int32_t)order.size() - 1);
            }
        }
    }
    if ( deepest > UNBALANCED_STACK_SIZE ) {
        problem = java::String::format(
            "ray casting of a photon map on the device walks unbalanced kd-trees of depth %d at most, this one has %d "
            "(--photon-map-kd-tree-balancing)", UNBALANCED_STACK_SIZE, deepest);
        return false;
    }
    integers.set(7, (int32_t)order.size());
    integers.set(9, (int32_t)numbers.size());
    numberOfPhotons += (int)order.size();
    for ( int i = 0; i < order.size(); i++ ) {
        addPhoton(order.get(i)->getData(), irradiance);
    }
    return true;
}

bool
RpkVulkanPhotonTables::build(const Scene &scene, const PhotonMapRadianceMethod &radianceMethod, const double epsilon) {
    numbers.clear();
    integers.clear();
    materials.clear();
    numberOfPhotons = 0;
    /// BORROW: result of `getGlobalMap`; valid in this function; never deleted here.
    PhotonMap *mapRef = radianceMethod.getGlobalMap();
    if ( mapRef == nullptr ) {
        problem = "ray casting of a photon map on the device needs the global map (--photon-map-global)";
        return false;
    }
    if ( mapRef->getReconstructionPhotons() > ESTIMATE_CAPACITY ) {
        problem = java::String::format(
            "ray casting of a photon map on the device takes at most %d reconstruction photons", ESTIMATE_CAPACITY);
        return false;
    }
    mapRef->prepareReconstruction();
    const PhotonKDTree *kdTreeRef = mapRef->getKdtree();
    const KDTree<IrrPhoton> *irradianceTreeRef = kdTreeRef->getIrradiancePhotons();
    const KDTree<Photon> *photonTreeRef = kdTreeRef->getPhotons();

    // Header, then the faces. The normal query of the precomputed irradiance
    // takes the balanced part only, as PhotonKDTree::normalPhotonQuery
    for ( int i = 0; i < HEADER_INTEGERS; i++ ) {
        integers.add(0);
    }
    integers.set(2, mapRef->isIrradiancePrecomputationEnabled() && irradianceTreeRef != nullptr &&
        irradianceTreeRef->getUnbalancedCount() == 0 ? 1 : 0);
    integers.set(3, mapRef->getReconstructionPhotons());
    numbers.add(mapRef->GetMaxR2());
    numbers.add(static_cast<double>(mapRef->getTotalPaths()));
    const PreparedScene &preparedScene = scene.getSceneQuery()->getPreparedScene();
    const int numberOfFaces = preparedScene.getNumberOfPrimitives();
    for ( int i = 0; i < numberOfFaces; i++ ) {
        const Patch *patch = scene.getFace(preparedScene.getPrimitiveAt(i));
        const PlanarFace &face = patch->getFace();
        /// BORROW: result of `getVertices`; valid in this function; never deleted here.
        RpkVertex *const *verticesRef = patch->getVertices();
        bool vertexNormals = true;
        for ( int k = 0; k < face.getNumberOfVertices(); k++ ) {
            vertexNormals = vertexNormals && verticesRef[k]->normal != nullptr;
        }
        integers.add(materialIndex(patch->getMaterial(), epsilon));
        integers.add(vertexNormals ? 1 : 0);
        for ( int k = 0; k < FACE_VERTICES; k++ ) {
            addVector(k < face.getNumberOfVertices() ? face.getPosition(k) : Vector3Dd(0.0, 0.0, 0.0));
        }
        for ( int k = 0; k < FACE_VERTICES; k++ ) {
            addVector(vertexNormals && k < face.getNumberOfVertices() ? *verticesRef[k]->normal
                : Vector3Dd(0.0, 0.0, 0.0));
        }
        addVector(face.getNormal());
    }

    // The materials: MATERIAL_* of photonRadiance.glsl
    integers.set(5, (int32_t)numbers.size());
    for ( int i = 0; i < materials.size(); i++ ) {
        /// BORROW: element of `materials`; valid in this function; never deleted here.
        const PhongMaterial *materialRef = materials.get(i);
        const ColorRgb diffuseAlbedo = materialRef->scatteredPower(ScatteringComponent::REFLECTION_DIFFUSE, nullptr);
        const ColorRgb glossyAlbedo = materialRef->scatteredPower(
            ScatteringComponent::TRANSMISSION_DIFFUSE | ScatteringComponent::SCATTERING_GLOSSY, nullptr);
        addColor(diffuseAlbedo);
        numbers.add(diffuseAlbedo.average());
        numbers.add(glossyAlbedo.average());
        numbers.add(materialRef->getRefractionIndex());
        addLobe(materialRef->getReflection());
        addLobe(materialRef->getTransmission());
    }

    if ( irradianceTreeRef != nullptr ) {
        addNodes(*irradianceTreeRef, true);
        return addUnbalancedNodes(*irradianceTreeRef, true);
    }
    addNodes(*photonTreeRef, false);
    return addUnbalancedNodes(*photonTreeRef, false);
}

const java::String &
RpkVulkanPhotonTables::getProblem() const {
    return problem;
}

int
RpkVulkanPhotonTables::getRadianceMethod() const {
    return PHOTON_MAP;
}

const java::ArrayList<double> &
RpkVulkanPhotonTables::getNumbers() const {
    return numbers;
}

const java::ArrayList<int32_t> &
RpkVulkanPhotonTables::getIntegers() const {
    return integers;
}

java::String
RpkVulkanPhotonTables::describe() const {
    return java::String::format("%d photons, %ld materials", numberOfPhotons, materials.size());
}
