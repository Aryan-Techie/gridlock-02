#version 310 es
// A tree from afar: a card of four corners that turns to the eye. aP: its foot, w half its height with the sign of the corner; aN.x half its width with the sign, y which picture. The picture holds how the leaves face (RG), how light they are (B) and cover.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vL; in vec4 vS; in highp vec3 vUV; in vec3 vD; uniform sampler2DArray uPort; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec4 q=mix(texture(uPort,vUV),texture(uPort,vec3(vUV.x,vUV.y+.5,vUV.z)),vL.a); vec2 m=q.xy*2.-1.; float d=dot(vec3(m,sqrt(max(1.-dot(m,m),0.))),vD); vec3 k=(vL.rgb+vS.rgb*max(d*.75+.25,0.))*(q.b*2.);
  k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),clamp((q.a-.5)/max(fwidth(q.a),.004)+.5,0.,1.)); }
