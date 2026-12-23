#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec3 p;layout(location=1) in vec3 n;layout(location=2) in float mat;
invariant gl_Position;layout(location=0) out vec3 wp;layout(location=1) out vec3 wn;layout(location=2) out vec3 lp;layout(location=3) out vec3 ln;layout(location=4) flat out int m;layout(location=5) out vec4 cc;layout(location=6) out vec4 cp;layout(location=7) flat out int id;
void main(){Inst I=InstRef(pc.A).i[gl_InstanceIndex];id=gl_InstanceIndex;vec4 w=I.m*vec4(p,1);wp=w.xyz;wn=normalize(mat3(I.m)*n);lp=p;ln=n;m=I.par.z>0?int(I.par.z):int(mat+.5);
 cc=pc.F.vpNJ*w;cp=pc.F.prevVP*(I.pm*vec4(p,1));gl_Position=pc.F.vp*w;}
