// Ferimentos graves: o corpo cai, mas a pessoa ainda reage. Músculos fracos puxam as juntas da simulação física,
// por isso cada queda, arrasto e contorção sai diferente.
#include "audio.h"
#include "game.h"
void Game::dropWeapon(Body& b, V3 imp) { if (!b.weapon) return; b.weapon = false; b.attack = 0; b.aim = 0; V3 p = mulP(b.M[B_FAR] * handM(b, 1), REST[J_WRR] + V3{-.08f, -.04f, 0}); gib(p, imp * .25f + r.ball() + V3{0, 1.2f, 0}, b.type ? R_PISTOL : R_MACHETE, 1, 0); }
void Game::startDying(Body& b, float t) { b.dying = b.dying0 = t; b.dyAge = 0; b.dyMode = r.u() % 3; b.dyNext = r.f(1.8f, 4.5f); b.dySide = r.f() < .5f ? 0 : 1; b.voice = r.f(.6f, 1.4f); }
void Game::lostArm(Body& b, int side, V3 imp) { // reação à perda de um braço, conforme a pessoa
    bool armed = b.weapon; float q = r.f() - .25f * b.sty.courage; b.armH[side] = 1; b.lookO = b.p[4 + side] + V3{0, -.15f, 0}; b.lookOT = r.f(.8f, 1.8f); b.stun = r.f(.5f, .9f); b.vel += V3{imp.x, 0, imp.z} * .35f; b.lostT = 0; b.lost = 1 + side;
    if (side == 0 && armed && b.sty.courage > .78f && r.f() < .7f) { b.react = 4; b.hp = std::max(b.hp, 30.f); return; } // segue lutando com um braço só
    b.react = q < .30f ? 1 : q < .55f ? 2 : 3; if (r.f() < .7f) dropWeapon(b, imp); b.panic = true; // 1 choque e joelhos, 2 cambaleia olhando o coto e foge, 3 corre às cegas
    b.reactT = b.react == 1 ? r.f(2.5f, 5.5f) : b.react == 2 ? r.f(1.2f, 2.4f) : r.f(.3f, .6f);
}
void Game::agony(Body& b, float dt) { // um passo da física (1/120 s)
    b.dying -= dt; b.dyAge += dt; float str = sat(b.dying / b.dying0 * 1.7f) * sat((b.dyAge - .35f) / .6f); V3* p = b.p; auto has = [&](int j) { return (b.act & b.col) >> j & 1; };
    auto pull = [&](int j, V3 t, float k) { if (!has(j)) return; V3 d = t - p[j]; float l = len(d); if (l > .22f) d *= .22f / l; d *= k * str; p[j] += d; b.pp[j] += d * .62f; };
    { float w = sat(b.dying / b.dying0); if (b.dying < 1.2f && b.dying + dt >= 1.2f) { say(b, F_FIM, 1.5f); b.voice = 9; }
      if ((b.voice -= dt) < 0) { if (falando(&b)) b.voice = .3f; else { b.voice = r.f(1.1f, 3.2f) * (1.7f - .9f * w); say(b, w > .55f && r.f() < .6f ? F_GRITO : F_AGONIA, 1.f + .35f * w); } } }
    if (b.dyAge > b.dyNext) { b.dyNext = b.dyAge + r.f(1.8f, 5.f); b.dyMode = str < .35f ? 3 : r.u() % 3; b.dySide = r.u() % 2; }
    if (!has(1)) return; V3 wp; if (!b.cuts.empty()) { int id = b.cuts.back().id; wp = b.stumpP; (void)id; } else if (!b.wounds.empty()) { V4 w = b.wounds.back(); wp = mulP(b.M[B_TORSO], {w.x, w.y, w.z}); } else wp = p[1];
    float t = b.dyAge; V3 fr = b.R[B_TORSO].c[2], up{0, 1, 0}, sp = norm(p[2] - p[has(0) ? 0 : 1] + V3{0, 1e-4f, 0}); auto nz = [&](float f, float k) { return vnoise({t * f, b.seed + k, 0}) * 2 - 1; };
    if (t < 1.1f) { for (int s = 0; s < 2; s++) pull(8 + s, p[4 + s] + V3{nz(5, s), .15f + .2f * nz(4, s + 3), nz(5, s + 6)} * .5f, .012f); }
    bool legs = has(0) && b.cuts.size() && b.cuts.back().id != C_WAIST_ID; (void)legs;
    if (b.dyMode == 1 && (has(8) || has(9))) { // arrasta-se para longe do jogador
        V3 aw = p[1] - pos; aw.y = 0; aw = norm(aw + V3{1e-3f, 0, 0}); if (fr.y > -.15f) { float w = (b.dySide ? 1.f : -1.f) * 2.6f * dt * str; for (int j : {4, 5, 10, 11, 6, 7}) if (has(j)) { V3 d = cross(sp, p[j] - p[1]) * w; p[j] += d; b.pp[j] += d * .9f; } }
        else { bool grip = false; for (int s = 0; s < 2; s++) if (has(8 + s)) { float ph = t * .62f + .5f * s; ph -= std::floor(ph); V3 side = cross(up, aw) * ((dot(p[4 + s] - p[5 - s], cross(up, aw)) > 0 ? 1.f : -1.f) * .12f); if (ph < .45f) { V3 q = p[4 + s] + aw * .50f + side; q.y = .06f + .16f * std::sin(ph / .45f * PI); pull(8 + s, q, .06f); } else { grip = true; b.pp[8 + s] = p[8 + s]; } }
            if (grip) { V3 d = aw * (.36f * dt * str * (.6f + .4f * nz(1.5f, 1))); for (int j : {0, 1, 2, 3, 4, 5}) if (has(j)) { p[j] += d; b.pp[j] += d; } }
            pull(3, p[2] + aw * .10f + up * .16f, .05f); pull(2, {p[2].x, .24f, p[2].z}, .012f); for (int s = 0; s < 2; s++) if (has(14 + s) && has(12 + s)) { float k = std::sin(t * 3.9f + s * PI); pull(12 + s, p[10 + s] + aw * (.10f + .16f * k) + cross(up, aw) * ((s ? -1.f : 1.f) * .22f), .02f); } }
    } else if (b.dyMode == 2 && has(6 + b.dySide) && fr.y > -.3f) { // ergue-se num cotovelo e olha o ferimento
        int s = b.dySide; V3 e = p[4 + s]; e.y = .05f; pull(6 + s, e, .03f); V3 c = p[2]; c.y = .40f + .04f * nz(1.2f, 2); pull(2, c, .030f); pull(4 + s, {p[4 + s].x, .34f, p[4 + s].z}, .025f); pull(3, p[2] + norm(wp - p[2] + up * .3f) * .17f, .05f); pull(9 - s, wp, .05f);
    } else if (b.dyMode < 3) { // encolhe-se apertando o ferimento e rola de dor
        for (int s = 0; s < 2; s++) pull(8 + s, wp + V3{nz(3, s), nz(3, s + 2), nz(3, s + 4)} * .025f, .055f); V3 hf = b.R[B_PELVIS].c[2]; if (has(0)) { pull(2, p[0] + sp * .34f + hf * .26f, .010f); pull(3, p[0] + sp * .44f + hf * .34f, .012f); }
        for (int s = 0; s < 2; s++) if (has(12 + s)) pull(12 + s, p[10 + s] + sp * (.22f + .12f * nz(.8f, s + 9)) + hf * .30f, .014f); float w = nz(.7f, 20) * 1.5f * dt * str; for (int j : {4, 5, 10, 11}) if (has(j)) { V3 d = cross(sp, p[j] - p[1]) * w; p[j] += d; b.pp[j] += d * .85f; }
    }
    float br = std::sin(t * (5.5f - 2.5f * (1 - str))) * .00022f; if (has(1)) p[1].y += std::max(0.f, br); if (r.f() < .05f * str) { int j = 6 + r.u() % 12; if (has(j)) b.pp[j] -= r.ball() * .006f; }
}
