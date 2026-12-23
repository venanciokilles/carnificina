#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec3 p;
void main(){gl_Position=pc.F.L[pc.i.x].vp*(InstRef(pc.A).i[gl_InstanceIndex].m*vec4(p,1));}
