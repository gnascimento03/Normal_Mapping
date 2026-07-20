/* ---------------------------------------------------------------------------
 * shader.h
 *
 * Utilitário simples (single-header) para carregar, compilar e linkar
 * shaders GLSL a partir de arquivos de texto.
 *
 * Trabalho Final - Computação Gráfica (UDESC)
 * Tema: Normal Mapping
 * ------------------------------------------------------------------------- */
#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Lê o conteúdo inteiro de um arquivo texto para uma string alocada em heap.
 * O chamador é responsável por dar free() no ponteiro retornado. */
static char *shader_read_file(const char *path) {
    FILE *file = fopen(path, "rb");
    if (!file) {
        fprintf(stderr, "[shader.h] Erro: nao foi possivel abrir o arquivo '%s'\n", path);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);

    char *buffer = (char *)malloc(length + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }

    size_t read = fread(buffer, 1, length, file);
    buffer[read] = '\0';
    fclose(file);
    return buffer;
}

/* Compila um shader individual (vertex ou fragment) e retorna seu ID.
 * Retorna 0 em caso de erro. */
static GLuint shader_compile(const char *path, GLenum type) {
    char *source = shader_read_file(path);
    if (!source) return 0;

    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, (const char *const *)&source, NULL);
    glCompileShader(shader);
    free(source);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[1024];
        glGetShaderInfoLog(shader, 1024, NULL, infoLog);
        fprintf(stderr, "[shader.h] Erro de compilacao (%s):\n%s\n", path, infoLog);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

/* Cria um programa de shader completo a partir de um vertex e um fragment
 * shader. Retorna o ID do programa linkado, ou 0 em caso de erro. */
static GLuint shader_create_program(const char *vertexPath, const char *fragmentPath) {
    GLuint vertex = shader_compile(vertexPath, GL_VERTEX_SHADER);
    if (!vertex) return 0;

    GLuint fragment = shader_compile(fragmentPath, GL_FRAGMENT_SHADER);
    if (!fragment) {
        glDeleteShader(vertex);
        return 0;
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[1024];
        glGetProgramInfoLog(program, 1024, NULL, infoLog);
        fprintf(stderr, "[shader.h] Erro de linkagem (%s + %s):\n%s\n",
                vertexPath, fragmentPath, infoLog);
        program = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return program;
}

static void shader_use(GLuint program) {
    glUseProgram(program);
}

static void shader_set_int(GLuint program, const char *name, int value) {
    glUniform1i(glGetUniformLocation(program, name), value);
}

static void shader_set_float(GLuint program, const char *name, float value) {
    glUniform1f(glGetUniformLocation(program, name), value);
}

static void shader_set_vec3(GLuint program, const char *name, float x, float y, float z) {
    glUniform3f(glGetUniformLocation(program, name), x, y, z);
}

static void shader_set_mat4(GLuint program, const char *name, const float *mat) {
    glUniformMatrix4fv(glGetUniformLocation(program, name), 1, GL_FALSE, mat);
}

#endif /* SHADER_H */
