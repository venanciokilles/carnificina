// Anatomia do corpo caído: cada junta só dobra para onde a de uma pessoa dobra, com massa por parte do corpo,
// rigidez muscular que some aos poucos e membros que não atravessam o tronco.
#include "game.h"
const float MASSA[J_N] = {6.f, 6.f, 4.f, 3.2f, 3.f, 3.f, 1.5f, 1.5f, 1.f, 1.f, 4.f, 4.f, 2.6f, 2.6f, 1.5f, 1.5f, .8f, .8f};
static constexpr uint32_t jb(std::initializer_list<int> l) { uint32_t m = 0; for (int i : l) m |= 1u << i; return m; }
static constexpr float G = PI / 180;
static V3 rest(int a, int b) { return norm(REST[b] - REST[a]); }
static M3 quadro(V3 x, V3 y) { V3 Y = norm(y), Z = norm(cross(x, Y)); return {{cross(Y, Z), Y, Z}}; }
// limite em cone elíptico: centro a, abertura A no plano de u e B para os lados; devolve a rotação que traz d de volta
static V3 cone(V3 d, V3 a, V3 u, float A, float B) {
    u = norm(u - a * dot(u, a)); V3 v = cross(a, u); float th = std::acos(clampf(dot(d, a), -1, 1)), x = dot(d, u), y = dot(d, v), l = std::sqrt(x * x + y * y); if (l < 1e-5f) { x = 1; y = 0; l = 1; }
    float m = 1 / std::sqrt(x * x / (l * l * A * A) + y * y / (l * l * B * B)); if (th <= m) return {}; V3 e = cross(d, a); float s = len(e); return (s > 1e-5f ? e / s : v) * (th - m);
}
enum { Q_CINT, Q_TORC, Q_PESC, Q_OMB, Q_COT = Q_OMB + 2, Q_QUAD = Q_COT + 2, Q_JOE = Q_QUAD + 2, Q_TOR = Q_JOE + 2, Q_N = Q_TOR + 2 };
struct Junta { bool ok = false; V3 lim, d; M3 F; int o; uint32_t filho, pai; }; // lim: rotação que falta para voltar ao limite
static void mede(const V3* p, uint32_t act, const M3* R, Junta* J) {
    auto tem = [&](uint32_t m) { return (act & m) == m; }; bool P = tem(jb({0, 1, 10, 11})), C = tem(jb({1, 2, 4, 5})); M3 Fp = P ? quadro(p[10] - p[11], p[1] - p[0]) : R[B_PELVIS], Fc = C ? quadro(p[4] - p[5], p[2] - p[1]) : R[B_TORSO];
    auto poe = [&](int q, V3 d, const M3& F, V3 lim, int o, uint32_t f, uint32_t pa) { J[q] = {true, lim, d, F, o, f & act, pa & act}; };
    if (P && C) { // coluna: 52 graus para a frente, 20 para trás, 26 para os lados, 34 de torção
        V3 d = Fc.c[1]; poe(Q_CINT, d, Fp, cone(d, Fp * V3{0, std::cos(16 * G), std::sin(16 * G)}, Fp.c[2], 36 * G, 26 * G), 1, jb({2, 3, 4, 5}), jb({0, 10, 11}));
        V3 x = arc(Fp.c[1], d) * Fp.c[0]; float t = std::atan2(dot(cross(x, Fc.c[0]), d), dot(x, Fc.c[0])), e = std::fabs(t) - 34 * G; poe(Q_TORC, d, Fp, e > 0 ? d * (t > 0 ? -e : e) : V3{}, 1, jb({4, 5}), jb({10, 11}));
    }
    if (C && tem(jb({3}))) { V3 d = norm(p[3] - p[2]); poe(Q_PESC, d, Fc, cone(d, Fc * V3{0, std::cos(4 * G), std::sin(4 * G)}, Fc.c[2], 42 * G, 31 * G), 2, jb({3}), jb({1, 4, 5})); }
    for (int s = 0; s < 2; s++) {
        float k = s ? -1.f : 1.f; int o = 4 + s, c = 6 + s, m = 8 + s;
        if (tem(jb({o, c}))) {
            V3 d = norm(p[c] - p[o]); if (C) poe(Q_OMB + s, d, Fc, cone(d, Fc * norm(V3{.62f * k, -.18f, .76f}), Fc.c[1], 104 * G, 104 * G), o, jb({c, m}), jb({1, 2, 5 - s}));
            if (tem(jb({m}))) { M3 F = C ? arc(Fc * rest(o, c), d) * Fc : R[B_UAL + s]; V3 f = F.c[2] - F.c[0] * (.35f * k); f = norm(f - d * dot(f, d)); V3 e = norm(p[m] - p[c]); poe(Q_COT + s, e, F, cone(e, d * std::cos(72 * G) + f * std::sin(72 * G), f, 75 * G, 72 * G), c, jb({m}), jb({o})); } // cotovelo: 0 a 147
        }
        int h = 10 + s, j = 12 + s, t = 14 + s, u = 16 + s; if (!tem(jb({h, j}))) continue; V3 d = norm(p[j] - p[h]);
        if (P) poe(Q_QUAD + s, d, Fp, cone(d, Fp * norm(V3{.17f * k, -std::cos(47 * G), std::sin(47 * G)}), Fp.c[2] + Fp.c[1], 69 * G, 38 * G), h, jb({j, t}), jb({0, 1, 11 - s}));
        if (!tem(jb({t}))) continue; M3 F = P ? arc(Fp * rest(h, j), d) * Fp : R[B_THL + s]; V3 f = F.c[2] * -1.f; f = norm(f - d * dot(f, d)); V3 e = norm(p[t] - p[j]);
        poe(Q_JOE + s, e, F, cone(e, d * std::cos(70 * G) + f * std::sin(70 * G), f, 73 * G, 36 * G), j, jb({t, u}), jb({h})); // joelho: só para trás, 0 a 143
        if (!tem(jb({u}))) continue; V3 pe = e - d * dot(e, d); float sn = len(pe); if (sn > .05f) { V3 z = pe * (-1 / sn), z0 = F.c[2]; z0 = norm(z0 - d * dot(z0, d)); z = norm(mix(z0, z, sat((sn - .05f) * 3))); F = quadro(cross(d * -1.f, z), d * -1.f); } // o pé segue o plano do joelho
        M3 K = arc(F * rest(j, t), e) * F; V3 q = norm(p[u] - p[t]), fr = K * rest(t, u), ba = norm(e - fr * dot(e, fr)); poe(Q_TOR + s, q, K, cone(q, fr * std::cos(14 * G) + ba * std::sin(14 * G), ba, 34 * G, 18 * G), t, jb({u}), jb({j}));
    }
}
float desvios(const V3* p, uint32_t act, const M3* R, float* g) { Junta J[Q_N]; mede(p, act, R, J); float m = 0; for (int i = 0; i < Q_N; i++) { g[i] = J[i].ok ? len(J[i].lim) / G : 0; m = std::max(m, g[i]); } return m; } // graus além do limite, para os testes
// gira o lado filho e o lado pai em sentidos opostos em volta da junta, sem criar impulso
static void gira(V3* p, V3* pp, const Junta& J, V3 t, float mudo) { // mudo: parte da correção que não vira velocidade
    float l = len(t); if (l < 1e-6f || !J.filho || !J.pai) return; if (l > .035f) t *= .035f / l; V3 o = p[J.o]; float If = 1e-6f, Ip = 1e-6f, M = MASSA[J.o]; V3 n = norm(t);
    for (int j = 0; j < J_N; j++) { uint32_t b = 1u << j; if (!((J.filho | J.pai) & b)) continue; V3 r = p[j] - o; float q = dot(r, n), I = MASSA[j] * std::max(dot(r, r) - q * q, 1e-5f); (J.filho & b ? If : Ip) += I; M += MASSA[j]; }
    V3 wf = t * (Ip / (If + Ip)), wp = t * (-If / (If + Ip)), D{}, mv[J_N];
    for (int j = 0; j < J_N; j++) { uint32_t b = 1u << j; if (!((J.filho | J.pai) & b)) continue; mv[j] = cross(J.filho & b ? wf : wp, p[j] - o); D += mv[j] * MASSA[j]; }
    D = D / M; p[J.o] -= D; pp[J.o] -= D * mudo; for (int j = 0; j < J_N; j++) if ((J.filho | J.pai) >> j & 1) { V3 m = mv[j] - D; p[j] += m; pp[j] += m * mudo; }
}
void Game::musculo(Body& b, float dt) { // uma vez por passo: a carne resiste ao movimento e, logo após a morte, ainda segura a pose
    Junta J[Q_N]; mede(b.p, b.act, b.R, J); static const float K[Q_N] = {1.3f, 0, 1.6f, 1, 1, 1, 1, .8f, .8f, .6f, .6f, 1, 1};
    for (int i = 0; i < Q_N; i++) {
        if (!J[i].ok) { b.relOk[i] = false; continue; } if (i == Q_TORC) continue; V3 a = tmul(J[i].F, J[i].d); if (!b.relOk[i]) { b.relOk[i] = true; b.rel[i] = a; }
        float tn = b.tone * (i >= Q_QUAD && i < Q_TOR ? .45f : 1); V3 alvo = J[i].F * b.rel[i]; gira(b.p, b.pp, J[i], cross(J[i].d, alvo) * ((.0035f + .017f * tn) * K[i]), 0); b.rel[i] = norm(mix(b.rel[i], a, 1 - std::exp(-dt / (.045f + .36f * tn * tn))));
    }
}
void Game::juntas(Body& b) { // dentro do laço de restrições
    Junta J[Q_N]; mede(b.p, b.act, b.R, J); for (int i = 0; i < Q_N; i++) if (J[i].ok) gira(b.p, b.pp, J[i], J[i].lim * (i >= Q_TOR ? .3f : .6f), sat((len(J[i].lim) - .03f) * 6) * .85f);
    if ((b.act & jb({0, 1, 2, 4, 5})) == jb({0, 1, 2, 4, 5})) { // braços não entram no tronco
        V3 x = norm(b.p[4] - b.p[5]); for (int j = 6; j < 10; j++) { if (!((b.act & b.col) >> j & 1)) continue; bool alto = false; V3 A = b.p[0], B = b.p[1]; V3 e = B - A; float t = dot(b.p[j] - A, e) / dot(e, e); if (t > 1) { A = B; B = b.p[2]; e = B - A; t = dot(b.p[j] - A, e) / dot(e, e); alto = true; } if (t < -.3f || t > .8f) continue;
            V3 y = norm(e), X = norm(x - y * dot(x, y)), Z = cross(X, y), q = b.p[j] - (A + e * t); float u = dot(q, X) / .195f, w = dot(q, Z) / .150f, l = std::sqrt(u * u + w * w); if (l >= 1 || l < 1e-4f) continue;
            V3 c = (X * (u * .195f) + Z * (w * .150f)) * ((1 / l - 1) * .5f); b.p[j] += c * .85f; V3 z = c * (-.15f * MASSA[j] / 4); b.p[alto ? 2 : 0] += z; b.p[1] += z; }
    }
}

// ---------------------------------------------------------------- mãos soltas
void Game::maoMorta(Body& b, float dt) { // o punho cai com o peso, a mão deita no chão e os dedos ficam meio fechados
    static const float L[4] = {.05f, .38f, -.06f, .52f}; float k = 1 - std::exp(-dt * (b.dying > 0 ? 3.f : 7.f));
    for (int s = 0; s < 2; s++) {
        for (int q = 0; q < 4; q++) b.ph[s][q] = b.hnd[s][q]; if (!(b.act >> (8 + s) & 1)) continue; float m = s ? -1.f : 1.f, *h = b.hnd[s], y0 = b.p[8 + s].y; V3 dr = norm(V3{m * .16f, -.058f, .01f}), ld = norm(cross(dr, norm(V3{m * .34f, .94f, 0}))); const M3& R = b.R[B_FAL + s];
        auto custo = [&](const float* a) { b.hnd[s][0] = a[0]; b.hnd[s][1] = a[1]; b.hnd[s][2] = a[2]; M4 H = handM(b, s); V3 d = R * mulD(H, dr), l = R * mulD(H, ld); float ponta = y0 + d.y * .15f, perto = sat((.22f - y0) * 7), c = .06f * (a[0] - L[0]) * (a[0] - L[0]) + .05f * (a[1] - L[1]) * (a[1] - L[1]) + .12f * (a[2] - L[2]) * (a[2] - L[2]); float e = std::max(0.f, .022f - ponta); return c + e * e * 900 + perto * (.5f * l.y * l.y + 25 * (ponta - .025f) * (ponta - .025f)) + (1 - perto) * .06f * (1 + d.y); };
        static const float A0[3] = {-1.0f, -.75f, -.35f}, A1[3] = {1.0f, .85f, .35f}; float a[3] = {h[0], h[1], h[2]}, o[3] = {h[0], h[1], h[2]}, best = custo(a);
        for (int v = 0; v < 3; v++) for (float st : {.28f, .09f}) for (int q = 0; q < 3; q++) for (float g : {-st, st}) { float t = a[q]; a[q] = clampf(t + g, A0[q], A1[q]); float c = custo(a); if (c < best) best = c; else a[q] = t; }
        for (int q = 0; q < 3; q++) h[q] = o[q] + (a[q] - o[q]) * k; float dor = b.dying > 0 ? .55f * vnoise({b.age * 1.1f, b.seed, s * 9.f}) - .1f : 0; h[3] += (clampf(L[3] + .22f * (std::fmod(b.seed * (s ? .61f : .37f), 1.f) - .5f) + dor, .2f, 1) - h[3]) * k;
    }
}

// ---------------------------------------------------------------- corpo contra corpo
static const float RC[B_N] = {.125f, .130f, .085f, .048f, .048f, .042f, .042f, .078f, .078f, .055f, .055f, .040f, .040f};
void Game::toca(Body& b) { // cápsulas: quem cai em cima de alguém para em cima, e quem recebe o peso acorda e se mexe
    uint32_t cb = cortados(b); V3 a0{1e9f, 1e9f, 1e9f}, a1 = a0 * -1.f; for (int j = 0; j < J_N; j++) if (b.act >> j & 1) for (int k = 0; k < 3; k++) { a0[k] = std::min(a0[k], b.p[j][k] - .13f); a1[k] = std::max(a1[k], b.p[j][k] + .13f); }
    for (Body* o : bodies) {
        if (o == &b) continue; int c = o->act & 2 ? 1 : BONES[o->ref].a; V3 q = o->p[c]; if (q.x < a0.x - 1.2f || q.x > a1.x + 1.2f || q.z < a0.z - 1.2f || q.z > a1.z + 1.2f || q.y < a0.y - 1.3f || q.y > a1.y + 1.3f) continue;
        bool parado = o->alive || (o->dying <= 0 && o->still > 2.2f && o->twitch <= 0); uint32_t co = cortados(*o); float forte = 0;
        for (int j = 0; j < B_N; j++) { auto& J = BONES[j]; if (co >> j & 1 || !(o->act >> J.a & 1) || !(o->act >> J.b & 1)) continue; V3 C = o->p[J.a], E = o->p[J.b] - C; float R = RC[j] + .13f; V3 lo{std::min(C.x, C.x + E.x) - R, std::min(C.y, C.y + E.y) - R, std::min(C.z, C.z + E.z) - R}, hi{std::max(C.x, C.x + E.x) + R, std::max(C.y, C.y + E.y) + R, std::max(C.z, C.z + E.z) + R}; if (lo.x > a1.x || hi.x < a0.x || lo.y > a1.y || hi.y < a0.y || lo.z > a1.z || hi.z < a0.z) continue;
            for (int i = 0; i < B_N; i++) { auto& I = BONES[i]; if (cb >> i & 1 || !(b.act >> I.a & 1) || !(b.act >> I.b & 1)) continue; V3 A = b.p[I.a], D = b.p[I.b] - A, r0 = A - C; float ra = RC[i] + RC[j], aa = dot(D, D), ee = dot(E, E), f = dot(E, r0), cc = dot(D, r0), bb = dot(D, E), dn = aa * ee - bb * bb;
                float s = dn > 1e-8f ? sat((bb * f - cc * ee) / dn) : .5f, t = sat((bb * s + f) / ee); s = sat((bb * t - cc) / aa); V3 n = A + D * s - (C + E * t); float l = len(n); if (l >= ra) continue; n = l > 1e-4f ? n / l : V3{0, 1, 0};
                float fundo = ra - l, e = std::min(fundo * .5f, .012f), mudo = sat((fundo - .02f) * 25) * .9f, ma = MASSA[I.a] * (1 - s) + MASSA[I.b] * s, mo = MASSA[J.a] * (1 - t) + MASSA[J.b] * t; V3 vr = (b.p[I.a] - b.pp[I.a]) * (1 - s) + (b.p[I.b] - b.pp[I.b]) * s; forte = std::max(forte, -dot(vr, n) * ma);
                float wa = parado ? 1 : mo / (ma + mo), sa = 1 / ((1 - s) * (1 - s) + s * s), so = 1 / ((1 - t) * (1 - t) + t * t); V3 at = (vr - n * dot(vr, n)) * .12f; // atrito entre as roupas
                auto mexe = [&](Body& x, int k, V3 m, float mu) { x.p[k] += m; x.pp[k] += m * mu; }; mexe(b, I.a, n * (e * wa * sa * (1 - s)), mudo); mexe(b, I.b, n * (e * wa * sa * s), mudo); b.pp[I.a] += at * (1 - s); b.pp[I.b] += at * s;
                if (!parado) { mexe(*o, J.a, n * (-e * (1 - wa) * so * (1 - t)), mudo); mexe(*o, J.b, n * (-e * (1 - wa) * so * t), mudo); } } }
        if (parado && !o->alive && forte > .045f) { o->still = o->still2 = 0; for (int j = 0; j < J_N; j++) o->pp[j] = o->p[j]; }
    }
}
