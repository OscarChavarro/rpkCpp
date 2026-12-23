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
public:
  T value;
  int priority;
  _TreapNode<T>* parent;
  _TreapNode<T>* left;
  _TreapNode<T>* right;

  _TreapNode(const T& v, int p, _TreapNode<T>* parentNode)
    : value(v), priority(p), parent(parentNode), left(NULL), right(NULL) {}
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
  _TreapNode<T>* first() const { return leftmost(root); }

  // Null for the last node.
  _TreapNode<T>* next(_TreapNode<T>* node) const
  {
    if(node->right != NULL)
      return leftmost(node->right);
    while(node->parent != NULL && node == node->parent->right)
      node = node->parent;
    return node->parent;
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  _TreapNode<T>* add(const T& value, const _TreapOrder<T>& order)
  {
    _TreapNode<T>* parent = NULL;
    BOOLEAN atLeft = FALSE;
    for(_TreapNode<T>* node = root; node != NULL; node = atLeft ? node->left : node->right) {
      parent = node;
      atLeft = order.goesBefore(value, node->value);
    }
    return addLeaf(value, parent, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  _TreapNode<T>* addBefore(const T& value, _TreapNode<T>* position)
  {
    if(position->left == NULL)
      return addLeaf(value, position, TRUE);
    _TreapNode<T>* previous = position->left;
    while(previous->right != NULL)
      previous = previous->right;
    return addLeaf(value, previous, FALSE);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
  void remove(_TreapNode<T>* node)
  {
    while(node->left != NULL || node->right != NULL) {
      if(node->right == NULL ||
         (node->left != NULL && node->left->priority > node->right->priority))
        rotateUp(node->left);
      else
        rotateUp(node->right);
    }
    replaceChild(node->parent, node, NULL);
    delete node;
  }

private:
  _Treap(const _Treap<T>&);
  _Treap<T>& operator=(const _Treap<T>&);

  static _TreapNode<T>* leftmost(_TreapNode<T>* node)
  {
    while(node->left != NULL)
      node = node->left;
    return node;
  }

  static void removeAll(_TreapNode<T>* node)
  {
    if(node == NULL)
      return;
    removeAll(node->left);
    removeAll(node->right);
    delete node;
  }

  /**
   * Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
   * rotated up while its parent has a smaller priority.
   */
  _TreapNode<T>* addLeaf(const T& value, _TreapNode<T>* parent, BOOLEAN atLeft)
  {
    _TreapNode<T>* node = new _TreapNode<T>(value, random.nextInt(), parent);
    if(parent == NULL)
      root = node;
    else if(atLeft)
      parent->left = node;
    else
      parent->right = node;

    while(node->parent != NULL && node->parent->priority < node->priority)
      rotateUp(node);
    return node;
  }

  void replaceChild(_TreapNode<T>* parent, _TreapNode<T>* child, _TreapNode<T>* replacement)
  {
    if(parent == NULL)
      root = replacement;
    else if(parent->left == child)
      parent->left = replacement;
    else
      parent->right = replacement;
    if(replacement != NULL)
      replacement->parent = parent;
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  void rotateUp(_TreapNode<T>* node)
  {
    _TreapNode<T>* parent = node->parent;
    _TreapNode<T>* moved = node == parent->left ? node->right : node->left;

    replaceChild(parent->parent, parent, node);
    if(node == parent->left) {
      parent->left = moved;
      node->right = parent;
    }
    else {
      parent->right = moved;
      node->left = parent;
    }
    if(moved != NULL)
      moved->parent = parent;
    parent->parent = node;
  }

  _TreapNode<T>* root;
  Random random;
};

#endif // CGAL_TREAP_H
