#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "gore.glsl"
layout(location=0) flat in vec3 P;layout(location=1) flat in mat3 T;layout(location=4) flat in vec4 par;layout(location=5) flat in vec3 sz;
layout(location=0) out vec4 oA;layout(location=1) out vec4 oN;layout(location=2) out vec4 oM;
float pool(vec2 u,float s){float a=length(u);vec2 d=u/max(a,1e-3);return .74+.24*(vn(vec3(d*1.6+s*9,1))-.5)+.15*(vn(vec3(d*4.2+s*5,2))-.5)+.05*(vn(vec3(u*9,s))-.5)-a;}
void main(){vec2 uv=gl_FragCoord.xy*pc.F.res.zw;float dz=texelFetch(tex[T_DEP],ivec2(gl_FragCoord.xy),0).r;if(dz<=0)discard;if(texelFetch(tex[T_VEL],ivec2(gl_FragCoord.xy),0).z>.25)discard;
 vec3 w=worldPos(pc.F,uv,dz);vec3 l=transpose(T)*(w-P)/sz;if(any(greaterThan(abs(l),vec3(1))))discard;
 vec3 gn=normalize(cross(dFdy(w),dFdx(w)));if(abs(dot(gn,T[2]))<.45)discard;
 float age=pc.F.misc.x-par.z;int ty=int(par.x);float h=0;vec2 g=vec2(0);float lod=max(0,log2(max(length(dFdx(l.xy)),length(dFdy(l.xy)))*float(textureSize(mats[0],0).x)/8.));lod=min(lod,7.);
 if(ty==3){float r=length(l.xy)*(1+.5*(vn(vec3(l.xy*5,par.y))-.5));float a=smoothstep(1.,.75,r);if(a<=0)discard;float c=smoothstep(.55,.2,r);oA=vec4(sqrt(mix(vec3(.35,.33,.30),vec3(.03),c)),a*.9);oN=vec4(normalize(T*vec3(l.xy*1.6*smoothstep(.1,.6,r),1)),a);oM=vec4(.9,0,0,a);return;}
 if(ty==0||ty==4){vec2 t=vec2(mod(par.y,4.),floor(par.y/4.));vec2 c=(t+l.xy*.5+.5)/4;h=textureLod(mats[0],vec3(c,L_SPLAT),lod).a;g=(textureLod(mats[1],vec3(c,L_SPLAT),lod).xy*2-1);h=smoothstep(.10,.42,h);}
 else if(ty==1){ // escorrido na parede
  float x=l.x*13;float hh=0;for(int k=-1;k<=1;k++){float c=floor(x)+k;float r1=h11(c+par.y*37),r2=h11(c*1.7+par.y*11);if(r1<.42||abs(c+.5)>11)continue;float L=(.25+1.55*r2*(1-abs(c)/15))*(1-exp(-age*(.25+.6*r1)));float top=1-.30*abs(l.x)-.15*r2;float y=(top-l.y);float wd=(.20+.17*r1)*(1-.35*sat(y/max(L,.01)));float cx=c+.5+.22*sin(l.y*8+r2*20);
   float b=y>0&&y<L?1.:0;float tip=length(vec2((x-cx)/wd,(y-L)/(wd*.12)));float bd=abs(x-cx)/wd;float v=max(b*smoothstep(1.,.55,bd),smoothstep(1.35,.6,tip)*step(0,y));if(v>hh){hh=v;g=vec2(sign(x-cx)*smoothstep(.2,1.,bd),0)*.6;}}h=hh;}
 else {h=smoothstep(0.,.05,pool(l.xy,par.y));float e=.02;float q=pool(l.xy,par.y);g=vec2(q-pool(l.xy+vec2(e,0),par.y),q-pool(l.xy+vec2(0,e),par.y))/e*smoothstep(.10,.0,q)*.55;}
 h*=smoothstep(1.,.75,abs(l.z));if(h<.02)discard;
 float dry=ty==2?0.:sat(age/90.)*.6;float th=ty==2?.95:h*.75;vec3 c=mix(bloodCol(th),vec3(.055,.008,.004),dry);
 if(ty==4){vec2 q=l.xy*sz.x;vec2 k=cel(q*62.+par.y*7.),k2=cel(q*150.+par.y*3.);float dn=smoothstep(.95,.15,length(l.xy));float g=smoothstep(.10,.32,k.x)*step(1.-.42*dn,k.y),g2=smoothstep(.12,.30,k2.x)*step(1.-.20*dn,k2.y);float m=max(g,g2)*step(.12,h);if(m>0){float s=fract(k.y*37.+k2.y*11.);vec3 tc=s<.42?mix(vec3(.30,.115,.10),vec3(.17,.016,.016),vn(vec3(q*600.,1))):s<.50?vec3(.38,.29,.20):s<.62?vec3(.34,.20,.075):vec3(.15,.012,.011);tc=mix(tc,vec3(.09,.003,.003),smoothstep(.35,.65,vn(vec3(q*260.,5)))*.8);
   c=mix(c,tc*(1-.35*dry),m*.92);g=mix(g*1.,1.,0.);vec2 e=vec2(dFdx(m),dFdy(m));oA=vec4(sqrt(c),.97*smoothstep(.02,.35,h));oN=vec4(normalize(T*vec3((vec2(vn(vec3(q*420.,2)),vn(vec3(q*420.,9)))-.5)*1.4*m,1)),smoothstep(.02,.35,h)*.9);oM=vec4(.16,0,0,smoothstep(.02,.35,h));return;}}
 float a=smoothstep(.02,.35,h);oA=vec4(sqrt(c),a*.97);oN=vec4(normalize(T*vec3(g*1.0,1)),a*(ty==2?.98:.72));oM=vec4(mix(ty==2?.035:.10,.5,dry),0,0,a);}
