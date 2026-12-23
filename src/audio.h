#pragma once
#include "vmath.h"
enum Snd { S_SHOT, S_SHOT2, S_PISTOL, S_OPEN, S_CLOSE, S_INSERT, S_SPLAT0, S_SPLAT1, S_SPLAT2, S_POP, S_STEP, S_GRUNT0, S_GRUNT1, S_GRUNT2, S_SCREAM, S_SHELLHIT, S_RICO, S_HURT, S_DRY, S_SWING, S_CRACK,
    S_TRINCO, S_EJETA, S_BOLSO, S_DESLIZA, S_ARMA, S_CORRE, S_MOLHADO, S_CORPO, S_CARNE, S_JATO, S_AZULEJO, S_CORTE, S_FOLEGO, S_N }; // gravados: sons/efeitos/NOME_K.wav
enum Fala { F_DOR, F_GRITO, F_BRACO, F_AGONIA, F_FIM, F_ATAQUE, F_VIU, F_FLANCO, F_RECARGA, F_AVISO, F_VAI, F_N }; // tipos de grito gravados por voz
static const int NVOZ = 6;
bool audioInit(bool device = true);
void fala(const void* who, int voz, Fala k, V3 p, float vol = 1, float pitch = 1); // uma voz por pessoa; gritos mais fortes interrompem os fracos
float falaStep(const void* who, V3 p, float dt); // a voz segue a pessoa; devolve quanto a boca abre
bool falando(const void* who);
void falaCorta(const void* who, float fade = .03f);
void audioRender(float* out, int n); // mistura n quadros estéreo sem placa de som
void audioListener(V3 p, V3 right);
void play(Snd s, float vol = 1, float pitch = 1, float atraso = 0);
void playAt(Snd s, V3 p, float vol = 1, float pitch = 1);
void audioShutdown();
