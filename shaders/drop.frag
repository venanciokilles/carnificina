#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "gbuf.glsl"
layout(location=0) in vec2 q;layout(location=1) in vec3 wp;layout(location=2) in mat3 B;layout(location=5) in vec4 cc;layout(location=6) in vec4 cp;layout(location=7) flat in float sd;
void main(){vec2 p=q;float cab=.42+.30*fract(sd*7.3);p.x*=1.25+2.6*sat((-p.y+cab-.2)*.9)*fract(sd*3.7)+.9*sat(p.y)+.22*sin(p.y*9+sd*20);p+=(.5-vec2(vn(vec3(q*2,sd*50)),vn(vec3(q*2,sd*50+9))))*.35;float l=dot(p,p);if(l>.85)discard;vec3 n=normalize(B*vec3(p,sqrt(max(0,1-l))));gout(bloodCol(.3+.5*sd)*.8,n,.10,0,0,.5,cc,cp);}
