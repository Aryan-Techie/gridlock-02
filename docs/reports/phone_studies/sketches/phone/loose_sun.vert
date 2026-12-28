#version 310 es
// People and animals near by, bent by the processor: places in metres from the eye, the light of the lamps worked out for each corner. By day and at dusk, with the shadow maps
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
layout(location=5) in mediump vec4 aLc;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
void main(){ vec3 p=aP.xyz+uEye; gl_Position=uVP*vec4(aP.xyz,1.);
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=aP.xyz; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*((mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain)+aLc.rgb*aLc.rgb*4.),aM.x*255.); vS=vec4(c*uSunC*max(dot(n,uSun),0.),s*s); vG=(uS*vec4(p+n*.05,1.)).xyz; }
