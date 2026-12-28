#version 310 es
precision highp float;
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
uniform mat4 uVP,uSh; uniform vec4 uTile,uLamp; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC,uHaze,uHazeS; uniform float uFog,uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec3 vUV; out vec4 vP; out mediump vec4 vH;
void main(){ vec3 p=aP*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; float d=length(e); mediump vec3 v=e/d;
  mediump float s=max(dot(v,uSun),0.); vH=vec4(mix(uHaze,uHazeS,s*s),1.-exp2(-d*uFog)); vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)+aM.z*uGain),aM.y); vS=vec4(c*uSunC*max(dot(n,uSun),0.),n.y);
  vP=vec4((uSh*vec4(p,1.)).xyz,(p.y-uLamp.w)); vUV=vec3(aUV*aM.w*64.,floor(aM.x*255.+.5)); }
