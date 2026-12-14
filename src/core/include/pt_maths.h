#ifndef PT_MATHS_H
#define PT_MATHS_H

#include <stdbool.h>

#define EPS 1e-8
#define PI 3.14159265358979323846

typedef struct {
    double x;
    double y;
} Vector2D;

typedef struct {
    double x;
    double y;
    double z;
} Vector3D;

typedef struct {
    double x;
    double y;
    double z;
    double w;
} Vector4D;

typedef struct {
    double data[16];
} Matrix4D;

Vector2D vector2d_add(Vector2D a, Vector2D b);
Vector2D vector2d_sub(Vector2D a, Vector2D b);
Vector2D vector2d_mul(Vector2D v, double scalar);
Vector2D vector2d_div(Vector2D v, double scalar);
double vector2d_dot(Vector2D a, Vector2D b);
double vector2d_cross(Vector2D a, Vector2D b);
double vector2d_norm(Vector2D v);
Vector2D vector2d_unit(Vector2D v);
bool vector2d_eq(Vector2D a, Vector2D b);

Vector3D vector3d_add(Vector3D a, Vector3D b);
Vector3D vector3d_sub(Vector3D a, Vector3D b);
Vector3D vector3d_mul(Vector3D v, double scalar);
Vector3D vector3d_div(Vector3D v, double scalar);
double vector3d_dot(Vector3D a, Vector3D b);
Vector3D vector3d_cross(Vector3D a, Vector3D b);
double vector3d_norm(Vector3D v);
Vector3D vector3d_unit(Vector3D v);
bool vector3d_eq(Vector3D a, Vector3D b);
Vector3D vector3d_from_homogeneous(Vector4D homogeneous);

Vector4D vector4d_add(Vector4D a, Vector4D b);
Vector4D vector4d_sub(Vector4D a, Vector4D b);
Vector4D vector4d_mul(Vector4D v, double scalar);
Vector4D vector4d_div(Vector4D v, double scalar);
double vector4d_dot(Vector4D a, Vector4D b);
double vector4d_norm(Vector4D v);
Vector4D vector4d_unit(Vector4D v);
bool vector4d_eq(Vector4D a, Vector4D b);
Vector4D vector4d_from_euclidean(Vector3D euclidean);

Vector4D vector4d_quaternion_mul(Vector4D a, Vector4D b);
Vector4D vector4d_quaternion_conjugate(Vector4D q);
Vector4D vector4d_quaternion_from_axis_and_angle(Vector3D axis, double angle);
Vector3D vector4d_quaternion_rotate(Vector4D q, Vector3D vector);

Matrix4D matrix4d_from_array(const double data[16]);
double matrix4d_get(const Matrix4D* matrix, int row, int col);
Matrix4D matrix4d_add(const Matrix4D* a, const Matrix4D* b);
Matrix4D matrix4d_sub(const Matrix4D* a, const Matrix4D* b);
Matrix4D matrix4d_mul(const Matrix4D* matrix, double scalar);
Matrix4D matrix4d_div(const Matrix4D* matrix, double scalar);
Matrix4D matrix4d_transform_mat(const Matrix4D* a, const Matrix4D* b);
Vector4D matrix4d_transform_vec(const Matrix4D* matrix, Vector4D vector);
bool matrix4d_eq(const Matrix4D* a, const Matrix4D* b);

Vector3D reflect(Vector3D vector, Vector3D normal);
bool refract(Vector3D vector, Vector3D normal, double ni_over_nt, Vector3D* refracted);
double schlick(double cosine, double refraction_index);
double clamp(double value, double mn, double mx);

#endif  // PT_MATHS_H
