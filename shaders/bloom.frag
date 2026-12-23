#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
void main(){vec2 t=pc.p.xy;vec3 s=vec3(0);
#define S(X_,Y_) min(textureLod(tex[pc.i.x],uv+vec2(X_,Y_)*t,0).rgb,vec3(60))
 if(pc.i.y==0){s=S(0,0)*.125+(S(-1,-1)+S(1,-1)+S(-1,1)+S(1,1))*.125+(S(-2,-2)+S(2,-2)+S(-2,2)+S(2,2))*.03125+(S(-2,0)+S(2,0)+S(0,2)+S(0,-2))*.0625;}
 else s=(S(0,0)*4+(S(-1,0)+S(1,0)+S(0,1)+S(0,-1))*2+S(-1,-1)+S(1,-1)+S(-1,1)+S(1,1))/16*.9;
 o=vec4(s,1);}
