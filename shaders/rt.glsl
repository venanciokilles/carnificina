#ifdef RT
#extension GL_EXT_ray_query : require
layout(set=0,binding=6) uniform accelerationStructureEXT tlas;
#endif
vec3 shadeHit(vec3 p,vec3 n,vec3 alb){vec3 E=giSample(pc.F,p,n);for(int k=0;k<int(pc.F.fx2.x);k++){Light l=pc.F.L[k];{vec3 d=l.posR.xyz-p;if(dot(n,d)<=0||dot(d,d)>l.posR.w*l.posR.w)continue;}vec3 L;float D;float a=spotAtt(l,p,L,D);float nl=dot(n,L);if(a*nl<=0)continue;E+=l.colI.rgb*a*nl*shadow1(l,p+n*.02);}return E*alb;}
#ifdef RT
// radiancia vinda da direcao r; x.a = distancia (<0: nada)
bool finito(vec3 v){return all(notEqual(floatBitsToUint(v)&0x7f800000u,uvec3(0x7f800000u)));} // pelos bits: isnan pode ser descartado pelo compilador do driver
vec4 traceScene(vec3 p,vec3 r,float tmax,vec3 lampC){if(!finito(p)||!finito(r)||!(dot(r,r)>1e-6))return vec4(0,0,0,-1); // raio NaN ou nulo pode nunca terminar em alguns drivers
 rayQueryEXT q;rayQueryInitializeEXT(q,tlas,gl_RayFlagsOpaqueEXT,255,p,.004,r,tmax);rayQueryProceedEXT(q);
 if(rayQueryGetIntersectionTypeEXT(q,true)==0)return vec4(0,0,0,-1);
 int pi=rayQueryGetIntersectionPrimitiveIndexEXT(q,true);float t=rayQueryGetIntersectionTEXT(q,true);vec3 h=p+r*t;Vtx v=pc.F.wv.v[pc.F.wi.i[pi*3]];int m=int(v.mat+.5);vec3 n=v.n;if(dot(n,r)>0)n=-n;if(m==M_LAMP)return vec4(lampC,t);
 vec2 u=abs(n.x)>.7?h.zy:abs(n.y)>.7?h.xz:h.xy;if(m==M_TILEWALL&&h.y>2)m=M_PLASTER;vec3 a=m<11?lin(textureLod(mats[0],vec3(u*mscale[m],m),3.5).rgb):vec3(.3);if(m==M_FLOOR)a*=.7;if(m==M_PAPER)a=vec3(.42,.40,.35);if(m==M_CARD)a=vec3(.20,.13,.08);return vec4(shadeHit(h,n,a),t);}
#endif
