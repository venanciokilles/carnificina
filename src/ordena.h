#pragma once
// reordena triângulos e vértices para a placa reaproveitar o que já calculou (Tipsify, Sander 2007). Não muda a forma: só a ordem
#include "assets.h"
#include <algorithm>
#include <cstdint>
#include <vector>
inline void ordenaFaixa(uint32_t* ix, size_t ni, uint32_t nv) {
    const int K = 20; size_t nt = ni / 3; if (!nt) return; std::vector<uint32_t> ini(nv + 1), adj(ni), vivo(nv), saida; saida.reserve(ni);
    for (size_t i = 0; i < ni; i++) ini[ix[i] + 1]++; for (uint32_t v = 0; v < nv; v++) { vivo[v] = ini[v + 1]; ini[v + 1] += ini[v]; }
    { auto p = ini; for (size_t i = 0; i < ni; i++) adj[p[ix[i]]++] = i / 3; }
    std::vector<int64_t> quando(nv, -1000); std::vector<uint8_t> feito(nt); std::vector<uint32_t> pilha, viz; int64_t t = 0; uint32_t cur = 0; int64_t f = ix[0];
    while (f >= 0) {
        viz.clear();
        for (uint32_t a = ini[f]; a < ini[f + 1]; a++) { uint32_t q = adj[a]; if (feito[q]) continue; feito[q] = 1; for (int k = 0; k < 3; k++) { uint32_t v = ix[q * 3 + k]; saida.push_back(v); pilha.push_back(v); viz.push_back(v); vivo[v]--; if (t - quando[v] >= K) quando[v] = t++; } }
        int64_t best = -1, n = -1; for (uint32_t v : viz) if (vivo[v]) { int64_t p = t - quando[v] + 2 * vivo[v] <= K ? t - quando[v] : 0; if (p > best) best = p, n = v; }
        while (n < 0 && !pilha.empty()) { uint32_t v = pilha.back(); pilha.pop_back(); if (vivo[v]) n = v; }
        while (n < 0 && cur < nv) { if (vivo[cur]) n = cur; else cur++; }
        f = n;
    }
    std::copy(saida.begin(), saida.end(), ix);
}
// os fios (mat >= 30) ficam no fim
inline void ordena(Mesh& m) {
    std::vector<uint32_t> a, b; for (size_t i = 0; i + 2 < m.i.size(); i += 3) { auto& d = m.v[m.i[i]].mat >= 30 ? b : a; d.insert(d.end(), {m.i[i], m.i[i + 1], m.i[i + 2]}); }
    ordenaFaixa(a.data(), a.size(), m.v.size()); ordenaFaixa(b.data(), b.size(), m.v.size()); a.insert(a.end(), b.begin(), b.end());
    std::vector<uint32_t> novo(m.v.size(), ~0u); std::vector<Vtx> v; v.reserve(m.v.size()); for (auto& i : a) { if (novo[i] == ~0u) { novo[i] = v.size(); v.push_back(m.v[i]); } i = novo[i]; }
    m.v.swap(v); m.i.swap(a);
}

// cenário em blocos de 3 m, para desenhar só os que aparecem. A ordem dos vértices dentro do triângulo não muda (o ray tracing usa o primeiro)
struct Bloco { uint32_t first, count; V3 lo, hi; };
inline std::vector<Bloco> emBlocos(Mesh& m) {
    std::vector<std::pair<uint32_t, uint32_t>> o; const float C = 3; for (uint32_t t = 0; t * 3 + 2 < m.i.size(); t++) { V3 c = (m.v[m.i[t * 3]].p + m.v[m.i[t * 3 + 1]].p + m.v[m.i[t * 3 + 2]].p) / 3; o.push_back({uint32_t(int(std::floor(c.x / C)) + 100) * 400 + uint32_t(int(std::floor(c.z / C)) + 100) * 2 + (c.y > 1.6f), t}); }
    std::stable_sort(o.begin(), o.end(), [](auto& a, auto& b) { return a.first < b.first; }); std::vector<uint32_t> n; n.reserve(m.i.size()); std::vector<Bloco> r;
    for (size_t k = 0; k < o.size(); k++) { if (!k || o[k].first != o[k - 1].first) r.push_back({(uint32_t)n.size(), 0, {1e9f, 1e9f, 1e9f}, {-1e9f, -1e9f, -1e9f}}); auto& b = r.back(); for (int j = 0; j < 3; j++) { uint32_t v = m.i[o[k].second * 3 + j]; n.push_back(v); b.count++; for (int a = 0; a < 3; a++) b.lo[a] = std::min(b.lo[a], m.v[v].p[a]), b.hi[a] = std::max(b.hi[a], m.v[v].p[a]); } }
    m.i.swap(n); for (auto& b : r) { // numeração local, para o custo não depender da malha toda
        std::vector<uint32_t> l(m.i.begin() + b.first, m.i.begin() + b.first + b.count), g = l; std::sort(g.begin(), g.end()); g.erase(std::unique(g.begin(), g.end()), g.end()); for (auto& x : l) x = std::lower_bound(g.begin(), g.end(), x) - g.begin(); ordenaFaixa(l.data(), l.size(), g.size()); for (size_t k = 0; k < l.size(); k++) m.i[b.first + k] = g[l[k]]; }
    return r;
}
inline bool foraDaVista(const M4& vp, const Bloco& b) { // os oito cantos fora do mesmo lado
    int f = 31; for (int k = 0; k < 8 && f; k++) { V3 p{k & 1 ? b.hi.x : b.lo.x, k & 2 ? b.hi.y : b.lo.y, k & 4 ? b.hi.z : b.lo.z}; const float* m = vp.m; float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; f &= (x < -w) | (x > w) << 1 | (y < -w) << 2 | (y > w) << 3 | (w <= 0) << 4; }
    return f;
}
