#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) out vec2 q;layout(location=1) flat out vec4 col;layout(location=2) flat out vec4 par;layout(location=3) out float vz;
void main(){V4Ref D=V4Ref(pc.A);vec4 a=D.v[gl_InstanceIndex*3];col=D.v[gl_InstanceIndex*3+1];par=D.v[gl_InstanceIndex*3+2];const vec2 c[6]=vec2[](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));q=c[gl_VertexIndex];
 vec3 x=vec3(pc.F.view[0][0],pc.F.view[1][0],pc.F.view[2][0]),y=vec3(pc.F.view[0][1],pc.F.view[1][1],pc.F.view[2][1]);float s=sin(par.y),k=cos(par.y);vec2 r=mat2(k,s,-s,k)*q;vec3 w=a.xyz+(x*r.x+y*r.y)*a.w;
 if(par.x<1.5){vec3 E=giSample(pc.F,a.xyz,vec3(0,1,0));for(int i=0;i<int(pc.F.fx2.x);i++){Light l=pc.F.L[i];vec3 L;float d;float t=spotAtt(l,a.xyz,L,d);if(t>0)E+=l.colI.rgb*t*.38*shadow1(l,a.xyz);}col.rgb*=E/(1.+.55*dot(E,vec3(.33)));}
 vec4 h=pc.F.vp*vec4(w,1);vz=h.w;gl_Position=h;}
