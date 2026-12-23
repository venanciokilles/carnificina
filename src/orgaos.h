// Anatomia interna do tronco, no espaço de repouso (+x = esquerda da pessoa, +z = frente)
#pragma once
#include "sdf.h"
enum Orgao { O_NADA, O_PULMAO, O_CORACAO, O_FIGADO, O_ESTOMAGO, O_DELGADO, O_GROSSO, O_RIM, O_BACO, O_DIAFRAGMA, O_AORTA, O_VEIA, O_TRAQUEIA, O_OMENTO }; // igual a gore.glsl
constexpr int ORG_X = 144, ORG_Y = 288, ORG_Z = 112;
const V3 ORG_MIN{-.172f, .845f, -.135f}, ORG_SIZE{.344f, .695f, .270f};
float oPulmao(V3 p, int lado); // lado -1 = direito, 1 = esquerdo
float oCoracao(V3 p); float oFigado(V3 p); float oRim(V3 p, int lado); float oEstomago(V3 p); float oBaco(V3 p);
float ossosTronco(V3 p);
void buildOrgaos(std::vector<int16_t>& o); // RGBA16_SNORM: órgão, osso, cavidade, qual órgão
