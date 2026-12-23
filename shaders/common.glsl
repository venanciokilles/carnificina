#extension GL_EXT_buffer_reference : require
#extension GL_EXT_scalar_block_layout : require
#extension GL_EXT_nonuniform_qualifier : require
#extension GL_EXT_buffer_reference_uvec2 : require
#define M_FLOOR 0
#define M_TILEWALL 1
#define M_PLASTER 2
#define M_RUST 3
#define M_WOOD 4
#define M_FLOORTILE 5
#define M_CLOTH 6
#define M_FLESH 7
#define M_SKIN 8
#define M_STEEL 9
#define M_LEATHER 10
#define L_SPLAT 11
#define M_LAMP 20
#define M_BONE 21
#define M_BRASS 22
#define M_SHELLRED 23
#define M_BODY 24
#define M_GUT 25
#define M_EYE 26
#define M_BRAIN 27
#define M_PAPER 28
#define M_CARD 29
#define M_TENDAO 38
#define M_DENTE 39
#define M_ORG 40
#define M_ORGD 60
const float PI=3.14159265;
struct Light{vec4 posR; vec4 dirC; vec4 colI; mat4 vp; vec4 sh;}; // sh.x=camada, y=raio da fonte, z=near, w=far
struct Vtx{vec3 p; vec3 n; float mat; uint bone; uint w; uint mk;};
layout(buffer_reference,scalar) readonly buffer VtxRef{Vtx v[];};
layout(buffer_reference,scalar) readonly buffer IdxRef{uint i[];};
layout(buffer_reference,scalar) readonly buffer Frame{
 mat4 view,proj,vp,vpNJ,prevVP,invVP; vec4 cam; vec4 prevCam; vec4 res; vec4 misc; vec4 gridMin; vec4 gridDim; vec4 fx; vec4 fx2; Light L[16]; VtxRef wv; IdxRef wi;
};
struct Inst{mat4 m; mat4 pm; vec4 tint; vec4 par;}; // par: semente, sangue, matOverride, dinamico
struct CharInst{mat4 b[13]; mat4 pb[13]; vec4 w[24]; vec4 cj[8]; vec4 cd[8]; vec4 info; vec4 misc; vec4 pantsC; vec4 shirtC; vec4 skinC; vec4 hnd[2]; vec4 ph[2];};
layout(buffer_reference,scalar) readonly buffer InstRef{Inst i[];};
layout(buffer_reference,scalar) readonly buffer CharRef{CharInst c[];};
layout(buffer_reference,scalar) readonly buffer V4Ref{vec4 v[];};
layout(set=0,binding=0) uniform sampler2D tex[32];
layout(set=0,binding=1) uniform sampler3D tex3[8];
layout(set=0,binding=2) uniform sampler2DArray mats[2];
layout(set=0,binding=3) uniform sampler2DArrayShadow shCmp;
layout(set=0,binding=4) uniform sampler2DArray shRaw;
#define T_ALB 0
#define T_NRM 1
#define T_MAT 2
#define T_VEL 3
#define T_DEP 4
#define T_AO 5
#define T_HDR 6
#define T_HIST 7
#define T_VOL 9
#define T_BLOOM 10
#define T_GI 17
#define T_GN 24
#define T_RFL 25
float sat(float x){return clamp(x,0,1);}
float h11(float p){p=fract(p*.1031);p*=p+33.33;p*=p+p;return fract(p);}
float h12(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
vec2 h22(vec2 p){vec3 q=fract(vec3(p.xyx)*vec3(.1031,.1030,.0973));q+=dot(q,q.yzx+33.33);return fract((q.xx+q.yz)*q.zy);}
float h13(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}
float vn(vec3 p){vec3 i=floor(p),f=fract(p);f=f*f*(3-2*f);
 return mix(mix(mix(h13(i),h13(i+vec3(1,0,0)),f.x),mix(h13(i+vec3(0,1,0)),h13(i+vec3(1,1,0)),f.x),f.y),
            mix(mix(h13(i+vec3(0,0,1)),h13(i+vec3(1,0,1)),f.x),mix(h13(i+vec3(0,1,1)),h13(i+vec3(1,1,1)),f.x),f.y),f.z);}
float fbm(vec3 p){return vn(p)*.55+vn(p*2.03+7.1)*.28+vn(p*4.1+3.7)*.17;}
float ign(vec2 p){return fract(52.9829189*fract(dot(p,vec2(.06711056,.00583715))));}
vec3 lin(vec3 c){return pow(c,vec3(2.2));}
vec3 bloodCol(float thick){return mix(vec3(.105,.0032,.0026),vec3(.026,.0006,.0007),sat(thick));}
vec3 worldPos(Frame F,vec2 uv,float d){vec4 h=F.invVP*vec4(uv.x*2-1,1-2*uv.y,d,1);return h.xyz/h.w;}

const float mscale[12]=float[](.34,.42,.33,.6,.8,.5,9.,5.,9.,1.6,7.,1.);
// cada painel de azulejo comeca em outra peca, para as quebras nao se repetirem
vec2 painel(int m,vec2 u){return m==M_TILEWALL?u+floor(h22(floor(u)+3.7)*vec2(12,16))/vec2(12,16):u;}
#ifdef FRAG
void triMatG(int m,vec3 p,vec3 dx,vec3 dy,vec3 n,float sc,out vec4 A,out vec4 B,out vec3 N){ // derivadas vindas de fora: pode ser pulado dentro de um if
 p*=mscale[m]*sc;dx*=mscale[m]*sc;dy*=mscale[m]*sc; vec3 w=pow(abs(n),vec3(6)); w/=w.x+w.y+w.z;
 A=vec4(0);B=vec4(0);N=vec3(0);
 for(int a=0;a<3;a++){ if(w[a]<.02)continue;
  vec2 u=a==0?p.zy:a==1?p.xz:p.xy; vec2 ux=a==0?dx.zy:a==1?dx.xz:dx.xy, uy=a==0?dy.zy:a==1?dy.xz:dy.xy;
  u=painel(m,u);vec4 s=textureGrad(mats[0],vec3(u,m),ux,uy), t=textureGrad(mats[1],vec3(u,m),ux,uy);
  A+=s*w[a];B+=t*w[a]; vec2 q=t.xy*2-1;
  N+=w[a]*(a==0?vec3(0,q.y,q.x):a==1?vec3(q.x,0,q.y):vec3(q,0)); }
 float s=1/max(w.x*float(w.x>=.02)+w.y*float(w.y>=.02)+w.z*float(w.z>=.02),1e-3); A*=s;B*=s;
 {float fp=max(length(dx),length(dy))*2048.;float up=sat(log2(max(fp,1.))/6.);A.a=min(1.,sqrt(A.a*A.a+up*.10));}A.rgb=lin(A.rgb); N=normalize(n+N*s*1.0);
}
void triMat(int m,vec3 p,vec3 n,float sc,out vec4 A,out vec4 B,out vec3 N){triMatG(m,p,dFdx(p),dFdy(p),n,sc,A,B,N);}
#endif
float D_GGX(float nh,float a){float a2=a*a,d=nh*nh*(a2-1)+1;return a2/(PI*d*d);}
float V_Smith(float nl,float nv,float a){float k=a*.5+.0001;return .25/((nl*(1-k)+k)*(nv*(1-k)+k));}
vec3 giSample(Frame F,vec3 p,vec3 n){
 vec3 g=(p+n*.4-F.gridMin.xyz)/vec3(1,.8,1), D=F.gridDim.xyz; g=clamp(g,vec3(0),D-1);
 vec3 s=n*n,r=vec3(0);
 for(int a=0;a<3;a++){float f=a*2+(n[a]>0?0:1); r+=s[a]*textureLod(tex3[7],vec3((g.xy+.5)/D.xy,(g.z+.5+f*D.z)/(D.z*6)),0).rgb;}
 return r;}
float spotAtt(Light l,vec3 p,out vec3 Ld,out float D){
 Ld=l.posR.xyz-p; D=length(Ld); Ld/=D; if(D>l.posR.w)return 0;
 float c=dot(-Ld,l.dirC.xyz);if(l.posR.w==22.){float an=acos(clamp(c,-1,1));float hot=exp(-an*an*38.)*.95,sp=smoothstep(.60,.44,an)*(.20+.05*cos(an*46.))+.045*smoothstep(.87,.55,an);float a=sat(1-pow(D/22.,4));return 1.14*(hot+sp)*a*a/(D*D+1.7);} float a=sat(1-pow(D/l.posR.w,4)); return smoothstep(l.dirC.w,l.colI.w,c)*a*a/(D*D+(l.sh.z<.1?2.2:.05));}
float shadow1(Light l,vec3 p){ if(l.sh.x<0)return 1; vec4 h=l.vp*vec4(p,1); if(h.w<=0)return 1; h.xyz/=h.w; vec2 u=vec2(h.x*.5+.5,.5-h.y*.5);
 if(any(lessThan(u,vec2(0)))||any(greaterThan(u,vec2(1))))return 1; return textureGrad(shCmp,vec4(u,l.sh.x,h.z-.0004),vec2(0),vec2(0));}
float linSh(Light l,float z){return l.sh.z*l.sh.w/(l.sh.w-z*(l.sh.w-l.sh.z));}
// contas que a luz e o reflexo precisam fazer iguais
#ifdef FRAG
float rugos(float r,vec3 n){r=clamp(r,.035,1.);float vv=.18*min(dot(dFdx(n),dFdx(n))+dot(dFdy(n),dFdy(n)),1.);return sqrt(sqrt(min(1.,r*r*r*r+vv*.25)));}
#endif
vec3 refletancia(vec3 f0,float r,float nv){vec4 kr=r*vec4(-1,-.0275,-.572,.022)+vec4(1,.0425,1.04,-.04);float k4=min(kr.x*kr.x,exp2(-9.28*nv))*kr.x+kr.y;vec2 AB=vec2(-1.04,1.04)*k4+kr.zw;return max(f0*AB.x+AB.y,0);}
bool reflVe(vec3 Fr,float r){return max(Fr.r,max(Fr.g,Fr.b))*(1-smoothstep(.40,.55,r))>.0004;}
