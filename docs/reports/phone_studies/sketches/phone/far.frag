#version 310 es
// Houses beyond 150 m, boxes with the same fronts, one program for every hour. No shadow map: the shade of the corner stands in for it. Lit windows go together in groups of 2, 4, 8 as they get small (uGroup, one for each block), or they would flicker.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
in vec4 vW; uniform highp vec4 uGroup; uniform vec3 uRoom,uMir,uMirD,uBulb;
float dice(highp vec2 c){ highp vec3 h=fract(vec3(floor(c),vW.x).xyx*.1031); h+=dot(h,h.yzx+33.33); return fract((h.x+h.y)*h.z); }
void main(){ vec4 q=texture(uSkin,vec3(vUV,vL.a)); float x=dice(vUV*uGroup.x),y=dice(vUV*uGroup.y),l=mix(x<vW.y?1.-x:0.,y<vW.y?1.-y:0.,uGroup.z);
  vec3 k=mix(q.rgb*2.*(vL.rgb+vS.rgb),uRoom+uBulb*l+uMir+uMirD*vW.w,q.a);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
