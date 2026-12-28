#version 310 es
// A shop: the back wall and what stands before it, each shifted by how slanted one looks, so that the room has depth. Its own lamps light it.
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out vec4 vUV; out mediump vec4 vC;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vec3 u=normalize(vec3(-n.z,0.,n.x)); vec2 k=vec2(dot(e,u),e.y)/max(-dot(e,n),.05); vL=vec4(c*4.*aC.a,aM.x*255.); vUV=vec4(aUV+k*.79,aUV+k*.06); vC=vec4(mix(uDown,uUp,e.y*inversesqrt(dot(e,e))*.5+.5)*.12,s*s); }
