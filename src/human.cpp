// Humano procedural em camadas: anatomia, cabelo, roupa e equipamento são campos separados.
#include "falha.h"
#include "sdf.h"
#include <SDL3/SDL_filesystem.h>
#include <mutex>
#include <string>
const V3 REST[J_N] = {
    {0, .98f, 0}, {0, 1.22f, 0}, {0, 1.50f, -.01f}, {0, 1.80f, .01f},
    {.19f, 1.43f, -.01f}, {-.19f, 1.43f, -.01f}, {.4625f, 1.331f, -.01f}, {-.4625f, 1.331f, -.01f}, {.707f, 1.242f, 0}, {-.707f, 1.242f, 0},
    {.095f, .92f, 0}, {-.095f, .92f, 0}, {.10f, .49f, .01f}, {-.10f, .49f, .01f}, {.105f, .085f, -.02f}, {-.105f, .085f, -.02f},
    {.115f, .03f, .15f}, {-.115f, .03f, .15f}};
const BoneDef BONES[B_N] = {
    {J_PELVIS, J_CHEST, B_TORSO, .13f}, {J_CHEST, J_NECK, B_TORSO, .15f}, {J_NECK, J_HEAD, B_TORSO, .095f},
    {J_SHL, J_ELL, B_TORSO, .06f}, {J_SHR, J_ELR, B_TORSO, .06f}, {J_ELL, J_WRL, B_UAL, .05f}, {J_ELR, J_WRR, B_UAR, .05f},
    {J_HIPL, J_KNL, B_PELVIS, .085f}, {J_HIPR, J_KNR, B_PELVIS, .085f}, {J_KNL, J_ANL, B_THL, .065f}, {J_KNR, J_ANR, B_THR, .065f},
    {J_ANL, J_TOL, B_SHL, .05f}, {J_ANR, J_TOR, B_SHR, .05f}};


struct Person { int outfit; bool mask; float faceW, jaw, chin, noseL, noseW, brow, cheek, lip, fat, build, hair, recede, beard; int estilo; float cw; };
// outfit: 0 tático, 1 civil | hair: espessura (0 = raspado)
// estilo da barba: 0 cheia, 1 so bigode, 2 cavanhaque | cw = largura do bico de viuva
static const Person PEOPLE[NVAR] = {
    {0, true, 0, 0, 0, 0, 0, .6f, 0, 0, -.1f, .6f, .001f, 0, .4f, 0, 0},
    {1, false, 0, 0, 0, 0, 0, .0f, 0, 0, .1f, 0, .0045f, -.1f, .16f, 0, 0},
    {0, false, 0, 0, 0, 0, 0, 1.2f, 0, 0, 1.1f, 1.f, .0065f, .78f, 1.f, 1, .4f},
    {1, false, 0, 0, 0, 0, 0, .9f, 0, 0, .5f, .9f, .0f, 1.f, .85f, 2, 0},
    {0, false, 0, 0, 0, 0, 0, .5f, 0, 0, -.5f, .4f, .0095f, .35f, 1.f, 0, 1.f},
    {1, false, 0, 0, 0, 0, 0, -.7f, 0, 0, -.6f, -.6f, .0190f, -.35f, .0f, 0, 0}};

static float ridge(float n) { return std::fabs(n * 2 - 1); }
static float gau(float x, float s) { x /= s; return std::exp(-x * x); }

// contorno do couro cabeludo: > 0 dentro da região com cabelo
static float hairline(V3 p, const Person& P) {
    float ax = std::fabs(p.x), rec = std::max(0.f, P.recede), front = 1.7610f + .011f * P.recede + (.0065f + .013f * rec) * gau(ax - .043f, .014f) - (.0025f + .006f * P.cw) * gau(ax, .012f) - .30f * std::max(0.f, ax - .053f) + (vnoise(p * 46) - .5f) * .008f;
    float z = p.z, h;
    if (z > .046f) h = front;
    else if (z > .026f) h = mixf(1.716f, std::max(front, 1.732f), sstep(.026f, .046f, z));
    else if (z > .014f) h = mixf(1.676f, 1.716f, sstep(.014f, .026f, z));  // costeleta
    else if (z > -.034f) h = mixf(1.7070f, 1.676f, sstep(.001f, .008f, z)) - .004f * gau(z + .018f, .014f); // contorna a orelha
    else h = mixf(1.632f, 1.7070f, sstep(-.062f, -.034f, z));
    return p.y - h + (vnoise(p * 220) - .5f) * .010f;
}
static float beardMask(V3 p, const Person& P) {
    float ax = std::fabs(p.x); if (p.z < -.012f) return 0; float wob = (vnoise(p * 180) - .5f) * .010f;
    float cheek = 1.636f + .044f * sstep(.034f, .066f, ax) * sstep(.050f, .012f, p.z), m = sstep(.009f, -.007f, p.y - cheek + wob) * sstep(1.560f, 1.588f, p.y + wob);
    m *= sstep(-.006f, .006f, p.z - .45f * std::max(0.f, 1.655f - p.y) + wob);
    float mou = sstep(.0085f, .0045f, std::fabs(p.y - 1.6385f + .10f * ax)) * sstep(.036f, .026f, ax) * sstep(.05f, .06f, p.z); // bigode
    float lx = ax / .0295f, ly = (p.y - 1.6232f + .06f * ax) / .0108f, lips = sstep(1.18f, .80f, std::sqrt(lx * lx + ly * ly) + wob * 14);
    float soul = 1 - .6f * sstep(.0f, 1.f, 1 - std::fabs(p.y - 1.6090f) / .0055f) * sstep(.022f, .008f, ax);
    if (P.estilo == 1) { m = 0; mou = sstep(.0105f, .0060f, std::fabs(p.y - 1.6375f + .22f * ax + wob * .3f)) * sstep(.040f, .032f, ax) * sstep(.05f, .06f, p.z); }
    if (P.estilo == 2) { m *= sstep(.037f, .028f, ax + wob) * sstep(.045f, .058f, p.z); mou *= .9f; }
    return sat(std::max(m * soul, mou) * (1 - lips));
}

// rostos: esculturas CC0 do pacote "Human Base Meshes" do Blender, misturadas e deformadas em seis pessoas por rostos/pessoas.py
struct FaceGrid { int x = 0, y = 0, z = 0; float o[3], h, rng; std::vector<int16_t> d; };
static const FaceGrid& faceGrid(int v) {
    static FaceGrid g[NVAR]; static std::once_flag f; std::call_once(f, [] {
        const char* b = SDL_GetBasePath(); std::string dir = std::string(b ? b : "") + "rostos/";
        for (int k = 0; k < NVAR; k++) { FILE* f = fopen((dir + std::to_string(k) + ".sdf").c_str(), "rb"); int hd[4]; float fo[5]; auto& q = g[k];
            if (!f || fread(hd, 4, 4, f) != 4 || hd[0] != 0x31444643 || fread(fo, 4, 5, f) != 5 || hd[1] < 4 || hd[2] < 4 || hd[3] < 4 || hd[1] > 1024 || hd[2] > 1024 || hd[3] > 1024) { falha("falta rostos/%d.sdf ao lado do jogo\n", k); exit(1); }
            q.x = hd[1]; q.y = hd[2]; q.z = hd[3]; std::copy(fo, fo + 3, q.o); q.h = fo[3]; q.rng = fo[4]; q.d.resize((size_t)q.x * q.y * q.z); if (fread(q.d.data(), 2, q.d.size(), f) != q.d.size()) { falha("rostos/%d.sdf incompleto\n", k); exit(1); } fclose(f); }
    }); return g[v];
}
constexpr V3 EYE{.0329f, 1.6935f, .0668f};
static float lidK(float ax, float& c) { float u = (ax - .0334f) / .0118f; c = 1.6915f + .0006f * u; return std::max(0.f, 1 - u * u); }
static float lidUp(float ax) { float c, k = lidK(ax, c); return c + .0057f * std::pow(k, .9f); }
static float lidLo(float ax) { float c, k = lidK(ax, c); return c - .0040f * std::pow(k, .6f); }
static float sdFace(V3 p, const Person& P) {
    const FaceGrid& g = faceGrid(int(&P - PEOPLE)); float q[3] = {(std::fabs(p.x) - g.o[0]) / g.h, (p.y - EYE.y - g.o[1]) / g.h, (p.z - EYE.z - g.o[2]) / g.h}, ex = 0; const int n[3] = {g.x, g.y, g.z}; int c[3]; float t[3];
    for (int a = 0; a < 3; a++) { float k = clampf(q[a], 1.f, n[a] - 2.001f); ex += (q[a] - k) * (q[a] - k); c[a] = (int)k; t[a] = k - c[a]; }
    const int16_t* b = &g.d[((size_t)c[2] * g.y + c[1]) * g.x + c[0]]; const ptrdiff_t sy = g.x, sz = (ptrdiff_t)g.x * g.y; const float k = g.rng / 32767;
    auto L = [&](const int16_t* e) { return mixf(mixf(e[0], e[1], t[0]), mixf(e[sy], e[sy + 1], t[0]), t[1]); }; float h = mixf(L(b), L(b + sz), t[2]) * k;
    if (std::fabs(h) < .004f && ex == 0) { // perto da pele: B-spline cubica, sem facetas
        float w[3][4]; for (int a = 0; a < 3; a++) { float u = t[a], u2 = u * u, u3 = u2 * u; w[a][0] = (1 - 3 * u + 3 * u2 - u3) / 6; w[a][1] = (4 - 6 * u2 + 3 * u3) / 6; w[a][2] = (1 + 3 * u + 3 * u2 - 3 * u3) / 6; w[a][3] = u3 / 6; }
        float s = 0; for (int z = 0; z < 4; z++) for (int y = 0; y < 4; y++) { const int16_t* e = b + (z - 1) * sz + (y - 1) * sy - 1; s += w[2][z] * w[1][y] * (w[0][0] * e[0] + w[0][1] * e[1] + w[0][2] * e[2] + w[0][3] * e[3]); } h = s * k;
    }
    h += std::sqrt(ex) * g.h; V3 e{std::fabs(p.x), p.y, p.z};
    if (P.mask) h = smin(h, sdEll(e, {.066f, 1.675f, -.018f}, {.0115f, .036f, .026f}), .022f); // orelha achatada sob a malha
    h = std::min(h, sdSphere(e, EYE, .0120f)); h = smax(h, sdCap(p, {0, 1.45f, -.028f}, {0, 1.62f, -.026f}, .0520f) - .8f * std::max(0.f, p.y - 1.552f) - 2.5f * std::max(0.f, p.z + .004f), .030f); return smax(h, 1.540f - p.y, .012f);
}
static float sdNeck(V3 p, const Person& P) {
    V3 q{std::fabs(p.x), p.y, p.z}; float b = .0035f * (P.build + P.fat);
    float d = sdCap(p, {0, 1.455f, -.020f}, {0, 1.63f, -.010f}, .0565f + b, .0495f + b);
    d = smin(d, sdCap(q, {.056f, 1.648f, -.016f}, {.012f, 1.470f, .038f}, .0105f, .0085f), .016f);
    d = smin(d, sdCap(q, {.020f, 1.645f, -.056f}, {.074f, 1.478f, -.036f}, .018f, .021f), .034f);
    d = smin(d, sdEll(p, {0, 1.543f, .0345f}, {.0075f, .0120f, .0090f}), .014f);
    d = smin(d, sdCap(p, {0, 1.48f, -.036f}, {0, 1.60f, -.040f}, .046f, .040f), .03f); d = smax(d, -sdEll(p, {0, 1.468f, .058f}, {.013f, .012f, .016f}), .014f); return smax(d, p.y - 1.572f, .02f);
}
static float sdHand(V3 q) {
    V3 h0 = REST[J_WRL], dr = norm(V3{.16f, -.058f, .01f}), up = norm(V3{.34f, .94f, 0}), sd = cross(dr, up);  // sd = +z (polegar)
    if (sd.z < 0) sd = -sd;
    V3 l = q - h0; V3 e{dot(l, dr), dot(l, up), dot(l, sd)};                                                     // x comprimento, y dorso, z polegar
    float d = sdBox(e, {.050f, 0, .001f}, {.043f, .0125f, .0385f - .004f * sstep(.05f, .0f, e.x)}, .0118f);
    d = smin(d, sdCap(e, {-.02f, 0, 0}, {.02f, 0, 0}, .0245f, .022f), .02f);
    d = smin(d, sdEll(e, {.036f, -.008f, .026f}, {.030f, .013f, .015f}), .012f);                                 // tenar
    d = smin(d, sdEll(e, {.038f, -.008f, -.026f}, {.030f, .011f, .012f}), .012f);                                // hipotenar
    static const float L[4] = {.92f, 1.f, 1.05f, .97f}, W[4] = {.0082f, .0090f, .0094f, .0092f}, Z[4] = {-.0300f, -.0103f, .0098f, .0300f};
    for (int f = 0; f < 4; f++) {
        float s = L[f] * (f == 0 ? .84f : 1), w = W[f], bx = .091f + .004f * (f == 1 || f == 2) - .006f * (f == 0); V3 k{bx, .001f, Z[f]};
        auto dir = [](float a) { return V3{std::cos(a), -std::sin(a), 0}; };
        V3 a = k + dir(.30f) * (.043f * s), b = a + dir(.62f) * (.027f * s), c = b + dir(.85f) * (.020f * s); // relaxada; o jogo fecha os dedos (curl)
        float t = sdCap(e, k, a, w * 1.03f, w * .93f); t = smin(t, sdSphere(e, a, w * 1.05f), .004f); t = std::min(t, sdCap(e, a, b, w * .96f, w * .88f)); t = smin(t, sdSphere(e, b, w * .95f), .003f); t = std::min(t, sdCap(e, b, c, w * .88f, w * .76f));
        t = smin(t, sdSphere(e, k + V3{0, .0035f, 0}, w * 1.06f), .006f);
        d = smin(d, t, .0055f); d = smin(d, sdCap(e, {.022f, .0105f, Z[f] * .45f}, k + V3{-.006f, .0085f, 0}, .0028f, .0036f), .006f);  // tendões
    }
    V3 t0{.018f, -.006f, .032f}, t1{.050f, -.013f, .051f}, t2{.074f, -.025f, .046f}, t3{.090f, -.036f, .034f};
    float t = std::min({sdCap(e, t0, t1, .0135f, .0108f), sdCap(e, t1, t2, .0106f, .0100f), sdCap(e, t2, t3, .0100f, .0080f)}); t = smin(t, sdSphere(e, t2, .0106f), .003f);
    return smin(d, t, .010f);
}
static float sdTorso(V3 p, const Person& P) {
    V3 q{std::fabs(p.x), p.y, p.z}; float f = P.fat * .014f, b = P.build * .006f, bf = std::max(0.f, P.fat);
    float d = sdEll(p, {0, 1.315f, -.008f}, {.160f + b, .172f, .108f + b * .7f});
    d = smin(d, sdEll(p, {0, 1.11f, .002f + f * .6f}, {.143f + f, .19f, .102f + f * 1.2f}), .06f);
    if (bf > 0) d = smin(d, sdEll(p, {0, 1.075f, .040f}, {.125f, .115f, .065f + .030f * bf}), .05f);              // barriga
    d = smin(d, sdEll(p, {0, .955f, -.008f}, {.158f + f * .6f, .125f, .112f + f * .5f}), .05f);
    d = smin(d, sdEll(q, {.070f, 1.342f, .070f + b * .6f}, {.066f, .044f, .028f}), .035f);
    d = smin(d, sdEll(q, {.112f, 1.36f, -.060f}, {.055f, .085f, .034f}), .04f);                                    // escápula/dorsal
    d = smin(d, sdCap(q, {.02f, 1.50f, -.035f}, {.155f, 1.452f, -.020f}, .030f, .036f + b * .5f), .045f);
    d = smin(d, sdCap(q, {.018f, 1.452f, .046f}, {.155f, 1.462f, .006f}, .0085f), .018f);                          // clavícula
    d = smin(d, sdEll(q, {.064f, .93f, -.072f}, {.077f, .085f, .062f + f * .5f}), .03f);
    d = smin(d, sdSphere(q, REST[J_SHL] - V3{.012f, .008f, 0}, .049f + b), .05f);
    return d;
}
static float sdArm(V3 q, const Person& P) {
    float b = .004f * P.build + .003f * P.fat; float a = sdCap(q, REST[J_SHL], REST[J_ELL], .044f + b, .038f + b * .6f);
    a = smin(a, sdEll(q, {.31f, 1.392f, .014f}, {.095f, .033f + b, .034f + b}), .025f);
    a = smin(a, sdEll(q, {.232f, 1.412f, -.003f}, {.058f, .038f + b, .043f + b}), .03f);                            // deltoide
    a = smin(a, sdCap(q, REST[J_ELL], {.535f, 1.306f, .002f}, .0365f + b * .5f, .0405f + b * .7f), .02f);
    a = smin(a, sdCap(q, {.52f, 1.311f, 0}, {.690f, 1.248f, 0}, .0400f + b * .7f, .0250f), .02f);
    a = smin(a, sdSphere(q, {.462f, 1.325f, -.030f}, .014f), .02f);                                                 // olécrano
    V3 w = q - REST[J_WRL]; float hd = sdHand(q); (void)w; return smin(a, hd, .014f);
}
static float foldN(V3 p, V3 f, float sd) { V3 s{p.x * f.x, p.y * f.y, p.z * f.z}; return ridge(vnoise(s + V3{vnoise(p * 11 + V3{sd, 0, 0}) * 2.6f, vnoise(p * 9 + V3{0, sd, 0}) * 2.4f, sd * 7})); }
static float folds(V3 p, int kind, float sd) { // 0..1: vales estreitos, cristas arredondadas
    float a = kind == 0 ? foldN(p + V3{0, p.x * .45f, 0}, {13, 21, 11}, sd) : kind == 1 ? foldN(p, {30, 10, 10}, sd) : foldN(p + V3{0, p.z * .5f, 0}, {10, 24, 10}, sd);
    float b = kind == 1 ? foldN(p, {58, 22, 22}, sd + 3) : foldN(p, {30, 46, 26}, sd + 3); return a * .72f + b * .28f;
}

enum Layer { LY_SKIN, LY_HAIR, LY_SHIRT, LY_PANTS, LY_GEAR, LY_N };
static float layers(V3 p, int var, float* L) {
    const Person& P = PEOPLE[var]; V3 q{std::fabs(p.x), p.y, p.z}; float side = p.x < 0 ? 1.7f : 0.f, sv = var * 3.1f + side; for (int i = 0; i < LY_N; i++) L[i] = 1e3f;
    bool tac = P.outfit == 0; float torso = 1e3f, arm = 1e3f, neck = 1e3f, face = 1e3f;
    if (p.y > .70f && p.y < 1.60f && q.x < .34f) torso = sdTorso(p, P);
    if (q.x > .10f && p.y > 1.0f && p.y < 1.60f) arm = sdArm(q, P);
    if (p.y > 1.38f && q.x < .25f) neck = sdNeck(p, P);
    if (p.y > 1.50f && q.x < .2f) face = sdFace(p, P);
    float up = smin(torso, arm, .042f);
    L[LY_SKIN] = smin(smin(up, neck, .035f), face, .014f);
    // cabelo e barba com volume e mechas
    if (p.y > 1.54f && q.x < .16f && !P.mask) {
        float hl = hairline(p, P), m = sstep(-.004f, .006f, hl), th = P.hair * (.75f + .5f * sstep(1.74f, 1.80f, p.y)) * sstep(-.002f, .022f, hl);
        V3 c = p - V3{0, 1.80f, -.03f}; float an = std::atan2(c.x, c.z + .001f), rd = std::sqrt(c.x * c.x + c.z * c.z);
        float st = vnoise({an * 26 + vnoise(p * 45) * 2.5f, (p.y * 22 + rd * 18), 2.f + sv - side}) * .6f + vnoise({an * 62, p.y * 40 + rd * 30, 7}) * .4f;
        if (m > 0 && P.hair > .002f) L[LY_HAIR] = std::max(face - th * .16f * (.8f + .4f * st) - .0004f * sstep(0, .006f, hl), -(hl - .008f));
        float bm = beardMask(p, P); if (P.beard > .6f && bm > .05f) L[LY_HAIR] = std::min(L[LY_HAIR], face - bm * bm * (.0030f + .0075f * sstep(1.61f, 1.585f, p.y) * sstep(.02f, .06f, p.z)) * P.beard * .42f + (1 - bm) * .0035f);
    }
    // camisa
    if (p.y > .84f && p.y < 1.56f) {
        float sh;
        if (!tac) { // camisa solta, por fora da calça, manga dobrada
            float tube = sdEll(p, {0, 1.06f, .000f + .010f * std::max(0.f, P.fat)}, {.166f + P.fat * .016f, .36f, .122f + P.fat * .018f}); float loose = q.x < .36f ? smin(smin(torso, neck, .035f) - .010f, tube, .05f) : 1e3f; float amp = .008f + .010f * sstep(1.20f, .96f, p.y) + .006f * gau(q.x - .16f, .05f) * gau(p.y - 1.33f, .10f);
            float sl = q.x > .10f ? sdArm(q, P) - .012f - .006f * sstep(.25f, .45f, q.x) : 1e3f; sh = smin(loose, sl, .035f);
            sh -= (folds(p, q.x > .23f ? 1 : 0, sv) - .45f) * mixf(amp, .013f, sstep(.18f, .27f, q.x));
            if (q.x < .34f) sh = std::min(sh, torso - .0115f); sh = smax(sh, q.x - .500f, .004f); sh = std::min(sh, smax(arm - .0215f - .0015f * vnoise(p * 60), std::fabs(q.x - .487f) - .021f, .005f)); // dobra da manga
            sh = smax(sh, (.925f + .012f * std::sin(q.x * 14 + 1) - .02f * sstep(.0f, .1f, -p.z)) - p.y, .004f);
            float open = std::max({q.x - (.010f + .52f * std::max(0.f, p.y - 1.425f)), 1.425f - p.y, -p.z}); sh = smax(sh, -open + .0f, .004f); sh = smax(sh, p.y - (1.520f - .32f * std::max(0.f, p.z)), .004f);
            float ne = neck - .010f - .010f * sstep(1.47f, 1.51f, p.y); float col = std::max({std::fabs(ne) - .0034f, std::fabs(p.y - (1.511f - .30f * std::max(0.f, p.z))) - .024f, -(q.x - (.010f + .30f * std::max(0.f, p.y - 1.44f)) + (p.z < 0 ? 9.f : 0.f))}); sh = smin(sh, col, .004f); // colarinho
            if (p.z > .04f && q.x < .03f) sh = smin(sh, std::max(sh - .0022f, std::fabs(p.x) - .0165f), .001f); // carcela
        } else {
            float amp = .009f + .006f * gau(q.x - .15f, .05f); sh = up - .011f - .004f * sstep(.25f, .45f, q.x); sh -= (folds(p, q.x > .23f ? 1 : 0, sv) - .45f) * mixf(amp, .014f, sstep(.18f, .27f, q.x));
            sh = std::min(sh, up - .003f); sh = smax(sh, q.x - .688f, .004f); sh = std::min(sh, smax(arm - .010f, std::fabs(q.x - .682f) - .014f, .003f)); sh = std::min(sh, std::max(neck - .009f - .003f * vnoise({p.x * 20, p.y * 90, p.z * 20}), std::fabs(p.y - 1.49f) - .035f));
            sh = std::min(sh, smax(L[LY_SKIN] - .0055f, p.y - 1.497f, .004f)); // a gola nao deixa a pele do trapezio furar o pano
            sh = smax(sh, .985f - p.y, .004f);
        }
        L[LY_SHIRT] = sh;
    }
    if (P.mask && p.y > 1.50f && q.x < .2f) { // balaclava: abertura oval com borda costurada
        float w = q.x / .061f, ov = std::sqrt(w * w * w * w + (p.y - 1.6935f) * (p.y - 1.6935f) / (.0185f * .0185f)) - 1; float sm = sdEll(p, {0, 1.668f, .031f}, {.060f, .066f, .064f}); float base = smin(smin(face, sm, .020f), neck, .03f);
        float k = base - .0042f - .0030f * folds(p * 1.9f, 2, sv) * sstep(1.67f, 1.56f, p.y) - .0010f; float hole = p.z > .02f ? ov * .0185f : 1.f; k = smax(k, -hole, .003f); k = smin(k, std::max(base - .0068f, std::fabs(hole - .003f) - .0032f), .002f); k = std::max(k, 1.515f - p.y); L[LY_SHIRT] = std::min(L[LY_SHIRT], k);
    }
    // calça e botas
    if (p.y < 1.08f) {
        float f = P.fat * .006f + P.build * .004f; float leg = sdCap(q, REST[J_HIPL], REST[J_KNL], .086f + f, .058f + f * .5f); leg = smin(leg, sdEll(q, {.103f, .73f, .020f}, {.074f + f, .19f, .074f + f}), .03f);
        leg = smin(leg, sdCap(q, REST[J_KNL], {.105f, .16f, -.016f}, .055f, .040f), .03f); leg = smin(leg, sdEll(q, {.106f, .36f, -.032f}, {.050f + f * .5f, .12f, .050f + f * .5f}), .03f); leg = smin(leg, sdEll(q, {.100f, .490f, .050f}, {.030f, .036f, .022f}), .02f);
        float pn = smin(leg - .008f - .012f * sstep(.62f, .30f, p.y), p.y > .7f ? torso - .006f : 1e3f, .035f);
        float ampl = .008f + .012f * gau(p.y - .47f, .08f) + .012f * gau(p.y - (tac ? .31f : .14f), .06f) + .009f * gau(p.y - .86f, .06f) * gau(q.x - .06f, .08f); pn -= (folds(p, 2, sv + 2) - .45f) * ampl;
        if (p.y > .7f) pn = std::min(pn, torso - .003f); pn = smax(pn, p.y - 1.012f, .003f); pn = smax(pn, (tac ? .235f : .075f + .012f * std::sin(p.z * 30)) - p.y, .004f);
        if (tac) pn = smin(pn, sdBox(q, {.183f + f, .70f, .0f}, {.018f, .075f, .062f}, .012f) - .003f * folds(p, 0, sv), .008f); // bolso cargo
        L[LY_PANTS] = pn; if (!tac && p.y > .7f) L[LY_PANTS] = std::min(L[LY_PANTS], smax(torso - .002f, p.y - 1.008f, .003f));
        float top = tac ? .285f : .13f; float b = sdCap(q, {.105f, .27f, -.020f}, {.105f, .09f, -.022f}, .0575f, .0480f);
        b = smin(b, sdCap(q, {.105f, .066f, -.030f}, {.112f, .046f, .100f}, .0480f, .0400f), .05f); b = smin(b, sdEll(q, {.113f, .042f, .125f}, {.046f, .036f, .058f}), .025f);
        b = smax(b, p.y - top, .010f); if (tac) b = std::min(b, smax(sdCap(q, {.105f, .27f, -.020f}, {.105f, .20f, -.021f}, .0645f), std::fabs(p.y - .272f) - .012f, .008f));
        if (p.y > .05f && p.z > -.005f) b -= .0022f * sstep(.35f, .65f, std::fabs(std::fmod(p.y * 46 + p.z * 26, 1.f) - .5f) * 2) * gau(q.x - .108f, .020f);  // cadarço
        float sole = sdBox(q, {.110f, .015f, .040f}, {.050f - .010f * gau(p.z - .02f, .035f), .016f, .148f}, .014f); sole = smax(sole, std::sqrt((q.x - .110f) * (q.x - .110f) * 6.5f + (p.z - .040f) * (p.z - .040f)) - .150f, .02f); if (p.y < .012f) sole += .004f * (std::fmod(std::fabs(p.z) * 60, 1.f) < .3f);
        L[LY_GEAR] = std::min(smax(b, .012f - p.y, .003f), sole);
        if (tac) L[LY_GEAR] = std::min(L[LY_GEAR], smax(std::min(torso, pn) - .009f, std::fabs(p.y - 1.0f) - .021f, .006f));
        if (tac && p.y > .7f) { float hs = sdBox(p, {-.198f, .86f, .005f}, {.018f, .085f, .036f}, .012f); L[LY_GEAR] = std::min(L[LY_GEAR], hs); } // coldre
    }
    if (tac && p.y > 1.0f && p.y < 1.56f && q.x < .32f) { // colete com placas, tiras MOLLE e bolsos
        float g = P.fat * .010f + P.build * .005f; float v = sdEll(p, {0, 1.27f, -.002f}, {.180f + g, .27f, .136f + g}); v = smax(v, std::fabs(p.y - 1.250f) - .170f, .016f);
        v = smin(v, sdBox(p, {0, 1.285f, .102f + g}, {.122f, .128f, .026f}, .022f), .02f); v = smin(v, sdBox(p, {0, 1.29f, -.112f - g}, {.126f, .135f, .022f}, .020f), .02f);
        v = smax(v, -sdSphere(q, {.248f + g, 1.405f, 0}, .105f), .016f); v = smax(v, -sdSphere(p, {0, 1.505f, .13f}, .105f), .016f);
        float r = std::fmod(p.y * 40.f, 1.f); if (std::fabs(p.z) > .07f && p.y < 1.36f) v -= .0022f * sstep(.12f, .2f, r) * sstep(.62f, .54f, r);
        v = std::min(v, smax(up - .0215f, std::fabs(q.x - .112f) - .024f, .007f) + (p.y < 1.33f ? .05f : 0));
        for (int i = -1; i <= 1; i++) { float x = i * .077f; v = std::min(v, sdBox(p, {x, 1.150f, .148f + g}, {.0335f, .056f, .0185f}, .007f)); v = std::min(v, sdBox(p, {x, 1.196f, .153f + g}, {.035f, .018f, .0185f}, .006f)); }
        v = smin(v, sdBox(p, {-.088f, 1.335f, .136f + g}, {.024f, .046f, .020f}, .007f), .004f); v = std::min(v, sdCap(p, {-.100f, 1.375f, .137f + g}, {-.103f, 1.455f, .128f + g}, .0036f));
        v = std::min(v, sdBox(p, {.070f, 1.345f, .130f + g}, {.040f, .022f, .010f}, .004f)); L[LY_GEAR] = std::min(L[LY_GEAR], v);
    }
    if (tac && q.x > .66f) L[LY_GEAR] = std::min(L[LY_GEAR], smax(arm - .0022f, .672f - q.x, .003f)); // luvas
    return std::min({L[0], L[1], L[2], L[3], L[4]});
}
static float sdHuman(V3 p, int v) { float L[LY_N]; return layers(p, v, L); }

static float sdBones(V3 p) {
    V3 q{std::fabs(p.x), p.y, p.z};
    float d = 1e3f;
    auto lb = [&](V3 a, V3 b, float r) { // osso longo com epífises
        d = std::min(d, sdCap(q, a, b, r));
        d = smin(d, sdSphere(q, a, r * 1.75f), .012f);
        d = smin(d, sdSphere(q, b, r * 1.7f), .012f);
    };
    lb(REST[J_SHL], REST[J_ELL], .0125f);
    V3 oz{0, 0, .012f};
    lb(REST[J_ELL] + oz, REST[J_WRL] + oz, .0075f); lb(REST[J_ELL] - oz, REST[J_WRL] - oz, .0075f);
    lb(REST[J_HIPL], REST[J_KNL], .0155f);
    lb(REST[J_KNL] + V3{-.01f, -.03f, .01f}, REST[J_ANL], .013f); lb(REST[J_KNL] + V3{.024f, -.05f, -.01f}, REST[J_ANL] + V3{.022f, 0, 0}, .0065f);
    d = std::min(d, sdCap(q, REST[J_ANL] - V3{0, .03f, .02f}, REST[J_TOL], .014f, .010f));
    for (int f = 0; f < 4; f++) {
        V3 k = REST[J_WRL] + V3{.02f, -.006f, (f - 1.5f) * .016f};
        d = std::min(d, sdCap(q, k, k + V3{.105f, -.040f, (f - 1.5f) * .004f}, .0048f));
    }
    if (p.y > .82f && p.y < 1.62f) { // coluna com vértebras
        float sp = std::sqrt(p.x * p.x + (p.z + .055f + .02f * std::sin((p.y - 1.0f) * 9)) * (p.z + .055f + .02f * std::sin((p.y - 1.0f) * 9)));
        float v = std::fabs(std::fmod(p.y * 33.f, 1.f) - .5f) * 2;
        d = std::min(d, std::max(sp - (.0165f + .005f * sstep(.3f, .7f, v)), std::fabs(p.y - 1.22f) - .40f));
        // costelas: anéis elípticos inclinados
        if (p.y > 1.08f && p.y < 1.50f)
            for (int r = 0; r < 10; r++) {
                float y0 = 1.455f - r * .033f, t = r / 9.f;
                float rx = .062f + .085f * std::sqrt(std::sin(sat(t * .85f + .15f) * PI * .62f)), rz = rx * .64f;
                float yy = y0 - (p.z + .05f) * .32f;
                if (r > 6 && p.z > .045f - (r - 7) * .03f) continue;
                float e = std::sqrt(p.x * p.x / (rx * rx) + (p.z + .004f) * (p.z + .004f) / (rz * rz));
                float rd = (e - 1) * std::min(rx, rz) * 1.15f, dy = p.y - yy;
                d = std::min(d, std::sqrt(rd * rd * 1.6f + dy * dy * .55f) - .0062f);
            }
        d = std::min(d, sdBox(p, {0, 1.345f, .079f}, {.014f, .075f, .005f}, .004f));           // esterno
        d = std::min(d, sdCap(q, {.012f, 1.448f, .05f}, {.165f, 1.462f, .0f}, .0075f));         // clavícula
        d = std::min(d, sdBox(q, {.095f, 1.37f, -.083f}, {.042f, .06f, .004f}, .003f));         // escápula
        float pv = std::max(std::fabs(sdEll(q, {.06f, .965f, -.012f}, {.085f, .078f, .078f})) - .006f, -(p.z + .0f) * .4f + (p.y - 1.02f) * .9f);
        d = std::min(d, std::max(pv, p.y - 1.04f));
    }
    if (p.y > 1.55f && q.x < .15f) { // crânio oco
        float s = sdEll(p, {0, 1.725f, -.014f}, {.070f, .079f, .090f});
        s = smin(s, sdEll(p, {0, 1.662f, .030f}, {.046f, .046f, .046f}), .03f);
        s = smax(s, -sdSphere(q, {.0329f, 1.6935f, .072f}, .0175f), .006f);
        float in = sdEll(p, {0, 1.729f, -.015f}, {.0625f, .069f, .081f});
        s = smax(s, -in, .003f);
        s = smax(s, -(p.y - 1.628f), .006f);
        float jaw = sdCap(q, {.052f, 1.655f, .000f}, {.047f, 1.613f, .010f}, .007f);
        jaw = std::min(jaw, sdCap(q, {.047f, 1.613f, .010f}, {.0f, 1.593f, .070f}, .0085f));
        d = std::min({d, s, jaw});
        if (q.x < .03f && p.z > .05f) { // dentes
            float a = std::sqrt(p.x * p.x + (p.z - .049f) * (p.z - .049f)) - .034f;
            float tt = std::max(std::fabs(a) - .0035f, std::fabs(p.y - 1.6238f) - .009f);
            float ang = std::atan2(p.x, p.z - .049f) * 5.2f;
            tt = std::max(tt, .0013f - std::fabs(ang - std::round(ang)) * .0065f);
            tt = std::max(tt, .0008f - std::fabs(p.y - 1.6238f));
            d = std::min(d, tt);
        }
    }
    return d;
}

static float segDist(V3 p, V3 a, V3 b) { return sdCap(p, a, b, 0.f); }
static void skin(Mesh& m) {
    parallelFor((int)m.v.size() / 1024 + 1, [&](int blk) {
        for (size_t vi = blk * 1024; vi < std::min(m.v.size(), size_t(blk + 1) * 1024); vi++) {
            Vtx& v = m.v[vi];
            v.mat = M_BODY;
            static const float rad[B_N] = {.10f, .13f, .07f, .045f, .045f, .04f, .04f, .07f, .07f, .05f, .05f, .04f, .04f};
            std::pair<float, int> w[B_N];
            for (int b = 0; b < B_N; b++) {
                V3 A = REST[BONES[b].a], B = REST[BONES[b].b];
                if (b == B_PELVIS) { A.y = .90f; B.y = 1.08f; }
                if (b == B_TORSO) A.y = 1.20f;
                if (b == B_HEAD) A.y = 1.57f;
                if (b == B_FAL || b == B_FAR) B = B + (B - A) * .7f;
                float d = std::max(segDist(v.p, A, B) - rad[b], 0.f) + .012f;
                bool limb = b >= B_UAL;
                if (limb && v.p.x * (b % 2 ? 1.f : -1.f) < -.0f) d = 9; // lado oposto
                w[b] = {1 / (d * d * d), b};
            }
            if (v.p.y > 1.455f && std::fabs(v.p.x) < .13f) { // a mandíbula é osso da cabeça: a dobra fica toda no pescoço, abaixo do queixo
                float topo = 1.598f - .045f * sstep(-.035f, .045f, v.p.z), h = sstep(1.462f, topo, v.p.y), out = sstep(.085f, .13f, std::fabs(v.p.x)) * sstep(1.56f, 1.50f, v.p.y); h *= 1 - out; float t = 0; for (int b = 0; b < B_N; b++) if (b != B_HEAD) t += w[b].first;
                float lim = v.p.y > 1.50f ? 1 : sstep(1.455f, 1.50f, v.p.y), ant = w[B_HEAD].first / (t + w[B_HEAD].first); h = ant + (h - ant) * lim; for (int b = 0; b < B_N; b++) w[b].first = b == B_HEAD ? h : w[b].first / t * (1 - h);
            }
            std::sort(w, w + B_N, [](auto a, auto b) { return a.first > b.first; });
            float s = 0; for (int k = 0; k < 4; k++) s += w[k].first;
            int rem = 255;
            for (int k = 3; k >= 0; k--) {
                int q = k ? (int)std::lround(w[k].first / s * 255) : rem;
                v.bone[k] = w[k].second; v.w[k] = q; rem -= q;
            }
        }
    });
}


// ------------------------------------------------------------------ fios: cabelo, barba, sobrancelhas e cílios
// cada fio é uma fita estreita; n guarda a tangente e mat = 40 + 4*tipo + sorteio + posição no fio (0..1) em mask[0]
enum { ST_HAIR, ST_BEARD, ST_BROW, ST_LASH };
static void strand(Mesh& m, Rng& r, const V3* p, int n, V3 nrm, float w0, float w1, int kind) {
    uint32_t s = m.v.size(); float tw = r.f(-.9f, .9f), rnd = r.f(.01f, .98f);
    for (int k = 0; k < n; k++) {
        V3 t = norm(p[std::min(k + 1, n - 1)] - p[std::max(k - 1, 0)]), a = cross(t, nrm); a = len(a) < 1e-3f ? anyPerp(t) : norm(a); V3 b = cross(a, t); a = a * std::cos(tw) + b * std::sin(tw);
        float u = k / (n - 1.f), w = mixf(w0, w1, u * u) * .5f;
        for (int e = -1; e <= 1; e += 2) { Vtx v{}; v.p = p[k] + a * (w * e); v.n = t; v.mat = 40 + kind * 4 + rnd; v.mask[0] = (uint8_t)(u * 255); m.v.push_back(v); }
    }
    bool fl = dot(cross(m.v[s + 1].p - m.v[s].p, m.v[s + 2].p - m.v[s].p), nrm) < 0;
    for (int k = 0; k + 1 < n; k++) { uint32_t q = s + k * 2; for (int c : {0, 1, 2, 2, 1, 3}) m.i.push_back(q + (fl ? (c == 1 ? 2 : c == 2 ? 1 : c) : c)); }
}
static Mesh growHair(const Mesh& body, int var, float dens, float wk) {
    const Person& P = PEOPLE[var]; Mesh out; Rng r; r.s = 9001 + var * 77; auto grad = [&](V3 p) { float e = .002f; return norm({sdFace(p + V3{e, 0, 0}, P) - sdFace(p - V3{e, 0, 0}, P), sdFace(p + V3{0, e, 0}, P) - sdFace(p - V3{0, e, 0}, P), sdFace(p + V3{0, 0, e}, P) - sdFace(p - V3{0, 0, e}, P)}); };
    float part = var == 5 ? 1.2f : var == 4 ? -.5f : .15f; V3 whorl{.012f, 1.806f, -.052f};
    struct Root { V3 p, n; int kind; float k; }; std::vector<Root> roots;
    if (!P.mask) for (size_t i = 0; i + 2 < body.i.size(); i += 3) {
        const Vtx &a = body.v[body.i[i]], &b = body.v[body.i[i + 1]], &c = body.v[body.i[i + 2]]; if (a.p.y < 1.55f || std::fabs(a.p.x) > .10f) continue;
        float ar = len(cross(b.p - a.p, c.p - a.p)) * .5f; V3 ce = (a.p + b.p + c.p) / 3.f; float hl = P.hair > .002f ? hairline(ce, P) : -1, bm = P.beard > .05f ? beardMask(ce, P) : 0;
        float dn = 0; int kind = ST_HAIR; if (hl > -.008f) dn = 3.4e5f * (.10f + .90f * sstep(-.007f, .009f, hl)); else if (bm > .06f) { kind = ST_BEARD; dn = (P.beard > .6f ? 3.4e5f : 2.2e5f) * bm; }
        if (dn <= 0) continue; float ex = ar * dn * dens; int n = (int)ex + (r.f() < ex - (int)ex);
        for (int k = 0; k < n; k++) { float u = r.f(), v = r.f(); if (u + v > 1) u = 1 - u, v = 1 - v; V3 q = a.p + (b.p - a.p) * u + (c.p - a.p) * v; if (std::fabs(q.x) > .0715f && q.z < .006f && q.z > -.046f && q.y < 1.708f) continue; roots.push_back({q, norm(a.n + b.n + c.n), kind, kind == ST_HAIR ? sat(hl / .045f) : bm}); }
    }
    std::vector<Mesh> parts(16); parallelFor(16, [&](int blk) {
        Rng r; r.s = 555 + blk * 7717 + var * 31;
        for (size_t i = blk; i < roots.size(); i += 16) {
            auto& R = roots[i]; V3 p[6]; V3 cl{vnoise(R.p * 105) - .5f, vnoise(R.p * 105 + V3{31, 0, 0}) - .5f, vnoise(R.p * 105 + V3{0, 57, 0}) - .5f}, jt = r.ball(); p[0] = R.p - R.n * .0006f;
            if (R.kind == ST_HAIR) {
                V3 d = R.p - whorl; float top = sstep(1.755f, 1.795f, R.p.y), fr = sstep(.030f, .062f, R.p.z); d = d + V3{part * (.05f * top + .09f * fr), -.02f * (1 - top) + .05f * fr, .015f * top - .055f * fr}; d = norm(d - R.n * dot(d, R.n));
                float side = sstep(.045f, .068f, std::fabs(R.p.x)) * (1 - top); float L = P.hair * 2.0f * mixf(.16f, 1.f, sat(top * .85f + R.k * .25f) * (1 - .6f * side)) * r.f(.62f, 1.15f) * (1 - .35f * fr * r.f()) + .0025f; if (r.f() < .03f) L *= 1.25f; float lay = mixf(.88f, .66f, top) + r.f(-.1f, .1f); if (P.hair < .008f) lay *= .7f;
                V3 q = p[0], D = norm(R.n * (1 - lay) + d * lay + cl * .75f + jt * .16f); int N = 5;
                for (int k = 1; k <= N; k++) { q += D * (L / N); float h = sdFace(q, P), mn = P.hair * .20f + .0015f; if (h < mn) q += grad(q) * (mn - h); p[k] = q; D = norm(D + (d * .38f - R.n * .10f + V3{0, -.22f * (1 - .7f * fr), 0} * (L / .04f)) + cl * .22f + r.ball() * .05f); }
                strand(parts[blk], r, p, 6, R.n, .00056f * wk, .00020f * wk, ST_HAIR);
            } else if (P.beard > .6f) {
                float chin = sstep(1.615f, 1.590f, R.p.y) * sstep(.02f, .06f, R.p.z); float L = (.0060f + .0100f * chin) * P.beard * r.f(.6f, 1.2f) * (.5f + .5f * R.k); V3 d = norm(V3{R.p.x * 5, -1.f, .15f}); if (R.p.y > 1.632f && std::fabs(R.p.x) < .035f) { d = norm(V3{R.p.x < 0 ? -1.f : 1.f, -1.1f, 0}); L = .0065f * r.f(.7f, 1.05f); }
                d = norm(d - R.n * dot(d, R.n)); V3 q = p[0], D = norm(R.n * .55f + d * .8f + cl * .8f + jt * .30f);
                for (int k = 1; k <= 4; k++) { q += D * (L / 4); p[k] = q; D = norm(D + V3{0, -.18f, 0} + cl * .5f + r.ball() * .22f); } strand(parts[blk], r, p, 5, R.n, .00062f * wk, .00028f * wk, ST_BEARD);
            } else { V3 d = norm(R.n * .5f + V3{0, -1, 0} + jt * .5f); p[1] = p[0] + d * r.f(.0012f, .0026f); strand(parts[blk], r, p, 2, R.n, .00026f * wk, .00016f * wk, ST_BEARD); }
        }
    });
    for (auto& q : parts) { uint32_t o = out.v.size(); out.v.insert(out.v.end(), q.v.begin(), q.v.end()); for (auto x : q.i) out.i.push_back(o + x); }
    auto front = [&](float x, float y) { float z = .125f; for (int k = 0; k < 40; k++) { float h = sdFace({x, y, z}, P); if (h < .0001f || z < .02f) break; z -= h * .8f; } return V3{x, y, z}; };
    for (int s = -1; s <= 1; s += 2) {
        if (!P.mask) for (int k = 0; k < 620 * dens; k++) { float t = std::pow(r.f(), .9f), ax = .0100f + .0365f * t, by = 1.7060f + .0075f * std::sin(t * 2.f) - .0058f * t * t, hw = mixf(.0056f, .0019f, t) * (.82f + .28f * P.brow); V3 q = front(s * ax, by + hw * (r.f() + r.f() + r.f() - 1.5f)), n = grad(q); float up = mixf(1.1f, -.15f, sstep(0, .45f, t)); V3 d = norm(V3{s * 1.f, up + r.f(-.25f, .25f), 0} + n * .16f), p[3]{q - n * .0003f, q + d * .0028f, {}}; p[2] = p[1] + norm(d + V3{0, -.45f, -.38f}) * r.f(.0014f, .0034f); strand(out, r, p, 3, n, .00042f * wk, .00016f * wk, ST_BROW); }
        for (int k = 0; k < 95 * dens; k++) { bool lo = k % 3 == 2; float u = r.f(-.92f, .97f), x = .0334f + u * .0118f, y = lo ? lidLo(x) - .0003f : lidUp(x) + .0003f; V3 ec{s * EYE.x, EYE.y, EYE.z}, q{s * x, y, 0}; float dx = q.x - ec.x, dy = y - ec.y, zz = .0133f * .0133f - dx * dx - dy * dy; if (zz <= 0) continue; q.z = ec.z + std::sqrt(zz); float L = (lo ? .0034f : .0068f) * r.f(.7f, 1.1f) * (.75f + .35f * u); V3 d = norm(V3{s * (u * .55f + r.f(-.12f, .12f)), lo ? -.45f : .10f, 1}), p[4]; p[0] = q; for (int j = 1; j < 4; j++) { p[j] = p[j - 1] + d * (L / 3); d = norm(d + V3{0, lo ? -.05f : .42f, 0}); } strand(out, r, p, 4, {0, lo ? .3f : -.3f, 1}, .00036f * wk, .00010f * wk, ST_LASH); }
    }
    return out;
}
void buildHuman(HumanAsset& o, int variant) {
    auto f = [&](V3 p) { return sdHuman(p, variant); };
    auto finish = [&](Mesh& m) {
        skin(m);
        parallelFor((int)m.v.size() / 512 + 1, [&](int b) {
            for (size_t i = b * 512; i < std::min(m.v.size(), size_t(b + 1) * 512); i++) {
                Vtx& v = m.v[i]; float L[LY_N]; layers(v.p, variant, L);
                for (int k = 1; k < LY_N; k++) { float o2 = 1e3f; for (int j = 0; j < LY_N; j++) if (j != k) o2 = std::min(o2, L[j]); v.mask[k - 1] = (uint8_t)(255 * sstep(.0012f, -.0012f, L[k] - o2)); }
                const Person& P = PEOPLE[variant];
                if (!P.mask && v.p.y > 1.55f && std::fabs(v.p.x) < .11f) { float h = P.hair > .002f ? .62f * sstep(-.009f, .012f, hairline(v.p, P)) : .30f * sstep(-.004f, .010f, hairline(v.p, P)) * (P.recede > .8f ? .10f * sstep(1.768f, 1.735f, v.p.y) : 1.f); h = std::max(h, beardMask(v.p, P) * (P.beard < .05f ? 0.f : std::min(1.f, .25f + P.beard * .75f)) * (P.beard > .6f ? 1.f : .62f)); v.mask[0] = std::max<int>(v.mask[0], 255 * sat(h)); }
            }
        });
    };
    auto fine = [&](float k, Mesh& out) { auto xs = axisVar({{-.675f, .0052f * k}, {-.52f, .0075f * k}, {-.24f, .0085f * k}, {-.098f, .0062f * k}, {-.056f, .0022f * k}, {.056f, .0013f * k}, {.098f, .0022f * k}, {.24f, .0062f * k}, {.52f, .0085f * k}, {.675f, .0075f * k}, {.915f, .0042f * k}}, -.915f);
      auto ys = axisVar({{.30f, .0070f * k}, {.955f, .0090f * k}, {1.11f, .0044f * k}, {1.36f, .0050f * k}, {1.44f, .0055f * k}, {1.56f, .0036f * k}, {1.72f, .0013f * k}, {1.835f, .0026f * k}}, -.02f); auto zs = axisVar({{-.05f, .0070f * k}, {.028f, .0036f * k}, {.112f, .0014f * k}, {.122f, .0027f * k}, {.24f, .0070f * k}}, -.19f); out = surfaceNets(f, xs, ys, zs); finish(out); };
    fine(1, o.lod0); fine(1.9f, o.lodM);
    { Mesh a = growHair(o.lod0, variant, 1, 1), b = growHair(o.lod0, variant, .30f, 2.1f); int k = 0; for (Mesh* h : {&a, &b}) { std::vector<float> mt; for (auto& v : h->v) mt.push_back(v.mat); skin(*h); for (size_t i = 0; i < mt.size(); i++) h->v[i].mat = mt[i]; Mesh& m = k++ ? o.lodM : o.lod0; uint32_t f0 = m.v.size(); m.v.insert(m.v.end(), h->v.begin(), h->v.end()); for (auto x : h->i) m.i.push_back(f0 + x); } }
    { auto xs = axisVar({{-.68f, .010f}, {-.105f, .019f}, {.105f, .0085f}, {.68f, .019f}, {.915f, .010f}}, -.915f); auto ys = axisVar({{1.12f, .020f}, {1.57f, .016f}, {1.84f, .0085f}}, -.02f); auto zs = axisVar({{.05f, .015f}, {.13f, .0090f}, {.24f, .016f}}, -.19f); o.lod1 = surfaceNets(f, xs, ys, zs); finish(o.lod1); }
    o.sdf.resize((size_t)SDF_X * SDF_Y * SDF_Z * 2);
    constexpr int K = 4; int cx = SDF_X / K + 1, cy = SDF_Y / K + 1, cz = SDF_Z / K + 1; std::vector<float> co((size_t)cx * cy * cz);
    auto wp = [](float x, float y, float z) { return SDF_MIN + V3{(x + .5f) / SDF_X * SDF_SIZE.x, (y + .5f) / SDF_Y * SDF_SIZE.y, (z + .5f) / SDF_Z * SDF_SIZE.z}; };
    parallelFor(cy, [&](int y) { for (int z = 0; z < cz; z++) for (int x = 0; x < cx; x++) co[((size_t)z * cy + y) * cx + x] = clampf(sdHuman(wp(x * K, y * K, z * K), variant), -.3f, .3f); });
    parallelFor(SDF_Y, [&](int y) {
        for (int z = 0; z < SDF_Z; z++) for (int x = 0; x < SDF_X; x++) {
            V3 p = SDF_MIN + V3{(x + .5f) / SDF_X * SDF_SIZE.x, (y + .5f) / SDF_Y * SDF_SIZE.y, (z + .5f) / SDF_Z * SDF_SIZE.z};
            float d = 0, mn = 9; int ng = 0; // longe da superfície basta interpolar a grade grossa
            for (int q = 0; q < 8; q++) { int a = q & 1, e = q >> 1 & 1, g = q >> 2; float v = co[((size_t)(z / K + g) * cy + y / K + e) * cx + x / K + a], fx = (x % K) / (float)K, fy = (y % K) / (float)K, fz = (z % K) / (float)K; mn = std::min(mn, std::fabs(v)); ng += v < 0; d += v * (a ? fx : 1 - fx) * (e ? fy : 1 - fy) * (g ? fz : 1 - fz); }
            if (mn < .05f || (ng && ng < 8)) d = sdHuman(p, variant);
            float b = d < .03f ? sdBones(p) : SDF_RANGE; size_t i = (((size_t)z * SDF_Y + y) * SDF_X + x) * 2;
            o.sdf[i] = (int16_t)(clampf(d / SDF_RANGE, -1, 1) * 32767); o.sdf[i + 1] = (int16_t)(clampf(b / SDF_RANGE, -1, 1) * 32767);
        }
    });
}
