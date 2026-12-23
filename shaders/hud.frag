#version 460
layout(location=0) in vec2 q;layout(location=1) flat in vec4 col;layout(location=2) flat in uvec2 g;layout(location=0) out vec4 o;
void main(){if(g.y!=1u<<30){ivec2 c=ivec2(q*vec2(5,7));int b=c.y*5+c.x;uint v=b<30?(g.x>>b)&1u:(g.y>>(b-30))&1u;if(v==0)discard;}o=col;}
