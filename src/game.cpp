#include "game.h"
#include "audio.h"
#include <cstdio>

// ---------------------------------------------------------------- definição dos cortes
struct CutDef { V3 J, d; float off, side; int prox, stub; uint32_t rest, bones; int inner, outer; };
static constexpr uint32_t jb(std::initializer_list<int> l) { uint32_t m = 0; for (int i : l) m |= 1u << i; return m; }
enum { C_NECK, C_ARML, C_ARMR, C_FOREL, C_FORER, C_LEGL, C_LEGR, C_SHINL, C_SHINR, C_WAIST, C_CRANA, C_CRANB, C_N };
static V3 al(int a, int b, float t) { return mix(REST[a], REST[b], t); }
static V3 ad(int a, int b) { return norm(REST[b] - REST[a]); }
static const CutDef CUTS[C_N] = {
    {{0, 1.548f, -.004f}, {0, 1, .05f}, 0, 0, J_NECK, J_HEAD, 0, jb({B_HEAD}), B_TORSO, B_HEAD},
    {al(J_SHL, J_ELL, .36f), ad(J_SHL, J_ELL), .22f, 1, J_SHL, J_ELL, jb({J_WRL}), jb({B_UAL, B_FAL}), B_UAL, B_UAL},
    {al(J_SHR, J_ELR, .36f), ad(J_SHR, J_ELR), .22f, -1, J_SHR, J_ELR, jb({J_WRR}), jb({B_UAR, B_FAR}), B_UAR, B_UAR},
    {al(J_ELL, J_WRL, .30f), ad(J_ELL, J_WRL), .40f, 1, J_ELL, J_WRL, 0, jb({B_FAL}), B_FAL, B_FAL},
    {al(J_ELR, J_WRR, .30f), ad(J_ELR, J_WRR), .40f, -1, J_ELR, J_WRR, 0, jb({B_FAR}), B_FAR, B_FAR},
    {al(J_HIPL, J_KNL, .42f), ad(J_HIPL, J_KNL), 0, 1, J_HIPL, J_KNL, jb({J_ANL, J_TOL}), jb({B_THL, B_SHL, B_FTL}), B_THL, B_THL},
    {al(J_HIPR, J_KNR, .42f), ad(J_HIPR, J_KNR), 0, -1, J_HIPR, J_KNR, jb({J_ANR, J_TOR}), jb({B_THR, B_SHR, B_FTR}), B_THR, B_THR},
    {al(J_KNL, J_ANL, .28f), ad(J_KNL, J_ANL), 0, 1, J_KNL, J_ANL, jb({J_TOL}), jb({B_SHL, B_FTL}), B_SHL, B_SHL},
    {al(J_KNR, J_ANR, .28f), ad(J_KNR, J_ANR), 0, -1, J_KNR, J_ANR, jb({J_TOR}), jb({B_SHR, B_FTR}), B_SHR, B_SHR},
    {{0, 1.075f, 0}, {0, -1, 0}, 0, 0, J_CHEST, J_PELVIS, jb({J_HIPL, J_HIPR, J_KNL, J_KNR, J_ANL, J_ANR, J_TOL, J_TOR}), jb({B_PELVIS, B_THL, B_THR, B_SHL, B_SHR, B_FTL, B_FTR}), B_TORSO, B_PELVIS},
    {{0, 1.708f, 0}, {.42f, 1, -.18f}, 0, 0, J_NECK, J_HEAD, 0, 0, B_HEAD, B_HEAD}, {{0, 1.704f, 0}, {-.50f, 1, .10f}, 0, 0, J_NECK, J_HEAD, 0, 0, B_HEAD, B_HEAD}}; // calota arrancada
static float region(const CutDef& c, V3 p) { float d = -dot(p - c.J, norm(c.d)); return c.side != 0 ? std::max(d, c.off - p.x * c.side) : d; }

struct Con { int a, b; float k, mn; }; // mn: fração mínima (0 = haste rígida)
static const Con CONS[] = {
    {0, 1, 1, 0}, {1, 2, 1, 0}, {0, 2, .8f, .84f}, {2, 3, 1, 0}, {1, 3, .6f, .72f}, {2, 4, 1, 0}, {2, 5, 1, 0}, {4, 5, 1, 0}, {1, 4, 1, 0}, {1, 5, 1, 0}, {0, 4, .5f, .82f}, {0, 5, .5f, .82f}, {0, 10, 1, 0}, {0, 11, 1, 0}, {10, 11, 1, 0}, {1, 10, 1, 0}, {1, 11, 1, 0},
    {4, 6, 1, 0}, {5, 7, 1, 0}, {6, 8, 1, 0}, {7, 9, 1, 0}, {10, 12, 1, 0}, {11, 13, 1, 0}, {12, 14, 1, 0}, {13, 15, 1, 0}, {14, 16, 1, 0}, {15, 17, 1, 0},
    {4, 8, 1, .42f}, {5, 9, 1, .42f}, {10, 14, 1, .36f}, {11, 15, 1, .36f}, {12, 16, .8f, .90f}, {13, 17, .8f, .90f}, {3, 4, .7f, .72f}, {3, 5, .7f, .72f}, {12, 13, .6f, .7f}, {14, 15, .5f, .55f}, {1, 12, .5f, .52f}, {1, 13, .5f, .52f}, {0, 8, .4f, .28f}, {0, 9, .4f, .28f}, {1, 6, .4f, .62f}, {1, 7, .4f, .62f}};
static const float JR[J_N] = {.10f, .115f, .06f, .085f, .06f, .06f, .045f, .045f, .042f, .042f, .085f, .085f, .06f, .06f, .05f, .05f, .032f, .032f};

// ---------------------------------------------------------------- utilidades de mundo
const std::vector<uint16_t>& Game::cell(V3 p) const { return cells[(int)clampf(p.z + 16, 0, 31) * 44 + (int)clampf(p.x + 22, 0, 43)]; }
bool Game::pushOut(V3& p, float rad, V3* n) const {
    bool any = false;
    for (int i : cell(p)) {
        const Box& b = L->boxes[i]; V3 q{clampf(p.x, b.a.x, b.b.x), clampf(p.y, b.a.y, b.b.y), clampf(p.z, b.a.z, b.b.z)}, d = p - q; float l2 = dot(d, d);
        if (l2 >= rad * rad) continue;
        V3 nn;
        if (l2 > 1e-10f) { float l = std::sqrt(l2); nn = d / l; p = q + nn * rad; }
        else { float best = 1e9f; for (int a = 0; a < 3; a++) { float e = p[a] - b.a[a], f = b.b[a] - p[a]; if (e < best) { best = e; nn = {}; nn[a] = -1; } if (f < best) { best = f; nn = {}; nn[a] = 1; } } p += nn * (best + rad); }
        any = true; if (n) *n = nn;
    }
    return any;
}
uint32_t Game::cortados(const Body& b) { uint32_t m = 0; for (auto& c : b.cuts) if (c.id < C_CRANA) m |= c.id == C_WAIST ? (c.keep ? 0u : 1u << B_PELVIS) : 1u << CUTS[c.id].inner | 1u << CUTS[c.id].outer; return m; } // ossos partidos não contam na colisão
float Game::sdfAt(int v, V3 p) const {
    V3 u = p - SDF_MIN; int x = u.x / SDF_SIZE.x * SDF_X, y = u.y / SDF_SIZE.y * SDF_Y, z = u.z / SDF_SIZE.z * SDF_Z;
    if (x < 0 || y < 0 || z < 0 || x >= SDF_X || y >= SDF_Y || z >= SDF_Z) return .1f;
    return hu[v].sdf[(((size_t)z * SDF_Y + y) * SDF_X + x) * 2] / 32767.f * SDF_RANGE;
}
void Game::decal(V3 p, V3 n, float size, int type, float seed, float grow, float ang) {
    Decal d{v4(p, size), v4(n, ang < -50 ? r.f(0, 6.28f) : ang), {(float)type, seed, time, grow}};
    if (decals.size() < 14000) decals.push_back(d); else { decals[dcur] = d; dcur = (dcur + 1) % decals.size(); }
}
void Game::splatter(V3 p, V3 d, float dist, float size, bool dir, bool resto) {
    float t; V3 n; if (!rayW(p, d, dist, t, n)) return;
    V3 h = p + d * t; float ang = -99; int tile = r.u() % 8; bool g = std::fabs(dot(d, n)) < .75f;
    if (dir && g) { // respingo alongado na direção do impacto
        tile = 8 + r.u() % 8; V3 u = std::fabs(n.y) < .9f ? V3{0, 1, 0} : V3{0, 0, 1}, x = norm(cross(u, n)), y = cross(n, x), q = d - n * dot(d, n); ang = std::atan2(-dot(q, x), dot(q, y));
    }
    decal(h, n, size, resto ? 4 : 0, tile, 0, ang);
    if (std::fabs(n.y) < .3f && size > .28f && h.y > .5f) decal(h - V3{0, size * .75f, 0}, n, size * 1.05f, 1, r.f(0, 50), 0, 0);
}
void Game::spray(V3 p, V3 d, int n, float sp, float spread, float size) {
    n = n * 9 / 4; for (int i = 0; i < n && drops.size() < 22000; i++) { float k = r.f(); V3 v = norm(d + r.ball() * spread) * (sp * (.25f + k * .9f)); drops.push_back({p + r.ball() * .025f, v, size * (.14f + std::pow(r.f(), 4.f) * 1.05f), 4, r.f()}); }
}
void Game::mist(V3 p, V3 d, float s, int n, float a) {
    for (int i = 0; i < n && parts.size() < 900; i++) parts.push_back({p + r.ball() * s * .3f, d * r.f(.4f, 2.8f) + r.ball() * .7f, s * r.f(.5f, 1.f), s * r.f(1.3f, 2.6f), 0, r.f(.45f, 1.15f), {.040f, .0015f, .0015f, a * .42f}, 1, r.f(0, 6), r.f(-1, 1), r.f()});
}
void Game::gib(V3 p, V3 v, int mesh, float sc, float bleed) {
    if (gibs.size() > 760) gibs.erase(gibs.begin());
    static const float rad[R_N] = {0, 0, 0, .011f, .030f, .026f, .025f, .011f, .012f, .0125f, .017f, .034f, .042f, .038f, .020f, .009f, .015f, .022f, .004f, .009f, .009f, .008f, .005f, .024f, .02f, .02f};
    Gib g{}; g.p = p; g.v = v; g.r = axisAngle(r.sph(), r.f(0, 6)); g.w = r.ball() * 22; g.mesh = mesh; g.sc = sc; g.rad = rad[mesh] * sc; g.life = 90; g.seed = r.f(); g.bleed = bleed; g.tint = gpele; gibs.push_back(g);
}
void Game::gut(Body* b, int bone, V3 rp, int n, V3 v) {
    if (ropes.size() > 13) ropes.erase(ropes.begin());
    Rope o; o.own = b; o.bone = bone; o.rp = rp; n = n * 8 / 5; V3 s = mulP(b->M[bone], rp);
    for (int i = 0; i < n; i++) { V3 q = s + v * (.004f * i) + r.ball() * .05f + V3{0, .002f * i, 0}; o.p.push_back(q); o.pp.push_back(q - (v * (.3f + .7f * i / n) + r.ball() * .6f) * (1 / 120.f)); }
    ropes.push_back(o);
}

void Game::tiras(Body* b, int bone, V3 c, V3 d, float raio, int n, V3 v) { // fibras, tendões e pele rasgada pendurados no corte
    d = norm(d); V3 x = norm(cross(std::fabs(d.y) < .9f ? V3{0, 1, 0} : V3{1, 0, 0}, d)), y = cross(d, x);
    for (int k = 0; k < n; k++) { if (fios.size() > 47) fios.erase(fios.begin()); float a = r.f(0, 6.28f), q = raio * std::sqrt(r.f(.15f, 1)); Rope o; o.own = b; o.bone = bone; o.rp = c + (x * std::cos(a) + y * std::sin(a)) * q + d * .004f; o.mesh = R_STRIP; o.seg = .021f; o.mat = r.f() < .38f ? M_TENDAO : 0;
        V3 s = mulP(b->M[bone], o.rp), wd = norm(mulD(b->M[bone], d)); int m = 3 + r.u() % 6; for (int i = 0; i < m; i++) { V3 p = s + wd * (.018f * i) + r.ball() * .004f; o.p.push_back(p); o.pp.push_back(p - (v * (.4f + .6f * i / m) + r.ball() * .8f) * (1 / 120.f)); } fios.push_back(o); }
}
void Game::topoCranio(Body& b, V3 dir) { // a calota voa e o cérebro sai; rosto e mandíbula ficam
    V3 h = mulP(b.M[B_HEAD], {0, 1.74f, 0}), up = norm(mulD(b.M[B_HEAD], {0, 1, 0})); b.cuts.push_back({(int)(C_CRANA + r.u() % 2), false}); b.still = b.still2 = 0; heads++; gpele = {b.skin.x, b.skin.y, b.skin.z, 2};
    auto V = [&](float a) { return dir * r.f(1.f, 5.f) * a + up * r.f(.5f, 2.6f) + r.ball() * 1.8f; };
    for (int k = 0; k < 7; k++) gib(h + r.ball() * .05f, V(1), R_SKULLBIT, r.f(.6f, 1.1f), .7f); for (int k = 0; k < 9; k++) gib(h + r.ball() * .04f, V(.9f), R_BRAIN, r.f(.3f, .95f)); for (int k = 0; k < 3; k++) gib(h + r.ball() * .05f, V(.9f), R_FLAP, r.f(.6f, 1.f)); if (r.f() < .5f) gib(h + dir * .04f, V(.6f), R_EYE, 1, .3f);
    b.emits.push_back({B_HEAD, {0, 1.705f, -.01f}, {0, 1, .2f}, 4.f, 4.f, .55f}); tiras(&b, B_HEAD, {0, 1.700f, -.005f}, {0, 1, 0}, .062f, 6, dir * 1.5f);
    spray(h, norm(dir + up * .4f), 420, 8.f, .7f, .007f); spray(h, up, 120, 3.5f, .7f, .006f); mist(h, dir, .36f, 9, .5f); for (int k = 0; k < 9; k++) splatter(h, r.cone(dir, .5f), 6, r.f(.25f, .75f), true, k < 5); playAt(S_POP, h, 1.6f, r.f(.95f, 1.15f)); playAt(S_CRACK, h, .9f, r.f(1.f, 1.2f));
}
void Game::init(Level* l, const HumanAsset* h, uint32_t seed) {
    L = l; hu = h; r.s = seed | 1; cells.resize(44 * 32);
    for (int z = 0; z < 32; z++) for (int x = 0; x < 44; x++) for (size_t i = 0; i < l->boxes.size(); i++) { auto& b = l->boxes[i]; if (b.b.x > x - 22.45f && b.a.x < x - 20.55f && b.b.z > z - 16.45f && b.a.z < z - 14.55f) cells[z * 44 + x].push_back(i); }
    solid.assign(fx * fz, 0); flow.assign(fx * fz, -1);
    for (int z = 0; z < fz; z++) for (int x = 0; x < fx; x++) { V3 p{-20.25f + x * .5f, .5f, -14.25f + z * .5f}; if (std::fabs(p.x) > 19.7f || std::fabs(p.z) > 13.7f) solid[z * fx + x] = 1; for (auto& b : l->boxes) if (b.b.y > .2f && b.a.y < 1.5f && p.x > b.a.x - .32f && p.x < b.b.x + .32f && p.z > b.a.z - .32f && p.z < b.b.z + .32f) solid[z * fx + x] = 1; }
}
void Game::flowField() {
    std::fill(flow.begin(), flow.end(), -1); int c0 = gnear(pos, false); if (c0 < 0) c0 = gcell(pos);
    std::vector<int> q{c0}; flow[q[0]] = 0;
    for (size_t i = 0; i < q.size(); i++) { int c = q[i], x = c % fx, z = c / fx; for (auto [dx, dz] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) { int X = x + dx, Z = z + dz; if (X < 0 || Z < 0 || X >= fx || Z >= fz) continue; int k = Z * fx + X; if (flow[k] >= 0 || solid[k]) continue; flow[k] = flow[c] + 1; q.push_back(k); } }
}
Body* Game::spawn(V3 p, int variant, int type) {
    // recicla os corpos mais antigos em repouso
    if (bodies.size() > 56) for (size_t i = 0; i < bodies.size(); i++) if (!bodies[i]->alive) { Body* o = bodies[i]; std::erase_if(ropes, [&](Rope& x) { return x.own == o; }); falaCorta(o); delete o; bodies.erase(bodies.begin() + i); break; }
    Body* b = new Body; b->alive = true; b->variant = variant; b->type = type; b->pos = p; b->seed = r.f(1, 60); b->yaw = r.f(0, 6); b->cool = r.f(.4f, 1.6f); b->voice = r.f(1, 6); b->lookT = pos + V3{0, 1.5f, 0}; b->gWait = r.f(1, 6);
    static const V4 pt[] = {{.12f, .13f, .10f}, {.085f, .10f, .15f}, {.17f, .145f, .10f}, {.07f, .07f, .075f}}, sh[] = {{.62f, .60f, .54f}, {.30f, .36f, .42f}, {.42f, .33f, .24f}, {.30f, .09f, .07f}, {.36f, .40f, .33f}}, sk[] = {{.36f, .20f, .13f}, {.54f, .315f, .205f}, {.78f, .49f, .39f}, {.21f, .115f, .078f}, {.82f, .57f, .46f}, {.70f, .47f, .35f}}; // uma pele por pessoa
    b->pants = pt[r.u() % (variant % 2 ? 4 : 3)]; b->shirt = variant % 2 ? sh[r.u() % 5] : V4{b->pants.x * 1.15f, b->pants.y * 1.15f, b->pants.z * 1.1f, 0}; { V4 k = sk[variant % 6]; float m = .94f + .12f * (r.u() % 100) / 100.f; b->skin = {k.x * m, k.y * m, k.z * m, 0}; }
    animate(*b, .001f); matrices(*b); bodies.push_back(b); return b;
}

// ---------------------------------------------------------------- pose (o movimento está em motion.cpp)
void Game::matrices(Body& b) {
    auto A = [&](std::initializer_list<int> j) { for (int k : j) if (!(b.act >> k & 1)) return false; return true; };
    bool ok[B_N]; M4 old[B_N]; for (int i = 0; i < B_N; i++) old[i] = b.M[i]; V3* p = b.p;
    auto frame = [&](int bone, V3 x, V3 y, int anchor) { V3 Y = norm(y), Z = norm(cross(x, Y)); b.R[bone] = {{cross(Y, Z), Y, Z}}; b.M[bone] = xform(b.R[bone], p[anchor] - b.R[bone] * REST[anchor]); };
    if ((ok[0] = A({0, 1, 10, 11}))) frame(0, p[10] - p[11], p[1] - p[0], 0);
    if ((ok[1] = A({1, 2, 4, 5}))) { if (b.alive) { b.R[1] = ortho(arc(norm(b.RT * (REST[2] - REST[1])), norm(p[2] - p[1])) * b.RT); b.M[1] = xform(b.R[1], p[1] - b.R[1] * REST[1]); } else frame(1, p[4] - p[5], p[2] - p[1], 1); }
    for (int i = 2; i < B_N; i++) {
        auto& d = BONES[i]; if (!(ok[i] = A({d.a, d.b}))) continue;
        V3 rd = norm(REST[d.b] - REST[d.a]); M3 base = ok[d.parent] /* antebraço, coxa e canela torcem junto com o membro de cima */ ? b.R[d.parent] : b.R[i]; if (i == B_HEAD && ok[d.parent]) { if (b.alive) { base = b.HR; for (int c = 0; c < 3; c++) b.hrel.c[c] = tmul(b.R[d.parent], b.HR.c[c]); } else base = b.R[d.parent] * b.hrel; } b.R[i] = ortho(arc(norm(base * rd), norm(p[d.b] - p[d.a])) * base);
        if (!b.alive && ok[d.parent] && (i == B_UAL || i == B_UAR || i == B_THL || i == B_THR)) { // o braço e a coxa giram no próprio eixo conforme o plano do cotovelo e do joelho
            bool arm = i <= B_UAR; int k = arm ? i - B_UAL : 2 + i - B_THL, c = d.b + 2; if (b.act >> c & 1) { V3 ax = norm(p[d.b] - p[d.a]), e = norm(p[c] - p[d.b]), q = e - ax * dot(e, ax); float sn = len(q); V3 f = arm ? b.R[i].c[2] : b.R[i].c[2] * -1.f; f = norm(f - ax * dot(f, ax));
                float w = sat((sn - .15f) * 3); if (w > 0) { q = q / sn; float al = clampf(std::atan2(dot(cross(f, q), ax), dot(f, q)), -1.1f, 1.1f); b.tw[k] += (al - b.tw[k]) * w * .15f; } b.R[i] = axisAngle(ax, b.tw[k]) * b.R[i]; } }
        b.M[i] = xform(b.R[i], p[d.a] - b.R[i] * REST[d.a]);
    }
    b.ref = -1; for (int i : {1, 0, 7, 8, 3, 4, 2, 9, 10, 5, 6, 11, 12}) if (ok[i]) { b.ref = i; break; }
    if (b.ref < 0) b.ref = 1;
    for (int it = 0; it < 5; it++) for (int i = 0; i < B_N; i++) if (!ok[i]) {
        int par = BONES[i].parent; if (i == B_TORSO) par = B_PELVIS;
        if (ok[par]) { b.M[i] = b.M[par]; b.R[i] = b.R[par]; ok[i] = true; continue; }
        for (int k = 0; k < B_N; k++) if (ok[k] && k != i && BONES[k].parent == i) { b.M[i] = b.M[k]; b.R[i] = b.R[k]; ok[i] = true; break; }
    }
    for (int i = 0; i < B_N; i++) b.PM[i] = b.hasPM ? old[i] : b.M[i];
    b.hasPM = true;
}
void Game::sim(Body& b, float dt) {
    if (b.dying <= 0 && b.still > 2.2f && b.twitch <= 0) return;
    const float g = 9.81f; float mv = 0;
    for (int j = 0; j < J_N; j++) if (b.act >> j & 1) { V3 v = (b.p[j] - b.pp[j]) * .9985f; float l = len(v); if (l > .095f) v *= .095f / l; else if (l < .004f && b.still2 > .2f && b.twitch <= 0 && b.dying <= 0) v *= .93f; /* a carne amortece e o corpo assenta */ mv = std::max(mv, l); b.pp[j] = b.p[j]; b.p[j] += v + V3{0, -g * dt * dt, 0}; }
    b.tone = std::max(b.dying > 0 ? .12f : 0.f, b.tone - dt * 1.5f); musculo(b, dt); // os músculos soltam aos poucos
    if (b.twitch > 0) { b.twitch -= dt; if (r.f() < .10f) { int j = 6 + r.u() % 12; if (b.act >> j & 1) b.pp[j] -= r.ball() * .010f + V3{0, .004f, 0}; } }
    if (b.dying > 0) { if (!b.cuts.empty()) { auto& c = CUTS[b.cuts.back().id]; b.stumpP = mulP(b.M[c.inner], c.J); } agony(b, dt); }
    for (int it = 0; it < 9; it++) {
        for (auto& c : CONS) {
            if (!(b.act >> c.a & 1) || !(b.act >> c.b & 1)) continue; float rl = len(REST[c.a] - REST[c.b]); V3 d = b.p[c.b] - b.p[c.a]; float l = len(d) + 1e-6f;
            if (c.mn > 0) { if (l > rl * c.mn) continue; rl *= c.mn; } V3 q = d * ((l - rl) / l * c.k / (MASSA[c.a] + MASSA[c.b])); b.p[c.a] += q * MASSA[c.b]; b.p[c.b] -= q * MASSA[c.a];
        }
        if (it % 2 == 0) juntas(b);
        if (it % 3 == 1) toca(b);
        if (it % 3 == 2) for (int j = 0; j < J_N; j++) if ((b.act & b.col) >> j & 1) { V3 n; if (pushOut(b.p[j], JR[j], &n)) { V3 v = b.p[j] - b.pp[j]; float vn = dot(v, n); V3 t = v - n * vn; b.pp[j] = b.p[j] - t * (b.p[j].y > .3f ? .95f : .72f) - n * std::max(0.f, vn * .1f); } }
    }
    b.still = mv < .0016f ? b.still + dt : 0; b.still2 = mv < .006f ? b.still2 + dt : 0;
}

// ---------------------------------------------------------------- gore
bool Game::gone(const Body& b, V3 rp) const { for (auto& c : b.cuts) { float d = region(CUTS[c.id], rp); if (c.keep ? d > 0 : d < 0) return true; } return false; }
void Game::wound(Body& b, V3 rp, float rad) {
    b.drip = std::max(b.drip, .25f);
    if (b.wounds.size() < 24) { b.wounds.push_back(v4(rp, rad)); return; }
    int k = 0; float bd = 1e9f; for (int i = 0; i < 24; i++) { float d = len(V3{b.wounds[i].x, b.wounds[i].y, b.wounds[i].z} - rp); if (d < bd) { bd = d; k = i; } }
    V4& w = b.wounds[k]; V3 c = mix({w.x, w.y, w.z}, rp, .3f); w = v4(c, std::min(.12f, std::max(w.w, rad) + .10f * std::min(bd, .06f)));
}
void Game::kill(Body& b, V3 imp, int bone) {
    if (!b.alive) return;
    falaCorta(&b, bone == B_HEAD ? .02f : .12f); b.alive = false; b.ragdoll = true; kills++; b.twitch = r.f() < .55f ? r.f(1.f, 4.5f) : 0;
    for (int j = 0; j < J_N; j++) { V3 v = b.mot && b.jdt > 0 ? (b.p[j] - b.pp[j]) / b.jdt : b.vel; float l = len(v); if (l > 5) v *= 5 / l; b.pp[j] = b.p[j] - v * (1 / 120.f); } // cai com o movimento que tinha
    b.tone = bone == B_HEAD ? 0 : r.f(.35f, 1.f); scare(b.pos, bone == B_HEAD ? .55f : .35f);
    auto& d = BONES[bone]; for (int j = 0; j < J_N; j++) { float k = (j == d.a || j == d.b) ? 1.f : (bone == 1 && (j == 4 || j == 5 || j == 0)) ? .75f : .32f; b.pp[j] -= imp * (k / 120.f); }
    dropWeapon(b, imp);
}
Body* Game::sever(Body& b, int id, V3 imp, bool explode) {
    const CutDef& c = CUTS[id]; uint32_t need = 1u << c.prox | 1u << c.stub;
    if ((b.act & need) != need || !(b.col >> c.stub & 1) || b.cuts.size() >= 8 || gone(b, c.J + c.d * .03f)) return nullptr;
    for (auto& k : b.cuts) if (k.id == id) return nullptr;
    V3 w = mulP(b.M[c.inner], c.J), wd = norm(mulD(b.M[c.inner], c.d)); limbs++; gpele = {b.skin.x, b.skin.y, b.skin.z, 2};
    Body* n = nullptr;
    if (!explode) {
        n = new Body(b); n->alive = false; n->ragdoll = true; n->ref = c.outer; n->act &= need | c.rest; n->col = n->act & ~(1u << c.prox); if (id == C_NECK) n->col = n->act; n->cuts.push_back({id, true}); n->weapon = false; n->dying = 0; n->tone = 0; n->still = n->still2 = 0; n->pooled = false; n->dummy = false;
        std::erase_if(n->emits, [&](Emit& e) { return !(c.bones >> e.bone & 1); });
        if (b.alive) for (int j = 0; j < J_N; j++) n->pp[j] = n->p[j] - b.vel * (1 / 120.f);
        V3 kick = imp * r.f(.7f, 1.15f) + V3{0, r.f(.8f, 2.4f), 0}; V3 spin = r.ball() * 1.8f; for (int j = 0; j < J_N; j++) n->pp[j] -= (kick + cross(spin, n->p[j] - n->p[c.prox]) * 3) * (1 / 120.f);
        n->emits.push_back({c.outer, c.J + c.d * .02f, -c.d, 4.5f, 4.5f, .55f}); n->twitch = id == C_NECK ? 0 : r.f(.3f, 1.4f); bodies.push_back(n);
        if (id == C_WAIST) for (int k = 0; k < 2; k++) gut(n, B_PELVIS, {r.f(-.05f, .05f), 1.04f, .02f}, 16, imp * .2f + V3{0, 1.5f, 0} + r.ball());
    } else if (id != C_NECK) { for (int k = 0; k < 9; k++) gib(w + wd * r.f(0, .2f) + r.ball() * .05f, imp * r.f(.3f, 1.f) + r.ball() * 3 + V3{0, 2, 0}, r.f() < .2f ? R_BONEBIT : R_CHUNK0 + r.u() % 3, r.f(.6f, 1.1f)); }
    { static const float R[C_N] = {.045f, .036f, .036f, .028f, .028f, .058f, .058f, .040f, .040f, .100f}; int q = id == C_WAIST ? 9 : 4 + r.u() % 3; tiras(&b, c.inner, c.J, c.d, R[id], q, imp * .5f); if (n) tiras(n, c.outer, c.J, c.d * -1.f, R[id], q - 1, imp * .3f); }
    if (explode && (id == C_FOREL || id == C_FORER)) for (int k = 0; k < 4; k++) gib(w + wd * .12f + r.ball() * .04f, imp * r.f(.5f, 1.2f) + r.ball() * 2.5f + V3{0, 2, 0}, R_FINGER, r.f(.9f, 1.05f), .7f);
    b.act &= ~c.rest; if (id == C_WAIST) b.act &= ~(1u << J_PELVIS); else b.col &= ~(1u << c.stub);
    b.cuts.push_back({id, false}); b.still = b.still2 = 0; b.pooled = false;
    std::erase_if(b.emits, [&](Emit& e) { return (c.bones >> e.bone & 1) && e.bone != c.inner; });
    b.emits.push_back({c.inner, c.J - c.d * .02f, c.d, id == C_NECK ? 7.f : 6.f, id == C_NECK ? 7.f : 6.f, id == C_NECK ? 1.3f : 1.f});
    if (id == C_WAIST) { for (int k = 0; k < 3; k++) gut(&b, B_TORSO, {r.f(-.07f, .07f), 1.12f, r.f(-.01f, .05f)}, 20 + r.u() % 8, imp * .35f + r.ball() * 1.5f); for (int k = 0; k < 10; k++) gib(w + r.ball() * .1f, imp * r.f(.2f, .9f) + r.ball() * 2.5f + V3{0, 1.5f, 0}, R_CHUNK0 + r.u() % 3, r.f(.7f, 1.4f)); auto Og = [&](int m, float bl) { gib(w + r.ball() * .07f, imp * r.f(.15f, .6f) + r.ball() * 1.6f + V3{0, 1.2f, 0}, m, r.f(.92f, 1.05f), bl); }; Og(R_LIVER, 1); Og(R_KIDNEY, .8f); if (r.f() < .5f) Og(R_KIDNEY, .8f); Og(R_VERT, .5f); Og(R_VERT, .5f); Og(R_FLAP, .8f); Og(R_FLAP, .8f); if (r.f() < .4f) Og(R_LUNG, 1); }
    if (id == C_ARMR || id == C_FORER) if (b.weapon) { b.weapon = false; gib(w, imp * .4f + V3{0, 2, 0}, b.type ? R_PISTOL : R_MACHETE, 1, 0); }
    V3 out = norm(wd + norm(imp + V3{0, .01f, 0}) * .7f); spray(w, out, 130, 5.5f, .75f, .0075f); spray(w, norm(imp + V3{0, .1f, 0}), 90, 8, .4f, .006f); mist(w, norm(imp + V3{0, .1f, 0}), .26f, 5, .45f);
    for (int k = 0; k < 4; k++) splatter(w, r.cone(norm(imp + V3{0, .02f, 0}), .55f), 4.5f, r.f(.25f, .6f), true);
    splatter(w, {r.f(-.2f, .2f), -1, r.f(-.2f, .2f)}, 2.5f, r.f(.35f, .6f), false); for (int k = 0; k < 3; k++) gib(w, imp * r.f(.3f, .8f) + r.ball() * 2.5f + V3{0, 2, 0}, k ? R_CHUNK0 + r.u() % 3 : R_BONEBIT, r.f(.5f, .85f));
    playAt(S_CRACK, w, 1.0f, r.f(.85f, 1.08f)); playAt(S_CARNE, w, 1.0f, r.f(.8f, .95f));
    return n;
}
void Game::burstHead(Body& b, V3 dir) {
    V3 h = mulP(b.M[B_HEAD], {0, 1.70f, 0}); size_t nc = b.cuts.size(); sever(b, C_NECK, dir * 3, true); if (b.cuts.size() == nc) return; heads++;
    auto V = [&](float a) { return dir * r.f(1.2f, 6.f) * a + r.ball() * 3.2f + V3{0, r.f(.5f, 3.f), 0}; };
    for (int k = 0; k < 11; k++) gib(h + r.ball() * .07f, V(1), R_SKULLBIT, r.f(.55f, 1.05f), .7f);
    for (int k = 0; k < 7; k++) gib(h + r.ball() * .05f, V(1.1f), R_BRAIN, r.f(.45f, 1.f));
    for (int k = 0; k < 2; k++) gib(h + dir * .05f, V(.7f), R_EYE, 1, .3f);
    gib(h + V3{0, -.08f, 0}, V(.45f), R_JAW, 1, .8f); for (int k = 0; k < 9; k++) gib(h + V3{0, -.06f, 0} + r.ball() * .03f, V(.8f), R_TOOTH, 1, .15f); for (int k = 0; k < 2; k++) gib(h + r.ball() * .07f, V(.6f), R_EAR, 1, .4f); for (int k = 0; k < 5; k++) gib(h + r.ball() * .07f, V(.8f), R_FLAP, r.f(.55f, 1.05f), .8f); gib(h, V(.4f), R_VERT, .75f, .5f);
    for (int k = 0; k < 14; k++) gib(h + r.ball() * .06f, V(1), R_CHUNK0 + r.u() % 3, r.f(.35f, .8f));
    spray(h, norm(dir + V3{0, .3f, 0}), 520, 8.5f, .8f, .0075f); spray(h, {0, 1, 0}, 180, 4.5f, .8f, .007f); mist(h, dir, .42f, 13, .55f);
    for (int k = 0; k < 13; k++) splatter(h, r.cone(dir, .6f), 6, r.f(.25f, .8f), true, k < 7);
    b.soak = std::max(b.soak, .34f); playAt(S_POP, h, 1.7f, r.f(.85f, 1.1f));
}

void Game::fire(int n) {
    n = std::min(n, shells); if (n <= 0 || cool > 0 || reloadT >= 0) return;
    shells -= n; cool = .28f; flash = 1; recoilV += n == 2 ? 15.f : 9.5f; shake = n == 2 ? 1.f : .6f; jv += V3{.55f * n, r.f(-.35f, .35f) * n, r.f(-.7f, .7f) * n}; recYaw = r.f(-1, 1) * .02f * n; play(n == 2 ? S_SHOT2 : S_SHOT, n == 2 ? 1.f : .85f, r.f(.95f, 1.04f));
    M3 C = rotY(yaw) * rotX(pitch); V3 o = pos + V3{0, eyeY, 0}, fw = -C.c[2], mz = o + C * V3{.11f, -.10f, -.75f};
    for (int k = 0; k < 3 * n; k++) parts.push_back({mz + r.ball() * .03f, {}, r.f(.12f, .26f) * (n == 2 ? 1.3f : 1), 1, 0, r.f(.03f, .06f), {60, 30, 10, 1}, 2, r.f(0, 6), 0, r.f()});
    for (int k = 0; k < 7 * n; k++) parts.push_back({mz, fw * r.f(.4f, 2.2f) + C.c[1] * r.f(.1f, .5f) + r.ball() * .35f, r.f(.02f, .05f), r.f(.14f, .36f), 0, r.f(.5f, 1.5f), {.36f, .35f, .34f, .085f}, 0, r.f(0, 6), r.f(-1, 1), r.f()});
    for (int k = 0; k < 16 * n; k++) parts.push_back({mz, norm(fw + r.ball() * .35f) * r.f(5, 20), r.f(.006f, .013f), 0, 0, r.f(.04f, .16f), {80, 36, 9, 1}, 3, 0, 0, r.f()});
    know = pos; knowT = time; // o tiro denuncia a posição
    struct Hit { V3 rp, wp, d; int bone; }; std::vector<std::pair<Body*, std::vector<Hit>>> hs; int deco = 0;
    for (int k = 0; k < 12 * n; k++) {
        V3 d = r.cone(fw, k % 3 ? .036f : .060f); float t; V3 nn; if (!rayW(o, d, 60, t, nn)) t = 60; Body* bb = nullptr; int bn = 0; float bt = t; V3 brp;
        for (Body* b : bodies) {
            V3 c = mulP(b->M[b->ref], REST[BONES[b->ref].a]) - o; float pr = dot(c, d); if (len(c - d * pr) > 1.5f || pr < -1.5f) continue;
            for (int i = 0; i < B_N; i++) {
                V3 A = REST[BONES[i].a], E = REST[BONES[i].b]; if (i == B_HEAD) A = {0, 1.62f, .02f}, E = {0, 1.74f, 0}; if (i == B_TORSO) A = {0, 1.15f, 0}, E = {0, 1.40f, 0}; if (i == B_PELVIS) A = {0, .93f, 0}, E = {0, 1.04f, 0}; if (i == B_FAL || i == B_FAR) E = E + (E - A) * .5f;
                // raio no espaço de repouso contra o SDF real do corpo
                V3 ro = invMulP(b->M[i], o), rd = invMulD(b->M[i], d); V3 m = (A + E) * .5f; float R = len(E - A) * .5f + BONES[i].radius + .05f; float q = dot(m - ro, rd); if (len(ro + rd * q - m) > R) continue;
                float s = std::max(0.f, q - R), e = std::min(bt, q + R);
                while (s < e) { V3 x = ro + rd * s; float f = sdfAt(b->variant, x); V3 pa = x - A, ba = E - A; float h = sat(dot(pa, ba) / dot(ba, ba)); f = std::max(f, len(pa - ba * h) - BONES[i].radius - .02f); if (f < .004f && !gone(*b, x)) { bool in = false; for (auto& w : b->wounds) if (len(x - V3{w.x, w.y, w.z}) < w.w * .8f) in = true; if (!in) { bt = s; bb = b; bn = i; brp = x; break; } } s += std::max(f * .8f, .006f); }
            }
        }
        if (bb) { auto it = std::find_if(hs.begin(), hs.end(), [&](auto& x) { return x.first == bb; }); if (it == hs.end()) { hs.push_back({bb, {}}); it = hs.end() - 1; } it->second.push_back({brp, o + d * bt, d, bn}); }
        else if (t < 59) { V3 h = o + d * t; decal(h, nn, r.f(.028f, .055f), 3, r.f(0, 50)); if (deco++ < 8) for (int q = 0; q < 2; q++) parts.push_back({h + nn * .03f, nn * r.f(.4f, 1.6f) + r.ball() * .4f, .03f, r.f(.2f, .45f), 0, r.f(.5f, 1.3f), {.55f, .52f, .47f, .30f}, 0, r.f(0, 6), r.f(-1, 1), r.f()}); if (deco == 1 || deco == 5) { V3 q = h - nn * .03f; int mt = M_FLOOR; for (int i : cell(q)) { auto& bx = L->boxes[i]; if (q.x > bx.a.x && q.x < bx.b.x && q.y > bx.a.y && q.y < bx.b.y && q.z > bx.a.z && q.z < bx.b.z) mt = bx.mat; }
                bool az = mt == M_TILEWALL || mt == M_FLOORTILE; float vv = deco == 1 ? .85f : .5f; if (mt == M_RUST || mt == M_STEEL) playAt(S_ARMA, h, vv, r.f(1.0f, 1.3f)); playAt(az ? S_AZULEJO : S_RICO, h, vv, r.f(.88f, 1.12f)); } }
    }
    for (Body* b : bodies) if (b->alive && !b->dummy && !b->panic) { V3 c = b->pos + V3{0, 1.2f, 0} - o; float D = len(c); if (D < 11 && dot(fw, c / D) > .955f && r.f() < 1.1f - .6f * b->sty.courage) b->duck = r.f(.3f, .85f); } // abaixa e cobre a cabeça
    for (auto& [b, v] : hs) {
        int cnt[B_N] = {}; V3 ac[B_N], aw[B_N], dir; float dmgT = 0; float dist = len(v[0].wp - o), close = sat(1.4f - dist / 7);
        for (auto& h : v) {
            cnt[h.bone]++; ac[h.bone] += h.rp; aw[h.bone] += h.wp; dir += h.d; V3 rd = invMulD(b->M[h.bone], h.d); bool limb = h.bone >= B_UAL; float rad = r.f(.021f, .033f) * (limb ? .9f : 1.1f) * (.8f + .35f * close); wound(*b, h.rp + rd * rad * .3f, rad);
            dmgT += h.bone == B_HEAD ? 38 : h.bone <= B_TORSO ? 13 : 8; spray(h.wp, norm(-h.d + V3{0, .35f, 0}), 9, 3.2f, .8f, .006f); spray(h.wp, h.d, 13, 8.5f, .35f, .0065f); if (r.f() < .6f) mist(h.wp, h.d * .6f, .13f, 1, .42f); if (r.f() < .80f) splatter(h.wp, r.cone(h.d, .22f), 8, r.f(.12f, .46f), true, r.f() < .3f); if (r.f() < .35f) splatter(h.wp, {r.f(-.35f, .35f), -1, r.f(-.35f, .35f)}, 2.4f, r.f(.10f, .30f), false); if (r.f() < .25f) gib(h.wp, h.d * r.f(1, 5) + r.ball() * 1.5f + V3{0, 1.2f, 0}, R_CHUNK0 + r.u() % 3, r.f(.25f, .55f), .6f);
        }
        dir = norm(dir); playAt(S_CARNE, v[0].wp, .85f + .07f * std::min<int>(v.size(), 9), r.f(.9f, 1.1f)); if (dist < 3.5f) sujo = std::min(1.f, sujo + .022f * v.size() * (1.2f - dist / 3.5f)); if (dist < 2.6f) { lens = std::min(1.f, lens + .35f + .05f * v.size()); lensSeed = r.f(); }
        gpele = {b->skin.x, b->skin.y, b->skin.z, 2}; V3 imp = dir * (1.6f + .24f * v.size()) + V3{0, .5f, 0}; for (int i = 0; i < B_N; i++) if (cnt[i]) { ac[i] = ac[i] / (float)cnt[i]; aw[i] = aw[i] / (float)cnt[i]; }
        bool was = b->alive; b->hp -= dmgT; b->hit = true; b->hurtT = r.f(.7f, 1.3f); b->soak = std::max(b->soak, std::min(.26f, .015f * v.size())); if (was) { b->lean += V3{dir.x, 0, dir.z} * (.05f * v.size()); b->leanV += V3{dir.x, 0, dir.z} * (.9f * v.size()); b->stun = std::max(b->stun, .25f + .05f * v.size()); for (auto& h : v) flinch(*b, h.bone, h.d, .55f); { int bx = 0; for (int i = 1; i < B_N; i++) if (cnt[i] > cnt[bx]) bx = i; pain(*b, bx, ac[bx], v.size()); } b->vel += V3{dir.x, 0, dir.z} * std::min(2.6f, .22f * v.size()); b->morale -= .04f * v.size(); }
        else { b->still = b->still2 = 0; b->dying -= cnt[B_HEAD] ? 99.f : .6f * v.size(); for (auto& h : v) for (int j : {BONES[h.bone].a, BONES[h.bone].b}) if (b->act >> j & 1) b->pp[j] -= (h.d + V3{0, .35f, 0}) * (.55f / 120.f * 2); }
        bool legs = false, head = false; Body* tgt = b;
        // cabeça: estoura inteira ou perde um pedaço do crânio
        if (cnt[B_HEAD] >= 4) { if (was) kill(*b, imp, B_HEAD); bool meia = false; for (auto& c : b->cuts) meia |= c.id >= C_CRANA || c.id == C_NECK; if (!meia && cnt[B_HEAD] < 10 && dist > 1.3f && b->cuts.size() < 8 && r.f() < .55f) topoCranio(*b, dir); else burstHead(*b, dir); head = true; }
        else if (cnt[B_HEAD] >= 2) { V3 rd = invMulD(b->M[B_HEAD], dir); wound(*b, ac[B_HEAD] + rd * .02f, .046f + .006f * cnt[B_HEAD]); wound(*b, ac[B_HEAD] + rd * .13f, .055f); for (int k = 0; k < 4; k++) gib(aw[B_HEAD] + dir * .12f, dir * r.f(2, 6) + r.ball() * 2 + V3{0, 1.5f, 0}, k < 2 ? R_SKULLBIT : R_BRAIN, r.f(.4f, .8f)); spray(aw[B_HEAD] + dir * .1f, dir, 160, 9, .4f, .007f); for (int k = 0; k < 4; k++) splatter(aw[B_HEAD], r.cone(dir, .3f), 6, r.f(.3f, .7f), true, k < 2); for (int k = 0; k < 3; k++) gib(aw[B_HEAD], dir * r.f(1, 4) + r.ball() * 2.f + V3{0, 1.2f, 0}, k ? R_TOOTH : R_EAR, 1, .3f); playAt(S_POP, aw[B_HEAD], 1.1f, 1.2f); }
        // tronco: bissecção com os dois canos de perto; cratera e vísceras
        int tr = cnt[B_TORSO] + cnt[B_PELVIS]; int mb = cnt[B_TORSO] >= cnt[B_PELVIS] ? B_TORSO : B_PELVIS;
        if (tr >= 15 && dist < 2.7f && ac[mb].y < 1.36f) { if (was) kill(*b, imp * .7f, B_TORSO); if (sever(*b, C_WAIST, imp * .65f, false)) legs = true; }
        if (tr >= 6 && !legs) { V3 rd = invMulD(b->M[mb], dir); float R = std::min(.088f, .040f + .0036f * tr); wound(*b, ac[mb] + rd * .025f, R); if (dist < 5) { wound(*b, ac[mb] + rd * .16f, R * 1.1f); V3 bk = aw[mb] + dir * .25f; spray(bk, dir, 170, 8, .5f, .008f); for (int k = 0; k < 6; k++) splatter(bk, r.cone(dir, .42f), 5, r.f(.3f, .85f), true); for (int k = 0; k < 6; k++) gib(bk, dir * r.f(1.5f, 5) + r.ball() * 2 + V3{0, 1.5f, 0}, r.f() < .3f ? R_BONEBIT : R_CHUNK0 + r.u() % 3, r.f(.4f, .9f)); }
            if (dist < 6) { V3 o = aw[mb] + dir * .06f; auto Og = [&](int m, float s, float bl, float f) { gib(o + r.ball() * .05f, dir * r.f(.6f, 4.f) * f + r.ball() * 1.8f + V3{0, 1.3f, 0}, m, s, bl); }; float y = ac[mb].y;
                if (y > 1.13f) { for (int k = 1 + r.u() % 3; k--;) Og(R_RIB, r.f(.7f, 1.f), .4f, 1); if (tr >= 8) Og(R_LUNG, r.f(.55f, .85f), 1, .7f); if (tr >= 9 && y > 1.2f && std::fabs(ac[mb].x - .018f) < .07f && !b->coracao) { b->coracao = true; Og(R_HEART, 1, 1, .8f); } } else { if (tr >= 8) Og(r.f() < .5f ? R_LIVER : R_KIDNEY, r.f(.7f, 1.f), 1, .6f); if (r.f() < .4f) Og(R_VERT, 1, .5f, .9f); }
                for (int k = 0; k < 2; k++) Og(R_FLAP, r.f(.55f, 1.f), .8f, 1); tiras(b, mb, ac[mb], rd * -1.f, R * .9f, 5, dir * -.8f); splatter(o, r.cone(dir, .3f), 6, r.f(.4f, .8f), true, true); }
            if (ac[mb].y < 1.21f && R > .06f) for (int k = 0; k < (tr >= 10 ? 3 : 1); k++) gut(b, mb, ac[mb] + rd * .03f, 14 + r.u() % 10, dir * -.5f + r.ball()); b->emits.push_back({mb, ac[mb], -rd, 3.5f, 3.5f, .5f}); }
        // membros
        for (int s = 0; s < 2; s++) {
            if (cnt[B_FAL + s] >= 3) sever(*b, C_FOREL + s, imp * .9f, cnt[B_FAL + s] >= 6);
            if (cnt[B_UAL + s] >= 3) sever(*b, C_ARML + s, imp * .9f, false);
            if (cnt[B_SHL + s] + cnt[B_FTL + s] >= 4) { if (sever(*b, C_SHINL + s, imp * .7f, false)) legs = true; }
            if (cnt[B_THL + s] >= 5) { if (sever(*b, C_LEGL + s, imp * .7f, false)) legs = true; }
        }
        if (b->alive) {
            int arm = -1; for (auto& c : b->cuts) if (c.id >= C_ARML && c.id <= C_FORER && !(b->lost >> ((c.id - C_ARML) % 2) & 1)) arm = (c.id - C_ARML) % 2;
            if (arm >= 0 && !legs && !head && !cnt[B_HEAD] && cnt[B_TORSO] < 7 && b->lost == 0) b->hp = std::max(b->hp, r.f(35, 70));
            if (b->hp <= 0 && !legs && !head && !cnt[B_HEAD] && b->fatal <= 0 && b->lost == 0 && r.f() < .38f) { dropWeapon(*b, imp); b->fatal = r.f(.8f, 2.6f); b->kneelT = 1; b->gutH = 1; b->stun = 9; say(*b, F_DOR, 1.3f); b->voice = 1.2f; scare(b->pos, .3f); } // cai de joelhos antes de morrer
            else if (b->hp <= 0 || legs || head) { bool wst = false; for (auto& c : b->cuts) wst |= c.id == C_WAIST; kill(*b, imp, cnt[B_HEAD] ? B_HEAD : tr ? B_TORSO : v[0].bone); if (!head && !cnt[B_HEAD] && (legs ? !wst || r.f() < .4f : r.f() < .62f)) startDying(*b, wst ? r.f(2.5f, 5) : legs ? r.f(7, 17) : r.f(3, 9)); if (legs && !head) { b->twitch = r.f(4, 8); if (b->dying > 0) say(*b, F_GRITO, 1.4f); } else if (!head && !cnt[B_HEAD]) say(*b, b->dying > 0 && r.f() < .5f ? F_GRITO : F_DOR, 1.3f); }
            else if (arm >= 0) { lostArm(*b, arm, imp); if (!cnt[B_HEAD]) say(*b, r.f() < .55f ? F_BRACO : F_GRITO, 1.45f); b->voice = r.f(1.6f, 2.8f); } else if (!cnt[B_HEAD]) say(*b, F_DOR, 1.3f);
            if (cnt[B_HEAD]) falaCorta(b, .02f); // tiro na cabeça: silêncio
        }
        else if (b->dying > 0) { if (cnt[B_HEAD]) { b->dying = 0; falaCorta(b); } else say(*b, F_GRITO, 1.3f); }
        (void)tgt;
    }
}
bool Game::poca(V3 p) const { for (auto& d : decals) if (d.n.y > .7f && std::fabs(d.a.y - p.y) < .2f && (d.p.x == 2 || (d.p.x == 0 && d.a.w > .16f))) { float s = d.a.w * (d.p.w > 0 ? .22f + .78f * (1 - std::exp(-(time - d.p.z) * 2.6f / d.p.w)) : 1) * .62f, x = d.a.x - p.x, z = d.a.z - p.z; if (x * x + z * z < s * s) return true; } return false; }
void Game::pisa(V3 p, float sp, float manco, bool eu) { // um pé acabou de tocar o chão
    float D = len(p - pos), k = sat((sp - 1.2f) / 3.6f); if (!eu && D > 18) return; float v = (eu ? .20f : .34f) + (eu ? .22f : .50f) * k; if (sp < .8f) v *= .45f; v *= (1 + .3f * manco) * r.f(.82f, 1.12f); float t = r.f(.93f, 1.07f);
    bool m = poca({p.x, eu ? pos.y : std::max(0.f, p.y - .1f), p.z}); auto toca = [&](Snd s, float q) { if (eu) play(s, q, t); else playAt(s, {p.x, .05f, p.z}, q, t); }; toca(k > .45f ? S_CORRE : S_STEP, v * (m ? .6f : 1)); if (m) toca(S_MOLHADO, v * .95f);
}
void Game::hurt(float d, V3 from) { if (dead || time - hitT < .5f) return; hitT = time; dmg = std::min(1.f, dmg + d * .035f); shake = std::max(shake, .7f); V3 hd = rotY(-yaw) * V3{from.x - pos.x, 0, from.z - pos.z}; hd = len(hd) > .01f ? norm(hd) : V3{0, 0, -1}; jv += V3{-hd.z * 1.1f + r.f(-.3f, .3f), hd.x * 1.5f + r.f(-.3f, .3f), hd.x * 1.9f + r.f(-.4f, .4f)}; vel -= rotY(yaw) * hd * 1.1f; play(S_HURT, .62f, r.f(.94f, 1.04f), .03f); if (god) return; hp -= d; if (hp <= 0) { hp = 0; dead = true; deadT = 0; } }

void Game::update(float dt, const Input& in) {
    time += dt; if ((flowT -= dt) < 0) { flowField(); flowT = .2f; }
    if (!dead) { yaw -= in.mx; pitch = clampf(pitch - in.my, -1.5f, 1.5f); }
    M3 Y = rotY(yaw); V3 want = Y * V3{float(in.r) - float(in.l), 0, float(in.b) - float(in.f)}; float wl = len(want); if (wl > 0) want = want / wl; want = want * (in.run ? 5.6f : 3.6f); if (dead) want = {};
    V3 hv{vel.x, 0, vel.z}; hv += (want - hv) * sat(dt * (ground ? 11 : 2)); vel.x = hv.x; vel.z = hv.z; vel.y -= 14 * dt; if (in.jump && ground && !dead) { vel.y = 4.8f; ground = false; }
    pos += vel * dt; bool g0 = ground; ground = false; if (pos.y <= 0) { pos.y = 0; if (vel.y < 0) vel.y = 0; ground = true; }
    for (int i : cell(pos)) { auto& b = L->boxes[i]; if (b.b.y <= .01f || b.a.y > pos.y + 1.7f || b.b.y < pos.y + .02f) continue; float qx = clampf(pos.x, b.a.x, b.b.x), qz = clampf(pos.z, b.a.z, b.b.z), dx = pos.x - qx, dz = pos.z - qz, l = std::sqrt(dx * dx + dz * dz); if (l >= .34f) continue; if (pos.y > b.b.y - .25f && vel.y <= 0) { pos.y = b.b.y; vel.y = 0; ground = true; continue; } if (l > 1e-5f) { pos.x = qx + dx / l * .34f; pos.z = qz + dz / l * .34f; } else { V3 q = pos + V3{0, .8f, 0}; pushOut(q, .34f); pos.x = q.x; pos.z = q.z; } }
    if (ground && !g0) { land = .5f; if (time > .5f) { play(S_CORRE, .5f, .86f); play(S_CORRE, .4f, .95f, .035f); play(S_CORPO, .14f, 1.3f); } jv += V3{-1.1f, 0, r.f(-.4f, .4f)}; } land *= std::exp(-dt * 9); float sp = len(V3{vel.x, 0, vel.z}); if (ground) { auto fase = [&] { return std::floor((bob - 2.05f) / PI); }; float f0 = fase(); bob += sp * dt * 1.75f; if (fase() != f0) { stepJolt(sp); pisa(pos + rotY(yaw) * V3{.09f * stepSide, 0, 0}, sp, 0, true); } }
    if (dead) { deadT += dt; eyeY = mixf(eyeY, .28f, sat(dt * 4)); } else eyeY = EYE;
    for (Body* b : bodies) if (b->alive && !b->dummy) { V3 q = pos - b->pos; q.y = 0; float l = len(q); if (l < .62f && l > .01f) pos += q / l * (.62f - l) * .5f; }
    recoilV += (-recoil * 160 - recoilV * 17) * dt; recoil += recoilV * dt; kick += (recoil - kick) * sat(dt * 30); yaw += recYaw * dt * 8; recYaw *= std::exp(-dt * 10); cool -= dt; flash = std::max(0.f, flash - dt * 15); dmg = std::max(0.f, dmg - dt * .9f); lens = std::max(0.f, lens - dt * .16f); shake *= std::exp(-dt * 8);
    if (!god && !dead && hp < 100 && time - hitT > 4) hp = std::min(100.f, hp + dt * 7); swayX += (clampf(in.mx * 1.1f, -.06f, .06f) - swayX) * sat(dt * 10); swayY += (clampf(in.my * 1.1f, -.06f, .06f) - swayY) * sat(dt * 10);
    M3 C = rotY(yaw) * rotX(pitch); V3 eye = pos + V3{0, eyeY, 0}; float wt; V3 wn; float wt_ = rayW(eye, -C.c[2], .95f, wt, wn) ? .95f - wt : 0; wall += (wt_ - wall) * sat(dt * 14); audioListener(eye, C.c[0]); for (Body* b : bodies) if (b->alive || b->dying > 0 || b->mouth > 0) { if (!(b->act & 1u << J_HEAD)) falaCorta(b, .05f); b->mouth = falaStep(b, b->p[J_HEAD], dt); }
    if (in.light) torch = !torch; if (dead) { } else {
        if (in.fire2) { if (shells) fire(2); else if (cool < 0 && reloadT < 0) { play(S_DRY, .4f); reloadT = 0; } } else if (in.fire1) { if (shells) fire(1); else if (cool < 0 && reloadT < 0) { play(S_DRY, .4f); reloadT = 0; } }
        if (in.reload && shells < 2 && reloadT < 0 && cool < 0) reloadT = 0;
    }
    float fo = std::sin(folego); reloadStep(dt); camera(dt); { float k = std::max(sat((effort - .35f) * 1.5f), sat((55 - hp) / 45)); if (!dead && k > .05f && fo < 0 && std::sin(folego) >= 0) play(S_FOLEGO, .10f + .24f * k, .95f + .12f * effort); }
    // ondas
    int alive = 0; for (Body* b : bodies) alive += b->alive;
    if (studio < 0) {
        if (toSpawn == 0 && alive == 0 && (waveT -= dt) < 0) { wave++; toSpawn = std::min(4 + wave * 2, 24); waveT = 6; }
        if (toSpawn > 0 && alive < maxAlive && (spawnT -= dt) < 0) { // chegam em grupos de 3 ou 4 pela mesma entrada
            if (grpN <= 0) for (int k = 0; k < 14; k++) { V3 s = L->spawns[r.u() % L->spawns.size()]; V3 d = s - pos; float D = len(d); if (D < 7 || (!L->blocked(eye, norm(d + V3{0, -.3f, 0}), D) && dot(norm(d), -C.c[2]) > .3f && k < 10)) continue; grpP = s; grpN = 3 + r.u() % 2; grpId++; grpR = 0; break; }
            if (grpN > 0) { Body* b = spawn(grpP + V3{r.f(-.4f, .4f), 0, r.f(-.4f, .4f)}, r.u() % NVAR, grpR == 2 || r.f() < .12f); b->squad = grpId; b->rank = grpR++; b->yaw = std::atan2(pos.x - grpP.x, pos.z - grpP.z); know = pos; knowT = time; toSpawn--; grpN--; spawnT = grpN > 0 ? r.f(.25f, .6f) : r.f(2.f, 4.5f); } else spawnT = .3f; }
    }
    updateVis(); director(dt);
    // corpos
    static float acc = 0; acc += dt; int ns = std::min(6, (int)(acc * 120)); acc -= ns / 120.f; if (acc > .05f) acc = 0;
    for (size_t i = 0; i < bodies.size(); i++) {
        Body& b = *bodies[i]; b.age += dt; if (b.wounds.size()) b.drip = std::min(1.f, b.drip + dt * .22f);
        if (b.alive) { enemy(b, dt); if (b.alive) animate(b, dt); }
        if (!b.alive) { for (int s = 0; s < ns; s++) sim(b, 1 / 120.f); if (b.dying > 0 || b.still < 2.2f) maoMorta(b, dt); else for (int s = 0; s < 2; s++) for (int q = 0; q < 4; q++) b.ph[s][q] = b.hnd[s][q]; }
        if (!b.alive) { // o corpo bate no chão: tronco, quadril e cabeça, cada um na sua hora
            static const int J[3] = {0, 2, 3}; b.quedaT -= dt; bool pedaco = b.ref != B_TORSO; for (int q = 0; q < 3; q++) { int j = pedaco && !(b.act >> J[q] & 1) ? BONES[b.ref].b : J[q]; if (!(b.act >> j & 1)) continue; float vy = (b.p[j].y - b.pp[j].y) * 120, f = -b.queda[q]; b.queda[q] = ns ? vy : b.queda[q];
                if (ns && f > 1.1f && vy > -f * .4f && b.quedaT <= 0) { b.quedaT = .13f; float v = std::min(1.f, .22f + f * .20f) * (q == 2 ? .5f : 1); playAt(S_CORPO, b.p[j], pedaco ? v * .55f : v, (pedaco ? 1.35f : q == 2 ? 1.25f : 1) * r.f(.92f, 1.08f)); if (b.wounds.size() > 5 || pedaco) playAt(S_SPLAT0, b.p[j], v * .6f, r.f(.8f, 1.f)); } } }
        else { if (b.joelho < .72f && b.kneel >= .72f) playAt(S_CORPO, b.pos + V3{0, .1f, 0}, .5f, r.f(1.2f, 1.35f)); b.joelho = b.kneel; }
        { float e = 0; V3 q; for (auto& k : b.emits) if (k.life > 0) { float w = k.life / k.max * k.rate; if (w > e) { e = w; q = mulP(b.M[k.bone], k.rp); } } float s = std::fabs(std::sin(b.age * 5.2f + b.seed)); if (e > .12f && s > .8f && b.jatoS <= .8f) playAt(S_JATO, q, .55f * std::min(1.f, .3f + e), r.f(.9f, 1.1f)); b.jatoS = s; } // cada pulso da artéria
        matrices(b);
        for (auto& e : b.emits) { // jatos arteriais pulsantes
            if (e.life <= 0) continue; e.life -= dt; float k = e.life / e.max, pu = .25f + .75f * std::pow(std::fabs(std::sin(b.age * 5.2f + b.seed)), 3.f); V3 p = mulP(b.M[e.bone], e.rp), d = norm(mulD(b.M[e.bone], e.rd)); e.acc += dt * 460 * k * e.rate * pu; if (pu > .9f && k > .35f && r.f() < dt * 16) splatter(p, r.cone(norm(d + V3{0, -.12f, 0}), .16f), 1.2f + 2.2f * k, r.f(.08f, .26f), true); int n = e.acc; e.acc -= n; spray(p, norm(d + V3{0, .15f, 0}), n, (.6f + 3.6f * k * pu) * std::min(1.f, e.rate + .2f), .16f, .0085f);
        }
        if (!b.alive) b.dead += dt; if (!b.alive && !b.pooled && (b.still2 > .25f || (b.dead > 1.6f && b.still2 > 0))) { b.pooled = true; auto pool = [&](V3 p, float s) { float t; V3 n; if (rayW(p + V3{0, .12f, 0}, {0, -1, 0}, 1.6f, t, n) && n.y > .5f) decal(p + V3{0, .12f - t, 0}, n, s, 2, r.f(0, 90), r.f(12, 28)); };
            for (auto& e : b.emits) pool(mulP(b.M[e.bone], e.rp), r.f(.66f, 1.05f) * std::min(1.2f, .6f + e.rate * .5f)); if (b.wounds.size() > 3 && (b.act & 3)) { V4 w = b.wounds[b.wounds.size() / 2]; pool(mulP(b.M[b.ref], {w.x, w.y, w.z}), r.f(.85f, 1.30f)); } }
        if (!b.alive && b.still2 <= 0 && b.wounds.size() && r.f() < dt * 9) { int j = b.act & 1 ? 0 : BONES[b.ref].a; if (b.p[j].y < .3f) decal({b.p[j].x, 0, b.p[j].z}, {0, 1, 0}, r.f(.1f, .24f), 0, r.u() % 8); }
        if (b.alive && b.cuts.size() && r.f() < dt * 11) decal({b.pos.x + r.f(-.22f, .22f), 0, b.pos.z + r.f(-.22f, .22f)}, {0, 1, 0}, r.f(.04f, .19f), 0, r.u() % 8);
        if (b.alive && b.wounds.size() && r.f() < dt * 7) { V4 w = b.wounds[r.u() % b.wounds.size()]; drops.push_back({b.pos + V3{r.f(-.15f, .15f), .8f, r.f(-.15f, .15f)}, b.vel * .4f, r.f(.003f, .007f), 3, r.f()}); (void)w; }
    }
    for (auto& g : gibs) {
        g.life -= dt; g.pm = xform(g.r, g.p, {g.sc, g.sc, g.sc}); g.has = true; if (g.rest) continue;
        if (g.preso > 0) { // colado na parede ou no teto: escorre devagar deixando rastro, depois cai
            g.preso -= dt; V3 d = V3{0, -1, 0} + g.nn * g.nn.y; float l = len(d); if (l > .3f) { float v = g.desliza * (.35f + .65f * vnoise({g.p.y * 14, g.seed * 50, 1})); g.p += d * (v * dt / l); g.risco += v * dt; if (g.risco > .030f) { g.risco = 0; decal(g.p - g.nn * g.rad * .8f, g.nn, g.rad * r.f(1.1f, 1.7f), 0, r.u() % 8); } } if (r.f() < dt * 2.2f) drops.push_back({g.p, {}, r.f(.0015f, .0035f), 3, r.f()});
            if (g.preso <= 0) g.v = g.nn * .15f; float t; V3 n; if (l > .3f && !rayW(g.p + g.nn * .03f, g.nn * -1.f, .03f + g.rad * 2.5f, t, n)) g.preso = 0; continue; } g.v.y -= 9.81f * dt; V3 q = g.p + g.v * dt, n; float wl2 = len(g.w); if (wl2 > .01f) g.r = ortho(axisAngle(g.w / wl2, wl2 * dt) * g.r);
        if (pushOut(q, g.rad, &n)) { float vn = dot(g.v, n); bool meat = g.mesh >= R_CHUNK0 && g.mesh <= R_BRAIN; if (meat && vn < -1.6f && n.y < .45f && g.rad < .030f && g.bleed > .25f && g.hits < 2 && g.mesh != R_TOOTH && g.mesh != R_BONEBIT && g.mesh != R_RIB && r.f() < .42f) { g.preso = r.f(1.5f, 14); g.desliza = r.f(.004f, .055f); g.nn = n; g.v = {}; g.w = {}; decal(q - n * g.rad, n, r.f(.08f, .20f), 4, r.u() % 8); if (std::fabs(n.y) < .3f && q.y > .5f) decal(q - n * g.rad - V3{0, .12f, 0}, n, r.f(.16f, .30f), 1, r.f(0, 50), 0, 0); playAt(S_SPLAT0, q, .4f, r.f(.9f, 1.2f)); g.hits++; g.p = q - n * g.rad * .45f; continue; } if (vn < -1.f) { if (g.hits < 4) { if (meat && g.bleed > 0) { V3 u = std::fabs(n.y) < .9f ? V3{0, 1, 0} : V3{0, 0, 1}; (void)u; decal(q - n * g.rad, n, r.f(.05f, .16f) * std::max(.5f, g.sc), 0, r.u() % 8); if (r.f() < .4f) playAt(S_SPLAT0, q, std::min(.75f, .10f + .11f * -vn) * std::min(1.2f, .5f + g.sc * .6f), r.f(.9f, 1.25f)); } else if (!meat) playAt(g.mesh == R_SHELL ? S_SHELLHIT : g.mesh == R_MACHETE ? S_SPLAT2 : S_ARMA, q, std::min(1.f, -vn * .22f) * (g.mesh == R_SHELL ? .55f : .8f), r.f(.92f, 1.08f)); } g.hits++; } float e = meat ? .14f : .38f; V3 t = g.v - n * vn; g.v = t * (meat ? .62f : .78f) - n * (vn * (vn < 0 ? e : 0)); g.w = g.w * .55f + cross(n, t) * (.35f / std::max(g.rad, .01f)); if (len(g.v) < .22f && n.y > .7f) { g.rest = true; if (g.mesh == R_SHELL) { V3 z = g.r.c[2]; z.y = 0; g.r = ortho(arc(g.r.c[2], norm(z)) * g.r); } else if (g.mesh == R_MACHETE || g.mesh == R_PISTOL) { V3 x{0, g.r.c[0].y > 0 ? 1.f : -1.f, 0}; g.r = ortho(arc(g.r.c[0], x) * g.r); } if (meat && g.sc > .7f && g.bleed > .5f) decal(q - n * g.rad, n, r.f(.07f, .15f), 2, r.f(0, 90), 6); } }
        g.p = q; if (g.bleed > 0 && len(g.v) > 1.5f && r.f() < dt * 44) drops.push_back({g.p, g.v * .5f, r.f(.0010f, .0038f), 3, r.f()});
    }
    std::erase_if(gibs, [](Gib& g) { return g.life < 0; });
    for (auto* L_ : {&ropes, &fios}) for (auto& o : *L_) for (int s = 0; s < ns; s++) { int n = o.p.size(); for (int i = 0; i < n; i++) { V3 v = (o.p[i] - o.pp[i]) * .994f; o.pp[i] = o.p[i]; o.p[i] += v + V3{0, -9.81f / 14400, 0}; } for (int it = 0; it < (o.mesh == R_GUT ? 7 : 4); it++) { if (o.own) o.p[0] = mulP(o.own->M[o.bone], o.rp); for (int i = 0; i + 1 < n; i++) { V3 d = o.p[i + 1] - o.p[i]; float l = len(d) + 1e-6f; V3 q = d * ((l - o.seg) / l * .5f); o.p[i] += q; o.p[i + 1] -= q; } for (int i = 0; i + 2 < n; i++) { V3 d = o.p[i + 2] - o.p[i]; float l = len(d) + 1e-6f; if (l < o.seg * o.dobra) { V3 q = d * ((l - o.seg * o.dobra) / l * .5f); o.p[i] += q; o.p[i + 2] -= q; } } } for (int i = 0; i < n; i++) { V3 nn; if (pushOut(o.p[i], o.mesh == R_GUT ? .016f : .005f, &nn)) o.pp[i] = mix(o.pp[i], o.p[i], .45f); } }
    for (auto& d : drops) { d.life -= dt; d.v.y -= 9.81f * dt; V3 st = d.v * dt; float sl = len(st); if (sl < 1e-6f) continue; V3 dir = st / sl; bool hit = false;
        for (int i : cell(d.p)) { const Box& b = L->boxes[i]; V3 q = d.p + st; if (q.x > b.a.x && q.x < b.b.x && q.y > b.a.y && q.y < b.b.y && q.z > b.a.z && q.z < b.b.z) { hit = true; break; } }
        if (hit) { float t; V3 n; if (rayW(d.p - dir * .06f, dir, sl + .2f, t, n) && r.f() < (decals.size() > 7000 ? .20f : .48f)) { V3 h = d.p + dir * (t - .06f); float s = d.s * r.f(6.f, 17.f) + .008f; bool sl = std::fabs(dot(dir, n)) < .6f; decal(h, n, std::min(s, .13f), 0, r.u() % 8 + (sl ? 0 : 0)); } d.life = -1; } d.p += st; }
    std::erase_if(drops, [](Drp& d) { return d.life < 0; });
    for (auto& p : parts) { p.life += dt; p.p += p.v * dt; if (p.type < 2) { p.v *= std::exp(-dt * 2.6f); p.v.y += dt * (p.type ? -.5f : .16f); } p.rot += p.vr * dt; } std::erase_if(parts, [](Prt& p) { return p.life > p.max; });
}

Input Game::autopilot(float dt) {
    static const V3 W[] = {{0, 0, 10}, {-5, 0, 4.3f}, {-14, 0, 4.2f}, {-15, 0, -3.5f}, {-4, 0, -2.5f}, {3, 0, -9}, {5.5f, 0, -7.8f}, {13, 0, -4}, {13.2f, 0, 3}, {10, 0, 6.2f}, {4, 0, 6.2f}, {2, 0, 11}}; Input in; V3 eye = pos + V3{0, eyeY, 0}; Body* t = nullptr; float bd = 14;
    for (Body* b : bodies) if (b->alive && !b->panic) { V3 c = b->p[1] - eye; float d = len(c); if (d < bd && !L->blocked(eye, c / d, d - .3f)) { bd = d; t = b; } }
    V3 alvo = W[way % 12]; { float bd2 = 1e9f; for (Body* b : bodies) if (b->alive && !b->panic && len(b->pos - pos) < bd2) { bd2 = len(b->pos - pos); if (!t && time - botT > 12) alvo = b->pos; } } if (t) botT = time; // sem ninguém à vista por muito tempo: vai atrás
    V3 g = alvo - pos; g.y = 0; if (len(g) < .8f) way++; if (!gline(pos, alvo) && findPath(pos, alvo, 0, botP) && !botP.empty()) { size_t k = 0; while (k + 1 < botP.size() && k < 8 && gline(pos, botP[k + 1])) k++; g = botP[k] - pos; g.y = 0; } V3 look = norm(g) + V3{0, -.12f, 0}; float sp = 4;
    if (t) { int m = (int)(t->seed * 7) % 4; V3 a = m == 0 ? t->p[J_HEAD] - V3{0, .10f, 0} : m == 1 ? t->p[J_CHEST] : m == 2 ? mix(t->p[J_HIPL], t->p[J_KNL], .5f) : mix(t->p[J_SHR], t->p[J_ELR], .3f); look = norm(a - eye); sp = 11; }
    float ty = std::atan2(-look.x, -look.z), tp = std::asin(clampf(look.y, -1, 1)), dy = std::remainder(ty - yaw, 2 * PI), dp = tp - pitch; in.mx = -dy * sat(sp * dt); in.my = -dp * sat(sp * dt); in.f = (!t || bd > 4.5f) && std::fabs(dy) < .8f && (t == nullptr || !t->type || bd > 6); in.b = t && bd < 1.7f;
    if (t && std::fabs(dy) < .045f && std::fabs(dp) < .05f && bd < 6.5f) { if (bd < 3.0f && shells == 2) in.fire2 = true; else in.fire1 = true; } if (!t && shells < 2) in.reload = true; if (!shells) in.reload = true; return in;
}
void Game::corte(const Body& b, int k, V4& p, V4& d) { auto& c = CUTS[b.cuts[k].id]; int bn = b.cuts[k].keep ? c.outer : c.inner; p = v4(mulP(b.M[bn], c.J), 0); d = v4(norm(mulD(b.M[bn], c.d)) * (b.cuts[k].keep ? -1.f : 1.f), 0); }
void Game::studioScene(int k) { // cenas fixas para capturas
    if (k == 50) { studio = 0; god = true; pos = {-10, 0, 5.2f}; yaw = 0; pitch = -.05f; torch = true; static const int Q[] = {R_HEART, R_LUNG, R_LIVER, R_KIDNEY, R_RIB, R_VERT, R_JAW, R_TOOTH, R_FINGER, R_EAR, R_FLAP, R_STRIP, R_BRAIN, R_CHUNK0, R_CHUNK1, R_SKULLBIT, R_EYE, R_GUT}; gpele = {.75f, .55f, .45f, 2}; // mostruário das peças
        for (int i = 0; i < 18; i++) { int m = Q[i]; gib({-10.55f + (i % 6) * .22f, 1.36f - (i / 6) * .20f, 4.05f}, {}, m, m == R_TOOTH || m == R_STRIP || m == R_EYE ? 3.f : m == R_FINGER || m == R_EAR ? 1.7f : 1.f); gibs.back().rest = true; gibs.back().r = rotY(.5f) * rotX(m == R_FLAP || m == R_SKULLBIT ? .9f : m == R_RIB ? 1.0f : .45f); } return; }
    if (k >= 60) { studio = 0; god = true; yaw = 0; pitch = -.05f; // 60: passarela; 61+: grupo com IA, jogador parado
        if (k == 60) { pos = {-10, 0, 7.5f}; for (int i = 0; i < 3; i++) { Body* b = spawn({-15.f + i * .3f, 0, 4.6f - i * 1.1f}, 1 + i, i == 1); b->march = true; b->marchD = 1; b->yaw = PI / 2; b->mot = false; } }
        else { pos = {0, 0, 10}; for (int i = 0; i < 8; i++) { Body* b = spawn(L->spawns[(k * 3 + i / 4) % L->spawns.size()] + V3{r.f(-.5f, .5f), 0, r.f(-.5f, .5f)}, i % NVAR, i % 4 == 2); b->squad = i / 4; b->rank = i % 4; } know = pos; } return; }
    if (k >= 40) { studioScene(k - 30); static const float E[3][3] = {{1, 0, 0}, {.1f, 1, 0}, {0, .3f, .6f}}; for (int i = 0; i < 3; i++) std::copy(E[(i + k / 2) % 3], E[(i + k / 2) % 3] + 3, bodies[i]->fx); return; } // expressões
    if (k >= 20) { studio = 0; god = true; pos = {-10, 0, 5.2f}; yaw = 0; pitch = -.05f; Body* b = spawn({-10, 0, 3.4f}, k - 20, 0); b->dummy = true; b->cool = 5; return; }
    if (k >= 10) { studio = 0; god = true; pos = {-10, 0, 5.2f}; yaw = 0; pitch = -.05f; for (int i = 0; i < 3; i++) { Body* b = spawn({-11.2f + i * 1.2f, 0, 3.4f}, (k - 10) * 3 + i, 0); b->dummy = true; b->weapon = false; b->cool = 5; } return; }
    studio = 0; god = true; pos = {-10.2f, 0, 5.6f + .0f}; yaw = 0; pitch = -.10f; torch = true; for (int i = 0; i < 3; i++) { Body* b = spawn({-11.3f + i * 1.15f, 0, 3.55f - (i == 1 ? .15f : 0)}, (i + k) % 2, i == 2); b->dummy = true; b->cool = 5; }
}

// ---------------------------------------------------------------- montagem da cena
void Game::fill(Scene& s, float dt) {
    for (int m = 0; m < R_N; m++) { s.inst[m].clear(); s.view[m].clear(); } s.chars.clear(); s.drops.clear(); s.parts.clear(); s.hud.clear(); s.lights.clear();
    if (!camInit) { camY = yaw; camP = pitch; camInit = true; } M3 C = camRot(); V3 eye = camEye(C); M3 A = rotY(yaw) * rotX(pitch); // C = câmera no peito, A = mira
    float ty = std::atan2(C.c[2].x, C.c[2].z); if (dt > 0 && hasV) camRate += (clampf(std::remainder(ty - prevTY, 2 * PI) / dt, -7, 7) - camRate) * .6f; prevTY = ty;
    s.cam = C; s.eye = eye; s.time = time; s.dt = dt; s.fx = {dmg, flash, 1.36f, dead ? 1.f : sat((40 - hp) / 40)}; s.fx2 = {0, lens, lensSeed, camRate}; s.fov = 1.38f;
    int ly = 0; for (size_t i = 0; i < L->lights.size(); i++) { auto& l = L->lights[i]; float fl = 1; if (i == 3 || i == 6) { float n = vnoise({time * (i == 3 ? 9.f : 5.f), (float)i, 0}); fl = n < .30f ? .12f : n < .36f ? .6f : 1; } GLight g; g.posR = v4(l.pos, l.range); g.dirC = v4(l.dir, l.outer); g.colI = v4(l.color * fl, l.inner); g.sh = {(float)ly++, .13f, .12f, l.range + 1}; g.vp = persp(2.52f, .12f, l.range + 1) * viewOf(M3{{{1, 0, 0}, {0, 0, -1}, {0, 1, 0}}}, l.pos); s.lights.push_back(g); }
    { V3 lp = eye + A * V3{-.16f, .10f, -.05f}; M4 vp = persp(1.75f, .08f, 24) * viewOf(A, lp); if (torch) { GLight g; g.posR = v4(lp, 22); g.dirC = v4(norm(-A.c[2] - A.c[1] * .02f), std::cos(.50f)); g.colI = {20, 20.2f, 19.4f, std::cos(.10f)}; g.vp = vp; g.sh = {(float)ly, .018f, .08f, 24}; s.lights.push_back(g); } if (flash > .02f) { GLight g; g.posR = v4(eye + A * V3{.1f, -.06f, -.4f}, 16); g.dirC = v4(-A.c[2], std::cos(.86f)); float k = flash * flash; g.colI = {95 * k, 52 * k, 20 * k, std::cos(.35f)}; g.vp = vp; g.sh = {(float)ly, .03f, .08f, 24}; s.lights.push_back(g); } }
    for (Body* b : bodies) {
        CharInst c{}; for (int i = 0; i < B_N; i++) { c.b[i] = b->M[i]; c.pb[i] = b->PM[i]; } int nw = b->wounds.size(); for (int i = 0; i < nw; i++) c.w[i] = b->wounds[i];
        int nc = 0; for (auto& k : b->cuts) { auto& d = CUTS[k.id]; c.cj[nc] = v4(d.J, d.off); c.cd[nc++] = v4(norm(d.d), d.side + (k.keep ? 10 : 0)); } c.info = {(float)nw, (float)nc, (float)b->variant, (float)(b->variant % 2)}; c.misc = {b->seed, b->drip, b->soak, (float)b->ref}; c.pants = b->pants; c.shirt = b->shirt; c.skin = b->skin; for (int k = 0; k < 2; k++) { c.hnd[k] = {b->hnd[k][0], b->hnd[k][1], b->hnd[k][2], b->hnd[k][3]}; c.ph[k] = {b->ph[k][0], b->ph[k][1], b->ph[k][2], b->ph[k][3]}; }
        { // expressão: raiva ao atacar, dor ao ser atingido, rosto solto ao morrer
            // Q = boca/esforço. Abre rápido, fecha devagar; varia com ruído, nunca em senoide
            float A, Q, B, k = 7; b->hurtT = std::max(0.f, b->hurtT - dt); float nz = vnoise({time * 1.1f, b->seed, 5});
            if (b->alive) { float near_ = sat(1.4f - len(b->pos - pos) * .08f), tb = std::fmod(time * .9f + b->seed * 3.7f, 3.4f + std::fmod(b->seed, 1.7f)); A = b->dummy ? .12f : b->panic ? .15f : .45f + .42f * near_ + .35f * (b->attack > 0) + .15f * (nz - .5f);
                Q = b->fatal > 0 ? .50f + .20f * nz : b->stun > 0 || b->hurtT > 0 ? .62f : b->panic ? .42f + .22f * nz : b->hp < 60 ? .16f + .18f * nz : b->attack > 0 && b->type == 0 ? .40f : b->dummy ? 0 : near_ * (.07f + .17f * nz); B = tb < .13f ? 1 : 0; if (B) k = 40; if (b->stun > 0) A *= .4f; }
            else if (b->dying > 0) { A = 0; Q = .34f + .34f * vnoise({time * 1.3f, b->seed, 0}); B = b->dying < 2 ? .5f : .18f; k = 4; }
            else { bool tw = b->twitch > 0; A = 0; Q = tw ? .26f + .22f * vnoise({time * 5, b->seed, 2}) : .08f + .15f * std::fmod(b->seed * .37f, 1.f); B = tw ? .25f : std::fmod(b->seed * .73f, 1.f) < .35f ? .95f : .42f + .30f * std::fmod(b->seed * .19f, 1.f); k = tw ? 9 : 3; }
            b->mouthS += (b->mouth - b->mouthS) * (1 - std::exp(-dt * (b->mouth > b->mouthS ? 20.f : 9.f)));
            if (b->fx[0] >= 0) A = b->fx[0], Q = b->fx[1], B = b->fx[2], k = 99; else if (b->mouthS > .04f) Q = std::max(Q * .6f, .10f + .76f * std::pow(b->mouthS, .8f));
            float kq = b->fx[0] >= 0 ? 99.f : Q > b->exP ? std::max(k, 16.f) : std::min(k, 8.f), t = 1 - std::exp(-dt * k); b->exA += (std::min(A, 1.f) - b->exA) * t; b->exP += (sat(Q) - b->exP) * (1 - std::exp(-dt * kq)); b->exB += (sat(B) - b->exB) * (1 - std::exp(-dt * std::max(k, b->alive ? 28.f : 0.f))); c.pants.w = b->exA; c.shirt.w = b->exP; c.skin.w = b->exB;
        } s.chars.push_back(c);
        if (b->alive && b->weapon) { M3 rl; V3 at = REST[J_WRR] + V3{-.085f, -.050f, .002f}; if (b->type) { V3 z = norm(V3{-.16f, -.058f, .01f}), y{0, 0, 1}; y = norm(y - z * dot(y, z)); rl = {{cross(y, z), y, z}}; at = at - y * .0f; } M4 lm = handM(*b, 1) * xform(rl, at); Inst I; I.m = b->M[B_FAR] * lm; I.pm = b->PM[B_FAR] * lm; I.par = {b->seed, b->type ? 0 : .35f, 0, 1}; s.inst[b->type ? R_PISTOL : R_MACHETE].push_back(I); }
    }
    for (auto& g : gibs) { Inst I; I.m = xform(g.r, g.p, {g.sc, g.sc, g.sc}); I.pm = g.has ? g.pm : I.m; bool meat = g.mesh >= R_CHUNK0 && g.mesh <= R_BRAIN; I.par = {g.seed, g.mesh > R_GUT && g.mesh < R_BRAIN ? .12f : meat ? .30f : g.mesh == R_SHELL ? 0 : .38f, 0, 1}; if (meat) I.tint = g.tint; s.inst[g.mesh].push_back(I); }
    for (auto* L_ : {&ropes, &fios}) for (auto& o : *L_) { int n = o.p.size(); std::vector<M4> nw; for (int i = 0; i + 1 < n; i++) { V3 d = o.p[i + 1] - o.p[i]; float l = len(d); Inst I; I.m = xform(basisY(d / std::max(l, 1e-4f)), (o.p[i] + o.p[i + 1]) * .5f, {1, std::clamp(l / (o.mesh == R_GUT ? .046f : .021f), .55f, 1.5f), 1}); I.pm = (int)o.pm.size() > i ? o.pm[i] : I.m; I.par = {std::fmod(std::fabs(o.rp.x) * 97, 3.f) + i * o.seg, 0, (float)o.mat, 1}; I.tint = {1, 1, 1, 3}; nw.push_back(I.m); s.inst[o.mesh].push_back(I); } o.pm = nw; }
    for (auto& d : drops) s.drops.push_back({v4(d.p, d.s), v4(d.v, d.seed)}); for (auto& p : parts) { float u = p.life / p.max; float a = p.type < 2 ? p.c.w * std::min(1.f, u * 12) * (1 - u) * (1 - u) : 1; float k = p.type >= 2 ? 1 - u : 1; s.parts.push_back({v4(p.p, p.type < 2 ? mixf(p.s, p.gs, std::sqrt(u)) : p.s), {p.c.x * k, p.c.y * k, p.c.z * k, a}, {(float)p.type, p.rot, p.seed, p.life}}); }
    s.decals = decals;
    if (!dead) drawGun(s);
}
