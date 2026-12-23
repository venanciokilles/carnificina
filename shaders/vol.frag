#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
void main(){float d=max(textureLod(tex[T_DEP],uv,0).r,.002);vec3 w=worldPos(pc.F,uv,d),c=pc.F.cam.xyz;vec3 r=w-c;float L=min(length(r),30.);r=normalize(r);float j=ign(gl_FragCoord.xy+5.588238*mod(pc.F.misc.y,64.));const int N=18;vec3 s=vec3(0);float T=1,pt=0;
 uint lz=0;for(int k=0;k<int(pc.F.fx2.x);k++){vec3 d=pc.F.L[k].posR.xyz-c;d-=r*clamp(dot(d,r),0.,L);if(dot(d,d)<=pc.F.L[k].posR.w*pc.F.L[k].posR.w*1.001)lz|=1u<<k;}
 for(int i=0;i<N;i++){float t=(i+j)/N;t=t*t*L*.55+t*L*.45;float dt=max(t-pt,.001);pt=t;vec3 p=c+r*t;float den=.0052*(.45+1.1*vn(p*.9+vec3(pc.F.misc.x*.12,0,pc.F.misc.x*.07)))*(1+.8*exp(-p.y*1.6));vec3 E=giSample(pc.F,p,vec3(0,1,0))*.35;
  for(int k=0;k<int(pc.F.fx2.x);k++){if((lz>>k&1u)==0)continue;Light l=pc.F.L[k];vec3 Ld;float D;float a=spotAtt(l,p,Ld,D);if(a<=0)continue;float g=.45,mu=dot(r,Ld);float ph=(1-g*g)/(4*PI*pow(1+g*g-2*g*mu,1.5));E+=l.colI.rgb*a*min(ph,1.)*2.2*shadow1(l,p);}
  s+=T*E*den*dt;T*=exp(-den*dt);}
 o=vec4(s,T);}
