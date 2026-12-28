#version 310 es
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DShadow;
in vec4 vL; in vec4 vS; in highp vec3 vUV; in highp vec4 vP; in vec4 vH; uniform sampler2DArray uSkin; uniform sampler2DShadow uShadow; uniform float uExp; out vec4 o;
void main(){ vec3 k=texture(uSkin,vUV).rgb*(vL.rgb+vS.rgb*texture(uShadow,vP.xyz)); k=mix(k,vH.rgb,vH.a)*uExp; k=k*(2.51*k+.03)/(k*(2.43*k+.59)+.14); o=vec4(k,1.); }
