cmake_minimum_required(VERSION 3.20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GLFW_BUILD_WAYLAND ON)

set(imgui_dir "${CMAKE_SOURCE_DIR}/ext/imgui")

project(planets)
add_executable(${PROJECT_NAME})

include(FetchContent)

FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw
  GIT_TAG 7b6aead
)


FetchContent_Declare(
	glm
	GIT_REPOSITORY	https://github.com/g-truc/glm.git
	GIT_TAG 	bf71a834948186f4097caa076cd2663c69a10e1e
)

FetchContent_MakeAvailable(glfw)
FetchContent_MakeAvailable(glm)


target_include_directories(${PROJECT_NAME} PRIVATE "${CMAKE_SOURCE_DIR}/include")
target_include_directories(${PROJECT_NAME} PRIVATE "${imgui_dir}")
target_include_directories(${PROJECT_NAME} PRIVATE "${imgui_dir}/backends")
target_link_libraries(${PROJECT_NAME} PRIVATE GL glfw glm)

target_sources(${PROJECT_NAME} PRIVATE
  src/main.cpp
  src/shader.cpp
  src/glad.c
  "${imgui_dir}/imgui.cpp"
  "${imgui_dir}/imgui_demo.cpp"
  "${imgui_dir}/imgui_draw.cpp"
  "${imgui_dir}/imgui_tables.cpp"
  "${imgui_dir}/imgui_widgets.cpp"
  "${imgui_dir}/backends/imgui_impl_glfw.cpp"
  "${imgui_dir}/backends/imgui_impl_opengl3.cpp"
)
