#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec2 TexCoords;
in vec3 Normal;
in vec3 Tangent;
in vec3 Bitangent;

uniform sampler2D diffuseMap;
uniform sampler2D normalMap;
uniform bool useNormalMap; /* controla o lado esquerdo/direito da tela dividida */

uniform vec3 viewPos;

#define NR_POINT_LIGHTS 3
uniform vec3 lightPositions[NR_POINT_LIGHTS];
uniform vec3 lightColors[NR_POINT_LIGHTS];

uniform float ambientStrength;
uniform float specularStrength;
uniform float shininess;

void main()
{
    vec3 albedo = texture(diffuseMap, TexCoords).rgb;

    /* Normal final usada na iluminacao: ou a normal geometrica (sem bump)
     * ou a normal obtida do normal map, transformada de volta para o
     * espaco do mundo via a matriz TBN (Tangent, Bitangent, Normal). */
    vec3 N = normalize(Normal);
    if (useNormalMap) {
        vec3 T = normalize(Tangent);
        vec3 B = normalize(Bitangent);
        mat3 TBN = mat3(T, B, N);

        vec3 tangentNormal = texture(normalMap, TexCoords).rgb * 2.0 - 1.0;
        N = normalize(TBN * tangentNormal);
    }

    vec3 viewDir = normalize(viewPos - FragPos);

    /* Ambiente global (aplicado uma unica vez) */
    vec3 result = ambientStrength * albedo;

    /* Soma a contribuicao de cada luz pontual colorida (Blinn-Phong + atenuacao) */
    for (int i = 0; i < NR_POINT_LIGHTS; i++) {
        vec3 lightDir = normalize(lightPositions[i] - FragPos);
        float dist = length(lightPositions[i] - FragPos);
        float attenuation = 1.0 / (1.0 + 0.09 * dist + 0.032 * dist * dist);

        float diff = max(dot(N, lightDir), 0.0);
        vec3 diffuse = diff * albedo * lightColors[i];

        vec3 halfwayDir = normalize(lightDir + viewDir);
        float spec = pow(max(dot(N, halfwayDir), 0.0), shininess);
        vec3 specular = specularStrength * spec * lightColors[i];

        result += (diffuse + specular) * attenuation;
    }

    FragColor = vec4(result, 1.0);
}
