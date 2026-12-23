#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "rt.glsl"
// reflexo: marcha na tela e, se nao achar, raio na cena
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
float NJ;
vec3 fallback(vec3 p,vec3 r){
#ifdef RT
 vec4 h=traceScene(p,r,50.,vec3(9.5,9.8,10)*1.2);if(h.a>0)return h.rgb;
#endif
 return giSample(pc.F,p,r)*.32;}
vec3 reflection(vec3 p,vec3 n,vec3 V,float r){vec2 x=h22(gl_FragCoord.xy+mod(pc.F.misc.y,64.)*vec2(17.3,9.1));float a=r*r;float ph=2*PI*x.x,ct=sqrt((1-x.y*.8)/(1+(a*a-1)*x.y*.8)),st=sqrt(max(0,1-ct*ct));vec3 T=normalize(cross(n,abs(n.y)<.9?vec3(0,1,0):vec3(1,0,0)));vec3 H=normalize(n*ct+(T*cos(ph)+cross(n,T)*sin(ph))*st);vec3 R=reflect(-V,H);if(dot(R,n)<.01)R=reflect(-V,n);
 vec3 s=vec3(0);float f=0;float t=.03+.02*NJ,st_=.07;vec4 h0=pc.F.vpNJ*vec4(p,1),hr=pc.F.vpNJ*vec4(R,0);for(int i=0;i<30;i++){vec4 h=h0+hr*t;if(h.w<.05)break;vec2 u=vec2(h.x/h.w*.5+.5,.5-h.y/h.w*.5);if(any(notEqual(u,clamp(u,0,1))))break;float z=pc.F.misc.w/max(textureLod(tex[T_DEP],u,0).r,1e-5);float dl=h.w-z;
  if(dl>0){if(dl<min(st_*1.6,.45)+.05){float lo=t-st_,hi=t;for(int k=0;k<5;k++){float m=(lo+hi)*.5;h=h0+hr*m;u=vec2(h.x/h.w*.5+.5,.5-h.y/h.w*.5);z=pc.F.misc.w/max(textureLod(tex[T_DEP],u,0).r,1e-5);if(h.w>z)hi=m;else lo=m;}
    if(abs(h.w-z)>.03+.015*z){t+=st_*(.7+.6*NJ);st_*=1.115;continue;}
    vec4 c=pc.F.prevVP*vec4(p+R*hi,1);vec2 pu=vec2(c.x/c.w*.5+.5,.5-c.y/c.w*.5);vec2 e=smoothstep(vec2(0),vec2(.06),pu)*smoothstep(vec2(0),vec2(.06),1-pu);f=e.x*e.y;s=min(textureLod(tex[pc.i.x],pu,0).rgb,vec3(12));float dm=0;for(int k=0;k<5;k++){vec2 w=k==4?vec2(0):vec2((k&1)*2-1,(k&2)-1)*3./pc.F.res.xy;dm=max(dm,textureLod(tex[T_DEP],clamp(pu+w,0,1),0).r);}if(c.w-pc.F.misc.w/max(dm,1e-5)>.10*c.w+.05)f=0; /* borda de algo mais perto: a cor seria a dele */ break;}}
  t+=st_*(.7+.6*NJ);st_*=1.115;}
 return f>.99?s:mix(fallback(p+n*.01,R),s,f);} // um so raio, fora do laco: dentro dele a placa perdia o ritmo
void main(){o=vec4(0);ivec2 ip=ivec2(gl_FragCoord.xy);float d=texelFetch(tex[T_DEP],ip,0).r;vec3 n=normalize(texelFetch(tex[T_NRM],ip,0).xyz);vec3 m=texelFetch(tex[T_MAT],ip,0).rgb;float r=rugos(m.r,n);if(d<=0||m.b>.5||!(r<.55))return;
 vec3 alb=texelFetch(tex[T_ALB],ip,0).rgb;alb*=alb;float flag=texelFetch(tex[T_VEL],ip,0).z;vec3 p=worldPos(pc.F,uv,d),V=normalize(pc.F.cam.xyz-p);NJ=ign(gl_FragCoord.xy+5.588238*mod(pc.F.misc.y,64.));
 float sm=1-sat(m.b/.45),nv=max(dot(n,V),.02);vec3 f0=mix(vec3(flag>.75?.045:.04),alb,m.g);if(!reflVe(refletancia(f0,r,nv)*sm,r))return;
 vec3 e=reflection(p,n,V,r);if(any(isnan(e))||any(isinf(e)))e=vec3(0);o=vec4(min(e,vec3(500)),1);}
