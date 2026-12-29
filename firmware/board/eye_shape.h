// Pure drawing maths, no hardware here.
#ifndef EYE_SHAPE_H
#define EYE_SHAPE_H

#include <cmath>
#include <cstdint>

constexpr int kEyeBox = 184;  // redrawn square in the middle of the 240x240 panel

struct EyeShape {
    float w = 84, h = 116, r = 40;  // rounded rectangle
    float x = 0, y = 0;             // gaze offset, +y is down
    float top = 0;                  // upper lid, pixels cut from the top
    float slant = 0;                // lid slope: + inner corner lower (angry), - outer lower (sad)
    float smile = 0;                // 0..1, cheek pushes up from below
    float red = 60, green = 225, blue = 255;
};

inline float EyeMix(float a, float b, float t) { return a + (b - a) * t; }

inline void EyeApproach(EyeShape& s, const EyeShape& to, float t) {
    s.w = EyeMix(s.w, to.w, t);
    s.h = EyeMix(s.h, to.h, t);
    s.r = EyeMix(s.r, to.r, t);
    s.x = EyeMix(s.x, to.x, t);
    s.y = EyeMix(s.y, to.y, t);
    s.top = EyeMix(s.top, to.top, t);
    s.slant = EyeMix(s.slant, to.slant, t);
    s.smile = EyeMix(s.smile, to.smile, t);
    s.red = EyeMix(s.red, to.red, t);
    s.green = EyeMix(s.green, to.green, t);
    s.blue = EyeMix(s.blue, to.blue, t);
}

inline float EyeDistance(const EyeShape& a, const EyeShape& b) {
    return std::fabs(a.w - b.w) + std::fabs(a.h - b.h) + std::fabs(a.x - b.x) +
           std::fabs(a.y - b.y) + std::fabs(a.top - b.top) + 40 * std::fabs(a.slant - b.slant) +
           60 * std::fabs(a.smile - b.smile) + std::fabs(a.red - b.red) +
           std::fabs(a.green - b.green) + std::fabs(a.blue - b.blue);
}

// Fills `rows` lines starting at `y0` of the kEyeBox square, big-endian RGB565.
// blink: 1 = open, 0 = closed. inner: +1 when the nose is to the right, -1 to the left.
inline void DrawEyeRows(uint16_t* out, int y0, int rows, const EyeShape& s, float blink,
                        float inner) {
    const float hw = s.w * 0.5f;
    float hh = s.h * 0.5f * blink;
    if (hh < 5) hh = 5;
    float r = s.r;
    if (r > hw) r = hw;
    if (r > hh) r = hh;
    const float cx = kEyeBox * 0.5f + s.x, cy = kEyeBox * 0.5f + s.y;
    const float cheek_r = 95;
    const float cheek_y = hh + cheek_r - s.smile * hh * 1.25f;
    for (int j = 0; j < rows; j++) {
        const float dy = y0 + j + 0.5f - cy;
        const float qy = std::fabs(dy) - (hh - r);
        for (int i = 0; i < kEyeBox; i++) {
            const float dx = i + 0.5f - cx;
            const float qx = std::fabs(dx) - (hw - r);
            float d;
            if (qx > 0 && qy > 0) {
                d = (qx > r + 1 || qy > r + 1) ? 2.0f : std::sqrt(qx * qx + qy * qy) - r;
            } else {
                d = (qx > qy ? qx : qy) - r;
            }
            if (d < 1) {
                const float lid = (-hh + s.top * blink + s.slant * inner * dx) - dy;
                if (lid > d) d = lid;
                if (s.smile > 0.01f) {
                    const float ey = dy - cheek_y;
                    const float c = cheek_r - std::sqrt(dx * dx + ey * ey);
                    if (c > d) d = c;
                }
            }
            float a = 0.5f - d;
            uint16_t v = 0;
            if (a > 0) {
                if (a > 1) a = 1;
                v = (uint16_t)((((int)(s.red * a) >> 3) << 11) | (((int)(s.green * a) >> 2) << 5) |
                               ((int)(s.blue * a) >> 3));
                v = (uint16_t)((v >> 8) | (v << 8));
            }
            out[j * kEyeBox + i] = v;
        }
    }
}

#endif
