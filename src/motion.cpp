// Corpo vivo: nada de ciclo gravado. Os pés plantam no chão e escolhem onde pisar; quadril, coluna, cabeça e mãos
// são molas com inércia própria; tiros empurram as juntas e o corpo se recupera (ou não) a partir daí.
#include "audio.h"
#include "game.h"

template <class T> static void spr(T& x, T& v, const T& g, float w, float z, float dt) { v = (v + (g - x) * (w * w * dt)) / (1 + 2 * z * w * dt + w * w * dt * dt); x = x + v * dt; } // implícita: estável com qualquer dt
static float wrap(float a) { return std::remainder(a, 2 * PI); }
static float frac(float a) { return a - std::floor(a); }
static float ns(float a, float b) { return vnoise({a, b, b * .37f}) * 2 - 1; }
static V3 ik(V3 a, V3& t, float l1, float l2, V3 pole) {
    V3 d = t - a; float D = clampf(len(d), std::fabs(l1 - l2) + .02f, (l1 + l2) * .995f); d = norm(d); t = a + d * D;
    float x = (l1 * l1 - l2 * l2 + D * D) / (2 * D), h = std::sqrt(std::max(0.f, l1 * l1 - x * x)); V3 u = norm(pole - d * dot(pole, d)); return a + d * x + u * h;
}
struct Bone2 { int a, b; float mn; };
static const Bone2 LINK[] = {{0, 1, 0}, {1, 2, 0}, {2, 3, 0}, {2, 4, 0}, {2, 5, 0}, {4, 5, 0}, {1, 4, 0}, {1, 5, 0}, {0, 10, 0}, {0, 11, 0}, {10, 11, 0}, {1, 10, 0}, {1, 11, 0}, {4, 6, 0}, {5, 7, 0}, {6, 8, 0}, {7, 9, 0}, {10, 12, 0}, {11, 13, 0}, {12, 14, 0}, {13, 15, 0}, {0, 2, .84f}, {1, 3, .72f}};

// ---------------- poses do Blender: 48 canais por quadro (animacoes/movimentos.py)
#include "clipes.inc"
static void samp(int c, float t, float* o) {
    auto& k = CLIP[c]; float u = t / k.dur; u = k.loop ? frac(u) : sat(u); u *= k.nf - 1; int i = std::min((int)u, k.nf - 2); u -= i; const short *A = CLIPD[k.at + i], *B = CLIPD[k.at + i + 1]; for (int q = 0; q < 48; q++) o[q] = (A[q] + (B[q] - A[q]) * u) * 1e-4f;
}
static void lerp48(float* a, const float* b, float w, int i = 0, int n = 48) { for (; i < n; i++) a[i] += (b[i] - a[i]) * w; }
static M3 hrot(int s, const float* h) { float m = s ? -1.f : 1.f; V3 d = norm(V3{m * .16f, -.058f, .01f}), u{m * .34f, .94f, 0}; u = norm(u - d * dot(u, d)); M3 B{{cross(d, u), d, u}}; M3 Bt{{{B.c[0].x, B.c[1].x, B.c[2].x}, {B.c[0].y, B.c[1].y, B.c[2].y}, {B.c[0].z, B.c[1].z, B.c[2].z}}}; return B * rotY(m * h[0]) * rotZ(-m * h[2]) * rotX(-h[1]) * Bt; }
M4 Game::handM(const Body& b, int s) { M3 R = hrot(s, b.hnd[s]); V3 o = REST[J_WRL + s]; return xform(R, o - R * o); }
bool Game::play_(Body& b, int c, float rate, int pr) { if (b.ac >= 0 && b.acP > pr) return false; b.ac = c; b.acT = 0; b.acR = rate; b.acP = pr; b.acN++; return true; }
void Game::signal(Body& b, V3 d) { if (b.attack > 0 || b.lost) return; V3 q = tmul(rotY(b.yaw), norm(V3{d.x, 0, d.z})); play_(b, q.x > .35f || r.f() < .3f ? K_SINAL_FLANCO : K_SINAL_AVANCA, r.f(.85f, 1.15f), 2); }
void Game::pain(Body& b, int bone, V3 rp, int n) { // cada lugar do corpo dói de um jeito
    int s = rp.x > 0 ? 0 : 1, c; if (bone == B_HEAD) c = K_DOR_CABECA + s; else if (bone == B_PELVIS || (bone == B_TORSO && rp.y < 1.20f)) c = K_DOR_BARRIGA; else if (bone == B_TORSO) c = std::fabs(rp.x) > .075f ? K_DOR_OMBRO + s : K_DOR_PEITO; else if (bone >= B_THL) c = K_DOR_PERNA + s; else c = K_DOR_OMBRO + s;
    if (b.fatal > 0 || b.lost) return; b.attack = b.type ? b.attack : 0; play_(b, c, r.f(.85f, 1.15f) * (n > 5 ? .8f : 1.1f), 5);
}
void Game::style(Body& b) { // cada pessoa anda, segura a arma e se cansa do seu jeito
    auto& y = b.sty; y.stride = r.f(.90f, 1.12f); y.sway = r.f(.7f, 1.35f); y.hunch = r.f(0, 1); y.arms = r.f(.65f, 1.25f); y.stag = r.f(.03f, .11f) * (r.f() < .5f ? -1 : 1); y.lift = r.f(.8f, 1.25f); y.wide = r.f(.88f, 1.2f); y.toe = r.f(.05f, .26f); y.guard = r.u() % 3; y.walk = r.u() % 4; y.run = r.u() % 3; y.oneHand = r.f() < .25f; y.courage = r.f(.35f, 1.f); y.skill = r.f(.2f, 1.f); y.side = r.f() < .5f ? -1 : 1; b.morale = y.courage;
}
void Game::flinch(Body& b, int bone, V3 d, float k) {
    auto& B = BONES[bone]; b.offV[B.a] += d * (1.1f * k); b.offV[B.b] += d * (2.3f * k); b.tone = std::max(.12f, b.tone - .13f * k);
    if (bone == B_TORSO) { int s = tmul(b.R[B_TORSO], d).x * (r.f() - .5f) > 0; b.offV[4 + s] += d * (2.6f * k); b.offV[3] -= d * (.7f * k); b.gutH = std::min(1.f, b.gutH + .10f * k); }
    if (bone == B_PELVIS) b.gutH = std::min(1.f, b.gutH + .14f * k); if (bone == B_HEAD) b.offV[3] += d * (3.f * k);
    for (int s = 0; s < 2; s++) { if (bone == B_UAL + s || bone == B_FAL + s) b.armH[s] = std::min(1.f, b.armH[s] + .38f * k); if (bone == B_THL + s || bone == B_SHL + s || bone == B_FTL + s) { b.limp[s] = std::min(1.f, b.limp[s] + .40f * k); b.pelYV -= .5f * k; } }
}

void Game::animate(Body& b, float dt) {
    auto& y = b.sty; float sd0 = b.seed; V3 hv{b.vel.x, 0, b.vel.z}; float sp = len(hv), run = sstep(1.7f, 4.1f, sp);
    if (!b.mot) { style(b); b.hip = b.yaw; b.pv = hv; b.pelY = .945f; b.look = b.pos + rotY(b.yaw) * V3{0, 1.6f, 4}; for (int s = 0; s < 2; s++) { b.ft[s].a = b.pos + rotY(b.yaw) * V3{(s ? -1 : 1) * .105f, REST[J_ANL].y, s ? -y.stag : y.stag}; b.ft[s].yaw = b.yaw; } b.gait = r.f(); }
    dt = std::max(dt, 1e-4f); V3 ac = (hv - b.pv) / dt; float al_ = len(ac); if (al_ > 14) ac *= 14 / al_; b.pv = hv; b.acc += (ac - b.acc) * (1 - std::exp(-dt * 10));
    b.tone += (1 - b.tone) * (1 - std::exp(-dt * 1.7f)); spr(b.crouch, b.crouchV, b.duck > 0 ? std::max(b.crouchT, .75f) : b.crouchT, b.duck > 0 ? 11.f : 6.5f, .8f, dt); spr(b.kneel, b.kneelV, b.kneelT, b.fatal > 0 ? 7.f : 5.f, .75f, dt); b.duck -= dt; float kn = sat(b.kneel);
    b.leanV += (b.lean * -70.f - b.leanV * 9.f) * dt; b.lean += b.leanV * dt; float ll = len(b.lean); if (ll > .7f) b.lean *= .7f / ll;

    // quadril acompanha a direção do passo; o tronco continua voltado para o alvo
    float ty = b.yaw; if (sp > .35f) { float d = wrap(std::atan2(hv.x, hv.z) - b.yaw); if (std::fabs(d) > 1.95f) d = wrap(d + PI); ty = b.yaw + clampf(d, -1.05f, 1.05f) * .85f; }
    b.hip += wrap(ty - b.hip) * (1 - std::exp(-dt * 6.5f)); b.hip = b.yaw + clampf(wrap(b.hip - b.yaw), -1.05f, 1.05f); M3 Hy = rotY(b.hip); V3 fw = Hy.c[2], rt = Hy.c[0];

    // ---------------- escolhe a animação de corpo inteiro (feitas no Blender) e passa de uma para outra sem corte
    M3 By = rotY(b.yaw); float O_[48], X[48]; bool mv = sp > .22f, armed = b.weapon, gun = armed && b.type == 1, fight = armed && b.type == 0 && !b.panic; float fwd = dot(hv, By.c[2]) / std::max(sp, .3f), swc = mixf(.39f, .61f, run), gp = b.gait; (void)swc; int key; float lkw = 1, lm = std::max(b.limp[0], b.limp[1]); bool knl = b.kneelT > .5f;
    auto walkC = [&] { return lm > .28f ? (int)K_MANCA : b.crouchT > .12f ? (int)K_ESPREITA : fwd < -.3f ? (int)K_RECUA : K_ANDA_SOLTO + y.walk; };
    if (knl) { key = b.lost ? K_JOELHOS_CHOQUE + (b.lost == 2) : K_JOELHOS_BARRIGA; samp(key, b.idT * y.stride, O_); O_[1] = -.05f; lkw = b.lost ? .7f : .25f; }
    else if (b.panic && b.lost) { bool rn = b.react == 3 || (b.react == 2 && b.reactT <= 0); key = (rn ? K_COTO_CORRE : K_COTO_CAMBALEIA) + (b.lost == 2); samp(key, rn ? gp : b.idT * y.stride, O_); lkw = .6f; O_[1] *= .5f; }
    else if (b.panic) { key = K_CORRE_PANICO; samp(key, gp, O_); lkw = .5f; }
    else if (mv) {
        int w = walkC(), rr = gun ? K_CORRE_ARMA : y.run == 0 ? K_CORRE_ARMA : K_CORRE; key = w * 100 + (run > .02f) * rr; samp(w, w == K_MANCA && b.limp[1] > b.limp[0] ? gp + .5f : gp, O_); if (w == K_MANCA && b.limp[1] > b.limp[0]) { for (int i = 0; i < 18; i++) std::swap(O_[12 + i], O_[30 + i]); for (int i : {0, 4, 5, 7, 8, 10, 11}) O_[i] = -O_[i]; }
        if (run > .02f) { samp(rr, gp, X); lerp48(O_, X, run); }
    } else { // parado: troca de postura de tempos em tempos
        if ((b.idN -= dt) < 0) { b.idN = r.f(4, 10); b.idle = r.u() % 3; } bool tense = time - knowT < 5; key = tense ? K_PARADO_INQUIETO : K_PARADO_TROCA_PESO + b.idle; samp(key, b.idT * y.stride, O_);
    }
    if (!mv) b.idT += dt; else b.idT += dt * .5f;
    if (!b.panic && !knl) {
        if (fight && b.guard > .01f) { int g = K_GUARDA_BAIXA + y.guard; samp(g, b.idT * 1.1f * y.stride, X); float w = b.guard * (1 - .55f * run); if (mv) { lerp48(O_, X, w * .35f, 0, 6); lerp48(O_, X, w * .65f, 6, 12); float rk = std::min(1.f, run * 1.7f); lerp48(O_, X, b.guard * .82f * (1 - .97f * rk), 12, 30); lerp48(O_, X, b.guard * .82f * (1 - .80f * rk), 30, 48); } else lerp48(O_, X, w); }
        if (gun) { float w = 1 - .75f * run; samp(K_PISTOLA_BAIXA, b.idT * y.stride, X); if (y.oneHand) for (int i = 12; i < 24; i++) X[i] = O_[i]; lerp48(O_, X, mv ? w * .5f : w, 6, 12); lerp48(O_, X, w, 12, 48); if (!mv) lerp48(O_, X, w, 0, 6);
            if (b.crouchT > .5f && !mv) { samp(K_COBERTA, b.idT, X); X[1] += .29f; lerp48(O_, X, 1); key += 7000; }
            if (b.aim > .01f) { samp(y.oneHand ? K_PISTOLA_UMA_MAO : K_PISTOLA_MIRA, b.idT, X); lerp48(O_, X, b.aim * (mv ? .3f : .9f), 0, 6); lerp48(O_, X, b.aim, 6, 48); } }
    }
    // ação por cima: golpe, dor, esquiva, recarga, gesto
    if (fight && b.attack > 0) { if (b.ac < K_GOLPE_ALTO || b.ac > K_EMPURRAO) { play_(b, K_GOLPE_ALTO + b.atk % 7, 0, 4); } b.acT = b.attack; }
    else if (b.ac >= K_GOLPE_ALTO && b.ac <= K_EMPURRAO) { b.ac = -1; b.acN++; }
    if (b.duck > 0 && b.ac != K_ENCOLHE && !b.lost) play_(b, K_ENCOLHE, r.f(.9f, 1.2f), 3);
    if (b.dodge > 0 && b.ac != K_ESQUIVA && b.ac != K_ESQUIVA_E) play_(b, dot(b.dodgeD, By.c[0]) > 0 ? K_ESQUIVA : K_ESQUIVA_E, r.f(1.1f, 1.4f), 3);
    if (gun && b.relT > 0) { if (b.ac != K_PISTOLA_RECARGA) play_(b, K_PISTOLA_RECARGA, 0, 3); if (b.ac == K_PISTOLA_RECARGA) b.acT = 2 - b.relT; } else if (b.ac == K_PISTOLA_RECARGA) { b.ac = -1; b.acN++; }
    if (b.ac < 0 && (b.gWait -= dt) < 0) { b.gWait = r.f(3, 11); if (!b.panic && !knl && b.fatal <= 0 && sp < 3 && !b.lost && b.stun <= 0 && b.aim < .2f) { if (b.guard < .3f) { int k = r.u() % 6; if (k == 5 && !armed) k = 0; play_(b, K_ENXUGA_ROSTO + k, r.f(.85f, 1.2f), 1); } else if (b.st == A_HOLD && fight) play_(b, K_CHAMA_BRIGA, r.f(.9f, 1.2f), 1); } }
    if (b.ac >= 0 && (b.lost && b.panic)) { b.ac = -1; b.acN++; } if (b.ac >= 0 && b.acP == 1 && (b.guard > .5f && b.ac != K_CHAMA_BRIGA)) { b.ac = -1; b.acN++; }
    if (b.ac >= 0) {
        b.acT += dt * b.acR; float D_ = CLIP[b.ac].dur; if (b.acT >= D_ && b.acR > 0) { b.ac = -1; b.acN++; } else {
            samp(b.ac, b.acT, X); bool ges = b.acP <= 2; float lo = mv ? (ges ? .0f : .35f) : 1; if (b.ac == K_ENCOLHE) X[1] *= .45f; lerp48(O_, X, lo, 0, 6); lerp48(O_, X, ges && mv ? .6f : 1, 6, 12); lerp48(O_, X, 1, 9, 12);
            bool rt_ = !ges || b.ac == K_GIRA_OMBROS || b.ac == K_CONFERE_ARMA || b.ac == K_CHAMA_BRIGA; lerp48(O_, X, 1, 12, 24); lerp48(O_, X, mv ? 0 : 1, 24, 30); if (rt_) { lerp48(O_, X, 1, 30, 42); lerp48(O_, X, mv ? 0 : 1, 42, 48); } lkw = b.acP == 5 ? .30f : ges ? .45f : b.ac == K_ENCOLHE ? .2f : 1; }
    }
    if ((b.recT += dt) < .42f && gun) { float Y0[48]; samp(K_PISTOLA_COICE, 0, Y0); samp(K_PISTOLA_COICE, b.recT, X); for (int i = 6; i < 48; i++) if (!(y.oneHand && i >= 12 && i < 30)) O_[i] += (X[i] - Y0[i]) * (y.oneHand ? 1.3f : 1); }
    for (int s = 0; s < 2; s++) { float* h = O_ + 12 + 18 * s; if (s == 1 && armed) h[11] = std::max(h[11], .97f); if (s == 1 && !armed && !b.panic) h[11] *= .45f; h[4] *= mv ? mixf(1, y.arms, .7f) : 1; } O_[0] *= y.sway; O_[5] *= mixf(1, y.sway, .6f);
    // inércia: a diferença para a pose nova some aos poucos, com a velocidade que o corpo já tinha
    key = key * 1000 + b.acN % 1000; if (!b.mot) { for (int i = 0; i < 48; i++) b.po[i] = O_[i], b.of[i] = b.ofv[i] = b.pv_[i] = 0; b.key = key; }
    if (key != b.key) { b.key = key; b.ow = b.ac < 0 ? 8.5f : b.acP == 5 ? 34.f : b.acP == 4 ? 20.f : b.acP == 3 ? 17.f : 9.f; for (int i = 0; i < 48; i++) { b.of[i] = b.po[i] - O_[i]; b.ofv[i] = clampf(b.pv_[i], -6, 6) * .6f; } }
    for (int i = 0; i < 48; i++) { float w = b.ow; b.ofv[i] = (b.ofv[i] - b.of[i] * (w * w * dt)) / (1 + 2 * w * dt + w * w * dt * dt); b.of[i] += b.ofv[i] * dt; O_[i] += b.of[i]; b.pv_[i] = (O_[i] - b.po[i]) / dt; b.po[i] = O_[i]; }

    // ---------------- pés
    float f = (.60f + .285f * sp) * (2 - y.stride) * (1 + .05f * ns(time * .8f, sd0)), sw = mixf(.39f, .61f, run); bool mov = sp > .22f; float AH = REST[J_ANL].y;
    if (mov && !b.mov) { float d0 = dot(b.ft[0].a - b.pos, hv), d1 = dot(b.ft[1].a - b.pos, hv); if (!b.ft[0].swing && !b.ft[1].swing) { b.gait = d0 < d1 ? 0 : .5f; b.ft[0].done = b.ft[1].done = false; } } b.mov = mov;
    if (mov) { float k = 1; for (int s = 0; s < 2; s++) if (b.limp[s] > .05f) k *= b.ft[s].swing ? 1 - .22f * b.limp[s] : b.ft[1 - s].swing ? 1 + .75f * b.limp[s] : 1; b.gait = frac(b.gait + f * k * dt); }
    float st = (1 - sw) / std::max(f, .3f);
    for (int s = 0; s < 2; s++) {
        Foot& F = b.ft[s]; Foot& O = b.ft[1 - s]; float sd = s ? -1.f : 1.f, ph = frac(b.gait + .5f * s), wd = (mov ? mixf(.088f, .045f, run) : .108f + .05f * b.crouch) * y.wide;
        const float* fc = O_ + 12 + 18 * s; V3 home = mov ? b.pos + rt * (sd * wd) : b.pos + By * V3{sd * (.098f + fc[12]) * y.wide, 0, fc[13]}; float hy = mov ? b.hip + sd * .05f : b.yaw + sd * fc[16];
        if (!F.swing) { F.down += dt; bool go = false;
            if (mov) { if (ph >= sw) F.done = false; go = ph < sw && !F.done && ph < sw * .8f; if (len(V3{F.a.x - b.pos.x, 0, F.a.z - b.pos.z}) > .72f && O.down > .04f) go = true; if (go) F.dur = std::clamp(sw / f * (1 - ph / sw * .6f), .20f, .55f); }
            else { V3 e = F.a - home; e.y = 0; float L = len(e), ya = std::fabs(wrap(F.yaw - hy)); go = !O.swing && O.down > .10f && F.down > .15f && (L > .15f || ya > .55f || (L > .06f && F.down > 1.2f + 2 * frac(sd0 * 3.3f))) ; if (go) F.dur = r.f(.30f, .42f) - std::min(.12f, L * .2f); }
            if (go) { F.swing = true; F.t = 0; F.from = F.cur; F.fp = F.pitch; F.fy = F.yaw; F.jit = V3{r.f(-.02f, .02f), 0, r.f(-.035f, .035f)} * y.sway + V3{b.stun > 0 ? r.f(-.12f, .12f) : 0, 0, b.stun > 0 ? r.f(-.1f, .1f) : 0}; } }
        if (F.swing) {
            F.t += dt / F.dur; float t = sat(F.t); V3 lead = hv * ((1 - t) * F.dur + (mov ? st * mixf(.50f, .36f, run) : 0)); float l = len(lead); if (l > .95f) lead *= .95f / l; V3 to = home + lead + Hy * F.jit; to.y = AH;
            float e = mixf(t, .5f - .5f * std::cos(PI * t), .75f); F.cur = mix(F.from, to, e); F.cur.y = mixf(F.from.y, AH, e) + std::sin(PI * std::pow(t, .78f)) * (mov ? mixf(.050f, .19f, run) : .045f) * y.lift * (1 - .55f * b.limp[s]);
            F.yaw = F.fy + wrap(hy - F.fy) * e; float tp = mov ? mixf(.42f, .95f, run) : .18f; F.pitch = t < .38f ? mixf(F.fp, tp, sstep(0, .38f, t)) : mixf(tp, mov ? -.26f * (1 - .6f * run) : -.04f, sstep(.38f, .95f, t));
            if (F.t >= 1) { F.swing = false; F.done = true; F.down = 0; F.a = to; F.cur = to; F.lp = F.pitch; pisa(to, mov ? sp : .5f, b.limp[s]); if (sp > 2.4f) { b.pelYV -= .10f; b.off[3].y -= .002f; } }
        }
    }
    // ---------------- quadril: vai para cima da perna de apoio
    float w0 = b.ft[0].swing ? 0 : sat(b.ft[0].down / .10f) + .01f, w1 = b.ft[1].swing ? 0 : sat(b.ft[1].down / .10f) + .01f, ws = w0 + w1; V3 sup = ws > .005f ? (b.ft[0].cur * w0 + b.ft[1].cur * w1) / ws - b.pos : V3{};
    M3 Fr = mov ? Hy : By; V3 go = Fr * V3{O_[0], 0, O_[2] * (mov ? .5f : 1)} + rt * (dot(sup, rt) * (mov ? .22f : .8f)) + fw * (mov ? 0 : dot(sup, fw) * .8f) - fw * (.10f * b.crouch);
    spr(b.pelO, b.pelOV, go, 15, .8f, dt); float limpD = (b.limp[0] * (b.ft[1].swing ? 1 : .3f) + b.limp[1] * (b.ft[0].swing ? 1 : .3f)) * .035f;
    float hy_ = .982f - .010f * y.hunch + O_[1] - .28f * b.crouch - limpD - .04f * b.gutH - .05f * (1 - b.tone);
    for (int s = 0; s < 2; s++) if (!b.ft[s].swing) { V3 h = b.pos + b.pelO + rt * ((s ? -1 : 1) * .09f) - b.ft[s].cur; float hh = h.x * h.x + h.z * h.z; hy_ = std::min(hy_, std::sqrt(std::max(.2f, .835f * .835f - hh)) + AH + .05f + (mov ? .05f : 0) + (REST[0].y - REST[J_HIPL].y)); }
    hy_ = mixf(hy_, .50f + REST[0].y - REST[J_HIPL].y, kn); spr(b.pelY, b.pelYV, hy_, 24, .75f, dt);
    V3 pg{.26f * b.crouch + .06f * b.gutH, 0, 0}; spr(b.pelR, b.pelRV, pg, 13, .7f, dt);
    M3 P = Hy * rotY(b.pelR.y + O_[4]) * rotZ(O_[5]) * rotX(b.pelR.x + O_[3]);

    // ---------------- tronco: a pose do Blender mais o que a física e o cansaço acrescentam
    float sa = b.attack, aF = dot(b.acc, By.c[2]), aS = dot(b.acc, By.c[0]), br = std::sin(time * (1.3f + 1.6f * b.exert) + sd0) * (.010f + .022f * b.exert); b.exert += ((sp > 2.5f ? 1.f : 0.f) - b.exert) * (1 - std::exp(-dt * (sp > 2.5f ? .5f : .18f)));
    V3 sg{-.02f + .09f * y.hunch + (gun ? .10f : .26f) * b.crouch + .20f * b.gutH + clampf(aF * .020f, -.14f, .20f) + br + .014f * ns(time * .5f, sd0 + 7), .035f * ns(time * .33f, sd0) * (1 - run), -clampf(aS * .018f, -.16f, .16f) + .02f * ns(time * .27f, sd0 + 5) + b.leanS + kn * .05f * ns(time * .7f, sd0 + 21)};
    spr(b.spn, b.spnV, sg, 9.5f, .6f, dt);
    M3 Ln = ll > 1e-3f ? axisAngle(norm(cross({0, 1, 0}, b.lean)), std::min(ll, .7f)) : M3{}; float ya = b.yaw + b.spn.y + O_[7]; M3 Bt = rotY(ya), T = Ln * Bt * rotZ(b.spn.z + O_[8]) * rotX(b.spn.x + O_[6]); b.RT = T;
    V3* p = b.p; for (int i = 0; i < J_N; i++) b.pp[i] = p[i]; b.jdt = dt;
    p[0] = b.pos + V3{b.pelO.x, b.pelY, b.pelO.z}; auto T_ = [&](int j, int from, const M3& m) { p[j] = p[from] + m * (REST[j] - REST[from]); };
    M3 Mid; for (int c = 0; c < 3; c++) Mid.c[c] = (P.c[c] + T.c[c]) * .5f; Mid = ortho(Mid); T_(1, 0, Mid); T_(2, 1, T); T_(4, 1, T); T_(5, 1, T); T_(10, 0, P); T_(11, 0, P);
    V3 SR[2] = {p[4], p[5]}; for (int s = 0; s < 2; s++) { b.clv[s] = T * V3{0, O_[12 + 18 * s] + br * .35f, O_[13 + 18 * s]}; p[4 + s] += b.clv[s]; }

    // ---------------- cabeça: os olhos e o pescoço chegam antes do corpo
    V3 lt = b.lookT + V3{ns(time * .7f, sd0) * .10f, ns(time * .6f, sd0 + 2) * .07f, 0} - p[3]; float hyT = clampf(wrap(std::atan2(lt.x, lt.z) - b.yaw), -1.15f, 1.15f), hpT = clampf(-std::atan2(lt.y, std::sqrt(lt.x * lt.x + lt.z * lt.z)), -.55f, .65f);
    V3 hg{hpT * lkw, hyT * lkw, -hyT * .14f}; spr(b.hd, b.hdV, hg, 11, .78f, dt); M3 HR = Bt * rotY(clampf(b.hd.y + O_[10] - b.spn.y, -1.2f, 1.2f)) * rotZ(b.hd.z + (O_[8] + O_[11]) + b.spn.z * .4f) * rotX(clampf(b.hd.x + O_[6] + O_[9], -.8f, .95f)); b.HR = HR; M3 N; for (int c = 0; c < 3; c++) N.c[c] = HR.c[c] * .45f + T.c[c] * .55f; T_(3, 2, ortho(N));

    // ---------------- pernas
    for (int s = 0; s < 2; s++) {
        Foot& F = b.ft[s]; float sd = s ? -1.f : 1.f; V3 tv = REST[16 + s] - REST[14 + s]; M3 Fy = rotY(F.yaw); V3 an;
        if (F.swing) an = F.cur; else {
            float u = mov ? sat((frac(b.gait + .5f * s) - sw) / (1 - sw)) : 0, h = sstep(.50f, 1.f, u) * (.34f + .30f * run) + (mov ? 0 : std::max(0.f, O_[12 + 18 * s + 15]) + .20f * b.crouch * (O_[25] < O_[43] ? s == 0 : s == 1));
            V3 toe = F.a + Fy * tv; for (int k = 0; k < 8; k++) { an = toe - Fy * (rotX(h) * tv); if (len(an - p[10 + s]) < .826f) break; h += .13f; } if (F.down < .10f && F.lp < 0) { h = std::max(h, 0.f); if (h < .02f) h = F.lp * (1 - F.down / .10f); if (h < 0) an = F.a; }
            F.pitch = h; F.cur = an;
        }
        if (kn > .01f) { V3 k = p[10 + s] - fw * .40f + rt * (sd * .05f); k.y = .095f; an = mix(an, k, sstep(0, .85f, kn)); F.pitch = mixf(F.pitch, 1.75f, kn); }
        V3 t = an; p[12 + s] = ik(p[10 + s], t, .4301f, .4062f, rotY(b.hip * .5f + b.hip * .5f + wrap(F.yaw - b.hip) * .6f) * V3{sd * (.10f + .22f * b.crouch), 0, 1}); p[14 + s] = t; p[16 + s] = t + Fy * (rotX(F.pitch) * tv);
    }
    // ---------------- braços: mão, cotovelo, punho e dedos da animação; mira, ferida e braço morto por cima
    V3 ad = norm(b.lookT - V3{0, .25f, 0} - p[5]), WT[2]; float aw = gun && b.relT <= 0 ? b.aim : 0; for (int s = 0; s < 2; s++) WT[s] = SR[s] + T * V3{(s ? -1.f : 1.f) * O_[14 + 18 * s], O_[15 + 18 * s], O_[16 + 18 * s]};
    if (aw > .01f) { V3 g = p[5] + ad * .50f + rotY(b.yaw) * V3{y.oneHand ? .03f : .13f, .015f, 0} + V3{0, b.attack * .05f, 0}, d = (g - WT[1]) * aw; WT[1] += d; if (!y.oneHand) WT[0] += d; }
    float wo[4] = {!b.panic && sa <= 0 && b.armH[1] > .3f && !b.lost ? .95f : 0, !b.panic && !knl && sa <= 0 && b.gutH > .25f && (b.type == 0 || y.oneHand) && !b.lost ? sat(b.gutH * 2) : 0, b.armH[0] * (sa > 0 ? .3f : .85f), b.armH[1] * (sa > 0 ? .3f : .85f)}; for (int i = 0; i < 4; i++) b.ov[i] += (wo[i] - b.ov[i]) * (1 - std::exp(-dt * 6));
    if (b.panic && b.lost) b.ov[2] = b.ov[3] = 0;
    for (int s = 0; s < 2; s++) {
        float sd = s ? -1.f : 1.f; const float* h = O_ + 12 + 18 * s; V3 SH = p[4 + s], t = WT[s] + V3{ns(time * .31f, sd0 + s * 11), ns(time * .27f, sd0 + s * 5) * .5f, ns(time * .36f, sd0 + s * 7)} * .010f, pole{sd * h[5], h[6], h[7]}; float* H = b.hnd[s]; for (int i = 0; i < 4; i++) b.ph[s][i] = H[i], H[i] = h[8 + i];
        if (s == 0 && b.ov[1] > .01f) { t = mix(t, p[0] + T * V3{.03f, .19f, .16f}, b.ov[1]); pole = mix(pole, {.9f, -.4f, -.3f}, b.ov[1]); H[0] = mixf(H[0], .6f, b.ov[1]); }
        if (b.ov[2 + s] > .01f) { t = mix(t, SR[s] + Bt * V3{sd * .07f, -.525f, .03f - .04f * O_[4] * sd}, b.ov[2 + s]); pole = mix(pole, {sd * .3f, -.2f, -1}, b.ov[2 + s]); if (!(s && armed)) H[3] = mixf(H[3], .15f, b.ov[2 + s]); H[1] = mixf(H[1], .30f, b.ov[2 + s]); }
        if (s == 0 && b.ov[0] > .01f) { t = mix(t, mix(p[5], p[7], .6f) + T * V3{.06f, 0, .07f}, b.ov[0]); pole = mix(pole, {.8f, -.9f, .1f}, b.ov[0]); H[3] = mixf(H[3], .6f, b.ov[0]); }
        // a mão não atravessa a barriga
        { V3 q = tmul(T, t - p[1]); float ex = q.x / .20f, ez = q.z / .155f, d = std::sqrt(ex * ex + ez * ez); if (q.y > -.32f && q.y < .24f && d < 1 && d > 1e-3f) { q.x /= mixf(1, d, .8f); q.z /= d; t = p[1] + T * q; } }
        p[6 + s] = ik(SH, t, .2899f, .2602f, T * pole); p[8 + s] = t;
        if (s == 1 && aw > .01f) { // o punho alinha o cano com o alvo
            V3 r1 = norm(REST[7] - REST[5]), r2 = norm(REST[9] - REST[7]); M3 ua = arc(norm(T * r1), norm(p[7] - p[5])) * T, fa = arc(norm(ua * r2), norm(p[9] - p[7])) * ua; V3 d = norm(V3{-.16f, -.058f, .01f}), u{-.34f, .94f, 0}; u = norm(u - d * dot(u, d)); M3 F = fa * M3{{cross(d, u), d, u}};
            V3 U = tmul(F, V3{0, 1, 0}); float ro = clampf(std::atan2(U.z, -U.x), -1.5f, 1.5f); V3 a = tmul(rotY(ro), tmul(F, norm(mix(ad, V3{ad.x, ad.y + .9f, ad.z}, std::max(0.f, .22f - b.recT) * 2.2f)))); float fx = clampf(-std::asin(clampf(a.z, -1, 1)), -1.f, 1.f), dv = clampf(-std::atan2(a.x, a.y), -.8f, .8f); H[0] = mixf(H[0], -ro, aw); H[1] = mixf(H[1], fx, aw); H[2] = mixf(H[2], dv, aw); }
    }
    // ---------------- impacto e inércia por junta, depois os ossos voltam ao comprimento certo
    static const float H[J_N] = {.1f, .35f, .5f, .9f, .45f, .45f, .5f, .5f, .6f, .6f, .1f, .1f, 0, 0, 0, 0, 0, 0}; float K = mixf(26, 150, b.tone * b.tone), C = 2 * .42f * std::sqrt(K);
    float RL[sizeof LINK / sizeof *LINK]; { int q = 0; for (auto& c : LINK) { RL[q++] = c.mn == 0 && (c.b == 4 || c.b == 5) ? len(p[c.a] - p[c.b]) : len(REST[c.a] - REST[c.b]); } }
    for (int j = 0; j < 14; j++) { V3& o = b.off[j]; V3& v = b.offV[j]; v += b.acc * (-.16f * H[j] * dt * 10); v = (v - o * (K * dt)) / (1 + C * dt + K * dt * dt); o += v * dt; float l = len(o), mx = j >= 12 ? .10f : .26f; if (l > mx) { o *= mx / l; v *= .6f; } p[j] += o; }
    auto im = [](int j) { return j >= 14 ? 0.f : j >= 10 && j < 12 ? .8f : 1.f; };
    for (int it = 0; it < 7; it++) for (size_t q_ = 0; q_ < sizeof LINK / sizeof *LINK; q_++) { auto& c = LINK[q_]; float rl = RL[q_], wa = im(c.a), wb = im(c.b); V3 d = p[c.b] - p[c.a]; float l = len(d) + 1e-6f; if (c.mn > 0) { rl *= c.mn; if (l > rl) continue; } V3 q = d * ((l - rl) / l / (wa + wb)); p[c.a] += q * wa; p[c.b] -= q * wb; }
    if (!b.mot) { b.mot = true; for (int i = 0; i < J_N; i++) b.pp[i] = p[i]; }
}
