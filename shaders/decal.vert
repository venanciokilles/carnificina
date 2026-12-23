#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) flat out vec3 P;layout(location=1) flat out mat3 T;layout(location=4) flat out vec4 par;layout(location=5) flat out vec3 sz;
void main(){V4Ref D=V4Ref(pc.A);vec4 a=D.v[gl_InstanceIndex*3],n=D.v[gl_InstanceIndex*3+1];par=D.v[gl_InstanceIndex*3+2];P=a.xyz;
 vec3 u=abs(n.y)<.9?vec3(0,1,0):vec3(0,0,1);vec3 x=normalize(cross(u,n.xyz)),y=cross(n.xyz,x);float c=cos(n.w),s=sin(n.w);T=mat3(x*c+y*s,y*c-x*s,n.xyz);
 float age=pc.F.misc.x-par.z;float g=par.w>0?mix(.22,1.,1-exp(-age*2.6/par.w)):1;sz=vec3(a.w*g,a.w*g,min(a.w*.5,.07)+.01);if(par.x==1)sz.xy=vec2(a.w);
 int i=gl_VertexIndex;const int ix[36]=int[](0,2,1,1,2,3,4,5,6,5,7,6,0,1,4,1,5,4,2,6,3,3,6,7,0,4,2,2,4,6,1,3,5,3,7,5);int k=ix[i];vec3 v=vec3(k&1,(k>>1)&1,(k>>2)&1)*2-1;
 gl_Position=pc.F.vp*vec4(P+T*(v*sz),1);}
