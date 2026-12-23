#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) out vec4 o;
// exposicao automatica: media log ponderada no centro, adaptacao como a de uma camera
void main(){float s=0,w=0;for(int y=0;y<9;y++)for(int x=0;x<16;x++){vec2 u=(vec2(x,y)+.5)/vec2(16,9);vec2 c=(u-.5)*vec2(1.5,1.7);float k=exp(-dot(c,c)*1.6);s+=k*log2(clamp(dot(textureLod(tex[T_BLOOM+4],u,0).rgb,vec3(.25,.6,.15)),.004,30.));w+=k;}
 float a=exp2(s/w),hi=0;for(int y=0;y<5;y++)for(int x=0;x<5;x++)hi=max(hi,dot(textureLod(tex[T_BLOOM+4],.5+(vec2(x,y)-2)*vec2(.07,.10),0).rgb,vec3(.25,.6,.15)));float t=clamp(pow(.17/a,.55),.30,2.0);t=min(t,.62/max(hi,.01));t=max(t,.14);float p=texelFetch(tex[pc.i.x],ivec2(0),0).r;if(pc.p.x>.5||p<=0)p=t;float dt=pc.F.misc.z;o=vec4(mix(p,t,1-exp(-dt*(t<p?3.6:1.2))),0,0,1);}
