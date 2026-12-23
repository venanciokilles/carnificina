// Matemática mínima: vetores, matrizes, RNG, ruído e parallelFor.
#pragma once
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>

constexpr float PI = 3.14159265f;
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float sat(float x) { return clampf(x, 0, 1); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline float sstep(float a, float b, float x) { float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }

struct V3 {
    float x = 0, y = 0, z = 0;
    float& operator[](int i) { return (&x)[i]; }
    float operator[](int i) const { return (&x)[i]; }
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(float s, V3 a) { return a * s; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 operator/(V3 a, float s) { return a * (1.f / s); }
inline V3& operator+=(V3& a, V3 b) { a = a + b; return a; }
inline V3& operator-=(V3& a, V3 b) { a = a - b; return a; }
inline V3& operator*=(V3& a, float s) { a = a * s; return a; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-9f ? a / l : V3{0, 1, 0}; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline V3 anyPerp(V3 n) { return norm(cross(n, std::fabs(n.y) < .9f ? V3{0, 1, 0} : V3{1, 0, 0})); }

struct V4 { float x = 0, y = 0, z = 0, w = 0; };
inline V4 v4(V3 a, float w) { return {a.x, a.y, a.z, w}; }

struct M3 { // colunas
    V3 c[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
};
inline V3 operator*(const M3& m, V3 v) { return m.c[0] * v.x + m.c[1] * v.y + m.c[2] * v.z; }
inline V3 tmul(const M3& m, V3 v) { return {dot(m.c[0], v), dot(m.c[1], v), dot(m.c[2], v)}; }
inline M3 operator*(const M3& a, const M3& b) { return {{a * b.c[0], a * b.c[1], a * b.c[2]}}; }
inline M3 axisAngle(V3 a, float t) {
    float c = std::cos(t), s = std::sin(t), k = 1 - c;
    return {{{c + a.x * a.x * k, a.y * a.x * k + a.z * s, a.z * a.x * k - a.y * s},
             {a.x * a.y * k - a.z * s, c + a.y * a.y * k, a.z * a.y * k + a.x * s},
             {a.x * a.z * k + a.y * s, a.y * a.z * k - a.x * s, c + a.z * a.z * k}}};
}
inline M3 rotX(float t) { return axisAngle({1, 0, 0}, t); }
inline M3 rotY(float t) { return axisAngle({0, 1, 0}, t); }
inline M3 rotZ(float t) { return axisAngle({0, 0, 1}, t); }
inline M3 ortho(M3 m) {
    m.c[1] = norm(m.c[1]);
    m.c[0] = norm(m.c[0] - m.c[1] * dot(m.c[0], m.c[1]));
    m.c[2] = cross(m.c[0], m.c[1]);
    return m;
}
// menor rotação que leva a (unitário) em b (unitário)
inline M3 arc(V3 a, V3 b) {
    V3 v = cross(a, b);
    float s = len(v), c = dot(a, b);
    if (s < 1e-5f) return c > 0 ? M3{} : axisAngle(anyPerp(a), PI);
    return axisAngle(v / s, std::atan2(s, c));
}
inline M3 basisY(V3 y) { V3 x = anyPerp(y); return {{x, y, cross(x, y)}}; }

struct M4 { float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1}; };
inline M4 operator*(const M4& a, const M4& b) {
    M4 r;
    for (int c = 0; c < 4; c++)
        for (int i = 0; i < 4; i++) {
            float s = 0;
            for (int k = 0; k < 4; k++) s += a.m[k * 4 + i] * b.m[c * 4 + k];
            r.m[c * 4 + i] = s;
        }
    return r;
}
inline M4 xform(const M3& r, V3 t, V3 s = {1, 1, 1}) {
    M4 o;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) o.m[c * 4 + i] = r.c[c][i] * s[c];
    o.m[12] = t.x; o.m[13] = t.y; o.m[14] = t.z;
    return o;
}
inline V3 mulP(const M4& m, V3 p) {
    return {m.m[0] * p.x + m.m[4] * p.y + m.m[8] * p.z + m.m[12],
            m.m[1] * p.x + m.m[5] * p.y + m.m[9] * p.z + m.m[13],
            m.m[2] * p.x + m.m[6] * p.y + m.m[10] * p.z + m.m[14]};
}
inline V3 mulD(const M4& m, V3 p) { return mulP(m, p) - V3{m.m[12], m.m[13], m.m[14]}; }
inline V3 invMulD(const M4& m, V3 d) { // só para rotação rígida
    return {m.m[0] * d.x + m.m[1] * d.y + m.m[2] * d.z, m.m[4] * d.x + m.m[5] * d.y + m.m[6] * d.z,
            m.m[8] * d.x + m.m[9] * d.y + m.m[10] * d.z};
}
inline V3 invMulP(const M4& m, V3 p) { return invMulD(m, p - V3{m.m[12], m.m[13], m.m[14]}); }
inline M4 viewOf(const M3& r, V3 eye) { // r = base da câmera (x dir, y cima, -z frente)
    M4 o;
    for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) o.m[c * 4 + i] = r.c[i][c];
    V3 t = -tmul(r, eye);
    o.m[12] = t.x; o.m[13] = t.y; o.m[14] = t.z;
    return o;
}
// Z reverso infinito: depth = near / dist
inline M4 perspRev(float fovy, float asp, float n) {
    float f = 1 / std::tan(fovy * .5f);
    M4 o; std::memset(o.m, 0, sizeof o.m);
    o.m[0] = f / asp; o.m[5] = f; o.m[11] = -1; o.m[14] = n;
    return o;
}
inline M4 persp(float fovy, float n, float f_) { // Z 0..1 para sombras
    float f = 1 / std::tan(fovy * .5f);
    M4 o; std::memset(o.m, 0, sizeof o.m);
    o.m[0] = f; o.m[5] = f; o.m[10] = f_ / (n - f_); o.m[11] = -1; o.m[14] = n * f_ / (n - f_);
    return o;
}
inline M4 inverse(const M4& a) {
    double t[4][8];
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) { t[r][c] = a.m[c * 4 + r]; t[r][c + 4] = r == c; }
    for (int i = 0; i < 4; i++) {
        int p = i;
        for (int r = i + 1; r < 4; r++) if (std::fabs(t[r][i]) > std::fabs(t[p][i])) p = r;
        std::swap(t[i], t[p]);
        double d = t[i][i];
        for (int c = 0; c < 8; c++) t[i][c] /= d;
        for (int r = 0; r < 4; r++) if (r != i) { double k = t[r][i]; for (int c = 0; c < 8; c++) t[r][c] -= k * t[i][c]; }
    }
    M4 o;
    for (int r = 0; r < 4; r++) for (int c = 0; c < 4; c++) o.m[c * 4 + r] = (float)t[r][c + 4];
    return o;
}

struct Rng {
    uint32_t s = 0x9E3779B9;
    uint32_t u() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float f() { return (u() >> 8) * (1.f / 16777216.f); }
    float f(float a, float b) { return a + (b - a) * f(); }
    V3 sph() { float z = f(-1, 1), a = f(0, 2 * PI), r = std::sqrt(std::max(0.f, 1 - z * z)); return {r * std::cos(a), r * std::sin(a), z}; }
    V3 ball() { return sph() * std::cbrt(f()); }
    V3 cone(V3 d, float ang) { // disco uniforme aproximado
        V3 t = anyPerp(d), b = cross(d, t);
        float r = std::tan(ang) * std::sqrt(f()), a = f(0, 2 * PI);
        return norm(d + t * (r * std::cos(a)) + b * (r * std::sin(a)));
    }
};

inline float hash3(int x, int y, int z) {
    uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + (uint32_t)z * 2147483647u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return ((h ^ (h >> 16)) & 0xffffff) / 16777215.f;
}
inline float vnoise(V3 p) {
    int X = (int)std::floor(p.x), Y = (int)std::floor(p.y), Z = (int)std::floor(p.z);
    float x = p.x - X, y = p.y - Y, z = p.z - Z;
    x = x * x * (3 - 2 * x); y = y * y * (3 - 2 * y); z = z * z * (3 - 2 * z);
    auto h = [&](int i, int j, int k) { return hash3(X + i, Y + j, Z + k); };
    return mixf(mixf(mixf(h(0, 0, 0), h(1, 0, 0), x), mixf(h(0, 1, 0), h(1, 1, 0), x), y),
                mixf(mixf(h(0, 0, 1), h(1, 0, 1), x), mixf(h(0, 1, 1), h(1, 1, 1), x), y), z);
}
inline float fbm(V3 p) { return vnoise(p) * .55f + vnoise(p * 2.03f + V3{7, 3, 1}) * .28f + vnoise(p * 4.1f + V3{2, 9, 5}) * .17f; }

template <class F> void parallelFor(int n, F f) {
    int T = std::max(1u, std::thread::hardware_concurrency());
    std::atomic<int> next{0};
    std::vector<std::thread> th;
    for (int t = 0; t < T; t++) th.emplace_back([&] { for (int i; (i = next++) < n;) f(i); });
    for (auto& t : th) t.join();
}
