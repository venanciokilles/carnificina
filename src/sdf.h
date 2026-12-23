// Primitivas de campo de distância e extração de malha.
#pragma once
#include "assets.h"
// ------------------------------------------------------------------ SDF helpers
inline float smin(float a, float b, float k) { float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::min(a, b) - h * h * k * .25f; }
inline float smax(float a, float b, float k) { return -smin(-a, -b, k); }
inline float sdSphere(V3 p, V3 c, float r) { return len(p - c) - r; }
inline float sdEll(V3 p, V3 c, V3 r) {
    p = p - c;
    V3 q{p.x / r.x, p.y / r.y, p.z / r.z}, g{q.x / r.x, q.y / r.y, q.z / r.z};
    float k0 = len(q), k1 = len(g);
    return k1 < 1e-6f ? -std::min({r.x, r.y, r.z}) : k0 * (k0 - 1) / k1;
}
inline float sdCap(V3 p, V3 a, V3 b, float ra, float rb) {
    V3 pa = p - a, ba = b - a;
    float h = sat(dot(pa, ba) / dot(ba, ba));
    return len(pa - ba * h) - mixf(ra, rb, h);
}
inline float sdCap(V3 p, V3 a, V3 b, float r) { return sdCap(p, a, b, r, r); }
inline float sdBox(V3 p, V3 c, V3 h, float r) {
    V3 q{std::fabs(p.x - c.x) - h.x + r, std::fabs(p.y - c.y) - h.y + r, std::fabs(p.z - c.z) - h.z + r};
    V3 m{std::max(q.x, 0.f), std::max(q.y, 0.f), std::max(q.z, 0.f)};
    return len(m) + std::min(std::max({q.x, q.y, q.z}), 0.f) - r;
}
inline float sdCylZ(V3 p, V3 c, float r, float hz) {
    float d = std::sqrt((p.x - c.x) * (p.x - c.x) + (p.y - c.y) * (p.y - c.y)) - r, e = std::fabs(p.z - c.z) - hz;
    float mx = std::max(d, 0.f), my = std::max(e, 0.f);
    return std::min(std::max(d, e), 0.f) + std::sqrt(mx * mx + my * my);
}

// ------------------------------------------------------------------ surface nets em grade não uniforme
inline std::vector<float> axis(float a, float b, float h) {
    std::vector<float> r;
    int n = std::max(2, (int)std::ceil((b - a) / h));
    for (int i = 0; i <= n; i++) r.push_back(mixf(a, b, i / (float)n));
    return r;
}
inline std::vector<float> axisVar(std::vector<std::pair<float, float>> seg, float start) { // {fim, passo}
    std::vector<float> r{start};
    for (auto [e, h] : seg) { auto s = axis(r.back(), e, h); r.insert(r.end(), s.begin() + 1, s.end()); }
    return r;
}
template <class F> inline Mesh surfaceNets(F f, const std::vector<float>& xs, const std::vector<float>& ys, const std::vector<float>& zs) {
    int X = xs.size(), Y = ys.size(), Z = zs.size();
    std::vector<float> g((size_t)X * Y * Z);
    auto at = [&](int i, int j, int k) -> size_t { return ((size_t)k * Y + j) * X + i; };
    // blocos de 4x4x4: só avalia ponto a ponto perto da superfície
    constexpr int S = 4; parallelFor((Y + S - 1) / S, [&](int bj) {
        int j0 = bj * S, j1 = std::min(Y, j0 + S);
        for (int k0 = 0; k0 < Z; k0 += S) for (int i0 = 0; i0 < X; i0 += S) {
            int k1 = std::min(Z, k0 + S), i1 = std::min(X, i0 + S); V3 a{xs[i0], ys[j0], zs[k0]}, b{xs[i1 - 1], ys[j1 - 1], zs[k1 - 1]}; float dg = len(b - a) * .5f, c = f((a + b) * .5f), lim = dg * 1.7f + .022f; bool far = std::fabs(c) > lim;
            for (int q = 0; q < 8 && far; q++) { float v = f({q & 1 ? b.x : a.x, q & 2 ? b.y : a.y, q & 4 ? b.z : a.z}); far = (v < 0) == (c < 0) && std::fabs(v) > dg * .8f + .015f; }
            for (int k = k0; k < k1; k++) for (int j = j0; j < j1; j++) for (int i = i0; i < i1; i++) g[at(i, j, k)] = far ? c : f(V3{xs[i], ys[j], zs[k]});
        }
    });
    std::vector<int> id(g.size(), -1);
    Mesh m;
    for (int k = 0; k + 1 < Z; k++) for (int j = 0; j + 1 < Y; j++) for (int i = 0; i + 1 < X; i++) {
        float v[8]; int in = 0;
        for (int c = 0; c < 8; c++) { v[c] = g[at(i + (c & 1), j + (c >> 1 & 1), k + (c >> 2))]; in += v[c] < 0; }
        if (!in || in == 8) continue;
        V3 s; int n = 0;
        for (int c = 0; c < 8; c++) for (int a = 0; a < 3; a++) {
            if (c >> a & 1) continue;
            int e = c | 1 << a;
            if ((v[c] < 0) == (v[e] < 0)) continue;
            V3 q{float(c & 1), float(c >> 1 & 1), float(c >> 2)};
            q[a] = v[c] / (v[c] - v[e]);
            s += q; n++;
        }
        s = s / (float)n;
        id[at(i, j, k)] = m.v.size();
        Vtx t{}; t.p = {mixf(xs[i], xs[i + 1], s.x), mixf(ys[j], ys[j + 1], s.y), mixf(zs[k], zs[k + 1], s.z)};
        m.v.push_back(t);
    }
    int d[3] = {X, Y, Z};
    for (int k = 1; k + 1 < Z; k++) for (int j = 1; j + 1 < Y; j++) for (int i = 1; i + 1 < X; i++) {
        float v0 = g[at(i, j, k)];
        for (int a = 0; a < 3; a++) {
            int c[3] = {i, j, k}; c[a]++;
            if (c[a] >= d[a]) continue;
            float v1 = g[at(c[0], c[1], c[2])];
            if ((v0 < 0) == (v1 < 0)) continue;
            int u = (a + 1) % 3, w = (a + 2) % 3;
            auto cell = [&](int du, int dw) { int q[3] = {i, j, k}; q[u] -= du; q[w] -= dw; return id[at(q[0], q[1], q[2])]; };
            int q0 = cell(1, 1), q1 = cell(0, 1), q2 = cell(0, 0), q3 = cell(1, 0);
            if (q0 < 0 || q1 < 0 || q2 < 0 || q3 < 0) continue;
            if (v0 >= 0) std::swap(q1, q3);
            for (int q : {q0, q1, q2, q0, q2, q3}) m.i.push_back(q);
        }
    }
    parallelFor((int)m.v.size() / 512 + 1, [&](int b) {
        for (size_t q = b * 512; q < std::min(m.v.size(), size_t(b + 1) * 512); q++) {
            V3 p = m.v[q].p; float e = .0015f;
            m.v[q].n = norm({f(p + V3{e, 0, 0}) - f(p - V3{e, 0, 0}), f(p + V3{0, e, 0}) - f(p - V3{0, e, 0}), f(p + V3{0, 0, e}) - f(p - V3{0, 0, e})});
        }
    });
    return m;
}

