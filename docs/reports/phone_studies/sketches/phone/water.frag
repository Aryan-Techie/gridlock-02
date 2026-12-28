#version 310 es
// Water. Four waves from the table that boats float on; two layers of a picture of short ones; body coloured by its depth in the corner (aUV: how deep, how far the next wall, pier or bank); sky and town; the path of the sun; foam. Alpha: how much it mirrors, for lamps.
precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;
in vec4 vD; in vec4 vE; in vec4 vS; in highp vec4 vW; in highp vec3 vG; uniform sampler2D uWave; uniform samplerCube uTown; uniform sampler2DArrayShadow uShadow; uniform vec3 uSun,uSunC,uHaze,uHazeD,uFoam; uniform highp float uFog; uniform float uExp,uChop,uPeak; layout(location=0) out vec4 o;
void main(){ vec3 a=texture(uWave,vW.xy).rgb,b=texture(uWave,vW.zw).rgb; vec3 N=normalize(vec3(vS.x+(a.x+b.x-1.)*uChop,1.,vS.y+(a.y+b.y-1.)*uChop)),E=normalize(vE.xyz); float d=dot(E,N),f=clamp(1.+d,0.,1.),f2=f*f; f2=.02+.98*f2*f2*f; vec3 R=E-2.*d*N; R.y=abs(R.y);
  vec3 m=texture(uTown,R).rgb; vec3 k=mix(vD.rgb,m*m*4.+uSunC*(exp2((dot(R,uSun)-1.)*uPeak)*uPeak*.06*texture(uShadow,vec4(vG.xy,1.,vG.z))),f2); k=mix(k,uFoam,clamp((a.z+b.z-2.+vD.a+vS.z)*3.,0.,.6));
  k=mix(uHaze+uHazeD*vE.w,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),f2); }
