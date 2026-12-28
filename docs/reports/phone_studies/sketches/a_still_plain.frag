#version 310 es
precision mediump float; precision mediump sampler2DArray;
in vec4 vN; in vec4 vC; in highp vec3 vUV; uniform sampler2DArray uSkin; uniform vec3 uSun,uUp,uDown,uSunC; out vec4 o;
void main(){ vec3 n=normalize(vN.xyz); vec3 l=mix(uDown,uUp,n.y*.5+.5)+uSunC*max(dot(n,uSun),0.); o=vec4(texture(uSkin,vUV).rgb*vC.rgb*l,1.); }
