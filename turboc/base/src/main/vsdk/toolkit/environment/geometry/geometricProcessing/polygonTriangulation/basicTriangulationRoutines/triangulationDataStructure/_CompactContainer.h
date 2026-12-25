// Copyright (c) 2003,2004,2007-2010  INRIA Sophia-Antipolis (France).
// Copyright (c) 2014  GeometryFactory Sarl (France)
// All rights reserved.
//
// This file is part of CGAL (www.cgal.org)
//
// $URL$
// $Id$
// SPDX-License-Identifier: LGPL-3.0-or-later OR LicenseRef-Commercial
//

#ifndef CGAL_COMPACT_CONTAINER_H
#define CGAL_COMPACT_CONTAINER_H

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"

// Meaning of the mark and of the pointer of each place of a container.
//
// C++ port note: in cpp it is an enumeration of the container, and the mark is
// in the last two bits of the pointer. Here the elements have it on their own,
// as the addresses of DOS do not need to be multiples of four, and it is not
// nested in the template, that is too much for the legacy compilers.
enum _CompactContainerMark {
  USED_PLACE = 0,     // the pointer belongs to the element
  BLOCK_BOUNDARY = 1, // next or previous block
  FREE_PLACE = 2,     // next free place, or null
  START_END = 3       // null
};

// Position of an element of a container. The handle of the element is the
// pointer to which it is converted, valid until the element is erased.
//
// C++ port note: in cpp the iterators are also the handles. They are pointers
// here because the elements have handles of types that are not complete yet.
template <class T>
class _CompactContainerIterator
{
public:
  _CompactContainerIterator() : elementRef(NULL) {}
  /// ARENA: `eRef`: place of a block of the `_CompactContainer`; valid until the element is erased.
  explicit _CompactContainerIterator(T* eRef) : elementRef(eRef) {}

  // Moves to the next element, or to the end of the container.
  _CompactContainerIterator& operator++()
  {
    while(TRUE) {
      ++elementRef;
      switch(elementRef->getContainerMark()) {
      case USED_PLACE:
      case START_END:
        return *this;
      case BLOCK_BOUNDARY:
        elementRef = (T*)elementRef->forCompactContainer();
        break;
      default: // FREE_PLACE
        break;
      }
    }
  }

  T& operator*() const { return *elementRef; }
  /// ARENA (return): place of a block of the `_CompactContainer`; valid until the element is
  /// erased.
  T* operator->() const { return elementRef; }
  /// BORROW (return): attribute `elementRef`; never deleted by the caller.
  operator T*() const { return elementRef; }

  BOOLEAN operator==(const _CompactContainerIterator& other) const { return elementRef == other.elementRef; }
  BOOLEAN operator!=(const _CompactContainerIterator& other) const { return elementRef != other.elementRef; }

private:
  /// ARENA: place of a block of the `_CompactContainer`; valid until the element is erased.
  T* elementRef;
};

// Order of two handles: the one in which the places of the elements were used
// for the first time. It does not depend on their addresses.
//
// C++ port note: a function, as the handles are pointers.
/// BORROW: `elementRef`, `otherRef`: valid during the call; never deleted here.
template <class T>
BOOLEAN isHandleLess(T* elementRef, T* otherRef)
{
  if(elementRef == NULL || otherRef == NULL)
    return elementRef == NULL && otherRef != NULL;
  return elementRef->getTimeStamp() < otherRef->getTimeStamp();
}

// Block with a place before the first element and another one after the last
// one, that mark its boundaries and are not included in its size.
//
// C++ port note: it is not nested in the container, as legacy compilers do not
// take a class nested in a template as an argument of another one.
template <class T>
class _CompactContainerBlock
{
private:
  /// OWN: memory of the block; released in `_CompactContainer::clear`, also called by the
  /// destructor.
  T* items;
  long size;

public:
  // Only used by ArrayList
  _CompactContainerBlock() : items(NULL), size(0) {}
  /// BORROW: `iRef`: kept in attribute `items` (see its owner); never deleted here.
  _CompactContainerBlock(T* iRef, long s) : items(iRef), size(s) {}

  /// BORROW (return): attribute `items`; deleted only by `_CompactContainer::clear`.
  T* getItems() const { return items; }

  BOOLEAN operator==(const _CompactContainerBlock& other) const { return items == other.items; }
};

// C++ port note: see newArrayListStorage in ArrayList.txx.
/// OWN (return): new object; the caller deletes it.
template <class T>
T* newCompactContainerStorage(T*, long count)
{
  return new T[count];
}

// Elements that never move, in blocks of increasing size. The places of the
// erased elements are the first ones to be used again.
//
// The elements have a pointer, available through forCompactContainer(), that
// belongs to the container in the places that are not in use, a mark that
// tells them apart, and a time stamp that belongs to the place: the container
// gives it when the place is used for the first time, and it is the same for
// all the elements that occupy the place. So the time stamps are consecutive
// numbers from zero.
//
// C++ port note: the blocks are arrays of elements, which are assigned and not
// constructed in place. They do not own anything, so an erased element does not
// need to be destroyed before its place is used again.
template <class T>
class _CompactContainer
{
public:
  _CompactContainer() { init(); }

  ~_CompactContainer() { clear(); }

  _CompactContainerIterator<T> begin()
  {
    if(empty())
      return end();
    _CompactContainerIterator<T> first(firstItemRef);
    ++first;
    return first;
  }

  _CompactContainerIterator<T> end() { return _CompactContainerIterator<T>(lastItemRef); }

  long size() const { return numberOfElements; }
  BOOLEAN empty() const { return numberOfElements == 0; }

  // Stores a copy of a new element in a place.
  _CompactContainerIterator<T> emplace(const T& element)
  {
    if(freeListRef == NULL)
      allocateNewBlock();

    /// BORROW: `freeListRef`; valid in this function; never deleted here.
    T* placeRef = freeListRef;
    freeListRef = (T*)placeRef->forCompactContainer();
    const long stamp = placeRef->getTimeStamp();

    *placeRef = element;
    placeRef->setContainerMark(USED_PLACE);
    placeRef->setTimeStamp(stamp == UNUSED_PLACE ? placesUsed++ : stamp);
    ++numberOfElements;
    return _CompactContainerIterator<T>(placeRef);
  }

  void erase(_CompactContainerIterator<T> position)
  {
    putOnFreeList(&*position);
    --numberOfElements;
  }

  void clear()
  {
    for(long i = 0; i < blocks.size(); ++i) {
      delete[] blocks.get(i).getItems();
    }
    init();
  }

private:
  enum {
    UNUSED_PLACE = -1,
    FIRST_BLOCK_SIZE = 14,
    BLOCK_SIZE_INCREMENT = 16
  };

  _CompactContainer(const _CompactContainer&);
  _CompactContainer& operator=(const _CompactContainer&);

  /// BORROW: `placeRef`, `pointerRef`: valid during the call; never deleted here.
  static void setType(T* placeRef, T* pointerRef, int mark)
  {
    placeRef->forCompactContainer(pointerRef);
    placeRef->setContainerMark(mark);
  }

  void init()
  {
    blocks.clear();
    blockSize = FIRST_BLOCK_SIZE;
    numberOfElements = 0;
    placesUsed = 0;
    freeListRef = NULL;
    firstItemRef = NULL;
    lastItemRef = NULL;
  }

  /// ARENA: `placeRef`: place of a block of this container; released in `_CompactContainer::clear`.
  void putOnFreeList(T* placeRef)
  {
    setType(placeRef, freeListRef, FREE_PLACE);
    freeListRef = placeRef;
  }

  void allocateNewBlock()
  {
    /// BORROW: result of `operator new`; valid in this function; never deleted here.
    T* itemsRef = newCompactContainerStorage((T*)NULL, blockSize + 2);
    blocks.add(_CompactContainerBlock<T>(itemsRef, blockSize));

    if(lastItemRef == NULL) {
      firstItemRef = itemsRef;
      setType(firstItemRef, NULL, START_END);
    }
    else {
      setType(lastItemRef, itemsRef, BLOCK_BOUNDARY);
      setType(itemsRef, lastItemRef, BLOCK_BOUNDARY);
    }
    lastItemRef = itemsRef + blockSize + 1;
    setType(lastItemRef, NULL, START_END);

    // In reverse order, so that the order of insertion is the one of iteration.
    for(long i = blockSize; i >= 1; --i) {
      itemsRef[i].setTimeStamp(UNUSED_PLACE);
      putOnFreeList(itemsRef + i);
    }
    blockSize += BLOCK_SIZE_INCREMENT;
  }

  ArrayList<_CompactContainerBlock<T> > blocks;
  long blockSize;
  long numberOfElements;
  long placesUsed;
  /// ARENA: first free place of the blocks, null when there is none; released with its block.
  T* freeListRef;
  /// ARENA: first place of the first block; released with its block.
  T* firstItemRef;
  /// ARENA: last place of the last block; released with its block.
  T* lastItemRef;
};

#endif // CGAL_COMPACT_CONTAINER_H
