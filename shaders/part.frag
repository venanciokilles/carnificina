#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 q;layout(location=1) flat in vec4 col;layout(location=2) flat in vec4 par;layout(location=3) in float vz;layout(location=0) out vec4 o;
void main(){float z=pc.F.misc.w/max(texelFetch(tex[T_DEP],ivec2(gl_FragCoord.xy),0).r,1e-5);float soft=sat((z-vz)*(par.x>1.5?20.:5.))*(par.x<1.5?smoothstep(.30,1.5,vz):smoothstep(.1,.35,vz));float r=length(q);
  if(par.x>2.5){o=vec4(col.rgb*pow(sat(1-r),2.)*soft,0);return;}
 if(par.x>1.5){ // clarão da boca do cano
  float a=atan(q.y,q.x);vec2 dd=q/max(r,1e-3);float st=.12+1.0*pow(vn(vec3(dd*2.6+par.z*31.,par.z*17.)),2.2)+.25*vn(vec3(dd*7.+par.z*9.,3.));float f=pow(sat(1-r/(.35+st*.65)),1.6)+pow(sat(1-r*2.6),2.)*2.;o=vec4(col.rgb*f*soft,0);return;}
 float n=fbm(vec3(q*1.7+par.z*13,par.z*7+par.w*.6));float a=smoothstep(1.,.15,r+(n-.5)*1.1)*col.a*soft;if(par.x>.5)a*=.35+1.1*smoothstep(.35,.7,vn(vec3(q*6,par.z*40)));o=vec4(col.rgb*a,a);}
