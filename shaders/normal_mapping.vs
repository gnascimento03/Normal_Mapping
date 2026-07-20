#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;
layout (location = 3) in vec3 aTangent;
layout (location = 4) in vec3 aBitangent;

out vec3 FragPos;
out vec2 TexCoords;
out vec3 Normal;
out vec3 Tangent;
out vec3 Bitangent;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform vec2 uvTiling; /* permite repetir a textura em superficies grandes (paredes/chao) */

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    TexCoords = aTexCoords * uvTiling;

    /* Normal, tangente e bitangente levadas para o espaco do mundo.
     * A transformacao para o espaco tangente e feita inteiramente no
     * fragment shader (ver normal_mapping.fs), o que permite suportar
     * varias luzes sem duplicar calculo por luz aqui no vertex shader. */
    Normal    = normalize(normalMatrix * aNormal);
    Tangent   = normalize(normalMatrix * aTangent);
    Bitangent = normalize(normalMatrix * aBitangent);

    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
