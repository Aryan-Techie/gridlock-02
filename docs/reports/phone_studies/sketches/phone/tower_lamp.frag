#version 310 es
// Glass towers: a tile of their bars, rooms lit in threes, and mostly the town in the glass. On a flat wall the mirrored ray changes evenly as long as nobody makes its length one, so the corner may hand it over. Light: lamp
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArray uLamps; uniform float uLevel;
in vec4 vW; in vec3 vR; in vec3 vC; uniform samplerCube uTown; uniform vec3 uRoom,uBulb;
void main(){ vec4 a=texture(uLamps,vec3(vG.xy,uLevel)); vec3 l=a.rgb*a.rgb*clamp(a.a*22.4-vG.z,0.,1.); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)); highp vec3 h=fract(vec3(floor(vUV),vW.x).xyx*.1031); h+=dot(h,h.yzx+33.33); highp float x=fract((h.x+h.y)*h.z); 
  vec3 m=texture(uTown,vR).rgb; vec3 g=uRoom+(x<vW.y?uBulb*(.4+.6*fract(x*13.)):vec3(0.))+m*m*4.*vW.z; vec3 k=mix(q.rgb*2.*(vL.rgb+vS.rgb*l),g*vC,q.a);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
