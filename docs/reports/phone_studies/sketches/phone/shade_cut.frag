#version 310 es
// Shadow maps, what is cut out. Everything else goes there with the first half of its corner and no program for points at all.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in highp vec3 vUV; uniform sampler2DArray uSkin;
void main(){ if(texture(uSkin,vUV).a<.5) discard; }
