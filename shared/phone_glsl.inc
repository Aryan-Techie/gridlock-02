// The programs of the phone's picture, see phone.inc. What each of them has to do and may cost stands in docs/reports/phone_renderer.md, sections 3 to 5; these are the ones of its part 2b: light from all
// round and from the sun by the way a face looks, own light, haze and tone. No shadows, no lamps, no patterns yet.
// Whatever can be worked out in the corner is worked out there, for there are far fewer of them. Numbers of 16 bits (mediump) wherever their size allows it: only places, depths and what is counted in windows
// need more. No program for points may have more than 32 registers. The desktop's compiler ignores all that.
//   bash tools/shaders/mali.sh -k phone      counts them as the owner's chip would

// What holds for a whole picture: Pocket::Day has the same order. Every program gets it word for word, for a chip only takes two blocks for the same one if the sizes of the numbers agree as well.
static const char *DAY_GLSL = R"GLSL(
layout(std140) uniform Day{ highp mat4 uVP; highp vec4 uEye,uSun; mediump vec4 uSunC,uUp,uDown,uSide,uBack,uGlow,uHaze,uHazeD,uPane,uBulb,uSky[6]; };
// uEye: w how much haze a metre brings, as exp2 takes it. uSun: towards the sun or the moon. uSunC: its light; w how bright one is in the byte of own light. uUp, uDown, uSide, uBack: light from above, below, the side of the sun, the other one; w of the
// last two: where that side is, x and z. uGlow: what lamps leave on a street, w: how large a share of the homes is lit. uHaze, uHazeD: its colour away from the sun, and what comes to it towards the sun; w: exposure, share of the offices that are lit.
// uPane, uBulb: a dark window and a lit one. uSky: the six colours of the sky as in skyCol, and in w of the first three towards the sun even when it has set
)GLSL";

// ---- what all corners share ----
static const char *CORNER_GLSL = R"GLSL(
// A corner as Slim has it (phone_mesh.inc). It says in one of three ways where it is: steps from the origin of its range; METRES: metres; COPIES: steps again, and then the matrix of the piece
layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
#ifdef COPIES
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in mediump vec4 aTint;      // rows of the matrix; the colour of the piece, w: how burnt it is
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
mediump vec3 dye(){      // its colour. What takes that of its piece is darkened only now, for how much depends on how bright it is
  mediump vec3 c=aC.rgb*aC.rgb;
#ifdef COPIES
  c*=mix(vec3(1.),aTint.rgb,aM.z); mediump float l=dot(c,vec3(.33)); c*=mix(1.,.94-.30*l*sqrt(l),aM.z); c=mix(c,vec3(.0078,.0070,.0063),aTint.w);
#endif
  return c;
}
mediump vec3 round_(mediump vec3 n){ mediump float a=n.x*uSide.w+n.z*uBack.w; return mix(uDown.rgb,uUp.rgb,n.y*.5+.5)+uSide.rgb*max(a,0.)+uBack.rgb*max(-a,0.); }
mediump vec3 glow(vec3 p,mediump float up){      // the lamps of the town all together, brightest on the ground: until line 7 brings them one by one. On the cliffs beyond the river it lies higher, and in the hills there are none
  return uGlow.rgb*((.6+.4*up)*(p.x<-1985.?0.:exp2(-.19*max(p.y-(p.x<-1370.?41.:1.),0.))));
}
mediump float toSun(vec3 p){ vec2 e=p.xz-uEye.xz; mediump float a=dot(e*inversesqrt(dot(e,e)+1e-4),vec2(uSide.w,uBack.w))*.5+.5; return a*a*a; }      // 1 on the sun's side of the horizon, 0 on the other
)GLSL";

// ---- and all points ----
static const char *POINT_GLSL = R"GLSL(
#ifdef GL_ES
precision mediump float; precision mediump sampler2D; precision mediump sampler2DArray; precision mediump sampler3D;
#endif
layout(location=0) out vec4 o;      // a: how much the ground mirrors there, line 8
// Haze by depth; exposure; and the brightest channel takes the others down with it, so that a hue stays what it is. The last pass undoes that. s: see toSun
vec3 seen(vec3 k,float s){ k=mix(uHaze.rgb+uHazeD.rgb*s,k,exp2(-uEye.w/gl_FragCoord.w))*uHaze.w; return k/(1.+max(k.r,max(k.g,k.b))); }
)GLSL";

// ---- plain: whatever has no pattern of its own yet; LAND: the hills ----
static const char *VS_PLAIN = R"GLSL(
out mediump vec4 vL;
#ifdef LAND
// The ground of the hills. aC: how many leaves lie there, how much of it is bare rock, how much is mud, how bright it is; aUV.x: metres to the edge of the asphalt. aM.y: it is the wood as one sees it from above, and then aC says which colours its trees have
// and how many of them are firs. Each has the mean colour of what FS_SCENE paints there
mediump vec3 land(){
  const mediump vec3 K[8]=vec3[8](vec3(.375,.070,.019),vec3(.458,.120,.021),vec3(.463,.200,.025),vec3(.452,.226,.028),vec3(.263,.086,.023),vec3(.257,.180,.033),vec3(.375,.070,.019),vec3(.458,.120,.021));
  mediump vec3 a=aC.rgb*aC.rgb,c=mix(vec3(.134,.115,.048),vec3(.095,.056,.021),smoothstep(.30,.62,a.r)); c=mix(c*(.70+.55*aC.a),vec3(.130,.124,.111)*(.8+.4*aC.a),smoothstep(.36,.60,a.g)); c=mix(c,vec3(.052,.037,.024),a.b);
  if(aM.y>.5){ int i=int(a.r*3.99+.4); c=mix((K[i]+K[i+1]+K[i+2])*(1./3.),vec3(.080,.144,.050),a.g)*(.40+.20*aC.a); }
  return c;
}
#endif
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=ahead()*gl_Position.w; mediump vec3 n=way();
#ifdef LAND
  mediump vec3 c=land(); mediump float own=0.;
#else
  mediump vec3 c=dye(); mediump float own=aC.a*uSunC.w;
#endif
  vL=vec4(c*(round_(n)+uSunC.rgb*max(dot(n,uSun.xyz),0.)+glow(p,n.y)+own),toSun(p)); }
)GLSL";
static const char *FS_PLAIN = R"GLSL(
in vec4 vL;
void main(){ o=vec4(seen(vL.rgb,vL.a),0.); }
)GLSL";

// ---- front: walls with windows ----
// Nothing but where its windows are and which of them are lit: rooms, bars and what the glass mirrors come with line 5 of section 12.
static const char *VS_FRONT = R"GLSL(
out mediump vec4 vL; out vec2 vUV; flat out mediump vec4 vW; flat out mediump vec4 vG;      // vUV: counted in windows and floors. vW: half the width of a window, how high its middle and half its height, all in shares of that; share of them that are lit. vG: a dark window, and what tells one house from the next
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=ahead()*gl_Position.w; mediump vec3 n=way(),c=dye(); vec2 u=across()*8.;
  const mediump vec3 WR[8]=vec3[8](vec3(.62,.90,2.75),vec3(.74,.85,2.85),vec3(1.34,.95,2.45),vec3(.72,.72,2.92),vec3(1.34,.62,3.04),vec3(1.46,.98,3.18),vec3(1.30,.72,3.02),vec3(.70,.90,2.80));      // half width, sill and head of each style, the same as in FS_SCENE
  const mediump vec3 TN[8]=vec3[8](vec3(.10,.22,.22),vec3(.20,.13,.07),vec3(.22,.24,.25),vec3(.035,.038,.045),vec3(.07,.20,.13),vec3(.09,.17,.30),vec3(.09,.17,.30),vec3(.09,.17,.30));      // glass of a tower
  int m=int(aM.x*255.+.5),a=int(aM.y*255.+.5); vG=vec4(uPane.rgb,aM.y*61.);
  if(m==29){ int s=min(a+1,255)>>5; mediump vec3 w=WR[s]; vec2 P=vec2(aC.a>.998?3.2:1.+4.08*aC.a,3.4); vUV=u/P; vW=vec4(w.x*min(P.x*(1./3.2),1.2)/P.x,(w.y+w.z)*(.5/3.4),(w.z-w.y)*(.5/3.4),s>2&&s<6?uHazeD.w:uGlow.w); }
  else if(m==28){ mediump vec3 t=TN[min(int(aM.y*8.+.5),7)]; vUV=u/vec2(1.6,3.9); vW=vec4(.46,.625,.365,uHazeD.w); c=t*.55; vG.rgb=uPane.rgb*(.5+t*2.2); }
  else { vUV=u/vec2(3.1,3.3); vW=vec4(9.,.5,9.,uGlow.w); }      // the glass alone: its frame is modelled
  if(abs(n.y)>.7) vW.x=-9.,c=vec3(.19,.175,.155);      // the flat top of a box has none
  vL=vec4(c*(round_(n)+uSunC.rgb*max(dot(n,uSun.xyz),0.)+glow(p,n.y)),toSun(p)); }
)GLSL";
static const char *FS_FRONT = R"GLSL(
in vec4 vL; in highp vec2 vUV; flat in vec4 vW; flat in vec4 vG;
void main(){ highp vec2 i=floor(vUV); vec2 f=max(fwidth(vUV),vec2(.001)),q=vUV-i,b=clamp((vW.xz-abs(q-vec2(.5,vW.y)))/f+.5,0.,1.); float far=smoothstep(.22,.60,max(f.x,f.y)),w=mix(b.x*b.y,clamp(4.*vW.x*vW.z,0.,1.),far);      // what gets smaller than a point leaves its mean, or it would flicker
  highp vec3 h=fract(vec3(i,i.x+vG.w)*.1031); h+=dot(h,h.yzx+33.33); highp float x=fract((h.x+h.y)*h.z); vec2 y=vec2(fract(x*13.),fract(x*71.)); float l=mix(x<vW.w?.35+1.3*y.x*y.x:0.,vW.w*.8,far);
  o=vec4(seen(mix(vL.rgb,vG.rgb*mix(.55+.9*y.y,1.,far)+uBulb.rgb*l*mix(vec3(1.),mix(vec3(1.08,.92,.72),vec3(.86,1.06,1.30),step(.76,y.y)),1.-far),w),vL.a),0.); }
)GLSL";

// ---- cut: what a picture cuts out of a card: signs, leaves, fences ----
// The four samples of a point take their share of an edge. ONE: there is only one, so a point is there or not.
static const char *VS_CUT = R"GLSL(
uniform float uPull; uniform vec2 uTimes; uniform mediump float uWrap; out mediump vec4 vL; out vec3 vUV; out mediump vec2 vF;      // uPull: how far a sign comes forward, nought for all else. uTimes: how often the picture repeats, which layer it is. uWrap: how much light gets round a leaf. vF: how much of the colours of the picture shows, whether it has no holes
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=uPull*gl_Position.w; mediump vec3 n=way(),c=dye(); int k=uPull>0.?int(aM.y*255.+.5):0; bool bare=(k&2)!=0&&dot(n,p-uEye.xyz)>0.;      // the back of a sign is plain sheet metal
  vUV=vec3(across()*uTimes.x,aM.x*uTimes.y); vF=vec2(bare?0.:1.,float(k&1)); mediump float own=aC.a*uSunC.w; if(bare) n=-n,c=vec3(.08),own=0.;
  vL=vec4(c*(round_(n)+uSunC.rgb*max((dot(n,uSun.xyz)+uWrap)/(1.+uWrap),uWrap*.6)+glow(p,n.y)+own),toSun(p)); }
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
out mediump vec4 vL; out vec3 vD;
void main(){ vec3 d=aP.xyz; gl_Position=(uVP*vec4(uEye.xyz+d*900.,1.)).xyww; vD=d; mediump float a=toSun(uEye.xyz+d*900.),b=pow(a,1.3333),h=max(d.y,0.); mediump vec3 z=uHaze.rgb+uHazeD.rgb*a;
  mediump vec3 c=mix(mix(uSky[1].rgb,uSky[0].rgb,a),mix(uSky[3].rgb,uSky[2].rgb,b),smoothstep(0.,.26,h)); c=mix(c,uSky[4].rgb,smoothstep(.12,.80,h)); vL=vec4(mix(c,z,max(uSky[3].w*exp2(-7.2*h),smoothstep(0.,-.03,d.y))),smoothstep(-.03,.0,d.y)); }
)GLSL";
static const char *FS_DOME = R"GLSL(
in vec4 vL; in highp vec3 vD;
void main(){ highp float s=max(dot(normalize(vD),vec3(uSky[0].w,uSky[1].w,uSky[2].w)),0.); vec3 k=(vL.rgb+uSky[5].rgb*(vL.a*(pow(s,7.)*.42+pow(s,80.)*1.1)))*uHaze.w; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }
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
