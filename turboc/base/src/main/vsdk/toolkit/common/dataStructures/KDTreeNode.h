#ifndef K_D_TREE_NODE__
#define K_D_TREE_NODE__

template<typename T>
class KDTreeNode {
  private:
    /// ARENA: node of the same `KDTree`; deleted with the tree in `KDTree::deleteNodes`.
    KDTreeNode<T> *losonRef;
    /// ARENA: node of the same `KDTree`; deleted with the tree in `KDTree::deleteNodes`.
    KDTreeNode<T> *hisonRef;
    int rawFlags;
    /// BORROW: element of `KDTree::ownedData`, or of the caller when the tree does not copy its
    /// data; must outlive the tree; never deleted here.
    T *dataRef;

  public:
    /// BORROW: `minDepthRef`, `maxDepthRef`: value of the caller to update; valid during the call;
    /// never deleted here.
    void findMinMaxDepth(int depth, int *minDepthRef, int *maxDepthRef) const;
    int discriminator() const { return rawFlags & 0xF; }
    void setDiscriminator(int discriminator) { rawFlags = (rawFlags & 0xFFF0) | discriminator; }
    int getFlags() const { return rawFlags & 0xFFF0; }

    int getRawFlags() const { return rawFlags; }
    void setRawFlags(int value) { rawFlags = value; }
    /// ARENA (return): node of the same `KDTree`, or null; deleted with the tree in
    /// `KDTree::deleteNodes`.
    KDTreeNode<T> *getLoson() const { return losonRef; }
    /// ARENA: `valueRef`: node of the same `KDTree`, or null; deleted with the tree in
    /// `KDTree::deleteNodes`.
    void setLoson(KDTreeNode<T> *valueRef) { losonRef = valueRef; }
    /// ARENA (return): node of the same `KDTree`, or null; deleted with the tree in
    /// `KDTree::deleteNodes`.
    KDTreeNode<T> *getHison() const { return hisonRef; }
    /// ARENA: `valueRef`: node of the same `KDTree`, or null; deleted with the tree in
    /// `KDTree::deleteNodes`.
    void setHison(KDTreeNode<T> *valueRef) { hisonRef = valueRef; }
    /// BORROW (return): data of the tree, or of the caller when `copyData` is false; never deleted
    /// by the caller.
    T *getData() const { return dataRef; }
    /// BORROW: `valueRef`: element of `KDTree::ownedData`, or of the caller when the tree does not
    /// copy its data; must outlive the node; never deleted here.
    void setData(T *valueRef) { dataRef = valueRef; }
};

#endif
