#version 310 es
// People farther off and in the stands: where this corner is at two moments of what somebody does, blended; the way it faces is folded into a square, eight bits a side. After dark
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec4 q=texture(uSkin,vec3(vUV,vL.a)); vec3 k=q.rgb*2.*vL.rgb;
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
