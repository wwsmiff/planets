#pragma once

#include <cstdint>
#include <filesystem>
#include <string>

#include "glad/glad.h"
#include "glm/ext/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/mat4x4.hpp"
#include "glm/vec3.hpp"

class ShaderProgram {
public:
  ShaderProgram();
  void load(GLenum type, const std::filesystem::path &path);
  void link();
  void use();

  void set_mat4x4(const std::string &name, const glm::mat4x4 &matrix);
  void set_vec3(const std::string &name, const glm::vec3 &vec);

private:
  int32_t m_vertex_shader{};
  int32_t m_fragment_shader{};
  uint32_t m_shader_program{};
};
