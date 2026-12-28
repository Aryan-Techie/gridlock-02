#version 310 es
// Far ground, roofs, hills beyond the shadow maps: the mean of every tile is one, so the colour of the corner is right without it.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec3 k=vL.rgb+vS.rgb; k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
