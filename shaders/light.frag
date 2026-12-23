#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
#ifdef RT
#define GIAO .8
#else
#define GIAO 1.
#endif
float NJ;
float shadowSoft(Light l,vec3 p,vec3 n,float D){if(l.sh.x<0)return 1;vec4 h=l.vp*vec4(p+n*(.006+.0035*D),1);if(h.w<=0)return 1;h.xyz/=h.w;vec2 u=vec2(h.x*.5+.5,.5-h.y*.5);if(any(notEqual(u,clamp(u,0,1))))return 1;
 float zr=linSh(l,h.z);float f=length(vec3(l.vp[0][0],l.vp[1][0],l.vp[2][0]))*.5;float sr=l.sh.y*f/zr;float zb=0,nb=0;float a0=NJ*2*PI;
 for(int i=0;i<8;i++){float r=sqrt((i+.5)/8),a=a0+i*2.39996;float z=linSh(l,textureLod(shRaw,vec3(u+vec2(cos(a),sin(a))*r*sr,l.sh.x),0).r);if(z<zr-.02-.01*zr){zb+=z;nb++;}}
 if(nb==0)return 1;zb/=nb;float pr=clamp((zr-zb)/zb*l.sh.y*f/zr,.0007,.03);float s=0;
 for(int i=0;i<12;i++){float r=sqrt((i+.5)/12),a=a0+i*2.39996;s+=textureGrad(shCmp,vec4(u+vec2(cos(a),sin(a))*r*pr,l.sh.x,h.z-.00025-pr*.012),vec2(0),vec2(0));}return s/12;}
vec3 F0f(vec3 f,float x){return f+(1-f)*pow(1-x,5);}
void main(){ivec2 ip=ivec2(gl_FragCoord.xy);float d=texelFetch(tex[T_DEP],ip,0).r;if(d<=0){o=vec4(0,0,0,1);return;}
 vec3 alb=texelFetch(tex[T_ALB],ip,0).rgb;alb*=alb;vec3 n=normalize(texelFetch(tex[T_NRM],ip,0).xyz);vec3 m=texelFetch(tex[T_MAT],ip,0).rgb;float flag=texelFetch(tex[T_VEL],ip,0).z;vec3 p=worldPos(pc.F,uv,d),V=normalize(pc.F.cam.xyz-p);NJ=ign(gl_FragCoord.xy+5.588238*mod(pc.F.misc.y,64.));
 float sm=1-sat(m.b/.45);if(m.b>.5){o=vec4(alb*13.,1);return;}
 float zc=1/d,ao=0,wt=0;for(int y=-1;y<=2;y++)for(int x=-1;x<=2;x++){ivec2 q=clamp(ip+ivec2(x,y)*2-1,ivec2(0),ivec2(pc.F.res.xy)-1);float z=1/max(texelFetch(tex[T_DEP],q,0).r,1e-6);float w=exp(-abs(z-zc)/zc*60.);ao+=w*texelFetch(tex[T_AO],q/1,0).r;wt+=w;}ao/=max(wt,1e-4);
 float r=rugos(m.r,n);float a=r*r;float nv=max(dot(n,V),.02);vec3 f0=mix(vec3(flag>.75?.045:.04),alb,m.g),df=alb*(1-m.g);bool sss=flag>.75;
 vec3 D_=vec3(0),S=vec3(0);
 for(int k=0;k<int(pc.F.fx2.x);k++){Light l=pc.F.L[k];vec3 L;float D;float at=spotAtt(l,p,L,D);if(at<=0)continue;float nl=dot(n,L);if(nl<=(sss?-.22:0.))continue;float sh=shadowSoft(l,p,n,D);if(sh<=0)continue;vec3 E=l.colI.rgb*at*sh;
  float nlp=sat(nl);{float hv=sat(dot(V,normalize(L+V)));float f9=.5+2*r*hv*hv;E*=1;D_+=(sss?vec3(0):E*nlp*(1+(f9-1)*pow(1-nlp,5))*(1+(f9-1)*pow(1-nv,5)));}if(sss){vec3 w=vec3(.13,.065,.05);vec3 t=clamp((nl+w)/((1+w)*(1+w)),0,1);D_+=E*t;}
  if(nl>0){vec3 H=normalize(L+V);float a2=clamp(a+l.sh.y/(D*3),0,1);float nh=sat(dot(n,H));S+=E*nl*D_GGX(nh,max(a,.02))*V_Smith(nl,nv,a2)*F0f(f0,sat(dot(V,H)))*(PI*sm*mix(1.,(a*a)/(a2*a2),.6));}}
 vec3 gi0=giSample(pc.F,p,n),gi=gi0;float gk=1;
#ifdef RT
 {vec4 g=vec4(0);vec2 q=gl_FragCoord.xy*.5-.5;ivec2 b=ivec2(floor(q));vec2 f=fract(q);ivec2 hs=ivec2(floor(pc.F.res.xy*.5))-1;for(int y=0;y<2;y++)for(int x=0;x<2;x++){ivec2 c=clamp(b+ivec2(x,y),ivec2(0),hs);vec4 t=texelFetch(tex[T_GI],c,0);float w=((x==0?1-f.x:f.x)*(y==0?1-f.y:f.y)+.02)*exp(-abs(t.a-zc*pc.F.misc.w)/(zc*pc.F.misc.w)*40.)*pow(sat(dot(n,texelFetch(tex[T_GN],c,0).xyz)),4.)+1e-5;g+=vec4(t.rgb,1)*w;}gi=g.rgb/g.a;
  // o relevo fino volta pela razao das sondas (normal do pixel / normal vizinha)
  gk=clamp((dot(gi,vec3(.33))+.002)/(dot(gi0,vec3(.33))+.002),.05,4.);}
#endif
vec3 aom=max(vec3(ao),((2.04*alb-.33)*ao+(-4.80*alb+.64))*ao*ao+(2.76*alb+.69)*ao);
 // refletancia especular integrada (Karis): sem o contorno de verniz do Schlick puro
 vec3 Fr=refletancia(f0,r,nv)*sm;df*=1-Fr;
 vec3 c=df*(D_/1.*mix(vec3(1),aom,.35)+gi*mix(vec3(1),aom,GIAO));
 // clarão indireto do disparo
 float mf=pc.F.fx.y;if(mf>0){vec3 q=pc.F.cam.xyz+vec3(0,-.1,0)-p;float D=dot(q,q);c+=df*vec3(3.2,1.8,.8)*mf*(.35+.65*sat(dot(n,normalize(q))))*ao/(D+1.5);}
 if(sm<.5&&!sss)c+=alb*(D_*.5+gi*ao)*pow(1-nv,4)*.30; // penugem do tecido
 vec3 env;if(r<.55&&reflVe(Fr,r)){env=texelFetch(tex[T_RFL],ip,0).rgb;env=mix(env,giSample(pc.F,p,reflect(-V,n))*.5*gk,smoothstep(.40,.55,r));}else env=giSample(pc.F,p,reflect(-V,n))*.5*gk;
 float so=sat(pow(nv+ao,exp2(-16*a-1))-1+ao);c+=S+env*Fr*so;
 vec4 v=vec4(0);float vw=0;vec2 vr=floor(pc.F.res.xy*.5),vu=uv*vr-.5;ivec2 vb=ivec2(floor(vu));vec2 vf=fract(vu);for(int y=-1;y<=2;y++)for(int x=-1;x<=2;x++){ivec2 q=clamp(vb+ivec2(x,y),ivec2(0),ivec2(vr)-1);float z=1/max(texelFetch(tex[T_DEP],min(q*2,ivec2(pc.F.res.xy)-1),0).r,1e-6);vec2 g=vec2(x,y)-vf;float w=exp(-dot(g,g)*.55)*(exp(-abs(z-zc)/zc*12.)+1e-3);v+=w*texelFetch(tex[T_VOL],q,0);vw+=w;}v/=vw;
 c=c*v.a+v.rgb;if(any(isnan(c))||any(isinf(c)))c=vec3(0);o=vec4(min(c,vec3(200)),1);}
