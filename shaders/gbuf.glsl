layout(location=0) out vec4 oA; layout(location=1) out vec4 oN; layout(location=2) out vec4 oM; layout(location=3) out vec4 oV;
void gout(vec3 alb,vec3 n,float rough,float metal,float emis,float flag,vec4 cc,vec4 cp){
 oA=vec4(sqrt(clamp(alb,0,1)),1);oN=vec4(n,1);oM=vec4(rough,metal,emis,1);
 vec2 a=cc.xy/cc.w,b=cp.xy/cp.w;oV=vec4((a-b)*vec2(.5,-.5),flag,0);}
