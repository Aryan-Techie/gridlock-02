#version 310 es
// The sky: a picture of the half sphere, drawn a strip at a time by the long shader, with exposure, tone and half a step of noise against bands in it. Sun, moon and stars are sprites.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in highp vec3 vR; uniform sampler2D uDome; layout(location=0) out vec4 o;
void main(){ highp float y=max(vR.y,0.); o=vec4(texture(uDome,vR.xz*(.5/(sqrt(dot(vR.xz,vR.xz)+y*y)+y))+.5).rgb,0.); }
