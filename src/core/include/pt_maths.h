#ifndef PT_MATHS_H
#define PT_MATHS_H

#include <stdbool.h>

#define PT_EPS 1e-8
#define PT_PI 3.14159265358979323846

typedef struct PT_Vector2D {
    double x;
    double y;
} PT_Vector2D;

typedef struct PT_Vector3D {
    double x;
    double y;
    double z;
} PT_Vector3D;

typedef struct PT_Vector4D {
    double x;
    double y;
    double z;
    double w;
} PT_Vector4D;

typedef struct PT_Matrix4D {
    double data[16];
} PT_Matrix4D;

PT_Vector2D pt_vector2d_add(PT_Vector2D a, PT_Vector2D b);
PT_Vector2D pt_vector2d_sub(PT_Vector2D a, PT_Vector2D b);
PT_Vector2D pt_vector2d_mul(PT_Vector2D v, double scalar);
PT_Vector2D pt_vector2d_div(PT_Vector2D v, double scalar);
double pt_vector2d_dot(PT_Vector2D a, PT_Vector2D b);
double pt_vector2d_cross(PT_Vector2D a, PT_Vector2D b);
double pt_vector2d_norm(PT_Vector2D v);
PT_Vector2D pt_vector2d_unit(PT_Vector2D v);
bool pt_vector2d_eq(PT_Vector2D a, PT_Vector2D b);

PT_Vector3D pt_vector3d_add(PT_Vector3D a, PT_Vector3D b);
PT_Vector3D pt_vector3d_sub(PT_Vector3D a, PT_Vector3D b);
PT_Vector3D pt_vector3d_mul(PT_Vector3D v, double scalar);
PT_Vector3D pt_vector3d_div(PT_Vector3D v, double scalar);
double pt_vector3d_dot(PT_Vector3D a, PT_Vector3D b);
PT_Vector3D pt_vector3d_cross(PT_Vector3D a, PT_Vector3D b);
double pt_vector3d_norm(PT_Vector3D v);
PT_Vector3D pt_vector3d_unit(PT_Vector3D v);
bool pt_vector3d_eq(PT_Vector3D a, PT_Vector3D b);
PT_Vector3D pt_vector3d_from_homogeneous(PT_Vector4D homogeneous);

PT_Vector4D pt_vector4d_add(PT_Vector4D a, PT_Vector4D b);
PT_Vector4D pt_vector4d_sub(PT_Vector4D a, PT_Vector4D b);
PT_Vector4D pt_vector4d_mul(PT_Vector4D v, double scalar);
PT_Vector4D pt_vector4d_div(PT_Vector4D v, double scalar);
double pt_vector4d_dot(PT_Vector4D a, PT_Vector4D b);
double pt_vector4d_norm(PT_Vector4D v);
PT_Vector4D pt_vector4d_unit(PT_Vector4D v);
bool pt_vector4d_eq(PT_Vector4D a, PT_Vector4D b);
PT_Vector4D pt_vector4d_from_euclidean(PT_Vector3D euclidean);

PT_Vector4D pt_vector4d_quaternion_mul(PT_Vector4D a, PT_Vector4D b);
PT_Vector4D pt_vector4d_quaternion_conjugate(PT_Vector4D q);
PT_Vector4D pt_vector4d_quaternion_from_axis_and_angle(PT_Vector3D axis, double angle);
PT_Vector3D pt_vector4d_quaternion_rotate(PT_Vector4D q, PT_Vector3D vector);

extern const PT_Matrix4D PT_MATRIX4D_IDENTITY;

PT_Matrix4D pt_matrix4d_from_array(const double data[16]);
double pt_matrix4d_get(const PT_Matrix4D* matrix, int row, int col);
PT_Matrix4D pt_matrix4d_add(const PT_Matrix4D* a, const PT_Matrix4D* b);
PT_Matrix4D pt_matrix4d_sub(const PT_Matrix4D* a, const PT_Matrix4D* b);
PT_Matrix4D pt_matrix4d_mul(const PT_Matrix4D* matrix, double scalar);
PT_Matrix4D pt_matrix4d_div(const PT_Matrix4D* matrix, double scalar);
PT_Matrix4D pt_matrix4d_transform_mat(const PT_Matrix4D* a, const PT_Matrix4D* b);
PT_Vector4D pt_matrix4d_transform_vec(const PT_Matrix4D* matrix, PT_Vector4D vector);
bool pt_matrix4d_eq(const PT_Matrix4D* a, const PT_Matrix4D* b);
PT_Matrix4D pt_matrix4d_transpose(const PT_Matrix4D* matrix);

PT_Vector3D pt_reflect(PT_Vector3D incoming, PT_Vector3D normal);
PT_Vector3D pt_reflect_view(PT_Vector3D view_dir, PT_Vector3D normal);
bool pt_refract(PT_Vector3D vector, PT_Vector3D normal, double eta, PT_Vector3D* refracted);
double pt_schlick(double cosine, double refraction_index);
double pt_clamp(double value, double mn, double mx);

#endif  // PT_MATHS_H
