#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
// GTAO por fatias de horizonte
float dz(vec2 u){return pc.F.misc.w/max(textureLod(tex[T_DEP],u,0).r,1e-5);}
vec3 vp(vec2 u){float z=dz(u);return vec3((u.x*2-1)/pc.F.proj[0][0]*z,(1-2*u.y)/pc.F.proj[1][1]*z,-z);}
void main(){float d=textureLod(tex[T_DEP],uv,0).r;if(d<=0){o=vec4(1);return;}vec3 p=vp(uv);p*=.9985;vec3 V=normalize(-p);vec3 N=normalize(mat3(pc.F.view)*textureLod(tex[T_NRM],uv,0).xyz);
 float R=.55*pc.F.proj[1][1]*.5/-p.z;R=min(R,.22);float n0=ign(gl_FragCoord.xy+5.588238*mod(pc.F.misc.y,64.)),n1=fract(n0*7.13+pc.F.misc.y*.618);float s=0;
 for(int k=0;k<3;k++){float a=(k+n0)*PI/3;vec2 dr=vec2(cos(a),sin(a));vec3 D=vec3(dr,0);vec3 od=D-V*dot(D,V);vec3 ax=normalize(cross(od,V));vec3 pn=N-ax*dot(N,ax);float pl=length(pn)+1e-5;float g=sign(dot(od,pn))*acos(clamp(dot(pn,V)/pl,-1,1));
  float h[2];for(int b=0;b<2;b++){float sg=b*2-1.;float lo=cos(g+sg*PI*.5);float c=lo;for(int j=0;j<5;j++){float t=(j+n1)/5;t*=t;vec2 u=uv+sg*vec2(dr.x*pc.F.res.y/pc.F.res.x,-dr.y)*max(t*R,pc.F.res.w*(j+1));if(any(notEqual(u,clamp(u,0,1))))break;vec3 q=vp(u)-p;float l=length(q);c=max(c,mix(lo,dot(q/l,V),sat(1-(l*l)/(.6*.6))));}h[b]=acos(clamp(c,-1,1));}
  float h0=g+max(-h[0]-g,-PI*.5),h1=g+min(h[1]-g,PI*.5);s+=pl*((cos(g)+2*h0*sin(g)-cos(2*h0-g))+(cos(g)+2*h1*sin(g)-cos(2*h1-g)))*.25;}
 o=vec4(pow(sat(s/3),1.35));}
