// Efeitos e vozes são gravações em sons/; sem os arquivos, valem os efeitos sintetizados aqui. Mixer com distância, eco e abafamento após o tiro.
#include "audio.h"
#include <SDL3/SDL.h>
#include <algorithm>
#include <mutex>
#include <string>
static const int SR = 48000;
typedef std::vector<float> Som;
static std::vector<Som> smp[S_N]; static Som amb; static float ambG = .05f; static int ultE[S_N], tocou[S_N], perdeu = 0;
struct Voice { const Som* d; double pos, rate; float l, r, lp, y, eco; bool tiro; }; // pos negativa = ainda não chegou
static std::vector<Voice> vs; static std::mutex mx; static SDL_AudioStream* st; static bool on = false; static V3 lp, lr{1, 0, 0};
static std::vector<float> comb[2][4], ap[2][2]; static int ci[2][4], ai[2][2]; static float clp[2][4]; static size_t ambPos;
struct Clip { std::vector<float> d; std::vector<float> env; double t = -999; }; static std::vector<Clip> banco[NVOZ][F_N]; static int ultimo[NVOZ][F_N], conta[NVOZ][F_N], repetiu = 0, calou = 0; static std::vector<int> saco[NVOZ][F_N]; static float surdo = 0; static double relogio = 0, tTipo[F_N] = {}, tAviso = -99; // saco: falas que ainda não saíram
struct Fl { const void* who; const Clip* c; double pos; float rate, vol, l, r, tl, tr, lp, y, t, amp, fade; int pr; }; static std::vector<Fl> fl; // vozes ativas; fade < 0 = apagando
struct LP { float y = 0; float operator()(float x, float fc) { y += (x - y) * (1 - std::exp(-2 * PI * fc / SR)); return y; } };
struct Res { float a = 0, b = 0; float operator()(float x, float f, float bw) { float r = std::exp(-PI * bw / SR), y = x * (1 - r) + 2 * r * std::cos(2 * PI * f / SR) * a - r * r * b; b = a; a = y; return y; } };
template <class F> static std::vector<float> syn(float dur, F f) { std::vector<float> o(int(dur * SR)); float pk = 1e-6f; for (size_t i = 0; i < o.size(); i++) { o[i] = f(i / (float)SR); pk = std::max(pk, std::fabs(o[i])); } for (size_t i = 0; i < o.size(); i++) o[i] *= .95f / pk * std::min(1.f, (o.size() - i) / 400.f); return o; }
static void mix(float* buf, int n) {
    std::lock_guard<std::mutex> g(mx); relogio += n / (double)SR; float kp = 1 - std::exp(-1.f / (.03f * SR));
    for (int i = 0; i < n; i++) {
        float o[2] = {}, wet[2] = {}, og[2] = {}; surdo *= .99995f; // ~0,4 s para o ouvido voltar
        for (auto& v : vs) { if (v.pos < 0) { v.pos += 1; if (v.pos >= 0) v.pos = 0; continue; } size_t k = (size_t)v.pos; auto& d = *v.d; if (k + 1 >= d.size()) continue; float f = v.pos - k, x = d[k] * (1 - f) + d[k + 1] * f; v.y += (x - v.y) * v.lp; x = v.y; float* q = v.tiro ? og : o; q[0] += x * v.l; q[1] += x * v.r; float e = x * (v.l + v.r) * .5f * v.eco; wet[0] += e; wet[1] += e; v.pos += v.rate; }
        for (auto& v : fl) { size_t k = (size_t)v.pos; auto& d = v.c->d; if (k + 1 >= d.size() || v.amp <= 0) continue; float f = v.pos - k, x = d[k] * (1 - f) + d[k + 1] * f; v.y += (x - v.y) * v.lp; if (v.fade > 0) v.amp -= v.fade; x = v.y * std::max(v.amp, 0.f); v.l += (v.tl - v.l) * kp; v.r += (v.tr - v.r) * kp; o[0] += x * v.l; o[1] += x * v.r; float e = x * v.vol * .10f; wet[0] += e; wet[1] += e; v.pos += v.rate; }
        for (int c = 0; c < 2; c++) {
            float in = wet[c], w = 0;
            for (int k = 0; k < 4; k++) { auto& b = comb[c][k]; int& p = ci[c][k]; float y = b[p]; clp[c][k] += (y - clp[c][k]) * .45f; b[p] = in + clp[c][k] * .84f; p = (p + 1) % b.size(); w += y * .25f; }
            for (int k = 0; k < 2; k++) { auto& b = ap[c][k]; int& p = ai[c][k]; float y = b[p]; float x = w; b[p] = x + y * .5f; w = y - x * .5f; p = (p + 1) % b.size(); }
            buf[i * 2 + c] = std::tanh((o[c] * (1 - .6f * surdo) + og[c] + w * .8f + amb[(ambPos + c * 7000) % amb.size()] * ambG * (1 - .6f * surdo)) * .9f);
        }
        ambPos = (ambPos + 1) % amb.size();
    }
    std::erase_if(vs, [](const Voice& v) { return v.pos + 1 >= (double)v.d->size(); });
    std::erase_if(fl, [](const Fl& v) { return v.pos + 1 >= v.c->d.size() || v.amp <= 0; });
}
static void SDLCALL cb(void*, SDL_AudioStream* s, int need, int) { static std::vector<float> buf; int n = need / 8; if (n <= 0) return; buf.assign(n * 2, 0.f); mix(buf.data(), n); SDL_PutAudioStreamData(s, buf.data(), buf.size() * 4); }
void audioRender(float* out, int n) { if (on && !st) mix(out, n); }
static void carregaVozes() { // sons/vozN/tipo_K.wav, ao lado do executável; se faltar, valem os gemidos sintetizados
    static const char* NM[F_N] = {"dor", "grito", "braco", "agonia", "fim", "ataque", "viu", "flanco", "recarga", "aviso", "vai"}; const char* base = SDL_GetBasePath(); std::string dir = std::string(base ? base : "") + "sons/voz";
    for (int v = 0; v < NVOZ; v++) for (int k = 0; k < F_N; k++) for (int i = 1; i < 32; i++) {
        SDL_AudioSpec sp; Uint8* w = nullptr; Uint32 wl = 0; std::string f = dir + std::to_string(v + 1) + "/" + NM[k] + "_" + std::to_string(i) + ".wav"; if (!SDL_LoadWAV(f.c_str(), &sp, &w, &wl)) break;
        SDL_AudioSpec d{SDL_AUDIO_F32, 1, SR}; Uint8* o = nullptr; int ol = 0; if (SDL_ConvertAudioSamples(&sp, w, (int)wl, &d, &o, &ol) && ol > 4000) { Clip c; c.d.assign((float*)o, (float*)o + ol / 4); int h = SR / 60; for (size_t p = 0; p < c.d.size(); p += h) { float e = 0; size_t q = std::min(c.d.size(), p + h); for (size_t j = p; j < q; j++) e += c.d[j] * c.d[j]; c.env.push_back(std::sqrt(e / h)); } banco[v][k].push_back(std::move(c)); }
        SDL_free(o); SDL_free(w); }
}
static Som leWav(const std::string& f) {
    SDL_AudioSpec sp, d{SDL_AUDIO_F32, 1, SR}; Uint8 *w = nullptr, *o = nullptr; Uint32 wl = 0; int ol = 0; Som r; if (!SDL_LoadWAV(f.c_str(), &sp, &w, &wl)) return r;
    if (SDL_ConvertAudioSamples(&sp, w, (int)wl, &d, &o, &ol)) r.assign((float*)o, (float*)o + ol / 4); SDL_free(o); SDL_free(w); return r;
}
static const struct { Snd s; const char* nome; Snd falta; float eco; } EF[] = { // falta: o que toca se não houver gravação
    {S_SHOT, "tiro", S_SHOT, .42f}, {S_SHOT2, "duplo", S_SHOT2, .46f}, {S_PISTOL, "pistola", S_PISTOL, .42f}, {S_OPEN, "abre", S_OPEN, .10f}, {S_CLOSE, "fecha", S_CLOSE, .12f}, {S_INSERT, "encaixa", S_INSERT, .07f}, {S_DRY, "seco", S_DRY, .08f},
    {S_TRINCO, "trinco", S_DRY, .07f}, {S_EJETA, "ejeta", S_DRY, .08f}, {S_BOLSO, "bolso", S_STEP, .04f}, {S_DESLIZA, "desliza", S_INSERT, .05f}, {S_SPLAT0, "pedaco", S_SPLAT0, .20f}, {S_CARNE, "carne", S_SPLAT1, .22f}, {S_POP, "cabeca", S_POP, .26f}, {S_CRACK, "osso", S_CRACK, .24f}, {S_JATO, "jato", S_SPLAT2, .14f},
    {S_STEP, "passo", S_STEP, .13f}, {S_CORRE, "corre", S_STEP, .17f}, {S_MOLHADO, "molhado", S_STEP, .15f}, {S_CORPO, "corpo", S_STEP, .24f}, {S_SHELLHIT, "capsula", S_SHELLHIT, .20f}, {S_RICO, "parede", S_RICO, .26f}, {S_AZULEJO, "azulejo", S_RICO, .28f}, {S_ARMA, "arma", S_SHELLHIT, .24f}, {S_SPLAT2, "facao", S_SHELLHIT, .28f},
    {S_SWING, "golpe", S_SWING, .12f}, {S_CORTE, "corte", S_SPLAT0, .10f}, {S_HURT, "dor", S_HURT, .06f}, {S_FOLEGO, "folego", S_N, .02f}};
static float ecoDe[S_N];
static void carregaEfeitos() {
    const char* base = SDL_GetBasePath(); std::string dir = std::string(base ? base : "") + "sons/efeitos/"; for (auto& e : ecoDe) e = .28f;
    std::vector<Som> velho[S_N]; for (int i = 0; i < S_N; i++) velho[i] = smp[i];
    for (auto& e : EF) { ecoDe[e.s] = e.eco; std::vector<Som> b; for (int i = 1; i < 32; i++) { Som x = leWav(dir + e.nome + "_" + std::to_string(i) + ".wav"); if (x.size() < 200) break; b.push_back(std::move(x)); } smp[e.s] = b.size() ? std::move(b) : e.falta < S_N ? velho[e.falta] : std::vector<Som>{}; }
    Som a = leWav(dir + "ambiente_1.wav"); if (a.size() > SR) { amb = std::move(a); ambG = .55f; }
}
bool audioInit(bool device) {
    carregaVozes();
    Rng r; auto nz = [&] { return r.f(-1, 1); };
    auto shot = [&](float len, float low) { LP a, b, c; float ph = 0; return syn(len, [&, low](float t) mutable { ph += 2 * PI * (38 + 150 * std::exp(-t * 26)) * low / SR; float x = nz(); float v = a(x, 7000 * std::exp(-t * 9) + 260) * std::exp(-t * 9) * 2.6f + b(x, 520) * std::exp(-t * 3.6f) * 3.2f + std::sin(ph) * std::exp(-t * 7.5f) * 1.8f + (t < .004f ? x * 2 : 0); return std::tanh(v * 2.2f) * (1 + 0 * c.y); }); };
    smp[S_SHOT].emplace_back() = shot(1.5f, 1); smp[S_SHOT2].emplace_back() = shot(2.f, .78f);
    { LP a; smp[S_PISTOL].emplace_back() = syn(.6f, [&](float t) { return std::tanh((a(nz(), 5200) * std::exp(-t * 26) * 3 + std::sin(2 * PI * 170 * t) * std::exp(-t * 34)) * 2); }); }
    auto metal = [&](std::vector<V3> m, float len, float nzamt) { return syn(len, [&, m](float t) { float v = 0; for (auto& q : m) if (t > q.z) v += std::sin(2 * PI * q.x * (t - q.z)) * std::exp(-(t - q.z) * q.y); for (auto& q : m) if (t > q.z) v += nz() * nzamt * std::exp(-(t - q.z) * 160); return v; }); };
    smp[S_OPEN].emplace_back() = metal({{820, 60, 0}, {2140, 80, 0}, {3370, 110, .004f}, {460, 45, .09f}, {1510, 70, .09f}, {2900, 90, .092f}}, .3f, 1.1f);
    smp[S_CLOSE].emplace_back() = metal({{520, 38, 0}, {1240, 60, 0}, {2630, 75, 0}, {4100, 100, .002f}, {930, 60, .035f}}, .35f, 1.6f);
    smp[S_INSERT].emplace_back() = metal({{640, 90, .02f}, {1720, 120, .02f}, {380, 60, .075f}, {2250, 110, .078f}}, .22f, .9f);
    smp[S_DRY].emplace_back() = metal({{1900, 130, 0}, {3100, 150, 0}}, .1f, .8f);
    smp[S_SHELLHIT].emplace_back() = metal({{3100, 24, 0}, {4720, 30, 0}, {6100, 40, 0}, {3180, 30, .13f}, {4800, 34, .13f}, {3140, 40, .21f}}, .4f, .1f);
    for (int k = 0; k < 3; k++) { LP a, b; Res q; smp[S_SPLAT0 + k].emplace_back() = syn(.55f, [&, k](float t) { float g = .55f + .45f * std::sin(2 * PI * (23 + k * 9) * t + 3 * std::sin(t * 60)); float x = nz(); return a(x, 700 + 1700 * std::exp(-t * 14)) * std::exp(-t * 11) * 2 * g + q(x, 420 + 500 * vnoise({t * 45, float(k), 0}), 90) * std::exp(-t * 7) * 1.3f * g + b(x, 160) * std::exp(-t * 20) * 5; }); }
    { LP a, b; Res q; smp[S_POP].emplace_back() = syn(.8f, [&](float t) { float x = nz(); return b(x, 260) * std::exp(-t * 16) * 7 + a(x, 3200 * std::exp(-t * 12) + 350) * std::exp(-t * 9) * 2 + (t < .05f ? x * (std::fmod(t * 160, 1.f) < .2f) : 0) + q(x, 600 + 700 * vnoise({t * 38, 7, 0}), 80) * std::exp(-t * 5) * 1.1f; }); }
    { smp[S_CRACK].emplace_back() = syn(.25f, [&](float t) { float v = 0; for (int k = 0; k < 9; k++) { float a = k * .014f + .004f * ((k * 7) % 5); if (t > a) v += nz() * std::exp(-(t - a) * 420) * (1 - k * .08f) + std::sin(2 * PI * (900 + k * 170) * t) * std::exp(-(t - a) * 260) * .5f; } return v; }); }
    { LP a; smp[S_STEP].emplace_back() = syn(.2f, [&](float t) { return a(nz(), 380) * std::exp(-t * 32) * 3 + nz() * .06f * std::exp(-t * 24); }); }
    { LP a; Res q; smp[S_SWING].emplace_back() = syn(.35f, [&](float t) { return q(nz(), 500 + 900 * std::sin(PI * t / .35f), 320) * std::sin(PI * t / .35f); }); }
    smp[S_RICO].emplace_back() = syn(.3f, [&](float t) { return nz() * std::exp(-t * 60) + std::sin(2 * PI * (2900 - 3500 * t) * t) * std::exp(-t * 18) * .25f; });
    auto voice = [&](float len, float f0, float f1, V3 F, float rough) { Res a, b, c; float ph = 0; LP l; return syn(len, [=, &r](float t) mutable { float u = t / len; float f = mixf(f0, f1, u) * (1 + .03f * std::sin(t * 41) + rough * (vnoise({t * 90, f0, 1}) - .5f)); ph += f / SR; ph -= std::floor(ph); float g = (ph < .6f ? ph / .6f : (1 - ph) / .4f) - .5f; g = std::tanh(g * 5) + r.f(-1, 1) * (.18f + rough * .6f); float e = std::min(1.f, t * 40) * std::pow(1 - u, 1.1f); return std::tanh((a(g, F.x * (1 + .15f * u), 90) * 1.0f + b(g, F.y, 130) * .7f + c(g, F.z, 200) * .45f) * 6) * e; }); };
    smp[S_GRUNT0].emplace_back() = voice(.42f, 170, 105, {620, 1180, 2500}, .5f); smp[S_GRUNT1].emplace_back() = voice(.5f, 200, 120, {560, 980, 2400}, .6f); smp[S_GRUNT2].emplace_back() = voice(.65f, 145, 80, {480, 900, 2300}, .9f);
    smp[S_SCREAM].emplace_back() = voice(1.25f, 390, 250, {860, 1420, 2800}, .7f); smp[S_HURT].emplace_back() = voice(.35f, 135, 95, {520, 1050, 2400}, .5f);
    { LP a, b; amb.resize(SR * 8); for (size_t i = 0; i < amb.size(); i++) { float t = i / (float)SR; amb[i] = b(a(nz(), 130), 160) * 7 + .35f * std::sin(2 * PI * 60 * t) + .16f * std::sin(2 * PI * 120 * t) + .10f * std::sin(2 * PI * 180 * t) + .25f * std::sin(2 * PI * 41.25f * t) * std::sin(2 * PI * .125f * t); } }
    carregaEfeitos();
    int cd[4] = {1687, 1931, 2203, 2389}, ad[2] = {556, 341}; for (int c = 0; c < 2; c++) { for (int k = 0; k < 4; k++) comb[c][k].assign(cd[k] * 2 + c * 53, 0); for (int k = 0; k < 2; k++) ap[c][k].assign(ad[k] + c * 23, 0); }
    on = true; if (!device) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { on = false; return false; }
    SDL_AudioSpec sp{SDL_AUDIO_F32, 2, SR}; st = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &sp, cb, 0);
    if (!st) { on = false; return false; }
    SDL_ResumeAudioStreamDevice(st); return true;
}
void audioListener(V3 p, V3 r) { lp = p; lr = r; }
static void add(Snd s, float l, float r, float p, float lp = 1, float atraso = 0, float eco = 1) {
    if (!on || smp[s].empty()) return; std::lock_guard<std::mutex> g(mx); static uint32_t sd = 4211; sd = sd * 1664525u + 1013904223u; int n = (int)smp[s].size(), i = n < 2 ? 0 : (ultE[s] + 1 + (sd >> 12) % (n - 1)) % n; ultE[s] = i; // nunca a mesma gravação em seguida
    if (vs.size() >= 72) { auto w = std::min_element(vs.begin(), vs.end(), [](const Voice& a, const Voice& b) { return a.l + a.r < b.l + b.r; }); perdeu++; if (w->l + w->r > l + r) return; vs.erase(w); } // cheio: sai o mais fraco
    bool t = s == S_SHOT || s == S_SHOT2; if (t) surdo = 1; tocou[s]++; vs.push_back({&smp[s][i], -std::max(0.f, atraso) * SR, p * (.97f + .06f * ((sd >> 20) % 100) / 100.f), l, r, lp, 0, ecoDe[s] * eco, t});
}
void play(Snd s, float v, float p, float atraso) { add(s, v, v, p, 1, atraso); }
void playAt(Snd s, V3 p, float v, float pi) { V3 d = p - lp; float D = len(d), a = v / (1 + D * .28f), k = D > .1f ? dot(d / D, lr) * .6f : 0; if (a > .01f) add(s, a * (1 - std::max(k, 0.f)), a * (1 + std::min(k, 0.f)), pi, 1 - std::exp(-2 * PI * (2200 + 16000 * std::exp(-D * .14f)) / SR), D / 343, 1 + std::min(D * .10f, 1.6f)); } // longe: mais surdo, mais eco e um pouco atrasado
static void lado(V3 p, float vol, float& l, float& r, float& lpk) { V3 d = p - lp; float D = len(d), a = vol / (1 + D * .20f), k = D > .1f ? dot(d / D, lr) * .55f : 0; l = a * (1 - std::max(k, 0.f)); r = a * (1 + std::min(k, 0.f)); lpk = 1 - std::exp(-2 * PI * (2600 + 11000 * std::exp(-D * .13f)) / SR); }
void fala(const void* who, int v, Fala k, V3 p, float vol, float pi) {
    static const int PR[F_N] = {3, 4, 5, 2, 3, 1, 1, 1, 1, 1, 1}; static uint32_t sd = 7919; if (!on) return; v = ((v % NVOZ) + NVOZ) % NVOZ; auto& B = banco[v][k];
    if (B.empty()) { if (k <= F_AGONIA || k == F_ATAQUE) playAt(k == F_GRITO || k == F_BRACO ? S_SCREAM : Snd(S_GRUNT0 + v % 3), p, vol, pi * (.85f + .06f * v)); return; }
    std::lock_guard<std::mutex> g(mx);
    // avisos e ordens: um por vez, nunca o mesmo tipo em seguida; se a voz já gastou o que tinha a dizer, fica quieta
    if (k >= F_VIU && (relogio - tAviso < 3.2 || (tTipo[k] > 0 && relogio - tTipo[k] < 9))) { calou++; return; }
    for (auto& f : fl) if (f.who == who && f.fade <= 0) { if (PR[k] < f.pr && f.pos < f.c->d.size() * .8) return; f.fade = 1 / (.04f * SR); }
    if (fl.size() >= 20) return; auto& Q = saco[v][k]; auto rn = [&] { sd = sd * 1664525u + 1013904223u; return int(sd >> 12); };
    if (Q.empty()) { for (int q = 0; q < (int)B.size(); q++) Q.push_back(q); for (int q = (int)Q.size() - 1; q > 0; q--) std::swap(Q[q], Q[rn() % (q + 1)]); if (Q.size() > 1 && Q.back() == ultimo[v][k]) std::swap(Q.back(), Q[0]); }
    int i = Q.back(); if (k >= F_VIU && relogio - B[i].t < 45) { calou++; return; } Q.pop_back();
    if (relogio - B[i].t < 20) { for (int q = 0; q < (int)B.size(); q++) if (B[q].t < B[i].t) i = q; std::erase(Q, i); if (relogio - B[i].t < 20) { if (k == F_AGONIA || k == F_ATAQUE || k == F_BRACO) { calou++; return; } pi *= .93f + .14f * (rn() % 100) / 100.f; } } // a mais antiga; agonia prefere o silêncio
    if (relogio - B[i].t < 15) repetiu++; B[i].t = relogio; ultimo[v][k] = i; if (k >= F_VIU) tAviso = tTipo[k] = relogio; conta[v][k]++;
    Fl f{who, &B[i], 0, pi, vol, 0, 0, 0, 0, 0, 0, 0, 1, 0, PR[k]}; lado(p, vol, f.tl, f.tr, f.lp); f.l = f.tl; f.r = f.tr; fl.push_back(f);
}
float falaStep(const void* who, V3 p, float dt) { std::lock_guard<std::mutex> g(mx); float m = 0; for (auto& f : fl) if (f.who == who && f.fade <= 0) { lado(p, f.vol, f.tl, f.tr, f.lp); f.t += dt; size_t i = size_t(f.t * f.rate * 60); if (i < f.c->env.size()) m = std::max(m, sat(f.c->env[i] * 3.6f)); } return m; }
bool falando(const void* who) { std::lock_guard<std::mutex> g(mx); for (auto& f : fl) if (f.who == who && f.fade <= 0) return true; return false; }
void falaCorta(const void* who, float t) { std::lock_guard<std::mutex> g(mx); for (auto& f : fl) if (f.who == who && f.fade <= 0) f.fade = 1 / (std::max(t, .005f) * SR); }
void audioShutdown() { if (on && !st) { printf("vozes (dor grito braco agonia fim ataque viu flanco recarga aviso vai):\n"); for (int v = 0; v < NVOZ; v++) { printf("  voz%d", v + 1); for (int k = 0; k < F_N; k++) printf(" %d/%zu", conta[v][k], banco[v][k].size()); puts(""); } printf("mesma fala em menos de 15 s: %d | avisos calados: %d\n", repetiu, calou); printf("efeitos (vezes/gravacoes):"); for (auto& e : EF) printf(" %s %d/%zu", e.nome, tocou[e.s], smp[e.s].size()); printf(" | descartados %d\n", perdeu); } on = false; if (st) SDL_DestroyAudioStream(st); st = nullptr; }
