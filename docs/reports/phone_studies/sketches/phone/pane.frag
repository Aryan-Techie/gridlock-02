#version 310 es
// Panes one sees through: only what they mirror and their tint, laid over the picture.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vN; in vec4 vE; in vec4 vT; uniform samplerCube uTown; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec3 N=normalize(vN.xyz); float f=1.-abs(dot(vE.xyz,N)),f2=f*f; f2=vN.w+(1.-vN.w)*f2*f2*f; vec3 m=texture(uTown,reflect(vE.xyz,N)).rgb; float a=max(f2,vT.a); vec3 k=mix(uHaze+uHazeD*vE.w,mix(vT.rgb,m*m*4.,f2/a),exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k*a/(1.+max(k.r,max(k.g,k.b))),a); }
