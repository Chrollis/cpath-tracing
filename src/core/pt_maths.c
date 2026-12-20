#include "pt_maths.h"
#include "pt_assert.h"
#include <math.h>
#include <memory.h>
#include <stddef.h>

const PT_Matrix4D PT_MATRIX4D_IDENTITY = {
    {1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 0.0, 1.0}};

PT_Vector2D pt_vector2d_add(PT_Vector2D a, PT_Vector2D b) {
    return (PT_Vector2D){a.x + b.x, a.y + b.y};
}

PT_Vector2D pt_vector2d_sub(PT_Vector2D a, PT_Vector2D b) {
    return (PT_Vector2D){a.x - b.x, a.y - b.y};
}

PT_Vector2D pt_vector2d_mul(PT_Vector2D v, double scalar) {
    return (PT_Vector2D){v.x * scalar, v.y * scalar};
}

PT_Vector2D pt_vector2d_div(PT_Vector2D v, double scalar) {
    PT_ASSERT(fabs(scalar) > PT_EPS);
    return pt_vector2d_mul(v, 1.0 / scalar);
}

double pt_vector2d_dot(PT_Vector2D a, PT_Vector2D b) {
    return a.x * b.x + a.y * b.y;
}

double pt_vector2d_cross(PT_Vector2D a, PT_Vector2D b) {
    return a.x * b.y - a.y * b.x;
}

double pt_vector2d_norm(PT_Vector2D v) {
    return sqrt(pt_vector2d_dot(v, v));
}

PT_Vector2D pt_vector2d_unit(PT_Vector2D v) {
    return pt_vector2d_div(v, pt_vector2d_norm(v));
}

bool pt_vector2d_eq(PT_Vector2D a, PT_Vector2D b) {
    return fabs(a.x - b.x) <= PT_EPS && fabs(a.y - b.y) <= PT_EPS;
}

PT_Vector3D pt_vector3d_add(PT_Vector3D a, PT_Vector3D b) {
    return (PT_Vector3D){a.x + b.x, a.y + b.y, a.z + b.z};
}

PT_Vector3D pt_vector3d_sub(PT_Vector3D a, PT_Vector3D b) {
    return (PT_Vector3D){a.x - b.x, a.y - b.y, a.z - b.z};
}

PT_Vector3D pt_vector3d_mul(PT_Vector3D v, double scalar) {
    return (PT_Vector3D){v.x * scalar, v.y * scalar, v.z * scalar};
}

PT_Vector3D pt_vector3d_div(PT_Vector3D v, double scalar) {
    PT_ASSERT(fabs(scalar) > PT_EPS);
    return pt_vector3d_mul(v, 1.0 / scalar);
}

double pt_vector3d_dot(PT_Vector3D a, PT_Vector3D b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

PT_Vector3D pt_vector3d_cross(PT_Vector3D a, PT_Vector3D b) {
    return (PT_Vector3D){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x,
    };
}

double pt_vector3d_norm(PT_Vector3D v) {
    return sqrt(pt_vector3d_dot(v, v));
}

PT_Vector3D pt_vector3d_unit(PT_Vector3D v) {
    return pt_vector3d_div(v, pt_vector3d_norm(v));
}

bool pt_vector3d_eq(PT_Vector3D a, PT_Vector3D b) {
    return fabs(a.x - b.x) <= PT_EPS && fabs(a.y - b.y) <= PT_EPS && fabs(a.z - b.z) <= PT_EPS;
}

PT_Vector3D pt_vector3d_from_homogeneous(PT_Vector4D homogeneous) {
    PT_ASSERT(fabs(homogeneous.w) > PT_EPS);
    double inverse_w = 1.0 / homogeneous.w;
    return (PT_Vector3D){
        homogeneous.x * inverse_w,
        homogeneous.y * inverse_w,
        homogeneous.z * inverse_w,
    };
}

PT_Vector4D pt_vector4d_add(PT_Vector4D a, PT_Vector4D b) {
    return (PT_Vector4D){
        a.x + b.x,
        a.y + b.y,
        a.z + b.z,
        a.w + b.w,
    };
}

PT_Vector4D pt_vector4d_sub(PT_Vector4D a, PT_Vector4D b) {
    return (PT_Vector4D){
        a.x - b.x,
        a.y - b.y,
        a.z - b.z,
        a.w - b.w,
    };
}

PT_Vector4D pt_vector4d_mul(PT_Vector4D v, double scalar) {
    return (PT_Vector4D){
        v.x * scalar,
        v.y * scalar,
        v.z * scalar,
        v.w * scalar,
    };
}

PT_Vector4D pt_vector4d_div(PT_Vector4D v, double scalar) {
    PT_ASSERT(fabs(scalar) > PT_EPS);
    return pt_vector4d_mul(v, 1.0 / scalar);
}

double pt_vector4d_dot(PT_Vector4D a, PT_Vector4D b) {
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

double pt_vector4d_norm(PT_Vector4D v) {
    return sqrt(pt_vector4d_dot(v, v));
}

PT_Vector4D pt_vector4d_unit(PT_Vector4D v) {
    return pt_vector4d_div(v, pt_vector4d_norm(v));
}

bool pt_vector4d_eq(PT_Vector4D a, PT_Vector4D b) {
    return fabs(a.x - b.x) <= PT_EPS && fabs(a.y - b.y) <= PT_EPS && fabs(a.z - b.z) <= PT_EPS &&
           fabs(a.w - b.w) <= PT_EPS;
}

PT_Vector4D pt_vector4d_from_euclidean(PT_Vector3D euclidean) {
    return (PT_Vector4D){euclidean.x, euclidean.y, euclidean.z, 1.0};
}

PT_Vector4D pt_vector4d_quaternion_mul(PT_Vector4D a, PT_Vector4D b) {
    return (PT_Vector4D){
        a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
        a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
        a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
        a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z,
    };
}

PT_Vector4D pt_vector4d_quaternion_conjugate(PT_Vector4D q) {
    return (PT_Vector4D){-q.x, -q.y, -q.z, q.w};
}

PT_Vector4D pt_vector4d_quaternion_from_axis_and_angle(PT_Vector3D axis, double angle) {
    PT_Vector3D normalized_axis = pt_vector3d_unit(axis);
    double half_angle = angle * 0.5;
    double sin_half_angle = sin(half_angle);
    return (PT_Vector4D){
        normalized_axis.x * sin_half_angle,
        normalized_axis.y * sin_half_angle,
        normalized_axis.z * sin_half_angle,
        cos(half_angle),
    };
}

PT_Vector3D pt_vector4d_quaternion_rotate(PT_Vector4D q, PT_Vector3D vector) {
    PT_Vector4D normalized_q = pt_vector4d_unit(q);
    PT_Vector4D vector_q = (PT_Vector4D){vector.x, vector.y, vector.z, 0.0};
    PT_Vector4D rotated = pt_vector4d_quaternion_mul(
        pt_vector4d_quaternion_mul(normalized_q, vector_q), pt_vector4d_quaternion_conjugate(normalized_q));
    return (PT_Vector3D){rotated.x, rotated.y, rotated.z};
}

PT_Matrix4D pt_matrix4d_from_array(const double data[16]) {
    PT_Matrix4D matrix;
    memcpy(matrix.data, data, sizeof(matrix.data));
    return matrix;
}

double pt_matrix4d_get(const PT_Matrix4D* matrix, int row, int col) {
    PT_ASSERT(matrix != NULL);
    PT_ASSERT(row >= 0 && row < 4 && col >= 0 && col < 4);
    return matrix->data[row * 4 + col];
}

PT_Matrix4D pt_matrix4d_add(const PT_Matrix4D* a, const PT_Matrix4D* b) {
    PT_ASSERT(a != NULL && b != NULL);
    PT_Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = a->data[i] + b->data[i];
    }
    return result;
}

PT_Matrix4D pt_matrix4d_sub(const PT_Matrix4D* a, const PT_Matrix4D* b) {
    PT_ASSERT(a != NULL && b != NULL);
    PT_Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = a->data[i] - b->data[i];
    }
    return result;
}

PT_Matrix4D pt_matrix4d_mul(const PT_Matrix4D* matrix, double scalar) {
    PT_ASSERT(matrix != NULL);
    PT_Matrix4D result;
    for (int i = 0; i < 16; ++i) {
        result.data[i] = matrix->data[i] * scalar;
    }
    return result;
}

PT_Matrix4D pt_matrix4d_div(const PT_Matrix4D* matrix, double scalar) {
    PT_ASSERT(matrix != NULL);
    PT_ASSERT(fabs(scalar) > PT_EPS);
    return pt_matrix4d_mul(matrix, 1.0 / scalar);
}

PT_Matrix4D pt_matrix4d_transform_mat(const PT_Matrix4D* a, const PT_Matrix4D* b) {
    PT_ASSERT(a != NULL && b != NULL);
    PT_Matrix4D result;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            result.data[i * 4 + j] = a->data[i * 4] * b->data[j] + a->data[i * 4 + 1] * b->data[4 + j] +
                                     a->data[i * 4 + 2] * b->data[8 + j] + a->data[i * 4 + 3] * b->data[12 + j];
        }
    }
    return result;
}

PT_Vector4D pt_matrix4d_transform_vec(const PT_Matrix4D* matrix, PT_Vector4D vector) {
    PT_ASSERT(matrix != NULL);
    return (PT_Vector4D){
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

bool pt_matrix4d_eq(const PT_Matrix4D* a, const PT_Matrix4D* b) {
    PT_ASSERT(a != NULL && b != NULL);
    for (int i = 0; i < 16; ++i) {
        if (fabs(a->data[i] - b->data[i]) > PT_EPS) {
            return false;
        }
    }
    return true;
}

PT_Matrix4D pt_matrix4d_transpose(const PT_Matrix4D* matrix) {
    PT_ASSERT(matrix != NULL);
    PT_Matrix4D ans = pt_matrix4d_from_array(matrix->data);
    for (int i = 0; i < 4; ++i) {
        for (int j = i + 1; j < 4; ++j) {
            double tmp = ans.data[i * 4 + j];
            ans.data[i * 4 + j] = ans.data[j * 4 + i];
            ans.data[j * 4 + i] = tmp;
        }
    }
    return ans;
}

PT_Vector3D pt_reflect(PT_Vector3D incoming, PT_Vector3D normal) {
    return pt_vector3d_sub(incoming, pt_vector3d_mul(normal, 2.0 * pt_vector3d_dot(incoming, normal)));
}

PT_Vector3D pt_reflect_view(PT_Vector3D view_dir, PT_Vector3D normal) {
    return pt_vector3d_sub(pt_vector3d_mul(normal, 2.0 * pt_vector3d_dot(view_dir, normal)), view_dir);
}

bool pt_refract(PT_Vector3D vector, PT_Vector3D normal, double eta, PT_Vector3D* refracted) {
    PT_ASSERT(refracted != NULL);
    double dt = pt_vector3d_dot(vector, normal);
    double discriminant = 1.0 - eta * eta * (1.0 - dt * dt);
    if (discriminant <= PT_EPS) {
        return false;
    }

    *refracted = pt_vector3d_sub(
        pt_vector3d_mul(pt_vector3d_sub(vector, pt_vector3d_mul(normal, dt)), eta),
        pt_vector3d_mul(normal, sqrt(discriminant)));
    return true;
}

double pt_schlick(double cosine, double refraction_index) {
    double t = (1.0 - refraction_index) / (1.0 + refraction_index);
    double r0 = t * t;
    return r0 + (1.0 - r0) * pow(1.0 - cosine, 5.0);
}

double pt_clamp(double value, double mn, double mx) {
    return fmax(mn, fmin(value, mx));
}