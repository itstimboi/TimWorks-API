#ifndef TWOM_GENERALMATH_H
#define TWOM_GENERALMATH_H

#ifdef __cplusplus
extern "C" {
#endif

/* Min / Max */
int    TWOM_Mini(int a, int b);
float  TWOM_Minf(float a, float b);
double TWOM_Mind(double a, double b);

int    TWOM_Maxi(int a, int b);
float  TWOM_Maxf(float a, float b);
double TWOM_Maxd(double a, double b);

/* Absolute value */
int    TWOM_Absi(int a);
float  TWOM_Absf(float a);
double TWOM_Absd(double a);

/* Clamp */
int    TWOM_Clampi(int value, int min, int max);
float  TWOM_Clampf(float value, float min, float max);
double TWOM_Clampd(double value, double min, double max);

/* Interpolation */
float  TWOM_Lerpf(float a, float b, float t);
double TWOM_Lerpd(double a, double b, double t);

float  TWOM_InvLerpf(float a, float b, float value);
double TWOM_InvLerpd(double a, double b, double value);

/* Remapping */
float  TWOM_Remapf(float value, float inMin, float inMax,
                   float outMin, float outMax);

double TWOM_Remapd(double value, double inMin, double inMax,
                   double outMin, double outMax);

/* Rounding */
int    TWOM_Roundi(float value);
float  TWOM_Roundf(float value);
double TWOM_Roundd(double value);

/* Sign */
int    TWOM_Signi(int value);
int    TWOM_Signf(float value);
int    TWOM_Signd(double value);

/* Modulo */
int    TWOM_Modi(int a, int b);
float  TWOM_Modf(float a, float b);
double TWOM_Modd(double a, double b);

/* Conversion */
float  TWOM_DegToRadf(float degrees);
double TWOM_DegToRadd(double degrees);

float  TWOM_RadToDegf(float radians);
double TWOM_RadToDegd(double radians);

/* Basic math */
int TWOM_Sqrti(int value);
float  TWOM_Sqrtf(float value);
double TWOM_Sqrtd(double value);

float  TWOM_Powf(float base, float exponent);
double TWOM_Powd(double base, double exponent);

/* Movement */
float  TWOM_Approachf(float current, float target, float amount);
double TWOM_Approachd(double current, double target, double amount);

#ifdef __cplusplus
}
#endif

#endif