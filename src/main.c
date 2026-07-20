/* =============================================================================
 * Trabalho Final - Computação Gráfica
 * Universidade do Estado de Santa Catarina (UDESC) - CCT
 * Prof. André Tavares da Silva
 *
 * Tema escolhido: NORMAL MAPPING
 *
 * Cena: uma sala fechada (chão, teto e 4 paredes) toda revestida com
 * textura de tijolo + normal map, decorada com caixotes (cubos) e
 * iluminada por 3 luzes pontuais coloridas orbitando pela sala.
 *
 * A tela é dividida ao meio: o lado ESQUERDO renderiza a cena COM normal
 * mapping e o lado DIREITO renderiza exatamente a mesma cena, na mesma
 * câmera, SEM normal mapping — permitindo comparar visualmente o efeito
 * do algoritmo em tempo real, lado a lado.
 *
 * Controles:
 *   W A S D            -> move a câmera
 *   Mouse               -> olha ao redor (free-look)
 *   Scroll               -> zoom (FOV)
 *   ESPAÇO               -> liga/desliga a animação das luzes
 *   ESC                  -> fecha a aplicação
 *
 * Dependências: GLFW, GLAD, stb_image.h (ver README.md)
 * ===========================================================================*/

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "mymath.h"
#include "shader.h"

/* --------------------------------------------------------------------- */
/* Configurações globais                                                  */
/* --------------------------------------------------------------------- */
static int   SCR_WIDTH  = 1400;
static int   SCR_HEIGHT = 750;

/* Câmera (free-fly), começa no centro da sala */
static vec3  cameraPos   = { 0.0f, 0.0f, 1.0f };
static vec3  cameraFront = { 0.0f, 0.0f, -1.0f };
static vec3  cameraUp    = { 0.0f, 1.0f, 0.0f };
static float yaw   = -90.0f;
static float pitch = 0.0f;
static float fov   = 60.0f;

static float lastX, lastY;
static int   firstMouse = 1;

static float deltaTime = 0.0f;
static float lastFrame = 0.0f;

static int   animateLight = 1;

/* Dimensões da sala (meia-largura/altura/profundidade) */
#define ROOM_HALF_X 4.0f
#define ROOM_HALF_Y 2.2f
#define ROOM_HALF_Z 4.0f

/* Três luzes pontuais coloridas */
#define NR_LIGHTS 3
static vec3 lightPositions[NR_LIGHTS];
static vec3 lightColors[NR_LIGHTS] = {
    {1.0f, 0.35f, 0.30f},  /* vermelha */
    {0.30f, 1.0f, 0.40f},  /* verde    */
    {0.35f, 0.55f, 1.0f}   /* azul     */
};

/* --------------------------------------------------------------------- */
/* Callbacks GLFW                                                         */
/* --------------------------------------------------------------------- */
static void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
    (void)window;
    SCR_WIDTH = width;
    SCR_HEIGHT = height;
}

static void mouse_callback(GLFWwindow *window, double xposIn, double yposIn) {
    (void)window;
    float xpos = (float)xposIn;
    float ypos = (float)yposIn;

    if (firstMouse) { lastX = xpos; lastY = ypos; firstMouse = 0; }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw   += xoffset;
    pitch += yoffset;
    if (pitch > 89.0f)  pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    vec3 front;
    front.x = cosf(yaw * (float)M_PI / 180.0f) * cosf(pitch * (float)M_PI / 180.0f);
    front.y = sinf(pitch * (float)M_PI / 180.0f);
    front.z = sinf(yaw * (float)M_PI / 180.0f) * cosf(pitch * (float)M_PI / 180.0f);
    cameraFront = vec3_normalize(front);
}

static void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    (void)window; (void)xoffset;
    fov -= (float)yoffset;
    if (fov < 1.0f)  fov = 1.0f;
    if (fov > 90.0f) fov = 90.0f;
}

static int spaceKeyWasPressed = 0;

static void process_input(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, 1);

    float cameraSpeed = 3.0f * deltaTime;

    /* Movimento restrito ao plano horizontal (mais natural para andar na sala) */
    vec3 forwardFlat = vec3_normalize(vec3_make(cameraFront.x, 0.0f, cameraFront.z));
    vec3 right = vec3_normalize(vec3_cross(cameraFront, cameraUp));

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        cameraPos = vec3_add(cameraPos, vec3_scale(forwardFlat, cameraSpeed));
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        cameraPos = vec3_sub(cameraPos, vec3_scale(forwardFlat, cameraSpeed));
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        cameraPos = vec3_sub(cameraPos, vec3_scale(right, cameraSpeed));
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        cameraPos = vec3_add(cameraPos, vec3_scale(right, cameraSpeed));

    /* Mantém a câmera dentro da sala */
    float margin = 0.3f;
    if (cameraPos.x >  ROOM_HALF_X - margin) cameraPos.x =  ROOM_HALF_X - margin;
    if (cameraPos.x < -ROOM_HALF_X + margin) cameraPos.x = -ROOM_HALF_X + margin;
    if (cameraPos.z >  ROOM_HALF_Z - margin) cameraPos.z =  ROOM_HALF_Z - margin;
    if (cameraPos.z < -ROOM_HALF_Z + margin) cameraPos.z = -ROOM_HALF_Z + margin;

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
        if (!spaceKeyWasPressed) { animateLight = !animateLight; spaceKeyWasPressed = 1; }
    } else {
        spaceKeyWasPressed = 0;
    }
}

/* --------------------------------------------------------------------- */
/* Carregamento de textura (stb_image)                                   */
/* --------------------------------------------------------------------- */
static GLuint load_texture(const char *path) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char *data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data) {
        GLenum dataFormat = GL_RGB;
        if (nrComponents == 1) dataFormat = GL_RED;
        else if (nrComponents == 3) dataFormat = GL_RGB;
        else if (nrComponents == 4) dataFormat = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, (GLint)dataFormat, width, height, 0,
                     dataFormat, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
        printf("[INFO] Textura carregada: %s (%dx%d, %d canais)\n", path, width, height, nrComponents);
    } else {
        fprintf(stderr, "[ERRO] Falha ao carregar textura: %s\n", path);
    }
    return textureID;
}

/* --------------------------------------------------------------------- */
/* Geometria                                                              */
/* --------------------------------------------------------------------- */

/* Layout por vértice: pos(3) normal(3) uv(2) tangent(3) bitangent(3) = 14 floats */
#define VERTEX_FLOATS 14

/* Preenche 6 vértices (2 triângulos) de um quad em 'dst', calculando
 * tangente/bitangente a partir das UVs (necessário para o normal mapping).
 * Retorna a quantidade de floats escritos (sempre 6 * VERTEX_FLOATS). */
static int append_quad(float *dst, vec3 p1, vec3 p2, vec3 p3, vec3 p4, vec3 n) {
    float uv1[2] = {0.0f, 1.0f};
    float uv2[2] = {0.0f, 0.0f};
    float uv3[2] = {1.0f, 0.0f};
    float uv4[2] = {1.0f, 1.0f};

    vec3 edge1 = vec3_sub(p2, p1);
    vec3 edge2 = vec3_sub(p3, p1);
    float du1 = uv2[0] - uv1[0], dv1 = uv2[1] - uv1[1];
    float du2 = uv3[0] - uv1[0], dv2 = uv3[1] - uv1[1];
    float denom = (du1 * dv2 - du2 * dv1);
    float f = (fabsf(denom) > 1e-8f) ? 1.0f / denom : 0.0f;

    vec3 tangent, bitangent;
    tangent.x = f * (dv2 * edge1.x - dv1 * edge2.x);
    tangent.y = f * (dv2 * edge1.y - dv1 * edge2.y);
    tangent.z = f * (dv2 * edge1.z - dv1 * edge2.z);
    tangent = vec3_normalize(tangent);

    bitangent.x = f * (-du2 * edge1.x + du1 * edge2.x);
    bitangent.y = f * (-du2 * edge1.y + du1 * edge2.y);
    bitangent.z = f * (-du2 * edge1.z + du1 * edge2.z);
    bitangent = vec3_normalize(bitangent);

    vec3 positions[6]  = {p1, p2, p3, p1, p3, p4};
    float *uvs[6] = {uv1, uv2, uv3, uv1, uv3, uv4};

    int idx = 0;
    for (int i = 0; i < 6; i++) {
        dst[idx++] = positions[i].x; dst[idx++] = positions[i].y; dst[idx++] = positions[i].z;
        dst[idx++] = n.x; dst[idx++] = n.y; dst[idx++] = n.z;
        dst[idx++] = uvs[i][0]; dst[idx++] = uvs[i][1];
        dst[idx++] = tangent.x; dst[idx++] = tangent.y; dst[idx++] = tangent.z;
        dst[idx++] = bitangent.x; dst[idx++] = bitangent.y; dst[idx++] = bitangent.z;
    }
    return idx;
}

/* Um único quad (usado para cada parede/chão/teto da sala, reaproveitado
 * com diferentes matrizes de modelo) */
static void build_plane(GLuint *vao, GLuint *vbo, int *vertexCount) {
    vec3 p1 = vec3_make(-1.0f,  1.0f, 0.0f);
    vec3 p2 = vec3_make(-1.0f, -1.0f, 0.0f);
    vec3 p3 = vec3_make( 1.0f, -1.0f, 0.0f);
    vec3 p4 = vec3_make( 1.0f,  1.0f, 0.0f);
    vec3 n  = vec3_make(0.0f, 0.0f, 1.0f);

    float vertices[6 * VERTEX_FLOATS];
    append_quad(vertices, p1, p2, p3, p4, n);
    *vertexCount = 6;

    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    GLsizei stride = VERTEX_FLOATS * sizeof(float);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void *)(8 * sizeof(float)));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, (void *)(11 * sizeof(float)));
    glBindVertexArray(0);
}

/* Cubo completo (6 faces, com normal/tangente/bitangente por face) usado
 * para os "caixotes" decorativos espalhados pela sala. */
static void build_textured_cube(GLuint *vao, GLuint *vbo, int *vertexCount) {
    float s = 0.5f;
    float vertices[6 * 6 * VERTEX_FLOATS];
    int idx = 0;

    /* +Z (frente) */
    idx += append_quad(vertices + idx, vec3_make(-s,s,s), vec3_make(-s,-s,s), vec3_make(s,-s,s), vec3_make(s,s,s), vec3_make(0,0,1));
    /* -Z (trás) */
    idx += append_quad(vertices + idx, vec3_make(s,s,-s), vec3_make(s,-s,-s), vec3_make(-s,-s,-s), vec3_make(-s,s,-s), vec3_make(0,0,-1));
    /* -X (esquerda) */
    idx += append_quad(vertices + idx, vec3_make(-s,s,-s), vec3_make(-s,-s,-s), vec3_make(-s,-s,s), vec3_make(-s,s,s), vec3_make(-1,0,0));
    /* +X (direita) */
    idx += append_quad(vertices + idx, vec3_make(s,s,s), vec3_make(s,-s,s), vec3_make(s,-s,-s), vec3_make(s,s,-s), vec3_make(1,0,0));
    /* +Y (topo) */
    idx += append_quad(vertices + idx, vec3_make(-s,s,-s), vec3_make(-s,s,s), vec3_make(s,s,s), vec3_make(s,s,-s), vec3_make(0,1,0));
    /* -Y (base) */
    idx += append_quad(vertices + idx, vec3_make(-s,-s,s), vec3_make(-s,-s,-s), vec3_make(s,-s,-s), vec3_make(s,-s,s), vec3_make(0,-1,0));

    *vertexCount = 36;

    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    GLsizei stride = VERTEX_FLOATS * sizeof(float);
    glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, (void *)0);
    glEnableVertexAttribArray(1); glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void *)(3 * sizeof(float)));
    glEnableVertexAttribArray(2); glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void *)(6 * sizeof(float)));
    glEnableVertexAttribArray(3); glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void *)(8 * sizeof(float)));
    glEnableVertexAttribArray(4); glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, (void *)(11 * sizeof(float)));
    glBindVertexArray(0);
}

/* Cubo simples (só posição) usado para representar visualmente cada luz */
static void build_light_cube(GLuint *vao, GLuint *vbo) {
    float vertices[] = {
        -0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,  0.5f, 0.5f,-0.5f,
         0.5f, 0.5f,-0.5f, -0.5f, 0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
        -0.5f,-0.5f, 0.5f,  0.5f,-0.5f, 0.5f,  0.5f, 0.5f, 0.5f,
         0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f,-0.5f, 0.5f,
        -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,-0.5f, -0.5f,-0.5f,-0.5f,
        -0.5f,-0.5f,-0.5f, -0.5f,-0.5f, 0.5f, -0.5f, 0.5f, 0.5f,
         0.5f, 0.5f, 0.5f,  0.5f, 0.5f,-0.5f,  0.5f,-0.5f,-0.5f,
         0.5f,-0.5f,-0.5f,  0.5f,-0.5f, 0.5f,  0.5f, 0.5f, 0.5f,
        -0.5f,-0.5f,-0.5f,  0.5f,-0.5f,-0.5f,  0.5f,-0.5f, 0.5f,
         0.5f,-0.5f, 0.5f, -0.5f,-0.5f, 0.5f, -0.5f,-0.5f,-0.5f,
        -0.5f, 0.5f,-0.5f,  0.5f, 0.5f,-0.5f,  0.5f, 0.5f, 0.5f,
         0.5f, 0.5f, 0.5f, -0.5f, 0.5f, 0.5f, -0.5f, 0.5f,-0.5f
    };
    glGenVertexArrays(1, vao);
    glGenBuffers(1, vbo);
    glBindVertexArray(*vao);
    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void *)0);
    glBindVertexArray(0);
}

/* --------------------------------------------------------------------- */
/* Definição das 6 paredes da sala (modelo, tiling de textura)            */
/* --------------------------------------------------------------------- */
typedef struct {
    mat4 model;
    float uvTileX, uvTileY;
} RoomWall;

static void build_room_walls(RoomWall walls[6]) {
    mat4 R, S, T;

    /* Chão */
    R = mat4_rotate(-(float)M_PI / 2.0f, vec3_make(1,0,0));
    S = mat4_scale(vec3_make(ROOM_HALF_X, ROOM_HALF_Z, 1.0f));
    T = mat4_translate(vec3_make(0.0f, -ROOM_HALF_Y, 0.0f));
    walls[0].model = mat4_mul(T, mat4_mul(R, S));
    walls[0].uvTileX = ROOM_HALF_X; walls[0].uvTileY = ROOM_HALF_Z;

    /* Teto */
    R = mat4_rotate((float)M_PI / 2.0f, vec3_make(1,0,0));
    S = mat4_scale(vec3_make(ROOM_HALF_X, ROOM_HALF_Z, 1.0f));
    T = mat4_translate(vec3_make(0.0f, ROOM_HALF_Y, 0.0f));
    walls[1].model = mat4_mul(T, mat4_mul(R, S));
    walls[1].uvTileX = ROOM_HALF_X; walls[1].uvTileY = ROOM_HALF_Z;

    /* Parede +X */
    R = mat4_rotate(-(float)M_PI / 2.0f, vec3_make(0,1,0));
    S = mat4_scale(vec3_make(ROOM_HALF_Z, ROOM_HALF_Y, 1.0f));
    T = mat4_translate(vec3_make(ROOM_HALF_X, 0.0f, 0.0f));
    walls[2].model = mat4_mul(T, mat4_mul(R, S));
    walls[2].uvTileX = ROOM_HALF_Z; walls[2].uvTileY = ROOM_HALF_Y;

    /* Parede -X */
    R = mat4_rotate((float)M_PI / 2.0f, vec3_make(0,1,0));
    S = mat4_scale(vec3_make(ROOM_HALF_Z, ROOM_HALF_Y, 1.0f));
    T = mat4_translate(vec3_make(-ROOM_HALF_X, 0.0f, 0.0f));
    walls[3].model = mat4_mul(T, mat4_mul(R, S));
    walls[3].uvTileX = ROOM_HALF_Z; walls[3].uvTileY = ROOM_HALF_Y;

    /* Parede -Z */
    R = mat4_identity();
    S = mat4_scale(vec3_make(ROOM_HALF_X, ROOM_HALF_Y, 1.0f));
    T = mat4_translate(vec3_make(0.0f, 0.0f, -ROOM_HALF_Z));
    walls[4].model = mat4_mul(T, mat4_mul(R, S));
    walls[4].uvTileX = ROOM_HALF_X; walls[4].uvTileY = ROOM_HALF_Y;

    /* Parede +Z */
    R = mat4_rotate((float)M_PI, vec3_make(0,1,0));
    S = mat4_scale(vec3_make(ROOM_HALF_X, ROOM_HALF_Y, 1.0f));
    T = mat4_translate(vec3_make(0.0f, 0.0f, ROOM_HALF_Z));
    walls[5].model = mat4_mul(T, mat4_mul(R, S));
    walls[5].uvTileX = ROOM_HALF_X; walls[5].uvTileY = ROOM_HALF_Y;
}

/* --------------------------------------------------------------------- */
/* Cubos decorativos espalhados pela sala                                */
/* --------------------------------------------------------------------- */
#define NR_CUBES 5
static vec3  cubePositions[NR_CUBES] = {
    { 1.6f, -1.5f,  1.2f},
    {-1.8f, -1.6f, -0.8f},
    { 2.2f, -1.4f, -2.0f},
    {-2.4f, -1.5f,  2.0f},
    { 0.0f, -1.2f, -2.6f}
};
static float cubeScales[NR_CUBES] = {1.0f, 1.4f, 0.8f, 1.1f, 1.6f};

/* --------------------------------------------------------------------- */
/* Contexto de renderização (compartilhado entre os dois passes)          */
/* --------------------------------------------------------------------- */
typedef struct {
    GLuint normalMapShader, lightShader;
    GLuint planeVAO, cubeVAO, lightCubeVAO;
    int    planeVertCount, cubeVertCount;
    RoomWall walls[6];
    GLuint brickDiffuse, brickNormal;   /* paredes/teto (tijolo) */
    GLuint floorDiffuse, floorNormal;   /* chão (tijolo variante 2) */
    GLuint crateDiffuse;                /* cubos decorativos */
} Scene;

static void draw_scene(Scene *s, int useNormalMap, mat4 projection, mat4 view) {
    shader_use(s->normalMapShader);
    shader_set_mat4(s->normalMapShader, "projection", projection.m);
    shader_set_mat4(s->normalMapShader, "view", view.m);
    shader_set_vec3(s->normalMapShader, "viewPos", cameraPos.x, cameraPos.y, cameraPos.z);
    shader_set_float(s->normalMapShader, "ambientStrength", 0.12f);
    shader_set_float(s->normalMapShader, "specularStrength", 0.5f);
    shader_set_float(s->normalMapShader, "shininess", 32.0f);
    shader_set_int(s->normalMapShader, "useNormalMap", useNormalMap);
    shader_set_int(s->normalMapShader, "diffuseMap", 0);
    shader_set_int(s->normalMapShader, "normalMap", 1);

    for (int i = 0; i < NR_LIGHTS; i++) {
        char posName[32], colName[32];
        snprintf(posName, sizeof(posName), "lightPositions[%d]", i);
        snprintf(colName, sizeof(colName), "lightColors[%d]", i);
        shader_set_vec3(s->normalMapShader, posName, lightPositions[i].x, lightPositions[i].y, lightPositions[i].z);
        shader_set_vec3(s->normalMapShader, colName, lightColors[i].x, lightColors[i].y, lightColors[i].z);
    }

    /* -------- Paredes / chão / teto (tijolo com normal map) -------- */
    glBindVertexArray(s->planeVAO);
    for (int i = 0; i < 6; i++) {
        mat4 normalMat = mat4_normal_matrix(s->walls[i].model);
        float nm3[9] = { normalMat.m[0],normalMat.m[1],normalMat.m[2],
                          normalMat.m[4],normalMat.m[5],normalMat.m[6],
                          normalMat.m[8],normalMat.m[9],normalMat.m[10] };
        shader_set_mat4(s->normalMapShader, "model", s->walls[i].model.m);
        glUniformMatrix3fv(glGetUniformLocation(s->normalMapShader, "normalMatrix"), 1, GL_FALSE, nm3);

        float tileX = s->walls[i].uvTileX, tileY = s->walls[i].uvTileY;
        glUniform2f(glGetUniformLocation(s->normalMapShader, "uvTiling"), tileX, tileY);

        GLuint diff = (i == 0) ? s->floorDiffuse : s->brickDiffuse; /* chão usa a variante 2 */
        GLuint norm = (i == 0) ? s->floorNormal  : s->brickNormal;

        glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, diff);
        glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, norm);
        glDrawArrays(GL_TRIANGLES, 0, s->planeVertCount);
    }

    /* -------- Cubos decorativos (sem normal map, so diffuse+especular) -------- */
    glUniform2f(glGetUniformLocation(s->normalMapShader, "uvTiling"), 1.0f, 1.0f);
    shader_set_int(s->normalMapShader, "useNormalMap", 0); /* cubos nunca usam normal map (nao tem esse mapa) */
    glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, s->crateDiffuse);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, s->brickNormal); /* nao sera amostrado */

    glBindVertexArray(s->cubeVAO);
    for (int i = 0; i < NR_CUBES; i++) {
        float t = (float)glfwGetTime();
        mat4 model = mat4_mul(mat4_translate(cubePositions[i]),
                     mat4_mul(mat4_rotate(t * 0.4f + i, vec3_make(0.3f, 1.0f, 0.1f)),
                               mat4_scale(vec3_make(cubeScales[i], cubeScales[i], cubeScales[i]))));
        mat4 normalMat = mat4_normal_matrix(model);
        float nm3[9] = { normalMat.m[0],normalMat.m[1],normalMat.m[2],
                          normalMat.m[4],normalMat.m[5],normalMat.m[6],
                          normalMat.m[8],normalMat.m[9],normalMat.m[10] };
        shader_set_mat4(s->normalMapShader, "model", model.m);
        glUniformMatrix3fv(glGetUniformLocation(s->normalMapShader, "normalMatrix"), 1, GL_FALSE, nm3);
        glDrawArrays(GL_TRIANGLES, 0, s->cubeVertCount);
    }

    /* -------- Cubos das luzes -------- */
    shader_use(s->lightShader);
    shader_set_mat4(s->lightShader, "projection", projection.m);
    shader_set_mat4(s->lightShader, "view", view.m);
    glBindVertexArray(s->lightCubeVAO);
    for (int i = 0; i < NR_LIGHTS; i++) {
        mat4 model = mat4_mul(mat4_translate(lightPositions[i]), mat4_scale(vec3_make(0.18f, 0.18f, 0.18f)));
        shader_set_mat4(s->lightShader, "model", model.m);
        shader_set_vec3(s->lightShader, "lightColor", lightColors[i].x, lightColors[i].y, lightColors[i].z);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }
}

/* --------------------------------------------------------------------- */
/* main                                                                   */
/* --------------------------------------------------------------------- */
int main(void) {
    if (!glfwInit()) { fprintf(stderr, "[ERRO] Falha ao inicializar o GLFW\n"); return -1; }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
        "Trabalho Final CG - Normal Mapping | ESQUERDA=COM  DIREITA=SEM", NULL, NULL);
    if (!window) { fprintf(stderr, "[ERRO] Falha ao criar a janela GLFW\n"); glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "[ERRO] Falha ao inicializar o GLAD\n");
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    Scene scene;
    scene.normalMapShader = shader_create_program("shaders/normal_mapping.vs", "shaders/normal_mapping.fs");
    scene.lightShader     = shader_create_program("shaders/light.vs", "shaders/light.fs");
    if (!scene.normalMapShader || !scene.lightShader) {
        fprintf(stderr, "[ERRO] Falha ao compilar/linkar shaders. Encerrando.\n");
        return -1;
    }

    { GLuint vbo; build_plane(&scene.planeVAO, &vbo, &scene.planeVertCount); }
    { GLuint vbo; build_textured_cube(&scene.cubeVAO, &vbo, &scene.cubeVertCount); }
    { GLuint vbo; build_light_cube(&scene.lightCubeVAO, &vbo); }

    build_room_walls(scene.walls);

    scene.brickDiffuse = load_texture("textures/brickwall.jpg");
    scene.brickNormal  = load_texture("textures/brickwall_normal.jpg");
    scene.floorDiffuse = load_texture("textures/bricks2.jpg");
    scene.floorNormal  = load_texture("textures/bricks2_normal.jpg");
    scene.crateDiffuse = load_texture("textures/container2.png");

    printf("\n=== Trabalho Final de Computacao Grafica - Normal Mapping ===\n");
    printf("Tela dividida: ESQUERDA = COM normal mapping | DIREITA = SEM normal mapping\n");
    printf("Controles: WASD move | mouse olha | scroll zoom | ESPACO pausa luzes | ESC sai\n\n");

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        process_input(window);

        if (animateLight) {
            lightPositions[0] = vec3_make(cosf(currentFrame * 0.6f) * 2.6f, 0.6f, sinf(currentFrame * 0.6f) * 2.6f);
            lightPositions[1] = vec3_make(cosf(currentFrame * 0.5f + 2.1f) * 2.2f, -0.3f, sinf(currentFrame * 0.5f + 2.1f) * 2.2f);
            lightPositions[2] = vec3_make(cosf(currentFrame * 0.8f + 4.2f) * 1.8f, 1.3f, sinf(currentFrame * 0.8f + 4.2f) * 1.8f);
        }

        /* Limpa a janela inteira com uma cor clara: isso cria a linha
         * divisoria visivel entre os dois viewports (o "gap" entre eles). */
        glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
        glClearColor(0.85f, 0.85f, 0.88f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        vec3 target = vec3_add(cameraPos, cameraFront);
        mat4 view = mat4_lookAt(cameraPos, target, cameraUp);

        int gap = 4;
        int halfW = SCR_WIDTH / 2;
        int leftW  = halfW - gap / 2;
        int rightW = halfW - gap / 2;
        int rightX = halfW + gap / 2;

        /* -------- Lado ESQUERDO: COM normal mapping -------- */
        glViewport(0, 0, leftW, SCR_HEIGHT);
        mat4 projLeft = mat4_perspective(fov * (float)M_PI / 180.0f, (float)leftW / (float)SCR_HEIGHT, 0.1f, 100.0f);
        draw_scene(&scene, 1, projLeft, view);

        /* -------- Lado DIREITO: SEM normal mapping -------- */
        glViewport(rightX, 0, rightW, SCR_HEIGHT);
        mat4 projRight = mat4_perspective(fov * (float)M_PI / 180.0f, (float)rightW / (float)SCR_HEIGHT, 0.1f, 100.0f);
        draw_scene(&scene, 0, projRight, view);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteProgram(scene.normalMapShader);
    glDeleteProgram(scene.lightShader);
    glfwTerminate();
    return 0;
}
