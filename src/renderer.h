// Renderizador Vulkan 1.3 (dynamic rendering, sync2, BDA, ray query opcional).
#pragma once
#include "assets.h"
#include <string>
#include <vulkan/vulkan.h>
struct SDL_Window;

struct GLight { V4 posR, dirC, colI; M4 vp; V4 sh; };
struct Inst { M4 m, pm; V4 tint{1, 1, 1, 1}, par; }; // par: semente, sangue, material, dinâmico
struct CharInst { M4 b[B_N], pb[B_N]; V4 w[24]; V4 cj[8], cd[8]; V4 info, misc, pants, shirt, skin, hnd[2], ph[2]; };
struct Drop { V4 a, v; };
struct Decal { V4 a, n, p; };   // pos+tamanho, normal+ângulo, tipo/semente/nascimento/crescimento
struct Part { V4 a, c, p; };    // pos+tamanho, cor+alfa, tipo/rot/semente/idade
struct Quad { V4 r, c, g; };

struct Scene {
    M3 cam; V3 eye; float fov = 1.17f, time = 0, dt = 0;
    bool cut = true;
    V4 fx{0, 0, 1, 0}, fx2;
    std::vector<GLight> lights;
    std::vector<Inst> inst[R_N], view[R_N];
    std::vector<CharInst> chars;
    std::vector<Drop> drops;
    std::vector<Decal> decals;
    std::vector<Part> parts;
    std::vector<Quad> hud;
    void text(float x, float y, float s, V4 c, const char* t);
    void rect(float x, float y, float w, float h, V4 c);
};

struct Renderer {
    bool init(SDL_Window* win, int w, int h, bool vsync, bool noRT, bool validate, int gpu);
    void upload(const Mesh rigid[R_N], const HumanAsset hu[NVAR], const Level& lvl);
    void frame(Scene& s, const char* shot = nullptr);
    void resize(int w, int h);
    void shutdown();
    int W = 0, H = 0; // tela
    int RW = 0, RH = 0; float escala = 1; // cena por dentro; F4 desenha acima da tela
    void nitidez(float e);
    bool rt = false;
    std::string gpuName;
    std::vector<std::pair<std::string, double>> times; // ms por passe (média móvel)
    std::vector<double> cru; // ms por passe do último quadro lido
};
