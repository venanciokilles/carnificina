#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) out vec2 q;layout(location=1) flat out vec4 col;layout(location=2) flat out uvec2 g;
void main(){V4Ref D=V4Ref(pc.A);vec4 a=D.v[gl_InstanceIndex*3];col=D.v[gl_InstanceIndex*3+1];g=floatBitsToUint(D.v[gl_InstanceIndex*3+2].xy);const vec2 c[6]=vec2[](vec2(0,0),vec2(1,0),vec2(1,1),vec2(0,0),vec2(1,1),vec2(0,1));q=c[gl_VertexIndex];vec2 p=(a.xy+q*a.zw)*pc.p.xy;gl_Position=vec4(p.x*2-1,1-p.y*2,0,1);}
