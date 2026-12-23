#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "body.glsl"
layout(location=0) in vec3 rp;layout(location=1) flat in int id;
void main(){CharRef C=CharRef(pc.A);int nc=int(C.c[id].info.y),nw=int(C.c[id].info.x);for(int k=0;k<nw;k++){vec4 w=C.c[id].w[k];vec3 d=rp-w.xyz;if(dot(d,d)<w.w*w.w)discard;}
 for(int k=0;k<nc;k++){vec4 J=C.c[id].cj[k],D=C.c[id].cd[k];float r=cutRegion(J,D,rp,0);if(D.w>5?r>0:r<0)discard;}}
