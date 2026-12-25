// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

#ifndef CGAL_TREAP_H
#define CGAL_TREAP_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Random.h"

// Node of a _Treap.
//
// C++ port note: it is not nested in the tree, as the legacy compilers do not
// find the classes that are inside of a template.
template <class T>
class _TreapNode {
private:
  T value;
  int priority;
  /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T>* parentRef;
  /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T>* leftRef;
  /// ARENA: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T>* rightRef;

public:
  /// ARENA: `parentNodeRef`: node of the same treap; deleted in `_Treap::remove` or
  /// `_Treap::clear`.
  _TreapNode(const T& v, int p, _TreapNode<T>* parentNodeRef)
    : value(v), priority(p), parentRef(parentNodeRef), leftRef(NULL), rightRef(NULL) {}

  const T &getValue() const { return value; }
  void setValue(const T &value) { this->value = value; }
  int getPriority() const { return priority; }
  void setPriority(int value) { priority = value; }
  /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T> *getParent() const { return parentRef; }
  /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  void setParent(_TreapNode<T> *valueRef) { parentRef = valueRef; }
  /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T> *getLeft() const { return leftRef; }
  /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  void setLeft(_TreapNode<T> *valueRef) { leftRef = valueRef; }
  /// ARENA (return): node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  _TreapNode<T> *getRight() const { return rightRef; }
  /// ARENA: `valueRef`: node of the same treap; deleted in `_Treap::remove` or `_Treap::clear`.
  void setRight(_TreapNode<T> *valueRef) { rightRef = valueRef; }
};

// Order that gives the place of a value when it is added to a _Treap.
//
// C++ port note: in cpp it is a parameter of the method of the tree.
template <class T>
class _TreapOrder {
public:
  virtual ~_TreapOrder() {}

  virtual BOOLEAN goesBefore(const T& a, const T& b) const = 0;
};

/**
 * Sequence of values in a binary tree, in which values can be added and removed anywhere in
 * logarithmic time.
 *
 * It is the randomized search tree of section [SEID1996].3: a treap whose priorities are random.
 * From section [SEID1996].2, a treap is a binary tree that is in order with respect to its keys,
 * and where no node has a lower priority than its children. The priorities only have an effect on
 * the shape of the tree, not on the sequence. The expected times are the ones of theorem 3.1 of
 * section [SEID1996].3: O(log n) to add a value, and O(1) when its place is known, or to remove a
 * node.
 *
 * With respect to the article, the nodes do not have a key: their order is given when they are
 * added.
 */
template <class T>
class _Treap
{
public:
  _Treap() : root(NULL), random(1) {}

  ~_Treap() { clear(); }

  BOOLEAN isEmpty() const { return root == NULL; }

  void clear()
  {
    removeAll(root);
    root = NULL;
  }

  // The sequence must not be empty.
  /// ARENA (return): node of this treap, null when there is none; deleted in `remove` or `clear`.
  _TreapNode<T>* first() const { return leftmost(root); }

  // Null for the last node.
  /// BORROW: `nodeRef`: valid during the call; never deleted here.
  /// ARENA (return): node of this treap, null when there is none; deleted in `remove` or `clear`.
  _TreapNode<T>* next(_TreapNode<T>* nodeRef) const
  {
    if(nodeRef->getRight() != NULL)
      return leftmost(nodeRef->getRight());
    while(nodeRef->getParent() != NULL && nodeRef == nodeRef->getParent()->getRight())
      nodeRef = nodeRef->getParent();
    return nodeRef->getParent();
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  _TreapNode<T>* add(const T& value, const _TreapOrder<T>& order)
  {
    /// BORROW: `nodeRef`; valid in this function; never deleted here.
    _TreapNode<T>* parentRef = NULL;
    BOOLEAN atLeft = FALSE;
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    for(_TreapNode<T>* nodeRef = root; nodeRef != NULL; nodeRef = atLeft ? nodeRef->getLeft() : nodeRef->getRight()) {
      parentRef = nodeRef;
      atLeft = order.goesBefore(value, nodeRef->getValue());
    }
    return addLeaf(value, parentRef, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  /// ARENA: `positionRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  _TreapNode<T>* addBefore(const T& value, _TreapNode<T>* positionRef)
  {
    if(positionRef->getLeft() == NULL)
      return addLeaf(value, positionRef, TRUE);
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    _TreapNode<T>* previousRef = positionRef->getLeft();
    while(previousRef->getRight() != NULL)
      previousRef = previousRef->getRight();
    return addLeaf(value, previousRef, FALSE);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
  /// OWN: `node`: deleted by the callee.
  void remove(_TreapNode<T>* node)
  {
    while(node->getLeft() != NULL || node->getRight() != NULL) {
      if(node->getRight() == NULL ||
         (node->getLeft() != NULL && node->getLeft()->getPriority() > node->getRight()->getPriority()))
        rotateUp(node->getLeft());
      else
        rotateUp(node->getRight());
    }
    replaceChild(node->getParent(), node, NULL);
    delete node;
  }

private:
  _Treap(const _Treap<T>&);
  _Treap<T>& operator=(const _Treap<T>&);

  /// ARENA: `nodeRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  static _TreapNode<T>* leftmost(_TreapNode<T>* nodeRef)
  {
    while(nodeRef->getLeft() != NULL)
      nodeRef = nodeRef->getLeft();
    return nodeRef;
  }

  /// OWN: `node`: deleted by the callee.
  static void removeAll(_TreapNode<T>* node)
  {
    if(node == NULL)
      return;
    removeAll(node->getLeft());
    removeAll(node->getRight());
    delete node;
  }

  /**
   * Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
   * rotated up while its parent has a smaller priority.
   */
  /// ARENA: `parentRef`: node of this treap; deleted in `remove` or `clear`.
  /// ARENA (return): node of this treap; deleted in `remove` or `clear`.
  _TreapNode<T>* addLeaf(const T& value, _TreapNode<T>* parentRef, BOOLEAN atLeft)
  {
    /// OWN: linked to the tree of this treap; deleted in `remove` or `clear`.
    _TreapNode<T>* node = new _TreapNode<T>(value, random.nextInt(), parentRef);
    if(parentRef == NULL)
      root = node;
    else if(atLeft)
      parentRef->setLeft(node);
    else
      parentRef->setRight(node);

    while(node->getParent() != NULL && node->getParent()->getPriority() < node->getPriority())
      rotateUp(node);
    return node;
  }

  /// ARENA: `parentRef`, `replacementRef`: node of this treap; deleted in `remove` or `clear`.
  /// BORROW: `childRef`: valid during the call; never deleted here.
  void replaceChild(_TreapNode<T>* parentRef, _TreapNode<T>* childRef, _TreapNode<T>* replacementRef)
  {
    if(parentRef == NULL)
      root = replacementRef;
    else if(parentRef->getLeft() == childRef)
      parentRef->setLeft(replacementRef);
    else
      parentRef->setRight(replacementRef);
    if(replacementRef != NULL)
      replacementRef->setParent(parentRef);
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  /// ARENA: `nodeRef`: node of this treap; deleted in `remove` or `clear`.
  void rotateUp(_TreapNode<T>* nodeRef)
  {
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    _TreapNode<T>* parentRef = nodeRef->getParent();
    /// ARENA: node of this treap; deleted in `remove` or `clear`.
    _TreapNode<T>* movedRef = nodeRef == parentRef->getLeft() ? nodeRef->getRight() : nodeRef->getLeft();

    replaceChild(parentRef->getParent(), parentRef, nodeRef);
    if(nodeRef == parentRef->getLeft()) {
      parentRef->setLeft(movedRef);
      nodeRef->setRight(parentRef);
    }
    else {
      parentRef->setRight(movedRef);
      nodeRef->setLeft(parentRef);
    }
    if(movedRef != NULL)
      movedRef->setParent(parentRef);
    parentRef->setParent(nodeRef);
  }

  /// OWN: root of the tree; every node is deleted in `remove` or `clear`, also called by the
  /// destructor.
  _TreapNode<T>* root;
  Random random;
};

#endif // CGAL_TREAP_H
