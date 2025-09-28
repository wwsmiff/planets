#version 460 core

uniform vec3 viewPos;

in vec3 fragPos;
in vec3 Normal;
in vec3 vertColor;

out vec4 FragColor;

void main() {
	vec3 lightPos = vec3(2.0f, 2.0f, 2.0f);
	vec3 lightColor = vec3(1.0f, 1.0f, 1.0f);
	float sAmbient = 0.2f;
	vec3 vAmbient = sAmbient * lightColor;

	vec3 norm = normalize(Normal);
	vec3 lightDir = normalize(lightPos - fragPos);

	float sDiffuse = max(dot(norm, lightDir), 0.0f);
	vec3 vDiffuse = sDiffuse * lightColor;

	float sSpecular = 0.1f;
	vec3 viewDir = normalize(viewPos - fragPos);
	vec3 reflectDir = reflect(-lightDir, norm);
	float cSpecular = pow(max(dot(viewDir, reflectDir), 0.0), 32);
	vec3 vSpecular = sSpecular * cSpecular * lightColor;  

	vec3 result = (vSpecular + vAmbient + vDiffuse) * vertColor;
  FragColor = vec4(result, 1.0f);
}
