#ifndef __PHOTON_KD_TREE__
#define __PHOTON_KD_TREE__

#include "vsdk/toolkit/common/dataStructures/KDTree.h"
#include "vsdk/toolkit/raycasting/photonMap/IrrPhoton.h"
#include "vsdk/toolkit/raycasting/photonMap/NormalQuery.h"

class PhotonKDTree final {
  private:
    KDTree<Photon> *photons;
    KDTree<IrrPhoton> *irradiancePhotons;
    IrrPhoton **irradianceResults;
    int resultCapacity;

    static double sqrDistance3D(const Vector3Dd &a, const Vector3Dd &b);
    void normalQueryRec(int index, NormalQuery &query);

    // Not copyable: declared, not defined
    PhotonKDTree(const PhotonKDTree &);
    PhotonKDTree &operator=(const PhotonKDTree &);

  public:
    explicit PhotonKDTree(bool irradiance);
    ~PhotonKDTree();

    void addPoint(Photon *photon, short flags);
    void addPoint(IrrPhoton *photon, short flags);
    void balance();
    int query(const Vector3Dd &position, int count, Photon **results, double *distances,
              double maximumDistance, short excludeFlags = 0);
    IrrPhoton *normalPhotonQuery(const Vector3Dd *position, const Vector3Dd *normal,
                                 double threshold, double maxR2);
    template<typename Visitor>
    void iterateIrradiance(Visitor &visitor);

    /// BORROW: result: attribute `photons`, null in an irradiance tree; valid while this tree
    /// lives; never deleted by the caller.
    const KDTree<Photon> *getPhotons() const;
    /// BORROW: result: attribute `irradiancePhotons`, null in a plain tree; valid while this tree
    /// lives; never deleted by the caller.
    const KDTree<IrrPhoton> *getIrradiancePhotons() const;
};

inline const KDTree<Photon> *
PhotonKDTree::getPhotons() const {
    return photons;
}

inline const KDTree<IrrPhoton> *
PhotonKDTree::getIrradiancePhotons() const {
    return irradiancePhotons;
}

template<typename Visitor>
inline void
PhotonKDTree::iterateIrradiance(Visitor &visitor) {
    irradiancePhotons->iterateNodes(visitor);
}

#endif
