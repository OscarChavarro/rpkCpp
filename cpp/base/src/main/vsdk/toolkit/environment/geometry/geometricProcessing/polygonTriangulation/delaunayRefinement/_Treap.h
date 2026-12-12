// References:
// [SEID1996] Seidel, R. and Aragon, C. R. "Randomized Search Trees".
//     Algorithmica 16(4/5), 1996, pp. 464-497.

#ifndef CGAL_TREAP_H
#define CGAL_TREAP_H

#include "java/util/Random.h"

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
  struct Node {
    T value;
    int priority;
    Node* parent;
    Node* left;
    Node* right;
  };

  _Treap() : root(nullptr), random(1) {}
  _Treap(const _Treap&) = delete;
  _Treap& operator=(const _Treap&) = delete;

  ~_Treap() { clear(); }

  bool isEmpty() const { return root == nullptr; }

  void clear()
  {
    removeAll(root);
    root = nullptr;
  }

  // The sequence must not be empty.
  Node* first() const { return leftmost(root); }

  // Null for the last node.
  Node* next(Node* node) const
  {
    if(node->right != nullptr)
      return leftmost(node->right);
    while(node->parent != nullptr && node == node->parent->right)
      node = node->parent;
    return node->parent;
  }

  /**
   * Adds a value before the first one for which goesBefore(value, first one) is true, or at the
   * end. It must also be true for all the ones that follow it. It is the search of the leaf
   * position of section [SEID1996].5.2.
   */
  template <class Order>
  Node* add(const T& value, const Order& goesBefore)
  {
    Node* parent = nullptr;
    bool atLeft = false;
    for(Node* node = root; node != nullptr; node = atLeft ? node->left : node->right) {
      parent = node;
      atLeft = goesBefore(value, node->value);
    }
    return addLeaf(value, parent, atLeft);
  }

  /**
   * Adds a value just before the one of the given node. It is the insertion with a handle of
   * section [SEID1996].5.3: when the node already has a left subtree, the leaf position is at the
   * end of the right spine of that subtree.
   */
  Node* addBefore(const T& value, Node* position)
  {
    if(position->left == nullptr)
      return addLeaf(value, position, true);
    Node* previous = position->left;
    while(previous->right != nullptr)
      previous = previous->right;
    return addLeaf(value, previous, false);
  }

  /**
   * Deletion with a handle, from section [SEID1996].5.3: the node does not have to be searched. It
   * is rotated down until it is a leaf, and then it is clipped. At each rotation, the child with
   * the larger priority goes up (section [SEID1996].5.2).
   */
  void remove(Node* node)
  {
    while(node->left != nullptr || node->right != nullptr) {
      if(node->right == nullptr ||
         (node->left != nullptr && node->left->priority > node->right->priority))
        rotateUp(node->left);
      else
        rotateUp(node->right);
    }
    replaceChild(node->parent, node, nullptr);
    delete node;
  }

private:
  static Node* leftmost(Node* node)
  {
    while(node->left != nullptr)
      node = node->left;
    return node;
  }

  static void removeAll(Node* node)
  {
    if(node == nullptr)
      return;
    removeAll(node->left);
    removeAll(node->right);
    delete node;
  }

  /**
   * Second part of an insertion, from sections [SEID1996].2 and [SEID1996].5.2: the new leaf is
   * rotated up while its parent has a smaller priority.
   */
  Node* addLeaf(const T& value, Node* parent, bool atLeft)
  {
    Node* node = new Node{value, random.nextInt(), parent, nullptr, nullptr};
    if(parent == nullptr)
      root = node;
    else if(atLeft)
      parent->left = node;
    else
      parent->right = node;

    while(node->parent != nullptr && node->parent->priority < node->priority)
      rotateUp(node);
    return node;
  }

  void replaceChild(Node* parent, Node* child, Node* replacement)
  {
    if(parent == nullptr)
      root = replacement;
    else if(parent->left == child)
      parent->left = replacement;
    else
      parent->right = replacement;
    if(replacement != nullptr)
      replacement->parent = parent;
  }

  /**
   * Exchanges the levels of a node and its parent, with the same sequence: the rotation of figure
   * [SEID1996].1. The nodes have a pointer to their parent, that the operations with handles need
   * (section [SEID1996].5.3).
   */
  void rotateUp(Node* node)
  {
    Node* parent = node->parent;
    Node* moved = node == parent->left ? node->right : node->left;

    replaceChild(parent->parent, parent, node);
    if(node == parent->left) {
      parent->left = moved;
      node->right = parent;
    }
    else {
      parent->right = moved;
      node->left = parent;
    }
    if(moved != nullptr)
      moved->parent = parent;
    parent->parent = node;
  }

  Node* root;
  java::Random random;
};

#endif // CGAL_TREAP_H
