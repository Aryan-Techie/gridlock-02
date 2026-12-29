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
layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in mediump vec4 aTint; layout(location=9) in mediump vec4 aHas;      // rows of the matrix; the colour of the piece, w: how burnt it is; x: toSun() of its middle; yzw: of somebody in a crowd two moments of what he does and how much of the second; y: of a dented body its row in uDent
#endif
#ifndef METRES
uniform vec3 uAt,uStep;
#endif
#ifndef ALONE
invariant gl_Position;      // one place comes out the same in every program, or a crack would open where two of them meet. ALONE: nothing meets it
#endif
#ifdef BENT
// Seven by three by four knots hold how far the skin of a dented body has moved there, and beside them how it has turned (Pocket::knots); the chip blends between knots by itself. w of the first: how much the sheet is
// squeezed; it does not shrink but folds, and aP.w says how high at this corner; of the second: how badly it looks there. uBody, for every kind of body: one by its length, height and width; how high its middle lies
uniform highp sampler3D uDent; uniform vec4 uBody[24];
vec3 knot(vec3 p,vec4 b){ return clamp((p-vec3(0.,b.w,0.))*b.xyz+.5,0.,1.)*vec3(6./14.,2./240.,.75)+vec3(.5/14.,(aHas.y*765.+.5)/240.,.125); }
vec4 body(){ return uBody[int(aHas.z*255.+.5)]; }
mediump vec4 turn(){ return textureLod(uDent,knot(aP.xyz*uStep+uAt,body())+vec3(.5,0.,0.),0.); }
#endif
#ifdef COPIES
vec3 there(vec3 p){ return vec3(dot(aI0,vec4(p,1.)),dot(aI1,vec4(p,1.)),dot(aI2,vec4(p,1.))); }
#endif
vec3 place(){
#ifdef METRES
  return aP.xyz;
#else
  vec3 p=aP.xyz*uStep+uAt;
#ifdef BENT
  vec4 b=body(),d=textureLod(uDent,knot(p,b),0.); vec2 s=vec2(.35+max(p.y-b.w,-.12),p.z); p+=d.xyz; p.yz+=s*(inversesqrt(dot(s,s))*d.w*aP.w*(.125/32766.));
#ifdef CARD
  p+=aN.xyz*min(.16*d.w+.02*length(d.xyz),.035);      // lettering stands further off, for its corners are not those of the sheet below it
#endif
#endif
#ifdef COPIES
  p=there(p);
#endif
  return p;
#endif
}
// What place() has said, for the light. Of a dented body the place without its dent will do there, and one read less: the chip works out all that is not the place in a second run of its own
vec3 about(vec3 p){
#ifdef BENT
  return there(aP.xyz*uStep+uAt);
#else
  return p;
#endif
}
// How far paint comes forward: it wins over the surface it lies on, however far away. In metres there is no room for that, so the material has to say it
float ahead(){
#ifdef METRES
  return abs(aM.x-19./255.)<.001?5e-7:0.;
#else
  return aP.w>32766.5?5e-7:0.;
#endif
}
vec2 across(){ return aUV*(aN.w<-.1?1.:aN.w>.6?256.:32.); }      // repeats, or where on its page
#ifdef COPIES
mediump vec3 facing(mediump vec3 n){ return normalize(vec3(dot(aI0.xyz,n),dot(aI1.xyz,n),dot(aI2.xyz,n))); }
#endif
mediump vec3 way(){
#ifdef BENT
  return facing(aN.xyz+cross(turn().xyz,aN.xyz));
#elif defined(COPIES)
  return facing(aN.xyz);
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
// Light from all round, which has a side towards the sun; the sun, sun: how much of it a side gets that looks at it, and how much every side; and the lamps of the town all together, brightest on the ground: until line 7
// brings them one by one
mediump vec3 light(mediump vec3 n,vec3 p,mediump vec2 sun){
  mediump float a=n.x*uSide.w+n.z*uBack.w; return uMean.rgb+uUp.rgb*n.y+uSide.rgb*a+uBack.rgb*abs(a)+uSunC.rgb*(max(dot(n,uSun.xyz),0.)*sun.x+sun.y)+uGlow.rgb*(max(.3+.9*n.y,0.)*clamp(uSun.w-p.y*.06,0.,1.));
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
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=ahead()*gl_Position.w; mediump vec3 n=way(); vL=vec4(dye()*(light(n,p,vec2(1.,0.))+aC.a*uSunC.w),toSun(p)); }
)GLSL";
static const char *FS_PLAIN = R"GLSL(
in vec4 vL;
void main(){ o=vec4(seen(vL.rgb,vL.a),0.); }
)GLSL";

// ---- bent: a vehicle that has been through something ----
// Its lacquer is scuffed and cracked where it was hit, light on dark colours and dark on light ones, and the folds have a light and a dark side: uScuff has both (Pocket::scuffs). uv of lacquer says where on the body it is.
static const char *VS_BENT = R"GLSL(
out mediump vec4 vL,vM;      // vM: how light such a mark is on something black; how badly it looks here; where on the tile
void main(){ gl_Position=uVP*vec4(place(),1.); mediump vec4 t=turn(); mediump vec3 k=light(facing(aN.xyz+cross(t.xyz,aN.xyz)),about(vec3(0.)),vec2(1.,0.)); vL=vec4(dye()*(k+aC.a*uSunC.w),aHas.x); vM=vec4(k.g*.122,abs(aM.x-17./255.)<.001?t.w:0.,aUV*2.); }
)GLSL";
static const char *FS_BENT = R"GLSL(
in vec4 vL,vM; uniform sampler2D uScuff;
void main(){ vec2 s=texture(uScuff,vM.zw).rg*vM.y; o=vec4(seen(mix(vL.rgb*(1.-s.g),vec3(max(vM.x-vL.g*.25,vM.x*.385)),s.r),vL.a),0.); }
)GLSL";

// ---- crowd: whoever sits in the stands and on the rides ----
// Where a corner is follows from its number: uFolk holds its place and the way it faces, folded into a square, for every moment of what somebody does (Extras). Two of them blended, as act() in VS_SCENE has it.
static const char *VS_CROWD = R"GLSL(
uniform highp isampler2DArray uFolk; out mediump vec4 vL;
mediump vec3 open(int w){ mediump vec2 e=vec2(w>>8&255,w&255)*(1./127.5)-1.; mediump float z=1.-abs(e.x)-abs(e.y); return normalize(vec3(e-sign(e)*max(-z,0.),z)); }
void main(){ ivec3 at=ivec3(gl_VertexID&1023,gl_VertexID>>10,int(aHas.y*255.+.5)-1); ivec4 a=texelFetch(uFolk,at,0),b=texelFetch(uFolk,ivec3(at.xy,int(aHas.z*255.+.5)-1),0); vec4 q=vec4(mix(vec3(a.xyz),vec3(b.xyz),aHas.w)*(1./8192.),1.);
  vec3 p=vec3(dot(aI0,q),dot(aI1,q),dot(aI2,q)); gl_Position=uVP*vec4(p,1.); mediump vec3 m=mix(open(a.w),open(b.w),aHas.w),n=normalize(vec3(dot(aI0.xyz,m),dot(aI1.xyz,m),dot(aI2.xyz,m))); vL=vec4(dye()*(light(n,p,vec2(1.,0.))+aC.a*uSunC.w),toSun(p)); }
)GLSL";

// ---- land: the ground of the hills, and from afar the roof of the wood ----
// aM.y: it is that roof, aUV.x: how high it lies there above the ground. Its colour is the mean of the crowns one sees from above; but as long as every tree stands before it for itself it is no more than the dark below
// them, and near its edge one looks in between the trunks: as FS_SCENE has it. Line 4 lays its tiles over it.
static const char *VS_LAND = R"GLSL(
out mediump vec4 vL;
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); mediump float dark=1.; if(aM.y>.5){ vec3 e=uEye.xyz-p; float i=inversesqrt(dot(e,e)); mediump float up=across().x;
  dark=mix(mix(.30,1.,clamp(.00192/i-.346,0.,1.))*clamp(.47+.082*up,.55,1.),clamp(.55+.1125*up,.55,1.),clamp(e.y*i*3.33-.2,0.,1.)); } vL=vec4(dye()*light(way(),p,vec2(1.,0.))*dark,toSun(p)); }
)GLSL";

// ---- front: walls with windows ----
// Nothing but where its windows are and which of them are lit: rooms, bars and what the glass mirrors come with line 5 of section 12. uv counts bays and floors. aM: half the width and half the height of a window, in shares
// of those; 0 homes, a half offices, 1 a wall of glass whose colour that of the corner is. aC.a: tells one house from the next
static const char *VS_FRONT = R"GLSL(
out mediump vec4 vL; out vec2 vUV; flat out mediump vec4 vW; flat out mediump vec2 vG;      // vW: half a window, how high its middle is, half its height; share of them that are lit. vG: the house; how much of the wall's colour its glass has
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); vL=vec4(dye()*light(way(),p,vec2(1.,0.)),toSun(p)); vUV=across(); vW=vec4(aM.x*1.5-.5,aM.y+.243,aM.y,aM.z<.25?uPane.w:uBulb.w); vG=vec2(aC.a*61.,aM.z>.75?.8:0.); }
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
uniform float uPull; uniform vec2 uTimes; uniform mediump vec2 uSunny; out mediump vec4 vL; out vec3 vUV; out mediump vec2 vF;      // uPull: how far a sign comes forward, nought for all else. uTimes: how often the picture repeats, which layer it is. uSunny: see light(). vF: how much of the colours of the picture shows, whether it has no holes
void main(){ vec3 p=place(); gl_Position=uVP*vec4(p,1.); gl_Position.z-=uPull*gl_Position.w; p=about(p); mediump vec3 n=way(); vUV=vec3(across()*uTimes.x,aM.x*uTimes.y);
  mediump float s=toSun(p),k=uPull>0.?floor(aM.y*255.+.5):0.,bare=0.;
#ifndef BENT
  bare=k>1.5&&dot(n,p-uEye.xyz)>0.?1.:0.;      // the back of a sign is plain sheet metal. toSun first: at the end it takes more registers than there are
#endif
  vF=vec2(1.-bare,fract(k*.5)*2.); vL=vec4(mix(dye(),vec3(.08),bare)*(light(n,p,uSunny)+aC.a*uSunC.w*vF.x),s); }
)GLSL";
static const char *FS_CUT = R"GLSL(
in vec4 vL; in highp vec3 vUV; in vec2 vF; uniform sampler2DArray uPage; uniform float uCrown,uEdge;      // uCrown: the picture holds no colours but how light a leaf is and how near the front it lies. uEdge: how soft its edges are at least
void main(){ vec4 t=texture(uPage,vUV); float a=max(clamp((t.a-.5)/max(fwidth(t.a),uEdge)+.5,0.,1.),vF.y);
#ifdef ONE
  if(a<.5) discard;
#endif
  vec3 c=mix(t.rgb,vec3((t.r*1.35+.10)*(.60+.62*t.b)),uCrown); o=vec4(seen(vL.rgb*mix(vec3(1.),c,vF.x),vL.a),a); }
)GLSL";

// ---- tree: the trees from afar ----
// A card of four corners that turns to whoever looks and shows the tree as it was photographed at the start (Flora::sit). It leans back as far as one looks down on it, is as high as the tree looks from there, and comes
// towards the eye, for what lies before the middle of a tree is its crown, and the roof of the wood must not hide that: all as in VS_SCENE. All four corners lie at the foot of the tree. aUV: half its width and half its
// height in metres, with the signs of the corner; aN: how high its middle is, in 32 metres; where across its layer this corner has its picture; which layer; aC.a: who is left out first when they are far away; aM: see dress()
// in phone_mesh.inc. Two pictures at a time are enough: from the side and from above, or from above and from right above. That one stays with the ground while the card turns, so nothing spins below one who flies over it.
static const char *VS_TREE = R"GLSL(
uniform float uReach; out vec4 vU; out mediump vec4 vF,vK,vT; out mediump vec3 vL,vH;      // uReach: how near the eye they begin. vU: where in the first picture and in the second. vF: towards the eye along the ground; how far up the upper edge of the card looks, and how far its front. vK: layers of both; share of the second; how much of the tree is there. vT: how the second is turned, and where it begins: beyond its edges lies another one. -9: it has as much room as it needs. vL: its colour, vH: the haze before it
void main(){ vec2 u=aUV*32.; vec3 foot=place(),e=uEye.xyz-foot; float b=aN.x*32.; e.y-=b; float i=dot(e,e),d=sqrt(i); e*=inversesqrt(i);
  float t=clamp(e.y,0.,.985),gone=clamp(d*.000833-.583,0.,1.),in_=clamp((d-uReach)*.0909+1.27,0.,1.),l=dot(e.xz,e.xz),cs=e.y>0.?sqrt(l):1.,k=in_>0.?(1.+.34*gone)*clamp(11.2-7.4*gone-10.*aC.a,0.,1.):0.,n=min(k*b*t,d*.3),up=u.y>0.?1.:-1.;      // from 700 m on more and more of them are left out, and the others grow
  vec2 h=e.xz*inversesqrt(l+1e-5),m=vec2(u.x,u.y*cs+abs(u.x)*(up*t*max(.444+.556*t,.8)))*(k-k*n/d); vec3 p=foot+e*n+vec3(h.y*m.x-h.x*t*m.y,b*k+cs*m.y,-h.x*m.x-h.y*t*m.y); gl_Position=uVP*vec4(p,1.);
  vU=vec4(aN.y,.25+up*.2475,aN.y,.75+up*.2475); vK=vec4(aN.zz*8.,clamp(t*2.564-.436,0.,1.),in_); vT=vec4(1.,0.,-9.,-9.);
  if(t>.7){ vT=vec4(aM.w>.5?vec2(-h.x,h.y):h.yx,aM.yz*7.96875+.002); vec2 g=vec2(u.x>0.?1.:-1.,(m.y/max(abs(m.x),1e-4)-aM.x*cs)/t); vU=vec4(vU.zw,vT.zw+.123+.123*vec2(dot(g,vec2(vT.x,-vT.y)),dot(g,vT.yx))); vK.yz=vec2(6.,clamp(t*4.545-3.18,0.,1.)); t=mix(t,1.,vK.z); cs=sqrt(1.-t*t); }
  vF=vec4(h,cs,t); mediump float f=exp2(-uHazeD.w*gl_Position.w)*uHaze.w,q=.5-.5*dot(h,vec2(uSide.w,uBack.w)); vL=aC.rgb*aC.rgb*f; vH=(uHaze.rgb+uHazeD.rgb*(q*q*q))*(uHaze.w-f); }      // q: as toSun
)GLSL";
// What the pictures hold, all of it times how much of the point is covered: RG the way it faces, to the right and up; B how light it is; A cover. uLeafy: light from all round without its sides, and what of the sun every leaf
// gets. uBeam: towards the sun. The haze and the exposure are in the colour already: a card is too small for them to change on it.
static const char *FS_TREE = R"GLSL(
in highp vec4 vU; in vec4 vF,vK,vT; in vec3 vL,vH; uniform sampler2DArray uPort; uniform vec3 uLeafy,uBeam;
void main(){ vec4 a=texture(uPort,vec3(vU.xy,vK.x)),b=texture(uPort,vec3(clamp(vU.zw,vT.zw,abs(vT.zw)+.246),vK.y)); b.xy-=b.a*.5; b.xy=vec2(dot(b.xy,vT.xy),dot(b.xy,vec2(-vT.y,vT.x)))+b.a*.5; a=mix(a,b,vK.z); float v=clamp(a.a*2.5-.6,0.,1.)*vK.w;
#ifdef ONE
  if(v<.5) discard;
#endif
  a.rgb/=a.a; vec2 m=a.xy*2.-1.; float z=1.-.5*dot(m,m),f=z*vF.z-m.y*vF.w; vec3 n=vec3(vF.y*m.x+vF.x*f,m.y*vF.z+z*vF.w,vF.y*f-vF.x*m.x);
  vec3 k=vL*a.b*(uLeafy+uUp.rgb*n.y+uSide.rgb*dot(n.xz,vec2(uSide.w,uBack.w))+uSunC.rgb*max(dot(n,uBeam),0.))+vH; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),v); }
)GLSL";
// The camera that takes them. uTake: where it stands; uRight, uOver: what is to the right and up for it; uWood: how light wood is beside the colour of the tree, 0: these are leaves
static const char *VS_SITTING = R"GLSL(
uniform mat4 uTake; out vec3 vUV; out mediump vec4 vN; out mediump float vS;      // vS: towards its foot a tree in a wood gets darker
void main(){ vec3 p=place(); gl_Position=uTake*vec4(p,1.); vUV=vec3(across(),aM.x*255.); vN=vec4(aN.xyz,dot(aC.rgb*aC.rgb,vec3(.3333))); vS=mix(.84,1.,smoothstep(0.,6.,p.y)); }
)GLSL";
static const char *FS_SITTING = R"GLSL(
in highp vec3 vUV; in vec4 vN; in float vS; uniform sampler2DArray uLeaf; uniform vec3 uRight,uOver; uniform float uWood;
void main(){ float b=uWood; if(b==0.){ vec4 t=texture(uLeaf,vUV); if(t.a<.5) discard; b=vN.w*(t.r*1.35+.10)*(.60+.62*t.b)*(1./.7); } vec3 n=normalize(vN.xyz); o=vec4(dot(n,uRight)*.5+.5,dot(n,uOver)*.5+.5,min(b*vS,1.),1.); }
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
