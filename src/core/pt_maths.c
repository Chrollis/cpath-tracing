#include "pt_maths.h"
#include <assert.h>
#include <math.h>
#include <memory.h>
#include <stddef.h>

Vector2D vector2d_add(Vector2D a, Vector2D b) {
    return (Vector2D){a.x + b.x, a.y + b.y};
}

Vector2D vector2d_sub(Vector2D a, Vector2D b) {
    return (Vector2D){a.x - b.x, a.y - b.y};
}

Vector2D vector2d_mul(Vector2D v, double scalar) {
    return (Vector2D){v.x * scalar, v.y * scalar};
}

Vector2D vector2d_div(Vector2D v, double scalar) {
    assert(fabs(scalar) > EPS);
    return vector2d_mul(v, 1.0 / scalar);
}

double vector2d_dot(Vector2D a, Vector2D b) {
    return a.x * b.x + a.y * b.y;
}

double vector2d_cross(Vector2D a, Vector2D b) {
    return a.x * b.y - a.y * b.x;
}

double vector2d_norm(Vector2D v) {
    return sqrt(vector2d_dot(v, v));
}

Vector2D vector2d_unit(Vector2D v) {
    return vector2d_div(v, vector2d_norm(v));
}

bool vector2d_eq(Vector2D a, Vector2D b) {
    return fabs(a.x - b.x) <= EPS && fabs(a.y - b.y) <= EPS;
}

Vector3D vector3d_add(Vector3D a, Vector3D b) {
    return (Vector3D){a.x + b.x, a.y + b.y, a.z + b.z};
}

Vector3D vector3d_sub(Vector3D a, Vector3D b) {
    return (Vector3D){a.x - b.x, a.y - b.y, a.z - b.z};
}

Vector3D vector3d_mul(Vector3D v, double scalar) {
    return (Vector3D){v.x * scalar, v.y * scalar, v.z * scalar};
}

Vector3D vector3d_div(Vector3D v, double scalar) {
    assert(fabs(scalar) > EPS);
    return vector3d_mul(v, 1.0 / scalar);
}

double vector3d_dot(Vector3D a, Vector3D b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vector3D vector3d_cross(Vector3D a, Vector3D b) {
    return (Vector3D){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

double vector3d_norm(Vector3D v) {
    return sqrt(vector3d_dot(v, v));
}

Vector3D vector3d_unit(Vector3D v) {
    return vector3d_div(v, vector3d_norm(v));
}

bool vector3d_eq(Vector3D a, Vector3D b) {
    return fabs(a.x - b.x) <= EPS && fabs(a.y - b.y) <= EPS && fabs(a.z - b.z) <= EPS;
}

Vector3D vector3d_from_homogeneous(Vector4D homogeneous) {
    assert(fabs(homogeneous.w) > EPS);
    double inverse_w = 1.0 / homogeneous.w;
    return (Vector3D){
        homogeneous.x * inverse_w,
        homogeneous.y * inverse_w,
        homogeneous.z * inverse_w,
    };
}

Vector4D vector4d_add(Vector4D a, Vector4D b) {
    return (Vector4D){
        a.x + b.x,
        a.y + b.y,
        a.z + b.z,
        a.w + b.w,
    };
}

Vector4D vector4d_sub(Vector4D a, Vector4D b) {
    return (Vector4D){
        a.x - b.x,
        a.y - b.y,
        a.z - b.z,
        a.w - b.w,
    };
}

Vector4D vector4d_mul(Vector4D v, double scalar) {
    return (Vector4D){
        v.x * scalar,
        v.y * scalar,
        v.z * scalar,
        v.w * scalar,
    };
}

Vector4D vector4d_div(Vector4D v, double scalar) {
    assert(fabs(scalar) > EPS);
    return vector4d_mul(v, 1.0 / scalar);
}

double vector4d_dot(Vector4D a, Vector4D b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

double vector4d_norm(Vector4D v) {
    return sqrt(vector4d_dot(v, v));
}

Vector4D vector4d_unit(Vector4D v) {
    return vector4d_div(v, vector4d_norm(v));
}

bool vector4d_eq(Vector4D a, Vector4D b) {
    return fabs(a.x - b.x) <= EPS && fabs(a.y - b.y) <= EPS && fabs(a.z - b.z) <= EPS && fabs(a.w - b.w) <= EPS;
}

Vector4D vector4d_from_euclidean(Vector3D euclidean) {
    return (Vector4D){euclidean.x, euclidean.y, euclidean.z, 1.0};
}

Vector4D vector4d_quaternion_mul(Vector4D a, Vector4D b) {
    return (Vector4D){
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

Vector4D vector4d_quaternion_conjugate(Vector4D q) {
    return (Vector4D){-q.x, -q.y, -q.z, q.w};
}

Vector4D vector4d_quaternion_from_axis_and_angle(Vector3D axis, double angle) {
    Vector3D normalized_axis = vector3d_unit(axis);
    double half_angle = angle * 0.5;
    double sin_half_angle = sin(half_angle);
    return (Vector4D){
        normalized_axis.x * sin_half_angle,
        normalized_axis.y * sin_half_angle,
        normalized_axis.z * sin_half_angle,
        cos(half_angle),
    };
}

Vector3D vector4d_quaternion_rotate(Vector4D q, Vector3D vector) {
    Vector4D normalized_q = vector4d_unit(q);
    Vector4D vector_q = (Vector4D){vector.x, vector.y, vector.z, 0.0};
    Vector4D rotated = vector4d_quaternion_mul(
        vector4d_quaternion_mul(normalized_q, vector_q), vector4d_quaternion_conjugate(normalized_q));
    return (Vector3D){rotated.x, rotated.y, rotated.z};
}

Matrix4D matrix4d_from_array(const double data[16]) {
    Matrix4D matrix;
    memcpy(matrix.data, data, sizeof(matrix.data));
    return matrix;
}

double matrix4d_get(const Matrix4D* matrix, int row, int col) {
    assert(matrix != NULL);
    assert(row >= 0 && row < 4 && col >= 0 && col < 4);
    return matrix->data[row * 4 + col];
}

Matrix4D matrix4d_add(const Matrix4D* a, const Matrix4D* b) {
    assert(a != NULL && b != NULL);
    Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = a->data[i] + b->data[i];
    }
    return result;
}

Matrix4D matrix4d_sub(const Matrix4D* a, const Matrix4D* b) {
    assert(a != NULL && b != NULL);
    Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = a->data[i] - b->data[i];
    }
    return result;
}

Matrix4D matrix4d_mul(const Matrix4D* matrix, double scalar) {
    assert(matrix != NULL);
    Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = matrix->data[i] * scalar;
    }
    return result;
}

Matrix4D matrix4d_div(const Matrix4D* matrix, double scalar) {
    assert(matrix != NULL);
    assert(fabs(scalar) > EPS);
    return matrix4d_mul(matrix, 1.0 / scalar);
}

Matrix4D matrix4d_transform_mat(const Matrix4D* a, const Matrix4D* b) {
    assert(a != NULL && b != NULL);
    Matrix4D result;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result.data[i * 4 + j] = a->data[i * 4] * b->data[j] + a->data[i * 4 + 1] * b->data[4 + j] +
                                     a->data[i * 4 + 2] * b->data[8 + j] + a->data[i * 4 + 3] * b->data[12 + j];
        }
    }
    return result;
}

Vector4D matrix4d_transform_vec(const Matrix4D* matrix, Vector4D vector) {
    assert(matrix != NULL);
    return (Vector4D){
        matrix->data[0] * vector.x + matrix->data[1] * vector.y + matrix->data[2] * vector.z +
            matrix->data[3] * vector.w,
        matrix->data[4] * vector.x + matrix->data[5] * vector.y + matrix->data[6] * vector.z +
            matrix->data[7] * vector.w,
        matrix->data[8] * vector.x + matrix->data[9] * vector.y + matrix->data[10] * vector.z +
            matrix->data[11] * vector.w,
        matrix->data[12] * vector.x + matrix->data[13] * vector.y + matrix->data[14] * vector.z +
            matrix->data[15] * vector.w,
    };
}

bool matrix4d_eq(const Matrix4D* a, const Matrix4D* b) {
    assert(a != NULL && b != NULL);
    for (int i = 0; i < 16; ++i) {
        if (fabs(a->data[i] - b->data[i]) > EPS) {
            return false;
        }
    }
    return true;
}

Vector3D reflect(Vector3D vector, Vector3D normal) {
    return vector3d_sub(vector, vector3d_mul(normal, 2.0 * vector3d_dot(vector, normal)));
}

bool refract(Vector3D vector, Vector3D normal, double ni_over_nt, Vector3D* refracted) {
    assert(refracted != NULL);
    double dt = vector3d_dot(vector, normal);
    double discriminant = 1.0 - ni_over_nt * ni_over_nt * (1.0 - dt * dt);
    if (discriminant <= EPS) {
        return false;
    }

    *refracted = vector3d_sub(
        vector3d_mul(vector3d_sub(vector, vector3d_mul(normal, dt)), ni_over_nt),
        vector3d_mul(normal, sqrt(discriminant)));
    return true;
}

double schlick(double cosine, double refraction_index) {
    double t = (1.0 - refraction_index) / (1.0 + refraction_index);
    double r0 = t * t;
    return r0 + (1.0 - r0) * pow(1.0 - cosine, 5.0);
}

double clamp(double value, double mn, double mx) {
    return fmax(mn, fmin(value, mx));
}