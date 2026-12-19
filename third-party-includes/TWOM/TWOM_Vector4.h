#ifndef TWOM_VECTOR4_H
#define TWOM_VECTOR4_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    float x;
    float y;
    float z;
    float w;
} TWOM_Vector4;

TWOM_Vector4 TWOM_Vector4Make(float x, float y, float z, float w);
TWOM_Vector4 TWOM_Vector4Zero(void);
TWOM_Vector4 TWOM_Vector4One(void);

TWOM_Vector4 TWOM_Vector4Add(TWOM_Vector4 a, TWOM_Vector4 b);
TWOM_Vector4 TWOM_Vector4Sub(TWOM_Vector4 a, TWOM_Vector4 b);
TWOM_Vector4 TWOM_Vector4Mul(TWOM_Vector4 a, TWOM_Vector4 b);
TWOM_Vector4 TWOM_Vector4Div(TWOM_Vector4 a, TWOM_Vector4 b);

TWOM_Vector4 TWOM_Vector4Scale(TWOM_Vector4 v, float scalar);
TWOM_Vector4 TWOM_Vector4Negate(TWOM_Vector4 v);

float TWOM_Vector4Dot(TWOM_Vector4 a, TWOM_Vector4 b);
float TWOM_Vector4Length(TWOM_Vector4 a);
float TWOM_Vector4LengthSqr(TWOM_Vector4 v);
float TWOM_Vector4DistanceSqr(TWOM_Vector4 a, TWOM_Vector4 b);
float TWOM_Vector4Distance(TWOM_Vector4 a, TWOM_Vector4 b);

TWOM_Vector4 TWOM_Vector4Normalize(TWOM_Vector4 a);
TWOM_Vector4 TWOM_Vector4Lerp(TWOM_Vector4 a, TWOM_Vector4 b, float t);
TWOM_Vector4 TWOM_Vector4Cross(TWOM_Vector4 a, TWOM_Vector4 b);
TWOM_Vector4 TWOM_Vector4Reflect(TWOM_Vector4 v, TWOM_Vector4 normal);
TWOM_Vector4 TWOM_Vector4Project(TWOM_Vector4 v, TWOM_Vector4 onto);

TWOM_Vector4 TWOM_Vector4RotateTowards(TWOM_Vector4 current, TWOM_Vector4 target, float maxDistance);
TWOM_Vector4 TWOM_Vector4ClampMagnitude(TWOM_Vector4 v, float maxLength);

int TWOM_Vector4Equal(TWOM_Vector4 a, TWOM_Vector4 b);
float TWOM_Vector4Angle(TWOM_Vector4 a, TWOM_Vector4 b);

#ifdef __cplusplus
}
#endif

#endif