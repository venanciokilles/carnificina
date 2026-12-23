#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "gbuf.glsl"
#include "gore.glsl"
layout(location=0) in vec3 wp;layout(location=1) in vec3 wn;layout(location=2) in vec3 lp;layout(location=3) in vec3 ln;layout(location=4) flat in int m;layout(location=5) in vec4 cc;layout(location=6) in vec4 cp;layout(location=7) flat in int id;
void reboco(vec3 p,vec3 n,inout vec4 A,inout vec4 B,inout vec3 N){ // mistura uma segunda copia, em outra escala, para quebrar a repeticao
 float k=smoothstep(.45,.55,fbm(p*.6+9.)+.12*(B.z-.5));if(k<=0)return;vec4 A4,B4;vec3 N4;triMat(M_PLASTER,p+vec3(1.37,.53,2.11)*2.9,n,.77,A4,B4,N4);A=mix(A,A4,k);B=mix(B,B4,k);N=normalize(mix(N,N4,k));}
void main(){Inst I=InstRef(pc.A).i[id];bool dyn=I.par.w>0;float sd=I.par.x;vec3 n=normalize(wn),l=normalize(ln);vec4 A,B;vec3 N;float flag=dyn?.5:0;
 vec3 p=dyn?(I.tint.w>2.5?lp+vec3(0,sd,0):lp+sd*3.7):wp,q=dyn?l:n;float emis=0;vec3 alb;float r,me=0;
 if(m==M_LAMP){gout(vec3(.95,.98,1),n,.4,0,1,.5,cc,cp);return;}
 int t=m>=M_TENDAO?M_FLESH:m;float sc=1;
 if(m==M_BONE)t=M_SKIN;if(m==M_BRASS)t=M_STEEL;if(m==M_SHELLRED)t=M_LEATHER;if(m==M_GUT||m==M_BRAIN||m==M_EYE)t=M_FLESH;if(m==M_PAPER||m==M_CARD)t=M_PLASTER;
 if(m==M_WOOD&&dyn)sc=2.4;if(m==M_STEEL&&dyn)sc=2.;if(m==M_FLESH)sc=1.7;if(m==M_GUT)sc=1.4;
 vec3 pp=(m==M_WOOD&&dyn)?p.zxy*vec3(.6,1,1):p; vec3 qq=(m==M_WOOD&&dyn)?q.zxy:q;
 if(!dyn&&cc.w<5.&&(m==M_FLOOR||m==M_TILEWALL||m==M_PLASTER)){vec3 V=normalize(wp-pc.F.cam.xyz);vec3 an=abs(n);int ax=an.x>.7?0:an.y>.7?1:an.z>.7?2:3;int mm=m==M_TILEWALL&&wp.y>2.?M_PLASTER:m;
  if(ax<3){float ms=mscale[mm],dp=(mm==M_FLOOR?.016:mm==M_TILEWALL?.008:.012)*(1-smoothstep(3.,5.,cc.w));vec3 st=V/max(-dot(V,n),.22)*dp;st-=n*dot(st,n);vec2 u0=ax==0?wp.zy:ax==1?wp.xz:wp.xy,du=ax==0?st.zy:ax==1?st.xz:st.xy;float lod=log2(max(length(dFdx(u0)),length(dFdy(u0)))*ms*float(textureSize(mats[1],0).x))-.35;
   float top=mm==M_TILEWALL?.62:mm==M_FLOOR?.78:.80;float k=0,pk=0,ph=0;float js=ign(gl_FragCoord.xy+5.588*mod(pc.F.misc.y,64.));for(int i=0;i<14;i++){k=(i+js)/14.;float hh=sat(1-textureLod(mats[1],vec3(painel(mm,(u0+du*k)*ms),mm),max(lod,0)).z/top);if(k>=hh){float a=hh-k,b=ph-pk;k=mix(k,pk,sat(a/(a-b-1e-5)));break;}pk=k;ph=hh;}p+=st*k;pp=p;}}
 triMat(t,pp,qq,sc,A,B,N);if(m==M_WOOD&&dyn)N=N.yzx;
 if(t==M_PLASTER&&!dyn)reboco(pp,qq,A,B,N);
 alb=A.rgb;r=A.a;me=B.a;
 // segunda escala de detalhe, so de perto
 float df=1-smoothstep(3.,7.,cc.w);if(df>0&&(t==M_FLOOR||t==M_PLASTER||t==M_RUST||t==M_WOOD||t==M_STEEL)){vec4 A3,B3;vec3 N3;triMat(t==M_STEEL||t==M_WOOD?t:M_FLOOR,pp.zyx*vec3(1,1,-1)+3.1,qq.zyx*vec3(1,1,-1),sc*(t==M_STEEL?3.1:t==M_WOOD?2.7:6.3),A3,B3,N3);
  float g=dot(A3.rgb,vec3(.33))/(t==M_STEEL?.27:t==M_WOOD?.045:.20);alb*=mix(1.,clamp(g,.45,1.6),df*(t==M_STEEL?.35:.55));vec3 dn=(N3-qq.zyx*vec3(1,1,-1));N=normalize(N+vec3(-dn.z,dn.y,dn.x)*df*.55);r=clamp(r+(A3.a-(t==M_STEEL?.34:.80))*df*.7,.05,1.);}
 float cav=mix(.35,1.,smoothstep(.12,.55,B.z));
 if(!dyn){
  if(m==M_FLOOR){ // umidade: poças de água suja
   float wv=fbm(vec3(wp.xz*.55,3))+.10*(fbm(vec3(wp.xz*3,1))-.5);wv+=.05*(fbm(vec3(wp.xz*14,2))-.5);float wet=smoothstep(.53,.575,wv);float pud=smoothstep(.590,.606,wv-(B.z-.5)*.05);
   alb*=mix(1.,.66,wet);r=mix(r,r*.62,wet);r=mix(r,.05,pud);cav=mix(cav,1.,pud);N=normalize(mix(N,n,pud*.97));
  }else if(m==M_TILEWALL){float h=wp.y;float top=smoothstep(1.98,2.0,h);
   if(top>0){vec4 A2,B2;vec3 N2;triMat(M_PLASTER,wp,n,1,A2,B2,N2);reboco(wp,n,A2,B2,N2);alb=mix(alb,A2.rgb*vec3(.86,.94,.86),top);r=mix(r,A2.a,top);N=normalize(mix(N,N2,top));}
   float bd=smoothstep(.03,.022,abs(h-2.0));alb=mix(alb,vec3(.035,.06,.05),bd);r=mix(r,.3,bd);
   float gr=exp(-h*2.6)*.75+.45*smoothstep(.5,.8,fbm(vec3(wp.xz*3.5,h*.35)+4.));alb*=1-gr*.75;r=mix(r,.75,gr*.6);
  }else if(m==M_PLASTER){alb*=mix(.45,1.,smoothstep(0.,1.2,wp.y));alb*=.6+.6*fbm(wp*.7);}
  else if(m==M_WOOD||m==M_RUST){alb*=.55+.75*fbm(wp*1.9);if(m==M_WOOD){float g=dot(alb,vec3(.35,.5,.15));alb=mix(alb,g*vec3(1.22,1.06,.86),.72);alb*=mix(1.,.45,smoothstep(.50,.72,fbm(wp*vec3(5,2,5)+2.)));r=clamp(r+.22,.6,.95);}else{float g=dot(alb,vec3(.35,.5,.15));alb=mix(alb,vec3(g)*vec3(1.1,1.,.9),.30);r=clamp(r+.12,.4,.95);}}
  if(m!=M_FLOOR&&n.y>.7){float du=smoothstep(.30,.75,fbm(wp*vec3(7,7,7))+.25*(fbm(wp*60)-.5));float k=du*(m==M_STEEL?.025:.55);alb=mix(alb,vec3(.20,.18,.155),k);r=mix(r,.92,k);me*=1-k;}
 }
 if(m==M_PAPER||m==M_CARD){float dt=fbm(wp*9.),f=vn(wp*400.);bool ca=m==M_CARD;alb=(ca?vec3(.21,.135,.080):vec3(.50,.475,.41))*(.55+.6*dt)*(.92+.16*f);alb=mix(alb,alb*vec3(.45,.36,.26),smoothstep(.48,.62,fbm(wp*23.+3.)));r=.88;me=0;cav=.6;N=normalize(n+(vec3(vn(wp*60.),vn(wp*60.+7.),vn(wp*60.+13.))-.5)*.30);}
 if(m==M_RUST&&dyn){float ru=smoothstep(.45,.62,fbm(p*22));ru=max(ru*.85,.35*smoothstep(.35,.6,fbm(p*70)));alb=mix(vec3(.075,.073,.070)*(.7+.5*B.z),vec3(.085,.042,.024),ru);r=mix(.50+.2*fbm(p*90),.85,ru);me=.85*(1-ru);N=normalize(mix(N,q,.82));}
 if(m==M_BONE){float bl=smoothstep(.33,.56,fbm(p*45));alb=mix(vec3(.50,.40,.28)*(.8+.3*B.z),vec3(.17,.008,.007),bl*.88);r=mix(.42,.14,bl);me=0;if(dyn)flag=1;}
 else if(m==M_BRASS){alb=vec3(.50,.34,.145)*(.65+.5*A.g);r=.46+.16*fbm(p*300);me=1;if(dyn&&p.z>-.002&&length(p.xy)<.0112){float q=length(p.xy);float gr=smoothstep(.0005,.0002,abs(q-.0034))+.6*smoothstep(.0005,.0002,abs(q-.0092));if(q<.0034)alb=mix(alb,vec3(.44,.40,.34),.7);alb*=(1-.75*sat(gr))*(.45+.55*smoothstep(.25,.6,fbm(p*420)));r=.58;me=.8;}if(dyn)alb*=mix(.13,1.,smoothstep(.45,1.6,cc.w));}
 else if(m==M_SHELLRED){alb=vec3(.40,.018,.014);r=.36;me=0;}
 else if(m==M_FLESH){me=0;flag=1;vec2 u=vec2(p.x+p.y*.35,p.y*.8-p.z*.25);alb=corMusculo(p,u,p.z,r);float g=smoothstep(.60,.70,vn(p*62.+7.));float r2;if(g>0)alb=mix(alb,corGordura(p,p.xy+p.z*.4,r2),g*.9);alb=mix(alb,vec3(.20,.005,.006),smoothstep(.46,.62,fbm(p*36.))*.65);N=normalize(mix(N,q,.35));}
 else if(m==M_TENDAO){me=0;flag=1;float s=vn(vec3(p.xz*900.,p.y*60.));alb=mix(vec3(.33,.21,.16),vec3(.48,.37,.29),s);alb=mix(alb,vec3(.22,.006,.006),smoothstep(.36,.60,fbm(p*70.))*.85);r=.16;N=normalize(mix(N,q,.7));}
 else if(m==M_DENTE){me=0;flag=1;alb=mix(vec3(.58,.50,.36),vec3(.66,.61,.50),vn(p*300.));alb=mix(alb,vec3(.20,.006,.006),smoothstep(.50,.62,fbm(p*110.+3.))*.8);r=.14;N=q;}
 else if(m>=M_ORG){me=0;flag=1;bool dn=m>=M_ORGD;alb=corOrgao(m-(dn?M_ORGD:M_ORG),p,dn?1.:0.,r);alb=mix(alb,vec3(.20,.004,.005),smoothstep(.52,.68,fbm(p*28.+2.))*.75);N=normalize(mix(N,q,dn?.45:.72));}
 else if(m==M_GUT){float v=veio(p,34.,.050),v2=veio(p+3.,90.,.05);alb=mix(vec3(.33,.135,.108),vec3(.42,.215,.165),B.z);alb*=.82+.30*fbm(p*50.);alb=mix(alb,vec3(.34,.055,.060),smoothstep(.45,.70,vn(p*vec3(20,14,20)))*.55);alb=mix(alb,vec3(.15,.012,.028),max(v,v2*.6)*.85);
  float gd=smoothstep(.0085,.0125,lp.x+(vn(p*120.)-.5)*.006);float r2;alb=mix(alb,corGordura(p,p.yz,r2),gd*.85); // borda do mesenterio
  float sg=smoothstep(.40,.60,fbm(p*vec3(26,17,26)+8.)+.12*(vn(p*170.)-.5));alb=mix(alb,vec3(.105,.0035,.0035),sg*.88);r=mix(.13+.16*vn(p*200.),.10,sg);me=0;flag=1;N=normalize(mix(N,q,.6));}
 else if(m==M_BRAIN){float d=smoothstep(.022,.034,length(lp*vec3(.9,1.25,.82)));alb=mix(vec3(.18,.012,.015),vec3(.40,.205,.180),B.z*d+.18);alb=mix(alb,vec3(.22,.004,.005),smoothstep(.5,.66,fbm(p*42)));r=.17;me=0;flag=1;}
 else if(m==M_EYE){float a=length(lp.xy);float f=lp.z>0?a:1;alb=mix(vec3(.72,.66,.60),vec3(.5,.05,.04),smoothstep(.45,.7,fbm(lp*260))*.8);if(f<.0058)alb=mix(vec3(.10,.16,.17),vec3(.25,.30,.28),vn(vec3(atan(lp.y,lp.x)*9,1,1)));if(f<.0026)alb=vec3(.002);r=.06;N=n;me=0;flag=1;}
 else if(m==M_SKIN){alb=I.tint.w>1.5?alb/.66*I.tint.rgb*.24:alb*vec3(.66,.42,.32);flag=1;float d=smoothstep(.40,.6,fbm(p*38));alb=mix(alb,bloodCol(.5),d*.9);r=mix(r,.18,d);}
 else if(m==M_LEATHER){alb*=vec3(.075,.068,.062);r=clamp(r,.55,.95);me=0;cav*=.75;}
 else if(m==M_CLOTH){alb*=vec3(.10,.105,.085);r=.95;cav=.30;}
 else if(m==M_STEEL&&dyn){alb*=vec3(.16,.165,.18);float ed=smoothstep(.62,.80,fbm(p*160)*.7+.3*vn(p*600));alb=mix(alb*(.85+.3*vn(p*900)),vec3(.30,.285,.27),ed*.30);r=clamp(A.a+.10+ed*.10+(fbm(p*45)-.5)*.22,.28,.7);me=.92;}
 else if(m==M_WOOD&&dyn){alb*=vec3(.62,.46,.36);r=.50+.22*(A.a-.5)+.15*(fbm(p*40)-.5);}
 if(dyn&&m!=M_WOOD)N=normalize(N);
 float bl=I.par.y;if(bl>0){float k=fbm(p*32)+.35*fbm(p*130);float d=smoothstep(1.40-bl,1.47-bl,k+.28);alb=mix(alb,bloodCol(.35+k*.5),d);r=mix(r,.14+.30*vn(p*210),d);me*=1-d;cav=mix(cav,1.,d);}
 if(I.tint.w<1.5)alb*=I.tint.rgb;
 if(dyn){mat3 R=mat3(normalize(I.m[0].xyz),normalize(I.m[1].xyz),normalize(I.m[2].xyz));N=normalize(R*N);}
 if(m==M_GUT||m==M_BRAIN||m==M_EYE||m==M_FLESH||m>=M_TENDAO)cav=1;gout(alb,N,r,me,.44*(1-cav),flag,cc,cp);}
