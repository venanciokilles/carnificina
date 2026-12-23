// cores e texturas da carne por dentro, usadas nas feridas e nos pedacos soltos
#define O_PULMAO 1
#define O_CORACAO 2
#define O_FIGADO 3
#define O_ESTOMAGO 4
#define O_DELGADO 5
#define O_GROSSO 6
#define O_RIM 7
#define O_BACO 8
#define O_DIAFRAGMA 9
#define O_AORTA 10
#define O_VEIA 11
#define O_TRAQUEIA 12
#define O_OMENTO 13
float veio(vec3 p,float f,float w){return smoothstep(w,0.,abs(vn(p*f)*.65+vn(p*f*2.1+5.)*.35-.5));} // vasos ramificados
// celulas alongadas: x = distancia a borda, y = sorteio da celula
vec2 cel(vec2 u){vec2 i=floor(u),f=u-i;float a=9,b=9,id=0;for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){vec2 g=vec2(x,y),o=h22(i+g);float d=length(g+o-f);if(d<a){b=a;a=d;id=h12(i+g+17.);}else b=min(b,d);}return vec2(b-a,id);}
// dentro=1: o orgao foi rasgado e se ve o miolo
vec3 corOrgao(int o,vec3 p,float dentro,inout float r){
 float f=fbm(p*60.),g=vn(p*190.);vec3 c;r=.13+.10*g;
 if(o==O_PULMAO){vec2 l=cel(p.xy*95.+p.z*50.);c=mix(vec3(.50,.20,.185),vec3(.66,.33,.30),f);c=mix(c,c*vec3(.62,.50,.55),smoothstep(.10,.02,l.x)*.8);c=mix(c,vec3(.05,.035,.04),smoothstep(.62,.80,vn(p*210.))*.55);r=.20+.12*g;c=mix(c,mix(vec3(.30,.020,.020),vec3(.52,.13,.11),step(.52,vn(p*420.))),dentro);}
 else if(o==O_CORACAO){c=mix(vec3(.24,.030,.026),vec3(.36,.060,.048),f);float gd=smoothstep(.56,.70,vn(p*42.+3.)*.7+f*.3);c=mix(c,vec3(.66,.46,.19),gd*.85);c=mix(c,vec3(.20,.006,.010),veio(p,48.,.030));c=mix(c,vec3(.27,.020,.018)*(.7+.6*vn(p*vec3(160,40,160))),dentro);}
 else if(o==O_FIGADO){c=mix(vec3(.150,.024,.016),vec3(.215,.045,.028),f);r=.10+.07*g;c=mix(c,vec3(.19,.030,.018)*(.7+.6*step(.45,cel(p.xy*230.+p.z*90.).x)),dentro);r=mix(r,.24,dentro);}
 else if(o==O_ESTOMAGO){c=mix(vec3(.56,.27,.22),vec3(.64,.38,.31),f);c=mix(c,vec3(.33,.035,.045),veio(p,44.,.030)*.8);c=mix(c,mix(vec3(.50,.16,.12),vec3(.62,.30,.22),abs(sin(p.y*420.+3.*vn(p*60.)))),dentro);}
 else if(o==O_DELGADO){c=mix(vec3(.58,.24,.20),vec3(.70,.40,.33),f);c=mix(c,vec3(.30,.030,.050),veio(p,70.,.045)*.85);c=mix(c,vec3(.50,.09,.09),smoothstep(.55,.75,vn(p*31.))*.5);c=mix(c,vec3(.36,.17,.07)*(.6+.7*g),dentro);r=mix(r,.22,dentro);}
 else if(o==O_GROSSO){c=mix(vec3(.55,.33,.25),vec3(.62,.44,.34),f);c=mix(c,vec3(.36,.05,.06),veio(p,52.,.035)*.7);c=mix(c,vec3(.68,.50,.22),smoothstep(.66,.74,vn(p*85.))*.8);c=mix(c,vec3(.20,.105,.035)*(.6+.7*g),dentro);r=mix(r,.35,dentro);}
 else if(o==O_RIM){c=mix(vec3(.23,.040,.030),vec3(.31,.065,.048),f);c=mix(c,mix(vec3(.38,.08,.055),vec3(.20,.022,.024),step(.5,vn(p*vec3(120,120,120)))),dentro);}
 else if(o==O_BACO){c=mix(vec3(.135,.022,.040),vec3(.20,.045,.065),f);c=mix(c,vec3(.17,.010,.016),dentro);}
 else if(o==O_DIAFRAGMA){c=mix(vec3(.32,.045,.035),vec3(.46,.10,.08),vn(p*vec3(260,40,60)));}
 else if(o==O_AORTA){c=mix(vec3(.62,.34,.28),vec3(.55,.17,.14),f);c=mix(c,vec3(.17,.003,.004),dentro);r=.12;}
 else if(o==O_VEIA){c=mix(vec3(.23,.060,.115),vec3(.30,.085,.12),f);c=mix(c,vec3(.10,.002,.004),dentro);r=.10;}
 else if(o==O_TRAQUEIA){c=mix(vec3(.62,.42,.36),vec3(.74,.62,.54),smoothstep(-.2,.5,sin(p.y*900.)));c=mix(c,vec3(.40,.05,.05),dentro*.8);}
 else {vec2 l=cel(p.xy*150.+p.z*40.);c=mix(vec3(.62,.40,.13),vec3(.80,.60,.27),l.y);c*=.55+.45*smoothstep(.0,.16,l.x);c=mix(c,vec3(.34,.03,.03),veio(p,55.,.030)*.8);r=.22;}
 float g0=dot(c,vec3(.3,.5,.2));c=mix(vec3(g0),c,.90)*mix(.62,.78,f);float fl=smoothstep(.36,.62,fbm(p*21.+4.)+.10*vn(p*150.));c=mix(c,c*vec3(.62,.16,.15)+vec3(.030,.001,.001),fl*.72);
 return c;}
vec3 corGordura(vec3 p,vec2 u,inout float r){vec2 l=cel(u*330.);vec3 c=mix(vec3(.46,.29,.115),vec3(.58,.42,.21),l.y);c*=.62+.38*smoothstep(.0,.20,l.x);r=.18;return mix(c,vec3(.24,.020,.016),smoothstep(.38,.62,vn(p*75.)*.6+vn(p*30.)*.4)*.75);}
// musculo: feixes separados por fascia clara, com fibras finas. u = plano do corte, a = ao longo do membro
vec3 corMusculo(vec3 p,vec2 u,float a,inout float r){vec2 l=cel(u*115.),k=cel(u*420.);vec3 c=mix(vec3(.21,.014,.012),vec3(.36,.046,.034),l.y*.6+k.y*.4);c*=.72+.45*vn(vec3(u*900.,a*70.));c=mix(vec3(.36,.15,.115),c,smoothstep(.010,.070,l.x));c*=.80+.20*smoothstep(.0,.12,k.x);c*=.82;r=.17+.14*k.y;return c;}
