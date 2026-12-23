// Bodycam (câmera presa ao peito, separada da mira) e braços/escopeta em primeira pessoa.
#include "audio.h"
#include "game.h"

// ------------------------------------------------------------------ câmera
void Game::camera(float dt) {
    if (!camInit) { camY = yaw; camP = pitch; camInit = true; }
    // o corpo vira atrás da arma: a mira anda solta alguns graus e puxa a câmera
    camY += std::remainder(yaw - camY, 2 * PI) * (1 - std::exp(-dt * 8.5f)); camP += (pitch - camP) * (1 - std::exp(-dt * 10.f));
    camY = yaw - clampf(std::remainder(yaw - camY, 2 * PI), -.15f, .15f); camP = pitch - clampf(pitch - camP, -.10f, .10f);
    float sp = len(V3{vel.x, 0, vel.z}); folego += dt * (1.5f + effort * 2.2f); effort += (sat(sp / 5.6f) - effort) * (1 - std::exp(-dt * (sp > 1 ? .8f : .25f)));
    jv += (jolt * -230.f - jv * 15.f) * dt; jolt += jv * dt;
}
void Game::stepJolt(float sp) { stepSide = -stepSide; float k = sat(sp / 5.6f); k = .25f + .75f * k * k; jv += V3{-.50f * k * r.f(.8f, 1.25f), stepSide * .16f * k, stepSide * .34f * k * r.f(.7f, 1.3f)}; }
M3 Game::camRot() const {
    float sh = shake * .015f, t = time; V3 n{vnoise({t * .9f, 3, 0}) - .5f, vnoise({t * .7f, 0, 9}) - .5f, vnoise({t * .6f, 5, 5}) - .5f}, f{vnoise({t * 6.f, 1, 0}) - .5f, vnoise({t * 6.7f, 0, 4}) - .5f, vnoise({t * 5.3f, 8, 0}) - .5f};
    float br = std::sin(folego) * (.0022f + .0060f * effort), w = .010f + .006f * effort, u = .0030f + .0050f * effort;
    return rotY(camY + jolt.y + n.y * w + f.y * u + sh * std::sin(t * 71)) * rotX(clampf(camP, -1.5f, 1.5f) + jolt.x + br + n.x * w + f.x * u + kick * .10f + sh * std::sin(t * 83)) *
           rotZ((dead ? sat(deadT * 2) * .9f : 0) + jolt.z + n.z * w * 1.6f + f.z * u + std::cos(bob) * .010f * sat(sp2() / 4) + sh * 1.6f * std::sin(t * 57) - swayX * .55f);
}
float Game::sp2() const { return len(V3{vel.x, 0, vel.z}); }
V3 Game::camEye(const M3& C) const { float w = sat(sp2() / 4); return pos + V3{0, eyeY + std::sin(bob * 2) * .024f * w - land * .14f + jolt.x * .10f, 0} + C.c[0] * (std::cos(bob) * .018f * w); }

// ------------------------------------------------------------------ recarga
// tempos (s): chave .08-.22, abre .31, ejeta .54, mão no cinto .85, encaixa 1.46, empurra 1.68, fecha 2.14
namespace {
struct Key { float t; V3 p, r; };
const Key KEYS[] = {
    {0.00f, {}, {}},
    {0.16f, {-.040f, .022f, .020f}, {.10f, .05f, .14f}},
    {0.29f, {-.058f, .034f, .030f}, {.17f, .04f, .24f}},
    {0.42f, {-.060f, .000f, .015f}, {.00f, .02f, .30f}},
    {0.55f, {-.050f, .058f, .055f}, {.60f, -.05f, .34f}},
    {0.74f, {-.058f, .030f, .030f}, {.30f, -.12f, .40f}},
    {1.00f, {-.062f, .014f, .022f}, {.20f, -.17f, .45f}},
    {1.34f, {-.066f, .030f, .015f}, {.27f, -.15f, .42f}},
    {1.50f, {-.066f, .027f, .008f}, {.25f, -.14f, .42f}},
    {1.68f, {-.066f, .013f, -.004f}, {.17f, -.13f, .39f}},
    {1.82f, {-.062f, .024f, .010f}, {.25f, -.11f, .35f}},
    {2.04f, {-.056f, .018f, .012f}, {.18f, -.05f, .28f}},
    {2.17f, {-.050f, .050f, .010f}, {.33f, .02f, .06f}},
    {2.31f, {-.026f, .002f, -.012f}, {-.06f, .02f, .02f}},
    {2.52f, {}, {}}};
void keyed(float t, V3& p, V3& r) { // Hermite: passa pelos quadros-chave sem parar neles
    constexpr int N = sizeof KEYS / sizeof *KEYS; p = r = {}; if (t <= 0 || t >= KEYS[N - 1].t) return; int i = 0; while (KEYS[i + 1].t < t) i++;
    auto tan = [&](int k, V3 Key::*f) { return k == 0 || k == N - 1 ? V3{} : (KEYS[k + 1].*f - KEYS[k - 1].*f) / (KEYS[k + 1].t - KEYS[k - 1].t); };
    float h = KEYS[i + 1].t - KEYS[i].t, u = (t - KEYS[i].t) / h, u2 = u * u, u3 = u2 * u;
    auto ev = [&](V3 Key::*f) { return KEYS[i].*f * (2 * u3 - 3 * u2 + 1) + tan(i, f) * (h * (u3 - 2 * u2 + u)) + KEYS[i + 1].*f * (3 * u2 - 2 * u3) + tan(i + 1, f) * (h * (u3 - u2)); };
    p = ev(&Key::p); r = ev(&Key::r);
}
M4 blend(const M4& a, const M4& b, float t) {
    M3 r; for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) (&r.c[c].x)[i] = mixf(a.m[c * 4 + i], b.m[c * 4 + i], t);
    return xform(ortho(r), mix({a.m[12], a.m[13], a.m[14]}, {b.m[12], b.m[13], b.m[14]}, t));
}
M4 bez(const M4& a, const M4& m, const M4& b, float t) { return blend(blend(a, m, t), blend(m, b, t), t); }
constexpr V3 HINGE{0, -.024f, -.060f}, SEAT{0, .018f, -.0425f};
constexpr float T_OPEN = .31f, T_EJECT = .54f, T_PUSHED = 1.69f, T_SHUT = 2.14f, T_END = 2.52f;
}
Game::Gun Game::gunPose() const {
    float t = reloadT; Gun q; V3 dp, dr; keyed(t, dp, dr); if (t >= 0) { q.open = t < T_SHUT ? sstep(T_OPEN, T_OPEN + .10f, t) : 0; if (t > T_OPEN + .08f && t < 2.02f) { float a = t - T_OPEN - .08f; q.open += .10f * std::exp(-a * 11) * std::sin(a * 42); a = t - 1.60f; if (a > 0) q.open += .05f * std::exp(-a * 12) * std::sin(a * 30); } if (t > 2.03f) q.open = 1 - sstep(2.03f, T_SHUT, t); }
    float walk = sat(sp2() / 4); M3 A = rotY(yaw + jolt.y * .6f) * rotX(pitch + jolt.x * .55f) * rotZ(jolt.z * .4f - swayX * .3f);
    V3 off{.112f + std::cos(bob) * .010f * walk - swayX * .25f, -.150f - std::fabs(std::sin(bob)) * .012f * walk + swayY * .2f - land * .05f + std::sin(folego) * (.0014f + .0035f * effort), -.350f + kick * .20f + wall * .42f}; off += dp; off.y -= wall * .10f;
    M3 G = rotY(.030f + swayX * 1.1f + dr.y) * rotX(.045f + kick * .52f - swayY + dr.x + wall * .7f) * rotZ(-.05f + dr.z + swayX * 1.2f);
    M3 C = camRot(); q.g = xform(A * G, camEye(C) + A * off); M3 br = rotX(-q.open * .64f); q.b = q.g * xform(br, HINGE - br * HINGE); return q;
}
void Game::reloadStep(float dt) {
    if (reloadT < 0) return; float a = reloadT; reloadT += dt * 1.08f; auto at = [&](float t) { return a <= t && reloadT > t; };
    const int nc = 2 - shells; if (at(.15f)) play(S_TRINCO, .34f);
    if (at(T_OPEN)) { play(S_OPEN, .62f); jv += V3{-.35f, 0, .22f}; }
    if (at(T_EJECT)) {
        Gun q = gunPose(); jv += V3{.42f, 0, -.15f}; for (int k = 0; k < nc; k++) play(S_EJETA, .42f, 1, k * .028f);
        for (int k = 0; k < 2 - shells; k++) {
            V3 in = SEAT + V3{k ? -.0128f : .0128f, 0, .034f}, p = mulP(q.b, in), ax = mulD(q.b, {0, 0, 1}), side = mulD(q.b, {1, 0, 0});
            gib(p, ax * r.f(.75f, 1.05f) + side * (k ? r.f(.45f, .6f) : r.f(.75f, 1.0f)) + V3{0, r.f(.7f, 1.1f), 0} + vel, R_SHELL, 1.05f, 0);
            { Gib& s = gibs.back(); M3 R; for (int c = 0; c < 3; c++) R.c[c] = {q.b.m[c * 4], q.b.m[c * 4 + 1], q.b.m[c * 4 + 2]}; s.r = R; s.w = mulD(q.b, {1, 0, 0}) * r.f(5, 9) + r.ball() * 2; }
            for (int i = 0; i < 5; i++) parts.push_back({mulP(q.b, SEAT + V3{k ? -.0128f : .0128f, 0, .01f}), ax * r.f(.10f, .30f) + V3{0, .22f, 0} + r.ball() * .05f, .008f, .10f, 0, r.f(.9f, 1.7f), {.6f, .58f, .55f, .17f}, 0, r.f(0, 6), 1, r.f()});
        }
    }
    if (at(.72f)) play(S_BOLSO, .30f);
    if (at(1.47f)) { for (int k = 0; k < nc; k++) play(S_DESLIZA, .40f, 1, k * .03f); jv += V3{-.06f, 0, .03f}; }
    if (at(T_PUSHED)) { for (int k = 0; k < nc; k++) play(S_INSERT, .52f, k ? 1.05f : .97f, k * .035f); jv += V3{-.16f, .04f, 0}; }
    if (at(T_SHUT)) { play(S_CLOSE, .72f); jv += V3{.45f, 0, -.30f}; recoilV -= 2; }
    if (reloadT > T_END) { reloadT = -1; shells = 2; }
}
void Game::drawGun(Scene& s) {
    Gun q = gunPose(); float t = reloadT, gb = std::min(.46f, kills * .012f + sujo * .42f); int vi = 0;
    auto add = [&](int mesh, const M4& m, float bl = 0, float seed = 0) { Inst I; I.m = m; M4& o = vpm[vi++]; bool jump = !hasV || len(V3{m.m[12] - o.m[12], m.m[13] - o.m[13], m.m[14] - o.m[14]}) > .35f; I.pm = jump ? m : o; o = m; I.par = {seed > 0 ? seed : .13f * mesh, bl, 0, 1}; s.view[mesh].push_back(I); };
    add(R_GUNFRAME, q.g, gb); add(R_GUNBARREL, q.b, gb * 1.1f);
    // chave de abertura e cães
    float lev = t < 0 ? 0 : sstep(.10f, .22f, t) * (1 - .62f * sstep(.40f, .60f, t)) * (1 - sstep(2.12f, 2.16f, t)); const V3 LP{0, .030f, .050f}; add(R_LEVER, q.g * xform(rotY(lev * .55f), LP), gb, .13f);
    for (int k = 0; k < 2; k++) { float cocked = k >= 2 - shells ? 1.f : t < 0 ? 0.f : sstep(T_OPEN + .02f, T_OPEN + .10f, t); add(R_HAMMER, q.g * xform(rotX(-.72f * (1 - cocked)), {k ? -.0130f : .0130f, .024f, .040f}), gb, .13f); }
    // mão direita: o polegar sobe até a chave
    float th = t < 0 ? 0 : sstep(.02f, .10f, t) * (1 - sstep(.36f, .56f, t)); add(R_HANDR + std::clamp((int)std::lround(th * (NHR - 1)), 0, NHR - 1), q.g, gb, .52f);
    // mão esquerda
    const V3 FORE{0, -.012f, -.185f}; M4 grip = q.b * xform(M3{}, FORE), H = grip; float u = 0; bool held = false; auto slot = [&](float d, V3 o = {}) { return q.b * xform(rotZ(-PI / 2), SEAT + V3{0, 0, d} + o); };
    if (t >= .56f && t < 2.03f) {
        M3 C = camRot(); M4 cam = xform(C, camEye(C)), belt = cam * xform(rotZ(-.9f) * rotX(-.75f), {-.17f, -.47f, -.10f});
        M4 sideOut = q.b * xform(rotZ(-.5f), {-.10f, -.11f, -.13f}), up = q.b * xform(rotZ(-1.3f), {-.12f, -.06f, .15f});
        if (t < .84f) { H = bez(grip, sideOut, belt, sstep(.56f, .84f, t)); u = 1.2f * sstep(.54f, .68f, t); }
        else if (t < 1.36f) { H = bez(belt, up, slot(.088f, {-.006f, .010f, 0}), sstep(.94f, 1.36f, t)); u = 1.2f + .8f * sstep(.84f, .94f, t); held = t > .92f; }
        else if (t < 1.75f) { // alinha, hesita, entra até os dedos e o polegar termina
            float al = sstep(1.36f, 1.47f, t), in = sstep(1.46f, 1.61f, t); V3 e = V3{-.006f, .010f, 0} * (1 - al) + V3{.0012f * std::sin(t * 47), .0016f * std::sin(t * 39), 0} * (al * (1 - in));
            float d = mixf(mixf(.088f, .066f, al), .021f, in) - .005f * sstep(1.62f, T_PUSHED, t); H = slot(d, e); u = 2 + sstep(1.59f, 1.67f, t); held = true;
        } else { float w = sstep(1.75f, 2.02f, t); M4 out = q.b * xform(rotZ(-1.0f), {-.15f, -.05f, -.02f}); H = bez(slot(.016f), out, grip, w); u = 3 - 1.8f * sstep(1.72f, 1.86f, t) - 1.2f * sstep(1.90f, 2.03f, t); }
    }
    add(R_HANDL + std::clamp((int)std::lround(u * (NHL - 1) / 3.f), 0, NHL - 1), H, gb, .65f);
    // cartuchos: os gastos sobem no extrator, os novos vêm na mão e só passam ao cano quando empurrados
    for (int k = 0; k < 2; k++) {
        V3 in = SEAT + V3{k ? -.0128f : .0128f, 0, 0}; bool spent = k < 2 - shells; M4 m = q.b * xform(M3{}, in + V3{0, 0, q.open * .007f * (t >= 0 && t < 1.4f)});
        if (spent && t >= 0) {
            if (t > .44f && t < T_EJECT) m = q.b * xform(M3{}, in + V3{0, 0, .007f + .027f * sstep(.44f, T_EJECT, t)});
            else if (t >= T_EJECT && !held && t < 1.7f) { m = q.g * xform(M3{}, {0, -2, 0}); }
            else if (held) { M4 loose = H * xform(rotZ(PI / 2), {0, k ? -.0128f : .0128f, 0}); if (t > 1.62f) { float d = mixf(.021f, 0, sstep(1.62f, T_PUSHED, t)); loose = q.b * xform(M3{}, in + V3{0, 0, d}); } m = loose; }
        }
        add(R_SHELL, m, 0, .39f);
    }
    hasV = true;
}
