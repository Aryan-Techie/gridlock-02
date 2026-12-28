#version 310 es
// Leaves near the eye: they stir in the wind. Light: lamp
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform float uGust;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz,b=sin(uGust*vec3(1.9,2.7,1.6)+p.xyx*vec3(.55,.9,.41)+p.zzz*vec3(.37,.7,-.52)+p.yxy*vec3(.6,0.,.5)); p+=b*vec3(1.,.5,1.)*(aP.w*.065); gl_Position=uVP*vec4(p,1.);
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain),aM.x*255.); vS=vec4(c*(aM.z*(2.48+1.52*n.y)),s*s); vG=vec3(p.xz*uMap.x+uMap.yz,(p.y-uMap.w)*.35-.5); }
