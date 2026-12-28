"""Writes the sketches of the phone's shaders into phone/: python3 make.py. A sketch is a pair name.vert, name.frag; what several of them share stands here once.

To count with, not to use: bash tools/shaders/mali.sh docs/reports/phone_studies/sketches/phone
What each value means stands in docs/reports/phone_renderer.md, sections 3 to 5; what they looked like once, on shapes and patterns made up for it, in docs/reports/phone/picture-sketches.jpg.

Three lights for whatever is lit:  sun   by day, or where the moon throws shadows: two shadow maps, the near one where it reaches
                                   dusk  the sun below nine degrees: the far shadow map alone, and the lamps
                                   lamp  after dark, and in rain at any hour: the map of the lamps seen from above, no shadow map
"""
import os

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'phone')


def pair(name, says, v, f):
    for ext, text in (('vert', v), ('frag', f)):
        with open(os.path.join(OUT, name + '.' + ext), 'w', newline='\n') as o:
            o.write('#version 310 es\n// %s\n%s\n' % (says, text.strip()))


# ---------------------------------------------------------------- what all points share
F = 'precision mediump float; precision mediump sampler2DArray; precision mediump sampler2DArrayShadow; precision mediump sampler2D; precision mediump sampler3D; precision mediump samplerCube;\n'
IN = '''in vec4 vL; in vec4 vS; in highp vec2 vUV; in highp vec3 vG;
uniform sampler2DArray uSkin; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
'''
# haze by depth, its colour towards the sun from the corner; exposure; the brightest channel brings all three down together, so a hue stays what it is; the chip makes sRGB of it
END = 'k=mix(uHaze+uHazeD*vS.a,k,exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),%s); }'
SHADOW = 'uniform sampler2DArrayShadow uShadow; '
LAMPS = 'uniform sampler2DArray uLamps; uniform float uLevel;\n'  # uLevel: street, bridge deck or underground, one for each draw
LAMP = 'vec4 a=texture(uLamps,vec3(vG.xy,uLevel)); vec3 l=a.rgb*a.rgb*clamp(a.a*22.4-vG.z,0.,1.); '  # colour as its root, alpha: up to where this light reaches, 64 m at most
NEAR = 'highp vec4 v=max(abs(vG.x-.5),abs(vG.y-.5))<.49?vec4(vG.xy,0.,vG.z):vec4(vG.xy*uFar.xy+uFar.zw,1.,vG.z); '
POINT = {  # uniforms, what comes first, the light on a surface whose colour the corners have worked in already
    'sun': (SHADOW + 'uniform highp vec4 uFar;\n', NEAR, '(vL.rgb+vS.rgb*texture(uShadow,v))'),
    'dusk': (SHADOW + LAMPS + 'in highp vec3 vF; in vec3 vT;\n', LAMP, '(vL.rgb+vS.rgb*texture(uShadow,vec4(vF.xy,1.,vF.z))+vT*l)'),
    'lamp': (LAMPS, LAMP, '(vL.rgb+vS.rgb*l)')}
SKIN = 'vec4 q=texture(uSkin,vec3(vUV,vL.a)); '  # a tile, its mean is a half: twice it times the colour of the corner
COVER = 'clamp((q.a-.5)/max(fwidth(q.a),.004)+.5,0.,1.)'  # an edge as wide as a point, for the four samples to take their share of

# ---------------------------------------------------------------- what all corners share
V = 'precision highp float;\n'
# stream 1, 8 bytes: place in the tile or in the thing, and how much it comes forward (paint) or stirs (leaves). Stream 2, 16 bytes: way it faces and which measure its uv has; uv; root of the colour and own light; four bytes
CORNER = '''layout(location=0) in vec4 aP;
layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM;
'''
UNI = 'uniform mat4 uVP,uS; uniform vec4 uTile,uMap; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC; uniform mediump float uGain;\n'
HAND = 'out mediump vec4 vL; out mediump vec4 vS; out vec2 vUV; out vec3 vG;\n'
STILL = 'vec3 p=aP.xyz*uTile.w+uTile.xyz; gl_Position=uVP*vec4(p,1.); gl_Position.z-=aP.w*gl_Position.w*5e-7;\n'
SIDE = 'mediump vec3 n=aN.xyz,c=aC.rgb*aC.rgb; vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);\n  '
UV = 'vUV=aUV*(aN.w>0.?32.:1.); '  # patterns repeat up to 32 times either way; signs, leaves and shops lie within one page
SKY = '(mix(uDown,uUp,n.y*.5+.5)*aM.w+OWN*uGain)'  # light from above and below, less in corners and courts; own light
L0 = 'vL=vec4(c*' + SKY + ',aM.x*255.); '
ATMAP = 'vG=vec3(p.xz*uMap.x+uMap.yz,(p.y-uMap.w)*.35-.5); '
SUNNY = 'vS=vec4(c*uSunC*max(dot(n,uSun),0.),s*s); '
LIGHT = {  # what more is handed over, and how. SHARE: how much of the light of the lamps gets there, OWN: how much something glows by itself; fronts and the hills use these two bytes for something else
    'sun': (HAND, L0 + SUNNY + 'vG=(uS*vec4(p+n*.05,1.)).xyz; '),
    'dusk': (HAND + 'out vec3 vF; out mediump vec3 vT;\n', L0 + SUNNY + 'vT=c*(SHARE*(2.48+1.52*n.y)); ' + ATMAP + 'vF=(uS*vec4(p+n*.1,1.)).xyz; '),
    'lamp': (HAND, L0 + 'vS=vec4(c*(SHARE*(2.48+1.52*n.y)),s*s); ' + ATMAP)}


def lit(name, says, point, alpha='0.', uni='', corner='', out='', lights='sun dusk lamp', place=STILL, attr='', share='aM.z', own='aC.a'):
    """what stands still, in up to three lights"""
    for l in lights.split():
        a, b = LIGHT[l]
        u, first, light = POINT[l]
        b = b.replace('SHARE', share).replace('OWN*uGain', own + '*uGain' if own else '0.').replace('+0.)', ')')
        pair(name + '_' + l, says + ' Light: ' + l, V + CORNER + attr + UNI + a + out + 'void main(){ ' + place + '  ' + SIDE + UV + b + corner + '}',
             F + IN + u + uni + 'void main(){ ' + first + '\n  ' + point.replace('LIGHT', light) + '\n  ' + END % alpha)


# ---------------------------------------------------------------- what stands still
lit('solid', 'Walls without windows, things: a tile times the colour of the corners.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;')
SOFT = 'vec2 b=texture(uSoft,vUV*.149).rg; '
lit('ground', 'Streets and pavements when dry: the tile, and a soft picture against repetition.', SKIN + SOFT + 'vec3 k=q.rgb*(1.6+.8*b.r)*LIGHT;', uni='uniform sampler2D uSoft;\n')
lit('wet', 'Streets and pavements in rain: puddles, the sky and the town in them; alpha says how much the ground mirrors, for signs and lamps that are drawn upside down afterwards. In the sun as long as it dries after a shower.',
    SKIN + SOFT + '''vec3 k=q.rgb*(1.6+.8*b.r)*LIGHT;
  vec3 r=uRay*vec3(gl_FragCoord.xy*.0009765625,1.); float d=clamp(1.+r.y*.87,0.,1.),d2=d*d,m=uWet*(.04+.96*d2*d2)*(.25+.75*clamp((b.g-q.a)*3.+uWet-.2,0.,1.)); k=mix(k*uDark,texture(uTown,vec3(r.x,-r.y,r.z)).rgb*2.,m);''',
    alpha='m', uni='uniform sampler2D uSoft; uniform samplerCube uTown; uniform mat3 uRay; uniform float uWet,uDark;\n', lights='sun lamp')
lit('land', 'The hills, lawns, earth: two of the tiles; the one that stands higher wins, so that their border stays ragged.',
    'vec4 q=texture(uSkin,vec3(vUV,vL.a)),j=texture(uSkin,vec3(vUV*1.37,vM.x)); float h=clamp((vM.y-.5)*3.+j.a-q.a+.5,0.,1.); vec3 k=mix(q.rgb,j.rgb,h)*2.*LIGHT;',
    uni='in vec2 vM;\n', out='out mediump vec2 vM;\n', corner='vM=vec2(aM.y*255.,aC.a); ', lights='sun lamp', own='')
# aM of a front: layer, seed of the house, homes 0 or offices 1, shade. vW: seed, share of the rooms that are lit, first picture of its kind of room, how steeply one looks up at it
DICE = 'highp vec3 h=fract(vec3(floor(%s),vW.x).xyx*.1031); h+=dot(h,h.yzx+33.33); highp float x=fract((h.x+h.y)*h.z); '
lit('front', 'Houses near by: the tile holds two bays by two floors in true colours, its alpha says where glass is; behind the glass one of twelve rooms, lit or not, by the number of the window.',
    SKIN + 'highp vec2 c=vUV*2.; ' + DICE % 'c' + '''vec2 y=vec2(fract(x*13.),fract(x*71.));
  vec3 g=texture(uRooms,vec3(c,floor(y.x*12.)+vW.z)).rgb*(uRoom+(x<vW.y?(uBulb+uBulbD*y.x)*(.4+y.y):vec3(0.)))+uMir+uMirD*vW.w; vec3 k=mix(q.rgb*2.*LIGHT,g,q.a);''',
    uni='in vec4 vW; uniform sampler2DArray uRooms; uniform vec3 uRoom,uMir,uMirD,uBulb,uBulbD;\n', out='out mediump vec4 vW; uniform mediump vec2 uLit;\n',
    corner='vW=vec4(aM.y*61.,mix(uLit.x,uLit.y,aM.z),aM.z*12.,max(e.y*inversesqrt(dot(e,e)),0.)); ', share='1.', own='')
lit('tower', 'Glass towers: a tile of their bars, rooms lit in threes, and mostly the town in the glass. On a flat wall the mirrored ray changes evenly as long as nobody makes its length one, so the corner may hand it over.',
    SKIN + DICE % 'vUV' + '''
  vec3 m=texture(uTown,vR).rgb; vec3 g=uRoom+(x<vW.y?uBulb*(.4+.6*fract(x*13.)):vec3(0.))+m*m*4.*vW.z; vec3 k=mix(q.rgb*2.*LIGHT,g*vC,q.a);''',
    uni='in vec4 vW; in vec3 vR; in vec3 vC; uniform samplerCube uTown; uniform vec3 uRoom,uBulb;\n', out='out mediump vec4 vW; out mediump vec3 vR; out mediump vec3 vC; uniform mediump vec2 uLit;\n',
    corner='mediump float f=1.+dot(e,n)*inversesqrt(dot(e,e)); vR=reflect(e*.015625,n); vC=c; vW=vec4(aM.y*61.,uLit.y,.35+.65*f*f,0.); ', lights='sun lamp', share='1.', own='')
lit('cut', 'What is cut out: signs, fences, leaves that are not near. Alpha is only cover; blending (one, zero; zero, zero) keeps it out of the alpha of the picture.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;', alpha=COVER)
lit('sway', 'Leaves near the eye: they stir in the wind.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;', alpha=COVER, attr='uniform float uGust;\n', lights='sun lamp',
    place='''vec3 p=aP.xyz*uTile.w+uTile.xyz,b=sin(uGust*vec3(1.9,2.7,1.6)+p.xyx*vec3(.55,.9,.41)+p.zzz*vec3(.37,.7,-.52)+p.yxy*vec3(.6,0.,.5)); p+=b*vec3(1.,.5,1.)*(aP.w*.065); gl_Position=uVP*vec4(p,1.);
''')
FAR = 'vL=vec4(c*(mix(uDown,uUp,n.y*.5+.5)*aM.w+uGlow*max(1.-(p.y-uMap.w)*.06,0.)),aM.x*255.); vS=vec4(c*uSunC*(max(dot(n,uSun),0.)*aM.w*aM.w),s*s); '
pair('far', 'Houses beyond 150 m, boxes with the same fronts, one program for every hour. No shadow map: the shade of the corner stands in for it. Lit windows go together in groups of 2, 4, 8 as they get small (uGroup, one for each block), or they would flicker.',
     V + CORNER + UNI + HAND.replace(' out vec3 vG;', '') + 'out mediump vec4 vW; uniform mediump vec2 uLit; uniform mediump vec3 uGlow;\nvoid main(){ ' + STILL + '  ' + SIDE + UV + FAR + 'vW=vec4(aM.y*61.,mix(uLit.x,uLit.y,aM.z),0.,max(e.y*inversesqrt(dot(e,e)),0.)); }',
     F + IN.replace(' in highp vec3 vG;', '') + '''in vec4 vW; uniform highp vec4 uGroup; uniform vec3 uRoom,uMir,uMirD,uBulb;
float dice(highp vec2 c){ highp vec3 h=fract(vec3(floor(c),vW.x).xyx*.1031); h+=dot(h,h.yzx+33.33); return fract((h.x+h.y)*h.z); }
void main(){ ''' + SKIN + '''float x=dice(vUV*uGroup.x),y=dice(vUV*uGroup.y),l=mix(x<vW.y?1.-x:0.,y<vW.y?1.-y:0.,uGroup.z);
  vec3 k=mix(q.rgb*2.*(vL.rgb+vS.rgb),uRoom+uBulb*l+uMir+uMirD*vW.w,q.a);
  ''' + END % '0.')
pair('plain', 'Far ground, roofs, hills beyond the shadow maps: the mean of every tile is one, so the colour of the corner is right without it.',
     V + CORNER + UNI + 'out mediump vec4 vL; out mediump vec4 vS; uniform mediump vec3 uGlow;\nvoid main(){ ' + STILL + '  ' + SIDE + FAR + '}',
     F + 'in vec4 vL; in vec4 vS; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;\nvoid main(){ vec3 k=vL.rgb+vS.rgb; ' + END % '0.')
pair('shop', 'A shop: the back wall and what stands before it, each shifted by how slanted one looks, so that the room has depth. Its own lamps light it.',
     V + CORNER + UNI + '''out mediump vec4 vL; out vec4 vUV; out mediump vec4 vC;
void main(){ ''' + STILL + '  ' + SIDE + 'vec3 u=normalize(vec3(-n.z,0.,n.x)); vec2 k=vec2(dot(e,u),e.y)/max(-dot(e,n),.05); vL=vec4(c*4.*aC.a,aM.x*255.); vUV=vec4(aUV+k*.79,aUV+k*.06); vC=vec4(mix(uDown,uUp,e.y*inversesqrt(dot(e,e))*.5+.5)*.12,s*s); }',
     F + '''in vec4 vL; in highp vec4 vUV; in vec4 vC; uniform sampler2DArray uShops; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec4 b=texture(uShops,vec3(vUV.xy,vL.a)),g=texture(uShops,vec3(vUV.zw,vL.a+1.)); vec3 k=mix(b.rgb*(.5+b.a),g.rgb,g.a)*vL.rgb+vC.rgb; ''' + (END % '0.').replace('vS.a', 'vC.a'))
pair('tree', 'A tree from afar: a card of four corners that turns to the eye. aP: its foot, w half its height with the sign of the corner; aN.x half its width with the sign, y which picture. The picture holds how the leaves face (RG), how light they are (B) and cover.',
     V + '''layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aN; layout(location=3) in mediump vec4 aC; uniform mat4 uVP; uniform vec4 uTile; uniform vec3 uEye; uniform mediump vec3 uSun,uUp,uDown,uSunC;
out mediump vec4 vL; out mediump vec4 vS; out vec3 vUV; out mediump vec3 vD;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz,e=p-uEye; vec2 h=e.xz*inversesqrt(dot(e.xz,e.xz)); float t=clamp(-e.y*inversesqrt(dot(e,e)),0.,.98),hi=aP.w*32.; p+=vec3(-h.y,0.,h.x)*(aN.x*16.)+vec3(h.x*t,1.-t*t*.5,h.y*t)*hi+vec3(0.,abs(hi),0.); gl_Position=uVP*vec4(p,1.);
  mediump vec3 c=aC.rgb*aC.rgb; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.); vL=vec4(c*mix(uDown,uUp,.6),smoothstep(.17,.56,t)); vS=vec4(c*uSunC,s*s); vD=vec3(uSun.z*h.x-uSun.x*h.y,uSun.y,-(uSun.x*h.x+uSun.z*h.y));
  float a=floor(aN.y*31.5); vUV=vec3((sign(aN.x)*.5+.5+mod(a,8.))*.125,.25-sign(hi)*.25,floor(a*.125)); }''',
     F + '''in vec4 vL; in vec4 vS; in highp vec3 vUV; in vec3 vD; uniform sampler2DArray uPort; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec4 q=mix(texture(uPort,vUV),texture(uPort,vec3(vUV.x,vUV.y+.5,vUV.z)),vL.a); vec2 m=q.xy*2.-1.; float d=dot(vec3(m,sqrt(max(1.-dot(m,m),0.))),vD); vec3 k=(vL.rgb+vS.rgb*max(d*.75+.25,0.))*(q.b*2.);
  ''' + END % COVER)

# ---------------------------------------------------------------- what moves. The processor works out the light of the lamps for each body, so after dark none of these asks a map
PIECE = '''layout(location=5) in vec4 aI0; layout(location=6) in vec4 aI1; layout(location=7) in vec4 aI2; layout(location=8) in mediump vec4 aTint; layout(location=9) in mediump vec4 aLc; layout(location=10) in mediump vec4 aLd; uniform float uBox;
'''  # rows of its matrix; its colour; the light of the lamps on it and where that comes from
PLACED = 'vec4 q=vec4(aP.xyz*uBox,1.); vec3 p=vec3(dot(aI0,q),dot(aI1,q),dot(aI2,q)); gl_Position=uVP*vec4(p,1.);\n'
PSIDE = 'mediump vec3 n=vec3(dot(aI0.xyz,aN.xyz),dot(aI1.xyz,aN.xyz),dot(aI2.xyz,aN.xyz)),c=aC.rgb*aC.rgb*(aM.z>.5?aTint.rgb:vec3(1.)); vec3 e=p-uEye; mediump float s=max(dot(e,uSun)*inversesqrt(dot(e,e)),0.);\n  '
L1 = 'vL=vec4(c*(' + SKY + '+aLc.rgb*aLc.rgb*(1.8+2.2*max(dot(n,aLd.xyz),0.))),aM.x*255.); '


def turned(side):  # the same with a way to face that had to be worked out first, called m
    return side.replace('aN.xyz', 'm').replace('mediump vec3 n=vec3(', 'mediump vec3 n=normalize(vec3(').replace('m)),c=', 'm))),c=')


def body(name, says, point, uni='', corner='', out='', place=PLACED, attr=PIECE, side=PSIDE, l1=L1):
    a, b = LIGHT['sun']
    b, l1 = b.replace('OWN', 'aC.a'), l1.replace('OWN', 'aC.a')
    u, first, light = POINT['sun']
    pair(name + '_sun', says + ' By day and at dusk, with the shadow maps', V + CORNER + attr + UNI + a + out + 'void main(){ ' + place + '  ' + side + UV + b.replace(L0.replace('OWN', 'aC.a'), l1) + corner + '}',
         F + IN + u + uni + 'void main(){ ' + first + '\n  ' + point.replace('LIGHT', light) + '\n  ' + END % '0.')
    pair(name + '_night', says + ' After dark', V + CORNER + attr + UNI + a.replace(' out vec3 vG;', '') + out + 'void main(){ ' + place + '  ' + side + UV + l1 + 'vS=vec4(0.,0.,0.,s*s); ' + corner + '}',
         F + IN.replace(' in highp vec3 vG;', '') + uni + 'void main(){ ' + point.replace('LIGHT', 'vL.rgb') + '\n  ' + END % '0.')


body('piece', 'Things in many copies, parts of cars, weapons, boats.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;')
PAINT = '''vec3 N=normalize(vN.xyz),R=reflect(vE,N); float f=clamp(1.+dot(vE,N),0.,1.),f2=f*f; f2=vN.w+(1.-vN.w)*f2*f2; vec3 m=texture(uTown,R).rgb;
  vec3 k=q.rgb*2.*LIGHT*(1.-f2)+m*m*4.*f2;'''
MIRROR = dict(uni='in vec4 vN; in vec3 vE; uniform samplerCube uTown;\n', out='out mediump vec4 vN; out mediump vec3 vE;\n', corner='vN=vec4(n,aM.y); vE=e*inversesqrt(dot(e,e)); ')
body('paint', 'Lacquer, chrome, glass one does not see through: the small picture of sky and town. vN.w: how much it mirrors looked at straight.', SKIN + PAINT, **MIRROR)
one = lambda t: t.replace('aI', 'uI').replace('aTint', 'uTint').replace('aLc', 'uLc').replace('aLd', 'uLd').replace('aDent', 'uDentAt')
body('bent', 'A dented car. Seven by three by four knots hold how far the skin has moved, and beside them how far it has turned, worked out once at the blow; the chip blends between knots itself. Few, drawn one by one: as attributes its matrix cost 64 registers.',
     SKIN + PAINT, attr='uniform vec4 uI0,uI1,uI2,uDentAt; uniform mediump vec4 uTint,uLc,uLd; uniform float uBox; uniform highp sampler3D uDent;\n',
     place=one('vec3 b=aP.xyz*uBox,at=clamp(b*aDent.xyz+vec3(.5,aDent.w,.5),vec3(0.),vec3(1.))*vec3(.4285714,.0083333,.75)+vec3(.0357143,aTint.w,.125); vec4 q=vec4(b+textureLod(uDent,at,0.).xyz,1.); vec3 p=vec3(dot(aI0,q),dot(aI1,q),dot(aI2,q)); gl_Position=uVP*vec4(p,1.);\n'),
     side='mediump vec3 m=aN.xyz+cross(textureLod(uDent,at+vec3(.5,0.,0.),0.).xyz,aN.xyz);\n  ' + one(turned(PSIDE)), l1=one(L1), **MIRROR)
body('loose', 'People and animals near by, bent by the processor: places in metres from the eye, the light of the lamps worked out for each corner.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;', attr='layout(location=5) in mediump vec4 aLc;\n',
     place='vec3 p=aP.xyz+uEye; gl_Position=uVP*vec4(aP.xyz,1.);\n', side=SIDE.replace('vec3 e=p-uEye', 'vec3 e=aP.xyz'), l1='vL=vec4(c*(' + SKY + '+aLc.rgb*aLc.rgb*4.),aM.x*255.); ')
body('crowd', 'People farther off and in the stands: where this corner is at two moments of what somebody does, blended; the way it faces is folded into a square, eight bits a side.', SKIN + 'vec3 k=q.rgb*2.*LIGHT;',
     attr=PIECE + 'layout(location=11) in vec4 aAct; uniform highp isampler2DArray uFolk;\n',
     place='ivec3 at=ivec3(gl_VertexID&1023,gl_VertexID>>10,int(aAct.x)); ivec4 a=texelFetch(uFolk,at,0),b=texelFetch(uFolk,ivec3(at.xy,int(aAct.y)),0); vec4 q=vec4(mix(vec3(a.xyz),vec3(b.xyz),aAct.z)*(1./8192.),1.); vec3 p=vec3(dot(aI0,q),dot(aI1,q),dot(aI2,q)); gl_Position=uVP*vec4(p,1.);\n',
     side='mediump vec2 f=mix(vec2(a.w>>8&255,a.w&255),vec2(b.w>>8&255,b.w&255),aAct.z)*(1./127.5)-1.; mediump vec3 m=vec3(f,1.-abs(f.x)-abs(f.y)); m.xy-=sign(f)*max(-m.z,0.);\n  ' + turned(PSIDE))

# ---------------------------------------------------------------- water, sky, what floats, the last step
pair('pane', 'Panes one sees through: only what they mirror and their tint, laid over the picture.',
     V + CORNER + UNI + 'out mediump vec4 vN; out mediump vec4 vE; out mediump vec4 vT;\nvoid main(){ ' + STILL + '  ' + SIDE + 'vN=vec4(n,aM.y); vE=vec4(e*inversesqrt(dot(e,e)),s*s); vT=vec4(c*(uUp+uSunC*.2),aM.z); }',
     F + '''in vec4 vN; in vec4 vE; in vec4 vT; uniform samplerCube uTown; uniform vec3 uHaze,uHazeD; uniform highp float uFog; uniform float uExp; layout(location=0) out vec4 o;
void main(){ vec3 N=normalize(vN.xyz); float f=1.-abs(dot(vE.xyz,N)),f2=f*f; f2=vN.w+(1.-vN.w)*f2*f2*f; vec3 m=texture(uTown,reflect(vE.xyz,N)).rgb; float a=max(f2,vT.a); vec3 k=mix(uHaze+uHazeD*vE.w,mix(vT.rgb,m*m*4.,f2/a),exp2(-uFog/gl_FragCoord.w))*uExp; o=vec4(k*a/(1.+max(k.r,max(k.g,k.b))),a); }''')
pair('water', 'Water. Four waves from the table that boats float on; two layers of a picture of short ones; body coloured by its depth in the corner (aUV: how deep, how far the next wall, pier or bank); sky and town; the path of the sun; foam. Alpha: how much it mirrors, for lamps.',
     V + CORNER + UNI + '''uniform vec4 uSeaX,uSeaZ,uSeaP,uSeaH,uDrift; uniform mediump vec3 uDeep,uBed; out mediump vec4 vD; out mediump vec4 vE; out mediump vec4 vS; out vec4 vW; out vec3 vG;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; vec4 a=p.x*uSeaX+p.z*uSeaZ-uSeaP,s=sin(a),q=uSeaH*cos(a); p.y+=dot(s,uSeaH); gl_Position=uVP*vec4(p,1.);
  vec3 e=p-uEye; float l=inversesqrt(dot(e,e)); mediump float u=max(dot(e,uSun)*l,0.); vE=vec4(e*.015625,u*u); vS=vec4(dot(q,uSeaX),dot(q,uSeaZ),aC.a,0.); mediump vec3 T=exp2(-aUV.x*vec3(1.79,.49,.35)); vD=vec4((uBed*T+uDeep*(1.-T))*(uUp*.6+uSunC*(.55*uSun.y)),clamp(1.2-aUV.y*.15,0.,1.));
  vW=vec4(p.xz*.0417+uDrift.xy,vec2(p.x*.8-p.z*.6,p.x*.6+p.z*.8)*.11+uDrift.zw); vG=(uS*vec4(p,1.)).xyz; }''',
     F + '''in vec4 vD; in vec4 vE; in vec4 vS; in highp vec4 vW; in highp vec3 vG; uniform sampler2D uWave; uniform samplerCube uTown; ''' + SHADOW + '''uniform vec3 uSun,uSunC,uHaze,uHazeD,uFoam; uniform highp float uFog; uniform float uExp,uChop,uPeak; layout(location=0) out vec4 o;
void main(){ vec3 a=texture(uWave,vW.xy).rgb,b=texture(uWave,vW.zw).rgb; vec3 N=normalize(vec3(vS.x+(a.x+b.x-1.)*uChop,1.,vS.y+(a.y+b.y-1.)*uChop)),E=normalize(vE.xyz); float d=dot(E,N),f=clamp(1.+d,0.,1.),f2=f*f; f2=.02+.98*f2*f2*f; vec3 R=E-2.*d*N; R.y=abs(R.y);
  vec3 m=texture(uTown,R).rgb; vec3 k=mix(vD.rgb,m*m*4.+uSunC*(exp2((dot(R,uSun)-1.)*uPeak)*uPeak*.06*texture(uShadow,vec4(vG.xy,1.,vG.z))),f2); k=mix(k,uFoam,clamp((a.z+b.z-2.+vD.a+vS.z)*3.,0.,.6));
  ''' + (END % 'f2').replace('vS.a', 'vE.w'))
FULL = 'vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.; '
pair('sky', 'The sky: a dome of some 250 triangles. One picture for its colours and the glow round the sun, one for the clouds, which lie in a sheet and drift by moving where they are read; both are drawn now and then by the long shader, with exposure, tone and half a step of noise in them. Sun, moon and stars are sprites.',
     V + '''layout(location=0) in vec4 aP; uniform mat4 uVP; uniform vec3 uEye; uniform vec4 uDrift; out vec4 vUV; out mediump float vA;
void main(){ vec3 d=aP.xyz; float y=max(d.y,0.); gl_Position=(uVP*vec4(uEye+d*uDrift.z,1.)).xyww; vUV=vec4(d.xz*(.0909/(y+.11))+uDrift.xy,d.xz*(.5/(1.+y))+.5); vA=clamp(d.y*9.-.1,0.,1.); }''',
     F + 'in highp vec4 vUV; in float vA; uniform sampler2D uDome,uClouds; layout(location=0) out vec4 o;\nvoid main(){ vec4 c=texture(uClouds,vUV.xy); o=vec4(mix(texture(uDome,vUV.zw).rgb,c.rgb,c.a*vA),0.); }')
pair('puff', 'Smoke, dust, fire, marks on the ground: one read of a sheet; the processor has worked out its light. Thin near the ground (aK) and near the eye, for there is no depth to ask.',
     V + '''layout(location=0) in vec3 aP; layout(location=1) in vec3 aUV; layout(location=2) in mediump vec4 aC; layout(location=3) in mediump vec2 aK; uniform mat4 uVP; uniform mediump vec3 uHaze; uniform float uFog; uniform mediump float uExp; out vec3 vUV; out mediump vec4 vC; out mediump vec3 vF;
void main(){ gl_Position=uVP*vec4(aP,1.); vUV=aUV; mediump float z=exp2(-uFog*gl_Position.w); vC=vec4(aC.rgb*aC.rgb*4.*uExp*z,aC.a*clamp(gl_Position.w*.8-.5,0.,1.)*clamp(aK.x*4.,0.,1.)); vF=uHaze*uExp*(1.-z); }''',
     F + 'in highp vec3 vUV; in vec4 vC; in vec3 vF; uniform sampler2DArray uPuffs; layout(location=0) out vec4 o;\nvoid main(){ vec4 t=texture(uPuffs,vUV); float a=t.a*vC.a; vec3 k=vC.rgb*t.rgb+vF; o=vec4(k*a/(1.+max(k.r,max(k.g,k.b))),a); }')
pair('halo', 'Halos of lamps, sun and moon, rims of light round signs: added after the tone (one, one minus source colour), so that they never burn out.',
     V + '''layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aC; uniform mat4 uVP; uniform vec4 uSize; out mediump vec2 vUV; out mediump vec3 vC;
void main(){ vec2 q=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.; vec4 c=uVP*vec4(aP.xyz,1.); float r=aP.w/c.w,m=min(1.,r*uSize.z); r=clamp(r,uSize.w,.3); gl_Position=vec4(c.xy+q*uSize.xy*r*c.w,c.z-.4,c.w); vUV=q*.5+.5; vC=aC.rgb*(aC.a*m*m); }''',
     F + 'in vec2 vUV; in vec3 vC; uniform sampler2D uDisc; layout(location=0) out vec4 o;\nvoid main(){ o=vec4(vC*texture(uDisc,vUV).r,0.); }')
pair('mirrored', 'Signs and lamps a second time, upside down on wet ground: added times the alpha the ground has written (destination alpha, one), without a test of the depth.',
     V + '''layout(location=0) in vec4 aP; layout(location=2) in vec2 aUV; layout(location=3) in mediump vec4 aC; layout(location=4) in mediump vec4 aM; uniform mat4 uVP; uniform vec4 uTile,uDrift; uniform float uRoad; out vec3 vUV; out vec2 vW; out mediump vec3 vC;
void main(){ vec3 p=aP.xyz*uTile.w+uTile.xyz; p.y=uRoad-(p.y-uRoad)*1.3; gl_Position=uVP*vec4(p,1.); vUV=vec3(aUV,aM.x*255.); vW=gl_Position.xy/gl_Position.w*vec2(3.,.7)+uDrift.xy; vC=aC.rgb*aC.rgb*aC.a; }''',
     F + 'in highp vec3 vUV; in highp vec2 vW; in vec3 vC; uniform sampler2DArray uSkin; uniform sampler2D uSoft; uniform float uExp; layout(location=0) out vec4 o;\nvoid main(){ vec2 b=texture(uSoft,vW).rg-.5; vec3 k=texture(uSkin,vec3(vUV.xy+b*.02,vUV.z),3.).rgb*vC*uExp; o=vec4(k/(1.+max(k.r,max(k.g,k.b))),0.); }')
pair('rain', 'Rain: a drop is one triangle, its place comes from its number alone. The map of the lamps and the one of the roofs are read at its corners.',
     V + '''uniform mat4 uVP,uRainM; uniform vec4 uDrop,uMap; uniform vec3 uCam; uniform highp sampler2D uRoof; uniform mediump vec3 uC; uniform mediump sampler2DArray uLamps; out mediump vec4 vC;
void main(){ int i=gl_VertexID/3,c=gl_VertexID%3; vec3 h=fract(float(i)*vec3(.7548777,.5698403,.3819660)),B=vec3(24.,14.,24.),v=vec3(-1.1,-9.4,.7),p=uCam+mod(h*B+v*uDrop.x-uCam,B)-B*.5; vec4 t=uRainM*vec4(p,1.); vec3 e=p-uCam; float d=length(e); mediump vec4 a=textureLod(uLamps,vec3(p.xz*uMap.x+uMap.yz,0.),0.);
  float w=max(.002,d*uDrop.y); vC=vec4((uC+a.rgb*a.rgb*.5)*(float(c==1)*.6*clamp((d-.8)*.4,0.,1.)*clamp((12.-d)*.2,0.,1.)*min(.004/w,1.)),0.); vec3 r=normalize(cross(v,e))*w; p+=c==0?r:c==2?-r:v*.04; gl_Position=h.z>uDrop.z||textureLod(uRoof,t.xy*.5+.5,0.).r<t.z*.5+.4995?vec4(0.,0.,2.,1.):uVP*vec4(p,1.); }''',
     F + 'in vec4 vC; layout(location=0) out vec4 o;\nvoid main(){ o=vC; }')
pair('last', 'The last step, straight into the window: stretched, one read of the small table that holds contrast, colour and gamma, darker corners, fade. All text follows in the same pass. With EXT_texture_sRGB_decode the root falls away.',
     V + 'uniform highp vec4 uAt; out vec2 vQ; out vec2 vU;\nvoid main(){ ' + FULL + 'gl_Position=vec4(q,0.,1.); vQ=q; vU=q*uAt.xy+uAt.zw; }',
     F + 'in vec2 vQ; in highp vec2 vU; uniform sampler2D uPic; uniform sampler3D uTable; uniform vec2 uFade; layout(location=0) out vec4 o;\nvoid main(){ vec3 k=texture(uTable,sqrt(texture(uPic,vU).rgb)*.96875+.015625).rgb; o=vec4(k*(uFade.x-uFade.y*dot(vQ,vQ)),1.); }')
pair('shade_cut', 'Shadow maps, what is cut out. Everything else goes there with the first half of its corner and no program for points at all.',
     V + 'layout(location=0) in vec4 aP; layout(location=1) in mediump vec4 aN; layout(location=2) in vec2 aUV; layout(location=4) in mediump vec4 aM; uniform mat4 uVP; uniform vec4 uTile; out vec3 vUV;\nvoid main(){ gl_Position=uVP*vec4(aP.xyz*uTile.w+uTile.xyz,1.); vUV=vec3(aUV*(aN.w>0.?32.:1.),aM.x*255.); }',
     F + 'in highp vec3 vUV; uniform sampler2DArray uSkin;\nvoid main(){ if(texture(uSkin,vUV).a<.5) discard; }')
