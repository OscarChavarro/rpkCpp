#ifndef __DOUBLE_LINKED_LIST_NODE__
#define __DOUBLE_LINKED_LIST_NODE__

#include "vsdk/toolkit/common/VSDK.h"

template <class E>
class _DoubleLinkedListNode {
private:
    E data;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; deleted by the list.
    _DoubleLinkedListNode<E>* nextRef;
    /// ARENA: node of the same `_CircularDoubleLinkedList`; deleted by the list.
    _DoubleLinkedListNode<E>* previousRef;
    BOOLEAN head;

public:
    _DoubleLinkedListNode() : nextRef(0), previousRef(0), head(FALSE) {}

    const E &getData() const { return data; }
    E &getData() { return data; }
    void setData(const E &value) { data = value; }
    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; deleted by the list.
    _DoubleLinkedListNode<E> *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; deleted by the list.
    void setNext(_DoubleLinkedListNode<E> *valueRef) { nextRef = valueRef; }
    /// ARENA (return): node of the same `_CircularDoubleLinkedList`; deleted by the list.
    _DoubleLinkedListNode<E> *getPrevious() const { return previousRef; }
    /// ARENA: `valueRef`: node of the same `_CircularDoubleLinkedList`; deleted by the list.
    void setPrevious(_DoubleLinkedListNode<E> *valueRef) { previousRef = valueRef; }
    BOOLEAN isHead() const { return head; }
    void setHead(BOOLEAN value) { head = value; }
};

#endif
