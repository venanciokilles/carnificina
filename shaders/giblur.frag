#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
void main(){ivec2 ip=ivec2(gl_FragCoord.xy),S=ivec2(floor(pc.F.res.xy*.5));vec4 c=texelFetch(tex[pc.i.x],ip,0);if(c.a<=0){o=vec4(0);return;}vec3 n=texelFetch(tex[T_GN],ip,0).xyz;
 vec3 vp0=vec3((uv.x*2-1)/pc.F.proj[0][0],(1-2*uv.y)/pc.F.proj[1][1],-1)*c.a,vn_=normalize(mat3(pc.F.view)*n);
 vec4 s=vec4(0);const float k[3]=float[](1.,.66,.25);
 for(int y=-2;y<=2;y++)for(int x=-2;x<=2;x++){ivec2 q=ip+ivec2(x,y)*pc.i.y;if(any(lessThan(q,ivec2(0)))||any(greaterThanEqual(q,S)))continue;vec4 t=texelFetch(tex[pc.i.x],q,0);if(t.a<=0)continue;
  vec2 u=(vec2(q)+.5)/vec2(S);vec3 vq=vec3((u.x*2-1)/pc.F.proj[0][0],(1-2*u.y)/pc.F.proj[1][1],-1)*t.a;float pd=abs(dot(vq-vp0,vn_));vec3 m=texelFetch(tex[T_GN],q,0).xyz;
  float w=k[abs(x)]*k[abs(y)]*exp(-pd/(.012*c.a+.01))*pow(sat(dot(n,m)),6.);s+=vec4(t.rgb,1)*w;}
 o=vec4(s.a>1e-4?s.rgb/s.a:c.rgb,c.a);}
