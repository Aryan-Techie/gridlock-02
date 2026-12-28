#version 310 es
// The sky: a picture of the half sphere, drawn a strip at a time by the long shader, with exposure, tone and half a step of noise against bands in it. Sun, moon and stars are sprites.
precision highp float;
uniform mat3 uRay; out vec3 vR;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.; gl_Position=vec4(q,.9999999,1.); vR=uRay*vec3(q,1.); }
