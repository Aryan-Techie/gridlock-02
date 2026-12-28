#version 310 es
// Streets and pavements in rain: puddles, the sky and the town in them; alpha says how much the ground mirrors, for signs and lamps that are drawn upside down afterwards. In the sun as long as it dries after a shower. Light: sun
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
uniform sampler2DArrayShadow uShadow; uniform highp vec4 uFar;
uniform sampler2D uSoft; uniform samplerCube uTown; uniform mat3 uRay; uniform float uWet,uDark;
void main(){ highp vec4 v=max(abs(vG.x-.5),abs(vG.y-.5))<.49?vec4(vG.xy,0.,vG.z):vec4(vG.xy*uFar.xy+uFar.zw,1.,vG.z); 
  vec4 q=texture(uSkin,vec3(vUV,vL.a)); vec2 b=texture(uSoft,vUV*.149).rg; vec3 k=q.rgb*(1.6+.8*b.r)*(vL.rgb+vS.rgb*texture(uShadow,v));
  vec3 r=uRay*vec3(gl_FragCoord.xy*.0009765625,1.); float d=clamp(1.+r.y*.87,0.,1.),d2=d*d,m=uWet*(.04+.96*d2*d2)*(.25+.75*clamp((b.g-q.a)*3.+uWet-.2,0.,1.)); k=mix(k*uDark,texture(uTown,vec3(r.x,-r.y,r.z)).rgb*2.,m);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),m); }
