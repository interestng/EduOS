#ifndef _LIBC_MATH_H
#define _LIBC_MATH_H

// Doom uses very minimal math functions.
// Most actual math in Doom is done with fixed-point integer arithmetic.
// We only need the declarations — Doom's lookup tables handle the rest.

#define M_PI 3.14159265358979323846

// Minimal implementations (stubs for what Doom actually needs)
static inline int doom_abs(int x) { return x < 0 ? -x : x; }
static inline double fabs(double x) { return x < 0 ? -x : x; }

// Doom doesn't actually call most float math at runtime 
// (it uses precomputed tables), but these satisfy the compiler.
double floor(double x);
double ceil(double x);
double sqrt(double x);
double sin(double x);
double cos(double x);
double atan2(double y, double x);
double log(double x);
double pow(double x, double y);

#endif
