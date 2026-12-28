#version 310 es
// Glass towers: a tile of their bars, rooms lit in threes, and mostly the town in the glass. On a flat wall the mirrored ray changes evenly as long as nobody makes its length one, so the corner may hand it over. Light: lamp
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
out mediump vec4 vW; out mediump vec3 vR; out mediump vec3 vC; uniform mediump vec2 uLit;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain),aM.x*255.); vS=vec4(c*aM.z*(2.48+1.52*n.y),s*s); vG=vec3(p.xz*uMap.x+uMap.yz,(p.y-uMap.w)*.35-.5); mediump float f=1.+dot(e,n)*inversesqrt(dot(e,e)); vR=reflect(e*.015625,n); vC=c; vW=vec4(aM.y*61.,uLit.y,.35+.65*f*f,0.); }
