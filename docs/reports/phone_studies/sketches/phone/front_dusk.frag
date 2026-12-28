#version 310 es
// Houses near by: the tile holds two bays by two floors in true colours, its alpha says where glass is; behind the glass one of twelve rooms, lit or not, by the number of the window. Light: dusk
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArrayShadow uShadow; uniform sampler2DArray uLamps; uniform float uLevel;
in highp vec3 vF; in vec3 vT;
in vec4 vW; uniform sampler2DArray uRooms; uniform vec3 uRoom,uMir,uMirD,uBulb,uBulbD;
void main(){ vec4 a=texture(uLamps,vec3(vG.xy,uLevel)); vec3 l=a.rgb*a.rgb*clamp(a.a*22.4-vG.z,0.,1.); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)); highp vec2 c=vUV*2.; highp vec3 h=fract(vec3(floor(c),vW.x).xyx*.1031); h+=dot(h,h.yzx+33.33); highp float x=fract((h.x+h.y)*h.z); vec2 y=vec2(fract(x*13.),fract(x*71.));
  vec3 g=texture(uRooms,vec3(c,floor(y.x*12.)+vW.z)).rgb*(uRoom+(x<vW.y?(uBulb+uBulbD*y.x)*(.4+y.y):vec3(0.)))+uMir+uMirD*vW.w; vec3 k=mix(q.rgb*2.*(vL.rgb+vS.rgb*texture(uShadow,vec4(vF.xy,1.,vF.z))+vT*l),g,q.a);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
