#include "vbo.hpp"

VertexBufferObject::VertexBufferObject(const std::vector<float> &data) {
  glGenBuffers(1, &m_id);
  glBindBuffer(GL_ARRAY_BUFFER, m_id);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * data.size(), data.data(),
               GL_STATIC_DRAW);
}

void VertexBufferObject::bind() { glBindBuffer(GL_ARRAY_BUFFER, m_id); }

void VertexBufferObject::unbind() { glBindBuffer(GL_ARRAY_BUFFER, 0); }
