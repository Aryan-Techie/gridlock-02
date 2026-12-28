#version 310 es
// Signs and lamps a second time, upside down on wet ground: added times the alpha the ground has written (destination alpha, one), without a test of the depth.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in highp vec3 vUV; in highp vec2 vW; in vec3 vC; uniform sampler2DArray uSkin; uniform sampler2D uSoft; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec2 b=texture(uSoft,vW).rg-.5; vec3 k=texture(uSkin,vec3(vUV.xy+b*.02,vUV.z),3.).rgb*vC*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
