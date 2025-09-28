#include <array>
#include <cmath>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <utility>

#include "buffer_object.hpp"
#include "shader.hpp"

#include "FastNoiseLite/FastNoiseLite.h"
#include "GLFW/glfw3.h"
#include "PerlinNoise/PerlinNoise.hpp"
#include "glad/glad.h"
#include "glm/ext/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "glm/mat4x4.hpp"
#include "glm/vec3.hpp"
#include "glm/vec4.hpp"
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#define ASSERT(x, m)                                                           \
  if (!(x)) {                                                                  \
    std::cerr << "Assertion failed: " << #x << ", " << m                       \
              << ", line: " << __LINE__ << ", file: " << __FILE__              \
              << std::endl;                                                    \
    exit(1);                                                                   \
  }

struct Vertex {
  glm::vec3 position{};
  glm::vec3 color{};
  glm::vec3 normal{};
};

struct Geometry {
  std::vector<Vertex> vertices{};
  std::vector<uint32_t> indices{};
};

struct NoiseSettings {
  float roughness{};
  float strength{};
  float center{};

  int32_t num_layers{};
  float persistence{};
  float base_roughness{};
  float min_value{};
};

Geometry generate_plane(int subdivisions) {
  std::vector<Vertex> vertices{};
  std::vector<uint32_t> indices{};

  float width{1.0f / subdivisions};
  float height{1.0f / subdivisions};

  for (float i{0.5f}; i >= -0.5f; i -= height) {
    for (float j{-0.5f}; j <= 0.5f; j += height) {
      vertices.push_back(Vertex{.position = {j, i, 0.5f},
                                .color = {1.0f, 1.0f, 1.0f},
                                .normal = {0.0f, 0.0f, 0.0f}});
    }
  }

  for (size_t j{}; j < subdivisions; ++j) {
    for (size_t i{}; i < subdivisions; ++i) {
      indices.push_back(i * (subdivisions + 1) + j);
      indices.push_back((i + 1) * (subdivisions + 1) + j);
      indices.push_back(((i + 1) * (subdivisions + 1)) + 1 + j);

      indices.push_back(i * (subdivisions + 1) + j);
      indices.push_back(((i + 1) * (subdivisions + 1)) + 1 + j);
      indices.push_back(i * (subdivisions + 1) + 1 + j);
    }
  }

  return {vertices, indices};
}

Geometry generate_cube(int subdivisions) {
  Geometry cube{};

  std::array<Geometry, 6> faces{};
  glm::mat4 xrot = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f),
                               glm::vec3(1.0f, 0.0f, 0.0f));

  glm::mat4 yrot = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f),
                               glm::vec3(0.0f, 1.0f, 0.0f));

  glm::vec3 xtrans{1.0f, 0.0f, 0.0f};
  glm::vec3 ytrans{0.0f, 1.0f, 0.0f};
  glm::vec3 ztrans{0.0f, 0.0f, 1.0f};

  faces.at(0) = generate_plane(subdivisions);

  faces.at(1) = generate_plane(subdivisions);
  for (size_t i{}; i < faces.at(1).vertices.size(); ++i) {
    glm::vec4 rotated =
        yrot * glm::vec4(faces.at(1).vertices.at(i).position, 1.0f);
    glm::vec3 translated = glm::vec3(rotated.x, rotated.y, rotated.z);
    faces.at(1).vertices.at(i).position = {translated.x, translated.y,
                                           translated.z};
  }

  faces.at(2) = generate_plane(subdivisions);
  for (size_t i{}; i < faces.at(2).vertices.size(); ++i) {
    glm::vec4 rotated =
        yrot * glm::vec4(faces.at(2).vertices.at(i).position, 1.0f);
    glm::vec3 translated = -xtrans + glm::vec3(rotated.x, rotated.y, rotated.z);
    faces.at(2).vertices.at(i).position = {translated.x, translated.y,
                                           translated.z};
  }

  faces.at(3) = generate_plane(subdivisions);
  for (size_t i{}; i < faces.at(3).vertices.size(); ++i) {
    glm::vec3 translated = -ztrans + faces.at(3).vertices.at(i).position;
    faces.at(3).vertices.at(i).position = {translated.x, translated.y,
                                           translated.z};
  }

  faces.at(4) = generate_plane(subdivisions);
  for (size_t i{}; i < faces.at(4).vertices.size(); ++i) {
    glm::vec4 rotated =
        xrot * glm::vec4(faces.at(4).vertices.at(i).position, 1.0f);
    glm::vec3 translated = glm::vec3(rotated.x, rotated.y, rotated.z);
    faces.at(4).vertices.at(i).position = {translated.x, translated.y,
                                           translated.z};
  }

  faces.at(5) = generate_plane(subdivisions);
  for (size_t i{}; i < faces.at(5).vertices.size(); ++i) {
    glm::vec4 rotated =
        xrot * glm::vec4(faces.at(5).vertices.at(i).position, 1.0f);
    glm::vec3 translated = ytrans + glm::vec3(rotated.x, rotated.y, rotated.z);
    faces.at(5).vertices.at(i).position = {translated.x, translated.y,
                                           translated.z};
  }

  for (size_t i{}; i < 6; ++i) {
    for (size_t j{}; j < faces.at(i).indices.size(); ++j) {
      cube.indices.push_back(faces.at(i).indices.at(j) + cube.vertices.size());
    }
    for (size_t j{}; j < faces.at(i).vertices.size(); ++j) {
      cube.vertices.push_back(faces.at(i).vertices.at(j));
    }
  }

  return cube;
}

glm::vec3 translation{1.0f, 1.0f, -5.0f};

Geometry generate_sphere(int32_t subdivisions) {
  Geometry cube = generate_cube(subdivisions);
  for (size_t i{}; i < cube.vertices.size(); ++i) {
    cube.vertices.at(i).position = glm::normalize(cube.vertices.at(i).position);
    cube.vertices.at(i).normal =
        glm::normalize(cube.vertices.at(i).position - translation);
  }

  return cube;
}

void deform_sphere(Geometry &sphere, const NoiseSettings &settings) {
  std::random_device rd{};
  std::mt19937 rng{rd()};
  std::uniform_int_distribution<uint32_t> dist{0,
                                               std::numeric_limits<int>::max()};

  const siv::PerlinNoise::seed_type seed = dist(rng);
  const siv::PerlinNoise perlin{0xdeadbeef};

  for (size_t i{}; i < sphere.vertices.size(); ++i) {
    const glm::vec3 &pos = sphere.vertices.at(i).position;

    float noise_value{};
    float frequency{settings.base_roughness};
    float amplitude{1.0f};

    for (size_t i{}; i < settings.num_layers; ++i) {
      const glm::vec3 noise_adjustments = pos * frequency + settings.center;
      float v = perlin.noise3D_01(noise_adjustments.x, noise_adjustments.y,
                                  noise_adjustments.z);
      noise_value += v * amplitude;
      frequency *= settings.roughness;
      amplitude *= settings.persistence;
    }

    const auto elevation = std::max(0.0f, noise_value - settings.min_value);
    sphere.vertices.at(i).position =
        pos * 2.0f * (1 + elevation * settings.strength);
    sphere.vertices.at(i).normal =
        glm::normalize(sphere.vertices.at(i).position - translation);
  }
}

Geometry generate_stars(uint32_t num_stars) {
  Geometry stars{};

  std::random_device rd{};
  std::mt19937 rng{rd()};
  std::uniform_real_distribution<> dist{-15.0f, 15.0f};

  for (size_t i{}; i < num_stars; ++i) {
    stars.vertices.push_back(Vertex{.position{dist(rd), dist(rd), -10.0f},
                                    .color = {1.0f, 1.0f, 1.0f},
                                    .normal = {0.0f, 0.0f, 0.0f}});
  }

  return stars;
}

int main() {
  if (!glfwInit()) {
    std::cerr << "Failed to intialize glfw." << std::endl;
    return EXIT_FAILURE;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  std::unique_ptr<GLFWwindow, std::function<void(GLFWwindow *)>> window{
      glfwCreateWindow(1280, 720, "Planets", nullptr, nullptr),
      glfwDestroyWindow};
  if (!window) {
    std::cerr << "Failed to create GLFW window." << std::endl;
    return EXIT_FAILURE;
  }

  glfwMakeContextCurrent(window.get());
  gladLoadGL();

  glViewport(0, 0, 1280, 720);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_BLEND);
  glLineWidth(2.0f);
  glEnable(GL_LINE_SMOOTH);
  glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  ImGui_ImplGlfw_InitForOpenGL(window.get(), true);
  ImGui_ImplOpenGL3_Init();

  glm::mat4 model = glm::mat4(1.0f);

  glm::mat4 view = glm::mat4(1.0f);
  view = glm::translate(view, glm::vec3(0.0f, 0.0f, -5.0f));

  glm::mat4 projection =
      glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f);

  uint32_t vao{};
  glGenVertexArrays(1, &vao);
  glBindVertexArray(vao);

  int32_t subdivisions{64};
  Geometry sphere = generate_sphere(subdivisions);

  BufferObject<Vertex> sphere_vbo{GL_ARRAY_BUFFER, sphere.vertices};

  glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                        static_cast<const void *>(0));
  glVertexAttribPointer(
      1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      reinterpret_cast<const void *>(offsetof(Vertex, color)));

  glVertexAttribPointer(
      2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      reinterpret_cast<const void *>(offsetof(Vertex, normal)));

  BufferObject<uint32_t> sphere_ebo{GL_ELEMENT_ARRAY_BUFFER, sphere.indices};

  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);
  glEnableVertexAttribArray(2);

  Geometry stars = generate_stars(3000);
  uint32_t stars_vao{};
  glGenVertexArrays(1, &stars_vao);
  glBindVertexArray(stars_vao);
  BufferObject<Vertex> stars_vbo{GL_ARRAY_BUFFER, stars.vertices};
  glVertexAttribPointer(
      0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      reinterpret_cast<const void *>(offsetof(Vertex, position)));
  glVertexAttribPointer(
      1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
      reinterpret_cast<const void *>(offsetof(Vertex, color)));

  glEnableVertexAttribArray(0);
  glEnableVertexAttribArray(1);

  ShaderProgram shader{};
  shader.load(GL_VERTEX_SHADER, "../shaders/shader.vert");
  shader.load(GL_FRAGMENT_SHADER, "../shaders/shader.frag");
  shader.link();

  ShaderProgram plain_shader{};
  plain_shader.load(GL_VERTEX_SHADER, "../shaders/plain.vert");
  plain_shader.load(GL_FRAGMENT_SHADER, "../shaders/plain.frag");
  plain_shader.link();

  ShaderProgram stars_shader{};
  stars_shader.load(GL_VERTEX_SHADER, "../shaders/stars.vert");
  stars_shader.load(GL_FRAGMENT_SHADER, "../shaders/stars.frag");
  stars_shader.link();

  glm::vec3 sphere_color{1.0};
  glm::vec3 rotation_axes{1.0f};

  float angle{60.0f};
  float sphere_scale{0.5f};

  bool wireframe_enabled{};

  NoiseSettings noise_settings{0.3f, 1.0f, 0.0f, 1, 1.0f, 1.0f, 1.0f};

  while (!glfwWindowShouldClose(window.get())) {
    bool deform{};

    glfwPollEvents();

    glBindVertexArray(vao);

    ImGui_ImplGlfw_NewFrame();
    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();

    ImGui::Begin("Model");

    ImGui::SliderFloat3("Position", &translation[0], -7.0f, 7.0f);
    ImGui::SliderFloat("Scale", &sphere_scale, 0.0f, 10.0f);
    ImGui::SliderFloat3("Rotation axes", &rotation_axes[0], 0.0f, 1.0f);
    ImGui::SliderFloat("Angle", &angle, 0.0f, 360.0f);

    if (ImGui::SliderInt("Subdivisions", &subdivisions, 1, 1000)) {
      sphere = generate_sphere(subdivisions);
      sphere_vbo.realloc(sphere.vertices);
      sphere_ebo.realloc(sphere.indices);
    }

    if (ImGui::Button("Deform")) {
      deform = true;
    }

    ImGui::Checkbox("Wireframe", &wireframe_enabled);
    ImGui::ColorPicker3("Color", &sphere_color[0]);
    ImGui::End();

    ImGui::Begin("Noise");
    if (ImGui::SliderFloat("Roughness", &noise_settings.roughness, 0.0f,
                           10.0f)) {
      deform = true;
    }
    if (ImGui::SliderFloat("Strength", &noise_settings.strength, 0.0f, 1.0f)) {
      deform = true;
    }
    if (ImGui::SliderFloat("Center", &noise_settings.center, -1.0f, 1.0f)) {
      deform = true;
    }

    if (ImGui::SliderInt("Layers", &noise_settings.num_layers, 1, 10)) {
      deform = true;
    }

    if (ImGui::SliderFloat("Base Roughness", &noise_settings.base_roughness,
                           0.0f, 10.0f)) {
      deform = true;
    }

    if (ImGui::SliderFloat("Persistence", &noise_settings.persistence, 0.0f,
                           10.0f)) {
      deform = true;
    }

    if (ImGui::SliderFloat("Min value", &noise_settings.min_value, 0.0f,
                           10.0f)) {
      deform = true;
    }

    ImGui::End();

    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    shader.use();

    model = glm::rotate(glm::scale(glm::translate(glm::mat4(1.0f), translation),
                                   glm::vec3{sphere_scale}),
                        glm::radians(angle), rotation_axes);

    shader.set_mat4x4("model", model);
    shader.set_mat4x4("view", view);
    shader.set_mat4x4("projection", projection);
    shader.set_vec3("sphereColor", sphere_color);
    shader.set_vec3("viewPos", glm::vec3(0.0f, 0.0f, 5.0f));
    glDrawElements(GL_TRIANGLES, sphere.indices.size(), GL_UNSIGNED_INT, 0);

    if (wireframe_enabled) {
      plain_shader.use();
      plain_shader.set_mat4x4("model", model);
      plain_shader.set_mat4x4("view", view);
      plain_shader.set_mat4x4("projection", projection);
      glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
      glDrawElements(GL_TRIANGLES, sphere.indices.size(), GL_UNSIGNED_INT, 0);
      glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    // glBindVertexArray(stars_vao);
    // stars_shader.use();
    // stars_shader.set_mat4x4("view", view);
    // stars_shader.set_mat4x4("projection", projection);
    // stars_shader.set_mat4x4("model", glm::mat4(1.0f));
    // glDrawArrays(GL_POINTS, 0, stars.vertices.size());

    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glfwSwapBuffers(window.get());

    if (deform) {
      sphere = generate_sphere(subdivisions);
      deform_sphere(sphere, noise_settings);
      sphere_vbo.realloc(sphere.vertices);

      glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                            static_cast<const void *>(0));
      glVertexAttribPointer(
          1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
          reinterpret_cast<const void *>(offsetof(Vertex, color)));

      glVertexAttribPointer(
          2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
          reinterpret_cast<const void *>(offsetof(Vertex, normal)));

      glEnableVertexAttribArray(0);
      glEnableVertexAttribArray(1);
      glEnableVertexAttribArray(2);
    }
  }

  glfwTerminate();
  return EXIT_SUCCESS;
}
