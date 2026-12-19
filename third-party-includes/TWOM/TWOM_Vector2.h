#ifndef TWOM_VECTOR2_H
#define TWOM_VECTOR2_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TWOM_Vector2
{
    float x;
    float y;
} TWOM_Vector2;

TWOM_Vector2 TWOM_Vector2Make(float x, float y);
TWOM_Vector2 TWOM_Vector2Zero(void);
TWOM_Vector2 TWOM_Vector2One(void);

TWOM_Vector2 TWOM_Vector2Add(TWOM_Vector2 a, TWOM_Vector2 b);
TWOM_Vector2 TWOM_Vector2Sub(TWOM_Vector2 a, TWOM_Vector2 b);
TWOM_Vector2 TWOM_Vector2Mul(TWOM_Vector2 a, TWOM_Vector2 b);
TWOM_Vector2 TWOM_Vector2Div(TWOM_Vector2 a, TWOM_Vector2 b);
TWOM_Vector2 TWOM_Vector2Scale(TWOM_Vector2 v, float scalar);
TWOM_Vector2 TWOM_Vector2Negate(TWOM_Vector2 v);

float TWOM_Vector2Length(TWOM_Vector2 v);
float TWOM_Vector2LengthSqr(TWOM_Vector2 v);
TWOM_Vector2 TWOM_Vector2Normalize(TWOM_Vector2 v);

float TWOM_Vector2Dot(TWOM_Vector2 a, TWOM_Vector2 b);
float TWOM_Vector2Distance(TWOM_Vector2 a, TWOM_Vector2 b);
float TWOM_Vector2DistanceSqr(TWOM_Vector2 a, TWOM_Vector2 b);
float TWOM_Vector2Cross(TWOM_Vector2 a, TWOM_Vector2 b);
TWOM_Vector2 TWOM_Vector2Perpendicular(TWOM_Vector2 v);
TWOM_Vector2 TWOM_Vector2Reflect(TWOM_Vector2 v, TWOM_Vector2 normal);
TWOM_Vector2 TWOM_Vector2Project(TWOM_Vector2 v, TWOM_Vector2 onto);

TWOM_Vector2 TWOM_Vector2Lerp(TWOM_Vector2 a, TWOM_Vector2 b, float t);
TWOM_Vector2 TWOM_Vector2MoveTowards(
    TWOM_Vector2 current,
    TWOM_Vector2 target,
    float maxDistance);

TWOM_Vector2 TWOM_Vector2ClampMagnitude(TWOM_Vector2 v, float maxLength);

int TWOM_Vector2Equal(TWOM_Vector2 a, TWOM_Vector2 b);
float TWOM_Vector2Angle(TWOM_Vector2 a, TWOM_Vector2 b);

#ifdef __cplusplus
}
#endif

#endif