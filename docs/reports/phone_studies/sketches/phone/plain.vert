#version 310 es
// Far ground, roofs, hills beyond the shadow maps: the mean of every tile is one, so the colour of the corner is right without it.
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; uniform mediump vec3 uGlow;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+uGlow*max(1.-(p.y-uMap.w)*.06,0.)),aM.x*255.); vS=vec4(c*uSunC*(max(dot(n,uSun),0.)*aM.w*aM.w),s*s); }
