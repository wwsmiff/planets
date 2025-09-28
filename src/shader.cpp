#include "shader.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

ShaderProgram::ShaderProgram()
    : m_shader_program{glCreateProgram()}, m_vertex_shader{-1},
      m_fragment_shader{-1} {}

void ShaderProgram::load(GLenum type, const std::filesystem::path &path) {
  if (!std::filesystem::exists(path)) {
    std::cerr << "Failed to open " << path << std::endl;
  }
  std::ifstream shader_source_file{path};
  std::stringstream shader_source_buffer{};
  shader_source_buffer << shader_source_file.rdbuf();
  std::string source = shader_source_buffer.str();
  shader_source_file.close();
  uint32_t id{};
  if (type == GL_VERTEX_SHADER) {
    m_vertex_shader = glCreateShader(type);
    id = static_cast<uint32_t>(m_vertex_shader);
  } else if (type == GL_FRAGMENT_SHADER) {
    m_fragment_shader = glCreateShader(type);
    id = static_cast<uint32_t>(m_fragment_shader);
  }
  const char *shader_source_c_str = source.c_str();
  glShaderSource(id, 1, &shader_source_c_str, nullptr);
  glCompileShader(id);
  int status{};
  char buffer[1024]{};

  glGetShaderiv(id, GL_COMPILE_STATUS, &status);

  if (status == 0) {
    glGetShaderInfoLog(id, 1024, nullptr, buffer);
    if (type == GL_VERTEX_SHADER) {
      std::cerr << "Failed to compile vertex shader: ";
    } else if (type == GL_FRAGMENT_SHADER) {
      std::cerr << "Failed to compile fragment shader: ";
    }

    std::cerr << buffer << std::endl;
  }

  glAttachShader(this->m_shader_program, id);
}

void ShaderProgram::link() {
  if (m_vertex_shader == -1 || m_fragment_shader == -1) {
    throw std::runtime_error(
        "Linking requires both vertex and fragment shaders.");
  }

  glLinkProgram(m_shader_program);
  glDeleteShader(m_vertex_shader);
  glDeleteShader(m_fragment_shader);
}

void ShaderProgram::use() { glUseProgram(m_shader_program); }

void ShaderProgram::set_mat4x4(const std::string &name,
                               const glm::mat4x4 &matrix) {
  glUniformMatrix4fv(glGetUniformLocation(m_shader_program, name.c_str()), 1,
                     GL_FALSE, glm::value_ptr(matrix));
}

void ShaderProgram::set_vec3(const std::string &name, const glm::vec3 &vec) {
  glUniform3fv(glGetUniformLocation(m_shader_program, name.c_str()), 1,
               glm::value_ptr(vec));
}
