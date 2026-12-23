#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "rt.glsl"
// luz difusa rebatida: 2 raios por pixel em meia resolucao + acumulo temporal. a = profundidade
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;layout(location=1) out vec4 oN;
void main(){ivec2 hp=ivec2(gl_FragCoord.xy),ip=min(hp*2,ivec2(pc.F.res.xy)-1);float d=texelFetch(tex[T_DEP],ip,0).r;if(d<=0){o=vec4(0);oN=vec4(0);return;}oN=texelFetch(tex[T_NRM],ip,0);
 vec2 u=(vec2(ip)+.5)*pc.F.res.zw;vec3 p=worldPos(pc.F,u,d),n=normalize(texelFetch(tex[T_NRM],ip,0).xyz);float z=pc.F.misc.w/d;
 vec3 T=normalize(cross(n,abs(n.y)<.9?vec3(0,1,0):vec3(1,0,0))),B=cross(n,T);float fr=mod(pc.F.misc.y,256.);vec2 h0=vec2(ign(vec2(hp)),h12(vec2(hp)+.5));vec3 s=vec3(0);
 for(int i=0;i<2;i++){vec2 x=fract(h0+(fr*2.+i)*vec2(.7548777,.5698403));float r=sqrt(x.x),a=2*PI*x.y;vec3 w=T*(r*cos(a))+B*(r*sin(a))+n*sqrt(1-x.x);vec4 h=traceScene(p+n*(.006+z*.001),w,40.,vec3(0));vec3 L=h.a<0?vec3(0):h.rgb;s+=L*min(1.,6./max(max(L.r,max(L.g,L.b)),1e-4));}
 s*=.5;
 vec2 v=texelFetch(tex[T_VEL],ip,0).xy,pu=u-v;vec2 HR=floor(pc.F.res.xy*.5);vec2 q=pu*pc.F.res.xy*.5-.25-.0;ivec2 b=ivec2(floor(q));vec2 f=fract(q);vec4 hs=vec4(0);
 vec4 pc0=pc.F.prevVP*vec4(p,1);float pz=pc0.w; // corpos em movimento: tolerancia maior
 float tol=.04+.6*(1-abs(dot(n,normalize(pc.F.cam.xyz-p))))*.15+(texelFetch(tex[T_VEL],ip,0).z>.25?.05:0);
 if(pc.p.x<.5&&all(equal(pu,clamp(pu,0,1))))for(int y=0;y<2;y++)for(int x=0;x<2;x++){ivec2 c=b+ivec2(x,y);if(any(lessThan(c,ivec2(0)))||any(greaterThanEqual(c,ivec2(HR))))continue;vec4 t=texelFetch(tex[pc.i.x],c,0);if(abs(t.a-pz)>tol*pz)continue;float w=(x==0?1-f.x:f.x)*(y==0?1-f.y:f.y)+1e-3;hs+=vec4(t.rgb,1)*w;}
 vec3 c;if(hs.a>.01)c=mix(hs.rgb/hs.a,s,.055);else c=mix(giSample(pc.F,p,n),s,.35);
 if(any(isnan(c)))c=vec3(0);o=vec4(c,z);}
