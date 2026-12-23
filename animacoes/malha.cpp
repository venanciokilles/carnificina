// exporta o corpo do jogo para o Blender: g++ -O2 -std=c++20 -Isrc animacoes/malha.cpp src/human.cpp src/... -o malha
#include "../src/assets.h"
#include <cstdio>
#include <cstdlib>
int main(int c, char** a) {
    static HumanAsset h; buildHuman(h, atoi(a[1])); FILE* f = fopen(a[2], "wb"); Mesh& m = h.lodM; std::vector<uint32_t> id; uint32_t n = 0;
    std::vector<uint32_t> tri; for (size_t i = 0; i < m.i.size(); i += 3) if (m.v[m.i[i]].mat < 40) for (int k = 0; k < 3; k++) tri.push_back(m.i[i + k]);
    for (auto x : tri) n = std::max(n, x + 1); uint32_t t = tri.size() / 3; fwrite(&n, 4, 1, f); fwrite(&t, 4, 1, f);
    for (uint32_t i = 0; i < n; i++) fwrite(&m.v[i].p, 12, 1, f); for (uint32_t i = 0; i < n; i++) fwrite(m.v[i].bone, 12, 1, f); fwrite(tri.data(), 4, tri.size(), f); fclose(f); printf("%u vertices %u triangulos\n", n, t);
}
