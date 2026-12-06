#include "rmath.h"

/*
 * Taylor series in Horner form, multiplying by constant reciprocals since soft-float division is
 * slow. For |x| up to pi/2 the first dropped term bounds the error: (pi/2)^9 / 9! = 1.6e-4 for sin
 * and (pi/2)^10 / 10! = 2.5e-5 for cos.
 */
static float taylor_sin(float x) {
    const float x2 = x * x;
    /* x - x^3/3! + x^5/5! - x^7/7! */
    return x * (1.0f -
                x2 * (1.0f / 6.0f) * (1.0f - x2 * (1.0f / 20.0f) * (1.0f - x2 * (1.0f / 42.0f))));
}

static float taylor_cos(float x) {
    const float x2 = x * x;
    /* 1 - x^2/2! + x^4/4! - x^6/6! + x^8/8! */
    return 1.0f - x2 * 0.5f *
                      (1.0f - x2 * (1.0f / 12.0f) *
                                  (1.0f - x2 * (1.0f / 30.0f) * (1.0f - x2 * (1.0f / 56.0f))));
}

void taylor_sincos(float theta, float *s, float *c) {
    /* Fold theta into [-pi, pi], then into [-pi/2, pi/2] where the series are accurate. */
    theta -= TWO_PI * (float)(int)(theta * (1.0f / TWO_PI));
    if (theta > PI) theta -= TWO_PI;
    if (theta < -PI) theta += TWO_PI;

    float sign = 1.0f;
    if (theta > PI / 2.0f) {
        theta = PI - theta; /* sin(pi - x) = sin x, cos(pi - x) = -cos x */
        sign = -1.0f;
    } else if (theta < -PI / 2.0f) {
        theta = -PI - theta; /* sin(-pi - x) = sin x, cos(-pi - x) = -cos x */
        sign = -1.0f;
    }
    *s = taylor_sin(theta);
    *c = sign * taylor_cos(theta);
}

void skew(const float y[3], float s[3][3]) {
    s[0][0] = 0.0f;
    s[0][1] = -y[2];
    s[0][2] = y[1];
    s[1][0] = y[2];
    s[1][1] = 0.0f;
    s[1][2] = -y[0];
    s[2][0] = -y[1];
    s[2][1] = y[0];
    s[2][2] = 0.0f;
}

void rodrigues(const float y[3], float theta, float r[3][3]) {
    float s[3][3], s2[3][3];
    skew(y, s);
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) {
            s2[i][j] = 0.0f;
            for (int k = 0; k < 3; k++) s2[i][j] += s[i][k] * s[k][j];
        }

    float sin_t, cos_t;
    taylor_sincos(theta, &sin_t, &cos_t);
    const float a = sin_t, b = 1.0f - cos_t;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++) r[i][j] = (i == j ? 1.0f : 0.0f) + a * s[i][j] + b * s2[i][j];
}
