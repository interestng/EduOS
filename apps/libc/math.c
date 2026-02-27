#include "math.h"

// Minimal math implementations
// Doom primarily uses integer/fixed-point math with precomputed sin/cos tables.
// These are rough implementations sufficient for Doom's non-critical float uses.

double floor(double x) {
    int i = (int)x;
    return (x < 0 && x != (double)i) ? (double)(i - 1) : (double)i;
}

double ceil(double x) {
    int i = (int)x;
    return (x > 0 && x != (double)i) ? (double)(i + 1) : (double)i;
}

// Newton's method square root (sufficient accuracy for Doom)
double sqrt(double x) {
    if (x <= 0) return 0;
    double guess = x / 2.0;
    for (int i = 0; i < 20; i++) {
        guess = (guess + x / guess) / 2.0;
    }
    return guess;
}

// Taylor series approximations (good enough for Doom's limited float math)
double sin(double x) {
    // Reduce to [-pi, pi]
    while (x > M_PI) x -= 2 * M_PI;
    while (x < -M_PI) x += 2 * M_PI;
    // Taylor series: x - x^3/6 + x^5/120 - x^7/5040
    double x2 = x * x;
    double x3 = x2 * x;
    double x5 = x3 * x2;
    double x7 = x5 * x2;
    return x - x3/6.0 + x5/120.0 - x7/5040.0;
}

double cos(double x) {
    return sin(x + M_PI / 2.0);
}

double atan2(double y, double x) {
    // Simple approximation
    if (x == 0.0) {
        if (y > 0) return M_PI / 2.0;
        if (y < 0) return -M_PI / 2.0;
        return 0.0;
    }
    double a = y / x;
    double r = a - (a*a*a)/3.0 + (a*a*a*a*a)/5.0;
    if (x < 0) {
        if (y >= 0) r += M_PI;
        else r -= M_PI;
    }
    return r;
}

double log(double x) {
    if (x <= 0) return -1e30;
    // Simple approximation using ln(x) ≈ 2 * atanh((x-1)/(x+1))
    double r = (x - 1.0) / (x + 1.0);
    double r2 = r * r;
    return 2.0 * r * (1.0 + r2/3.0 + r2*r2/5.0 + r2*r2*r2/7.0);
}

double pow(double x, double y) {
    // Only handles integer exponents properly (which is what Doom mostly uses)
    if (y == 0.0) return 1.0;
    if (y == 1.0) return x;
    if (y == 2.0) return x * x;
    // For non-integer, fall back to exp(y*ln(x))
    // But since we don't have exp, just do repeated multiplication for positive int y
    int n = (int)y;
    double result = 1.0;
    double base = x;
    if (n < 0) { base = 1.0 / x; n = -n; }
    for (int i = 0; i < n; i++) result *= base;
    return result;
}
