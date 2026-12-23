#pragma once
#include "renderer.h"
constexpr int C_WAIST_ID = 9;
enum { A_ADV, A_RUSH, A_FLANK, A_HOLD, A_BACK, A_COVER, A_PEEK, A_KITE, A_SEARCH, A_RETREAT };
struct Input { float mx = 0, my = 0; bool f = 0, b = 0, l = 0, r = 0, run = 0, jump = 0, fire1 = 0, fire2 = 0, reload = 0, light = 0; };
struct Cut { int id; bool keep; };
struct Emit { int bone; V3 rp, rd; float life, max, rate, acc = 0; };
struct Foot { V3 a, cur, from, jit; float yaw = 0, fy = 0, fp = 0, lp = 0, pitch = 0, t = 0, dur = .4f, down = 1; bool swing = false, done = false; };
struct Style { float stride = 1, sway = 1, hunch = 0, arms = 1, stag = .06f, lift = 1, wide = 1, toe = .15f, courage = .6f, skill = .5f, side = 1; int guard = 0, walk = 0, run = 0; bool oneHand = false; };
struct Body {
    bool alive = false, ragdoll = false; int variant = 0, type = 0; // tipo 0 = facão, 1 = pistola
    V3 p[J_N], pp[J_N]; M3 R[B_N]; M4 M[B_N], PM[B_N]; bool hasPM = false;
    uint32_t act = (1u << J_N) - 1, col = (1u << J_N) - 1;
    std::vector<V4> wounds; std::vector<Cut> cuts; std::vector<Emit> emits;
    float seed = 0, soak = 0, dead = 0, drip = .15f, age = 0, still = 0, still2 = 0; bool pooled = false, coracao = false; int ref = B_TORSO; V4 pants, shirt, skin;
    V3 pos, vel, lean, leanV; float yaw = 0, phase = 0, hp = 100, stun = 0, attack = 0, cool = 1, twitch = 0, voice = 0, mouth = 0; bool weapon = true, hit = false, panic = false, dummy = false; float warm = 0, hurtT = 0, mouthS = 0; float exA = 0, exP = 0, exB = 0, fx[3] = {-1, -1, -1};
    // movimento (motion.cpp)
    Style sty; Foot ft[2]; bool mot = false, mov = false, march = false; float marchD = 1, gait = 0, hip = 0, crouch = 0, crouchV = 0, crouchT = 0, pelY = .95f, pelYV = 0, tone = 1, jdt = 0, exert = 0, guard = 0, aim = 0, atkR = 1.2f, relT = 0, gest = 0, yawV = 0, limp[2] = {}, armH[2] = {}, gutH = 0; int atk = 0;
    V3 pv, acc, pelO, pelOV, pelR, pelRV, spn, spnV, hd, hdV, hand[2], handV[2], off[J_N], offV[J_N], look, lookT, gestD; M3 HR, hrel;
    float po[48] = {}, pv_[48] = {}, of[48] = {}, ofv[48] = {}, ow = 10, acT = 0, acR = 1, acW = 0, idT = 0, idN = 0, recT = 9, ov[4] = {}, hnd[2][4] = {}, ph[2][4] = {}; int key = -1, ac = -1, acP = 0, acN = 0, idle = 0; M3 RT; V3 clv[2]; // poses vindas do Blender (clipes.inc)
    // ferimentos graves e gestos (agony.cpp)
    V3 rel[13]; bool relOk[13] = {}; float tw[4] = {}; float queda[3] = {}, quedaT = 0, jatoS = 0, joelho = 0; float dying = 0, dying0 = 1, dyAge = 0, dyNext = 2, reactT = 0, lostT = 0, fatal = 0, kneel = 0, kneelV = 0, kneelT = 0, duck = 0, gT = 0, gD = 1, gWait = 3, leanS = 0, leanV_ = 0; int dyMode = 0, dySide = 0, react = 0, lost = 0, gK = 0; V3 stumpP;
    // decisão (ai.cpp)
    int st = 0, squad = 0, rank = 0, slot = -1, mag = 8, burst = 0, bursts = 0; float stT = 0, wait = 0, waitT = 0, morale = 1, freeze = 0, lookOT = 0, scanT = 0, seen = 0, aimed = 0, dodge = 0, dodgeC = 1, repath = 0, rad = 5; V3 goal{0, -9, 0}, cover, peek, lookO, scan, dodgeD; std::vector<V3> path;
};
struct Gib { V3 p, v; M3 r; V3 w; int mesh; float rad, sc, life, seed, bleed; bool rest = false; int hits = 0; M4 pm; bool has = false; float blood = .4f; V4 tint{1, 1, 1, 1}; float preso = 0, desliza = 0, risco = 0; V3 nn; };
struct Rope { std::vector<V3> p, pp; Body* own = nullptr; int bone = 0; V3 rp; std::vector<M4> pm; int mesh = R_GUT; float seg = .030f, dobra = 1.62f; int mat = 0; };
struct Drp { V3 p, v; float s, life, seed; };
struct Prt { V3 p, v; float s, gs, life, max; V4 c; int type; float rot, vr, seed; };
extern const float MASSA[J_N]; // corpo.cpp
constexpr float EYE = 1.47f; // altura da bodycam
struct Game {
    Level* L; const HumanAsset* hu; Rng r; std::vector<Body*> bodies; std::vector<Gib> gibs; std::vector<Rope> ropes, fios; std::vector<Drp> drops; std::vector<Prt> parts; std::vector<Decal> decals; size_t dcur = 0;
    std::vector<std::vector<uint16_t>> cells; std::vector<int16_t> flow; std::vector<char> solid; float flowT = 0; int fx = 82, fz = 58;
    V3 pos{0, 0, 10}, vel; float yaw = 0, pitch = 0, bob = 0, hp = 100, dmg = 0, time = 0, eyeY = EYE, land = 0, stepAcc = 0; float hitT = -9, swingT = -9; bool ground = true, god = false, demo = false, dead = false; float deadT = 0;
    int shells = 2, kills = 0, wave = 0, toSpawn = 0, limbs = 0, heads = 0; float waveT = 1.5f, spawnT = 0; int maxAlive = 10;
    float recoil = 0, recoilV = 0, kick = 0, flash = 0, reloadT = -1, cool = 0, swayX = 0, swayY = 0, sujo = 0, lens = 0, lensSeed = .3f, wall = 0, shake = 0; bool ejected = false, ins1 = false, closed = false, torch = true; M4 vpm[12]; bool hasV = false; float recYaw = 0;
    int way = 0; std::vector<V3> botP; float botT = 0; float studio = -1; Body* target = nullptr;
    void init(Level* l, const HumanAsset* h, uint32_t seed);
    void update(float dt, const Input& in);
    void fill(Scene& s, float dt);
    Input autopilot(float dt);
    void studioScene(int k); static void corte(const Body& b, int k, V4& p, V4& d);
    void fire(int n);
    Body* spawn(V3 p, int variant, int type);
    // bodycam
    float camY = 0, camP = 0, effort = 0, folego = 0, stepSide = 1, prevTY = 0, camRate = 0; bool camInit = false; V3 jolt, jv;
private:
    // grupo
    V3 know, grpP; float knowT = 0, dirT = 0, callT = 0, atkT = 0; int grpN = 0, grpId = 0, grpR = 0, visC = 0; std::vector<uint8_t> vis; void style(Body& b); bool play_(Body& b, int clip, float rate, int prio); void pain(Body& b, int bone, V3 rp, int n); void signal(Body& b, V3 d); static M4 handM(const Body& b, int s); void dropWeapon(Body& b, V3 imp); void startDying(Body& b, float t); void lostArm(Body& b, int side, V3 imp); void agony(Body& b, float dt); void flinch(Body& b, int bone, V3 d, float k); int gcell(V3 p) const; V3 gpos(int c) const; int gfree(V3 p) const; int gnear(V3 p, bool fl) const; bool gline(V3 a, V3 b) const; void updateVis(); bool findPath(V3 a, V3 g, float danger, std::vector<V3>& out) const; bool pickCover(Body& b); void shout(Body& b, V3 d, float vol, int k); void say(Body& b, int k, float vol); void scare(V3 p, float k); void director(float dt);
    struct Gun { M4 g, b; float open = 0; }; void camera(float dt); void stepJolt(float sp); M3 camRot() const; V3 camEye(const M3& C) const; float sp2() const; Gun gunPose() const; void reloadStep(float dt); void drawGun(Scene& s);
    bool rayW(V3 o, V3 d, float m, float& t, V3& n) const { return L->ray(o, d, m, t, n); }
    const std::vector<uint16_t>& cell(V3 p) const; bool pushOut(V3& p, float rad, V3* n = nullptr) const;
    void decal(V3 p, V3 n, float size, int type, float seed, float grow = 0, float ang = -99); void splatter(V3 p, V3 d, float dist, float size, bool dir, bool resto = false);
    void spray(V3 p, V3 d, int n, float sp, float spread, float size); void mist(V3 p, V3 d, float s, int n, float a); void gib(V3 p, V3 v, int mesh, float sc, float bleed = 1);
    void matrices(Body& b); void animate(Body& b, float dt); void sim(Body& b, float dt); void musculo(Body& b, float dt); void juntas(Body& b); void maoMorta(Body& b, float dt); void toca(Body& b); static uint32_t cortados(const Body& b); void kill(Body& b, V3 imp, int bone); Body* sever(Body& b, int cut, V3 imp, bool explode); void wound(Body& b, V3 rp, float rad); V4 gpele{1, 1, 1, 1}; void gut(Body* b, int bone, V3 rp, int n, V3 v); void tiras(Body* b, int bone, V3 c, V3 d, float raio, int n, V3 v); void topoCranio(Body& b, V3 dir); bool gone(const Body& b, V3 rp) const; float sdfAt(int v, V3 p) const; void flowField(); void enemy(Body& b, float dt); void pisa(V3 p, float sp, float manco = 0, bool eu = false); bool poca(V3 p) const; void hurt(float d, V3 from); void burstHead(Body& b, V3 dir);
};
