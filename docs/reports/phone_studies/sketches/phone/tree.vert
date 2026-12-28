#version 310 es
// A tree from afar: a card of four corners that turns to the eye. aP: its foot, w half its height with the sign of the corner; aN.x half its width with the sign, y which picture. The picture holds how the leaves face (RG), how light they are (B) and cover.
precision highp float;
layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aN; layout(location=3) in mediump vec4 aC; uniform mat4 uVP; uniform vec4 uTile; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC;
out mediump vec4 vL; out mediump vec4 vS; out vec3 vUV; out mediump vec3 vD;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz,e=p-uEye; vec2 h=e.xz*inversesqrt(dot(e.xz,e.xz)); float t=clamp(-e.y*inversesqrt(dot(e,e)),0.,.98),hi=aP.w*32.; p+=vec3(-h.y,0.,h.x)*(aN.x*16.)+vec3(h.x*t,1.-t*t*.5,h.y*t)*hi+vec3(0.,abs(hi),0.); gl_Position=uVP*vec4(p,1.);
  mediump vec3 c=aC.rgb*aC.rgb; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.); vL=vec4(c*mix(uDown,uUp,.6),smoothstep(.17,.56,t)); vS=vec4(c*uSunC,s*s); vD=vec3(uSun.z*h.x-uSun.x*h.y,uSun.y,-(uSun.x*h.x+uSun.z*h.y));
  float a=floor(aN.y*31.5); vUV=vec3((sign(aN.x)*.5+.5+mod(a,8.))*.125,.25-sign(hi)*.25,floor(a*.125)); }
