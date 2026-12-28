#version 310 es
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DShadow;
in vec4 vL; in vec4 vS; in highp vec3 vUV; in highp vec4 vP; in vec4 vH; uniform sampler2DArray uSkin; uniform sampler2DShadow uShadow; uniform sampler2D uAbove; uniform highp vec4 uMap; uniform float uExp; out vec4 o;
void main(){ vec4 a=texture(uAbove,vP.xz*uMap.xy+uMap.zw); vec3 t=texture(uSkin,vUV).rgb; vec3 k=t*(vL.rgb+vS.rgb*texture(uShadow,vP.xyz)+a.rgb*a.rgb*4.*clamp(1.3-vP.w*.12,0.,1.)*(.6+.4*vS.a)); k=mix(k,vH.rgb,vH.a)*uExp; k=k*(2.51*k+.03)/(k*(2.43*k+.59)+.14); o=vec4(k,1.); }
