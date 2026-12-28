#version 310 es
// People farther off and in the stands: where this corner is at two moments of what somebody does, blended; the way it faces is folded into a square, eight bits a side. By day and at dusk, with the shadow maps
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in mediump vec4 aTint; layout(location=9) in mediump vec4 aLc; layout(location=10) in mediump vec4 aLd; uniform float uBox;
layout(location=11) in vec4 aAct; uniform highp isampler2DArray uFolk;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;
void main(){ ivec3 at=ivec3(gl_VertexID&1023,gl_VertexID>>10,int(aAct.x)); ivec4 a=texelFetch(uFolk,at,0),b=texelFetch(uFolk,ivec3(at.xy,int(aAct.y)),0); vec4 q=vec4(mix(vec3(a.xyz),vec3(b.xyz),aAct.z)*(1./8192.),1.); vec3 p=vec3(dot(aI0,q),dot(aI1,q),dot(aI2,q)); gl_Position=uVP*vec4(p,1.);
  mediump vec2 f=mix(vec2(a.w>>8&255,a.w&255),vec2(b.w>>8&255,b.w&255),aAct.z)*(1./127.5)-1.; mediump vec3 m=vec3(f,1.-abs(f.x)-abs(f.y)); m.xy-=sign(f)*max(-m.z,0.);
  mediump vec3 n=normalize(vec3(dot(aI0.xyz,m),dot(aI1.xyz,m),dot(aI2.xyz,m))),c=aC.rgb*aC.rgb*(aM.z>.5?aTint.rgb:vec3(1.)); vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);
  vUV=aUV*(aN.w>0.?32.:1.); vL=vec4(c*((mix(uDown,uUp,n.y*.5+.5)*aM.w+aC.a*uGain)+aLc.rgb*aLc.rgb*(1.8+2.2*max(dot(n,aLd.xyz),0.))),aM.x*255.); vS=vec4(c*uSunC*max(dot(n,uSun),0.),s*s); vG=(uS*vec4(p+n*.05,1.)).xyz; }
