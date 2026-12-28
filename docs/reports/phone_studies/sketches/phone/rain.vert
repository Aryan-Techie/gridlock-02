#version 310 es
// Rain: a drop is one triangle, its place comes from its number alone. The map of the lamps and the one of the roofs are read at its corners.
precision highp float;
uniform mat4 uVP,uRainM; uniform vec4 uDrop,uMap; uniform vec3 uCam; uniform highp sampler2D uRoof; uniform mediump vec3 uC; uniform mediump sampler2DArray uLamps; out mediump vec4 vC;
void main(){ int i=gl_VertexID/3,c=gl_VertexID%3; vec3 h=fract(float(i)*vec3(.7548777,.5698403,.3819660)),B=vec3(24.,14.,24.),v=vec3(-1.1,-9.4,.7),p=uCam+mod(h*B+v*uDrop.x-uCam,B)-B*.5; vec4 t=uRainM*vec4(p,1.); vec3 e=p-uCam; float d=length(e); mediump vec4 a=textureLod(uLamps,vec3(p.xz*uMap.x+uMap.yz,0.),0.);
  float w=max(.002,d*uDrop.y); vC=vec4((uC+a.rgb*a.rgb*.5)*(float(c==1)*.6*clamp((d-.8)*.4,0.,1.)*clamp((12.-d)*.2,0.,1.)*min(.004/w,1.)),0.); vec3 r=normalize(cross(v,e))*w; p+=c==0?r:c==2?-r:v*.04; gl_Position=h.z>uDrop.z||textureLod(uRoof,t.xy*.5+.5,0.).r<t.z*.5+.4995?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }
