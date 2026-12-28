#version 310 es
// A shop: the back wall and what stands before it, each shifted by how slanted one looks, so that the room has depth. Its own lamps light it.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in highp vec4 vUV; in vec4 vC; uniform sampler2DArray uShops; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec4 b=texture(uShops,vec3(vUV.xy,vL.a)),g=texture(uShops,vec3(vUV.zw,vL.a+1.)); vec3 k=mix(b.rgb*(.5+b.a),g.rgb,g.a)*vL.rgb+vC.rgb; k=mix(uHaze+uHazeD*vC.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
