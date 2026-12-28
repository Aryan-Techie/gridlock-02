#version 310 es
// The sky: a dome of some 250 triangles. One picture for its colours and the glow round the sun, one for the clouds, which lie in a sheet and drift by moving where they are read; both are drawn now and then by the long shader, with exposure, tone and half a step of noise in them. Sun, moon and stars are sprites.
precision highp float;
layout(location=0) in vec4 aP; uniform mat4 uVP; uniform vec3 uEye; uniform vec4 uDrift; out vec4 vUV; out mediump float vA;
void main(){ vec3 d=aP.xyz; float y=max(d.y,0.); gl_Position=(uVP*vec4(uEye+d*uDrift.z,1.)).xyww; vUV=vec4(d.xz*(.0909/(y+.11))+uDrift.xy,d.xz*(.5/(1.+y))+.5); vA=clamp(d.y*9.-.1,0.,1.); }
