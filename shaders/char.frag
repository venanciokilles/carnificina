#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "body.glsl"
#include "face.glsl"
#include "gbuf.glsl"
#include "gore.glsl"
layout(depth_less) out float gl_FragDepth;
layout(location=0) in vec3 wp;layout(location=1) in vec3 rp;layout(location=2) in vec3 rn;layout(location=3) in vec4 cc;layout(location=4) in vec4 cp;layout(location=5) flat in int id;layout(location=6) in mat3 R;layout(location=9) in vec4 mask;layout(location=10) flat in float fib;layout(location=11) in vec3 mp;
CharRef C;int NW,NC,VAR,OUT;float SD;vec3 DX,DY;
vec3 warp(vec3 p){return p+(vec3(vn(p*55),vn(p*55+9),vn(p*55+21))-.5)*.026+(vec3(vn(p*150),vn(p*150+5),vn(p*150+11))-.5)*.008;}
float wounds(vec3 q){float d=1;for(int i=0;i<NW;i++){vec4 w=C.c[id].w[i];d=min(d,length(q-w.xyz)-w.w);}return d;}
// plano perpendicular ao membro (ou ao tronco) e posicao ao longo dele
vec2 plano(vec3 p,out float a){if(abs(p.x)>.215&&p.y>1.1){vec2 d=vec2(sign(p.x)*.940,-.341);a=dot(p.xy,d);return vec2(dot(p.xy,vec2(-d.y,d.x)),p.z);}a=p.y;return p.xz;}
float cuts(vec3 p,vec3 q){float d=-1;if(NC==0)return d;float n=(vn(q*32+SD)-.5)*.045+(vn(q*95)-.5)*.016;float a;vec2 l=cel(plano(p,a)*115.);n+=(l.y-.5)*.022*smoothstep(.0,.38,l.x)+(vn(q*210.)-.5)*.005; // cada feixe de musculo rasga num ponto
 for(int k=0;k<NC;k++){vec4 J=C.c[id].cj[k],D=C.c[id].cd[k];bool keep=D.w>5;float r=cutRegion(J,D,p,keep?-n:n);d=max(d,keep?r:-r);}return d;}
// x: superfície visível; y: 1 = osso
// rugas da idade: testa, canto dos olhos, sulco do nariz a boca, bolsas
float rug(vec3 p){float ax=abs(p.x),w=(vn(p*60.)-.5),g=0;
 float y=(p.y-1.7270+ax*ax*2.2+w*.0058+(vn(p*22.)-.5)*.007)/.0088;g+=.8*smoothstep(.24,.0,abs(fract(y)-.5))*smoothstep(-.1,.3,y)*smoothstep(3.6,2.8,y)*smoothstep(.046,.028,ax)*smoothstep(.22,.62,vn(vec3(p.x*42.,floor(y)*7.,3)));
 vec2 c=vec2(ax-.0490,p.y-1.6930);float an=atan(c.y,c.x),l=length(c);g+=.48*smoothstep(.24,.05,abs(fract(an*2.4+w*.5)-.5))*smoothstep(.0035,.0070,l)*smoothstep(.016,.009,l)*step(0.,c.x);
 vec2 a=vec2(ax,p.y)-vec2(.0195,1.6490),b=vec2(.0145,-.0270);float u=clamp(dot(a,b)/dot(b,b),0.,1.);g+=smoothstep(.0022,.0002,length(a-b*u-vec2(.0022*sin(u*3.14),0)+w*.001))*smoothstep(1.,.75,u)*.9;
 g+=.6*smoothstep(.0014,.0002,abs(p.y-1.6785-6.*(ax-.031)*(ax-.031)+w*.001))*smoothstep(.014,.008,abs(ax-.032));
 return g*smoothstep(.02,.045,p.z);}
// y: 0 carne, 1 osso, 2 orgao, 3 tutano
const vec3 OMIN=vec3(-.172,.845,-.135),OSZ=vec3(.344,.695,.270);
bool noTronco(vec3 p){vec3 u=(p-OMIN)/OSZ;return all(greaterThan(u,vec3(.005)))&&all(lessThan(u,vec3(.995)));}
vec4 orgaos(vec3 p){return textureLod(tex3[6],(p-OMIN)/OSZ,0)*vec4(.12,.12,.12,1);}
int qual(vec3 p){return int(texelFetch(tex3[6],ivec3((p-OMIN)/OSZ*vec3(144,288,112)),0).w*32767./1024.+.5);}
float cranio(vec3 p){return (length((p-vec3(0,1.729,-.015))/vec3(.0625,.069,.081))-1.)*.068;}
float giros(vec3 p){vec3 q=p+(vec3(vn(p*48.),vn(p*48.+7.),vn(p*48.+13.))-.5)*.022;return abs(sin(q.x*170.+1.8*sin(q.z*120.))*cos(q.y*140.+1.5*sin(q.z*95.)));}
vec2 scene(vec3 p){vec2 s=bodySdf(VAR,p);vec3 q=warp(p);float w=wounds(q),c=cuts(p,q);
 float ten=(vn(q*vec3(70,24,70))-.5)*.010; // tiras de tecido
 float f=max(max(s.x,-w+ten*step(w,.02)),c+.009*smoothstep(-.004,-.012,s.x)*step(-.05,c));
 float bo=s.y,og=1;bool tr=noTronco(p);
 if(tr){vec4 O=orgaos(p);bo=O.y;f=max(f,-max(O.z,s.x+.015)); // cavidade: a parede do corpo e oca
  float o=O.x;if(o<.004&&o>-.03){int k=qual(p);if(k==O_DELGADO||k==O_GROSSO||k==O_ESTOMAGO||k==O_AORTA||k==O_VEIA)o=max(o,-(o+.0034));} // tubos sao ocos
  og=max(max(o,s.x+.013),max(-(w+.016)+(vn(p*62.)-.5)*.012,c-.030*vn(p*24.+SD)));}
 else if(p.y>1.62&&abs(p.x)<.09){float k=cranio(p);if(k<.004){f=max(f,.0012-abs(k-.0005));if(k<0){f+=.0036*(1.-smoothstep(.0,.55,giros(p)));if(NC>0)f=max(f,c+.012+.030*vn(p*34.+SD));}}} // cerebro solto da calota, com giros
 float a;vec2 u=plano(p,a);float b=max(max(bo,-(w+.022-.016*vn(p*vec3(80)))),p.y>1.6?c-.003-.012*vn(p*90.+SD):c-.008-.030*vn(vec3(u*130.,a*11.)+SD));
 float m=1;if(!tr&&p.y<1.5){m=max(bo+.0050,max(-(w+.010),c+.006));b=max(b,-(bo+.0046));} // osso longo: tubo com tutano recuado
 vec2 r=vec2(f,0);if(b<r.x)r=vec2(b,1);if(og<r.x)r=vec2(og,2);if(m<r.x)r=vec2(m,3);return r;}
vec3 outfit(vec3 p,vec3 n,inout vec3 N,out float r,out float flag,out float me){
 vec4 A,B;me=0;flag=.5;float ax=abs(p.x);vec4 sk=C.c[id].skinC;bool tac=OUT==0;vec4 mk=mask;
 float occ=sat(bodySdf(VAR,p+n*.014).x/.014);float occ2=sat(bodySdf(VAR,p+n*.03).x/.03);float ao=mix(.38,1.,occ)*mix(.65,1.,occ2);
 vec3 e=vec3(sign(p.x)*EYE.x,EYE.yz);
 if(p.y>1.67&&p.z>.0665&&length(p-e)<.01225&&p.y<lidUp(ax)+.0012&&p.y>lidLo(ax)-.0012&&max(mk.x,mk.y)<.5){ // globo ocular
  vec3 d=normalize(p-e);float a=acos(clamp(dot(d,normalize(vec3(0,-.02,1))),-1,1));N=n;r=.07;flag=.5;N=normalize(mix(d,normalize(p-e+vec3(0,0,.004)),.3));float an=atan(d.y,d.x);
  vec3 c=mix(vec3(.27,.245,.23),vec3(.21,.09,.075),smoothstep(.55,1.05,a)*.75);c=mix(c,vec3(.36,.08,.06),smoothstep(.05,.0,abs(vn(vec3(d.xy*24,SD))-.5))*.5*smoothstep(.5,.8,a));
  vec3 ic=mix(IRIS[VAR]*.45,IRIS[VAR]*1.35,vn(vec3(an*11,a*7,SD)));{float ik=smoothstep(.485,.44,a);c=mix(c,ic*.62*mix(1.,.3,smoothstep(.36,.455,a))*(.75+.6*smoothstep(.2,-.4,d.y)),ik);c=mix(c,vec3(.002),smoothstep(.185,.165,a));}
  float up=lidUp(ax);r=mix(.09,.20,smoothstep(.40,.90,a));c*=mix(.22,1.,smoothstep(.0002,.0034,up-p.y))*mix(.5,1.,occ);return c;}
 if(fib>30){ // fio
  int kd=int((fib-40)/4);float rn=fract(fib),u=mask.x;vec3 T=normalize(n),n0=normalize((p-vec3(0,1.715,-.005))/vec3(.0062,.0078,.0098));if(kd>1)n0=normalize(vec3(p.x*4,0,1));vec3 v=normalize(transpose(R)*(pc.F.cam.xyz-wp));vec3 pv=normalize(v-T*dot(v,T)+1e-4);
  N=normalize(n0*.75+pv*.65+T*(rn-.5)*.45);vec3 hc=HAIRC[VAR];if(VAR==2)hc=mix(hc,vec3(.022,.019,.017),step(fract(rn*17.),.30));if(kd==1&&VAR==4)hc*=vec3(1.1,.85,.75);if(kd>1)hc=mix(hc,vec3(.020,.013,.009),VAR==2?.55:.45);if(kd==3)hc=vec3(.007,.005,.004);
  hc*=.55+.95*fract(rn*7.3);hc*=kd==0?mix(.30,1.15,smoothstep(0.,.75,u)):kd==1?mix(.45,1.1,u):1.;r=kd==0?.50+.18*fract(rn*31.):.64;flag=.5;return hc;}
 float cloth=max(mk.y,mk.z),gear=mk.w,hair=mk.x;
 vec3 col=vec3(0),c;float rr=0;N=n;float kc=smoothstep(.35,.65,cloth),kg=smoothstep(.35,.65,gear);
 if(kc<1&&kg<1){ // debaixo de tecido ou equipamento fechado a pele nao aparece
 // ---- pele
 triMatG(M_SKIN,p,DX,DY,n,1.5,A,B,N);N=normalize(mix(n,N,.55));flag=1;{float pf=1-smoothstep(.0005,.0016,length(DX)+length(DY));if(pf>0){vec3 q=p*1050.;float a0=vn(q),e=.35;vec3 g=vec3(vn(q+vec3(e,0,0)),vn(q+vec3(0,e,0)),vn(q+vec3(0,0,e)))-a0;vec3 q2=p*380.;float a1=vn(q2);vec3 g2=vec3(vn(q2+vec3(e,0,0)),vn(q2+vec3(0,e,0)),vn(q2+vec3(0,0,e)))-a1;N=normalize(N-(g*.40+g2*.30)*pf);}}vec3 lum=A.rgb/.66;c=sk.rgb*mix(vec3(1),lum,.75)*.285;r=clamp(A.a+.02,.46,.80);c*=.80+.40*smoothstep(.25,.75,B.z);bool head=p.y>1.555&&ax<.12;
 float mel=fbm(p*vec3(26,26,26)+SD);c*=.88+.24*mel;c*=.86+.28*vn(p*900);c=mix(c,c*vec3(.93,.98,1.02),smoothstep(.4,.7,fbm(p*18+SD*2))*.6);c=mix(c,c*vec3(1.05,.90,.86),smoothstep(.45,.65,fbm(p*55+SD*5))*.28);c=mix(c,c*vec3(.62,.50,.45),smoothstep(.80,.88,vn(p*230+SD*3))*.30);
 if(head&&p.z>-.01){
  if(VAR==4){float fk=smoothstep(.66,.80,vn(p*520.))*smoothstep(.35,.60,fbm(p*70.))*smoothstep(.02,.06,p.z)*exp(-pow((p.y-1.675)/.045,2.));c=mix(c,c*vec3(.66,.47,.36),fk*.75);}
  if(VAR==2)c*=mix(vec3(1),vec3(1.05,.78,.74),.55*exp(-dot(vec2(ax-.040,p.y-1.660),vec2(ax-.040,p.y-1.660))*2200.)+.45*exp(-dot(vec2(ax,p.y-1.655),vec2(ax,p.y-1.655))*5000.));
  if(AGE[VAR]>.05){vec3 gr=vec3(rug(p+vec3(.0006,0,0)),rug(p+vec3(0,.0006,0)),0)-rug(p);gr.z=0;float g0=rug(p);N=normalize(N+vec3(gr.xy,0)*1.5*AGE[VAR]);c*=mix(vec3(1),vec3(.72,.60,.56),g0*.62*AGE[VAR]);}
  vec3 ex=vec3(C.c[id].pantsC.w,C.c[id].shirtC.w,C.c[id].skinC.w);if(ex.x+ex.y>.02){float d0=dobra(p,ex,SD);const float h=.0005;vec3 gd=vec3(dobra(p+vec3(h,0,0),ex,SD),dobra(p+vec3(0,h,0),ex,SD),d0)-d0;N=normalize(N+vec3(gd.xy,0)*1.15);c*=mix(vec3(1),vec3(.50,.36,.33),d0*.75);
   float ten=smoothstep(.25,.9,ex.y);c*=mix(vec3(1),vec3(1.06,.80,.76),ten*.5*smoothstep(.30,.65,fbm(p*42.+SD)));} // rosto congestiona com o esforco
  vec3 q=vec3(ax,p.yz);float red=.75*exp(-dot(q-vec3(.043,1.660,.068),q-vec3(.043,1.660,.068))*1500.)+exp(-dot(q-vec3(.004,1.659,.107),q-vec3(.004,1.659,.107))*4200.)+.5*exp(-dot(q-vec3(0,1.592,.09),q-vec3(0,1.592,.09))*3000.);c*=mix(vec3(1),vec3(1.05,.70,.66),sat(red)*.75);
  r=mix(r,r*.82,exp(-pow(ax/.020,2.))*step(1.64,p.y)*.7); // zona T oleosa
  float ym=lipY(ax),w=sat(1-pow(ax/.0285,2.));float uy=ym+LIPT[VAR].x*(.0085+.0010*cos(ax*420.)*step(ax,.008))*pow(w,.8),ly=ym-LIPT[VAR].y*.0110*pow(w,.75);float lip=smoothstep(.0012,-.0010,max(p.y-uy,ly-p.y))*step(.072,p.z);
  c=mix(c,sk.rgb*vec3(.40,.225,.215)*(.70+.6*vn(p*vec3(900,110,300)))*(.8+.4*fbm(p*300)),lip*.88);r=mix(r,.72,lip);c*=1-.75*smoothstep(.0016,.0004,abs(p.y-ym))*step(ax,.0280)*step(.076,p.z);
  float u=(ax-.0334)/.0118,up=lidUp(ax),lo=lidLo(ax);
  float ed=length((q-vec3(.0318,1.6915,.075))*vec3(.8,1.25,.3));c*=mix(vec3(1),vec3(.68,.52,.52),smoothstep(.024,.008,ed)*.75);
  if(p.z>.058&&abs(u)<1.08){float l=smoothstep(.0014,.0002,abs(p.y-up-.0004));c=mix(c,vec3(.012,.008,.007),l*.92);float l2=smoothstep(.0011,.0002,abs(p.y-lo+.0003));c=mix(c,mix(vec3(.40,.17,.14)*sk.r,vec3(.02),.35),l2*.6);}
  float t=sat((ax-.010)/.040);float by=1.7060+.0075*sin(t*2.)-.0058*t*t;float hw=mix(.0062,.0024,t)*BROWT[VAR];float br=smoothstep(hw*1.15,hw*.30,abs(p.y-by)+(vn(vec3((ax*.8-p.y)*2600.,(p.y+ax*.4)*300.,4))-.5)*hw*1.1)*smoothstep(.007,.018,ax+(vn(vec3(p.y*2600.,ax*500.,2))-.5)*.006)*smoothstep(.050,.036,ax);float hs=.55*vn(vec3((ax*.8-p.y)*3900.,(p.y+ax*.4)*330.,1))+.45*vn(vec3((ax*1.1-p.y*.7)*2700.,(p.y+ax*.3)*500.,8));c=mix(c,mix(vec3(.026,.017,.012),HAIRC[VAR],.6),sat(br*1.15-.10)*(OUT==0?1.:.55)*(.35+.65*smoothstep(.30,.56,hs+.25*(br-.5)))*.62);r=mix(r,.85,br);
 }
 if(ax>.70){float nail=0;c=mix(c,c*vec3(1.08,.74,.68),smoothstep(.5,.95,1-occ)*.4);c*=1-.22*smoothstep(.10,.0,abs(vn(p*vec3(180,180,60))-.5))*.6;}
 else if(!head&&p.y<1.5){c=mix(c,c*vec3(.74,.80,.95),smoothstep(.035,.0,abs(vn(p*vec3(14,40,40)+SD)-.5))*.30);}
 // boca com profundidade: o raio entra entre os labios e acha dentes (os de cima presos ao cranio, os de baixo a mandibula), lingua ou garganta
 {vec3 ex=vec3(C.c[id].pantsC.w,C.c[id].shirtC.w,0);float op=jawA(ex,SD)/.2;if(op>.02&&ax<.030&&p.z>.066&&abs(p.y-lipY(ax))<.0060){float ly0=lipY(ax);
   float T=bodyShape(faceMorph(vec3(p.x,ly0+.0016,p.z),ex,SD),SD,VAR).y,Lw=bodyShape(faceMorph(vec3(p.x,ly0-.0016,p.z),ex,SD),SD,VAR).y;float in_=smoothstep(.0002,.0012,T-.0006-mp.y)*smoothstep(.0002,.0012,mp.y-Lw-.0006)*smoothstep(.0290,.0245,ax);
   if(in_>0){vec3 rd=normalize(transpose(R)*(wp-pc.F.cam.xyz));rd.z=min(rd.z,-.25);vec2 k=rd.xy/-rd.z,o=mp.xy;float my=bodyShape(vec3(0,1.6215,.10),SD,VAR).y,jd=Lw+.0016-bodyShape(vec3(p.x,ly0,p.z),SD,VAR).y;
    float zt=.0045+9.*ax*ax;vec2 h=o+k*zt;float hx=abs(h.x);float iu=hx/mix(.0084,.0072,step(.0084,hx))+step(.0084,hx)*(1.-.0084/.0072);float fu=fract(iu),gapt=smoothstep(.0,.10,min(fu,1-fu));
    float e0=my-.0012+.0007*step(1.,iu)*step(iu,2.)-.0004*step(2.,iu)*step(iu,3.)+.0009*g2((fu-.5)*2.)*.5+90.*hx*hx*.02,yu=h.y-e0; // borda dos de cima
    float iv=hx/.0056,fv=fract(iv),yl=my-.0014+jd+.0005*vn(vec3(floor(iv)*5.,SD,2))-h.y;
    float tu=smoothstep(.0,.0005,yu)*smoothstep(.0245,.0215,hx),tl=smoothstep(.0,.0005,yl)*smoothstep(.0215,.0185,hx)*smoothstep(.0,.03,op);
    float zd=.024;vec2 g=o+k*zd;float ton=smoothstep(.0,.0035,Lw+.0055+.003*op-g.y)*smoothstep(.021,.012,abs(g.x));
    vec3 mc=mix(vec3(.016,.003,.0025),vec3(.15,.040,.036)*(.6+.7*vn(vec3(g*900.,3))),ton*.8);float rr2=mix(.6,.26,ton);
    float up_=step(tl,tu);vec3 tc=vec3(.30,.245,.165)*(.80+.30*vn(vec3(floor(up_>.5?iu:iv)*3.+sign(h.x),SD,5)))*mix(.18,1.,up_>.5?gapt:smoothstep(.0,.10,min(fv,1-fv)));
    float root=up_>.5?yu:yl;tc=mix(tc,vec3(.20,.045,.038),smoothstep(.0085,.0098,root));tc*=mix(1.,.72,smoothstep(.003,.009,root));
    float te=max(tu,tl);tc*=mix(1.,.22,smoothstep(.008,.022,hx))*(up_>.5?1.:.70)*smoothstep(-.0010,.0042,T-mp.y+.0012);mc=mix(mc,tc,te);rr2=mix(rr2,.26,te);
    mc*=mix(.35,1.,smoothstep(.0,.0030,min(T-mp.y,mp.y-Lw)));c=mix(c,mc,in_);r=mix(r,rr2,in_);if(te>.5)N=normalize(mix(N,normalize(vec3(sign(h.x)*(hx*30.+((up_>.5?fu:fv)-.5)*.6),(root-.004)*40.,1)),in_*.8));}}}
 col=c;rr=r;
 // ---- cabelo e barba
 if(hair>.01){vec3 hc=HAIRC[VAR]*1.1;vec3 cp=p-vec3(0,1.80,-.03);float an=atan(cp.x,cp.z);bool brd=p.y<1.668&&p.z>-.004;
  float st=brd?vn(vec3(p.x*1500,p.y*330,p.z*1500)):vn(vec3(an*230,p.y*85+length(cp.xz)*75,3));float st2=brd?vn(p*2100):vn(vec3(an*620,p.y*120+length(cp.xz)*110,9));if(brd)hc=min(hc,vec3(.050,.036,.026));float cov=brd?sat(hair*hair*1.05+hair*(.15+.75*smoothstep(.35,.62,st*.5+st2*.5))):smoothstep(1.02-hair*1.15,1.30-hair*1.05,st*.5+st2*.5+.32);if(brd)cov*=.95;
  col=mix(col,hc*(brd?.20+.9*st*st2:.16+.45*st),cov);col=mix(col,col*vec3(.70,.70,.74),hair*(1-cov)*.7);rr=mix(rr,brd?.90:.68,cov);if(cov>.4)flag=.5;vec3 g=normalize(vec3(st-.5,(st2-.5)*.25,st2-.5)+1e-4);N=normalize(N+g*.55*cov);}
 }
 // ---- tecido
 if(cloth>.01&&kg<1){vec3 N2;triMatG(M_CLOTH,p,DX,DY,n,1,A,B,N2);bool mask_=tac&&p.y>1.515&&ax<.2;bool pants=mk.z>mk.y;c=A.rgb*(pants?C.c[id].pantsC.rgb:C.c[id].shirtC.rgb*(tac?.72:.68));
  if(mask_){float kf=1-smoothstep(.0005,.0014,length(DX)+length(DY));float kn=.5+.5*kf*sin(p.x*2600.)*sin(p.y*1500.);c=vec3(.0085,.0085,.0095)*(.65+.7*kn);N2=normalize(n+(vec3(kn,vn(p*900),kn)-.5)*.25);}
  else if(tac){c=mix(vec3(dot(c,vec3(.3,.55,.15))) ,c,.40);c*=min(1.,.11/max(max(c.r,max(c.g,c.b)),.01));float k1=fbm(p*vec3(11,8,11)+SD),k2=fbm(p*vec3(15,10,15)+SD*2+9);c*=k1>.56?.42:k2>.55?1.35:k2>.44?1.:.72;}
  else if(!pants){vec2 pu=ax>.215?vec2((p.y-1.40)*17.+p.z*9.,ax*17.):vec2(p.x*17.+(p.z>0?0.:.5),p.y*17.+p.x*.6);pu+=(vec2(vn(p*9.),vn(p*9.+5.))-.5)*.35;vec2 pl=fract(pu);if(fract(SD*.43)<.5){float a=step(.5,pl.x),b2=step(.5,pl.y);c*=mix(vec3(1.05),vec3(.30,.26,.28),(a+b2)*.42);c*=1-.35*(step(.92,pl.x)+step(.92,pl.y));}
   float bt=length(vec2(p.x,mod(p.y-.985,.082)-.041));if(p.z>.03&&p.y<1.43){c*=1-.45*smoothstep(.0014,.0003,abs(ax-.0165));if(bt<.0052){c=vec3(.30,.28,.24)*(bt<.0012?.2:1.);}}
   float sw=smoothstep(.50,.75,fbm(p*vec3(8,5,8)+SD)*.55+.55*exp(-dot(p.xy-vec2(0,1.36),p.xy-vec2(0,1.36))*45.)+.5*exp(-dot(vec2(ax,p.y)-vec2(.2,1.33),vec2(ax,p.y)-vec2(.2,1.33))*140.));c*=1-.32*sw;}
  else{float fade=exp(-pow((p.y-.62)/.16,2.))*smoothstep(-.02,.06,p.z)*.55;c*=1+fade;float tw=sin((p.x+p.y+p.z)*2600.);c*=1+.10*tw;c=mix(c,c*vec3(1.25,1.18,1.1),smoothstep(.55,.9,occ2)*.2);}
  c*=1-.55*smoothstep(.0020,.0005,abs(p.z+.006))*step(p.y,.95);float dt=smoothstep(.44,.78,fbm(p*6+SD*2));c=mix(c,vec3(.060,.046,.032),dt*.42);c=mix(c,vec3(.070,.056,.040),smoothstep(.50,.10,p.y)*.55);
  float hem=mask_?0.:smoothstep(.0014,.0004,min(abs(ax-.4715),min(abs(p.y-(.940+.012*sin(ax*14+1.))),1.)));if(!tac&&!pants)c*=1-.4*hem;
  c*=(.78+.44*fbm(p*95))*(.88+.24*vn(p*640));float k=smoothstep(.35,.65,cloth);col=mix(col,c,k);rr=mix(rr,.95,k);N=normalize(mix(N,N2,k));if(k>.5)flag=.5;}
 if(gear>.01){vec3 N2;bool vest=p.y>1.035&&ax<.4,glove=ax>.6;triMatG(vest?M_CLOTH:M_LEATHER,p,DX,DY,n,vest?.8:1.2,A,B,N2);r=vest?.88:mix(.46,.72,A.a);
  if(vest){c=A.rgb*vec3(.090,.082,.058)*(fract(SD*.29)<.5?vec3(1):vec3(.45,.48,.55));float q=fract(p.y*40.);if(abs(p.z)>.07&&p.y<1.36)c*=1-.35*smoothstep(.06,.0,min(abs(q-.14),abs(q-.58)));c*=1-.3*step(.9,fract(ax*24.))*step(p.y,1.36);if(p.x<-.06&&p.y>1.29&&p.z>.12&&abs(p.x+.092)<.03){c=vec3(.012);r=.5;}}
  else if(glove){c=A.rgb*vec3(.055,.052,.046);if(n.y>.4)c*=.7;}
  else{c=A.rgb*(tac?vec3(.075,.056,.040):vec3(.060,.034,.020));if(p.y<.033){c=vec3(.018,.016,.014);r=.88;}else{c=mix(c,vec3(.075,.060,.043),smoothstep(.16,.02,p.y)*.75*fbm(p*30));r=mix(r,.85,smoothstep(.16,.02,p.y)*.6);if(p.z>.0&&abs(ax-.108)<.024&&p.y>.055)c*=.5+.8*smoothstep(.35,.65,abs(fract(p.y*46+p.z*26)-.5)*2);}
   if(p.y>.95&&ax<.028&&p.z>0){c=vec3(.33,.31,.27);me=1;r=.36;}}
  float ed=smoothstep(.55,.9,occ)*.25;c*=1+ed;if(me<.5&&r<.85&&r!=.5)r=clamp(r+.08,.6,.95);float k=smoothstep(.35,.65,gear);col=mix(col,c,k);rr=mix(rr,r,k);N=normalize(mix(N,N2,k));me*=k;if(k>.5)flag=.5;}
 r=rr;return col*ao;}
vec3 inside(vec3 p,int tipo,float depth,inout float r,vec3 n){ // corte transversal: derme, gordura, musculo, osso, orgaos
 float f=fbm(p*60);bool tr=noTronco(p);const vec3 SG=vec3(.20,.004,.005);float a;vec2 u=plano(p,a);
 if(tipo==3){vec3 c=mix(vec3(.42,.035,.030),vec3(.62,.30,.13),smoothstep(.45,.7,vn(p*160.)));r=.16;return c;}
 if(tipo==1){vec3 c=mix(vec3(.74,.64,.47),vec3(.56,.41,.28),f);r=.40;
  if(tr){bool cart=p.z>.052&&p.y>1.09;float dk=abs(fract(p.y*33.)-.5)*2.;if(cart)c=mix(c,vec3(.66,.66,.60),.8),r=.22;else if(p.z<-.02&&abs(p.x)<.021)c=mix(c,vec3(.60,.55,.50)*(.7+.5*vn(p*320.)),smoothstep(.70,.80,dk));} // cartilagem e discos
  float po=step(.55,vn(p*430.))*smoothstep(.42,.62,vn(p*32.+SD+3.));c=mix(c,vec3(.33,.035,.025),po*.8); // osso esponjoso
  float bl=smoothstep(.42,.64,fbm(p*38+SD));r=mix(r,.12,bl);return mix(c,vec3(.27,.012,.010),bl*.72);}
 if(tipo==2){int o=qual(p);float dn=smoothstep(.0015,.0045,-orgaos(p).x);vec3 c=corOrgao(o,p,dn,r);float bl=smoothstep(.55,.70,fbm(p*30.+SD));return mix(c,SG,bl*.62);}
 if(p.y>1.60&&abs(p.x)<.1){float k=cranio(p);if(k<0){float g=giros(p),de=smoothstep(-.006,-.020,k);vec3 c=mix(vec3(.30,.030,.035),vec3(.66,.40,.35),smoothstep(.05,.50,g));c=mix(c,vec3(.72,.58,.49),de*smoothstep(.45,.6,f)*.8);c=mix(c,vec3(.36,.010,.020),veio(p,46.,.035)*.8);r=.12;return mix(c,SG,smoothstep(.56,.70,fbm(p*36+3))*.8);}}
 if(tr){float cv=orgaos(p).z;if(max(cv,-depth+.015)<.0035&&cv>-.02){vec3 c=mix(vec3(.50,.16,.13),vec3(.62,.27,.22),f);c=mix(c,vec3(.30,.02,.03),veio(p,40.,.035)*.8);r=.11;return mix(c,SG,smoothstep(.54,.68,f)*.7);}} // pleura e peritonio
 float d=depth+(vn(p*75)-.5)*.004,gl=tr?.0135:p.y<1.&&p.y>.5?.0125:.0090;float bl=smoothstep(.48,.66,fbm(p*27+SD)+.06);
 if(d<.0026){r=.24;return mix(vec3(.50,.20,.15),SG,bl*.55);}
 if(d<gl)return mix(corGordura(p,abs(n.y)>.6?p.xz:abs(n.x)>.6?p.yz:p.xy,r),SG,bl*.60);
 vec3 c=corMusculo(p,u,a,r);if(!tr&&p.y<1.5){vec2 v=u-(abs(p.x)>.215?vec2(1.331*.940-.4625*.341-.018,.010):vec2(sign(p.x)*.080,-.012));float k=length(v);if(abs(p.x)<.215||abs(p.x)>.3){if(k<.0052)c=mix(vec3(.62,.30,.24),vec3(.05,.001,.002),smoothstep(.0034,.0026,k)),r=.10;}} // arteria aberta
 return mix(c,SG,bl*.55);}
void main(){C=CharRef(pc.A);NW=int(C.c[id].info.x);NC=int(C.c[id].info.y);VAR=int(C.c[id].info.z);OUT=int(C.c[id].info.w);SD=C.c[id].misc.x;
 DX=dFdx(rp);DY=dFdy(rp);vec3 V=normalize(wp-pc.F.cam.xyz);vec3 p=rp,n=normalize(rn);
 float w=1,c=-1;if(NW+NC>0){vec3 q=warp(p);w=wounds(q);c=cuts(p,q);}
 vec3 alb,N;float r,flag,me=0;float t=0;bool in_=(-w>.0012||c>0);
 vec3 rd=normalize(transpose(R)*V);
 if(fib>30&&(in_||w<.004))discard;
 if(in_){ // atravessa a cratera até achar carne, osso ou sair do corpo
  float jit=ign(gl_FragCoord.xy+pc.F.misc.y*5.588)*.002;t=jit;bool hit=false;vec2 s=vec2(0);
  for(int k=0;k<96;k++){vec3 x=p+rd*t;s=scene(x);if(s.x<.0010){hit=true;break;}vec2 b=bodySdf(VAR,x);if(b.x>.028&&t>.02)break;t+=clamp(s.x*.62,.0012,.035);if(t>.75)break;}
  if(!hit)discard;
  vec3 x=p+rd*t;const vec2 e=vec2(1,-1)*.0016;
  n=normalize(e.xyy*scene(x+e.xyy).x+e.yyx*scene(x+e.yyx).x+e.yxy*scene(x+e.yxy).x+e.xxx*scene(x+e.xxx).x);if(any(isnan(n)))n=-rd;
  float dep=max(0,-bodySdf(VAR,x).x);int tp=int(s.y+.5);alb=inside(x,tp,dep,r,n);
  N=normalize(n+(vec3(vn(x*330),vn(x*330+4),vn(x*330+8))-.5)*(tp==0?.42:.22));flag=1;
  float cav=smoothstep(.0,.06,dep);alb*=mix(1.,.72,cav*float(s.y<.5));p=x;
 }else{
  alb=outfit(p,n,N,r,flag,me);if(VAR==0&&p.y>1.62&&abs(p.x)<.09&&max(mask.x,max(mask.y,mask.z))<.5)alb*=vec3(.58,.62,.66);
  // sangue encharcado + escorridos em volta das feridas
  float sk=C.c[id].misc.z;if(NW+NC>0||sk>=.01){float bl=0,th=0;float nz=fbm(p*34+SD),nf=vn(p*110);
  for(int i=0;i<NW;i++){vec4 W=C.c[id].w[i];vec3 d=p-W.xyz;float l=length(d);float rr=W.w;if(l>rr+.45)continue;
   bl=max(bl,smoothstep(rr*1.9+.030+.050*C.c[id].misc.y,rr*.95,l+(nz-.5)*.075));
   float side=length(d.xz);float dn=-d.y;if(dn>0){float str=smoothstep(.45,.85,vn(vec3(p.xz*85,W.y*30)));float L=(.10+.34*vn(vec3(p.xz*60,i)))*C.c[id].misc.y;bl=max(bl,str*smoothstep(rr*1.15+.012,rr*.7,side)*smoothstep(L,L*.75,dn));}
   vec3 dd=normalize(d+1e-4);float sp=step(.74,vn(dd*13+i*3.))*step(.55,vn(p*150+i))*smoothstep(rr+.17,rr+.03,l);bl=max(bl,sp);}
  float cw=1;for(int k=0;k<NC;k++){vec4 J=C.c[id].cj[k],D=C.c[id].cd[k];float g=abs(cutRegion(J,D,p,0));bl=max(bl,smoothstep(.17,.03,g+(nz-.5)*.16));cw=min(cw,g);}
  bl=max(bl,smoothstep(1.02-sk,1.10-sk,nz*.75+nf*.3)*step(.01,sk));
  float ed=NC>0?min(w,-c):w; // borda rasgada
  if(ed<.0075){alb=mix(vec3(.16,.012,.010),vec3(.40,.13,.09),nf);r=.18;flag=1;bl*=.55;N=normalize(N+(vec3(nf,nz,1-nf)-.5)*.7);}
  if(bl>0){float k=smoothstep(.12,.55,bl);vec3 bc=bloodCol(.25+.6*nz+.2*bl);bool cloth=flag<.75;if(cloth)bc=bc*.42*(.55+2.2*sat(dot(alb,vec3(.4,.4,.2))*2.2));alb=mix(alb,bc,k*(cloth?.96:.93));r=mix(r,cloth?mix(.80,.58,smoothstep(.45,.75,nz)):.14+.24*nf,k);me*=1-k;if(!cloth)N=normalize(mix(N,n,k*.45));}}
 }
 vec3 wN=normalize(R*N);vec3 wh=wp+V*t;
 vec4 h=pc.F.vp*vec4(wh,1);gl_FragDepth=min(h.z/h.w,gl_FragCoord.z);
 float em=in_?0:(flag<.75&&me<.5&&r>.84)?.31:(flag<.75&&me<.5&&r>.54)?.25:flag>.75?.10:0;if(fib>30)em=.42;gout(alb,wN,r,me,em,flag,cc,cp);}
