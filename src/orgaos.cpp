// Órgãos, costelas e coluna em alta definição: um volume de 2,4 mm usado para abrir as feridas do tronco.
#include "orgaos.h"
#include "assets.h"
static float n1(V3 p, float f) { return vnoise(p * f) - .5f; }
static V3 rx(V3 p, float a) { float c = std::cos(a), s = std::sin(a); return {p.x, c * p.y - s * p.z, s * p.y + c * p.z}; }
static V3 rz(V3 p, float a) { float c = std::cos(a), s = std::sin(a); return {c * p.x - s * p.y, s * p.x + c * p.y, p.z}; }

float oPulmao(V3 p, int l) {
    V3 q{p.x * l, p.y, p.z};
    float d = sdEll(q, {.067f, 1.335f, -.006f}, {.046f, .125f, .072f}); d = smin(d, sdEll(q, {.074f, 1.275f, -.018f}, {.045f, .078f, .070f}), .03f);
    d = smax(d, -sdEll(p, {0, 1.115f, 0}, {.135f, .122f, .105f}), .010f); // apoiado no diafragma
    if (l > 0) d = smax(d, -sdEll(p, {.020f, 1.285f, .038f}, {.050f, .062f, .046f}), .010f); // incisura do coração
    float f1 = std::fabs(p.y - 1.300f - (p.z) * .75f), f2 = l < 0 ? std::fabs(p.y - 1.325f) + (p.z < .01f) * .1f : 1.f; // fissuras entre os lobos
    d += .0045f * std::exp(-f1 * f1 * 60000) + .004f * std::exp(-f2 * f2 * 60000);
    return d + n1(p, 60) * .003f;
}
float oCoracao(V3 p) {
    V3 q = rx(rz(p - V3{.018f, 1.285f, .028f}, -.55f), .35f);
    float d = sdEll(q, {0, -.006f, 0}, {.036f, .049f, .034f}); d = smin(d, sdEll(q, {-.020f, .026f, .004f}, {.021f, .020f, .022f}), .010f); d = smin(d, sdEll(q, {.018f, .030f, -.004f}, {.019f, .017f, .020f}), .010f);
    d = smin(d, sdCap(q, {.004f, .02f, .010f}, {.012f, .058f, .004f}, .0105f), .006f); // tronco pulmonar
    float s = std::fabs(q.x - .010f + q.y * .28f); if (q.z > 0) d += .0022f * std::exp(-s * s * 90000);
    return d + n1(p, 90) * .002f;
}
float oFigado(V3 p) {
    float d = smin(sdEll(p, {-.056f, 1.165f, .004f}, {.068f, .056f, .070f}), sdEll(p, {.020f, 1.178f, .030f}, {.055f, .030f, .046f}), .03f);
    d = smax(d, -(dot(p - V3{-.04f, 1.118f, .02f}, norm(V3{-.35f, 1, -.35f}))), .010f);
    return smax(d, .0015f - std::fabs(p.x - .006f - (p.y - 1.18f) * .2f), .004f) + n1(p, 45) * .002f; // ligamento entre os lobos
}
float oEstomago(V3 p) {
    float d = sdCap(p, {.058f, 1.186f, -.006f}, {.060f, 1.140f, .020f}, .030f, .028f); d = smin(d, sdCap(p, {.060f, 1.140f, .020f}, {.012f, 1.112f, .036f}, .027f, .016f), .015f);
    return d + n1(p, 40) * .004f;
}
float oRim(V3 p, int l) { V3 q{p.x * l, p.y, p.z}; float d = sdEll(q, {.058f, 1.095f, -.056f}, {.024f, .046f, .018f}); return smax(d, -sdSphere(q, {.030f, 1.095f, -.050f}, .014f), .010f); }
float oBaco(V3 p) { return smax(sdEll(p, {.098f, 1.165f, -.040f}, {.022f, .042f, .034f}), -sdSphere(p, {.066f, 1.16f, -.025f}, .022f), .008f) + n1(p, 60) * .002f; }

static std::vector<V3> alca() { // caminho do intestino delgado: camadas em vaivém, com curvas soltas
    std::vector<V3> c; Rng r; r.s = 4242; const int NL = 9;
    for (int l = 0; l < NL; l++) { float y = 1.082f - l * .0205f, w = .072f - .018f * std::max(0, l - 6); for (int k = 0; k <= 6; k++) { float u = k / 6.f * 2 - 1; if (l & 1) u = -u; c.push_back({u * w + r.f(-.006f, .006f), y + r.f(-.007f, .007f) - .010f * std::sin(k * 2.1f + l), .040f + .024f * std::sin(k * 1.7f + l * 2.3f) + r.f(-.006f, .006f)}); } }
    std::vector<V3> o; for (size_t i = 0; i + 1 < c.size(); i++) { V3 a = c[i ? i - 1 : 0], b = c[i], d = c[i + 1], e = c[std::min(i + 2, c.size() - 1)]; for (int k = 0; k < 4; k++) { float t = k / 4.f, t2 = t * t, t3 = t2 * t; o.push_back((b * 2 + (d - a) * t + (a * 2 - b * 5 + d * 4 - e) * t2 + (b * 3 - a - d * 3 + e) * t3) * .5f); } }
    return o;
}
static float tubo(const std::vector<V3>& c, V3 p, float r, float& ao) { // distância ao tubo e posição ao longo dele
    float m = 1e9f; ao = 0; for (size_t i = 0; i + 1 < c.size(); i++) { V3 pa = p - c[i], ba = c[i + 1] - c[i]; float h = sat(dot(pa, ba) / std::max(dot(ba, ba), 1e-9f)); V3 e = pa - ba * h; float d = dot(e, e); if (d < m) { m = d; ao = i + h; } } return std::sqrt(m) - r;
}
float ossosTronco(V3 p) {
    V3 q{std::fabs(p.x), p.y, p.z}; float d = .1f;
    float cz = -.055f - .02f * std::sin((p.y - 1.0f) * 9), f = p.y * 33.f, u = std::fabs(f - std::floor(f) - .5f) * 2; // u = 1 no disco
    { V3 v{p.x, 0, p.z - cz}; float r = std::sqrt(v.x * v.x + v.z * v.z), body = std::max(r - (.0185f - .0030f * sstep(.0f, .55f, 1 - u) + .0015f * sstep(.72f, .85f, u)), std::fabs(p.y - 1.20f) - .36f); d = std::min(d, body);
      float yc = (std::floor(f) + .5f) / 33.f; if (std::fabs(yc - 1.20f) < .33f) { V3 k{0, yc, cz}; d = std::min(d, sdCap(p, k + V3{0, 0, -.018f}, k + V3{0, -.014f, -.044f}, .0052f, .0038f)); d = std::min(d, sdCap(q, k + V3{.012f, 0, -.014f}, k + V3{.036f, .002f, -.022f}, .0050f, .0036f)); } } // espinha e apófises
    if (p.y > 1.06f && p.y < 1.51f) for (int r = 0; r < 10; r++) { // costelas achatadas, com cartilagem na frente
        float y0 = 1.458f - r * .033f, t = r / 9.f, ax = .062f + .085f * std::sqrt(std::sin(sat(t * .85f + .15f) * PI * .62f)), az = ax * .64f, yy = y0 - (p.z + .05f) * .32f; if (r > 6 && p.z > .045f - (r - 7) * .03f) continue;
        float e = std::sqrt(p.x * p.x / (ax * ax) + (p.z + .004f) * (p.z + .004f) / (az * az)), rd = (e - 1) * std::min(ax, az) * 1.15f, dy = p.y - yy;
        d = std::min(d, std::sqrt(rd * rd * 3.2f + dy * dy) - .0068f + .0006f * std::sin(p.x * 90 + r));
    }
    d = std::min(d, sdBox(p, {0, 1.375f, .080f}, {.017f, .070f, .0055f}, .004f)); d = std::min(d, sdCap(q, {.012f, 1.448f, .05f}, {.165f, 1.462f, .0f}, .0072f)); d = std::min(d, sdBox(q, {.095f, 1.37f, -.083f}, {.042f, .06f, .004f}, .003f));
    float pv = std::max({std::fabs(sdEll(q, {.06f, .965f, -.012f}, {.085f, .078f, .078f})) - .006f, -p.z * .4f + (p.y - 1.02f) * .9f, p.y - 1.04f}); return std::min(d, pv);
}
void buildOrgaos(std::vector<int16_t>& o) {
    o.resize((size_t)ORG_X * ORG_Y * ORG_Z * 4); auto sb = alca(); std::vector<V3> cg{{-.092f, .955f, .012f}, {-.098f, 1.01f, .016f}, {-.096f, 1.065f, .020f}, {-.080f, 1.100f, .038f}, {-.040f, 1.094f, .062f}, {0, 1.086f, .070f}, {.045f, 1.096f, .060f}, {.084f, 1.115f, .030f}, {.100f, 1.075f, .010f}, {.100f, 1.01f, .010f}, {.090f, .955f, .010f}, {.055f, .925f, .000f}, {.010f, .915f, -.020f}};
    parallelFor(ORG_Y, [&](int y) { for (int z = 0; z < ORG_Z; z++) for (int x = 0; x < ORG_X; x++) {
        V3 p = ORG_MIN + V3{(x + .5f) / ORG_X * ORG_SIZE.x, (y + .5f) / ORG_Y * ORG_SIZE.y, (z + .5f) / ORG_Z * ORG_SIZE.z}; float d = .1f; int id = O_NADA; auto U = [&](float v, int k) { if (v < d) d = v, id = k; };
        float cav = std::min(sdEll(p, {0, 1.325f, -.002f}, {.124f, .168f, .086f}), sdEll(p, {0, 1.045f, .006f}, {.126f, .165f, .088f}));
        if (cav < .05f) {
            if (p.y > 1.12f) { U(oPulmao(p, -1), O_PULMAO); U(oPulmao(p, 1), O_PULMAO); U(oCoracao(p), O_CORACAO); }
            if (p.y > 1.06f && p.y < 1.27f) { U(oFigado(p), O_FIGADO); U(oEstomago(p), O_ESTOMAGO); U(oBaco(p), O_BACO); U(std::max(std::fabs(sdEll(p, {0, 1.110f, 0}, {.132f, .120f, .100f})) - .0026f, 1.165f - p.y), O_DIAFRAGMA); }
            if (p.y < 1.18f) { U(oRim(p, -1), O_RIM); U(oRim(p, 1), O_RIM); float t; if (p.z > -.02f && p.y < 1.13f) { float g = tubo(sb, p, .0128f, t); U(g + .0008f * std::sin(t * 9), O_DELGADO); } float g = tubo(cg, p, .0205f, t); U(g + .0036f * std::pow(std::fabs(std::sin(t * 6.5f)), 6.f), O_GROSSO);
                float ap = std::fabs(p.z - .082f + (p.y - 1.02f) * (p.y - 1.02f) * 1.6f + p.x * p.x * 1.4f) - .0030f; U(std::max({ap + .006f * sstep(.40f, .62f, vnoise(p * 34)), .985f - p.y, p.y - 1.10f, std::fabs(p.x) - .085f}), O_OMENTO); }
            U(std::min({sdCap(p, {.010f, 1.335f, .016f}, {.004f, 1.385f, -.004f}, .0110f), sdCap(p, {.004f, 1.385f, -.004f}, {.010f, 1.355f, -.034f}, .0105f), sdCap(p, {.010f, 1.355f, -.034f}, {.008f, 1.02f, -.030f}, .0092f, .0075f), sdCap(p, {.008f, 1.02f, -.030f}, {.050f, .93f, -.015f}, .0060f, .005f), sdCap(p, {.008f, 1.02f, -.030f}, {-.045f, .93f, -.015f}, .0060f, .005f)}), O_AORTA);
            U(std::min(sdCap(p, {-.016f, 1.42f, .004f}, {-.018f, 1.30f, .010f}, .0092f), sdCap(p, {-.018f, 1.22f, -.018f}, {-.016f, 1.00f, -.030f}, .0100f, .0085f)), O_VEIA);
        }
        if (p.y > 1.36f) { float an = std::sin(p.y * 900) * .0009f; U(std::min(sdCap(p, {0, 1.56f, .012f}, {0, 1.390f, .000f}, .0092f), std::min(sdCap(p, {0, 1.390f, 0}, {.036f, 1.350f, -.004f}, .0062f), sdCap(p, {0, 1.390f, 0}, {-.036f, 1.350f, -.004f}, .0062f))) + an, O_TRAQUEIA); U(sdCap(V3{std::fabs(p.x), p.y, p.z}, {.018f, 1.56f, .006f}, {.012f, 1.41f, .004f}, .0042f), O_AORTA); }
        size_t i = (((size_t)z * ORG_Y + y) * ORG_X + x) * 4; auto e = [](float v) { return (int16_t)(clampf(v / SDF_RANGE, -1, 1) * 32767); };
        o[i] = e(d); o[i + 1] = e(ossosTronco(p)); o[i + 2] = e(cav); o[i + 3] = (int16_t)(id * 1024);
    } });
}
