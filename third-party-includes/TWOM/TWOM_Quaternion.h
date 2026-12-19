#ifndef TWOM_QUATERNION_H
#define TWOM_QUATERNION_H

#ifdef __cplusplus
extern "C" {
#endif

#include "TWOM.h"

typedef TWOM_Vector4 TWOM_Quaternion;

TWOM_Quaternion TWOM_Quaternion_Identity(void);

TWOM_Quaternion TWOM_QuaternionMake(float x, float y, float z, float w);
TWOM_Quaternion TWOM_QuaternionZero(void);
TWOM_Quaternion TWOM_QuaternionOne(void);

TWOM_Quaternion TWOM_QuaternionAdd(
    TWOM_Quaternion a, TWOM_Quaternion b);

TWOM_Quaternion TWOM_QuaternionSub(
    TWOM_Quaternion a, TWOM_Quaternion b);

TWOM_Quaternion TWOM_QuaternionMul(
    TWOM_Quaternion a, TWOM_Quaternion b);

TWOM_Quaternion TWOM_QuaternionScale(
    TWOM_Quaternion q, float s);

float TWOM_QuaternionLength(TWOM_Quaternion q);

TWOM_Quaternion TWOM_QuaternionNormalize(TWOM_Quaternion q);

TWOM_Quaternion TWOM_QuaternionConjugate(TWOM_Quaternion q);

TWOM_Quaternion TWOM_QuaternionInverse(TWOM_Quaternion q);

TWOM_Vector3 TWOM_QuaternionRotateVector3(
    TWOM_Quaternion q, TWOM_Vector3 v);

TWOM_Quaternion TWOM_QuaternionLerp(
    TWOM_Quaternion a, TWOM_Quaternion b, float t);

TWOM_Quaternion TWOM_QuaternionSlerp(
    TWOM_Quaternion a, TWOM_Quaternion b, float t);

#ifdef __cplusplus
}
#endif

#endif