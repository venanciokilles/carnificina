#include "falha.h"
#include "audio.h"
#include "game.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <array>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <set>
#include <string>
static void hud(Scene& s, Game& g, Renderer& R, bool dbg, double fps, bool paused) {
    float W = R.W, H = R.H, k = H / 1080; char b[96]; V4 w{.86f, .84f, .78f, .85f}, rd{.72f, .05f, .04f, .95f}, dim{.6f, .58f, .52f, .7f};
    if (!g.dead && !paused) { // mira: ponto quase transparente na direção real do tiro (a câmera do peito vem atrás da arma)
        M3 A = rotY(g.yaw) * rotX(g.pitch); V3 o = g.pos + V3{0, g.eyeY, 0}, f = -A.c[2], n; float t; if (!g.L->ray(o, f, 60, t, n)) t = 60; V3 d = o + f * t - s.eye; float z = -dot(d, s.cam.c[2]);
        if (z > .05f) { const float TH = .62f; float a = W / H, hd = .5f * std::sqrt(a * a + 1), q = .5f / (std::tan(s.fov * .5f) * z), x = dot(d, s.cam.c[0]) * q, y = -dot(d, s.cam.c[1]) * q, p = std::sqrt(x * x + y * y) / hd; // inverso da lente de tone.frag
            float m = p > 1e-4f ? std::atan(p * std::tan(TH) / .985f) / (TH * p) : std::tan(TH) / (.985f * TH); float u = std::max(1.f, std::round(k)), cx = std::round(W * .5f + x * m * H), cy = std::round(H * .5f + y * m * H); V4 c{1, 1, 1, .26f};
            s.rect(cx - u, cy - 2 * u, 2 * u, u, c); s.rect(cx - 2 * u, cy - u, 4 * u, 2 * u, c); s.rect(cx - u, cy + u, 2 * u, u, c); }
    }
    if (!g.dead) {
        if (!g.shells && g.reloadT < 0) s.text(W / 2 - 80 * k, H * .86f, 2.5f * k, rd, "R RECARREGAR");
    } else { auto mid = [&](float y, float z, V4 c, const char* t) { s.text(W / 2 - (std::strlen(t) * 6 - 1) * z / 2, y, z, c, t); }; s.rect(0, H * .385f, W, H * .235f, {0, 0, 0, .50f}); mid(H * .42f, 9 * k, rd, "MORTO"); int t = (int)g.hitT; snprintf(b, 96, "%d:%02d DE PE   ONDA %d   %d MORTES", t / 60, t % 60, g.wave, g.kills); mid(H * .525f, 2.6f * k, w, b); mid(H * .565f, 2.6f * k, w, "ENTER PARA RECOMECAR"); }
    // carimbo da bodycam
    std::time_t now = std::time(nullptr); char d[40]; std::strftime(d, 40, "%Y-%m-%d  %H:%M:%S", std::localtime(&now)); float x = W - 470 * k; V4 st{.88f, .88f, .85f, .80f};
    s.text(x, 44 * k, 3 * k, st, d); s.text(x, 74 * k, 2.4f * k, {st.x, st.y, st.z, .62f}, "BODYCAM 2   ID X81-0447");
    if (std::fmod(g.time, 1.4f) < .9f) s.rect(x + 366 * k, 76 * k, 13 * k, 13 * k, {.85f, .05f, .03f, .95f}); s.text(x + 388 * k, 74 * k, 2.4f * k, st, "REC");
    snprintf(b, 96, "ONDA %d   MORTES %d   MEMBROS %d   CABECAS %d", g.wave, g.kills, g.limbs, g.heads); s.text(56 * k, H - 52 * k, 2 * k, {dim.x, dim.y, dim.z, .55f}, b);
    if (!g.dead) { snprintf(b, 96, "VIDA %d   CARTUCHOS %d", (int)std::ceil(g.hp), g.shells); s.text(56 * k, H - 78 * k, 2.4f * k, g.hp < 35 ? rd : st, b); }
    if (paused) { s.rect(0, 0, W, H, {0, 0, 0, .55f}); s.text(W / 2 - 150 * k, H * .30f, 8 * k, w, "PAUSA"); const char* t[] = {"WASD MOVER   SHIFT CORRER   ESPACO PULAR", "MOUSE ESQ: UM CANO   MOUSE DIR: DOIS CANOS", "R RECARREGAR   F LANTERNA   T CAMERA LENTA", "F3 DESEMPENHO   F4 NITIDEZ   F11 TELA CHEIA   F12 CAPTURA", "ESC CONTINUAR   Q SAIR"}; for (int i = 0; i < 5; i++) s.text(W / 2 - 330 * k, H * (.44f + i * .05f), 2.5f * k, dim, t[i]); }
    if (dbg) { snprintf(b, 96, "%.0f FPS  %.2f MS  %dX%d", fps, 1000 / std::max(fps, 1.), R.RW, R.RH); float y = 120 * k; s.text(W - 400 * k, y, 2.5f * k, w, b); for (auto& t : R.times) { y += 22 * k; snprintf(b, 96, "%-13s %.2f", t.first.c_str(), t.second); s.text(W - 400 * k, y, 2 * k, dim, b); } snprintf(b, 96, "GOTAS %zu  MANCHAS %zu  CORPOS %zu", g.drops.size(), g.decals.size(), g.bodies.size()); s.text(W - 560 * k, y + 26 * k, 2 * k, dim, b); }
}
int main(int ac, char** av) {
    int W = 1600, H = 900, gpu = -1, frames = 0, studio = -1; bool full = false, vs = false, demo = false, head = false, nort = false, val = false, mute = false, w_ = false, mortal = false; float cara[3] = {-1, 0, 0}; std::set<int> shots; std::string out = ".", som; uint32_t seed = 0; std::vector<std::pair<int, int>> fires; float cm[5]; bool freeCam = false; std::vector<std::array<float, 5>> folha; int hold = 1; std::string tempos; int foco = 0; float esc = 1; float aimY = 0, aimP = -9, back = 0; 
    for (int i = 1; i < ac; i++) { std::string a = av[i]; auto n = [&] { return i + 1 < ac ? av[++i] : (char*)"0"; };
        if (a == "--largura") W = atoi(n()), w_ = true; else if (a == "--altura") H = atoi(n()), w_ = true; else if (a == "--tela-cheia") full = true; else if (a == "--janela") full = false; else if (a == "--escala") { esc = std::clamp((float)atof(n()), .5f, 2.f); } else if (a == "--vsync") vs = true; else if (a == "--demo") demo = true; else if (a == "--mortal") mortal = true; else if (a == "--cara") { sscanf(n(), "%f,%f,%f", cara, cara + 1, cara + 2); } else if (a == "--som") som = n(); else if (a == "--headless") head = true; else if (a == "--sem-rt") nort = true; else if (a == "--validar") val = true; else if (a == "--mudo") mute = true; else if (a == "--gpu") gpu = atoi(n()); else if (a == "--quadros") frames = atoi(n()); else if (a == "--semente") seed = atoi(n()); else if (a == "--estudio") studio = atoi(n()); else if (a == "--saida") out = n();
        else if (a == "--capturas") { std::string s = n(); for (size_t p = 0; p < s.size();) { shots.insert(atoi(s.c_str() + p)); p = s.find(',', p); if (p == std::string::npos) break; p++; } }
        else if (a == "--tiros") { std::string s = n(); for (size_t p = 0; p < s.size();) { int f = 0, c = 1; sscanf(s.c_str() + p, "%d:%d", &f, &c); fires.push_back({f, c}); p = s.find(',', p); if (p == std::string::npos) break; p++; } }
        else if (a == "--camera") freeCam = sscanf(n(), "%f,%f,%f,%f,%f", cm, cm + 1, cm + 2, cm + 3, cm + 4) == 5; else if (a == "--folha") { std::string s = n(); hold = 16; for (size_t p = 0; p < s.size();) { std::array<float, 5> c{}; sscanf(s.c_str() + p, "%f,%f,%f,%f,%f", &c[0], &c[1], &c[2], &c[3], &c[4]); folha.push_back(c); p = s.find(';', p); if (p == std::string::npos) break; p++; } } // varias cameras numa execucao so
        else if (a == "--tempos") tempos = n(); else if (a == "--foco") foco = atoi(n()); else if (a == "--mira") sscanf(n(), "%f,%f,%f", &aimY, &aimP, &back);
        else { printf("opcoes: --demo --tela-cheia --janela --escala 1.25 (cena acima da tela) --vsync --largura N --altura N --sem-rt --gpu N --mudo --validar\n        --headless --quadros N --capturas a,b,c --saida DIR --som ARQ.f32 --semente N --estudio K --tiros quadro:canos,... --mira yaw,pitch,recuo\n"); return a == "--ajuda" || a == "--help" ? 0 : 1; } }
    semJanela = head;
#ifdef _WIN32
    if (ac < 2) full = true; // duplo clique: tela cheia (--janela abre em janela)
#endif
    if (!SDL_Init(head ? 0 : SDL_INIT_VIDEO)) { falha("SDL: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = nullptr;
    if (!head) { win = SDL_CreateWindow("Carnificina", W, H, SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY | (full ? SDL_WINDOW_FULLSCREEN : 0)); if (!win) { falha("janela: %s\n", SDL_GetError()); return 1; } SDL_SyncWindow(win); SDL_GetWindowSizeInPixels(win, &W, &H); }
    Renderer R; R.escala = esc; if (!R.init(win, W, H, vs, nort, val, gpu)) return 1; printf("GPU: %s | %dx%d | ray tracing: %s\n", R.gpuName.c_str(), W, H, R.rt ? "sim" : "nao"); fflush(stdout);
    Uint64 t0 = SDL_GetTicksNS(); static HumanAsset hu[NVAR]; static Mesh rig[R_N]; static Level L; { std::thread t([&] { buildRigid(rig); }); std::vector<std::thread> hv; for (int q = 0; q < 3; q++) hv.emplace_back([q] { for (int i = q; i < NVAR; i += 3) buildHuman(hu[i], i); }); for (auto& h : hv) h.join(); buildLevel(L); bakeGI(L); t.join(); } R.upload(rig, hu, L); printf("recursos gerados em %.1f s\n", (SDL_GetTicksNS() - t0) * 1e-9); fflush(stdout);
    if (!mute && (!head || som.size())) audioInit(!head);
    FILE* somF = head && som.size() ? fopen(som.c_str(), "wb") : nullptr; // --som: grava o áudio da simulação (estéreo, float, 48 kHz)
    auto fresh = [&] { Game* n = new Game; n->init(&L, hu, seed ? seed : head ? 777 : (uint32_t)SDL_GetTicksNS()); n->demo = n->god = demo; if (mortal) n->god = false; if (studio >= 0) n->studioScene(studio); if (cara[0] >= 0) for (Body* b : n->bodies) std::copy(cara, cara + 3, b->fx); return n; };
    Game* g = fresh(); Scene s; if (win) SDL_SetWindowRelativeMouseMode(win, true);
    bool run = true, paused = false, dbg = false, slow = false, wantShot = false; Uint64 last = SDL_GetTicksNS(); double fps = 60; float slowK = 1; std::vector<double> ft; int fr = 0, shotN = 0; if (aimP > -8) { g->yaw = aimY; g->pitch = aimP; g->pos.z += back; }
    while (run) {
        Input in; SDL_Event e;
        while (!head && SDL_PollEvent(&e)) switch (e.type) {
            case SDL_EVENT_QUIT: run = false; break;
            case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: if (e.window.data1 > 0 && e.window.data2 > 0) R.resize(e.window.data1, e.window.data2); break;
            case SDL_EVENT_WINDOW_FOCUS_LOST: if (!demo && !paused) { paused = true; SDL_SetWindowRelativeMouseMode(win, false); } break;
            case SDL_EVENT_MOUSE_MOTION: if (!paused) { in.mx += e.motion.xrel * .0021f; in.my += e.motion.yrel * .0021f; } break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: if (!paused) { if (e.button.button == 1) in.fire1 = true; if (e.button.button == 3) in.fire2 = true; } break;
            case SDL_EVENT_KEY_DOWN: if (e.key.repeat) break;
                switch (e.key.key) { case SDLK_ESCAPE: paused = !paused; SDL_SetWindowRelativeMouseMode(win, !paused); break; case SDLK_Q: if (paused) run = false; break; case SDLK_R: in.reload = true; break; case SDLK_F: in.light = true; break; case SDLK_T: slow = !slow; break; case SDLK_F3: dbg = !dbg; break; case SDLK_F4: R.nitidez(R.escala < 1.05f ? 1.25f : R.escala < 1.3f ? 1.5f : 1.f); s.cut = true; break; case SDLK_F12: wantShot = true; break; case SDLK_F11: full = !full; SDL_SetWindowFullscreen(win, full); break; case SDLK_RETURN: if (g->dead) { delete g; g = fresh(); s.cut = true; } break; default: break; } break;
            default: break; }
        Uint64 now = SDL_GetTicksNS(); double rdt = (now - last) * 1e-9; last = now; if (fr > 10) ft.push_back(rdt * 1000); fps += (1 / std::max(rdt, 1e-5) - fps) * .05;
        if (win && (SDL_GetWindowFlags(win) & SDL_WINDOW_MINIMIZED)) { SDL_Delay(50); continue; }
        float dt = head || demo ? 1 / 60.f : std::min(rdt, .05); if (demo && !head) dt = std::min(rdt, .05); slowK += ((slow ? .18f : 1) - slowK) * .12f; dt *= slowK;
        if (!paused) {
            if (!head) { const bool* k = SDL_GetKeyboardState(0); in.f = k[SDL_SCANCODE_W]; in.b = k[SDL_SCANCODE_S]; in.l = k[SDL_SCANCODE_A]; in.r = k[SDL_SCANCODE_D]; in.run = k[SDL_SCANCODE_LSHIFT]; in.jump = k[SDL_SCANCODE_SPACE]; }
            if (demo) { bool l = in.light; in = g->autopilot(dt); in.light = l; } for (auto [f, c] : fires) if (f == fr) { g->shells = 2; g->cool = 0; g->reloadT = -1; (c == 2 ? in.fire2 : in.fire1) = c > 0; if (c <= 0) { g->shells = -c; in.reload = true; } }
            g->update(dt, in); if (mortal && g->dead) { printf("morreu aos %.1f s | onda %d | mortes %d\n", g->time, g->wave, g->kills); run = false; }
        }
        if (somF) { static float ab[1600]; audioRender(ab, 800); fwrite(ab, 4, 1600, somF); }
        V3 keep = g->pos; float ky = g->yaw, kp = g->pitch; bool sheet = false;
        if (!folha.empty()) { int c = fr / hold; if (c >= (int)folha.size()) break; std::copy(folha[c].begin(), folha[c].end(), cm); freeCam = sheet = true; if (fr % hold == 0) s.cut = true; if (fr % hold == hold - 1) shots.insert(fr);
            M3 q = rotY(cm[3]) * rotX(cm[4]); V3 e{cm[0], cm[1], cm[2]}, tgt = e - q.c[2] * .7f, l = e + q.c[2] * 1.1f + q.c[0] * .9f + V3{0, .35f, 0}, d = norm(tgt - l); g->pos = l - V3{0, g->eyeY, 0}; g->yaw = std::atan2(-d.x, -d.z); g->pitch = std::asin(d.y); }
        g->fill(s, dt); if (sheet) { g->pos = keep; g->yaw = ky; g->pitch = kp; } hud(s, *g, R, dbg, fps, paused); if (foco >= 5) { Body* b = nullptr; for (Body* k : g->bodies) if (k->wounds.size() + k->cuts.size() && (foco == 5 ? !b : true)) b = k; if (b) { V3 c, d; if (b->cuts.size()) { V4 q[2]; Game::corte(*b, b->cuts.size() - 1, q[0], q[1]); c = {q[0].x, q[0].y, q[0].z}; d = {q[1].x, q[1].y, q[1].z}; } else { V4 w = b->wounds[0]; for (auto& k : b->wounds) if (k.w > w.w) w = k; int bn = w.y > 1.55f ? B_HEAD : w.y > 1.08f ? B_TORSO : B_PELVIS; c = mulP(b->M[bn], {w.x, w.y, w.z}); d = mulD(b->M[bn], {0, 0, 1}); } d = norm(d + V3{.25f, .35f, .30f}); if (d.y < .2f) d = norm(V3{d.x, .2f, d.z}); s.eye = c + d * .52f; V3 u = std::fabs(d.y) < .9f ? V3{0, 1, 0} : V3{0, 0, -1}, x = norm(cross(u, d)); s.cam = {{x, cross(d, x), d}}; s.hud.clear(); s.fx2.y = 0; for (auto& v : s.view) v.clear(); if (!s.lights.empty()) { GLight l = s.lights[0]; l.posR = v4(s.eye + V3{.25f, .35f, .1f}, 4); l.dirC = v4(norm(c - (s.eye + V3{.25f, .35f, .1f})), -.9f); l.colI = {.9f, .87f, .82f, -.8f}; l.sh.x = -1; s.lights.push_back(l); } } }
        else if (foco) for (Body* b : g->bodies) if (!b->alive) { // de perto: 1 rosto, 2 e 3 mãos, 4 corpo
            V3 c = foco == 1 ? mulP(b->M[B_HEAD], {0, 1.64f, .03f}) : foco == 4 ? b->p[1] : mulP(b->M[B_FAL + foco - 2], REST[J_WRL + foco - 2] + V3{foco == 2 ? .06f : -.06f, -.02f, 0}); V3 d = foco == 1 ? norm(b->R[B_HEAD].c[2] + V3{0, .35f, 0}) : norm(V3{.35f, 1, .35f}); if (d.y < .15f) d = norm(V3{d.x, .15f, d.z});
            s.eye = c + d * (foco == 1 ? .42f : foco == 4 ? 1.9f : .40f); V3 u = foco == 1 ? b->R[B_HEAD].c[1] : V3{0, 0, -1}, x = norm(cross(u, d)); s.cam = {{x, cross(d, x), d}}; s.hud.clear(); s.fx2.y = 0; for (auto& v : s.view) v.clear(); break; }
        if (freeCam) { s.eye = {cm[0], cm[1], cm[2]}; s.cam = rotY(cm[3]) * rotX(cm[4]); s.hud.clear(); s.fx2.y = 0; for (auto& v : s.view) v.clear(); } char path[512]; const char* sp = nullptr; if (shots.count(fr)) { snprintf(path, 512, "%s/f%05d.ppm", out.c_str(), fr); sp = path; } if (wantShot) { snprintf(path, 512, "captura%03d.ppm", shotN++); sp = path; wantShot = false; }
        double cpu = (SDL_GetTicksNS() - now) * 1e-6; if (!(mortal && head && shots.empty())) R.frame(s, sp);
        if (!tempos.empty() && !R.cru.empty()) { static FILE* tf = fopen(tempos.c_str(), "w"); if (tf) { if (static bool cab = false; !cab) { cab = true; fprintf(tf, "quadro;CPU"); for (auto& t : R.times) fprintf(tf, ";%s", t.first.c_str()); fprintf(tf, "\n"); } fprintf(tf, "%d;%.3f", fr, cpu); for (double x : R.cru) fprintf(tf, ";%.3f", x); fprintf(tf, "\n"); fflush(tf); } } fr++; if (frames && fr >= frames) run = false;
    }
    if (mortal && !g->dead) printf("vivo aos %.1f s | onda %d | mortes %d | vida %.0f\n", g->time, g->wave, g->kills, g->hp);
    if (ft.size() > 30) { auto v = ft; std::sort(v.begin(), v.end()); double a = 0; for (double x : v) a += x; a /= v.size(); double lo = 0; size_t n = std::max<size_t>(1, v.size() / 100); for (size_t i = v.size() - n; i < v.size(); i++) lo += v[i]; printf("media %.1f FPS | 1%% piores %.1f FPS | %zu quadros\n", 1000 / a, 1000 / (lo / n), v.size()); for (auto& t : R.times) printf("  %-14s %.2f ms\n", t.first.c_str(), t.second); }
    if (somF) fclose(somF); R.shutdown(); audioShutdown(); fflush(stdout); SDL_Quit(); _Exit(0);
}
