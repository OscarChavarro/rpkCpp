#ifndef __CIRCULAR_DOUBLE_LINKED_LIST__
#define __CIRCULAR_DOUBLE_LINKED_LIST__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_DoubleLinkedListNode.h"
template <class E>
class _CircularDoubleLinkedList {
private:
    /// OWN: the ring of nodes; each one is deleted in `remove`, also called by the destructor.
    _DoubleLinkedListNode<E>* head;
    int currentSize;

public:
    _CircularDoubleLinkedList() : head(0), currentSize(0) {}

    ~_CircularDoubleLinkedList() {
        while (currentSize > 0) remove(0);
    }

    int size() const { return currentSize; }

    void add(const E& data) {
        /// OWN: handed to the ring of this list; deleted in `remove`, also called by the
        /// destructor.
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (head == 0) {
            newNode->setPrevious(newNode);
            newNode->setNext(newNode);
            newNode->setHead(TRUE);
            head = newNode;
            currentSize = 1;
        }
        else {
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            head->getPrevious()->setNext(newNode);
            head->setPrevious(newNode);
            ++currentSize;
        }
    }

    void add(int ind, const E& data) {
        if (head == 0 || ind >= currentSize) { add(data); return; }
        /// OWN: handed to the ring of this list; deleted in `remove`, also called by the
        /// destructor.
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (ind == 0) {
            head->getPrevious()->setNext(newNode);
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            newNode->setHead(TRUE);
            head->setHead(FALSE);
            head->setPrevious(newNode);
            head = newNode;
            ++currentSize;
            return;
        }
        /// ARENA: node of this list; deleted in `remove`, also called by the destructor.
        _DoubleLinkedListNode<E>* iteratorRef = head;
        for (int i = 0; i < ind; ++i) iteratorRef = iteratorRef->getNext();
        iteratorRef->getPrevious()->setNext(newNode);
        newNode->setPrevious(iteratorRef->getPrevious());
        newNode->setNext(iteratorRef);
        iteratorRef->setPrevious(newNode);
        ++currentSize;
    }

    void remove(int ind) {
        if (ind >= currentSize) {
            Logger::reportMessage("_CircularDoubleLinkedList", Logger::FATAL_ERROR,
                "remove", "Circ double linked list error: index out of bounds for remove operation.");
            return;
        }
        if (currentSize == 1) {
            delete head;
            head = 0;
            currentSize = 0;
            return;
        }
        /// OWN: node taken out of the ring; deleted here.
        _DoubleLinkedListNode<E>* target;
        if (ind == 0) {
            target = head;
            head->getPrevious()->setNext(head->getNext());
            head->getNext()->setPrevious(head->getPrevious());
            head = head->getNext();
            head->setHead(TRUE);
        }
        else {
            target = head;
            for (int i = 0; i < ind; ++i) target = target->getNext();
            target->getPrevious()->setNext(target->getNext());
            target->getNext()->setPrevious(target->getPrevious());
        }
        delete target;
        --currentSize;
    }

    /// ARENA: `nodeRef`: node of this list; deleted in `remove`, also called by the destructor.
    /// ARENA (return): node of this list; deleted in `remove`, also called by the destructor.
    _DoubleLinkedListNode<E>* insertBefore(const E& data, _DoubleLinkedListNode<E>* nodeRef) {
        if (((nodeRef->isHead()) && nodeRef != head) || head == 0) {
            Logger::reportMessage("_CircularDoubleLinkedList", Logger::FATAL_ERROR,
                "insertBefore", "Circ double linked list error: node not in this list.");
            return 0;
        }
        /// OWN: handed to the ring of this list; deleted in `remove`, also called by the
        /// destructor.
        _DoubleLinkedListNode<E>* newNode = new _DoubleLinkedListNode<E>();
        newNode->setData(data);
        if (nodeRef == head) {
            head->getPrevious()->setNext(newNode);
            newNode->setHead(TRUE);
            newNode->setPrevious(head->getPrevious());
            newNode->setNext(head);
            head->setHead(FALSE);
            head->setPrevious(newNode);
            head = newNode;
        }
        else {
            nodeRef->getPrevious()->setNext(newNode);
            newNode->setPrevious(nodeRef->getPrevious());
            newNode->setNext(nodeRef);
            nodeRef->setPrevious(newNode);
        }
        ++currentSize;
        return newNode;
    }

    /// ARENA (return): node of this list; deleted in `remove`, also called by the destructor.
    _DoubleLinkedListNode<E>* getHead() const { return head; }
private:
    // Not copyable: declared and not defined
    _CircularDoubleLinkedList(const _CircularDoubleLinkedList&);
    _CircularDoubleLinkedList& operator=(const _CircularDoubleLinkedList&);
};

#endif
