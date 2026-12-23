#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
vec3 Y(vec3 c){c=c/(1+max(c.r,max(c.g,c.b)));return vec3(dot(c,vec3(.25,.5,.25)),dot(c,vec3(.5,0,-.5)),dot(c,vec3(-.25,.5,-.25)));}
vec3 iY(vec3 c){vec3 r=vec3(c.x+c.y-c.z,c.x+c.z,c.x-c.y-c.z);r=max(r,0);return r/max(1-max(r.r,max(r.g,r.b)),1e-3);}
vec3 cat(sampler2D t,vec2 u){vec2 S=pc.F.res.xy,p=u*S,c=floor(p-.5)+.5,f=p-c;vec2 w0=f*(-.5+f*(1-.5*f)),w1=1+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2-1.5*f)),w3=f*f*(-.5+.5*f),w12=w1+w2;vec2 t0=(c-1)/S,t3=(c+2)/S,t12=(c+w2/w12)/S;
 vec4 r=vec4(textureLod(t,vec2(t12.x,t0.y),0).rgb,1)*w12.x*w0.y+vec4(textureLod(t,vec2(t0.x,t12.y),0).rgb,1)*w0.x*w12.y+vec4(textureLod(t,t12,0).rgb,1)*w12.x*w12.y+vec4(textureLod(t,vec2(t3.x,t12.y),0).rgb,1)*w3.x*w12.y+vec4(textureLod(t,vec2(t12.x,t3.y),0).rgb,1)*w12.x*w3.y;return max(r.rgb/r.a,0);}
void main(){ivec2 ip=ivec2(gl_FragCoord.xy);vec3 c=vec3(0),m1=vec3(0),m2=vec3(0);float bd=0;ivec2 bo=ivec2(0);for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){ivec2 q=clamp(ip+ivec2(x,y),ivec2(0),ivec2(pc.F.res.xy)-1);vec3 s=Y(texelFetch(tex[T_HDR],q,0).rgb);if(x==0&&y==0)c=s;m1+=s;m2+=s*s;float d=texelFetch(tex[T_DEP],q,0).r;if(d>bd){bd=d;bo=ivec2(x,y);}}
 m1/=9;vec3 sg=sqrt(max(m2/9-m1*m1,0));vec2 v=texelFetch(tex[T_VEL],clamp(ip+bo,ivec2(0),ivec2(pc.F.res.xy)-1),0).xy;if(bd<=0)v=vec2(0);vec2 pu=uv-v;float k=.07;
 if(any(notEqual(pu,clamp(pu,0,1)))||pc.p.x>0)k=1;vec3 h=Y(cat(tex[pc.i.x],pu));float g=mix(1.35,.9,sat(length(v*pc.F.res.xy)/8));vec3 e=sg*g+.0005;vec3 dlt=h-m1;vec3 u=abs(dlt/e);float mu=max(u.x,max(u.y,u.z));if(mu>1)h=m1+dlt/mu;
 o=vec4(iY(mix(h,c,k)),1);if(any(isnan(o)))o=vec4(0,0,0,1);}
