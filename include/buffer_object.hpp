#pragma once

#include "glad/glad.h"

#include <cstdint>
#include <type_traits>
#include <vector>

template <class T> class BufferObject {
public:
  BufferObject(GLenum buffer_type, const std::vector<T> &data)
      : m_type{buffer_type} {
    glGenBuffers(1, &m_id);
    glBindBuffer(buffer_type, m_id);
    glBufferData(buffer_type, sizeof(T) * data.size(), data.data(),
                 GL_DYNAMIC_DRAW);
  }

  void realloc(const std::vector<T> &data) {
    bind();
    glBufferData(m_type, sizeof(T) * data.size(), data.data(), GL_DYNAMIC_DRAW);
  }

  void update(const std::vector<T> &data) {
    bind();
    glBufferSubData(m_type, 0, sizeof(T) * data.size(), data.data());
  }

  void bind() { glBindBuffer(m_type, m_id); }
  void unbind() { glBindBuffer(m_type, 0); }

private:
  GLenum m_type{};
  uint32_t m_id{};
};
