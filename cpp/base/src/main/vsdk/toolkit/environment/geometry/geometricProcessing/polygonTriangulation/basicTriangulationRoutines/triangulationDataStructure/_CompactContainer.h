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
// Author(s)     : Sylvain Pion

#ifndef CGAL_COMPACT_CONTAINER_H
#define CGAL_COMPACT_CONTAINER_H

#include <cstddef>
#include <cstdint>
#include <new>

#include "java/util/ArrayList.txx"

template <class T>
class _CompactContainer;

// Position of an element of a container. It is also the handle of the element,
// valid until the element is erased.
template <class T>
class _CompactContainerIterator
{
public:
  _CompactContainerIterator() : element(nullptr) {}
  explicit _CompactContainerIterator(T* e) : element(e) {}

  // Moves to the next element, or to the end of the container.
  _CompactContainerIterator& operator++()
  {
    typedef _CompactContainer<T> Container;

    while(true) {
      ++element;
      switch(Container::type(element)) {
      case Container::USED:
      case Container::START_END:
        return *this;
      case Container::BLOCK_BOUNDARY:
        element = Container::cleanPointee(element);
        break;
      case Container::FREE:
        break;
      }
    }
  }

  T& operator*() const { return *element; }
  T* operator->() const { return element; }

  // The order is the one in which the places of the elements were used for the
  // first time. It does not depend on their addresses.
  bool operator<(const _CompactContainerIterator& other) const
  {
    if(element == nullptr || other.element == nullptr)
      return element == nullptr && other.element != nullptr;
    return element->getTimeStamp() < other.element->getTimeStamp();
  }

  bool operator==(const _CompactContainerIterator& other) const { return element == other.element; }
  bool operator!=(const _CompactContainerIterator& other) const { return element != other.element; }

  // Can itself be used by the container to store its marks.
  void* forCompactContainer() const { return element; }
  void forCompactContainer(void* p) { element = static_cast<T*>(p); }

private:
  T* element;
};

// Elements that never move, in blocks of increasing size. The places of the
// erased elements are the first ones to be used again.
//
// The elements have a pointer whose last two bits are always zero in the
// elements that are in use, available through forCompactContainer(), and a
// time stamp that belongs to the place: the container gives it when the place
// is used for the first time, and it is the same for all the elements that
// occupy the place. So the time stamps are consecutive numbers from zero.
template <class T>
class _CompactContainer
{
public:
  typedef _CompactContainerIterator<T> iterator;

  // Meaning of the last two bits of the pointer of each place, and of the rest
  // of the pointer.
  enum Type {
    USED = 0,           // the pointer belongs to the element
    BLOCK_BOUNDARY = 1, // next or previous block
    FREE = 2,           // next free place, or null
    START_END = 3       // null
  };

  _CompactContainer() { init(); }
  _CompactContainer(const _CompactContainer&) = delete;
  _CompactContainer& operator=(const _CompactContainer&) = delete;

  ~_CompactContainer() { clear(); }

  iterator begin()
  {
    if(empty())
      return end();
    iterator first(firstItem);
    return ++first;
  }

  iterator end() { return iterator(lastItem); }

  long size() const { return numberOfElements; }
  bool empty() const { return numberOfElements == 0; }

  // Constructs a new element in place.
  template <typename... Args>
  iterator emplace(Args&&... args)
  {
    if(freeList == nullptr)
      allocateNewBlock();

    T* place = freeList;
    freeList = cleanPointee(place);
    const long stamp = place->getTimeStamp();

    new (place) T(static_cast<Args&&>(args)...);
    place->setTimeStamp(stamp == UNUSED_PLACE ? placesUsed++ : stamp);
    ++numberOfElements;
    return iterator(place);
  }

  void erase(iterator position)
  {
    T* place = &*position;
    const long stamp = place->getTimeStamp();
    place->~T();
    place->setTimeStamp(stamp);
    putOnFreeList(place);
    --numberOfElements;
  }

  void clear()
  {
    for(long i = 0; i < blocks.size(); ++i) {
      const Block& block = blocks.get(i);
      for(T* place = block.items + 1; place != block.items + block.size + 1; ++place) {
        if(type(place) == USED)
          place->~T();
      }
      ::operator delete(block.items);
    }
    init();
  }

  static Type type(const T* place)
  {
    return static_cast<Type>(markedPointer(place) & START_END);
  }

  // Pointer stored in a place, without its mark.
  static T* cleanPointee(const T* place)
  {
    return reinterpret_cast<T*>(markedPointer(place) & ~static_cast<std::uintptr_t>(START_END));
  }

private:
  static constexpr long UNUSED_PLACE = -1;
  static constexpr long FIRST_BLOCK_SIZE = 14;
  static constexpr long BLOCK_SIZE_INCREMENT = 16;

  // Block with a place before the first element and another one after the last
  // one, that mark its boundaries and are not included in its size.
  struct Block {
    T* items;
    long size;
  };

  static std::uintptr_t markedPointer(const T* place)
  {
    return reinterpret_cast<std::uintptr_t>(place->forCompactContainer());
  }

  static void setType(T* place, T* pointer, Type type)
  {
    place->forCompactContainer(
      reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(pointer) | type));
  }

  void init()
  {
    blocks.clear();
    blockSize = FIRST_BLOCK_SIZE;
    numberOfElements = 0;
    placesUsed = 0;
    freeList = nullptr;
    firstItem = nullptr;
    lastItem = nullptr;
  }

  void putOnFreeList(T* place)
  {
    setType(place, freeList, FREE);
    freeList = place;
  }

  void allocateNewBlock()
  {
    T* items = static_cast<T*>(::operator new((blockSize + 2) * sizeof(T)));
    blocks.add(Block{items, blockSize});

    if(lastItem == nullptr) {
      firstItem = items;
      setType(firstItem, nullptr, START_END);
    }
    else {
      setType(lastItem, items, BLOCK_BOUNDARY);
      setType(items, lastItem, BLOCK_BOUNDARY);
    }
    lastItem = items + blockSize + 1;
    setType(lastItem, nullptr, START_END);

    // In reverse order, so that the order of insertion is the one of iteration.
    for(long i = blockSize; i >= 1; --i) {
      items[i].setTimeStamp(UNUSED_PLACE);
      putOnFreeList(items + i);
    }
    blockSize += BLOCK_SIZE_INCREMENT;
  }

  java::ArrayList<Block> blocks;
  long blockSize;
  long numberOfElements;
  long placesUsed;
  T* freeList;
  T* firstItem;
  T* lastItem;
};

#endif // CGAL_COMPACT_CONTAINER_H
