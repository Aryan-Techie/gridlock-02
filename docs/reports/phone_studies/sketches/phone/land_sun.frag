#version 310 es
// The hills, lawns, earth: two of the tiles; the one that stands higher wins, so that their border stays ragged. Light: sun
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArrayShadow uShadow; uniform highp vec4 uFar;
in vec2 vM;
void main(){ highp vec4 v=max(abs(vG.x-.5),abs(vG.y-.5))<.49?vec4(vG.xy,0.,vG.z):vec4(vG.xy*uFar.xy+uFar.zw,1.,vG.z); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)),j=texture(uSkin,vec3(vUV*1.37,vM.x)); float h=clamp((vM.y-.5)*3.+j.a-q.a+.5,0.,1.); vec3 k=mix(q.rgb,j.rgb,h)*2.*(vL.rgb+vS.rgb*texture(uShadow,v));
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
