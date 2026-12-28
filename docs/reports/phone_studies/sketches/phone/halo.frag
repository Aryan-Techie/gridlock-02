#version 310 es
// Halos of lamps, sun and moon, rims of light round signs: added after the tone (one, one minus source colour), so that they never burn out.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec2 vUV; in vec3 vC; uniform sampler2D uDisc; layout(location=0) out vec4 o;
void main(){ o=vec4(vC*texture(uDisc,vUV).r,0.); }
