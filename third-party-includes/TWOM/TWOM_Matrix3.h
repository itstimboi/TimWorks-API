#ifndef TWOM_MATRIX3_H
#define TWOM_MATRIX3_H

#include <TWOM/TWOM.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWOM_Matrix3
{
    float m[9];
} TWOM_Matrix3;

/* Construction */
TWOM_Matrix3 TWOM_Matrix3Identity(void);
TWOM_Matrix3 TWOM_Matrix3Zero(void);
TWOM_Matrix3 TWOM_Matrix3Make(const float values[9]);

/* Transform matrices */
TWOM_Matrix3 TWOM_Matrix3Translation(float x, float y);
TWOM_Matrix3 TWOM_Matrix3Scale(float x, float y);
TWOM_Matrix3 TWOM_Matrix3Rotation(float radians);

/* Arithmetic */
TWOM_Matrix3 TWOM_Matrix3Add(TWOM_Matrix3 a, TWOM_Matrix3 b);
TWOM_Matrix3 TWOM_Matrix3Sub(TWOM_Matrix3 a, TWOM_Matrix3 b);
TWOM_Matrix3 TWOM_Matrix3Mul(TWOM_Matrix3 a, TWOM_Matrix3 b);
TWOM_Matrix3 TWOM_Matrix3ScaleScalar(TWOM_Matrix3 m, float scalar);

/* Operations */
TWOM_Matrix3 TWOM_Matrix3Transpose(TWOM_Matrix3 m);
float TWOM_Matrix3Determinant(TWOM_Matrix3 m);
int TWOM_Matrix3Inverse(TWOM_Matrix3 m, TWOM_Matrix3* out);

/* Transformation */
TWOM_Vector2 TWOM_Matrix3TransformPoint(
    TWOM_Matrix3 m,
    TWOM_Vector2 point);

TWOM_Vector2 TWOM_Matrix3TransformVector(
    TWOM_Matrix3 m,
    TWOM_Vector2 vector);

/* Utility */
int TWOM_Matrix3Equal(TWOM_Matrix3 a, TWOM_Matrix3 b);

#ifdef __cplusplus
}
#endif

#endif