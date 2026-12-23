// corpo em pose de repouso: SDF da carne e dos ossos, feridas e cortes escavados
const vec3 smin3=vec3(-.92,-.03,-.20), ssz=vec3(1.84,1.90,.46);
vec2 bodySdf(int v,vec3 p){vec3 u=(p-smin3)/ssz;vec3 c=clamp(u,.001,.999);vec2 s=textureLod(tex3[nonuniformEXT(v)],c,0).rg*.12;return s+length((u-c)*ssz);}
float cutRegion(vec4 J,vec4 D,vec3 p,float n){float s=D.w>5?D.w-10:D.w;float d=-(dot(p-J.xyz,D.xyz)+n);if(abs(s)>.5)d=max(d,J.w-p.x*s);return d;} // <0 dentro da região distal

// marcos do rosto (iguais aos de src/human.cpp)
const vec3 EYE=vec3(.0329,1.6935,.0668);
float lidUp(float ax){float u=(ax-.0334)/.0118;return 1.6915+.0006*u+.0057*pow(max(0.,1-u*u),.9);}
float lidLo(float ax){float u=(ax-.0334)/.0118;return 1.6915+.0006*u-.0040*pow(max(0.,1-u*u),.6);}
float lipY(float ax){return 1.6220+.0004*smoothstep(.0,.010,ax)-.0019*smoothstep(.010,.028,ax);}

// tracos de cada uma das seis pessoas (a ordem e a de PEOPLE em src/human.cpp)
const vec3 HAIRC[6]=vec3[](vec3(.0095,.0068,.0052),vec3(.0100,.0070,.0055),vec3(.105,.100,.094),vec3(.0080,.0062,.0052),vec3(.050,.0215,.0098),vec3(.064,.040,.0225));
const vec3 IRIS[6]=vec3[](vec3(.050,.024,.011),vec3(.070,.034,.014),vec3(.110,.140,.158),vec3(.030,.015,.008),vec3(.082,.090,.052),vec3(.092,.116,.132));
const float AGE[6]=float[](.35,0.,1.,.35,.65,0.);
const float BROWT[6]=float[](1.05,.85,1.30,1.15,.90,.68);
const vec2 LIPT[6]=vec2[](vec2(1.,1.),vec2(1.25,1.25),vec2(.70,.80),vec2(1.35,1.40),vec2(.62,.75),vec2(.95,1.05)); // altura do labio de cima e de baixo
const vec4 OLHO[6]=vec4[](vec4(-.0008,.96,.06,0),vec4(.0010,1.09,.10,0),vec4(-.0004,.90,-.16,-.0010),vec4(.0016,1.0,.05,0),vec4(-.0018,.93,-.07,-.0006),vec4(.0004,1.12,-.03,.0006)); // afastamento, tamanho, inclinacao, altura
const vec4 TRACO[6]=vec4[](vec4(1.,0,-.0010,.05),vec4(1.04,.0010,.0020,.10),vec4(1.02,-.0020,-.0010,-.22),vec4(1.17,0,-.0008,.12),vec4(.94,-.0022,-.0018,.16),vec4(.86,.0016,.0026,-.08)); // largura e altura da boca, altura e inclinacao da sobrancelha
