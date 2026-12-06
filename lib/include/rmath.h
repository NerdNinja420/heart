#pragma once

/*
 * Small float math for rotations, without libm.
 *
 * sin and cos come from Taylor series, and rotation matrices from the Rodrigues formula
 * R = e^(theta S(y)). Everything is soft-float: Hazard3 has no FPU, so each float add or multiply
 * is a libgcc call. Keep these out of per-pixel loops; build a matrix once per frame and apply it
 * in fixed point instead.
 *
 * Conventions:
 *   - angles are in radians
 *   - vectors are float[3] as (x, y, z)
 *   - matrices are float[3][3], indexed m[row][col], and act on column vectors: v' = R v
 *   - rotations follow the right-hand rule: a positive theta turns counterclockwise when seen
 *     from the tip of the axis looking back at the origin. On the OLED (x right, y down, z into
 *     the screen) a positive theta about the z axis therefore looks clockwise.
 *
 * Typical usage:
 *   static const float z[3] = {0.0f, 0.0f, 1.0f};   // axis into the screen
 *   float r[3][3];
 *   rodrigues(z, PI / 6.0f, r);                     // 30 degrees about z
 *   // rotate (x, y, 0): x' = r[0][0] x + r[0][1] y, y' = r[1][0] x + r[1][1] y
 */

#define PI 3.14159265f
#define TWO_PI 6.28318531f

/* Compute sin(theta) and cos(theta) together, written to *s and *c.
 *
 * theta is folded into [-pi/2, pi/2] using sin(pi - x) = sin x and cos(pi - x) = -cos x, then a
 * degree 7 sin and degree 8 cos Taylor polynomial are evaluated there. The worst-case error is
 * about 1.6e-4 for sin and 2.5e-5 for cos. Costs roughly 15 float operations and no division.
 *
 * Any finite theta works, but float itself loses precision as |theta| grows (about 1e-3 at 1e4), so
 * wrap a growing angle yourself, the way main() uses n % STEPS. */
void taylor_sincos(float theta, float *s, float *c);

/* Write S(y), the skew-symmetric matrix of y, into s:
 *
 *        |  0    -y.z   y.y |
 *   s =  |  y.z   0    -y.x |
 *        | -y.y   y.x   0   |
 *
 * so that S(y) v = y cross v for any vector v. Used by rodrigues(); exposed for anyone who wants
 * the cross product as a matrix. */
void skew(const float y[3], float s[3][3]);

/* Write the rotation by theta about the axis y into r, using the Rodrigues formula
 *
 *   r = e^(theta S(y)) = I + sin(theta) S(y) + (1 - cos(theta)) S(y)^2
 *
 * y must be unit length. It is not normalised here, and a non-unit y gives a matrix that is not a
 * rotation. The transpose of r is the inverse rotation, the same as rodrigues(y, -theta).
 *
 * Example: y = (0, 0, 1) gives the plain 2D rotation in the xy plane,
 *
 *        | cos(theta)  -sin(theta)  0 |
 *   r =  | sin(theta)   cos(theta)  0 |
 *        |     0            0       1 |
 *
 * Costs one taylor_sincos() plus about 90 float operations. */
void rodrigues(const float y[3], float theta, float r[3][3]);
