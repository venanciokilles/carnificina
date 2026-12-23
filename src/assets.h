// Geometria procedural: corpo humano (SDF + ossos), escopeta, mãos, pedaços de carne e cenário.
#pragma once
#include "vmath.h"

enum Mat { // precisa casar com shaders/common.glsl
    M_FLOOR, M_TILEWALL, M_PLASTER, M_RUST, M_WOOD, M_FLOORTILE, M_CLOTH, M_FLESH, M_SKIN, M_STEEL, M_LEATHER,
    M_LAMP = 20, M_BONE, M_BRASS, M_SHELLRED, M_BODY, M_GUT, M_EYE, M_BRAIN, M_PAPER, M_CARD,
    M_TENDAO = 38, M_DENTE, M_ORG = 40, M_ORGD = 60 // M_ORG + órgão: por fora; M_ORGD + órgão: rasgado
};

struct Vtx {
    V3 p, n;
    float mat;
    uint8_t bone[4];
    uint8_t w[4];
    uint8_t mask[4]; // cabelo, camisa/máscara, calça, equipamento
};
struct Mesh {
    std::vector<Vtx> v;
    std::vector<uint32_t> i;
};

// ---- esqueleto (pose de repouso, personagem olha para +z, esquerda dele = +x)
enum Joint { J_PELVIS, J_CHEST, J_NECK, J_HEAD, J_SHL, J_SHR, J_ELL, J_ELR, J_WRL, J_WRR, J_HIPL, J_HIPR, J_KNL, J_KNR, J_ANL, J_ANR, J_TOL, J_TOR, J_N };
enum BoneId { B_PELVIS, B_TORSO, B_HEAD, B_UAL, B_UAR, B_FAL, B_FAR, B_THL, B_THR, B_SHL, B_SHR, B_FTL, B_FTR, B_N };
extern const V3 REST[J_N];
struct BoneDef { int a, b, parent; float radius; };
extern const BoneDef BONES[B_N];

constexpr int SDF_X = 288, SDF_Y = 288, SDF_Z = 72;
constexpr float SDF_RANGE = .12f;
const V3 SDF_MIN{-.92f, -.03f, -.20f}, SDF_SIZE{1.84f, 1.90f, .46f};

struct HumanAsset {
    Mesh lod0, lodM, lod1;
    std::vector<int16_t> sdf; // RG16_SNORM: corpo, osso
};
constexpr int NVAR = 6; // pares = tático, ímpares = civil
void buildHuman(HumanAsset& out, int variant);

constexpr int NHR = 4, NHL = 13; // poses das mãos em primeira pessoa
enum RigidMesh {
    R_WORLD, R_GUNFRAME, R_GUNBARREL, R_SHELL, R_CHUNK0, R_CHUNK1, R_CHUNK2, R_BONEBIT, R_SKULLBIT,
    R_EYE, R_GUT, R_HEART, R_LUNG, R_LIVER, R_KIDNEY, R_RIB, R_VERT, R_JAW, R_TOOTH, R_FINGER, R_EAR, R_FLAP, R_STRIP, R_BRAIN, R_MACHETE, R_PISTOL, R_LEVER, R_HAMMER, R_HANDR, R_HANDL = R_HANDR + NHR, R_N = R_HANDL + NHL
};
void buildRigid(Mesh out[R_N]); // tudo menos R_WORLD

struct Box { V3 a, b; int mat; };
struct LightDef { V3 pos, dir, color; float range, outer, inner; };
struct Level {
    std::vector<Box> boxes;       // colisão + GI
    std::vector<LightDef> lights;
    std::vector<V3> spawns;
    Mesh mesh;
    V3 gridMin{-20.5f, .25f, -14.5f};
    int gx = 42, gy = 6, gz = 30;
    std::vector<float> gi;        // gx * gy * (gz*6) RGBA32F, cubo ambiente
    bool ray(V3 o, V3 d, float tmax, float& t, V3& n, int* box = nullptr) const;
    bool blocked(V3 o, V3 d, float tmax) const;
};
void buildLevel(Level& l);
void bakeGI(Level& l);
