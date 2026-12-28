#version 310 es
// Houses near by: the tile holds two bays by two floors in true colours, its alpha says where glass is; behind the glass one of twelve rooms, lit or not, by the number of the window. Light: dusk
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
out vec3 vF; out mediump vec3 vT;
out mediump vec4 vW; uniform mediump vec2 uLit;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;
  mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain),aM.x*255.); vS=vec4(c*uSunC*max(dot(n,uSun),0.),s*s); vT=c*aM.z*(2.48+1.52*n.y); vG=vec3(p.xz*uMap.x+uMap.yz,(p.y-uMap.w)*.35-.5); vF=(uS*vec4(p+n*.1,1.)).xyz; vW=vec4(aM.y*61.,mix(uLit.x,uLit.y,aM.z),aM.z*12.,e.y*inversesqrt(dot(e,e))); }
