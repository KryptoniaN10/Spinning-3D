#version 330 core

out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec3 Color;

uniform vec3 lightPos;
uniform vec3 lightColor;
uniform vec3 viewPos;
uniform int lightMode; // 0=Phong, 1=Flat, 2=Wireframe

void main()
{
    // For wireframe, simple solid color based on vertex color
    if (lightMode == 2) {
        FragColor = vec4(Color, 1.0);
        return;
    }
    
    // Ambient
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;

    // Diffuse
    vec3 norm = normalize(Normal);
    
    // Flat shading override inside fragment shader
    if (lightMode == 1) {
        vec3 xTangent = dFdx(FragPos);
        vec3 yTangent = dFdy(FragPos);
        norm = normalize(cross(xTangent, yTangent));
    }

    vec3 lightDir = normalize(lightPos - FragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;

    // Specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * lightColor;

    vec3 result = (ambient + diffuse + specular) * Color;
    FragColor = vec4(result, 1.0);
}