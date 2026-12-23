// expressoes: deslocam o rosto na pose de repouso. e = (raiva, dor/boca aberta, palpebras fechadas)
float g2(float x){return x*x;}
// jeito de sofrer de cada um: 0 = aperta tudo (dor), 1 = arregala (pavor)
float medo(float sd){return smoothstep(.45,.75,fract(sd*.531));}
float jawA(vec3 e,float sd){return .200*e.y+.026*e.x*step(.5,fract(sd*3.1));}
vec3 faceMorph(vec3 p,vec3 e,float sd){
 if(p.y<1.55||p.y>1.80||p.z<-.05||abs(p.x)>.1||dot(e,vec3(1))<.004)return p;float s=p.x<0?-1.:1.,ax=abs(p.x);float as=1+.24*s*(fract(sd*.77)-.5),md=medo(sd),P=e.y*e.y*(3-2*e.y); // assimetria
 float fz=smoothstep(.03,.06,p.z);vec3 o=p;
 // corrugador: na dor a sobrancelha desce e junta; no pavor sobe pouco, e a testa enruga
 float bi=exp(-(g2((ax-.015)/.014)+g2((p.y-1.712)/.012)))*fz,bo=exp(-(g2((ax-.040)/.014)+g2((p.y-1.712)/.012)))*fz;float ap=max(e.x,P*(1-md));
 o.y+=bi*(-.0034*ap+.0022*P*md)*as+bo*(-.0016*ap+.0012*P*md);o.x-=s*bi*.0022*ap;o.z+=bi*.0016*ap;
 // palpebras: fecham deslizando sobre o globo
 vec3 ec=vec3(s*EYE.x,EYE.yz);vec3 d=p-ec;float l=length(d);if(p.z>.064&&l>.0123&&l<.022){float up=lidUp(ax),lo=lidLo(ax);
  float c=clamp(e.z+.20*e.x+.52*P*(1-md)*as,0,1),wu=smoothstep(.024,.016,l);if(p.y>up-.0012)o.y-=c*(up-lo)*.86*wu*exp(-max(p.y-up,0.)/.0055);else if(p.y<lo+.0012)o.y+=c*(up-lo)*.24*wu*exp(-max(lo-p.y,0.)/.0050);
  float r2=min(l,.0140);vec3 q=o-ec;if(l<.0150){float zz=r2*r2-q.x*q.x-q.y*q.y;if(zz>0)o.z=max(o.z,ec.z+sqrt(zz));}}
 // zigomatico: a bochecha sobe em bloco e faz volume contra o sulco, que afunda
 float lf=max(P,.45*e.x),nl=ax-(.0185+.42*max(1.660-p.y,0.)),vy=smoothstep(1.616,1.628,p.y)*smoothstep(1.672,1.656,p.y);
 float ck=exp(-(g2((ax-.037)/.015)+g2((p.y-1.658)/.014)))*fz;o.y+=ck*.0030*lf*as;o.z+=ck*.0026*lf;o.x+=s*ck*.0010*lf;
 o.z-=exp(-g2(nl/.0032))*vy*fz*.0019*lf;
 float nw=exp(-(g2((ax-.013)/.006)+g2((p.y-1.655)/.008)))*smoothstep(.075,.09,p.z);o.x+=s*nw*.0012*lf;o.y+=nw*.0014*lf;
 float ulp=exp(-g2((p.y-1.630)/.008))*smoothstep(.030,.010,ax)*step(lipY(ax),p.y)*fz;o.y+=ulp*(.0012*e.x+.0022*P)*(1+.25*(as-1));o.z-=ulp*.0008*P;
 // mandibula: osso rigido, gira e avanca na articulacao; so a pele da bochecha acompanha pela metade
 float a0=jawA(e,sd);if(a0>.0005){float hw=mix(.0010,.026,smoothstep(.0225,.050,ax));hw=mix(.034,hw,smoothstep(.040,.066,p.z));float w=smoothstep(lipY(ax)+hw,lipY(ax)-hw,p.y)*smoothstep(1.556,1.590,p.y)*smoothstep(-.030,.020,p.z);
  float a=w*a0;vec2 q=o.yz-vec2(1.660,-.004);float c=cos(a),n=sin(a);o.yz=vec2(1.660,-.004)+vec2(q.x*c-q.y*n,q.x*n+q.y*c);o.z+=w*.0040*a0/.2;o.y-=w*.0015*a0/.2;
  float hol=exp(-(g2((ax-.050)/.014)+g2((p.y-1.632)/.020)))*smoothstep(.0,.03,p.z);o.x-=s*hol*.0042*a0/.2; // bochecha afunda entre os dentes
  float cr=exp(-(g2((ax-.0285)/.008)+g2((p.y-1.6205)/.009)))*fz;o.x-=s*cr*.0030*a0/.2;o.z-=cr*.0022*a0/.2;} // o canto da boca recolhe: labio nao estica
 {float cr=exp(-(g2((ax-.028)/.010)+g2((p.y-1.6210)/.010)))*fz;o.x+=s*cr*.0016*lf*as;o.y+=cr*(-.0014*e.x-.0010*P);}
 return o;}
// dobras que so aparecem quando o musculo contrai (0 = pele lisa, 1 = fundo da dobra)
float dobra(vec3 p,vec3 e,float sd){
 float ax=abs(p.x),md=medo(sd),P=e.y*e.y*(3-2*e.y),ap=max(e.x*.8,P*(1-md)),lf=max(P,.5*e.x),g=0,j=sin(p.x*170.+sd*7.)*.0006+sin(p.y*330.+sd)*.0004;if(p.z<.02)return 0.;
 float nl=ax-(.0185+.42*max(1.660-p.y,0.))+j;g=max(g,lf*exp(-g2(nl/.0011))*smoothstep(1.612,1.626,p.y)*smoothstep(1.670,1.658,p.y));
 g=max(g,ap*.85*exp(-g2((ax-.0062-.10*(p.y-1.712)+j)/.0009))*smoothstep(1.698,1.706,p.y)*smoothstep(1.727,1.716,p.y));
 g=max(g,ap*.55*exp(-g2((ax-.0125+j)/.0009))*smoothstep(1.702,1.708,p.y)*smoothstep(1.722,1.714,p.y));
 {float y=p.y-1.689+ax*.35+j;g=max(g,ap*.6*(exp(-g2(y/.0008))+exp(-g2((y-.0050)/.0008)))*smoothstep(.011,.004,ax));}
 {float y=p.y+.0030*cos(ax*70.)+j,k=(y-1.7270)/.0078;float r=abs(fract(k)-.5);g=max(g,(P*md+.15*e.x)*.8*exp(-g2((.5-r)*.0078/.0010))*step(-.5,k)*step(k,3.5)*smoothstep(.052,.034,ax));}
 {vec2 q=vec2(ax-.0480,p.y-1.6930);float an=atan(q.y,q.x)*3.1;g=max(g,P*(1-.6*md)*.7*pow(max(cos(an*1.6+j*300.),0.),14.)*smoothstep(.0,.003,q.x)*smoothstep(.016,.008,length(q))*step(abs(an),4.));}
 {float y=p.y-lidLo(ax)+.0055+.0015*cos(ax*90.)+j;g=max(g,(P*(1-md)+.4*e.x)*.6*exp(-g2(y/.0009))*smoothstep(.018,.024,ax)*smoothstep(.050,.042,ax));}
 float mc=ax-(.0315+.10*(1.618-p.y))+j;g=max(g,lf*.6*exp(-g2(mc/.0011))*smoothstep(1.597,1.606,p.y)*smoothstep(1.6205,1.614,p.y));
 return g;}

// cada pessoa: proporcoes proprias do rosto e do tronco, com assimetria. so desloca; a pintura continua presa ao rosto de repouso
float idr(float s,float k){return fract(sin(s*12.9898+k*78.233)*43758.5453)*2-1;}
vec3 bodyShape(vec3 p,float s,int vr){vec3 o=p;float ax=abs(p.x);
 float hd=smoothstep(1.545,1.61,p.y)*step(ax,.13);
 if(hd>0){vec4 ol=OLHO[vr],tr=TRACO[vr];float sg=p.x<0?-1.:1.;{vec2 e=vec2(ax,p.y)-EYE.xy;float w=exp(-pow(length(e*vec2(1.,1.15))/.0215,4.))*smoothstep(.040,.056,p.z);float c=cos(ol.z*w),n=sin(ol.z*w);vec2 q=vec2(e.x*c-e.y*n,e.x*n+e.y*c)*(1+(ol.y-1)*w);o.x+=sg*(q.x-e.x+ol.x*w);o.y+=q.y-e.y+ol.w*w;o.z+=(ol.y-1)*w*.010;
   float bw2=exp(-g2((p.y-1.711)/.009))*smoothstep(.03,.05,p.z)*smoothstep(.062,.050,ax);o.y+=bw2*(tr.z+tr.w*(ax-.028));
   float mb=exp(-g2((p.y-1.6210)/.018))*smoothstep(.040,.056,p.z)*smoothstep(.055,.030,ax);o.x+=p.x*(tr.x-1)*mb;o.y+=tr.y*mb;}
  float fr=smoothstep(.0,.05,p.z),mid=exp(-g2((p.y-1.668)/.030)),jaw=smoothstep(1.665,1.60,p.y),up=smoothstep(1.70,1.75,p.y);
  float wd=1+.030*idr(s,1)+(.055*idr(s,2))*jaw+.030*idr(s,3)*up+.030*idr(s,4)*mid;o.x=p.x*mix(1,wd,hd);
  if(vr==2)o.x-=hd*sign(p.x)*.0125*exp(-g2((p.y-1.612)/.030))*smoothstep(.030,.062,ax)*smoothstep(-.075,-.02,p.z); // bochecha menos cheia
  float ln=.0050*idr(s,5);o.y+=hd*(ln*clamp((p.y-1.675)/.09,-1.,1.));                              // rosto longo ou curto
  o.y-=hd*.0050*max(0.,idr(s,6))*smoothstep(1.625,1.585,p.y)*fr;o.z+=hd*.0055*idr(s,7)*smoothstep(1.625,1.592,p.y)*fr; // queixo
  float nz=exp(-g2(ax/.017))*smoothstep(1.642,1.655,p.y)*smoothstep(1.705,1.680,p.y)*smoothstep(.078,.092,p.z);
  o.z+=nz*.0050*idr(s,8);o.y+=nz*.0030*idr(s,9);o.x+=p.x*nz*.20*idr(s,10);
  o.z+=exp(-(g2(ax/.009)+g2((p.y-1.684)/.009)))*fr*.0026*max(0.,idr(s,11));                       // dorso do nariz
  float bw=exp(-g2((p.y-1.711)/.011))*fr;o.y+=bw*.0028*idr(s,12);o.z+=bw*.0024*idr(s,13);
  float ey=exp(-g2((p.y-1.694)/.018))*fr*smoothstep(.006,.022,ax);o.x+=sign(p.x)*ey*.0014*idr(s,14);
  float mo=exp(-g2((p.y-1.6210)/.013))*fr;o.x+=p.x*mo*.10*idr(s,15);o.z+=mo*exp(-g2(ax/.022))*.0020*idr(s,16);
  o.z+=exp(-(g2((ax-.045)/.018)+g2((p.y-1.668)/.016)))*fr*.0035*idr(s,17);
  o.y+=hd*fr*p.x*.030*idr(s,18)*smoothstep(1.60,1.64,p.y);o.x+=hd*fr*.0022*idr(s,19)*smoothstep(1.70,1.60,p.y);}      // ninguem e simetrico
 o.y-=.024*smoothstep(1.475,1.60,p.y)*smoothstep(.16,.10,ax);                                   // pescoco mais curto
 float to=smoothstep(.80,.98,p.y)*smoothstep(1.50,1.40,p.y)*smoothstep(.30,.20,ax);
 if(to>0){float be=exp(-g2((p.y-1.08)/.13));o.x*=1+to*(.055*idr(s,20)+.05*be*idr(s,21));o.z*=1+to*(.07*idr(s,20)+(p.z>0?.16:.05)*be*idr(s,21));}
 return o;}
