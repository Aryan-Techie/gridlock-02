#version 310 es
precision highp float;
layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in vec4 aC; layout(location=4) in vec4 aM;
uniform mat4 uVP; uniform vec4 uTile;   // place and step of the tile
out mediump vec4 vN; out mediump vec4 vC; out vec3 vUV;
void main(){ vec3 p=aP*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); vN=aN; vC=aC; vUV=vec3(aUV*aM.y*64.,floor(aM.x*255.+.5)); }
