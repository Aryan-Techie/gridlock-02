#version 310 es
// Water. Four waves from the table that boats float on; two layers of a picture of short ones; body coloured by its depth in the corner (aUV: how deep, how far the next wall, pier or bank); sky and town; the path of the sun; foam. Alpha: how much it mirrors, for lamps.
precision highp float;
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;
uniform vec4 uSeaX,uSeaZ,uSeaP,uSeaH,uDrift; uniform mediump vec3 uDeep,uBed; out mediump vec4 vD; out mediump vec4 vE; out mediump vec4 vS; out vec4 vW; out vec3 vG;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; vec4 a=p.x*uSeaX+p.z*uSeaZ-uSeaP,s=sin(a),q=uSeaH*cos(a); p.y+=dot(s,uSeaH); gl_Position=uVP*vec4(p,1.);
  vec3 e=p-uEye; float l=inversesqrt(dot(e,e)); mediump float u=max(dot(e,uSun)*l,0.); vE=vec4(e*.015625,u*u); vS=vec4(dot(q,uSeaX),dot(q,uSeaZ),aC.a,0.); mediump vec3 T=exp2(-aUV.x*vec3(1.79,.49,.35)); vD=vec4((uBed*T+uDeep*(1.-T))*(uUp*.6+uSunC*(.55*uSun.y)),clamp(1.2-aUV.y*.15,0.,1.));
  vW=vec4(p.xz*.0417+uDrift.xy,vec2(p.x*.8-p.z*.6,p.x*.6+p.z*.8)*.11+uDrift.zw); vG=(uS*vec4(p,1.)).xyz; }
