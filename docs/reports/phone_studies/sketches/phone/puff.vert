#version 310 es
// Smoke, dust, fire, marks on the ground: one read of a sheet; the processor has worked out its light. Thin near the ground (aK) and near the eye, for there is no depth to ask.
precision highp float;
layout(location=0) in vec3 aP; layout(location=1) in vec3 aUV; layout(location=2) in mediump vec4 aC; layout(location=3) in mediump vec2 aK; uniform mat4 uVP; uniform mediump vec3 uHaze; uniform float uFog; uniform mediump float uExp; out vec3 vUV; out mediump vec4 vC; out mediump vec3 vF;
void main(){ gl_Position=uVP*vec4(aP,1.); vUV=aUV; mediump float z=exp2(-uFog*gl_Position.w); vC=vec4(aC.rgb*aC.rgb*4.*uExp*z,aC.a*clamp(gl_Position.w*.8-.5,0.,1.)*clamp(aK.x*4.,0.,1.)); vF=uHaze*uExp*(1.-z); }
