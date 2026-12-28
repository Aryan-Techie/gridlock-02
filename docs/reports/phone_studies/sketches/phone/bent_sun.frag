#version 310 es
// A dented car. Seven by three by four knots hold how far the skin has moved, and beside them how far it has turned, worked out once at the blow; the chip blends between knots itself. Few, drawn one by one: as attributes its matrix cost 64 registers. By day and at dusk, with the shadow maps
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArrayShadow uShadow; uniform highp vec4 uFar;
in vec4 vN; in vec3 vE; uniform samplerCube uTown;
void main(){ highp vec4 v=max(abs(vG.x-.5),abs(vG.y-.5))<.49?vec4(vG.xy,0.,vG.z):vec4(vG.xy*uFar.xy+uFar.zw,1.,vG.z); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)); vec3 N=normalize(vN.xyz),R=reflect(vE,N); float f=clamp(1.+dot(vE,N),0.,1.),f2=f*f; f2=vN.w+(1.-vN.w)*f2*f2; vec3 m=texture(uTown,R).rgb;
  vec3 k=q.rgb*2.*(vL.rgb+vS.rgb*texture(uShadow,v))*(1.-f2)+m*m*4.*f2;
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
