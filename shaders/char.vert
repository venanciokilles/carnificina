#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
#include "pcs.glsl"
#include "body.glsl"
#include "face.glsl"
layout(location=0) in vec3 p0;layout(location=1) in vec3 n;layout(location=2) in float mat;layout(location=3) in uvec4 bi;layout(location=4) in vec4 bw;layout(location=5) in vec4 mk;
#ifndef SHADOW
layout(location=0) out vec3 wp;layout(location=1) out vec3 rp;layout(location=2) out vec3 rn;layout(location=3) out vec4 cc;layout(location=4) out vec4 cp;layout(location=5) flat out int id;layout(location=6) out mat3 R;layout(location=9) out vec4 mask;layout(location=10) flat out float fib;layout(location=11) out vec3 mp;
#else
layout(location=0) out vec3 rp;layout(location=1) flat out int id;
#endif
// punho e dedos: giro do antebraço, flexão e desvio do punho, dedos fechando junta por junta (mesmos pesos do Blender)
void rx(inout vec3 q,inout mat3 N,vec2 k,float a){float c=cos(a),s=sin(a);q.yz-=k;q.yz=vec2(q.y*c-q.z*s,q.y*s+q.z*c)+k;N=mat3(1,0,0,0,c,s,0,-s,c)*N;}
vec3 hand(vec3 p,vec4 h,int s,out mat3 H){H=mat3(1);float m=s==0?1:-1;vec3 o=vec3(m*.707,1.242,0),dr=normalize(vec3(m*.16,-.058,.01)),u=normalize(vec3(m*.34,.94,0));u=normalize(u-dr*dot(u,dr));mat3 B=mat3(cross(dr,u),dr,u);vec3 q=(p-o)*B;float ex=q.y,ey=q.z,ez=q.x*m;
 float tw=clamp((ex+.24)/.24,0,1);if(tw<=0)return p;mat3 N=mat3(1);
 if(ex>-.03){float fm=ex<.112?1-smoothstep(.014,.024,-ey):1;vec2 k1=vec2(.091,.001),k2=k1+vec2(cos(.30),-sin(.30))*.043,k3=k2+vec2(cos(.62),-sin(.62))*.027,y=vec2(ex,ey);
  float w1=smoothstep(-.007,.007,dot(y-k1,vec2(cos(.15),-sin(.15))))*fm,w2=smoothstep(-.006,.006,dot(y-k2,vec2(cos(.46),-sin(.46))))*fm*w1,w3=smoothstep(-.005,.005,dot(y-k3,vec2(cos(.73),-sin(.73))))*fm*w2,th=smoothstep(.012,.030,ex)*smoothstep(.030,.040,ez)*(1-w1),c=h.w;{float f=-1.+.667*(smoothstep(-.0215,-.0190,ez)+smoothstep(-.0013,.0012,ez)+smoothstep(.0187,.0212,ez));c*=1.-.42*f*clamp(4.*c*(1.-c),0.,1.);}
  rx(q,N,k3,-.37*c*w3);rx(q,N,k2,-.88*c*w2);rx(q,N,k1,-.45*c*w1);rx(q,N,vec2(.018,-.006),-.314*max(c,0)*th);
  float hw=smoothstep(-.022,.018,ex);rx(q,N,vec2(0),-h.y*hw);float a=-m*h.z*hw,C_=cos(a),S_=sin(a);mat3 Z=mat3(C_,S_,0,-S_,C_,0,0,0,1);q=Z*q;N=Z*N;}
 float a=m*h.x*tw,C_=cos(a),S_=sin(a);mat3 Y=mat3(C_,0,-S_,0,1,0,S_,0,C_);q=Y*q;N=Y*N;H=B*N*transpose(B);return o+B*q;}
mat3 giro(vec3 a,vec3 b){vec3 v=cross(a,b);float c=dot(a,b),k=1/(1+c);return mat3(v.x*v.x*k+c,v.y*v.x*k+v.z,v.z*v.x*k-v.y,v.x*v.y*k-v.z,v.y*v.y*k+c,v.z*v.y*k+v.x,v.x*v.z*k+v.y,v.y*v.z*k-v.x,v.z*v.z*k+c);}
void main(){id=gl_InstanceIndex;CharRef C=CharRef(pc.A);vec3 p=p0;
 int nc=int(C.c[id].info.y);
 for(int k=0;k<nc;k++){vec4 J=C.c[id].cj[k],D=C.c[id].cd[k];float r=cutRegion(J,D,p,0);if(D.w>5?r>.085:r<-.085){
  if(mat<30){p=J.xyz+D.xyz*(D.w>5?-.105:.105);break;} // fecha a ponta: sem isto o coto fica oco visto de frente
  gl_Position=vec4(uintBitsToFloat(0x7fc00000u));
#ifndef SHADOW
  wp=vec3(0);rn=n;cc=vec4(0);cp=vec4(0);R=mat3(1);mask=vec4(0);fib=0;
#endif
  return;}}
 rp=p;
 mat4 M=C.c[id].b[bi.x]*bw.x+C.c[id].b[bi.y]*bw.y+C.c[id].b[bi.z]*bw.z+C.c[id].b[bi.w]*bw.w;
 vec3 ex=vec3(C.c[id].pantsC.w,C.c[id].shirtC.w,C.c[id].skinC.w);float sd=C.c[id].misc.x;int vr=int(C.c[id].info.z);vec3 pm=bodyShape(faceMorph(p,ex,sd),sd,vr);vec3 pq=pm;mat3 H=mat3(1);if(abs(p.x)>.46){int s=p.x>0?0:1;mat3 h_;pq=hand(pm,C.c[id].ph[s],s,h_);pm=hand(pm,C.c[id].hnd[s],s,H);}vec4 w=M*vec4(pm,1);
#ifdef SHADOW
 gl_Position=pc.F.L[pc.i.x].vp*w;
#else
 mat4 P=C.c[id].pb[bi.x]*bw.x+C.c[id].pb[bi.y]*bw.y+C.c[id].pb[bi.z]*bw.z+C.c[id].pb[bi.w]*bw.w;
 mat3 G=mat3(1);if(mat<30&&p.y>1.55&&p.y<1.80&&p.z>-.05&&abs(p.x)<.1&&dot(ex,vec3(1))>.004){vec3 t1=normalize(abs(n.y)<.9?cross(vec3(0,1,0),n):cross(vec3(1,0,0),n)),t2=cross(n,t1);const float h=.0016;
  vec3 a=bodyShape(faceMorph(p+t1*h,ex,sd),sd,vr)-bodyShape(faceMorph(p-t1*h,ex,sd),sd,vr),b=bodyShape(faceMorph(p+t2*h,ex,sd),sd,vr)-bodyShape(faceMorph(p-t2*h,ex,sd),sd,vr);vec3 m=cross(a,b);float l=length(m);if(l>1e-9){m/=l;m=normalize(mix(n,m,step(.15,dot(m,n))));G=giro(n,m);}}
 mp=pq;wp=w.xyz;rn=n;mask=mk;fib=mat;R=mat3(M)*H*G;cc=pc.F.vpNJ*w;cp=pc.F.prevVP*(P*vec4(pq,1));gl_Position=pc.F.vp*w;
#endif
}
