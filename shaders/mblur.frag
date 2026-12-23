#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
// obturador rapido (1/260 s), seja qual for o FPS
vec2 vel(vec2 u){ivec2 q=clamp(ivec2(u*pc.F.res.xy),ivec2(0),ivec2(pc.F.res.xy)-1);return texelFetch(tex[T_VEL],q,0).xy;}
void main(){vec3 c0=textureLod(tex[pc.i.x],uv,0).rgb;float sc=clamp(.0038/max(pc.F.misc.z,.002),0,2.5);if(pc.p.x>.5){o=vec4(c0,1);return;}
 // maior velocidade da vizinhanca, para borrar tambem a borda do que se move
 vec2 v=vel(uv);float m=dot(v,v);for(int i=0;i<8;i++){float a=i*.785+ign(gl_FragCoord.xy)*.7;vec2 q=vel(uv+vec2(cos(a),sin(a)*pc.F.res.x*pc.F.res.w)*(i%2==0?.006:.014));float l=dot(q,q);if(l>m){m=l;v=q;}}
 v*=sc;float L=length(v*pc.F.res.xy);if(L<1.){o=vec4(c0,1);return;}v*=min(1.,30./L);float j=ign(gl_FragCoord.xy+5.588*mod(pc.F.misc.y,64.))-.5;float zc=texelFetch(tex[T_DEP],ivec2(gl_FragCoord.xy),0).r;vec2 vc=vel(uv)*sc;float lc=length(vc*pc.F.res.xy);
 vec4 s=vec4(c0,1)*.6;for(int i=0;i<11;i++){float t=(i+.5+j)/11.-.5;vec2 u=uv+v*t;if(any(notEqual(u,clamp(u,0,1))))continue;float z=textureLod(tex[T_DEP],u,0).r;float ls=length(vel(u)*sc*pc.F.res.xy),dist=abs(t)*L;
  float w=max(z>=zc*.96?sat(ls*.5-dist+1.):0.,sat(lc*.5-dist+1.)*(z<=zc*1.04?1.:.0));s+=vec4(min(textureLod(tex[pc.i.x],u,0).rgb,vec3(40)),1)*w;}
 o=vec4(s.rgb/s.a,1);}
