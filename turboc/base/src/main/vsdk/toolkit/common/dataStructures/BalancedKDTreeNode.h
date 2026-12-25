#ifndef BALANCED_K_D_TREE_NODE__
#define BALANCED_K_D_TREE_NODE__

#include "vsdk/toolkit/common/dataStructures/KDTreeNode.h"

template<typename T>
class BalancedKDTreeNode {
  private:
    /// BORROW: element of `KDTree::ownedData`, or of the caller when the tree does not copy its
    /// data; must outlive the tree; never deleted here.
    T *dataRef;
    int flags;

  public:
    void copy(const KDTreeNode<T> &node) { dataRef = node.getData(); flags = node.getFlags(); }
    int discriminator() const { return flags & 0xF; }
    void setDiscriminator(int discriminator) { flags = (flags & 0xFFF0) | discriminator; }

    /// BORROW (return): data of the tree, or of the caller when `copyData` is false; never deleted
    /// by the caller.
    T *getData() const { return dataRef; }
    /// BORROW: `valueRef`: element of `KDTree::ownedData`, or of the caller when the tree does not
    /// copy its data; must outlive the node; never deleted here.
    void setData(T *valueRef) { dataRef = valueRef; }
    int getFlags() const { return flags; }
    void setFlags(int value) { flags = value; }
};

#endif
