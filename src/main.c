#include <stdint.h>
#include <stdio.h>

#include "oled.h"
#include "rmath.h"
#include "startup.h"
#include "text.h"
#include "utils.h"

// clang-format off
static const uint8_t heart_bitmap[24][3] = {
    {0b00111100, 0b00000011, 0b11000000},
    {0b01111110, 0b00000111, 0b11100000},
    {0b11111111, 0b00001111, 0b11110000},
    {0b11111111, 0b10011111, 0b11111000},
    {0b11111111, 0b11111111, 0b11111000},
    {0b11111111, 0b11111111, 0b11111000},
    {0b11111111, 0b11111111, 0b11111000},
    {0b11111111, 0b11111111, 0b11111000},
    {0b01111111, 0b11111111, 0b11110000},
    {0b01111111, 0b11111111, 0b11110000},
    {0b00111111, 0b11111111, 0b11100000},
    {0b00011111, 0b11111111, 0b11000000},
    {0b00001111, 0b11111111, 0b10000000},
    {0b00000111, 0b11111111, 0b00000000},
    {0b00000011, 0b11111110, 0b00000000},
    {0b00000001, 0b11111100, 0b00000000},
    {0b00000000, 0b11111000, 0b00000000},
    {0b00000000, 0b01110000, 0b00000000},
    {0b00000000, 0b00100000, 0b00000000},
    {0b00000000, 0b00000000, 0b00000000},
    {0b00000000, 0b00000000, 0b00000000},
    {0b00000000, 0b00000000, 0b00000000},
    {0b00000000, 0b00000000, 0b00000000},
    {0b00000000, 0b00000000, 0b00000000},
};
// clang-format on

/* The heart's bounding box is cols 0..20, rows 0..18; spinning about its centre keeps it in place.
 */
#define HEART_CX 10
#define HEART_CY 9
/* Farthest set pixel from that centre is about 12.2 px away. */
#define HEART_R 13

#define STEPS 60 /* frames per turn */

static int32_t to_q16(float v) {
    return (int32_t)(v * 65536.0f + (v >= 0.0f ? 0.5f : -0.5f));
}

static uint8_t heart_bit(int32_t row, int32_t col) {
    if (row < 0 || row >= 24 || col < 0 || col >= 24) return 0;
    return (heart_bitmap[row][col / 8] >> (7 - col % 8)) & 1u;
}

/*
 * Draws the heart rotated by theta about the axis y, as its shadow on the screen plane: a heart
 * point p in the plane z = 0 lands on screen at M p, where M is the top-left 2x2 block of R =
 * e^(theta S(y)). With x right, y down and z into the screen the frame is right-handed, so about
 * the z axis a positive theta turns clockwise.
 *
 * Each screen pixel is pulled back through the inverse of M to the bitmap pixel it came from, which
 * leaves no holes. About the z axis that inverse is just the transpose; about any other axis the
 * heart tilts out of the screen, and when it is edge-on (det M near 0) there is nothing to draw.
 * Hazard3 has no FPU, so R and the inverse are built in soft-float once per frame and applied per
 * pixel in Q16.
 */
static void draw_heart(const float y[3], float theta) {
    float r[3][3];
    rodrigues(y, theta, r);

    const float det = r[0][0] * r[1][1] - r[0][1] * r[1][0];
    if (det > -0.02f && det < 0.02f) return; /* thinner than half a pixel */
    const float inv_det = 1.0f / det;

    const int32_t a = to_q16(r[1][1] * inv_det), b = to_q16(-r[0][1] * inv_det);
    const int32_t c = to_q16(-r[1][0] * inv_det), d = to_q16(r[0][0] * inv_det);
    const int32_t x0 = SCREEN_WIDTH / 2, y0 = SCREEN_HEIGHT / 2;

    for (int32_t dy = -HEART_R; dy <= HEART_R; dy++) {
        for (int32_t dx = -HEART_R; dx <= HEART_R; dx++) {
            /* (sx, sy) = inverse(M) (dx, dy), rounded to the nearest bitmap pixel */
            int32_t sx = (a * dx + b * dy + 0x8000) >> 16;
            int32_t sy = (c * dx + d * dy + 0x8000) >> 16;
            if (heart_bit(HEART_CY + sy, HEART_CX + sx)) oled_set_pixel(x0 + dx, y0 + dy, 1);
        }
    }
}

int main(void) {
    /* The rotation axis y: the z axis, pointing into the screen. */
    static const float axis[3] = {0.0f, 0.0f, 1.0f};

    pico_init();
    oled_test();

    char buf[16];
    uint32_t tenths = 0; /* FPS times 10: one decimal without soft-float printf */
    uint32_t last = cycles();

    for (uint32_t n = 0;; n++) {
        oled_clear();
        draw_heart(axis, (float)(n % STEPS) * (TWO_PI / STEPS));
        snprintf(buf, sizeof(buf), "%lu.%lu FPS", tenths / 10, tenths % 10);
        text_draw_string(0, 0, buf);
        oled_blit();

        const uint32_t now = cycles();
        tenths = 10 * CLK_SYS_HZ / (now - last);
        last = now;
    }
}
