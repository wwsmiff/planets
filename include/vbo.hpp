#pragma once

#include "glad/glad.h"

#include <cstdint>
#include <vector>

class VertexBufferObject {
public:
  VertexBufferObject(const std::vector<float> &data);
  VertexBufferObject(const float *const data);

  void bind();
  void unbind();

private:
  uint32_t m_id{};
};
