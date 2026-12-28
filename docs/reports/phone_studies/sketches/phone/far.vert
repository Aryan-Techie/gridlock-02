#version 310 es
// Houses beyond 150 m, boxes with the same fronts, one program for every hour. No shadow map: the shade of the corner stands in for it. Lit windows go together in groups of 2, 4, 8 as they get small (uGroup, one for each block), or they would flicker.
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV;
out mediump vec4 vW; uniform mediump vec2 uLit; uniform mediump vec3 uGlow;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+uGlow*max(1.-(p.y-uMap.w)*.06,0.)),aM.x*255.); vS=vec4(c*uSunC*(max(dot(n,uSun),0.)*aM.w*aM.w),s*s); vW=vec4(aM.y*61.,mix(uLit.x,uLit.y,aM.z),0.,max(e.y*inversesqrt(dot(e,e)),0.)); }
