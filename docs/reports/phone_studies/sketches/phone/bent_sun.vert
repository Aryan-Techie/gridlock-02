#version 310 es
// A dented car. Seven by three by four knots hold how far the skin has moved, and beside them how far it has turned, worked out once at the blow; the chip blends between knots itself. Few, drawn one by one: as attributes its matrix cost 64 registers. By day and at dusk, with the shadow maps
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform vec4 uI0,uI1,uI2,uDentAt; uniform mediump vec4 uTint,uLc,uLd; uniform float uBox; uniform highp sampler3D uDent;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
out mediump vec4 vN; out mediump vec3 vE;
void main(){ vec3 b=aP.xyz*uBox,at=clamp(b*uDentAt.xyz+vec3(.5,uDentAt.w,.5),vec3(0.),vec3(1.))*vec3(.4285714,.0083333,.75)+vec3(.0357143,uTint.w,.125); vec4 q=vec4(b+textureLod(uDent,at,0.).xyz,1.); vec3 p=vec3(dot(uI0,q),dot(uI1,q),dot(uI2,q)); gl_Position=uVP*vec4(p,1.);
  mediump vec3 m=aN.xyz+cross(textureLod(uDent,at+vec3(.5,0.,0.),0.).xyz,aN.xyz);
  mediump vec3 n=normalize(vec3(dot(uI0.xyz,m),dot(uI1.xyz,m),dot(uI2.xyz,m))),c=aC.rgb*aC.rgb*(aM.z>.5?uTint.rgb:vec3(1.)); vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*((mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain)+uLc.rgb*uLc.rgb*(1.8+2.2*max(dot(n,uLd.xyz),0.))),aM.x*255.); vS=vec4(c*uSunC*max(dot(n,uSun),0.),s*s); vG=(uS*vec4(p+n*.05,1.)).xyz; vN=vec4(n,aM.y); vE=e*inversesqrt(dot(e,e)); }
