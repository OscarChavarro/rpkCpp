#ifndef __BINARY_TREE_NODE__
#define __BINARY_TREE_NODE__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"

/**
@param <T>
*/
template <class T>
class BinaryTreeNode
{
private:
    T data;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes deletes
    /// them; never deleted here.
    BinaryTreeNode<T>* siblingRef;
    /// ARENA: node of the same tree; the tree has no owner class: whoever creates the nodes deletes
    /// them; never deleted here.
    BinaryTreeNode<T>* childRef;

public:
    explicit BinaryTreeNode(T data) : data(data), siblingRef(NULL), childRef(NULL) {}

    /// ARENA (return): node of the same tree; whoever creates the nodes deletes them; never deleted
    /// here.
    BinaryTreeNode<T>* getSibling() { return siblingRef; }
    /// ARENA: `sRef`: node of the same tree; whoever creates the nodes deletes them; never deleted
    /// here.
    void setSibling(BinaryTreeNode<T>* sRef) { siblingRef = sRef; }

    /// ARENA (return): node of the same tree; whoever creates the nodes deletes them; never deleted
    /// here.
    BinaryTreeNode<T>* getChild() { return childRef; }
    /// ARENA: `cRef`: node of the same tree; whoever creates the nodes deletes them; never deleted
    /// here.
    void setChild(BinaryTreeNode<T>* cRef) { childRef = cRef; }

    T getData() { return data; }
    void setData(T d) { data = d; }
};

#endif
