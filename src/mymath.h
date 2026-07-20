/* ---------------------------------------------------------------------------
 * mymath.h
 *
 * Biblioteca matemática mínima em C (vec3 + mat4) para suprir a ausência
 * do GLM (que é C++). Implementa apenas o necessário para o trabalho:
 * identidade, translação, rotação, perspectiva e lookAt (estilo OpenGL,
 * column-major, compatível com glUniformMatrix4fv).
 *
 * Trabalho Final - Computação Gráfica (UDESC) - Tema: Normal Mapping
 * ------------------------------------------------------------------------- */
#ifndef MYMATH_H
#define MYMATH_H

#include <math.h>
#include <string.h>

typedef struct { float x, y, z; } vec3;
typedef struct { float m[16]; } mat4; /* column-major */

static vec3 vec3_make(float x, float y, float z) { vec3 v = {x, y, z}; return v; }

static vec3 vec3_sub(vec3 a, vec3 b) { return vec3_make(a.x - b.x, a.y - b.y, a.z - b.z); }
static vec3 vec3_add(vec3 a, vec3 b) { return vec3_make(a.x + b.x, a.y + b.y, a.z + b.z); }
static vec3 vec3_scale(vec3 a, float s) { return vec3_make(a.x * s, a.y * s, a.z * s); }

static vec3 vec3_cross(vec3 a, vec3 b) {
    return vec3_make(a.y * b.z - a.z * b.y,
                      a.z * b.x - a.x * b.z,
                      a.x * b.y - a.y * b.x);
}

static float vec3_dot(vec3 a, vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static vec3 vec3_normalize(vec3 a) {
    float len = sqrtf(vec3_dot(a, a));
    if (len < 1e-6f) return a;
    return vec3_scale(a, 1.0f / len);
}

static mat4 mat4_identity(void) {
    mat4 r; memset(r.m, 0, sizeof(r.m));
    r.m[0] = r.m[5] = r.m[10] = r.m[15] = 1.0f;
    return r;
}

static mat4 mat4_mul(mat4 a, mat4 b) {
    mat4 r; memset(r.m, 0, sizeof(r.m));
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            float sum = 0.0f;
            for (int k = 0; k < 4; k++)
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            r.m[col * 4 + row] = sum;
        }
    }
    return r;
}

static mat4 mat4_translate(vec3 t) {
    mat4 r = mat4_identity();
    r.m[12] = t.x; r.m[13] = t.y; r.m[14] = t.z;
    return r;
}

static mat4 mat4_scale(vec3 s) {
    mat4 r = mat4_identity();
    r.m[0] = s.x; r.m[5] = s.y; r.m[10] = s.z;
    return r;
}

/* Rotação em torno de um eixo arbitrário (radianos) - Rodrigues */
static mat4 mat4_rotate(float angleRad, vec3 axis) {
    axis = vec3_normalize(axis);
    float c = cosf(angleRad), s = sinf(angleRad), t = 1.0f - c;
    mat4 r = mat4_identity();
    r.m[0]  = t * axis.x * axis.x + c;
    r.m[1]  = t * axis.x * axis.y + s * axis.z;
    r.m[2]  = t * axis.x * axis.z - s * axis.y;
    r.m[4]  = t * axis.x * axis.y - s * axis.z;
    r.m[5]  = t * axis.y * axis.y + c;
    r.m[6]  = t * axis.y * axis.z + s * axis.x;
    r.m[8]  = t * axis.x * axis.z + s * axis.y;
    r.m[9]  = t * axis.y * axis.z - s * axis.x;
    r.m[10] = t * axis.z * axis.z + c;
    return r;
}

static mat4 mat4_perspective(float fovyRad, float aspect, float znear, float zfar) {
    mat4 r; memset(r.m, 0, sizeof(r.m));
    float f = 1.0f / tanf(fovyRad / 2.0f);
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (zfar + znear) / (znear - zfar);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * zfar * znear) / (znear - zfar);
    return r;
}

static mat4 mat4_lookAt(vec3 eye, vec3 center, vec3 up) {
    vec3 f = vec3_normalize(vec3_sub(center, eye));
    vec3 s = vec3_normalize(vec3_cross(f, up));
    vec3 u = vec3_cross(s, f);

    mat4 r = mat4_identity();
    r.m[0] = s.x; r.m[4] = s.y; r.m[8]  = s.z;
    r.m[1] = u.x; r.m[5] = u.y; r.m[9]  = u.z;
    r.m[2] = -f.x; r.m[6] = -f.y; r.m[10] = -f.z;
    r.m[12] = -vec3_dot(s, eye);
    r.m[13] = -vec3_dot(u, eye);
    r.m[14] =  vec3_dot(f, eye);
    return r;
}

/* Matriz normal (transposta da inversa da parte 3x3 do model).
 * Para o caso comum sem escala não-uniforme, usamos uma inversão 3x3 completa
 * para robustez (evita distorcer as normais quando há scale). */
static mat4 mat4_normal_matrix(mat4 model) {
    float a00 = model.m[0], a01 = model.m[1], a02 = model.m[2];
    float a10 = model.m[4], a11 = model.m[5], a12 = model.m[6];
    float a20 = model.m[8], a21 = model.m[9], a22 = model.m[10];

    float det = a00 * (a11 * a22 - a12 * a21)
              - a01 * (a10 * a22 - a12 * a20)
              + a02 * (a10 * a21 - a11 * a20);

    mat4 r = mat4_identity();
    if (fabsf(det) < 1e-8f) return r; /* fallback: identidade */

    float invDet = 1.0f / det;

    /* Inversa 3x3 */
    float i00 =  (a11 * a22 - a12 * a21) * invDet;
    float i01 = -(a01 * a22 - a02 * a21) * invDet;
    float i02 =  (a01 * a12 - a02 * a11) * invDet;
    float i10 = -(a10 * a22 - a12 * a20) * invDet;
    float i11 =  (a00 * a22 - a02 * a20) * invDet;
    float i12 = -(a00 * a12 - a02 * a10) * invDet;
    float i20 =  (a10 * a21 - a11 * a20) * invDet;
    float i21 = -(a00 * a21 - a01 * a20) * invDet;
    float i22 =  (a00 * a11 - a01 * a10) * invDet;

    /* Transposta da inversa */
    r.m[0] = i00; r.m[1] = i10; r.m[2] = i20;
    r.m[4] = i01; r.m[5] = i11; r.m[6] = i21;
    r.m[8] = i02; r.m[9] = i12; r.m[10] = i22;
    return r;
}

#endif /* MYMATH_H */
