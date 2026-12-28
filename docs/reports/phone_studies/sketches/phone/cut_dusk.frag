#version 310 es
// What is cut out: signs, fences, leaves that are not near. Alpha is only cover; blending (one, zero; zero, zero) keeps it out of the alpha of the picture. Light: dusk
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArrayShadow uShadow; uniform sampler2DArray uLamps; uniform float uLevel;
in highp vec3 vF; in vec3 vT;
void main(){ vec4 a=texture(uLamps,vec3(vG.xy,uLevel)); vec3 l=a.rgb*a.rgb*clamp(a.a*22.4-vG.z,0.,1.); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)); vec3 k=q.rgb*2.*(vL.rgb+vS.rgb*texture(uShadow,vec4(vF.xy,1.,vF.z))+vT*l);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),clamp((q.a-.5)/max(fwidth(q.a),.004)+.5,0.,1.)); }
