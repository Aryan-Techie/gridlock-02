#version 310 es
// The hills, lawns, earth: two of the tiles; the one that stands higher wins, so that their border stays ragged. Light: lamp
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArray uLamps; uniform float uLevel;
in vec2 vM;
void main(){ vec4 a=texture(uLamps,vec3(vG.xy,uLevel)); vec3 l=a.rgb*a.rgb*clamp(a.a*22.4-vG.z,0.,1.); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)),j=texture(uSkin,vec3(vUV*1.37,vM.x)); float h=clamp((vM.y-.5)*3.+j.a-q.a+.5,0.,1.); vec3 k=mix(q.rgb,j.rgb,h)*2.*(vL.rgb+vS.rgb*l);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
