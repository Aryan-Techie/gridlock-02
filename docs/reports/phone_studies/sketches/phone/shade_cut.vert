#version 310 es
// Shadow maps, what is cut out. Everything else goes there with the first half of its corner and no program for points at all.
precision highp float;
layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=4) in mediump vec4 aM; uniform mat4 uVP; uniform vec4 uTile; out vec3 vUV;
void main(){ gl_Position=uVP*vec4(aP.xyz*uTile.w+uTile.xyz,1.); vUV=vec3(aUV*(aN.w>0.?32.:1.),aM.x*255.); }
