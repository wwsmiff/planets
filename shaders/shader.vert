#version 460 core

layout(location = 0) in vec3 aPos; 
layout(location = 1) in vec3 aColor; 
layout(location = 2) in vec3 aNormal; 

uniform mat4 model;
uniform mat4 view; 
uniform mat4 projection;
uniform vec3 sphereColor;
uniform vec3 viewPos;

out vec3 Normal;
out vec3 fragPos;
out vec3 vertColor;

void main() {
	vertColor = sphereColor;
	Normal = mat3(transpose(inverse(model))) * aNormal;
	fragPos = vec3(model * vec4(aPos, 1.0f));
  gl_Position = projection * view * model * vec4(aPos.xyz, 1.0f);
}
