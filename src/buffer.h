#pragma once

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <fmt/base.h>
#include <fmt/format.h>
#include <vector>

struct CircularBuffer {
  std::vector<uint8_t> buffer;
  std::size_t i0 = 0;
  std::size_t i1 = 0;
  std::size_t size = 0;
  std::size_t capacity = 0;

  CircularBuffer(size_t capacity) : capacity(capacity) {
    clear();
    buffer.resize(capacity);
  }

  void clear() {
    i0 = 0;
    i1 = 0;
    size = 0;
  }

  void push(const uint8_t *chunk, size_t len) {
    for (size_t i = 0; i < len; i++) {
      const char &c = chunk[i];
      buffer[i1] = c;

      i1 = (i1 + 1) % capacity;
      ++size;

      if (size >= capacity) {
        i0 = i1;
        size = capacity;
      }
    }
  }

  void erase(size_t nbytes) {
    assert(nbytes <= size);
    size -= nbytes;
    i0 = (i0 + nbytes) % capacity;
  }

  // TODO: maybe delete this?
  uint8_t pop() {
    assert(size > 0);

    uint8_t val = buffer[i0];
    i0 = (i0 + 1) % capacity;
    --size;
    return val;
  }
};

