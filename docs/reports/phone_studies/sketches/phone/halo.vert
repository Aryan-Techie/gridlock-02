#version 310 es
// Halos of lamps, sun and moon, rims of light round signs: added after the tone (one, one minus source colour), so that they never burn out.
precision highp float;
layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aC; uniform mat4 uVP; uniform vec4 uSize; out mediump vec2 vUV; out mediump vec3 vC;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec4 c=uVP*vec4(aP.xyz,1.); float r=aP.w/c.w,m=min(1.,r*uSize.z); r=clamp(r,uSize.w,.3); gl_Position=vec4(c.xy+q*uSize.xy*r*c.w,c.z-.4*uSize.z,c.w); vUV=q*.5+.5; vC=aC.rgb*(aC.a*m*m); }
