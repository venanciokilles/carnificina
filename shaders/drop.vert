#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) out vec2 q;layout(location=1) out vec3 wp;layout(location=2) out mat3 B;layout(location=5) out vec4 cc;layout(location=6) out vec4 cp;layout(location=7) flat out float sd;
void main(){V4Ref D=V4Ref(pc.A);vec4 a=D.v[gl_InstanceIndex*2],v=D.v[gl_InstanceIndex*2+1];const vec2 c[6]=vec2[](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));q=c[gl_VertexIndex];
 vec3 V=normalize(pc.F.cam.xyz-a.xyz);float sp=length(v.xyz);vec3 d=sp>.05?v.xyz/sp:vec3(0,1,0);vec3 y=d-V*dot(d,V);float pl=length(y);y=pl>.01?y/pl:normalize(cross(V,vec3(1,0,.1)));vec3 x=cross(y,V);
 float st=1+min(sp*.0060/max(a.w,.0015),4.2)*pl;float s=max(min(a.w*.78,length(pc.F.cam.xyz-a.xyz)*.012),length(pc.F.cam.xyz-a.xyz)*.00055);wp=a.xyz+x*q.x*s+y*q.y*s*st;B=mat3(x,y,V);sd=v.w;
 cc=pc.F.vpNJ*vec4(wp,1);cp=pc.F.prevVP*vec4(wp-v.xyz*pc.F.misc.z,1);gl_Position=pc.F.vp*vec4(wp,1);}
