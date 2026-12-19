#ifndef TWOM_MATRIX4_H
#define TWOM_MATRIX4_H

#include <TWOM/TWOM.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWOM_Matrix4
{
    float m[16];
} TWOM_Matrix4;

/* Construction */
TWOM_Matrix4 TWOM_Matrix4Identity(void);
TWOM_Matrix4 TWOM_Matrix4Zero(void);
TWOM_Matrix4 TWOM_Matrix4Make(const float values[16]);

/* Transform matrices */
TWOM_Matrix4 TWOM_Matrix4Translation(float x, float y, float z);
TWOM_Matrix4 TWOM_Matrix4Scale(float x, float y, float z);

TWOM_Matrix4 TWOM_Matrix4RotationX(float radians);
TWOM_Matrix4 TWOM_Matrix4RotationY(float radians);
TWOM_Matrix4 TWOM_Matrix4RotationZ(float radians);

TWOM_Matrix4 TWOM_Matrix4RotationEuler(
    float xRadians,
    float yRadians,
    float zRadians);

/* Projection */
TWOM_Matrix4 TWOM_Matrix4Perspective(
    float fovRadians,
    float aspect,
    float nearPlane,
    float farPlane);

TWOM_Matrix4 TWOM_Matrix4Orthographic(
    float left,
    float right,
    float bottom,
    float top,
    float nearPlane,
    float farPlane);

/* Arithmetic */
TWOM_Matrix4 TWOM_Matrix4Add(TWOM_Matrix4 a, TWOM_Matrix4 b);
TWOM_Matrix4 TWOM_Matrix4Sub(TWOM_Matrix4 a, TWOM_Matrix4 b);
TWOM_Matrix4 TWOM_Matrix4Mul(TWOM_Matrix4 a, TWOM_Matrix4 b);
TWOM_Matrix4 TWOM_Matrix4ScaleScalar(TWOM_Matrix4 m, float scalar);

/* Operations */
TWOM_Matrix4 TWOM_Matrix4Transpose(TWOM_Matrix4 m);
float TWOM_Matrix4Determinant(TWOM_Matrix4 m);
int TWOM_Matrix4Inverse(TWOM_Matrix4 m, TWOM_Matrix4* out);

/* Transformation */
TWOM_Vector3 TWOM_Matrix4TransformPoint(
    TWOM_Matrix4 m,
    TWOM_Vector3 point);

TWOM_Vector3 TWOM_Matrix4TransformVector(
    TWOM_Matrix4 m,
    TWOM_Vector3 vector);

/* Utility */
int TWOM_Matrix4Equal(TWOM_Matrix4 a, TWOM_Matrix4 b);

#ifdef __cplusplus
}
#endif

#endif