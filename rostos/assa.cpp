// assa ENTRADA.tri SAIDA.sdf : malha -> campo de distancia (metade x >= 0). Sinal por paridade de raios em tres direcoes; boca e orbitas por dentro sao fechadas.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <queue>
#include <vector>
struct V { float x, y, z; V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; } V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; } V operator*(float s) const { return {x * s, y * s, z * s}; } };
static float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static float tri2(V p, V a, V b, V c) { // distancia ao quadrado, Ericson
    V ab = b - a, ac = c - a, ap = p - a; float d1 = dot(ab, ap), d2 = dot(ac, ap); if (d1 <= 0 && d2 <= 0) return dot(ap, ap);
    V bp = p - b; float d3 = dot(ab, bp), d4 = dot(ac, bp); if (d3 >= 0 && d4 <= d3) return dot(bp, bp);
    float vc = d1 * d4 - d3 * d2; if (vc <= 0 && d1 >= 0 && d3 <= 0) { V q = p - (a + ab * (d1 / (d1 - d3))); return dot(q, q); }
    V cp = p - c; float d5 = dot(ab, cp), d6 = dot(ac, cp); if (d6 >= 0 && d5 <= d6) return dot(cp, cp);
    float vb = d5 * d2 - d1 * d6; if (vb <= 0 && d2 >= 0 && d6 <= 0) { V q = p - (a + ac * (d2 / (d2 - d6))); return dot(q, q); }
    float va = d3 * d6 - d5 * d4; if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) { V q = p - (b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)))); return dot(q, q); }
    float k = 1 / (va + vb + vc); V q = p - (a + ab * (vb * k) + ac * (vc * k)); return dot(q, q);
}
int main(int c, char** a) {
    constexpr float H = .0011f, B = .0055f; const float X0 = -3 * H, Y0 = -.193f, Z0 = -.190f; const int NX = 92, NY = 292, NZ = 236;
    FILE* f = fopen(a[1], "rb"); int nv, nt; float ex, er; if (!f || fread(&nv, 4, 1, f) != 1 || fread(&nt, 4, 1, f) != 1 || fread(&ex, 4, 1, f) != 1 || fread(&er, 4, 1, f) != 1) return 1;
    std::vector<V> v(nv); std::vector<int> t(nt * 3); if (fread(v.data(), 12, nv, f) != (size_t)nv || fread(t.data(), 12, nt, f) != (size_t)nt) return 1; fclose(f);
    size_t N = (size_t)NX * NY * NZ; auto I = [&](int x, int y, int z) { return ((size_t)z * NY + y) * NX + x; }; std::vector<float> d(N, B * B); std::vector<uint8_t> vote(N, 0);
    auto P = [&](int x, int y, int z) { return V{X0 + x * H, Y0 + y * H, Z0 + z * H}; };
    std::vector<std::vector<float>> hy((size_t)NX * NZ), hz((size_t)NX * NY), hx((size_t)NY * NZ);
    for (int k = 0; k < nt; k++) {
        V A = v[t[k * 3]], Bb = v[t[k * 3 + 1]], C = v[t[k * 3 + 2]]; V lo{std::min({A.x, Bb.x, C.x}), std::min({A.y, Bb.y, C.y}), std::min({A.z, Bb.z, C.z})}, hi{std::max({A.x, Bb.x, C.x}), std::max({A.y, Bb.y, C.y}), std::max({A.z, Bb.z, C.z})};
        auto r = [&](float l, float h, float o, int n, float m, int& i0, int& i1) { i0 = std::max(0, (int)std::ceil((l - m - o) / H)); i1 = std::min(n - 1, (int)std::floor((h + m - o) / H)); };
        int x0, x1, y0, y1, z0, z1; r(lo.x, hi.x, X0, NX, B, x0, x1); r(lo.y, hi.y, Y0, NY, B, y0, y1); r(lo.z, hi.z, Z0, NZ, B, z0, z1);
        for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) { float q = tri2(P(x, y, z), A, Bb, C); float& w = d[I(x, y, z)]; if (q < w) w = q; }
        auto cast = [&](auto U, auto W, auto D, float ou, float ow, int nu, int nw, std::vector<std::vector<float>>& out, bool uFirst) {
            const float j1 = 1.37e-6f, j2 = 2.11e-6f; int u0, u1, w0, w1; r(std::min({U(A), U(Bb), U(C)}), std::max({U(A), U(Bb), U(C)}), ou, nu, 1e-5f, u0, u1); r(std::min({W(A), W(Bb), W(C)}), std::max({W(A), W(Bb), W(C)}), ow, nw, 1e-5f, w0, w1); (void)uFirst;
            double au = U(A), aw = W(A), bu = U(Bb) - au, bw = W(Bb) - aw, cu = U(C) - au, cw = W(C) - aw, det = bu * cw - cu * bw; if (std::fabs(det) < 1e-18) return;
            for (int w = w0; w <= w1; w++) for (int u = u0; u <= u1; u++) { double pu = ou + u * H + j1 - au, pw = ow + w * H + j2 - aw, s = (pu * cw - cu * pw) / det, q = (bu * pw - pu * bw) / det; if (s < 0 || q < 0 || s + q > 1) continue; out[(size_t)w * nu + u].push_back(D(A) + s * (D(Bb) - D(A)) + q * (D(C) - D(A))); }
        };
        auto gx = [](V p) { return p.x; }; auto gy = [](V p) { return p.y; }; auto gz = [](V p) { return p.z; };
        cast(gx, gz, gy, X0, Z0, NX, NZ, hy, true); cast(gx, gy, gz, X0, Y0, NX, NY, hz, true); cast(gy, gz, gx, Y0, Z0, NY, NZ, hx, true);
    }
    for (auto* h : {&hx, &hy, &hz}) for (auto& q : *h) std::sort(q.begin(), q.end());
    auto above = [](const std::vector<float>& q, float s) { return int(q.end() - std::upper_bound(q.begin(), q.end(), s)); };
    for (int z = 0; z < NZ; z++) for (int y = 0; y < NY; y++) for (int x = 0; x < NX; x++) { V p = P(x, y, z); int n = (above(hx[(size_t)z * NY + y], p.x) & 1) + (above(hy[(size_t)z * NX + x], p.y) & 1) + (above(hz[(size_t)y * NX + x], p.z) & 1); size_t i = I(x, y, z); d[i] = std::sqrt(d[i]) * (n >= 2 ? -1 : 1); float s = std::sqrt((p.x - ex) * (p.x - ex) + p.y * p.y + p.z * p.z) - er; d[i] = std::min(d[i], s); }
    // fecha cavidades: so conta como fora o que se alcanca de longe por passagens largas
    std::vector<uint8_t> out(N, 0); std::vector<size_t> st; auto push = [&](int x, int y, int z, float lim) { if (x < 0 || y < 0 || z < 0 || x >= NX || y >= NY || z >= NZ) return; size_t i = I(x, y, z); if (!out[i] && d[i] > lim) out[i] = 1, st.push_back(i); };
    for (int y = 0; y < NY; y++) for (int x = 0; x < NX; x++) push(x, y, NZ - 1, .001f), push(x, y, 0, .001f);
    auto flood = [&](float lim, int cap) { std::vector<size_t> nx; int n = 0; while (!st.empty() && n++ < cap) { nx.swap(st); st.clear(); for (size_t i : nx) { int x = i % NX, y = i / NX % NY, z = i / NX / NY; push(x + 1, y, z, lim); push(x - 1, y, z, lim); push(x, y + 1, z, lim); push(x, y - 1, z, lim); push(x, y, z + 1, lim); push(x, y, z - 1, lim); } } };
    flood(.0009f, 1 << 30); for (size_t i = 0; i < N; i++) if (out[i]) st.push_back(i); flood(0, 3); int shut = 0;
    for (size_t i = 0; i < N; i++) if (d[i] > 0 && !out[i]) d[i] = -std::min(d[i], .0011f), shut++;
    // longe da pele: propaga a distancia (varreduras)
    std::vector<float> m(N); for (size_t i = 0; i < N; i++) m[i] = std::fabs(d[i]) < B * .98f ? std::fabs(d[i]) : 1.f;
    for (int pass = 0; pass < 2; pass++) for (int s = 0; s < 8; s++) for (int zz = 0; zz < NZ; zz++) for (int yy = 0; yy < NY; yy++) for (int xx = 0; xx < NX; xx++) {
        int x = s & 1 ? NX - 1 - xx : xx, y = s & 2 ? NY - 1 - yy : yy, z = s & 4 ? NZ - 1 - zz : zz; size_t i = I(x, y, z); if (m[i] < B * .98f) continue; auto mn = [&](int lo, int hi, size_t st_, int q) { float r = 1.f; if (q > lo) r = m[i - st_]; if (q < hi) r = std::min(r, m[i + st_]); return r; };
        float q[3] = {mn(0, NX - 1, 1, x), mn(0, NY - 1, NX, y), mn(0, NZ - 1, (size_t)NX * NY, z)}; std::sort(q, q + 3); float u = q[0] + H; if (u > q[1]) { u = .5f * (q[0] + q[1] + std::sqrt(std::max(0.f, 2 * H * H - (q[0] - q[1]) * (q[0] - q[1])))); if (u > q[2]) { float S = q[0] + q[1] + q[2]; u = (S + std::sqrt(std::max(0.f, S * S - 3 * (q[0] * q[0] + q[1] * q[1] + q[2] * q[2] - H * H)))) / 3; } } m[i] = std::min(m[i], u); }
    std::vector<int16_t> o(N); for (size_t i = 0; i < N; i++) o[i] = (int16_t)std::lround(std::clamp((d[i] < 0 ? -m[i] : m[i]) / .13f, -1.f, 1.f) * 32767);
    f = fopen(a[2], "wb"); int hd[4] = {0x31444643, NX, NY, NZ}; float fo[5] = {X0, Y0, Z0, H, .13f}; fwrite(hd, 4, 4, f); fwrite(fo, 4, 5, f); fwrite(o.data(), 2, N, f); fclose(f); printf("%s: %d fechados\n", a[2], shut);
}
