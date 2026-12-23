// Inimigos como grupo: partilham o que veem, dividem funções (quem avança, quem flanqueia, quem cobre),
// usam cobertura, têm medo, hesitam e aproveitam a hora em que o jogador recarrega.
#include "audio.h"
#include "game.h"
#include <queue>
static float wrap(float a) { return std::remainder(a, 2 * PI); }

int Game::gcell(V3 p) const { int x = clampf(std::lround((p.x + 20.25f) * 2), 0, fx - 1), z = clampf(std::lround((p.z + 14.25f) * 2), 0, fz - 1); return z * fx + x; }
V3 Game::gpos(int c) const { return {-20.25f + (c % fx) * .5f, 0, -14.25f + (c / fx) * .5f}; }
int Game::gfree(V3 p) const { return gnear(p, true); }
// célula livre mais perto do ponto, de preferência do mesmo lado da parede; fl = só as que têm caminho até o jogador
int Game::gnear(V3 p, bool fl) const {
    int c = gcell(p); if (!solid[c] && (!fl || flow[c] >= 0)) return c; int X = c % fx, Z = c / fx, any = -1; V3 e{p.x, 1.2f, p.z};
    for (int k = 1; k < 7; k++) { int best = -1; float bd = 1e9f; for (int z = -k; z <= k; z++) for (int x = -k; x <= k; x++) { if (std::max(std::abs(x), std::abs(z)) != k || X + x < 0 || Z + z < 0 || X + x >= fx || Z + z >= fz) continue; int q = (Z + z) * fx + X + x; if (solid[q] || (fl && flow[q] < 0)) continue; V3 t = gpos(q) - V3{p.x, 0, p.z}; float d = len(t); if (d >= bd) continue; if (any < 0) any = q; if (d > .01f && L->blocked(e, t / d, d)) continue; bd = d, best = q; } if (best >= 0) return best; }
    return any;
}
bool Game::gline(V3 a, V3 b) const { a.y = b.y = 0; V3 d = b - a; float l = len(d); int n = l / .2f + 1; for (int i = 0; i <= n; i++) if (solid[gcell(a + d * (i / (float)n))]) return false; return true; }
// o que o jogador enxerga, célula a célula: bit 1 em pé, bit 2 agachado
void Game::updateVis() {
    if (vis.size() != solid.size()) vis.assign(solid.size(), 3); V3 e = pos + V3{0, eyeY, 0};
    for (int k = 0; k < 420; k++) { visC = (visC + 1) % (int)vis.size(); if (solid[visC]) continue; V3 q = gpos(visC); int v = 0; for (int h = 0; h < 2; h++) { V3 d = q + V3{0, h ? .75f : 1.5f, 0} - e; float l = len(d); if (l < .4f || !L->blocked(e, d / l, l)) v |= 1 << h; } vis[visC] = v; }
}
bool Game::findPath(V3 a, V3 g, float danger, std::vector<V3>& out) const {
    out.clear(); int s = gfree(a), t = gfree(g); if (s < 0 || t < 0) return false; static std::vector<float> G; static std::vector<int> F; G.assign(solid.size(), 1e9f); F.assign(solid.size(), -1);
    auto H = [&](int c) { float x = std::abs(c % fx - t % fx), z = std::abs(c / fx - t / fx); return std::max(x, z) + .41f * std::min(x, z); };
    std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<>> q; G[s] = 0; q.push({H(s), s});
    while (!q.empty()) { auto [f, c] = q.top(); q.pop(); if (c == t) break; if (f > G[c] + H(c) + .01f) continue; int x = c % fx, z = c / fx;
        for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { int X = x + dx, Z = z + dz; if ((!dx && !dz) || X < 0 || Z < 0 || X >= fx || Z >= fz) continue; int k = Z * fx + X; if (solid[k] || (dx && dz && (solid[z * fx + X] || solid[Z * fx + x]))) continue; float w = (dx && dz ? 1.41f : 1.f) * (1 + (vis[k] & 1 ? danger : 0)); if (G[c] + w < G[k] - 1e-4f) { G[k] = G[c] + w; F[k] = c; q.push({G[k] + H(k), k}); } } }
    if (F[t] < 0 && s != t) return false; for (int c = t; c >= 0 && c != s; c = F[c]) out.push_back(gpos(c)); std::reverse(out.begin(), out.end()); return true;
}
bool Game::pickCover(Body& b) {
    float bs = -1e9f; bool ok = false; for (int k = 0; k < 90; k++) {
        V3 q = know + V3{r.f(-13, 13), 0, r.f(-13, 13)}; int c = gcell(q); if (solid[c] || flow[c] < 0 || (vis[c] & 2)) continue; q = gpos(c); float D = len(q - know); if (D < 4.5f || D > 14) continue; V3 pk = q; bool good = vis[c] & 1;
        if (!good) { for (int t = 0; t < 8 && !good; t++) { V3 w = q + rotY(t * PI / 4) * V3{0, 0, t % 2 ? .7f : 1.f}; int cw = gcell(w); if (!solid[cw] && (vis[cw] & 1) && gline(q, w)) pk = gpos(cw), good = true; } }
        if (!good) continue; float s = -.7f * len(q - b.pos) - .45f * std::fabs(D - 8) + r.f(0, 1.5f); for (Body* o : bodies) if (o != &b && o->alive && len(o->goal - q) < 2.2f) s -= 5; if (s > bs) bs = s, ok = true, b.cover = q, b.peek = pk;
    }
    return ok;
}
void Game::say(Body& b, int k, float vol) { if (!(b.act & b.col >> 0 & 1u << J_HEAD)) return; fala(&b, b.variant, Fala(k), b.p[J_HEAD], vol, .95f + .10f * (b.seed * .37f - std::floor(b.seed * .37f))); }
void Game::shout(Body& b, V3 d, float vol, int k) { signal(b, d); if (b.voice < 7 && time > callT) { b.voice = r.f(7.5f, 10); callT = time + r.f(.9f, 1.9f); say(b, k, vol); } } // um avisa, os outros escutam
void Game::scare(V3 p, float k) { // ver um companheiro morrer abala quem está perto
    if (time > callT && r.f() < .4f) for (Body* o : bodies) if (o->alive && !o->dummy && !o->panic && o->voice < 7 && len(o->pos - p) < 9 && len(o->pos - p) > .5f) { callT = time + r.f(1.6f, 3); o->voice = r.f(8, 12); say(*o, F_AVISO, 1.15f); break; }
    for (Body* o : bodies) if (o->alive && !o->dummy && !o->panic) { float d = len(o->pos - p); if (d > 7) continue; o->morale -= k * (1.2f - o->sty.courage) * (1.3f - d / 7); if (r.f() < .55f) { o->freeze = r.f(.15f, .55f); o->lookO = p; o->lookOT = r.f(.4f, .9f); }
        if (o->morale < 0 && o->st != A_RETREAT) { o->st = A_RETREAT; o->stT = r.f(3, 6); o->path.clear(); o->goal = o->pos; if (pickCover(*o)) o->goal = o->cover; o->morale = .25f + .3f * o->sty.courage; } }
}
void Game::director(float dt) {
    if ((dirT -= dt) > 0) return; dirT = .35f; bool weak = reloadT >= 0 || shells == 0, lost = time - knowT > 3.5f; std::vector<Body*> m; V3 cen; int n = 0, rush = 0;
    for (Body* b : bodies) if (b->alive && !b->dummy && !b->panic && !b->march) { cen += b->pos; n++; if (b->type == 0 && b->st != A_RETREAT) { m.push_back(b); rush += b->st == A_RUSH || b->st == A_BACK; } }
    if (!n) return; cen = cen / (float)n; if (lost) { for (Body* b : bodies) if (b->alive && !b->dummy && !b->panic && b->st != A_RETREAT && b->st != A_SEARCH) { b->st = A_SEARCH; b->path.clear(); b->goal = know; b->stT = r.f(0, 1); } return; }
    for (Body* b : m) if (b->st == A_SEARCH) b->st = A_ADV; V3 fwd = -(rotY(yaw).c[2]);
    int token = std::min(4, 1 + (wave + 1) / 3) + (weak ? 1 : 0); if ((int)m.size() <= 2 && n <= 3) token = std::max(token, 2);
    // quem ataca agora: perto, sem estar na mira, ou que já esperou demais
    std::vector<std::pair<float, Body*>> sc; for (Body* b : m) if (b->st != A_RUSH && b->st != A_BACK) { V3 d = b->pos - know; float D = len(d); float back = -dot(fwd, d / std::max(D, .1f)); sc.push_back({D - 2.5f * back - .9f * b->waitT - 1.5f * b->sty.courage, b}); } std::sort(sc.begin(), sc.end(), [](auto& a, auto& b) { return a.first < b.first; });
    bool call = false; for (auto& [s, b] : sc) { V3 d = b->pos - know; float D = len(d); bool behind = D < 7 && dot(fwd, d / std::max(D, .1f)) < -.1f; if (rush < token && (D < 9 || b->waitT > 2 || m.size() < 3) && (s < 5 || weak || behind || b->waitT > 2.5f)) { b->st = A_RUSH; b->stT = 0; b->waitT = 0; b->path.clear(); rush++; if (!weak && r.f() < .65f) shout(*b, know - b->pos, 1.1f, F_VAI); if (weak && !call) { call = true; shout(*b, know - b->pos, 1.2f, reloadT >= 0 || shells == 0 ? F_RECARGA : F_VAI); } } }
    // os outros abrem para os lados e por trás, cada um com seu ângulo
    float ba = std::atan2(cen.x - know.x, cen.z - know.z); static const float SL[] = {1.25f, -1.25f, 2.2f, -2.2f, .55f, -.55f, 2.9f}; bool used[7] = {}; for (Body* b : m) if ((b->st == A_FLANK || b->st == A_HOLD) && b->slot >= 0) used[b->slot] = true;
    for (Body* b : m) if (b->st == A_ADV && len(b->pos - know) < 12) { float a = std::atan2(b->pos.x - know.x, b->pos.z - know.z), bd = 1e9f; int bi = -1; for (int k = 0; k < 7; k++) if (!used[k]) { float d = std::fabs(wrap(ba + SL[k] - a)) + .25f * k; if (d < bd) bd = d, bi = k; } b->slot = bi < 0 ? r.u() % 7 : bi; used[b->slot] = true; b->st = A_FLANK; b->stT = 0; b->path.clear(); b->rad = r.f(4.2f, 6.2f); if (r.f() < .7f) shout(*b, rotY(ba + SL[b->slot]) * V3{0, 0, 1} * 5 + know - b->pos, 1.f, F_FLANCO); }
    for (Body* b : m) if (b->st == A_FLANK || b->st == A_HOLD) { V3 best = b->goal; float bs = 1e9f; for (int k = 0; k < 7; k++) { float a = ba + SL[b->slot] + (k % 3 - 1) * .3f, R = b->rad + (k / 3) * .9f; V3 q = know + V3{std::sin(a), 0, std::cos(a)} * R; int c = gcell(q); if (solid[c] || flow[c] < 0) continue; float s = (vis[c] & 1 ? 1.6f : 0) + .15f * k + .25f * len(q - b->pos); if (s < bs) bs = s, best = gpos(c); } if (bs < 1e8f && len(best - b->goal) > 1.2f) { b->goal = best; b->path.clear(); if (b->st == A_HOLD) b->st = A_FLANK; } }
}

void Game::enemy(Body& b, float dt) {
    if (b.stun > 0) b.stun -= dt; b.gest -= dt; b.freeze -= dt; b.lookOT -= dt; b.stT += b.st == A_RETREAT ? -dt : dt; b.voice -= dt; b.dodgeC -= dt; for (int s = 0; s < 2; s++) b.armH[s] = std::max(b.armH[s] - dt * .02f, 0.f);
    V3 to = pos - b.pos; to.y = 0; float D = len(to); V3 dir = to / std::max(D, .01f), eyeP = pos + V3{0, eyeY + .12f, 0}; b.crouchT = 0; b.lookT = eyeP;
    if (b.march) { // passarela de teste: para, anda, corre, para
        float t = b.age; float v = t < 1 ? 0 : t < 5 ? 1.35f : t < 6.6f ? 4.2f : 0; V3 w{b.marchD * v, 0, 0}; V3 dv = w - b.vel; float l = len(dv), mx = 6 * dt; b.vel += l > mx ? dv * (mx / l) : dv; b.pos += b.vel * dt; float yt = v > 0 ? std::atan2(b.marchD, 0.f) : b.yaw; b.yaw += clampf(wrap(yt - b.yaw), -4 * dt, 4 * dt); if (v > 0) b.lookT = b.pos + V3{b.marchD * 6, 1.6f, 1}; return; }
    if (b.dummy && !b.panic && b.fatal <= 0 && !b.lost) { b.vel = {}; b.yaw = std::atan2(dir.x, dir.z); return; }
    if (b.fatal > 0) { b.fatal -= dt; b.vel *= std::exp(-dt * 3); b.pos += b.vel * dt; b.lookT = b.pos + rotY(b.yaw) * V3{.1f, .4f + .9f * vnoise({time, b.seed, 0}), .8f}; b.tone = std::min(b.tone, .25f + .5f * sat(b.fatal)); if (b.fatal <= 0) { kill(b, rotY(b.yaw) * V3{r.f(-.6f, .6f), 0, r.f(-.4f, 1.f)}, B_TORSO); b.tone = .2f; if (r.f() < .4f) startDying(b, r.f(2, 6)); } return; }
    V3 he = b.pos + V3{0, 1.6f - .45f * b.crouch, 0}, ld = pos + V3{0, 1.35f, 0} - he; float LD = len(ld); bool los = LD < 26 && !L->blocked(he, ld / std::max(LD, .01f), LD); if (los) { b.seen += dt; if (b.seen > .25f) { know = pos; knowT = time; } } else { b.seen = 0; b.warm = std::max(0.f, b.warm - dt * .3f); }
    V3 want{}; float sp = 0, tol = .30f, danger = 1.f; bool faceP = los && D < 11, guard = false, move = true; V3 goal = b.goal; float top = 4.1f + .8f * b.sty.skill;
    if (b.panic) { // foge às cegas
        int c = gcell(b.pos), cx = c % fx, cz = c / fx; V3 step = -dir; float bs = 1e9f; for (int dz = -1; dz <= 1; dz++) for (int dx = -1; dx <= 1; dx++) { int X = cx + dx, Z = cz + dz; if ((!dx && !dz) || X < 0 || Z < 0 || X >= fx || Z >= fz || flow[Z * fx + X] < 0) continue; if (dx && dz && (solid[cz * fx + X] || solid[Z * fx + cx])) continue; float s = -flow[Z * fx + X] + .3f * (dx && dz); if (s < bs) { bs = s; step = norm(gpos(Z * fx + X) - V3{b.pos.x, 0, b.pos.z}); } }
        want = step * (2.2f + .9f * vnoise({time * 1.3f, b.seed, 0})) + rotY(PI / 2) * step * (1.6f * (vnoise({time * .9f, 0, b.seed}) - .5f)); faceP = false; move = false; b.lookT = b.pos + step * 3 + V3{0, .9f, 0};
        b.lostT += dt; b.reactT -= dt; V3 stp = b.p[b.lost == 1 ? 4 : 5] + V3{0, -.12f, 0}; // encara o coto
        if (b.react == 1) { want = b.lostT < .9f ? -dir * 1.1f : V3{}; if (b.lostT > .9f) b.kneelT = 1; b.lookT = vnoise({time * .6f, b.seed, 3}) < .62f ? stp : pos + V3{0, 1.4f, 0}; faceP = true; if (b.reactT < 0) { b.tone = .3f; kill(b, dir * r.f(-.8f, .8f), B_TORSO); startDying(b, r.f(3, 9)); return; } }
        else if (b.react == 2 && b.reactT > 0) { want = rotY(3.5f * (vnoise({time * .8f, b.seed, 1}) - .5f)) * -dir * 1.35f; b.lookT = stp; faceP = true; }
        else if (b.react == 3) want = want * 1.5f;
    } else if (b.type == 1) { // atirador: cobre, espia, atira pouco e volta
        if (b.st != A_COVER && b.st != A_PEEK && b.st != A_KITE && b.st != A_RETREAT && b.st != A_SEARCH) { b.st = pickCover(b) ? A_COVER : A_KITE; b.stT = 0; b.wait = r.f(.3f, 1.2f); b.path.clear(); }
        if (b.st == A_SEARCH && time - knowT < 3) { b.st = A_ADV; }
        bool close = D < 3.6f && los; if ((b.st == A_COVER || b.st == A_PEEK) && (close || b.bursts > 3 || ((vis[gcell(b.cover)] & 2) && b.st == A_COVER && b.stT > .8f))) { b.bursts = 0; b.path.clear(); b.st = pickCover(b) ? A_COVER : A_KITE; b.stT = 0; b.wait = r.f(.2f, .9f); }
        if (b.st == A_COVER) { goal = b.cover; float d = len(V3{goal.x - b.pos.x, 0, goal.z - b.pos.z}); sp = d > 1.2f ? top * .85f : 1.6f; danger = 2.5f; b.crouchT = d < 1.4f ? .85f : .15f; if (d < .4f) { b.wait -= dt; if (b.mag <= 0 && b.relT <= 0) b.relT = 2.f; if (b.wait < 0 && b.relT <= 0) { b.st = A_PEEK; b.stT = 0; b.burst = 1 + r.u() % 4; b.path.clear(); } } }
        else if (b.st == A_PEEK) { goal = b.peek; sp = 1.7f; tol = .12f; b.crouchT = .22f; if (b.burst <= 0 || b.stT > 3.2f || b.mag <= 0) { b.st = A_COVER; b.stT = 0; b.wait = r.f(.5f, 1.9f); b.bursts++; b.path.clear(); } }
        else if (b.st == A_KITE) { if (b.stT > b.wait || b.goal.y < -1) { b.stT = 0; b.wait = r.f(1.f, 2.4f); float a = std::atan2(-dir.x, -dir.z) + r.f(.3f, .9f) * (r.f() < .5f ? -1 : 1); int c = gfree(know + V3{std::sin(a), 0, std::cos(a)} * r.f(6.5f, 10)); if (c >= 0) b.goal = gpos(c); b.burst = 1 + r.u() % 3; b.path.clear(); if (r.f() < .5f && pickCover(b)) b.st = A_COVER; if (b.mag <= 0) b.relT = 2.f; } goal = b.goal; sp = D < 5 ? 3.2f : 1.9f; }
    } else if (b.st == A_RUSH) {
        goal = know; danger = .3f; sp = D < 2.6f ? 2.9f : top; tol = 0; guard = D < 5; if (los && D < 6 && b.attack <= 0) { // aproxima em arco, não em linha reta
            V3 side{dir.z, 0, -dir.x}; float wv = (vnoise({time * .8f, b.seed, 2}) * 2 - 1) * sat((D - 1.6f) / 2); want = norm(dir + side * wv * .9f) * sp * (.82f + .36f * vnoise({time * 1.7f, b.seed, 6})); move = false; }
        if (D < 1.25f) { want = {}; move = false; if (D < .95f) want = -dir * 1.2f; } if (b.attack > 0 && D > 1.05f && los) { want = dir * (b.attack > .22f && b.attack < .55f ? 3.1f : .7f); move = false; }
    } else if (b.st == A_BACK) { move = false; V3 side{dir.z * b.sty.side, 0, -dir.x * b.sty.side}; want = norm(-dir + side * .7f) * 1.9f; guard = true; if (b.stT > b.wait || D > 4) { b.st = r.f() < .6f ? A_RUSH : A_ADV; b.stT = 0; } }
    else if (b.st == A_FLANK) { danger = 3.f; float d = len(V3{goal.x - b.pos.x, 0, goal.z - b.pos.z}); sp = los ? top * .8f : 2.7f; b.crouchT = D < 9 && !los ? .30f : .06f; guard = D < 4.5f; if (d < .5f) { b.st = A_HOLD; b.stT = 0; } b.waitT += dt; if (D < 2.3f && los) { b.st = A_RUSH; b.stT = 0; } }
    else if (b.st == A_HOLD) { b.waitT += dt; b.crouchT = los ? .12f : .55f; guard = true; V3 side{dir.z * b.sty.side, 0, -dir.x * b.sty.side}; move = false; if (los) { float k = vnoise({time * .35f, b.seed, 1}); want = side * ((k - .35f) * 2.f) + dir * ((D - b.rad) * .5f); if (r.f() < dt * .4f) b.sty.side = -b.sty.side; if (len(want) < .3f) want = {}; if (len(want) > 1.5f) want = norm(want) * 1.5f; } if (D < 2.3f && los) { b.st = A_RUSH; b.stT = 0; } }
    else if (b.st == A_ADV) { goal = know; sp = 2.9f; for (Body* o : bodies) if (o != &b && o->alive && o->squad == b.squad && o->rank < b.rank) { V3 q = o->pos - b.pos; if (len(q) < 6) { V3 f = rotY(o->yaw).c[2], s{f.z, 0, -f.x}; goal = o->pos - f * (.9f + .5f * b.rank) + s * ((b.rank % 2 ? 1.f : -1.f) * (.8f + .35f * b.rank)); if (solid[gcell(goal)]) goal = o->pos - f * 1.2f; tol = .4f; sp = clampf(len(o->vel) + .9f * len(V3{goal.x - b.pos.x, 0, goal.z - b.pos.z}), .0f, 4.f); } break; } if (b.rank == 0 && b.age < 1.4f) sp = 1.5f; }
    if (b.st == A_SEARCH && !b.panic) { sp = 1.25f + .3f * b.sty.skill; b.crouchT = .18f; danger = 0; guard = false; float d = len(V3{b.goal.x - b.pos.x, 0, b.goal.z - b.pos.z}); if (d < .6f) { b.wait -= dt; if (b.wait < 0) { b.wait = r.f(.6f, 2.2f); int c = gfree(know + V3{r.f(-7, 7), 0, r.f(-7, 7)}); if (c >= 0) b.goal = gpos(c); b.path.clear(); } } goal = b.goal; if (los) { b.st = A_ADV; shout(b, dir, 1.2f, F_VIU); } }
    if (b.st == A_RETREAT && !b.panic) { goal = b.goal; sp = top; danger = 3; b.crouchT = len(b.pos - goal) < 1 ? .8f : .1f; faceP = len(b.pos - goal) < 1.5f || (D < 3 && los); guard = D < 3; if (b.stT < 0) { b.st = A_ADV; b.stT = 0; } }
    // caminho próprio, cortando as quinas em vez de seguir a grade
    if (move && sp > 0) {
        V3 g{goal.x, 0, goal.z}, me{b.pos.x, 0, b.pos.z}; float d = len(g - me); b.repath -= dt; if (d > tol) {
            V3 t = g; if (!gline(me, g)) { if (b.path.empty() || b.repath < 0) { findPath(me, g, danger, b.path); b.repath = r.f(.5f, .9f); } while (b.path.size() > 1 && len(b.path[0] - me) < .5f) b.path.erase(b.path.begin()); if (!b.path.empty()) { t = b.path[0]; for (int k = std::min((int)b.path.size() - 1, 9); k > 0; k--) if (gline(me, b.path[k])) { t = b.path[k]; break; } } } else b.path.clear();
            V3 q = t - me; float ql = len(q); if (ql > .02f) want = q / ql * (sp * std::min(1.f, .25f + d * 1.1f)); }
    }
    { float ls = b.type == 1 && b.st == A_PEEK ? .20f * (dot(rotY(b.yaw).c[0], b.peek - b.cover) > 0 ? -1.f : 1.f) * (len(b.peek - b.cover) > .2f) : b.dodge > 0 ? .22f * (dot(rotY(b.yaw).c[0], b.dodgeD) > 0 ? -1.f : 1.f) : 0; b.leanS += (ls - b.leanS) * (1 - std::exp(-dt * 6)); }
    // na mira do jogador: sai de lado
    V3 aimF = -(rotY(yaw) * rotX(pitch)).c[2]; V3 ch = b.pos + V3{0, 1.2f, 0} - pos - V3{0, eyeY, 0}; if (los && D > 2.2f && D < 13 && shells && reloadT < 0 && dot(aimF, norm(ch)) > .994f) b.aimed += dt; else b.aimed = std::max(0.f, b.aimed - dt * 2);
    if (b.aimed > .28f + .5f * (1 - b.sty.skill) && b.dodgeC < 0 && !b.panic && b.stun <= 0) { b.aimed = 0; b.dodge = r.f(.28f, .48f); b.dodgeC = r.f(1.1f, 2.8f); float s = r.f() < .5f ? -1 : 1; V3 sd{dir.z * s, 0, -dir.x * s}; if (!gline(b.pos, b.pos + sd * 1.4f)) sd = -sd; b.dodgeD = sd; }
    if (b.dodge > 0) { b.dodge -= dt; want = b.dodgeD * 3.6f + want * .35f; b.crouchT = std::max(b.crouchT, .5f); faceP = true; }
    if (b.freeze > 0) want *= .12f; if (b.stun > 0 && !b.panic) want *= .08f; if (b.kneel > .4f) want *= .05f; if (dead) want *= .2f; want *= (1 - .5f * std::max(b.limp[0], b.limp[1])) * (1 - .3f * b.gutH);
    for (Body* o : bodies) if (o != &b && o->alive) { V3 q = b.pos - o->pos; q.y = 0; float l = len(q); if (l < .95f && l > .01f) want += q / l * (.95f - l) * 4; }
    if (dot(want, want) > .1f && b.attack <= 0) for (Body* o : bodies) if (!o->alive) { int j = o->act & 2 ? 1 : BONES[o->ref].a; V3 q = b.pos - o->p[j]; if (std::fabs(o->p[j].y) > .6f) continue; q.y = 0; float l = len(q); if (l < .62f && l > .01f) { V3 n = q / l, w = norm(want); want += (n - w * dot(n, w) * .8f) * ((.62f - l) * 5); } } // contorna os mortos
    { V3 dv = want - b.vel; dv.y = 0; float l = len(dv), mx = (b.stun > 0 ? 3.2f : dot(want, want) < dot(b.vel, b.vel) ? 8.5f : 6.8f) * dt; b.vel += l > mx ? dv * (mx / l) : dv; } b.pos += b.vel * dt; V3 c = b.pos + V3{0, .55f, 0}; if (pushOut(c, .30f)) { b.pos.x = c.x; b.pos.z = c.z; }
    float vs = len(b.vel); V3 face = faceP ? dir : vs > .4f ? b.vel / vs : time - knowT < 6 ? norm(V3{know.x - b.pos.x, 0, know.z - b.pos.z} + V3{0, 0, .001f}) : rotY(b.yaw).c[2]; float dy = wrap(std::atan2(face.x, face.z) - b.yaw); float mt = b.stun > 0 ? 1.5f : 5.5f; b.yawV += (clampf(dy * 7, -mt, mt) - b.yawV) * (1 - std::exp(-dt * 10)); b.yaw += b.yawV * dt;
    // olhar: jogador, corpo caído, colegas, cantos
    if (!b.panic) { if (b.lookOT > 0) b.lookT = b.lookO; else if (!los) { if ((b.scanT -= dt) < 0) { b.scanT = r.f(.5f, 1.8f); V3 f = rotY(b.yaw + r.f(-1.1f, 1.1f)).c[2]; b.scan = f * 5 + V3{0, r.f(1.1f, 1.8f), 0}; if (r.f() < .3f) for (Body* o : bodies) if (o != &b && o->alive && len(o->pos - b.pos) < 5) { b.scan = o->pos + V3{0, 1.6f, 0} - b.pos; break; } if (r.f() < .35f) b.scan = know + V3{0, 1.4f, 0} - b.pos; } b.lookT = b.pos + b.scan; } }
    b.guard += ((guard ? 1.f : 0.f) - b.guard) * (1 - std::exp(-dt * 5)); if (b.voice < 0) { b.voice = r.f(3, 9); if (b.st == A_RUSH && D < 7 && r.f() < .7f && time > atkT) { atkT = time + .8f; say(b, F_ATAQUE, .9f); } else if ((b.st == A_FLANK || b.st == A_HOLD || b.st == A_COVER) && r.f() < .6f && time > callT) { callT = time + r.f(.9f, 2.2f); say(b, r.f() < .4f ? F_AVISO : r.f() < .5f ? F_VAI : F_FLANCO, 1.f); } }
    if (b.panic) { b.hp = std::min(b.hp, 100.f) - dt * (b.react == 1 ? 1.f : 8.f); if (b.voice > 2.8f || b.voice < 0) { if (b.voice < 0 && !falando(&b)) say(b, b.hp < 25 ? F_AGONIA : r.f() < .22f ? F_BRACO : F_GRITO, 1.2f); b.voice = r.f(.9f, 2.6f); } if (b.hp <= 0) { kill(b, b.vel, B_TORSO); if (r.f() < .75f) startDying(b, r.f(3, 9)); } return; }
    if (b.lost) { b.hp -= dt * 2.2f; if (b.hp <= 0) { kill(b, b.vel, B_TORSO); startDying(b, r.f(3, 7)); return; } }
    if (b.type == 0) {
        if (b.attack > 0) { float a = b.attack; b.attack += dt * b.atkR * (b.stun > 0 ? .5f : 1); if (a < .35f && b.attack >= .35f) playAt(S_SWING, b.p[J_WRR], 1.0f, r.f(.9f, 1.1f)); if (a < .47f && b.attack >= .47f) { if (D < 1.75f && los && std::fabs(dy) < .9f && !dead) { hurt(8, b.pos); if (hitT == time) play(S_CORTE, .75f, r.f(.92f, 1.08f)); } } if (b.attack > 1) { b.attack = 0; b.cool = r.f(.9f, 2.1f); if (r.f() < .7f && b.st == A_RUSH) { b.st = A_BACK; b.stT = 0; b.wait = r.f(.5f, 1.3f); } } }
        else if (b.stun <= 0 && !dead && (b.cool -= dt) < 0 && D < 1.95f && los && std::fabs(dy) < .7f && time - swingT > (wave < 2 ? 1.4f : wave < 4 ? 1.05f : .75f)) { swingT = time; b.attack = .01f; b.atk = r.u() % 7; b.atkR = r.f(.85f, 1.2f); if (time > atkT && r.f() < .8f) { atkT = time + r.f(.3f, .8f); say(b, F_ATAQUE, 1.15f); } }
    } else {
        b.attack = std::max(0.f, b.attack - dt * 6); if (b.relT > 0) { b.relT -= dt; if (b.relT <= 0) b.mag = 8; }
        bool aim = los && D < 20 && b.relT <= 0 && b.stun <= 0 && b.freeze <= 0 && b.dodge <= 0 && !dead && (b.st == A_PEEK || b.st == A_KITE || D < 4.5f) && b.st != A_RETREAT; b.aim += ((aim ? 1.f : 0.f) - b.aim) * (1 - std::exp(-dt * (aim ? 6.5f + 3 * b.sty.skill : 7))); if ((b.cool -= dt) < -.6f) b.cool = -.6f;
        if (aim && b.aim > .93f && std::fabs(dy) < .25f && b.cool < 0 && b.mag > 0 && (b.burst > 0 || D < 4.5f)) { b.mag--; b.burst--; b.cool = b.burst > 0 ? r.f(.22f, .5f) : r.f(.7f, 1.5f); b.attack = 1; b.offV[J_WRR] += -dir * .9f + V3{0, .8f, 0}; b.offV[J_SHR] += -dir * .5f; b.recT = 0; V3 m = mulP(b.M[B_FAR] * handM(b, 1), REST[J_WRR] + V3{-.27f, -.11f, .04f}); playAt(S_PISTOL, m, 1.3f, r.f(.95f, 1.05f)); parts.push_back({m, {}, .13f, 1, 0, .05f, {50, 26, 9, 1}, 2, r.f(0, 6), 0, r.f()});
            b.warm = std::min(1.f, b.warm + .22f); V3 aimd = r.cone(norm(pos + V3{0, 1.35f, 0} - m), .050f + .085f * (1 - b.warm) + .040f * (1 - b.sty.skill) + .015f * vs + .010f * len(V3{vel.x, 0, vel.z})); V3 q = pos + V3{0, 1.1f, 0} - m; float along = dot(q, aimd); if (len(q - aimd * along) < .38f) { hurt(6, b.pos); if (hitT == time) play(S_CARNE, .55f, r.f(1.f, 1.15f)); } else { float t; V3 n; if (rayW(m, aimd, 50, t, n)) { decal(m + aimd * t, n, .035f, 3, r.f(0, 50)); playAt(S_AZULEJO, m + aimd * t, .55f, r.f(1.05f, 1.25f)); } }
            for (int k = 0; k < 7; k++) parts.push_back({m + aimd * (k * 1.4f), aimd * 85.f, .012f, 0, 0, .05f, {45, 24, 8, 1}, 3, 0, 0, r.f()}); }
    }
}
