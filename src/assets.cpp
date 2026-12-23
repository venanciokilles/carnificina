#include "sdf.h"
#include "orgaos.h"

// ------------------------------------------------------------------ objetos rígidos
struct DM { float d; int m; };
static DM un(DM a, DM b) { return a.d < b.d ? a : b; }
template <class F> static Mesh sdfMesh(F f, V3 a, V3 b, float h) {
    Mesh m = surfaceNets([&](V3 p) { return f(p).d; }, axis(a.x, b.x, h), axis(a.y, b.y, h), axis(a.z, b.z, h));
    for (auto& v : m.v) { v.mat = f(v.p).m; v.w[0] = 255; }
    return m;
}

static DM gunFrame(V3 p) {
    V3 q{std::fabs(p.x), p.y, p.z};
    float r = sdBox(p, {0, .002f, .012f}, {.0235f, .0275f, .050f}, .007f);
    r = smin(r, sdEll(p, {0, .010f, .058f}, {.020f, .020f, .030f}), .012f);
    r = smin(r, sdBox(p, {0, -.022f, -.045f}, {.0175f, .0085f, .022f}, .004f), .006f);   // báscula
    r = smax(r, -sdBox(p, {0, .024f, -.062f}, {.03f, .030f, .024f}, .003f), .003f);
    r = smax(r, -(std::fabs(q.x - .0235f) - .0009f + 10 * std::max(0.f, std::fabs(p.y) - .016f) + 10 * std::max(0.f, std::fabs(p.z - .012f) - .036f)), .001f); // gravação
    float tx = std::sqrt((p.y + .040f) * (p.y + .040f) * 1.5f + (p.z - .022f) * (p.z - .022f)) - .027f;
    float tg = std::sqrt(tx * tx + std::max(0.f, q.x - .0035f) * std::max(0.f, q.x - .0035f)) - .0024f; // guarda-mato
    float t1 = sdCap(p, {.003f, -.026f, .014f}, {.003f, -.047f, .008f}, .0024f, .002f), t2 = sdCap(p, {-.003f, -.026f, .030f}, {-.003f, -.047f, .024f}, .0024f, .002f);
    DM o{std::min({r, tg, t1, t2, sdCylZ({p.x, p.z - .050f, p.y - .029f}, {0, 0, 0}, .0062f, .003f)}), M_STEEL};
    // coronha cortada (punho de madeira)
    float w = 1e3f;
    V3 c[4] = {{0, .000f, .058f}, {0, -.018f, .098f}, {0, -.052f, .132f}, {0, -.098f, .152f}};
    float rr[4] = {.0225f, .0205f, .0205f, .0245f};
    V3 pw{p.x * 1.22f, p.y, p.z};
    for (int i = 0; i < 3; i++) w = smin(w, sdCap(pw, c[i], c[i + 1], rr[i], rr[i + 1]), .012f);
    w = smax(w, (p.y + .106f) * -.9f + (p.z - .155f) * .25f, .003f);  // corte serrado
    float wrap = smax(w - .0022f, std::fabs(p.y + .055f + (p.z - .13f) * .5f) - .020f, .002f) + std::fabs(std::sin((p.y - p.z * .6f) * 420)) * .0009f; // fita
    return un(un(o, {w * .9f, M_WOOD}), {wrap * .9f, M_LEATHER});
}
// peças móveis: origem no eixo de giro
static DM lever(V3 p) { return {std::min(sdCap(p, {0, .001f, 0}, {.006f, .003f, .014f}, .0046f, .0040f), smin(sdCap(p, {.006f, .003f, .014f}, {.011f, .0045f, .023f}, .0040f, .0046f), sdSphere(p, {.011f, .0045f, .023f}, .0056f), .003f)), M_STEEL}; }
static DM hammer(V3 p) {
    float d = smin(sdCap(p, {0, 0, 0}, {0, .017f, .013f}, .0050f, .0040f), sdCap(p, {0, .017f, .013f}, {0, .0215f, .024f}, .0040f, .0033f), .003f);
    d = smin(d, sdCap(p, {0, .015f, .011f}, {0, .0175f, .001f}, .0040f, .0036f), .003f); // bico
    return {d + std::fabs(std::sin(p.z * 1500)) * .0004f * sstep(.018f, .021f, p.z), M_STEEL};
}
static DM gunBarrel(V3 p) {
    V3 q{std::fabs(p.x), p.y, p.z};
    const float bx = .0128f, by = .018f;
    float b = sdCylZ(q, {bx, by, -.215f}, .0131f, .172f);
    b = smin(b, sdCylZ(q, {bx, by, -.062f}, .0150f, .022f), .012f);
    b = std::min(b, sdBox(p, {0, .0295f, -.215f}, {.0035f, .0025f, .171f}, .001f)); // fita de mira
    b = std::min(b, sdBox(p, {0, .010f, -.215f}, {.004f, .006f, .170f}, .001f));
    b = smax(b, -sdCylZ(q, {bx, by, -.22f}, .0098f, .30f), .0012f);
    b = std::max(b, -(p.z + .3868f + .0012f * vnoise({p.x * 500, p.y * 500, 0})) - .0002f); // boca serrada irregular
    b = std::min(b, sdBox(p, {0, .000f, -.062f}, {.0065f, .009f, .018f}, .002f));
    DM o{b, M_STEEL};
    o = un(o, {sdSphere(p, {0, .0335f, -.378f}, .0024f), M_BRASS});
    float f = sdBox(p, {0, .002f, -.175f}, {.0225f, .0155f, .080f}, .010f);
    f = smax(f, -(std::fabs(q.x - .0225f) - .0012f + 4 * std::max(0.f, std::fabs(p.z + .175f) - .055f) + std::fabs(std::sin(p.z * 700)) * .0008f), .001f);
    return un(o, {f, M_WOOD});
}
static DM shell(V3 p) {
    float hull = sdCylZ(p, {0, 0, -.036f}, .0094f, .024f), br = std::min(sdCylZ(p, {0, 0, -.007f}, .0097f, .0075f), sdCylZ(p, {0, 0, -.0005f}, .0111f, .0012f));
    return un({hull - .0003f, M_SHELLRED}, {br, M_BRASS});
}
static DM handR(V3 p, float u) { // enrolada no punho; u leva o polegar até a chave
    float d = sdEll(p, {.014f, -.034f, .134f}, {.026f, .042f, .034f});
    d = smin(d, sdEll(p, {.004f, -.040f, .160f}, {.024f, .040f, .022f}), .02f);
    for (int i = 0; i < 4; i++) {
        float y = -.020f - i * .0205f, z = .083f + i * .0125f, l = i == 3 ? .85f : 1;
        V3 a{.032f, y, z + .032f}, b{.030f, y - .002f, z + .001f}, c{.004f, y - .003f, z - .014f}, e{-.022f * l, y - .003f, z + .002f};
        if (i == 0) { b = {.026f, -.034f, .062f}; c = {.016f, -.040f, .034f}; e = {.002f, -.040f, .017f}; }
        float f = std::min({sdCap(p, a, b, .0115f, .0108f), sdCap(p, b, c, .0108f, .0100f), sdCap(p, c, e, .0100f, .0088f)});
        d = smin(d, f, .006f);
    }
    V3 t0 = mix({-.018f, .002f, .118f}, {-.004f, .032f, .112f}, u), t1 = mix({-.027f, -.006f, .088f}, {.000f, .043f, .078f}, u);
    float th = std::min(sdCap(p, {.010f, -.008f, .140f}, t0, .0135f, .012f), sdCap(p, t0, t1, .012f, .0098f));
    d = smin(d, th, .010f);
    V3 w{.022f, -.060f, .185f}, el{.095f, -.20f, .46f};
    d = smin(d, sdCap(p, {.012f, -.045f, .155f}, w, .026f, .026f), .02f);
    d += .0008f * std::sin(p.x * 300) * std::sin(p.y * 260) * std::sin(p.z * 280);
    float cuff = smax(sdCap(p, {.012f, -.045f, .155f}, w + (el - w) * .12f, .031f), -(dot(p - w, norm(el - w)) + .012f), .004f);
    float sl = sdCap(p, w, el, .034f, .050f) + (std::fabs(vnoise({p.x * 20, p.y * 20, p.z * 55}) * 2 - 1) - .5f) * .009f;
    sl = smax(sl, -(dot(p - w, norm(el - w)) - .006f), .006f);
    return un({std::min(d, cuff) * .9f, M_LEATHER}, {sl * .8f, M_CLOTH});
}
// mão esquerda articulada. Poses: 0 na telha, 1 aberta, 2 pinçando dois cartuchos, 3 polegar empurrando
// 0 e 1: origem no centro da telha, palma para cima; 2 e 3: origem entre as bases dos cartuchos, giradas 90 graus
struct Hand { V3 pc, pr, f[4][4], th[3], h, w, el; };
static Hand handKey(int k) {
    Hand H; if (k < 2) {
        H.pc = {-.004f, -.027f, .004f}; H.pr = {.036f, .016f, .044f}; H.h = {-.006f, -.032f, .030f}; H.w = {-.022f, -.052f, .066f}; H.el = {-.15f, -.21f, .30f};
        for (int i = 0; i < 4; i++) { float z = -.031f + i * .021f, l = i == 3 ? .85f : 1; V3 g[4] = {{.022f, -.026f, z}, {.037f, -.008f, z - .002f}, {.034f, .016f * l, z - .003f}, {.024f, .029f * l, z - .002f}}, o[4] = {{.022f, -.026f, z}, {.044f, -.016f, z * 1.12f}, {.062f * l, -.002f, z * 1.2f}, {.070f * l, .014f * l, z * 1.2f}}; for (int j = 0; j < 4; j++) H.f[i][j] = k ? o[j] : g[j]; }
        V3 g[3] = {{-.026f, -.022f, .020f}, {-.038f, -.002f, .000f}, {-.034f, .020f, -.022f}}, o[3] = {{-.026f, -.022f, .020f}, {-.046f, -.006f, -.002f}, {-.050f, .012f, -.024f}}; for (int j = 0; j < 3; j++) H.th[j] = k ? o[j] : g[j];
        return H;
    }
    auto Q = [](V3 p) { return V3{-p.y, p.x, p.z}; }; bool pu = k == 3; float bk = pu ? .006f : 0;
    H.pc = Q({-.043f, -.006f, .044f}); H.pr = {.034f, .016f, .042f}; H.h = Q({-.048f, -.008f, .062f}); H.w = Q({-.078f, -.024f, .098f}); H.el = Q({-.21f, -.17f, .33f});
    V3 f[4][4] = {{{-.034f, -.024f, .010f}, {-.018f, -.033f, -.006f}, {.003f, -.0245f, -.013f}, {.016f, -.0195f, -.017f}}, {{-.036f, -.026f, .028f}, {-.020f, -.037f, .013f}, {.001f, -.0275f, .004f}, {.014f, -.0200f, -.001f}},
                  {{-.038f, -.026f, .046f}, {-.021f, -.043f, .035f}, {-.003f, -.035f, .026f}, {.004f, -.022f, .021f}}, {{-.040f, -.024f, .062f}, {-.024f, -.041f, .054f}, {-.009f, -.034f, .047f}, {-.004f, -.022f, .042f}}};
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) H.f[i][j] = Q(f[i][j] + V3{0, pu && i < 2 ? -.0022f * j : 0, bk});
    V3 a[3] = {{-.031f, .010f, .042f}, {-.014f, .0245f, .017f}, {.001f, .0190f, -.007f}}, b[3] = {{-.031f, .010f, .046f}, {-.013f, .022f, .030f}, {.000f, .0045f, .0125f}}; for (int j = 0; j < 3; j++) H.th[j] = Q(pu ? b[j] : a[j]);
    return H;
}
static Hand handMix(float u) {
    int k = std::min(2, (int)u); float t = u - k; Hand a = handKey(k), b = handKey(k + 1), o; auto m = [&](V3 Hand::*f) { o.*f = mix(a.*f, b.*f, t); }; m(&Hand::pc); m(&Hand::pr); m(&Hand::h); m(&Hand::w); m(&Hand::el);
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) o.f[i][j] = mix(a.f[i][j], b.f[i][j], t); for (int j = 0; j < 3; j++) o.th[j] = mix(a.th[j], b.th[j], t); return o;
}
static DM handL(V3 p, const Hand& H) {
    float d = sdEll(p, H.pc, H.pr);
    for (auto& f : H.f) { d = smin(d, std::min({sdCap(p, f[0], f[1], .0115f, .0108f), sdCap(p, f[1], f[2], .0108f, .0098f), sdCap(p, f[2], f[3], .0098f, .0085f)}), .006f); }
    d = smin(d, std::min(sdCap(p, H.th[0], H.th[1], .0140f, .0125f), sdCap(p, H.th[1], H.th[2], .0122f, .0095f)), .010f);
    V3 w = H.w, dr = norm(H.el - w); float al = dot(p - w, dr);
    d = smin(d, sdCap(p, H.h, w, .027f, .026f), .02f);
    float cuff = smax(sdCap(p, H.h, w + (H.el - w) * .12f, .031f), -(al + .012f), .004f);
    float sl = sdCap(p, w, H.el, .034f, .050f) + (std::fabs(vnoise({p.x * 22, p.y * 22, p.z * 50}) * 2 - 1) - .5f) * .009f;
    sl = smax(sl, -(al - .006f), .006f);
    return un({std::min(d, cuff) * .9f, M_LEATHER}, {sl * .8f, M_CLOTH});
}

void buildRigid(Mesh o[R_N]) {
    o[R_GUNFRAME] = sdfMesh(gunFrame, {-.032f, -.13f, -.075f}, {.032f, .056f, .19f}, .0014f);
    o[R_GUNBARREL] = sdfMesh(gunBarrel, {-.032f, -.018f, -.40f}, {.032f, .040f, -.036f}, .0013f);
    o[R_SHELL] = sdfMesh(shell, {-.013f, -.013f, -.063f}, {.013f, .013f, .004f}, .0011f);
    o[R_LEVER] = sdfMesh(lever, {-.008f, -.006f, -.007f}, {.020f, .013f, .031f}, .0008f);
    o[R_HAMMER] = sdfMesh(hammer, {-.007f, -.007f, -.007f}, {.007f, .028f, .031f}, .0008f);
    for (int k = 0; k < NHR; k++) o[R_HANDR + k] = sdfMesh([k](V3 p) { return handR(p, k / (NHR - 1.f)); }, {-.06f, -.27f, .0f}, {.16f, .062f, .52f}, .0036f);
    for (int k = 0; k < NHL; k++) { Hand H = handMix(k * 3.f / (NHL - 1)); V3 a = H.el, b = H.el; auto g = [&](V3 q, float r) { a = {std::min(a.x, q.x - r), std::min(a.y, q.y - r), std::min(a.z, q.z - r)}; b = {std::max(b.x, q.x + r), std::max(b.y, q.y + r), std::max(b.z, q.z + r)}; }; g(H.el, .062f); g(H.w, .045f); g(H.pc, .05f); for (auto& f : H.f) for (V3 q : f) g(q, .016f); for (V3 q : H.th) g(q, .018f); o[R_HANDL + k] = sdfMesh([&](V3 p) { return handL(p, H); }, a, b, .0036f); }
    for (int c = 0; c < 3; c++) // nacos de carne com pele/gordura e às vezes osso
        o[R_CHUNK0 + c] = sdfMesh([c](V3 p) -> DM {
            V3 r = c == 0 ? V3{.050f, .030f, .036f} : c == 1 ? V3{.032f, .024f, .062f} : V3{.028f, .027f, .025f};
            V3 q = p + V3{vnoise(p * 34 + V3{float(c) * 9, 0, 0}) - .5f, vnoise(p * 34 + V3{0, 5, 0}) - .5f, vnoise(p * 34 + V3{0, 0, 3}) - .5f} * .035f;
            float d = sdEll(q, {}, r);
            d = smax(d, -sdSphere(p, {.03f, .035f, .01f}, .024f), .008f);
            d += (vnoise(p * 130) - .5f) * .006f;
            DM m{d * .6f, M_FLESH};
            if (c == 1) m = un(m, {sdCap(p, {0, 0, -.075f}, {.004f, .003f, .072f}, .010f) + (vnoise(p * 200) - .5f) * .004f, M_BONE});
            if (c == 0 && q.y < -.017f) m.m = M_SKIN;
            return m;
        }, {-.085f, -.06f, -.095f}, {.085f, .06f, .095f}, .0042f);
    o[R_BONEBIT] = sdfMesh([](V3 p) -> DM {
        float d = sdCap(p, {0, 0, -.045f}, {.003f, 0, .04f}, .012f, .0075f);
        d = smax(d, -sdCap(p, {0, .002f, .0f}, {0, .002f, .08f}, .0045f), .002f);
        d = std::max(d, p.z - .030f - .025f * vnoise({p.x * 190, p.y * 190, 4}));
        return {d * .7f, M_BONE};
    }, {-.02f, -.02f, -.062f}, {.02f, .02f, .062f}, .0026f);
    o[R_SKULLBIT] = sdfMesh([](V3 p) -> DM {
        float s = std::fabs(sdEll(p, {0, -.065f, 0}, {.072f, .075f, .085f})) - .0045f;
        float a = std::atan2(p.z, p.x), r = std::sqrt(p.x * p.x + p.z * p.z);
        s = std::max(s, r - .034f - .018f * vnoise({std::cos(a) * 2.3f + 5, std::sin(a) * 2.3f, 1}));
        s = std::max(s, -p.y - .035f);
        bool out = sdEll(p, {0, -.065f, 0}, {.072f, .075f, .085f}) > .002f;
        return {s * .8f, out ? M_SKIN : M_BONE};
    }, {-.06f, -.04f, -.06f}, {.06f, .022f, .06f}, .003f);
    o[R_EYE] = sdfMesh([](V3 p) -> DM { return un({sdSphere(p, {}, .0125f), M_EYE}, {sdCap(p, {0, 0, -.012f}, {.004f, -.004f, -.034f}, .0028f, .0015f), M_FLESH}); }, {-.016f, -.016f, -.04f}, {.016f, .016f, .016f}, .0016f);
    o[R_GUT] = sdfMesh([](V3 p) -> DM { // segmento unitário ao longo de y
        float r = .0138f + .0012f * vnoise({p.x * 60, 0, p.z * 60});
        return {sdCap(p, {0, -.030f, 0}, {0, .030f, 0}, r) * .8f, M_GUT};
    }, {-.024f, -.052f, -.024f}, {.024f, .052f, .024f}, .0032f);
    // ---- órgãos e partes soltas
    auto rasgo = [](V3 p, V3 n, float o, float k) { return dot(p, norm(n)) - o + (vnoise(p * 70) - .5f) * k + (vnoise(p * 190) - .5f) * k * .35f; }; // plano de rasgo irregular
    o[R_HEART] = sdfMesh([&](V3 p) -> DM { V3 q = p + V3{.018f, 1.285f, .028f}; float d = oCoracao(q), c = rasgo(p, {.1f, 1, .1f}, .040f, .022f); return {std::max(d, c) * .8f, c > d - .0015f ? M_ORGD + O_CORACAO : M_ORG + O_CORACAO}; }, {-.062f, -.066f, -.055f}, {.062f, .068f, .055f}, .0026f);
    o[R_LUNG] = sdfMesh([&](V3 p) -> DM { V3 q = p + V3{-.070f, 1.350f, -.004f}; float d = oPulmao(q, -1), c = rasgo(p, {.3f, -1, .2f}, .030f, .040f); return {std::max(d, c) * .8f, c > d - .002f ? M_ORGD + O_PULMAO : M_ORG + O_PULMAO}; }, {-.062f, -.062f, -.085f}, {.062f, .115f, .085f}, .0038f);
    o[R_LIVER] = sdfMesh([&](V3 p) -> DM { V3 q = p + V3{-.075f, 1.165f, .004f}; float d = oFigado(q), c = rasgo(p, {1, .2f, .3f}, .030f, .040f); return {std::max(d, c) * .8f, c > d - .002f ? M_ORGD + O_FIGADO : M_ORG + O_FIGADO}; }, {-.062f, -.062f, -.078f}, {.068f, .068f, .078f}, .0035f);
    o[R_KIDNEY] = sdfMesh([&](V3 p) -> DM { V3 q = p + V3{.058f, 1.095f, -.056f}; float d = oRim(q, 1), u = sdCap(p, {-.012f, .002f, .004f}, {-.034f, -.012f, .010f}, .0045f, .0026f); float g = sdEll(p, {-.012f, .006f, .003f}, {.012f, .020f, .012f}) + (vnoise(p * 130) - .5f) * .008f; DM m = un({d * .8f, M_ORG + O_RIM}, {u, M_ORGD + O_AORTA}); return un(m, {g * .7f, M_ORG + O_OMENTO}); }, {-.044f, -.054f, -.026f}, {.030f, .054f, .026f}, .0024f);
    o[R_RIB] = sdfMesh([](V3 p) -> DM { float R = .092f, a = std::atan2(p.x, p.z + R), l = std::sqrt(p.x * p.x + (p.z + R) * (p.z + R)) - R; float d = std::sqrt(l * l * 3.0f + p.y * p.y) - .0066f + .0012f * std::sin(a * 9); d = std::max(d, (std::fabs(a) - .62f - .16f * vnoise({p.y * 420, l * 420, a > 0 ? 3.f : 9.f})) * R); float m = sdEll(p, {.012f, -.007f, -.002f}, {.034f, .0075f, .0060f}) + (vnoise(p * 150) - .5f) * .010f; return un({d * .55f, M_BONE}, {m * .6f, M_FLESH}); }, {-.078f, -.020f, -.044f}, {.078f, .014f, .014f}, .0024f);
    o[R_VERT] = sdfMesh([](V3 p) -> DM { V3 q = p + V3{0, 1.197f, -.0746f}; float d = std::max({ossosTronco(q), std::fabs(p.x) - .038f, std::fabs(p.y) - .0140f, -p.z - .046f}); float m = sdEll(p, {.012f, 0, -.022f}, {.017f, .011f, .013f}) + (vnoise(p * 140) - .5f) * .012f; float c = sdCap(p, {0, -.022f, -.0215f}, {0, .024f, -.0215f}, .0046f); return un(un({d * .8f, M_BONE}, {m * .6f, M_FLESH}), {c, M_TENDAO}); }, {-.042f, -.030f, -.050f}, {.042f, .030f, .026f}, .0021f);
    o[R_JAW] = sdfMesh([](V3 p) -> DM { V3 q{std::fabs(p.x), p.y, p.z}; float j = std::min(sdCap(q, {.050f, .038f, -.040f}, {.046f, -.006f, -.030f}, .0075f, .0085f), sdCap(q, {.046f, -.006f, -.030f}, {0, -.020f, .030f}, .0090f, .0100f)); j = std::max(j, (p.x - .044f - .012f * vnoise(p * 160)));
        float a = std::sqrt(p.x * p.x + (p.z - .003f) * (p.z - .003f) * .92f) - .031f, an = std::atan2(p.x, p.z - .003f) * 5.0f, z0 = -.030f; float t = std::max({std::fabs(a) - .0036f, std::fabs(p.y - .0035f) - .0062f, z0 + .004f - p.z}); t = std::max(t, .0015f - std::fabs(an - std::round(an)) * .0065f); t = std::max(t, p.y - .0085f - .0010f * std::cos(an * 6.283f));
        float g = std::max(std::sqrt(a * a + (p.y + .0058f) * (p.y + .0058f)) - .0074f, z0 - p.z) + (vnoise(p * 170) - .5f) * .002f; float l = sdCap(p, {0, -.004f, -.034f}, {0, .006f, .018f}, .013f, .010f) + (vnoise(p * 260) - .5f) * .0016f; float s = std::max(sdEll(p, {0, -.018f, .028f}, {.030f, .020f, .017f}), p.y + .004f + .014f * (vnoise(p * 90) - .5f)); float fl = std::max(j - .005f + (vnoise(p * 120) - .5f) * .010f, p.y - .002f);
        DM m = un({j * .8f, M_BONE}, {t * .7f, M_DENTE}); m = un(m, {g * .8f, M_FLESH}); m = un(m, {l * .8f, M_ORG + O_ESTOMAGO}); m = un(m, {fl * .6f, M_FLESH}); return un(m, {s * .7f, M_SKIN}); }, {-.064f, -.044f, -.056f}, {.060f, .052f, .050f}, .0019f);
    o[R_TOOTH] = sdfMesh([](V3 p) -> DM { float c = sdBox(p, {0, .0035f, 0}, {.0040f, .0042f, .0032f}, .0020f), r = sdCap({std::fabs(p.x), p.y, p.z}, {.0016f, 0, 0}, {.0022f, -.0105f, 0}, .0022f, .0009f); return {smin(c, r, .002f), M_DENTE}; }, {-.007f, -.014f, -.006f}, {.007f, .010f, .006f}, .0009f);
    o[R_FINGER] = sdfMesh([&](V3 p) -> DM { float d = smin(sdCap(p, {0, 0, -.036f}, {0, .003f, -.004f}, .0092f, .0084f), sdCap(p, {0, .003f, -.004f}, {0, -.004f, .020f}, .0084f, .0078f), .004f); d = smin(d, sdCap(p, {0, -.004f, .020f}, {0, -.014f, .036f}, .0078f, .0066f), .004f); d -= .0006f * std::exp(-std::pow((p.z + .004f) * 420, 2.f)); float u = sdEll(p, {0, -.0075f, .0370f}, {.0052f, .0034f, .0070f}); float c = -p.z - .034f + (vnoise(p * 300) - .5f) * .012f; float b = sdCap(p, {0, 0, -.045f}, {0, .001f, -.020f}, .0040f); DM m{std::max(d, c) * .8f, c > d - .001f ? M_FLESH : M_SKIN}; return un(un(m, {b, M_BONE}), {u, M_DENTE}); }, {-.013f, -.026f, -.052f}, {.013f, .016f, .047f}, .0015f);
    o[R_EAR] = sdfMesh([](V3 p) -> DM { float e = sdEll(p, {0, 0, 0}, {.0165f, .030f, .0075f}); e = smax(e, -sdEll(p, {-.001f, .003f, .0062f}, {.0112f, .0215f, .0062f}), .002f); e = smin(e, sdCap(p, {-.006f, .014f, .001f}, {.002f, -.006f, .001f}, .0026f), .003f); float r = p.x - .0125f + (vnoise(p * 210) - .5f) * .010f; return {std::max(e, r) * .7f, r > e - .001f ? M_FLESH : M_SKIN}; }, {-.020f, -.033f, -.010f}, {.020f, .033f, .010f}, .0014f);
    o[R_FLAP] = sdfMesh([](V3 p) -> DM { float h = p.y + p.x * p.x * 5.5f - p.z * p.z * 2.5f + .010f * (vnoise(p * V3{40, 0, 40} + V3{3, 0, 1}) - .5f); float a = std::atan2(p.z, p.x), r = std::sqrt(p.x * p.x + p.z * p.z * .55f) - .030f - .020f * vnoise({std::cos(a) * 3 + 4, std::sin(a) * 3, 2}) - .006f * vnoise({std::cos(a) * 11 + 9, std::sin(a) * 11, 5}); float d = std::max(std::fabs(h) - .0042f - (h < 0 ? .0022f * vnoise(p * 230) : 0), r); return {d * .55f, h > .0014f ? M_SKIN : h > -.0030f ? M_ORG + O_OMENTO : M_FLESH}; }, {-.056f, -.030f, -.074f}, {.056f, .026f, .074f}, .0024f);
    o[R_STRIP] = sdfMesh([](V3 p) -> DM { float a = std::atan2(p.z, p.x); return {(sdCap(p, {0, -.013f, 0}, {0, .013f, 0}, .0042f) + .0012f * std::sin(a * 3 + p.y * 160) + (vnoise(p * 330) - .5f) * .0016f) * .7f, M_FLESH}; }, {-.008f, -.021f, -.008f}, {.008f, .021f, .008f}, .0014f);
    o[R_BRAIN] = sdfMesh([](V3 p) -> DM {
        float d = sdEll(p, {}, {.036f, .026f, .040f});
        V3 q = p * 75 + V3{vnoise(p * 60), vnoise(p * 60 + V3{4, 0, 0}), 0} * 2.5f;
        d += std::fabs(std::sin(q.x + 1.6f * std::sin(q.z)) * std::cos(q.y)) * -.004f + .002f;
        return {d * .6f, M_BRAIN};
    }, {-.046f, -.036f, -.05f}, {.046f, .036f, .05f}, .0028f);
    o[R_MACHETE] = sdfMesh([](V3 p) -> DM { // cabo na origem, lâmina +z
        float y = p.y - .010f * sstep(.1f, .5f, p.z);
        float blade = std::max({std::fabs(p.x) - .0022f * sat((y + .034f) * 60), std::fabs(y) - .024f - .012f * sstep(.2f, .42f, p.z), std::fabs(p.z - .28f) - .22f, (p.z - .47f) + y * .9f});
        return un({blade * .8f, M_RUST}, {sdBox(p, {0, 0, .0f}, {.013f, .017f, .068f}, .009f), M_WOOD});
    }, {-.018f, -.05f, -.075f}, {.018f, .055f, .51f}, .0034f);
    o[R_PISTOL] = sdfMesh([](V3 p) -> DM {
        float s = sdBox(p, {0, .045f, .055f}, {.013f, .016f, .092f}, .004f);
        s = smax(s, -sdCylZ(p, {0, .047f, .15f}, .0055f, .03f), .001f);
        float g = sdCap({p.x * 1.4f, p.y, p.z}, {0, .025f, -.012f}, {0, -.055f, -.030f}, .020f);
        float t = std::fabs(std::sqrt((p.y - .012f) * (p.y - .012f) + (p.z - .032f) * (p.z - .032f)) - .018f) - .003f;
        return un({std::min(s, std::max(t, std::fabs(p.x) - .004f)), M_STEEL}, {g * .7f, M_LEATHER});
    }, {-.022f, -.085f, -.06f}, {.022f, .068f, .155f}, .0028f);
}

// ------------------------------------------------------------------ cenário
static void quad(Mesh& m, V3 a, V3 b, V3 c, V3 d, int mat) {
    V3 n = norm(cross(b - a, c - a));
    uint32_t s = m.v.size();
    for (V3 p : {a, b, c, d}) { Vtx v{}; v.p = p; v.n = n; v.mat = mat; v.w[0] = 255; m.v.push_back(v); }
    for (int i : {0, 1, 2, 0, 2, 3}) m.i.push_back(s + i);
}
static void boxMesh(Mesh& m, V3 a, V3 b, int mat, float ch) { // caixa chanfrada
    V3 c = (a + b) * .5f, h = (b - a) * .5f;
    ch = std::min({ch, h.x * .4f, h.y * .4f, h.z * .4f});
    for (int ax = 0; ax < 3; ax++) for (int s = -1; s <= 1; s += 2) {
        int u = (ax + 1) % 3, w = (ax + 2) % 3;
        auto P = [&](float su, float sw, float ia, float iu, float iw) { V3 p; p[ax] = s * (h[ax] - ia); p[u] = su * (h[u] - iu); p[w] = sw * (h[w] - iw); return c + p; };
        V3 q[4] = {P(-1, -1, 0, ch, ch), P(1, -1, 0, ch, ch), P(1, 1, 0, ch, ch), P(-1, 1, 0, ch, ch)};
        if (s < 0) std::swap(q[1], q[3]);
        quad(m, q[0], q[1], q[2], q[3], mat);
        if (ch <= 0) continue;
        for (int t = -1; t <= 1; t += 2) { // arestas ax/u
            V3 e[4] = {P(t, -1, 0, ch, ch), P(t, 1, 0, ch, ch), P(t, 1, ch, 0, ch), P(t, -1, ch, 0, ch)};
            V3 out{}; out[ax] = s; out[u] = t;
            if (dot(cross(e[1] - e[0], e[2] - e[0]), out) < 0) std::swap(e[1], e[3]);
            quad(m, e[0], e[1], e[2], e[3], mat);
        }
    }
    if (ch > 0) for (int k = 0; k < 8; k++) {
        V3 s{k & 1 ? 1.f : -1.f, k & 2 ? 1.f : -1.f, k & 4 ? 1.f : -1.f};
        V3 e = c + V3{s.x * h.x, s.y * (h.y - ch), s.z * (h.z - ch)}, f = c + V3{s.x * (h.x - ch), s.y * h.y, s.z * (h.z - ch)}, g = c + V3{s.x * (h.x - ch), s.y * (h.y - ch), s.z * h.z};
        if (dot(cross(f - e, g - e), s) < 0) std::swap(f, g);
        quad(m, e, f, g, g, mat);
    }
}
static void cyl(Mesh& m, V3 a, V3 b, float r, int mat, int seg = 18) {
    V3 d = norm(b - a), x = anyPerp(d), y = cross(d, x);
    uint32_t s = m.v.size();
    for (int i = 0; i <= seg; i++) {
        float t = i * 2 * PI / seg; V3 n = x * std::cos(t) + y * std::sin(t);
        for (V3 e : {a, b}) { Vtx v{}; v.p = e + n * r; v.n = n; v.mat = mat; v.w[0] = 255; m.v.push_back(v); }
    }
    for (int i = 0; i < seg; i++) for (int k : {0, 2, 3, 0, 3, 1}) m.i.push_back(s + i * 2 + k);
}

void clutter(Level& l);
void buildLevel(Level& l) {
    const float H = 4.6f, X = 20, Z = 14, T = .3f;
    auto add = [&](V3 a, V3 b, int mat, float ch = .012f) { l.boxes.push_back({a, b, mat}); boxMesh(l.mesh, a, b, mat, ch); };
    auto deco = [&](V3 a, V3 b, int mat, float ch = .008f) { boxMesh(l.mesh, a, b, mat, ch); };
    add({-X - T, -.5f, -Z - T}, {X + T, 0, Z + T}, M_FLOOR, 0);
    add({-X - T, H, -Z - T}, {X + T, H + .4f, Z + T}, M_PLASTER, 0);
    add({-X - T, 0, -Z - T}, {-X, H, Z + T}, M_TILEWALL, 0);
    add({X, 0, -Z - T}, {X + T, H, Z + T}, M_TILEWALL, 0);
    add({-X, 0, -Z - T}, {X, H, -Z}, M_TILEWALL, 0);
    add({-X, 0, Z}, {X, H, Z + T}, M_TILEWALL, 0);
    // parede divisória x=8 com duas passagens
    auto wallX = [&](float x, float z0, float z1) { add({x - .15f, 0, z0}, {x + .15f, H, z1}, M_TILEWALL); };
    auto wallZ = [&](float z, float x0, float x1) { add({x0, 0, z - .15f}, {x1, H, z + .15f}, M_TILEWALL); };
    auto doorX = [&](float x, float z0, float z1) { add({x - .15f, 2.5f, z0}, {x + .15f, H, z1}, M_TILEWALL); deco({x - .19f, 0, z0 - .06f}, {x + .19f, 2.56f, z0 + .02f}, M_RUST); deco({x - .19f, 0, z1 - .02f}, {x + .19f, 2.56f, z1 + .06f}, M_RUST); };
    auto doorZ = [&](float z, float x0, float x1) { add({x0, 2.5f, z - .15f}, {x1, H, z + .15f}, M_TILEWALL); deco({x0 - .06f, 0, z - .19f}, {x0 + .02f, 2.56f, z + .19f}, M_RUST); deco({x1 - .02f, 0, z - .19f}, {x1 + .06f, 2.56f, z + .19f}, M_RUST); };
    wallX(8, -Z, -9); doorX(8, -9, -6.6f); wallX(8, -6.6f, 5); doorX(8, 5, 7.4f); wallX(8, 7.4f, Z);
    wallZ(-6, -X, -15); doorZ(-6, -15, -12.6f); wallZ(-6, -12.6f, -7);
    wallX(-7, -Z, -11.5f); doorX(-7, -11.5f, -9); wallX(-7, -9, -5.85f);
    wallZ(0, 8.15f, 12); doorZ(0, 12, 14.4f); wallZ(0, 14.4f, X);
    // colunas
    for (float x : {-13.f, -7.f, -1.f, 4.5f}) for (float z : {-1.5f, 6.5f}) {
        add({x - .28f, 0, z - .28f}, {x + .28f, H, z + .28f}, M_PLASTER, .03f);
        deco({x - .33f, 0, z - .33f}, {x + .33f, .22f, z + .33f}, M_RUST, .01f);
    }
    // vigas
    for (float x : {-16.f, -10.f, -4.f, 2.f, 6.5f}) deco({x - .12f, H - .38f, -Z}, {x + .12f, H, Z}, M_RUST, .01f);
    // mesas de aço
    auto table = [&](float x, float z, bool r) {
        float hx = r ? .45f : 1.05f, hz = r ? 1.05f : .45f;
        l.boxes.push_back({{x - hx, 0, z - hz}, {x + hx, .9f, z + hz}, M_STEEL});
        deco({x - hx, .84f, z - hz}, {x + hx, .885f, z + hz}, M_STEEL, .006f);
        for (int s = -1; s <= 1; s += 2) { deco({x - hx, .885f, z + s * hz - .015f}, {x + hx, .925f, z + s * hz + .015f}, M_STEEL, .004f); deco({x + s * hx - .015f, .885f, z - hz}, {x + s * hx + .015f, .925f, z + hz}, M_STEEL, .004f); }
        for (int s = 0; s < 4; s++) { float lx = x + (s & 1 ? 1 : -1) * (hx - .07f), lz = z + (s & 2 ? 1 : -1) * (hz - .07f); cyl(l.mesh, {lx, 0, lz}, {lx, .86f, lz}, .024f, M_STEEL, 12); }
        deco({x - hx + .06f, .22f, z - hz + .06f}, {x + hx - .06f, .245f, z + hz - .06f}, M_STEEL, .004f);
    };
    table(-10, 2.4f, false); table(-4, 2.4f, false); table(1.8f, 2.6f, true); table(12, 9, true); table(16, 9, true); table(-11, -10, false);
    // caixotes
    auto crate = [&](float x, float z, float s, float y = 0) {
        add({x - s, y, z - s}, {x + s, y + 2 * s, z + s}, M_WOOD, .012f);
        for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) deco({x + a * s - .05f, y, z + b * s - .05f}, {x + a * s + .05f, y + 2 * s + .012f, z + b * s + .05f}, M_WOOD, .008f);
        for (int a = -1; a <= 1; a += 2) { deco({x - s, y + s - .05f, z + a * (s + .008f) - .014f}, {x + s, y + s + .05f, z + a * (s + .008f) + .014f}, M_WOOD, .005f); deco({x + a * (s + .008f) - .014f, y + s - .05f, z - s}, {x + a * (s + .008f) + .014f, y + s + .05f, z + s}, M_WOOD, .005f); }
    };
    crate(-18.6f, 12.4f, .5f); crate(-17.4f, 12.7f, .45f); crate(-18.5f, 12.4f, .38f, 1.f); crate(5.9f, 12.6f, .55f); crate(6.2f, -12.4f, .6f);
    crate(18.6f, -12.4f, .55f); crate(17.3f, -12.6f, .45f); crate(18.5f, 1.2f, .5f); crate(-1.5f, -7.4f, .5f); crate(-.4f, -7.7f, .42f); crate(-18.8f, -8, .5f);
    // prateleiras
    auto shelf = [&](float x, float z, float hx, float hz) {
        l.boxes.push_back({{x - hx, 0, z - hz}, {x + hx, 2.1f, z + hz}, M_RUST});
        for (int i = 0; i < 4; i++) deco({x - hx, .15f + i * .62f, z - hz}, {x + hx, .18f + i * .62f, z + hz}, M_RUST, .003f);
        for (int s = 0; s < 4; s++) { float lx = x + (s & 1 ? 1 : -1) * (hx - .02f), lz = z + (s & 2 ? 1 : -1) * (hz - .02f); deco({lx - .02f, 0, lz - .02f}, {lx + .02f, 2.12f, lz + .02f}, M_RUST, .003f); }
        Rng r; r.s += (int)(x * 77 + z * 131);
        bool ax = hx > hz; float L = ax ? hx : hz;
        for (int i = 0; i < 3; i++) for (float t = -L + .2f; t < L - .15f; t += r.f(.24f, .5f)) {
            float s = r.f(.07f, .12f), y = .18f + i * .62f; V3 c{x + (ax ? t : 0), y, z + (ax ? 0 : t)};
            if (r.f() < .5f) deco(c - V3{s, 0, s}, c + V3{s, s * 2.2f, s}, r.f() < .5f ? M_WOOD : M_STEEL, .006f);
            else cyl(l.mesh, c, c + V3{0, s * 2.6f, 0}, s * .8f, r.f() < .5f ? M_RUST : M_STEEL, 14);
        }
    };
    shelf(-19.6f, 2, .35f, 2.f); shelf(-3, 13.6f, 2.2f, .35f); shelf(14, -13.6f, 1.8f, .35f); shelf(19.6f, 8, .35f, 2.f); shelf(-13, -13.6f, 2.f, .35f);
    // muretas
    add({-3.2f, 0, -4.6f}, {1.6f, 1.05f, -4.35f}, M_TILEWALL, .02f);
    add({-15.5f, 0, 8.6f}, {-11, 1.05f, 8.85f}, M_TILEWALL, .02f);
    // canos
    for (float z : {-13.7f, 13.7f}) { cyl(l.mesh, {-X, 3.7f, z}, {X, 3.7f, z}, .09f, M_RUST); cyl(l.mesh, {-X, 3.95f, z}, {X, 3.95f, z}, .055f, M_STEEL); }
    for (float x : {-19.8f, 7.7f}) cyl(l.mesh, {x, 0, 13.2f}, {x, H, 13.2f}, .08f, M_RUST);
    cyl(l.mesh, {-X, 4.05f, 4.2f}, {8, 4.05f, 4.2f}, .13f, M_RUST);
    // trilho com ganchos
    deco({-18, 3.55f, 4.95f}, {6, 3.65f, 5.05f}, M_STEEL, .004f);
    for (float x = -17; x < 6; x += 1.9f) {
        cyl(l.mesh, {x, 2.75f, 5}, {x, 3.56f, 5}, .011f, M_STEEL, 8);
        V3 p{x, 2.75f, 5};
        for (int i = 0; i < 8; i++) { float t = i / 7.f * PI * 1.25f; V3 q{x - .06f + .06f * std::cos(t), 2.75f - .075f * std::sin(t) - .02f, 5}; cyl(l.mesh, p, q, .010f, M_STEEL, 8); p = q; }
    }
    // luminárias
    auto lamp = [&](float x, float z, V3 col, float range = 13) {
        deco({x - .75f, 3.62f, z - .13f}, {x + .75f, 3.70f, z + .13f}, M_STEEL, .01f);
        deco({x - .68f, 3.585f, z - .075f}, {x + .68f, 3.62f, z + .075f}, M_LAMP, .01f);
        for (int s = -1; s <= 1; s += 2) cyl(l.mesh, {x + s * .5f, 3.7f, z}, {x + s * .5f, H, z}, .008f, M_STEEL, 8);
        l.lights.push_back({{x, 3.52f, z}, {0, -1, 0}, col, range, std::cos(1.24f), std::cos(.65f)});
    };
    V3 cold{36, 38, 36}, warm{46, 33, 19}, sick{31, 37, 26};
    lamp(-10, 1.5f, cold); lamp(-1.5f, 1.5f, cold); lamp(4.2f, 9.5f, warm); lamp(-13.5f, -10, sick); lamp(14, 7.5f, cold); lamp(13.5f, -7, warm); lamp(1, -9.5f, sick); lamp(-14, 10.6f, warm);
    clutter(l);
    l.spawns = {{-18, 0, -12}, {-9, 0, -12.5f}, {18, 0, -6}, {11, 0, -12}, {18.5f, 0, 12.5f}, {10, 0, 12.5f}, {-18.5f, 0, 6}, {3, 0, -12.5f}, {17, 0, 3.2f}, {-7, 0, 12.4f}};
}

// entulho, cacos, papeis, fiacao: tudo com geometria propria (entra tambem no ray tracing)
static void rock(Mesh& m, Rng& r, V3 c, V3 s, int mat) {
    const int A = 7, B = 5; V3 p[B][A]; M3 R = rotY(r.f(0, 6.28f)) * rotX(r.f(-.5f, .5f)); float cut = r.f(.45f, .8f);
    for (int j = 0; j < B; j++) for (int i = 0; i < A; i++) { float t = PI * j / (B - 1), a = 2 * PI * (i + (j & 1) * .5f) / A; V3 q{std::sin(t) * std::cos(a), std::cos(t), std::sin(t) * std::sin(a)}; float k = j && j < B - 1 ? r.f(.72f, 1.12f) : 1; q = q * k; for (int d = 0; d < 3; d++) q[d] = clampf(q[d], -cut, cut); if (j == 0 || j == B - 1) q = {0, j ? -cut : cut, 0}; p[j][i] = c + R * V3{q.x * s.x, q.y * s.y, q.z * s.z}; }
    for (int j = 0; j + 1 < B; j++) for (int i = 0; i < A; i++) { int n = (i + 1) % A; auto tri = [&](V3 a, V3 b, V3 d) { if (len(cross(b - a, d - a)) < 1e-9f) return; if (dot(cross(b - a, d - a), (a + b + d) / 3.f - c) < 0) std::swap(b, d); quad(m, a, b, d, d, mat); }; if (j & 1) { tri(p[j][i], p[j + 1][n], p[j + 1][i]); tri(p[j][i], p[j][n], p[j + 1][n]); } else { tri(p[j][i], p[j][n], p[j + 1][i]); tri(p[j][n], p[j + 1][n], p[j + 1][i]); } }
}
static void sheet(Mesh& m, Rng& r, V3 c, float w, float h, int mat, float curl) { // folha amassada, duas faces
    const int N = 5; V3 p[N][N]; float ya = r.f(0, 6.28f), k1 = r.f(-1, 1), k2 = r.f(-1, 1), ph = r.f(0, 6);
    for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) { float u = i / (N - 1.f) - .5f, v = j / (N - 1.f) - .5f; float y = .003f + curl * (std::fabs(u * k1 + v * k2) * .5f + .12f * std::sin(u * 9 + ph) * std::sin(v * 7 + ph) + .12f); p[j][i] = c + V3{u * w * std::cos(ya) - v * h * std::sin(ya), std::max(y, .003f), u * w * std::sin(ya) + v * h * std::cos(ya)}; }
    for (int j = 0; j + 1 < N; j++) for (int i = 0; i + 1 < N; i++) { quad(m, p[j][i], p[j + 1][i], p[j + 1][i + 1], p[j][i + 1], mat); quad(m, p[j][i], p[j][i + 1], p[j + 1][i + 1], p[j + 1][i], mat); }
}
void clutter(Level& l) {
    Rng r; r.s = 4242; Mesh& m = l.mesh; size_t nb = l.boxes.size();
    auto clear = [&](V3 p, float q) { for (size_t i = 0; i < nb; i++) { auto& b = l.boxes[i]; if (b.b.y > .02f && b.a.y < .3f && p.x > b.a.x - q && p.x < b.b.x + q && p.z > b.a.z - q && p.z < b.b.z + q) return false; } return std::fabs(p.x) < 19.9f && std::fabs(p.z) < 13.9f; };
    auto chunk = [&](V3 p, float s, int mat) { if (!clear(p, s * .5f)) return; V3 e{s * r.f(.7f, 1.3f), s * r.f(.4f, .8f), s * r.f(.7f, 1.2f)}; p.y = e.y * .45f; rock(m, r, p, e, mat); };
    // montes ao pe de paredes e colunas; pedriscos por toda parte
    std::vector<V3> pile; for (float x : {-13.f, -7.f, -1.f, 4.5f}) for (float z : {-1.5f, 6.5f}) for (int k = 0; k < 2; k++) pile.push_back({x + r.f(-.55f, .55f), 0, z + (r.f() < .5f ? -.48f : .48f)});
    for (int k = 0; k < 46; k++) { bool a = r.f() < .5f; pile.push_back(a ? V3{r.f(-19.5f, 19.5f), 0, (r.f() < .5f ? -1 : 1) * r.f(13.3f, 13.8f)} : V3{(r.f() < .5f ? -1 : 1) * r.f(19.3f, 19.8f), 0, r.f(-13.5f, 13.5f)}); }
    for (float z = -13; z < 13.5f; z += 2.6f) pile.push_back({8 + (r.f() < .5f ? -.28f : .28f), 0, z}); for (float x = -19; x < -7; x += 2.3f) pile.push_back({x, 0, -6 + (r.f() < .5f ? -.28f : .28f)});
    for (auto& c : pile) { int n = 6 + r.f() * 16; float R = r.f(.18f, .55f); for (int k = 0; k < n; k++) { float a = r.f(0, 6.28f), d = R * std::sqrt(r.f()) * 1.3f; chunk(c + V3{std::cos(a) * d, 0, std::sin(a) * d}, r.f() < .15f ? r.f(.05f, .10f) : r.f(.010f, .042f), r.f() < .72f ? M_PLASTER : M_TILEWALL); } }
    for (int k = 0; k < 1500; k++) chunk({r.f(-19.7f, 19.7f), 0, r.f(-13.7f, 13.7f)}, r.f(.004f, .017f), M_PLASTER);
    // cacos de azulejo
    for (int k = 0; k < 420; k++) { auto& c = pile[(int)(r.f() * (pile.size() - 1))]; V3 p = c + V3{r.f(-.9f, .9f), 0, r.f(-.9f, .9f)}; if (!clear(p, .04f)) continue; float s = r.f(.018f, .055f), a = r.f(0, 6.28f); V3 x{std::cos(a) * s, r.f(-.05f, .05f) * s, std::sin(a) * s}, z{-std::sin(a) * s * r.f(.5f, 1), 0, std::cos(a) * s}, y{0, .008f, 0}; p.y = .004f + std::fabs(x.y); V3 q[4] = {p - x - z, p - x * .6f + z, p + x + z * .7f, p + x * .8f - z}; quad(m, q[0] + y, q[1] + y, q[2] + y, q[3] + y, M_TILEWALL); for (int e = 0; e < 4; e++) { V3 u = q[e], v = q[(e + 1) % 4]; quad(m, u, v, v + y, u + y, M_PLASTER); } }
    // papeis e papelao
    for (int k = 0; k < 95; k++) { V3 p{r.f(-19.3f, 19.3f), 0, r.f(-13.3f, 13.3f)}; if (!clear(p, .2f)) continue; if (r.f() < .82f) sheet(m, r, p, .21f, .297f, M_PAPER, r.f(.01f, .07f)); else sheet(m, r, p, r.f(.4f, .8f), r.f(.35f, .6f), M_CARD, r.f(.01f, .05f)); }
    // eletrodutos, caixas de luz e fios caidos
    auto wire = [&](V3 a, V3 b, float sag, float rad) { V3 p = a; for (int i = 1; i <= 14; i++) { float t = i / 14.f; V3 q = a + (b - a) * t; q.y -= sag * 4 * t * (1 - t); cyl(m, p, q, rad, M_LEATHER, 6); p = q; } };
    for (float x : {-13.f, -7.f, -1.f, 4.5f}) { cyl(m, {x + .302f, 1.55f, 6.5f}, {x + .302f, 4.6f, 6.5f}, .013f, M_STEEL, 8); boxMesh(m, {x + .28f, 1.28f, 6.42f}, {x + .345f, 1.56f, 6.58f}, M_RUST, .006f); wire({x, 4.18f, -1.22f}, {x + 5.8f, 4.18f, -1.22f}, r.f(.12f, .45f), .009f); wire({x + .1f, 4.16f, 6.2f}, {x + 5.6f, 4.16f, 6.2f}, r.f(.10f, .4f), .007f); wire({x + r.f(.8f, 2.f), 4.55f, 4}, {x + r.f(1.f, 2.2f), r.f(2.7f, 3.2f), 4.1f}, -.03f, .006f); }
    for (float z = -12; z < 13; z += 4.3f) { boxMesh(m, {-20, 1.15f, z}, {-19.965f, 1.27f, z + .08f}, M_PAPER, .004f); cyl(m, {-19.985f, 1.27f, z + .04f}, {-19.985f, 4.6f, z + .04f}, .010f, M_STEEL, 8); }
    // ralos e rodape
    for (V3 c : {V3{-10, 0, 4.4f}, V3{1.6f, 0, .2f}, V3{-3.5f, 0, -9}}) for (int i = 0; i < 9; i++) boxMesh(m, {c.x - .16f, 0, c.z - .16f + i * .038f}, {c.x + .16f, .006f, c.z - .16f + i * .038f + .018f}, M_STEEL, .001f);
}

bool Level::ray(V3 o, V3 d, float tmax, float& t, V3& n, int* bi) const {
    V3 inv{1 / (std::fabs(d.x) < 1e-8f ? 1e-8f : d.x), 1 / (std::fabs(d.y) < 1e-8f ? 1e-8f : d.y), 1 / (std::fabs(d.z) < 1e-8f ? 1e-8f : d.z)};
    bool hit = false; t = tmax;
    for (size_t i = 0; i < boxes.size(); i++) {
        const Box& b = boxes[i];
        float tn = -1e9f, tf = 1e9f; int ax = 0;
        for (int a = 0; a < 3; a++) {
            float t0 = (b.a[a] - o[a]) * inv[a], t1 = (b.b[a] - o[a]) * inv[a];
            if (t0 > t1) std::swap(t0, t1);
            if (t0 > tn) { tn = t0; ax = a; }
            tf = std::min(tf, t1);
        }
        if (tn > tf || tn < 0 || tn >= t) continue;
        t = tn; hit = true; n = {}; n[ax] = d[ax] > 0 ? -1.f : 1.f;
        if (bi) *bi = i;
    }
    return hit;
}
bool Level::blocked(V3 o, V3 d, float tmax) const { float t; V3 n; return ray(o, d, tmax, t, n); }

void bakeGI(Level& l) {
    const int N = l.gx * l.gy * l.gz, RAYS = 160;
    static const V3 alb[] = {{.16f, .15f, .14f}, {.50f, .49f, .43f}, {.32f, .31f, .28f}, {.17f, .10f, .07f}, {.25f, .16f, .09f}, {.3f, .3f, .28f}, {}, {}, {}, {.32f, .33f, .34f}};
    std::vector<V3> cur(N * 6), nxt(N * 6);
    std::vector<char> bad(N);
    auto pos = [&](int i) { return l.gridMin + V3{float(i % l.gx), float(i / l.gx % l.gy) * .8f, float(i / l.gx / l.gy)}; };
    auto idx = [&](int x, int y, int z) { return (clampf(z, 0, l.gz - 1) * l.gy + clampf(y, 0, l.gy - 1)) * l.gx + clampf(x, 0, l.gx - 1); };
    for (int i = 0; i < N; i++) { V3 p = pos(i); for (auto& b : l.boxes) if (p.x > b.a.x && p.x < b.b.x && p.y > b.a.y && p.y < b.b.y && p.z > b.a.z && p.z < b.b.z) bad[i] = 1; }
    auto sample = [&](V3 p, V3 n) {
        V3 g = p + n * .5f - l.gridMin; int f = std::fabs(n.x) > .5f ? (n.x > 0 ? 0 : 1) : std::fabs(n.y) > .5f ? (n.y > 0 ? 2 : 3) : (n.z > 0 ? 4 : 5);
        return cur[(int)idx(std::lround(g.x), std::lround(g.y / .8f), std::lround(g.z)) * 6 + f];
    };
    for (int it = 0; it < 3; it++) {
        parallelFor(N, [&](int i) {
            if (bad[i]) return;
            Rng r; r.s = 12345 + i * 7919 + it * 104729;
            V3 acc[6]; float w[6] = {};
            for (int k = 0; k < RAYS; k++) {
                V3 d = r.sph(), n, L; float t; int b;
                if (l.ray(pos(i), d, 60, t, n, &b)) {
                    V3 h = pos(i) + d * t + n * .01f, E;
                    for (auto& lt : l.lights) {
                        V3 q = lt.pos - h; float D = len(q); q = q / D;
                        float c = dot(-q, lt.dir), nl = dot(n, q);
                        if (D > lt.range || c < lt.outer || nl <= 0) continue;
                        if (l.blocked(h, q, D)) continue;
                        float at = sat(1 - std::pow(D / lt.range, 4.f));
                        E += lt.color * (nl * sstep(lt.outer, lt.inner, c) * at * at / (D * D + .05f));
                    }
                    if (it) E += sample(h, n);
                    L = alb[l.boxes[b].mat] * E;
                }
                for (int f = 0; f < 6; f++) { float c = (f & 1 ? -1 : 1) * d[f / 2]; if (c > 0) { acc[f] += L * c; w[f] += c; } }
            }
            for (int f = 0; f < 6; f++) nxt[i * 6 + f] = acc[f] / std::max(w[f], 1e-4f);
        });
        cur = nxt;
    }
    // sondas dentro de paredes herdam a média das vizinhas válidas
    for (int i = 0; i < N; i++) if (bad[i]) {
        int x = i % l.gx, y = i / l.gx % l.gy, z = i / l.gx / l.gy, c = 0; V3 a[6];
        for (int dz = -1; dz <= 1; dz++) for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
            int j = idx(x + dx, y + dy, z + dz);
            if (!bad[j]) { c++; for (int f = 0; f < 6; f++) a[f] += cur[j * 6 + f]; }
        }
        if (c) for (int f = 0; f < 6; f++) cur[i * 6 + f] = a[f] / (float)c;
    }
    l.gi.assign((size_t)N * 6 * 4, 0);
    for (int f = 0; f < 6; f++) for (int i = 0; i < N; i++) { float* o = &l.gi[((size_t)f * N + i) * 4]; V3 c = cur[i * 6 + f]; o[0] = c.x; o[1] = c.y; o[2] = c.z; o[3] = 1; }
}
