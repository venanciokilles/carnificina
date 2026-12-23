#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
layout(location=0) in vec2 uv;layout(location=0) out vec4 o;
vec3 agx(vec3 v){const mat3 A=mat3(.842479062253094,.0423282422610123,.0423756549057051,.0784335999999992,.878468636469772,.0784336,.0792237451477643,.0791661274605434,.879142973793104);const mat3 I=mat3(1.19687900512017,-.0528968517574562,-.0529716355144438,-.0980208811401368,1.15190312990417,-.0980434501171241,-.0990297440797205,-.0989611768448433,1.15107367264116);
 v=A*v;v=clamp(log2(max(v,1e-10)),-12.47393,4.026069);v=(v+12.47393)/16.5;vec3 x2=v*v,x4=x2*x2;v=15.5*x4*x2-40.14*x4*v+31.96*x4-6.868*x2*v+.4298*x2+.1191*v-.00232;
 float l=dot(v,vec3(.2126,.7152,.0722));v=pow(max(v,0),vec3(1.22));v=l+(v-l)*1.0;return clamp(I*v,0,1);}
vec3 src(vec2 u){return textureLod(tex[pc.i.x],u,0).rgb;}
vec3 cub(vec2 u){vec2 S=pc.F.res.xy,p=u*S,c=floor(p-.5)+.5,f=p-c;vec2 w0=f*(-.5+f*(1-.5*f)),w1=1+f*f*(-2.5+1.5*f),w2=f*(.5+f*(2-1.5*f)),w3=f*f*(-.5+.5*f),w=w1+w2;vec2 a=(c-1)/S,d=(c+2)/S,b=(c+w2/w)/S;
 vec4 r=vec4(src(b),1)*w.x*w.y+vec4(src(vec2(b.x,a.y)),1)*w.x*w0.y+vec4(src(vec2(a.x,b.y)),1)*w0.x*w.y+vec4(src(vec2(d.x,b.y)),1)*w3.x*w.y+vec4(src(vec2(b.x,d.y)),1)*w.x*w3.y;return max(r.rgb/r.a,0);}
void main(){vec4 fx=pc.F.fx;vec2 c0=uv-.5;float asp=pc.F.res.x/pc.F.res.y;float r2=dot(c0*vec2(asp,1),c0*vec2(asp,1))/(asp*asp+1)*2.;
 // olho de peixe da bodycam: projecao por angulo, com o centro ampliado e a borda comprimida
 const float TH=.62;float rr=length(c0*vec2(asp,1))/(.5*sqrt(asp*asp+1));float k0=rr>1e-3?tan(TH*rr)/(rr*tan(TH)):TH/tan(TH);
 vec2 c=c0*k0*.985;c.x-=clamp(pc.F.fx2.w*.0065,-.05,.05)*(uv.y-.5);vec2 U=clamp(c+.5,.0005,.9995);r2=dot(c0,c0); // sensor le linha a linha: inclina ao virar rapido
 vec2 ab=c*r2*.0022*(1+2.*fx.x);vec3 h=cub(U),h0=src(U);h.r=max(h.r+src(U+ab).r-h0.r,0);h.b=max(h.b+src(U-ab).b-h0.b,0);
 vec2 t=pc.F.res.zw;vec3 bl=(src(U+vec2(t.x,0))+src(U-vec2(t.x,0))+src(U+vec2(0,t.y))+src(U-vec2(0,t.y)))*.25;vec3 dt=h-bl;h=max(h+clamp(dt*.42,-h*.25,h*.25+.01),0);
 vec3 gl=textureLod(tex[T_BLOOM],U,0).rgb,gw=textureLod(tex[T_BLOOM+3],U,0).rgb;h=mix(h,gl,.028)+min(max(gw-1.6,0),6.)*vec3(.016,.007,.004); // halo quente do sensor
 // gordura e poeira no vidro: so aparecem contra a luz
 {vec2 u=uv*vec2(asp,1);float sm=smoothstep(.45,.85,vn(vec3(u*2.3,4))*.7+vn(vec3(u*vec2(9,3),8))*.3);h+=min(max(gw-.25,0),4.)*(.010+.045*sm);}
 h*=fx.z*texelFetch(tex[pc.i.y],ivec2(0),0).r;h*=pow(1/(1+r2*.75),2.)*smoothstep(1.0,.80,rr);
 // sangue na lente quando fere ou mata de perto
 float b=pc.F.fx2.y;if(b>.01){vec2 u=uv*vec2(pc.F.res.x/pc.F.res.y,1);float k=0;for(int i=0;i<3;i++){vec2 g=u*(3.+i*3.7)+pc.F.fx2.z*(7.+i);vec2 id=floor(g);float q=h12(id+floor(pc.F.fx2.z*100.)+i*17.);vec2 o=.3+.4*h22(id+i*9.+pc.F.fx2.z);if(q<.26){vec2 d=fract(g)-o;d.x*=1.25;float R=.05+.20*fract(q*31.);d+=(vec2(vn(vec3(g*5.,1)),vn(vec3(g*5.,7)))-.5)*R*.7;float l=length(d)/R;k=max(k,smoothstep(1.,.45,l));vec2 rf=d*smoothstep(1.,.2,l);if(l<1.)h=mix(h,src(U-rf*.12),.6*b);}}
  k*=smoothstep(.015,.22,r2)*min(b*1.3,1.);h=mix(h,h*vec3(.36,.018,.014)+vec3(.0035,0,0),k*.90);}
 h=mix(h,vec3(dot(h,vec3(.3,.6,.1)))*vec3(1.1,.32,.28),fx.w*smoothstep(.02,.45,r2)*.8);h+=vec3(.035,.0,.0)*fx.x*smoothstep(.08,.5,r2);
 vec3 v=agx(h*1.12);v=mix(v,v*v*(3-2*v),.62);v=mix(vec3(dot(v,vec3(.3,.6,.1))),v,.86)*vec3(.985,1.0,.985);v=mix(v,vec3(1),smoothstep(.80,1.,max(v.r,max(v.g,v.b)))*.35);v=max(v-.010,0)*1.0101;float g=h12(gl_FragCoord.xy+mod(pc.F.misc.y,97.)*13.7)-.5;
 // ruido de sensor: mais forte nas sombras, com um pouco de croma e grao fino
 float fr=mod(pc.F.misc.y,61.);vec2 gp=gl_FragCoord.xy;vec3 gn=vec3(vn(vec3(gp,fr*3.1)),vn(vec3(gp+37.,fr*3.1)),vn(vec3(gp+91.,fr*3.1)))-.5;gn=mix(vec3(gn.g),gn,.35);float lu=dot(v,vec3(.3,.6,.1));v+=(gn*.026+g*.010)*mix(1.,.30,smoothstep(.05,.7,lu))*smoothstep(-.02,.06,lu);o=vec4(clamp(v,0,1),1);}
