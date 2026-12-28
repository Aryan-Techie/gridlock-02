#version 310 es
// Smoke, dust, fire, marks on the ground: one read of a sheet; the processor has worked out its light. Thin near the ground (aK) and near the eye, for there is no depth to ask.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in highp vec3 vUV; in vec4 vC; in vec3 vF; uniform sampler2DArray uPuffs; layout(location=0) out vec4 o;
void main(){ vec4 t=texture(uPuffs,vUV); float a=t.a*vC.a; vec3 k=vC.rgb*t.rgb+vF; o=vec4(k*a/(1.+max(k.r,max(k.g,k.b))),a); }
