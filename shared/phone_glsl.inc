// The programs of the phone's picture, see phone.inc. What each of them has to do and may cost stands in docs/reports/phone_renderer.md, sections 3 to 5; these are the ones of its part 2b: light from all
// round and from the sun by the way a face looks, own light, haze and tone. No shadows, no lamps, no patterns yet.
// Whatever can be worked out in the corner is worked out there, for there are far fewer of them. Numbers of 16 bits (mediump) wherever their size allows it: only places, depths and what is counted in windows
// need more. No program for points may have more than 32 registers. The desktop's compiler ignores all that.
//   bash tools/shaders/mali.sh -k phone      counts them as the owner's chip would

// What holds for a whole picture: Pocket::Day has the same order. Every program gets it word for word, for a chip only takes two blocks for the same one if the sizes of the numbers agree as well.
static const char *DAY_GLSL = R"GLSL(
layout(std140) uniform Day{ highp mat4 uVP; highp vec4 uEye,uSun; mediump vec4 uSunC,uMean,uUp,uSide,uBack,uGlow,uHaze,uHazeD,uPane,uBulb,uSky[6]; };
// uSun: towards the sun or the moon; w: 1 + .06 times the height of the ground, for the glow of the lamps. uSunC: its light; w: how bright one is in the byte of own light
// Light from all round: uMean + uUp times how far something looks up + uSide times how far it looks to the side of the sun + uBack times how far to either side; w of the last two: where that side is, x and z
// uGlow: what the lamps leave on a street. uHaze, uHazeD: the colour of the haze away from the sun, and what comes to it towards the sun; w: exposure, and how much haze a metre brings, as exp2 takes it
// uPane, uBulb: a dark window and a lit one; w: how large a share of the homes is lit, and of the offices. uSky: the six colours of the sky as in skyCol; w: of the first three towards the sun even when it has set, of the
// fourth the haze above the horizon
)GLSL";

// ---- what all corners share ----
static const char *CORNER_GLSL = R"GLSL(
// A corner as Slim has it (phone_mesh.inc). It says in one of three ways where it is: steps from the origin of its range; METRES: metres; COPIES: steps again, and then the matrix of the piece
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
#ifdef COPIES
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in mediump vec4 aTint; layout(location=9) in mediump vec4 aHas;      // rows of the matrix; the colour of the piece, w: how burnt it is; x: toSun() of its middle, the rest is free
#endif
#ifndef METRES
uniform vec3 uAt,uStep;
#endif
invariant gl_Position;      // one place comes out the same in every program, or a crack would open where two of them meet
vec3 place(){
#ifdef METRES
  return aP.xyz;
#else
  vec3 p=aP.xyz*uStep+uAt;
#ifdef COPIES
  p=vec3(dot(aI0,vec4(p,1.)),dot(aI1,vec4(p,1.)),dot(aI2,vec4(p,1.)));
#endif
  return p;
#endif
}
// How far paint comes forward: it wins over the surface it lies on, however far away. In metres there is no room for that, so the material has to say it
float ahead(){
#ifdef METRES
  return abs(aM.x-19./255.)<.001?5e-7:0.;
#else
  return aP.w*(5e-7/32767.);
#endif
}
vec2 across(){ return aUV*(aN.w<-.1?1.:aN.w>.6?256.:32.); }      // repeats, or where on its page
mediump vec3 way(){
#ifdef COPIES
  return normalize(vec3(dot(aI0.xyz,aN.xyz),dot(aI1.xyz,aN.xyz),dot(aI2.xyz,aN.xyz)));
#else
  return aN.xyz;
#endif
}
mediump vec3 dye(){      // its colour, and that of the piece where it takes it
#ifdef COPIES
  return mix(aC.rgb*aC.rgb*mix(vec3(1.),aTint.rgb,aM.z),vec3(.0078,.0070,.0063),aTint.w);
#else
  return aC.rgb*aC.rgb;
#endif
}
// Light from all round, which has a side towards the sun; the sun; and the lamps of the town all together, brightest on the ground: until line 7 brings them one by one
mediump vec3 light(mediump vec3 n,vec3 p){
  mediump float a=n.x*uSide.w+n.z*uBack.w; return uMean.rgb+uUp.rgb*n.y+uSide.rgb*a+uBack.rgb*abs(a)+uSunC.rgb*max(dot(n,uSun.xyz),0.)+uGlow.rgb*(max(.3+.9*n.y,0.)*clamp(uSun.w-p.y*.06,0.,1.));
}
mediump float toSun(vec3 p){      // 1 on the sun's side of the horizon, 0 on the other
#ifdef COPIES
  return aHas.x;
#else
  vec2 e=p.xz-uEye.xz; mediump float a=dot(e*inversesqrt(dot(e,e)+1e-4),vec2(uSide.w,uBack.w))*.5+.5; return a*a*a;
#endif
}
)GLSL";

// ---- and all points ----
static const char *POINT_GLSL = R"GLSL(
#ifdef GL_ES
precision mediump float; precision mediump sampler2D; precision mediump sampler2DArray; precision mediump sampler3D;
#endif
layout(location=0) out vec4 o;      // a: how much the ground mirrors there, line 8
// Haze by depth; exposure; and the brightest channel takes the others down with it, so that a hue stays what it is. The last pass undoes that. s: see toSun
vec3 seen(vec3 k,float s){ highp float d=uHazeD.w/gl_FragCoord.w; float e=exp2(-d); k=mix(uHaze.rgb+uHazeD.rgb*s,k,e)*uHaze.w; return k/(1.+max(k.r,max(k.g,k.b))); }      // d and e by themselves: what has once been said to be 16 bits stays it, or all that follows would be worked out in 32
)GLSL";

// ---- plain: whatever has no pattern of its own yet ----
static const char *VS_PLAIN = R"GLSL(
out mediump vec4 vL;
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=ahead()*gl_Position.w; mediump vec3 n=way(); vL=vec4(dye()*(light(n,p)+aC.a*uSunC.w),toSun(p)); }
)GLSL";
static const char *FS_PLAIN = R"GLSL(
in vec4 vL;
void main(){ o=vec4(seen(vL.rgb,vL.a),0.); }
)GLSL";

// ---- front: walls with windows ----
// Nothing but where its windows are and which of them are lit: rooms, bars and what the glass mirrors come with line 5 of section 12. uv counts bays and floors. aM: half the width and half the height of a window, in shares
// of those; 0 homes, a half offices, 1 a wall of glass whose colour that of the corner is. aC.a: tells one house from the next
static const char *VS_FRONT = R"GLSL(
out mediump vec4 vL; out vec2 vUV; flat out mediump vec4 vW; flat out mediump vec2 vG;      // vW: half a window, how high its middle is, half its height; share of them that are lit. vG: the house; how much of the wall's colour its glass has
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); vL=vec4(dye()*light(way(),p),toSun(p)); vUV=across(); vW=vec4(aM.x*1.5-.5,aM.y+.243,aM.y,aM.z<.25?uPane.w:uBulb.w); vG=vec2(aC.a*61.,aM.z>.75?.8:0.); }
)GLSL";
static const char *FS_FRONT = R"GLSL(
in vec4 vL; in highp vec2 vUV; flat in vec4 vW; flat in vec2 vG;
void main(){ highp vec2 i=floor(vUV); vec2 q=vUV-i,f=fwidth(vUV),b=clamp((vW.xz-abs(q-vec2(.5,vW.y)))/max(f,vec2(.001))+.5,0.,1.); float m=max(f.x,f.y),w=mix(b.x*b.y,max(4.*vW.x*vW.z,0.),clamp(m*1.7-.7,0.,1.));      // what is smaller than a point leaves its mean
  float v=max(log2(m*7.),0.),e=exp2(-floor(v)); highp float x=fract(dot(floor(i*e),vec2(.7548777,.5698403))+vG.x); x=fract(x*(x*97.3+13.7)*7.1);      // the smaller they get, the more of them go on and off together: 2, 4, 8 .. a side. Or they would flicker
  float l=mix(x<vW.w?.4+1.2*fract(x*37.):0.,vW.w,1.-e/(1.+fract(v)))*(1.+min(v,3.)*.15); o=vec4(seen(mix(vL.rgb,vL.rgb*vG.y+uPane.rgb+uBulb.rgb*l,w),vL.a),0.); }      // from afar they look brighter against the dark, as they do to the eye
)GLSL";

// ---- cut: what a picture cuts out of a card: signs, leaves, fences ----
// The four samples of a point take their share of an edge. ONE: there is only one, so a point is there or not.
static const char *VS_CUT = R"GLSL(
uniform float uPull; uniform vec2 uTimes; uniform mediump float uWrap; out mediump vec4 vL; out vec3 vUV; out mediump vec2 vF;      // uPull: how far a sign comes forward, nought for all else. uTimes: how often the picture repeats, which layer it is. uWrap: how much light gets through a leaf. vF: how much of the colours of the picture shows, whether it has no holes
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=uPull*gl_Position.w; mediump vec3 n=way(); vUV=vec3(across()*uTimes.x,aM.x*uTimes.y);
  mediump float k=uPull>0.?floor(aM.y*255.+.5):0.,bare=k>1.5&&dot(n,p-uEye.xyz)>0.?1.:0.; vF=vec2(1.-bare,fract(k*.5)*2.);      // the back of a sign is plain sheet metal
  vL=vec4(mix(dye(),vec3(.08),bare)*(light(n,p)+uSunC.rgb*uWrap+aC.a*uSunC.w*vF.x),toSun(p)); }
)GLSL";
static const char *FS_CUT = R"GLSL(
in vec4 vL; in highp vec3 vUV; in vec2 vF; uniform sampler2DArray uPage; uniform float uCrown,uEdge;      // uCrown: the picture holds no colours but how light a leaf is and how near the front it lies. uEdge: how soft its edges are at least
void main(){ vec4 t=texture(uPage,vUV); float a=max(clamp((t.a-.5)/max(fwidth(t.a),uEdge)+.5,0.,1.),vF.y);
#ifdef ONE
  if(a<.5) discard;
#endif
  vec3 c=mix(t.rgb,vec3((t.r*1.35+.10)*(.60+.62*t.b)),uCrown); o=vec4(seen(vL.rgb*mix(vec3(1.),c,vF.x),vL.a),a); }
)GLSL";

// ---- sky: a dome round the eye, behind everything ----
static const char *VS_SKY = R"GLSL(
out mediump vec4 vL; out mediump vec3 vD;      // vD: how far from the sun
void main(){ vec3 d=aP.xyz; gl_Position=(uVP*vec4(uEye.xyz+d*900.,1.)).xyww; vD=d-vec3(uSky[0].w,uSky[1].w,uSky[2].w); mediump float a=toSun(uEye.xyz+d*900.),b=a*sqrt(sqrt(a)),h=max(d.y,0.); mediump vec3 z=uHaze.rgb+uHazeD.rgb*a;
  mediump vec3 c=mix(mix(uSky[1].rgb,uSky[0].rgb,a),mix(uSky[3].rgb,uSky[2].rgb,b),smoothstep(0.,.26,h)); c=mix(c,uSky[4].rgb,smoothstep(.12,.80,h)); vL=vec4(mix(c,z,max(uSky[3].w*exp2(-7.2*h),smoothstep(0.,-.03,d.y))),smoothstep(-.03,.0,d.y)); }
)GLSL";
static const char *FS_DOME = R"GLSL(
in vec4 vL; in vec3 vD;
void main(){ float d=dot(vD,vD),a=1./(1.+d*3.),b=1./(1.+d*12.); b*=b; vec3 k=(vL.rgb+uSky[5].rgb*(vL.a*(a*a*.42+b*b*1.1)))*uHaze.w; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }      // nearly the powers 7 and 80 of skyCol
)GLSL";

// ---- last: into the window ----
// Stretched; one read of a small table that holds contrast, colour and gamma; darker corners; fade. All text follows in the same pass.
static const char *VS_LAST = R"GLSL(
uniform vec4 uSpan; out vec2 vQ; out vec2 vU;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.; gl_Position=vec4(q,0.,1.); vQ=q; vU=q*uSpan.xy+uSpan.zw; }
)GLSL";
static const char *FS_LAST = R"GLSL(
in vec2 vQ; in highp vec2 vU; uniform sampler2D uPic; uniform sampler3D uTable; uniform vec2 uFade;
void main(){ vec3 k=texture(uTable,sqrt(texture(uPic,vU).rgb)*(31./32.)+.5/32.).rgb; o=vec4(k*(uFade.x-uFade.y*dot(vQ,vQ)),1.); }
)GLSL";
