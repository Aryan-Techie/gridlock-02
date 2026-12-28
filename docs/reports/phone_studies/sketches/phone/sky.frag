#version 310 es
// The sky: a dome of some 250 triangles. One picture for its colours and the glow round the sun, one for the clouds, which lie in a sheet and drift by moving where they are read; both are drawn now and then by the long shader, with exposure, tone and half a step of noise in them. Sun, moon and stars are sprites.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in highp vec4 vUV; in float vA; uniform sampler2D uDome,uClouds; layout(location=0) out vec4 o;
void main(){ vec4 c=texture(uClouds,vUV.xy); o=vec4(mix(texture(uDome,vUV.zw).rgb,c.rgb,c.a*vA),0.); }
