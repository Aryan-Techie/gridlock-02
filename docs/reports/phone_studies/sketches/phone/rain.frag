#version 310 es
// Rain: a drop is one triangle, its place comes from its number alone. The map of the lamps and the one of the roofs are read at its corners.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vC; layout(location=0) out vec4 o;
void main(){ o=vC; }
