#ifndef TWOM_VECTOR3_H
#define TWOM_VECTOR3_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWOM_Vector3
{
    float x;
    float y;
    float z;
} TWOM_Vector3;

/* Construction */
TWOM_Vector3 TWOM_Vector3Make(float x, float y, float z);
TWOM_Vector3 TWOM_Vector3Zero(void);
TWOM_Vector3 TWOM_Vector3One(void);

/* Arithmetic */
TWOM_Vector3 TWOM_Vector3Add(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Sub(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Mul(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Div(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Scale(TWOM_Vector3 v, float scalar);
TWOM_Vector3 TWOM_Vector3Negate(TWOM_Vector3 v);

/* Magnitude */
float TWOM_Vector3Length(TWOM_Vector3 v);
float TWOM_Vector3LengthSqr(TWOM_Vector3 v);
TWOM_Vector3 TWOM_Vector3Normalize(TWOM_Vector3 v);

/* Geometry */
float TWOM_Vector3Dot(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Cross(TWOM_Vector3 a, TWOM_Vector3 b);
float TWOM_Vector3Distance(TWOM_Vector3 a, TWOM_Vector3 b);
float TWOM_Vector3DistanceSqr(TWOM_Vector3 a, TWOM_Vector3 b);
TWOM_Vector3 TWOM_Vector3Reflect(TWOM_Vector3 v, TWOM_Vector3 normal);
TWOM_Vector3 TWOM_Vector3Project(TWOM_Vector3 v, TWOM_Vector3 onto);

/* Interpolation */
TWOM_Vector3 TWOM_Vector3Lerp(TWOM_Vector3 a, TWOM_Vector3 b, float t);
TWOM_Vector3 TWOM_Vector3MoveTowards(
    TWOM_Vector3 current,
    TWOM_Vector3 target,
    float maxDistance);

/* Utility */
TWOM_Vector3 TWOM_Vector3ClampMagnitude(TWOM_Vector3 v, float maxLength);
int TWOM_Vector3Equal(TWOM_Vector3 a, TWOM_Vector3 b);
float TWOM_Vector3Angle(TWOM_Vector3 a, TWOM_Vector3 b);

#ifdef __cplusplus
}
#endif

#endif