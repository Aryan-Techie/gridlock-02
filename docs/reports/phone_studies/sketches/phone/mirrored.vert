#version 310 es
// Signs and lamps a second time, upside down on wet ground: added times the alpha the ground has written (destination alpha, one), without a test of the depth.
precision highp float;
layout(location=0) in vec4 aP; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM; uniform mat4 uVP; uniform vec4 uTile,uDrift; uniform float uRoad; out vec3 vUV; out vec2 vW; out mediump vec3 vC;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; p.y=uRoad-(p.y-uRoad)*1.3; gl_Position=uVP*vec4(p,1.); vUV=vec3(aUV,aM.x*255.); vW=gl_Position.xy/gl_Position.w*vec2(3.,.7)+uDrift.xy; vC=aC.rgb*aC.rgb*aC.a; }
